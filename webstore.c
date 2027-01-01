/*
 * webstore.c
 *
 * See the README file for copyright information and how to reach the author.
 *
 */

#include <algorithm>
#include <map>
#include <set>
#include <vector>

#include "lib/python.h"

#include "httpd.h"

//***************************************************************************
// Store Channels
//***************************************************************************

int cEpgHttpd::storeChannels(json_t* jInData, json_t* response)
{
   json_t* channels = json_object_get(jInData, "channels");

   if (!channels)
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Error: Got unexpected json object");

   connection->startTransaction();

   for (void* iter = json_object_iter(channels); iter; iter = json_object_iter_next(channels, iter))
   {
      int ord = na;
      int visible = na;
      const char* channelid = json_object_iter_key(iter);

      for (void* iiter = json_object_iter(json_object_get(channels, channelid)); iiter;
           iiter = json_object_iter_next(json_object_get(channels, channelid), iiter))
      {
         const char* key = json_object_iter_key(iiter);
         json_t* _val = json_object_iter_value(iiter);

         if (strcmp(key, "sources") == 0)
            tell(eloDetail, "  'store ext sources and id' ... to be implemented ...");  // store ext sources and id -> TO BE IMPLEMENTED
         else if (strcmp(key, "name") == 0)
            ;                                  // ignored, the name is taken from the VDR (epg2vdr)
         else if (strcmp(key, "visible") == 0)
            visible = json_integer_value(_val);
         else if (strcmp(key, "order") == 0)
            ord = json_integer_value(_val);
         else
            tell("Error: Got unexpected json object '%s'", key);
      }

      if (!isEmpty(channelid) && ord != na && visible != na)
      {
         tell(eloDetail, "Store: '%s' ord=%d; visible=%d", channelid, ord, visible);
         mapDb->clear();
         mapDb->setValue("ChannelId", channelid);
         mapDb->setValue("Order", ord);
         mapDb->setValue("Visible", visible);

         updateMap->execute();    // error handling needed?
         updateMap->freeResult();
      }
   }

   connection->commit();

   return buildResponse(response, MHD_HTTP_OK, "stored");
}

//***************************************************************************
// Channel Of Line
//  - check a line of the channels.conf and get id and name of the channel
//      name,short;provider:freq:param:source:srate:vpid:apid:tpid:ca:sid:nid:tid:rid
//***************************************************************************

static int channelOfLine(const char* line, std::string& id, std::string& name)
{
   std::vector<std::string> fields {""};

   for (const char* p = line; *p; p++)
   {
      if ((unsigned char)*p < ' ')
         return fail;

      if (*p == ':')
         fields.push_back("");
      else
         fields.back() += *p;
   }

   if (fields.size() != 13)
      return fail;

   for (const auto& f : fields)
   {
      if (f.empty())
         return fail;
   }

   for (int i : {1, 4, 9, 10, 11, 12})                // freq, srate, sid, nid, tid, rid
   {
      if (fields[i].length() > 9 || fields[i].find_first_not_of("0123456789") != std::string::npos)
         return fail;
   }

   const int sid = atoi(fields[9].c_str());
   const int nid = atoi(fields[10].c_str());
   const int tid = atoi(fields[11].c_str());
   const int rid = atoi(fields[12].c_str());

   if (!sid || (!nid && !tid))                        // without nid and tid VDR builds the id by the transponder
      return fail;

   id = fields[3] + "-" + std::to_string(nid) + "-" + std::to_string(tid) + "-" + std::to_string(sid);

   if (rid)
      id += "-" + std::to_string(rid);

   name = fields[0].substr(0, fields[0].find(';'));

   size_t p = name.rfind(',');

   if (p != std::string::npos)
      name.erase(p);

   std::replace(name.begin(), name.end(), '|', ':');

   return name.empty() ? fail : success;
}

//***************************************************************************
// Save Channel List
//  - replace the central channel list (channellist), take order, visibility and group
//    to the channelmap and release the list as new version for the VDRs
//
//  { "version": <version the changes are based on>,
//    "entries": [ { "type": "G", "name": "HD", "number": 0 },
//                 { "type": "C", "id": "S19.2E-1-1019-10301", "visible": 1 }, ... ],
//    "others":  [ { "id": ..., "visible": 1 }, ... ],      - channels of the channelmap only
//    "channelmap": { ... } }                               - optional, changed EPG sources, see saveChannelMap()
//
//  - the EPG sources of removed channels are commented out in the channelmap.conf, and
//    activated again when the channel comes back
//***************************************************************************

int cEpgHttpd::saveChannelList(json_t* jInData, json_t* response)
{
   struct Entry
   {
      std::string id;         // empty for groups
      std::string name;
      std::string group;      // name of the group without decoration
      std::string data;
      int number {0};
      int visible {0};
   };

   json_t* jEntries = json_object_get(jInData, "entries");
   json_t* jOthers = json_object_get(jInData, "others");
   const size_t maxName = channelListDb->getField("NAME")->getSize();
   long int version {0};

   if (!json_is_array(jEntries))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Error: Got unexpected json object");

   // check the changes of the EPG sources first, without changes a broken file doesn't matter

   cChannelMapFile mapFile(confDir);
   ChannelMapChanges mapChanges;
   std::string mapError;

   if (json_t* jMap = json_object_get(jInData, "channelmap"))
   {
      int state = checkChannelMap(jMap, mapFile, mapChanges, response);

      if (state != MHD_HTTP_OK)
         return state;
   }
   else if (mapFile.load() != success)
      mapError = mapFile.getError();

   connection->startTransaction();

   // list changed by someone else in the meantime?

   getParameter("epgd", "channelListVersion", version);

   if (version != (long)json_integer_value(json_object_get(jInData, "version")))
   {
      connection->rollback();
      return buildResponse(response, MHD_HTTP_CONFLICT, "Die Kanalliste wurde inzwischen geändert, bitte die Seite neu laden");
   }

   // the tuning data is part of the request only for new and updated channels, for all others take it from the actual list

   std::map<std::string,Entry> known;

   channelListDb->clear();

   for (int f = selectChannelList->find(); f; f = selectChannelList->fetch())
   {
      if (!channelListDb->hasCharValue("TYPE", 'C'))
         continue;

      Entry e;
      e.id = channelListDb->getStrValue("CHANNELID");
      e.name = channelListDb->getStrValue("NAME");
      e.data = channelListDb->getStrValue("DATA");
      known[e.id] = e;
      mapChanges.disable.insert(e.id);           // reduced to the removed ones below
   }

   selectChannelList->freeResult();

   // check the request

   std::vector<Entry> entries;
   std::set<std::string> used;
   std::string group;
   size_t index;
   json_t* o;

   json_array_foreach(jEntries, index, o)
   {
      const char* type = getStringFromJson(o, "type", "");

      if (*type == 'G')
      {
         Entry e;
         e.name = getStringFromJson(o, "name", "");
         e.number = std::max(getIntFromJson(o, "number", 0), 0);

         if (e.name.empty() || e.name.length() > maxName || e.name.find_first_of("\r\n") != std::string::npos)
         {
            connection->rollback();
            return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Ungültiger Gruppenname '%s'", e.name.c_str());
         }

         std::string text = e.name;
         std::replace(text.begin(), text.end(), ':', '|');       // like VDR
         e.data = ":" + (e.number ? "@" + std::to_string(e.number) + " " : "") + text;

         // decoration prefix like '->', see epg2vdr

         size_t start = e.name.find_first_not_of("->=*~ ");
         group = start == std::string::npos ? "" : e.name.substr(start);
         entries.push_back(e);
      }
      else
      {
         const char* id = getStringFromJson(o, "id", "");
         const char* data = getStringFromJson(o, "data", "");

         if (!isEmpty(data))
         {
            Entry e;

            if (channelOfLine(data, e.id, e.name) != success || e.id != id || e.name.length() > maxName ||
                strlen(data) > (size_t)channelListDb->getField("DATA")->getSize())
            {
               connection->rollback();
               return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Ungültige Empfangsdaten für Kanal '%s'", id);
            }

            e.data = data;
            known[e.id] = e;
         }

         auto it = known.find(id);

         if (it == known.end() || !used.insert(id).second)
         {
            connection->rollback();
            return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Kanal '%s' ist unbekannt oder doppelt", id);
         }

         Entry e = it->second;
         e.visible = getIntFromJson(o, "visible", 1);
         e.group = group;
         entries.push_back(e);
      }
   }

   if (used.empty())
   {
      connection->rollback();
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Die Kanalliste ist leer");
   }

   // store

   int status = channelListDb->truncate();
   int pos {0};
   int order {0};

   for (const auto& e : entries)
   {
      if (status != success)
         break;

      channelListDb->clear();
      channelListDb->setValue("POS", ++pos);
      channelListDb->setCharValue("TYPE", e.id.empty() ? 'G' : 'C');
      channelListDb->setValue("CHANNELID", e.id.c_str());
      channelListDb->setValue("NAME", e.name.c_str());
      channelListDb->setValue("NUMBER", e.number);
      channelListDb->setValue("DATA", e.data.c_str());
      status += channelListDb->insert();

      if (e.id.empty())
         continue;

      mapDb->clear();
      mapDb->setValue("CHANNELID", e.id.c_str());
      mapDb->setValue("ORDER", ++order);
      mapDb->setValue("VISIBLE", e.visible);
      mapDb->setValue("CHANNELGROUP", e.group.c_str());
      status += updateMapByList->execute();
      updateMapByList->freeResult();
   }

   json_array_foreach(jOthers, index, o)
   {
      const char* id = getStringFromJson(o, "id", "");

      if (isEmpty(id) || used.count(id))
         continue;

      mapDb->clear();
      mapDb->setValue("CHANNELID", id);
      mapDb->setValue("ORDER", ++order);
      mapDb->setValue("VISIBLE", getIntFromJson(o, "visible", 1));
      status += updateMap->execute();
      updateMap->freeResult();
   }

   // release, the version has to be newer than the entries

   version = std::max((long)time(0), version + 1);

   if (status == success)
      status = setParameter("epgd", "channelListVersion", version);

   if (status != success)
   {
      connection->rollback();
      return buildResponse(response, MHD_HTTP_INTERNAL_SERVER_ERROR, "Speichern der Kanalliste fehlgeschlagen");
   }

   connection->commit();

   tell(eloInfo, "Stored channel list version %ld with %zu channels and %zu groups", version,
        used.size(), entries.size() - used.size());

   triggerVdrs("CHANNELS", "epg2vdr");

   // EPG sources of removed and returned channels

   for (const auto& id : used)
      mapChanges.disable.erase(id);

   for (const auto& id : mapChanges.disable)
      mapChanges.channels.erase(id);

   mapChanges.enable = used;

   if (mapError.empty())
      storeChannelMap(mapFile, mapChanges, response, mapError);

   if (!mapError.empty())
      json_object_set_new(response, "warning", json_string(mapError.c_str()));

   return buildResponse(response, MHD_HTTP_OK, "stored");
}

//***************************************************************************
// Save Channel Map
//  - change the EPG sources of channels in the channelmap.conf, the epgd reloads it
//
//  { "stamp": <stamp of the file the changes are based on>,
//    "channels": { "S19.2E-1-1019-10301": [ { "source": "tvm", "extid": "1", "merge": 1, "vps": false }, ... ], ... },
//    "disable": [ <channelid>, ... ] }                           - comment out the lines of this channels
//***************************************************************************

int cEpgHttpd::saveChannelMap(json_t* jInData, json_t* response)
{
   cChannelMapFile file(confDir);
   ChannelMapChanges changes;
   int status = checkChannelMap(jInData, file, changes, response);

   if (status != MHD_HTTP_OK)
      return status;

   std::string error;

   if (storeChannelMap(file, changes, response, error) != success)
      return buildResponse(response, MHD_HTTP_INTERNAL_SERVER_ERROR, "%s", error.c_str());

   return buildResponse(response, MHD_HTTP_OK, "stored");
}

//***************************************************************************
// Check Channel Map
//  - load the file and check the requested changes
//***************************************************************************

int cEpgHttpd::checkChannelMap(json_t* jMap, cChannelMapFile& file, ChannelMapChanges& changes, json_t* response)
{
   static const char* alnum = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";

   auto isValid = [](const std::string& s, const char* extra, size_t max)
   { return !s.empty() && s.length() <= max && s.find_first_not_of(std::string(alnum) + extra) == std::string::npos; };

   const size_t maxId = mapDb->getField("CHANNELID")->getSize();
   const char* id;
   json_t* jSources;
   size_t index;
   json_t* o;

   if (!json_is_object(json_object_get(jMap, "channels")) && !json_is_array(json_object_get(jMap, "disable")))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Error: Got unexpected json object");

   if (file.load() != success)
      return buildResponse(response, MHD_HTTP_INTERNAL_SERVER_ERROR, "%s", file.getError().c_str());

   if (file.getStamp() != getStringFromJson(jMap, "stamp", ""))
      return buildResponse(response, MHD_HTTP_CONFLICT, "Die channelmap.conf wurde inzwischen geändert, bitte die Seite neu laden");

   json_array_foreach(json_object_get(jMap, "disable"), index, o)
   {
      const char* channel = json_is_string(o) ? json_string_value(o) : "";

      if (!isValid(channel, ".-", maxId))
         return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Ungültige Kanal-ID '%s'", channel);

      changes.disable.insert(channel);
   }

   json_object_foreach(json_object_get(jMap, "channels"), id, jSources)
   {
      std::set<std::string> used;

      if (!isValid(id, ".-", maxId) || !json_is_array(jSources))
         return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Ungültige Kanal-ID '%s'", id);

      auto& sources = changes.channels[id];

      json_array_foreach(jSources, index, o)
      {
         cChannelMapFile::Source s;

         s.source = getStringFromJson(o, "source", "");
         s.extid = getStringFromJson(o, "extid", "");
         s.merge = getIntFromJson(o, "merge", 1);
         s.vps = json_is_true(json_object_get(o, "vps"));

         if (s.source == "vdr")
         {
            s.merge = 0;

            if (s.extid.empty() || !isZero(s.extid.c_str()))
               s.extid = "000";
         }

         if (!isValid(s.source, "_-", mapDb->getField("SOURCE")->getSize()) ||
             !isValid(s.extid, "._-", mapDb->getField("EXTERNALID")->getSize()) ||
             (s.source != "vdr" && isZero(s.extid.c_str())) || s.merge < 0 || s.merge > 3)
            return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Ungültige EPG-Quelle '%s:%s' für Kanal '%s'",
                                 s.source.c_str(), s.extid.c_str(), id);

         if (!used.insert(s.source).second)
            return buildResponse(response, MHD_HTTP_BAD_REQUEST, "EPG-Quelle '%s' ist für Kanal '%s' doppelt",
                                 s.source.c_str(), id);

         sources.push_back(s);
      }
   }

   return MHD_HTTP_OK;
}

//***************************************************************************
// Store Channel Map
//  - apply the changes to the loaded file, store it (if changed) and trigger the epgd
//***************************************************************************

int cEpgHttpd::storeChannelMap(cChannelMapFile& file, const ChannelMapChanges& changes, json_t* response, std::string& error)
{
   auto nameOf = [this](const std::string& channel)
   {
      std::string name = getChannelName(channel.c_str());
      std::replace_if(name.begin(), name.end(), [](unsigned char c) { return c < ' '; }, ' ');
      return name;
   };

   bool changed {!changes.channels.empty()};

   for (const auto& channel : changes.disable)
   {
      if (file.disable(channel, nameOf(channel)))
      {
         tell(eloInfo, "Commented out the EPG sources of channel '%s'", channel.c_str());
         changed = true;
      }
   }

   for (const auto& channel : changes.enable)
   {
      if (file.enable(channel))
      {
         tell(eloInfo, "Activated the EPG sources of channel '%s'", channel.c_str());
         changed = true;
      }
   }

   if (!changed)
      return success;

   // new channels are added behind their predecessor of the channel list, work in this order

   std::vector<std::string> order;

   channelListDb->clear();

   for (int f = selectChannelList->find(); f; f = selectChannelList->fetch())
   {
      if (channelListDb->hasCharValue("TYPE", 'C'))
         order.push_back(channelListDb->getStrValue("CHANNELID"));
   }

   selectChannelList->freeResult();

   for (const auto& [channel, sources] : changes.channels)
   {
      if (std::find(order.begin(), order.end(), channel) == order.end())
         order.push_back(channel);
   }

   std::vector<std::string> predecessors;

   for (const auto& channel : order)
   {
      auto it = changes.channels.find(channel);

      if (it != changes.channels.end())
      {
         file.setSources(channel, it->second, nameOf(channel), predecessors);
         tell(eloInfo, "Changed EPG sources of channel '%s'", channel.c_str());
      }

      predecessors.insert(predecessors.begin(), channel);
   }

   if (file.store() != success)
   {
      error = file.getError();
      tell("Error: %s", error.c_str());
      return fail;
   }

   // if the epgd isn't running it takes the changes with its next start

   json_object_set_new(response, "triggered", json_boolean(triggerEpgd(SIGURG) == success));

   return success;
}

//***************************************************************************
// Reload Channel Map
//  - let the epgd read the channelmap.conf again (after changes by hand), it does
//    nothing if the file is unchanged
//***************************************************************************

int cEpgHttpd::reloadChannelMap(json_t* jInData, json_t* response)
{
   cChannelMapFile file(confDir);

   // the epgd would reject it, too

   if (file.load() != success)
      return buildResponse(response, MHD_HTTP_CONFLICT, "%s", file.getError().c_str());

   if (triggerEpgd(SIGURG) != success)
      return buildResponse(response, MHD_HTTP_BAD_GATEWAY, "Der epgd ist nicht erreichbar");

   return buildResponse(response, MHD_HTTP_OK, "triggered");
}

//***************************************************************************
// Init Channel List
//  - ask the master VDR to store its channels as central channel list,
//    it's done asynchronous by epg2vdr
//***************************************************************************

int cEpgHttpd::initChannelList(json_t* jInData, json_t* response)
{
   int force = json_is_true(json_object_get(jInData, "force"));
   int count {0};
   char result[512+TB] {};

   channelListDb->countWhere("", count);

   if (count && !force)
      return buildResponse(response, MHD_HTTP_CONFLICT, "Es gibt bereits eine Kanalliste");

   vdrDb->clear();

   int found = selectMasterVdr->find();
   std::string name = found ? vdrDb->getStrValue("NAME") : "";
   std::string ip = found ? vdrDb->getStrValue("IP") : "";
   int port = found ? vdrDb->getIntValue("SVDRP") : 0;

   selectMasterVdr->freeResult();

   if (!found)
      return buildResponse(response, MHD_HTTP_NOT_FOUND, "Kein verbundener Master-VDR gefunden");

   if (triggerVdr(ip.c_str(), port, "CHANNELSINIT", "epg2vdr", force ? "FORCE" : "", result) != success)
      return buildResponse(response, MHD_HTTP_BAD_GATEWAY, "VDR '%s' hat die Anfrage nicht angenommen %s", name.c_str(), result);

   return buildResponse(response, MHD_HTTP_OK, "%s", name.c_str());
}

//***************************************************************************
// Save Vdr
//  - options of a VDR: 'channelsync', bitmask see epg.dat, additional 8: delete once without limit
//  - optional 'updatechannels': setup option 'Update channels' of the VDR (0-5), only if it is running
//***************************************************************************

int cEpgHttpd::saveVdr(json_t* jInData, json_t* response)
{
   const char* uuid = getStringFromJson(jInData, "uuid", "");
   int sync = getIntFromJson(jInData, "channelsync", na);
   bool setMode = json_object_get(jInData, "updatechannels");
   int mode = getIntFromJson(jInData, "updatechannels", na);

   if (isEmpty(uuid) || strcmp(uuid, "epgd") == 0 || sync < 0 || sync > 15 || (setMode && (mode < 0 || mode > 5)))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Error: Got unexpected json object");

   const char* p {};
   int port {0};
   bool alive = ipOfVdr(uuid, p, port) && port > 0 && !isEmpty(p);
   std::string ip = alive ? p : "";

   if (setMode)
   {
      if (!alive)
         return buildResponse(response, MHD_HTTP_CONFLICT, "Der VDR ist nicht verbunden");

      if (triggerVdr(ip.c_str(), port, "CHANNELSUPDATE", "epg2vdr", std::to_string(mode).c_str()) != success)
         return buildResponse(response, MHD_HTTP_BAD_GATEWAY, "Der VDR hat die Einstellung nicht angenommen (epg2vdr zu alt?)");
   }

   // update only this columns, the others are maintained by epg2vdr
   //  - reset the version to apply the list with the new options

   if (connection->query("update vdrs set channelsync = %d, channellistver = 0 where uuid = '%s'",
                         sync, connection->escapeSqlString(uuid).c_str()) != success)
   {
      connection->errorSql(connection, "saveVdr()");
      return buildResponse(response, MHD_HTTP_INTERNAL_SERVER_ERROR, "Speichern fehlgeschlagen");
   }

   if (alive)
      triggerVdr(ip.c_str(), port, "CHANNELS", "epg2vdr");

   return buildResponse(response, MHD_HTTP_OK, "stored");
}

//***************************************************************************
// Fill Done Timer From Event
//  -> fill the timersdone row by the current useevents row
//***************************************************************************

void cEpgHttpd::fillDoneFromEvent(char state, const char* channelname)
{
   timersDoneDb->clear();
   timersDoneDb->setCharValue("STATE", state);
   timersDoneDb->setValue("SOURCE", "webif");
   timersDoneDb->setValue("CHANNELID", useeventsDb->getStrValue("CHANNELID"));
   timersDoneDb->setValue("STARTTIME", useeventsDb->getIntValue("STARTTIME"));
   timersDoneDb->setValue("DURATION", useeventsDb->getIntValue("DURATION"));
   timersDoneDb->setValue("TITLE", useeventsDb->getStrValue("TITLE"));
   timersDoneDb->setValue("COMPTITLE", useeventsDb->getStrValue("COMPTITLE"));

   if (!useeventsDb->getValue("SHORTTEXT")->isEmpty())
      timersDoneDb->setValue("SHORTTEXT", useeventsDb->getStrValue("SHORTTEXT"));
   if (!useeventsDb->getValue("COMPSHORTTEXT")->isEmpty())
      timersDoneDb->setValue("COMPSHORTTEXT", useeventsDb->getStrValue("COMPSHORTTEXT"));

   if (!useeventsDb->getValue("LONGDESCRIPTION")->isEmpty())
      timersDoneDb->setValue("LONGDESCRIPTION", useeventsDb->getStrValue("LONGDESCRIPTION"));
   if (!useeventsDb->getValue("COMPLONGDESCRIPTION")->isEmpty())
      timersDoneDb->setValue("COMPLONGDESCRIPTION", useeventsDb->getStrValue("COMPLONGDESCRIPTION"));

   if (!useeventsDb->getValue("EPISODECOMPNAME")->isEmpty())
      timersDoneDb->setValue("EPISODECOMPNAME", useeventsDb->getStrValue("EPISODECOMPNAME"));
   if (!useeventsDb->getValue("EPISODECOMPSHORTNAME")->isEmpty())
      timersDoneDb->setValue("EPISODECOMPSHORTNAME", useeventsDb->getStrValue("EPISODECOMPSHORTNAME"));

   if (!useeventsDb->getValue("EPISODECOMPPARTNAME")->isEmpty())
      timersDoneDb->setValue("EPISODECOMPPARTNAME", useeventsDb->getStrValue("EPISODECOMPPARTNAME"));
   if (!useeventsDb->getValue("EPISODELANG")->isEmpty())
      timersDoneDb->setValue("EPISODELANG", useeventsDb->getStrValue("EPISODELANG"));
   if (!useeventsDb->getValue("EPISODESEASON")->isEmpty())
      timersDoneDb->setValue("EPISODESEASON", useeventsDb->getIntValue("EPISODESEASON"));
   if (!useeventsDb->getValue("EPISODEPART")->isEmpty())
      timersDoneDb->setValue("EPISODEPART", useeventsDb->getIntValue("EPISODEPART"));

   if (!isEmpty(channelname))
      timersDoneDb->setValue("CHANNELNAME", channelname);
}

//***************************************************************************
// Store Done Timer(s)
//  -> { "delete": [ id, ... ] }         remove rows of timersdone
//  -> { "recorded": [ eventid, ... ] }  mark events as 'already recorded'
//***************************************************************************

int cEpgHttpd::storeDoneTimers(json_t* jInData, json_t* response)
{
   json_t* idArray = json_object_get(jInData, "delete");
   json_t* recArray = json_object_get(jInData, "recorded");

   // ---------------------------
   // mark events as recorded

   if (recArray && json_is_array(recArray))
   {
      int count {0};

      for (size_t i = 0; i < json_array_size(recArray); ++i)
      {
         long eventid = json_integer_value(json_array_get(recArray, i));
         const char* channelname = "";

         useeventsDb->clear();
         useeventsDb->setValue("USEID", eventid);

         if (!selectEvent->find())
         {
            selectEvent->freeResult();
            return buildResponse(response, MHD_HTTP_NOT_FOUND, "Event '%ld' not found, aborting request!", eventid);
         }

         // already marked or recorded?

         updateDoneCache();

         if (getDoneState() == tdsRecordingDone)
         {
            selectEvent->freeResult();
            continue;
         }

         mapDb->clear();
         mapDb->setValue("CHANNELID", useeventsDb->getStrValue("CHANNELID"));

         if (selectChannelFromMap->find())
            channelname = mapDb->getStrValue("CHANNELNAME");

         fillDoneFromEvent(tdsRecordingDone, channelname);
         timersDoneDb->setValue("INFO", "marked as recorded in the web interface");
         timersDoneDb->insert();

         selectChannelFromMap->freeResult();
         selectEvent->freeResult();
         count++;
      }

      return buildResponse(response, MHD_HTTP_OK, "marked %d event(s) as recorded", count);
   }

   // ---------------------------
   // delete done timers by id

   if (!idArray || !json_is_array(idArray))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Error: Got unexpected json object");

   int length = json_array_size(idArray);

   for (int i = 0; i < length; ++i)
   {
      json_t* obj = json_array_get(idArray, i);
      long id = json_integer_value(obj);

      // delete olny if not assumed in meanwhile!

      timersDoneDb->deleteWhere("id = %ld", id);
   }

   return buildResponse(response, MHD_HTTP_OK, "done");
}

//***************************************************************************
// Delete Timer Job(s)
// -> remove pending timer action from table (cleanup)
//***************************************************************************

int cEpgHttpd::deleteTimerJobs(json_t* jInData, json_t* response)
{
   json_t* idArray = json_object_get(jInData, "delete");

   // ---------------------------
   // delete timer jobs

   if (!idArray || !json_is_array(idArray))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Error: Got unexpected json object");

   int length = json_array_size(idArray);

   for (int i = 0; i < length; ++i)
   {
      json_t* obj = json_array_get(idArray, i);
      long id = json_integer_value(obj);

      // delete only if not assumed in meanwhile, or (assumed) already over at the VDR
      //   -> E(rror), D(eleted) or F(inished), never a P(ending) or R(unning) timer

      timerDb->deleteWhere("id = %ld and (action != 'A' or state in ('E','D','F'))", id);  // taAssumed
   }

   return buildResponse(response, MHD_HTTP_OK, "done");
}

//***************************************************************************
// Delete VDRs
//  -> remove rows of the vdrs table, { "delete": [ "uuid", ... ] }
//     the row of the epgd itself is kept, an attached VDR registers again
//***************************************************************************

int cEpgHttpd::deleteVdrs(json_t* jInData, json_t* response)
{
   json_t* uuidArray = json_object_get(jInData, "delete");
   int count {0};

   if (!uuidArray || !json_is_array(uuidArray))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Error: Got unexpected json object");

   for (size_t i = 0; i < json_array_size(uuidArray); ++i)
   {
      const char* uuid = json_string_value(json_array_get(uuidArray, i));

      if (isEmpty(uuid) || strcmp(uuid, "epgd") == 0)
         continue;

      vdrDb->clear();
      vdrDb->setValue("UUID", uuid);

      if (vdrDb->find())
      {
         tell(eloInfo, "Deleting VDR '%s' (%s) from vdrs table", vdrDb->getStrValue("NAME"), uuid);
         vdrDb->deleteWhere("uuid = '%s'", connection->escapeSqlString(uuid).c_str());
         count++;
      }

      vdrDb->reset();
   }

   return buildResponse(response, MHD_HTTP_OK, "%d VDR(s) deleted", count);
}

//***************************************************************************
// Store Timer Job
//  -> store timer job for distribution to the VDR(s)
//     even 'delete-jobs' to distribution the delete request to the VDR(s)
//***************************************************************************

int cEpgHttpd::storeTimerJob(json_t* jInData, json_t* response)
{
   json_t* idArray = json_object_get(jInData, "delete");

   // ---------------------------
   // delete some timers

   if (idArray && json_is_array(idArray))
   {
      int length = json_array_size(idArray);
      bool deleteDone = getIntFromJson(jInData, "deletedone", no);

      for (int i = 0; i < length; ++i)
      {
         json_t* obj = json_array_get(idArray, i);
         long timerid = json_integer_value(obj);

         // lookup timer to get doneid

         timerDb->clear();
         timerDb->setValue("ID", timerid);

         if (!selectTimerById->find())
         {
            selectTimerById->freeResult();
            tell(eloWarning, "Timer (%ld) not found, maybe deleted from other user, skipping", timerid);
            continue;
         }

         selectTimerById->freeResult();

         // optional remove the timersdone entry too, without it a search timer
         //   may create a timer for this event again (a 'D'eleted entry blocks this)

         if (deleteDone && !timerDb->getValue("DONEID")->isNull())
         {
            timersDoneDb->deleteWhere("id = %ld", timerDb->getIntValue("DONEID"));
            timerDb->getValue("DONEID")->setNull();
         }

         timerDb->setCharValue("ACTION", taDelete);
         timerDb->setValue("SOURCE", "webif");
         timerDb->update();
      }
   }

   // ----------------------------
   // store changes of ONE timer

   else
   {
      bool hasEvent {false};
      long doneid {na};

      long int eventStartTime {0};
      long int eventEndTime = 0;
      cDbRow timerRow("timers");

      timerRow.clear();

      // first get and check event and channel (if set)

      int eventid = getIntFromJson(jInData, "eventid", na);
      int timerid = getIntFromJson(jInData, "id", na);
      time_t day = getIntFromJson(jInData, "day", na);
      const char* type = getStringFromJson(jInData, "type", "");

      if (eventid != na)
      {
         int unknown = yes;
         const char* channelname = "";

         useeventsDb->clear();
         useeventsDb->setValue("USEID", eventid);

         if (!selectEvent->find())
         {
            selectEvent->freeResult();
            return buildResponse(response, MHD_HTTP_NOT_FOUND, "Event '%d' not found, "
                                 "aborting request!", eventid);
         }

         eventEndTime = useeventsDb->getIntValue("STARTTIME") + useeventsDb->getIntValue("DURATION");
         eventStartTime = useeventsDb->getIntValue("STARTTIME");

         if (eventEndTime < time(0))
         {
            selectEvent->freeResult();

            return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Event '%d' finished in the past, aborting request! [%ld (%ld)]",
                                 eventid, useeventsDb->getIntValue("STARTTIME"), useeventsDb->getIntValue("DURATION"));
         }

         hasEvent = yes;

         // ---------------
         // lookup channel

         mapDb->clear();
         mapDb->setValue("CHANNELID", useeventsDb->getStrValue("CHANNELID"));

         if (selectChannelFromMap->find())
         {
            unknown = mapDb->getIntValue("UNKNOWNATVDR");
            channelname = mapDb->getStrValue("CHANNELNAME");

            if (isEmpty(channelname))
               channelname = useeventsDb->getStrValue("CHANNELID");
         }

         selectChannelFromMap->freeResult();

         if (unknown)
         {
            return buildResponse(response, MHD_HTTP_NOT_FOUND, "Channel '%s' not found or unknown for at least one VDR"
                                 ", aborting request!",
                                 useeventsDb->getStrValue("CHANNELID"));
         }

         // in case of a 'new' event based timer add it to timersdone table (if desired)

         long int manualTimer2Done;

         getParameter("epgd", "manualTimer2Done", manualTimer2Done);

         if (timerid == na && manualTimer2Done && *type != ttView)
         {
            fillDoneFromEvent(tdsTimerRequested, channelname);

            timersDoneDb->insert();
            doneid = timersDoneDb->getLastInsertId();
         }
      }

      // -----------------------------------
      // get optional data

      timerRow.setValue("ID", timerid);

      if (doneid != na)
         timerRow.setValue("DONEID", doneid);

      timerRow.setValue("SOURCE", "webif");
      timerRow.setValue("ACTIVE", yes);
      getFieldFromJson(jInData, &timerRow, "ACTIVE");

      int namingmode = getIntFromJson(jInData, "namingmode", tnmAuto);
      const char* tmplExpression = getStringFromJson(jInData, "template", "");

      if (namingmode != tnmDefault && hasEvent)
      {
         if (!ptyRecName)
         {
            ptyRecName = new Python("recording", "name");

            if (ptyRecName->init(confDir) != success)
               return buildResponse(response, MHD_HTTP_NOT_FOUND, "Init python failed, aborting request!");
         }

         if (ptyRecName->execute(useeventsDb, namingmode, tmplExpression) == success)
         {
            tell(eloInfo, "Info: The recording name (mode=%d) calculated by 'recording.py' is '%s'",
                 namingmode, ptyRecName->getResult());

            if (!isEmpty(ptyRecName->getResult()))
               timerRow.setValue("FILE", ptyRecName->getResult());
         }
      }

      timerRow.setValue("TEMPLATE", tmplExpression);
      timerRow.setValue("NAMINGMODE", namingmode);

      if (*type != ttView)
      {
         // tell("DEBUG: setting starttime of timer to %ld", getLongFromJson(jInData, "starttime", na));
         getFieldFromJson(jInData, &timerRow, "STARTTIME");
         getFieldFromJson(jInData, &timerRow, "ENDTIME");
      }
      else
      {
         day = eventStartTime;
         timerRow.setValue("STARTTIME", l2hhmm(hhmmOf(eventStartTime)));
         timerRow.setValue("ENDTIME", l2hhmm(hhmmOf(eventEndTime)));
      }

      if (day != na)
      {
         day = midnightOf(day);
         timerRow.setValue("DAY", day);
      }

      if (eventid != na)
      {
         timerRow.setValue("EVENTID", eventid);
         // timerRow.setValue("_STARTTIME", eventStartTime);
         timerRow.setValue("EVTSTARTTIME", eventStartTime);
         // timerRow.setValue("_ENDTIME", eventEndTime);
      }

      getFieldFromJson(jInData, &timerRow, "VDRUUID");

      if (timerRow.getValue("VDRUUID")->isEmpty())
         timerRow.setValue("VDRUUID", "any");              // the default

      getFieldFromJson(jInData, &timerRow, "WEEKDAYS");
      getFieldFromJson(jInData, &timerRow, "VPS");
      getFieldFromJson(jInData, &timerRow, "PRIORITY");
      getFieldFromJson(jInData, &timerRow, "LIFETIME");
      getFieldFromJson(jInData, &timerRow, "CHILDLOCK");
      getFieldFromJson(jInData, &timerRow, "WAKEUPHOURS");
      getFieldFromJson(jInData, &timerRow, "CHANNELID");
      getFieldFromJson(jInData, &timerRow, "DIRECTORY");
      getFieldFromJson(jInData, &timerRow, "TYPE");

      modifyCreateTimer(&timerRow);
   }

   triggerVdrs("TIMERJOB", "epg2vdr");

   selectEvent->freeResult();

   return buildResponse(response, MHD_HTTP_OK, "stored");
}

//***************************************************************************
// Modify Timer (copy paste from cMenuDb of epg2vdr)
//
//    - timerRow contains the new/modified values
//***************************************************************************

int cEpgHttpd::modifyCreateTimer(cDbRow* timerRow)
{
   int status = success;
   int timerid = timerRow->getIntValue("ID");
   int knownTimer = timerid != na;
   int move = no;

   connection->startTransaction();

   timerDb->clear();

   // lookup known (existing) timer

   if (knownTimer)
   {
      // timerDb->copyValues(timerRow, cDBS::ftPrimary);
      timerDb->setValue("ID", timerRow->getIntValue("ID"));

      // if (!timerDb->find())

      if (!selectTimerById->find())
      {
         connection->commit();

         tell(eloWarning, "Timer (%d) at vdr '%s' not found, aborting modify request!",
              timerid, timerDb->getStrValue("VDRUUID"));

         return fail;
      }

      // found and all values are loaded!

      // move to another vdr?

      if (!timerDb->hasValue("VDRUUID", timerRow->getStrValue("VDRUUID")))
         move = yes;

      // move to another timer type?

      if (!timerDb->hasValue("TYPE", timerRow->getStrValue("TYPE")))
         move = yes;
   }
   else
   {
      timerDb->setValue("VDRUUID", timerRow->getStrValue("VDRUUID"));
   }

   if (move)
   {
      // request 'D'elete of 'old' timer

      timerDb->setCharValue("ACTION", taDelete);
      timerDb->setValue("SOURCE", timerRow->getStrValue("SOURCE"));
      status = timerDb->update();

      // triggerVdrs("TIMERJOB", timerDb->getStrValue("VDRUUID"));

      // create new on other vdr

      timerDb->copyValues(timerRow, cDBS::ftData);          // takeover all data (possibly modified by user)

      for (const char* name : {"PRIORITY", "LIFETIME", "WAKEUPHOURS"})
         if (timerRow->isNull(name))                        // NULL isn't copied, reset to 'use default'
            timerDb->getValue(name)->setNull();

      timerDb->setValue("VDRUUID", timerRow->getStrValue("VDRUUID"));
      timerDb->setValue("ID", 0);
      timerDb->setCharValue("ACTION", taCreate);
      status += timerDb->insert();

      if (status == success)
         tell(eloInfo, "Created 'move' request for timer (%d) to '%s'", timerid, timerDb->getStrValue("VDRUUID"));
   }
   else
   {
      // create 'C'reate oder 'M'odify request ...

      timerDb->copyValues(timerRow, cDBS::ftData);

      for (const char* name : {"PRIORITY", "LIFETIME", "WAKEUPHOURS"})
         if (timerRow->isNull(name))                        // NULL isn't copied, reset to 'use default'
            timerDb->getValue(name)->setNull();

      timerDb->setCharValue("ACTION", knownTimer ? taModify : taCreate);

      if (knownTimer)
         status = timerDb->update();
      else
         status = timerDb->insert();

      if (status == success)
         tell(eloInfo, "Created '%s' request for timer (%d) at vdr '%s'",
              knownTimer ? "modify" : "create",
              timerid, timerDb->getStrValue("VDRUUID"));
   }

   connection->commit();

   // triggerVdrs("TIMERJOB", timerDb->getStrValue("VDRUUID"));

   return status;
}

//***************************************************************************
// Store Timer
//***************************************************************************

int cEpgHttpd::storeSearchTimer(json_t* jInData, json_t* response)
{
   cDbTableDef* def = searchtimerDb->getTableDef();
   int insert = yes;

   // get data

   json_t* idArray = json_object_get(jInData, "delete");

   // ---------------------------
   // delete some search timers

   if (idArray && json_is_array(idArray))
   {
      int length = json_array_size(idArray);
      int deleted = 0;
      int failed = 0;

      for (int i = 0; i < length; ++i)
      {
         json_t* obj = json_array_get(idArray, i);
         long id = json_integer_value(obj);

         searchtimerDb->clear();
         searchtimerDb->setValue("ID", id);

         if (!searchtimerDb->find())
         {
            failed++;
            // failedMsg +=
            tell(eloWarning, "Warning: Can't delete searchtimer %ld, not fount, ignoring", id);
            continue;
         }

         searchtimerDb->setValue("STATE", "D");
         searchtimerDb->update();
         deleted++;
      }

      return buildResponse(response, failed ? MHD_HTTP_CONFLICT : MHD_HTTP_OK,
                           "deleted %d searchtimer, %d failed", deleted, failed);
   }

   // get/check data

   int id = getIntFromJson(jInData, "id", na);
   const char* expression = getStringFromJson(jInData, "expression", "");
   const char* name = getStringFromJson(jInData, "name", expression);
   const char* state = getStringFromJson(jInData, "state", "");

   tell(eloInfo, "%s searchtimer%s '%s' with expression '%s'",
        *state == 'D' ? "Delete" : id == na ? "Append" : "Modify",
        id == na ? "" : std::string(" " + num2Str(id)).c_str(), name , expression);

   // web deliver name = "" instead of null if not set

   if (isEmpty(name))
      name = expression;

   if (isEmpty(expression) && *state != 'D')
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Ignoring searchtimer request without an expression!");

   searchtimerDb->clear();

   if (id != na)
   {
      searchtimerDb->setValue("ID", id);

      if (!searchtimerDb->find())
         return buildResponse(response, MHD_HTTP_NOT_FOUND, "Ignoring change request for searchtimer %d, not found!", id);

      insert = no;
   }

   if (*state == 'D')
   {
      searchtimerDb->setValue("STATE", "D");
      searchtimerDb->update();
      return buildResponse(response, MHD_HTTP_OK, "deleted");
   }

   const char* specialfields = "STATE:NAME:HITS:SOURCE:ACTIVE:SEARCHMODE:SEARCHFIELDS:NAMINGMODE:VDRUUID:MODSP:LASTRUN";

   for (int i = 0; i < def->fieldCount(); i++)
   {
      if (def->getField(i)->hasType(cDBS::ftMeta) || def->getField(i)->hasType(cDBS::ftPrimary))
         continue;

      if (strstr(specialfields, def->getField(i)->getName()))
         continue;

      getFieldFromJson(jInData, searchtimerDb->getRow(), def->getField(i)->getName());
   }

   int active = getIntFromJson(jInData, "active", yes);
   int searchmode = getIntFromJson(jInData, "searchmode", smRegexp);
   int searchfields = getIntFromJson(jInData, "searchfields", sfTitle);
   int namingmode = getIntFromJson(jInData, "namingmode", tnmAuto);
   const char* vdruuid = getStringFromJson(jInData, "vdruuid", "any");
   int nameChanged = !insert && searchtimerDb->hasValue("NAME", name);

   searchtimerDb->setValue("NAME", name);
   searchtimerDb->setValue("STATE", "");
   searchtimerDb->setValue("SOURCE", "webif");
   searchtimerDb->setValue("ACTIVE", active);
   searchtimerDb->setValue("SEARCHMODE", searchmode);
   searchtimerDb->setValue("SEARCHFIELDS", searchfields);
   searchtimerDb->setValue("NAMINGMODE", namingmode);
   searchtimerDb->setValue("VDRUUID", vdruuid);
   searchtimerDb->setValue("MODSP", time(0));
   searchtimerDb->setValue("LASTRUN", 0);                   // reset last run to force search

   // store ....

   if (insert)
      searchtimerDb->insert();
   else
      searchtimerDb->update();

   if (id != na && nameChanged)
   {
      // #TODO - update AUTOTIMERNAME in timers an timersdone ...

      timerDb->clear();
      timerDb->setValue("AUTOTIMERID", id);
      timerDb->setValue("AUTOTIMERNAME", name);
      updateTimerAName->execute();

      timersDoneDb->clear();
      timersDoneDb->setValue("AUTOTIMERID", id);
      timersDoneDb->setValue("AUTOTIMERNAME", name);
      updateDoneAName->execute();
   }

   // result

   return buildResponse(response, MHD_HTTP_OK, "stored");
}

//***************************************************************************
// Store Parameters
//***************************************************************************

int cEpgHttpd::storeParameters(json_t* jInData, json_t* response)
{
   int stored = 0;
   int failed = 0;
   int statusCode = MHD_HTTP_OK;
   bool reloadSettings {false};
   json_t* oFails = json_array();
   json_t* parameters = json_object_get(jInData, "parameters");

   if (!parameters && !json_is_array(parameters))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Error: Got unexpected json object");

   int length = json_array_size(parameters);

   // the common parameters need the right to edit the configuration, the own parameters not
   //   (checked once, 'needLogin' itself may be part of the request)

   bool configEdit = !needLogin() || (currentSession && hasUserMask(currentSession->rights, (UserMask)(umConfigEdit|umAdmin)));

   for (int i = 0; i < length; ++i)
   {
      json_t* obj = json_array_get(parameters, i);

      const char* owner = getStringFromJson(obj, "owner");
      const char* name = getStringFromJson(obj, "name");
      const char* value = getStringFromJson(obj, "value");

      if (!isEmpty(owner) && !isEmpty(name))
      {
         // critical parameters only by an admin, even without 'needLogin'

         const Parameter* definition = getDefinition(owner, name);

         if (definition && definition->admin && !isAdmin())
         {
            if (!currentSession && loginWithSession)      // session expired -> login again
               return buildResponse(response, MHD_HTTP_UNAUTHORIZED, "Rejecting request, admin login needed!");

            tell(eloWarning, "Warning: Modification of parameter '%s/%s' by user '%s' rejected, admin right needed",
                 owner, name, currentSession ? currentSession->user.c_str() : "<null>");
            json_array_append_new(oFails, json_integer(i));
            failed++;

            continue;
         }

         if (owner[0] != '@' && !configEdit)
         {
            tell(eloWarning, "Warning: Modification of parameter '%s/%s' by user '%s' rejected, insufficient rights",
                 owner, name, currentSession ? currentSession->user.c_str() : "<null>");
            json_array_append_new(oFails, json_integer(i));
            failed++;

            continue;
         }

         // Owner "@" used for 'needLogin = no'
         // If owner "@...." check user to avoid edit parameter of others ...

         if (owner[0] == '@' && strlen(owner) > 1)
         {
            if (!currentSession || strcmp(owner+1, currentSession->user.c_str()) != 0)
            {
               tell(eloWarning, "Warning: Modification of parameter '%s/%s' for other user '%s' rejected",
                    owner+1, name, currentSession ? currentSession->user.c_str() : "<null>");
               failed++;

               continue;
            }
         }

         if (!value)
         {
            tell(eloWarning, "Warning: Ignoring save request for parameter '%s/%s', missing value", owner+1, name);
            json_array_append_new(oFails, json_integer(i));
            failed++;

            continue;
         }

         if (setParameter(owner, name, value) == success)
         {
            stored++;

            // apply the eloquence immediately, here and at the epgd

            if (strcmp(owner, "epgd") == 0 && strcmp(name, "eloquence") == 0)
            {
               EpgdConfig.eloquence = Elo::stringToEloquence(value);
               tell(eloAlways, "Info: Eloquence set to '%s' => 0x%04x", value, EpgdConfig.eloquence);
               reloadSettings = true;
            }
            else if (strcmp(owner, "epgd") == 0 && (strcmp(name, "cachePath") == 0 || strcmp(name, "updateAt") == 0
                                                     || cEpgdConfig::isParameter(name)))
               reloadSettings = true;
            else if (strcmp(owner, "epgd") == 0 && strcmp(name, "hlsPath") == 0)
               loadHlsPath();
         }
         else
         {
            json_array_append_new(oFails, json_integer(i));
            failed++;
         }
      }
   }

   if (reloadSettings)
   {
      EpgdConfig.loadParameters(this, false);
      triggerEpgd(SIGURG);
   }

   // if at least one faild ..

   if (failed)
      statusCode = MHD_HTTP_CONFLICT;

   int status = buildResponse(response, statusCode, "stored %d parameters, "
                              "%d failed - see log for details", stored, failed);

   json_t* oResult = json_object_get(response, "result");

   if (failed && oResult)
      json_object_set_new(oResult, "failed", oFails);

   return status;
}

//***************************************************************************
// Store Users
//***************************************************************************

int cEpgHttpd::storeUsers(json_t* jInData, json_t* response)
{
   json_t* users = json_object_get(jInData, "users");

   if (!users && !json_is_array(users))
      return buildResponse(response, MHD_HTTP_NOT_FOUND, "Error: Got unexpected json object");

   if (!isAdmin())
      return buildResponse(response, MHD_HTTP_FORBIDDEN, "Rejecting request, "
                           "insufficient rights for user management!");

   int length = json_array_size(users);

   for (int i = 0; i < length; ++i)
   {
      json_t* obj = json_array_get(users, i);
      const char* user = getStringFromJson(obj, "user");
      const char* state = getStringFromJson(obj, "state");

      // tell(0, "STATE '%s'; USER '%s'", state, user);

      if (!isEmpty(user) && !isEmpty(state))
      {
         const char* passwd = getStringFromJson(obj, "passwd");
         int active = getIntFromJson(obj, "active");
         int rights = getIntFromJson(obj, "rights");

         userDb->clear();
         userDb->setValue("USER", user);

         // search user to collect data .. if exist

         bool insert = !userDb->find();

         if (!insert && state[0] == 'C')
         {
            tell(eloWarning, "Warning: Ignoring 'create' user request, user '%s' already exists", user);
            continue;
         }
         else if (insert && state[0] != 'C')
         {
            tell(eloWarning, "Warning: Ignoring '%s' user request, user '%s' not found", state[0] == 'D' ? "delete" : "modify", user);
            continue;
         }

         // at least one active admin has to remain

         const std::string sqlUser = connection->escapeSqlString(user);
         bool remove = state[0] == 'D';

         if (!insert && (remove || active == 0 || (rights != na && !(rights & umAdmin))))
         {
            int admins {0};
            std::string where = "active = 1 and rights & " + std::to_string(umAdmin) + " and user != '" + sqlUser + "'";

            if (userDb->countWhere(where.c_str(), admins) != success || !admins)
            {
               userDb->reset();
               return buildResponse(response, MHD_HTTP_CONFLICT, "'%s' ist der letzte aktive Admin", user);
            }
         }

         // running sessions of the user

         for (auto it = sessions.begin(); it != sessions.end(); )
         {
            bool own = currentSession == &it->second;

            if (strcasecmp(it->second.user.c_str(), user) != 0)
               ++it;
            else if (remove || active == 0 || (!isEmpty(passwd) && !own))
            {
               if (own)
                  currentSession = 0;

               it = sessions.erase(it);
            }
            else
            {
               if (rights != na)
                  it->second.rights = rights;

               ++it;
            }
         }

         if (remove)
         {
            userDb->reset();
            userDb->deleteWhere("user = '%s'", sqlUser.c_str());

            continue;
         }

         // update values

         if (!isEmpty(passwd))
            userDb->setValue("PASSWD", passwd);

         if (active != na)
            userDb->setValue("ACTIVE", active);

         if (rights != na)
            userDb->setValue("RIGHTS", rights);

         userDb->store();
         userDb->reset();

         tell(eloInfo, "%s user '%s'", insert ? "Inserted" : "Updated", user);
      }
   }

   return buildResponse(response, MHD_HTTP_OK, "stored");
}

//***************************************************************************
// mark Messages
//***************************************************************************

int cEpgHttpd::markMessages(json_t* jInData, json_t* response)
{
   json_t* idArray = json_object_get(jInData, "messages");

   // ---------------------------
   // mark messages

   if (!idArray || !json_is_array(idArray))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Error: Got unexpected json object");

   int length = json_array_size(idArray);

   for (int i = 0; i < length; ++i)
   {
      json_t* obj = json_array_get(idArray, i);
      long id = getIntFromJson(obj, "id");
      const char* state = getStringFromJson(obj, "state");

      messageDb->setValue("ID", id);

      if (messageDb->find())
      {
         messageDb->setValue("STATE", state);
         messageDb->store();
      }
   }

   return buildResponse(response, MHD_HTTP_OK, "done");
}
