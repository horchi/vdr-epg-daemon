/*
 * weblogo.c
 *
 * See the README file for copyright information
 *
 *  centrally maintained channel logos (tables channellogos and channellogosel)
 */

#include <openssl/evp.h>

#include <algorithm>

#include "lib/common.h"
#include "lib/json.h"

#include "httpd.h"

//***************************************************************************
// Central Logos
//  - enabled, and there is a central channel list
//***************************************************************************

bool cEpgHttpd::centralLogos()
{
   long int enabled {0};
   int count {0};

   getParameter("epgd", "channelLogos", enabled);

   if (!enabled)
      return false;

   channelListDb->countWhere("type = 'C'", count);

   return count > 0;
}

//***************************************************************************
// Load Logos
//  - logos (without the image) and selection of one or (id empty) all channels
//***************************************************************************

int cEpgHttpd::loadLogos(const char* id, std::map<std::string,ChannelLogos>& logos)
{
   const bool one = !isEmpty(id);
   cDbStatement* select = one ? selectLogosById : selectAllLogos;

   channelLogoDb->clear();

   if (one)
      channelLogoDb->setValue("CHANNELID", id);

   for (int f = select->find(); f; f = select->fetch())
   {
      cChannelLogo::Logo l;

      l.source = notNull(channelLogoDb->getStrValue("SOURCE"), "");
      l.variant = notNull(channelLogoDb->getStrValue("VARIANT"), "");
      l.format = notNull(channelLogoDb->getStrValue("FORMAT"), "");
      l.name = notNull(channelLogoDb->getStrValue("NAME"), "");
      l.channelName = notNull(channelLogoDb->getStrValue("CHANNELNAME"), "");
      l.match = channelLogoDb->getIntValue("MATCHING");
      l.updsp = channelLogoDb->getIntValue("UPDSP");

      logos[channelLogoDb->getStrValue("CHANNELID")].logos.push_back(l);
   }

   select->freeResult();

   select = one ? selectLogoSelById : selectAllLogoSel;
   channelLogoSelDb->clear();

   if (one)
      channelLogoSelDb->setValue("CHANNELID", id);

   for (int f = select->find(); f; f = select->fetch())
   {
      cChannelLogo::Selection& s = logos[channelLogoSelDb->getStrValue("CHANNELID")].selection;

      s.source = notNull(channelLogoSelDb->getStrValue("SOURCE"), "");
      s.variant = notNull(channelLogoSelDb->getStrValue("VARIANT"), "");
      s.logoName = notNull(channelLogoSelDb->getStrValue("LOGONAME"), "");
      s.channelName = notNull(channelLogoSelDb->getStrValue("CHANNELNAME"), "");
      s.updsp = channelLogoSelDb->getIntValue("UPDSP");
   }

   select->freeResult();

   return success;
}

std::string cEpgHttpd::getLogoVariant()
{
   char variant[sizeMaxParameterValue+TB] {};

   getParameter("epgd", "channelLogoVariant", variant, sizeof(variant));

   return variant;
}

//***************************************************************************
// List Name
//  - name of the channel at the central channel list
//***************************************************************************

std::string cEpgHttpd::getListName(const char* id, bool* found)
{
   std::string name;

   channelListDb->clear();
   channelListDb->setValue("CHANNELID", id);

   int f = selectListById->find();

   if (f)
      name = notNull(channelListDb->getStrValue("NAME"), "");

   if (found)
      *found = f;

   selectListById->freeResult();

   return name;
}

//***************************************************************************
// Find Central Logo
//***************************************************************************

bool cEpgHttpd::findCentralLogo(const char* id, cChannelLogo::Logo& logo, time_t& modTime)
{
   std::map<std::string,ChannelLogos> logos;

   loadLogos(id, logos);

   const ChannelLogos& c = logos[id];
   bool found {false};
   std::string name = getListName(id, &found);

   // a former channel (old recordings, done list) -> the name it had when the logo was loaded

   if (!found)
   {
      for (const auto& logo : c.logos)
      {
         if (logo.source == cChannelLogo::srcPicons)
            name = logo.channelName;
      }
   }

   const cChannelLogo::Logo* l = cChannelLogo::select(c.logos, c.selection, getLogoVariant(), name);

   if (!l)
      return false;

   logo = *l;
   modTime = std::max(l->updsp, c.selection.updsp);

   return true;
}

//***************************************************************************
// Image Of Logo
//***************************************************************************

int cEpgHttpd::centralLogoImage(const char* id, const char* source, const char* variant, MemoryStruct* data)
{
   int status {fail};

   channelLogoDb->clear();
   channelLogoDb->setValue("CHANNELID", id);
   channelLogoDb->setValue("SOURCE", source);
   channelLogoDb->setValue("VARIANT", variant);

   if (channelLogoDb->find() && !channelLogoDb->getValue("IMAGE")->isNull())
   {
      const time_t modTime = data->modTime;

      data->clear();
      data->append(channelLogoDb->getStrValue("IMAGE"), channelLogoDb->getValue("IMAGE")->getStrValueSize());
      data->modTime = modTime;
      sprintf(data->contentType, "%s", strcmp(channelLogoDb->getStrValue("FORMAT"), "svg") == 0 ? "image/svg+xml" : "image/png");
      status = success;
   }

   channelLogoDb->reset();

   return status;
}

//***************************************************************************
// Do Channel Logos
//  - all logos of the channels of the central list
//***************************************************************************

int cEpgHttpd::doChannelLogos(MHD_Connection* tcp, json_t* obj)
{
   char value[sizeMaxParameterValue+TB] {};
   long int enabled {0}, request {0}, loadedAt {0}, version {0};
   std::map<std::string,ChannelLogos> logos;
   const std::string variant = getLogoVariant();
   json_t* oChannels = json_array();
   json_t* oVariants = json_array();

   getParameter("epgd", "channelLogos", enabled);
   getParameter("epgd", "channelLogoRequest", request);
   getParameter("epgd", "channelLogoLoadedAt", loadedAt);
   getParameter("epgd", "channelLogoState", value, sizeof(value));

   for (const auto& v : cChannelLogo::variants())
      json_array_append_new(oVariants, json_string(v.c_str()));

   json_object_set_new(obj, "enabled", json_boolean(enabled));
   json_object_set_new(obj, "variant", json_string(variant.c_str()));
   json_object_set_new(obj, "variants", oVariants);
   json_object_set_new(obj, "request", json_integer(request));
   json_object_set_new(obj, "loadedat", json_integer(loadedAt));
   json_object_set_new(obj, "state", json_string(value));
   json_object_set_new(obj, "dir", json_string(getLogoDir().c_str()));

   getParameter("epgd", "channelLogoVersion", version);
   loadLogos("", logos);
   json_object_set_new(obj, "version", json_integer(version));
   json_object_set_new(obj, "unreleased", json_integer(countUnreleasedLogos(logos)));
   channelListDb->clear();

   for (int f = selectChannelList->find(); f; f = selectChannelList->fetch())
   {
      if (!channelListDb->hasCharValue("TYPE", 'C'))
         continue;

      const std::string id = notNull(channelListDb->getStrValue("CHANNELID"), "");
      const std::string name = notNull(channelListDb->getStrValue("NAME"), "");
      const ChannelLogos& c = logos[id];
      const cChannelLogo::Logo* used = cChannelLogo::select(c.logos, c.selection, variant, name);
      json_t* oChannel = json_object();
      json_t* oLogos = json_array();

      json_object_set_new(oChannel, "id", json_string(id.c_str()));
      json_object_set_new(oChannel, "name", json_string(name.c_str()));
      json_object_set_new(oChannel, "check", json_boolean(cChannelLogo::needCheck(c.logos, c.selection, name)));
      json_object_set_new(oChannel, "selected", json_boolean(!c.selection.source.empty()));
      json_object_set_new(oChannel, "variant", json_string(c.selection.variant.c_str()));     // empty -> the global one

      for (const auto& l : c.logos)
      {
         json_t* oLogo = json_object();

         json_object_set_new(oLogo, "source", json_string(l.source.c_str()));
         json_object_set_new(oLogo, "variant", json_string(l.variant.c_str()));
         json_object_set_new(oLogo, "format", json_string(l.format.c_str()));
         json_object_set_new(oLogo, "name", json_string(l.name.c_str()));
         json_object_set_new(oLogo, "match", json_boolean(l.match && l.channelName == name));
         json_object_set_new(oLogo, "updsp", json_integer(l.updsp));
         json_object_set_new(oLogo, "used", json_boolean(&l == used));
         json_array_append_new(oLogos, oLogo);
      }

      json_object_set_new(oChannel, "logos", oLogos);
      json_array_append_new(oChannels, oChannel);
   }

   selectChannelList->freeResult();
   json_object_set_new(obj, "channels", oChannels);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Select Logo
//  - store the selection of a channel, without source back to automatic
//***************************************************************************

int cEpgHttpd::selectLogo(const char* id, const char* channelName, const char* source, const char* variant)
{
   int status {success};

   channelLogoSelDb->clear();

   if (isEmpty(source))
      return channelLogoSelDb->deleteWhere("channelid = '%s'", connection->escapeSqlString(id).c_str());

   // name of the logo, to recognize changes of the repository

   std::string logoName;
   std::map<std::string,ChannelLogos> logos;

   loadLogos(id, logos);

   for (const auto& l : logos[id].logos)
   {
      if (l.source == source)
         logoName = l.name;
   }

   channelLogoSelDb->clear();
   channelLogoSelDb->setValue("CHANNELID", id);
   channelLogoSelDb->find();
   channelLogoSelDb->setValue("SOURCE", source);
   channelLogoSelDb->setValue("VARIANT", variant);
   channelLogoSelDb->setValue("LOGONAME", logoName.c_str());
   channelLogoSelDb->setValue("CHANNELNAME", channelName);
   status = channelLogoSelDb->store();
   channelLogoSelDb->reset();

   return status;
}

//***************************************************************************
// Save Channel Logos
//  { "enabled": true, "variant": "light",                                          - both optional
//    "select": [ { "id": ..., "source": "picons", "variant": "" }, ... ] }         - optional, source "" -> automatic
//***************************************************************************

int cEpgHttpd::saveChannelLogos(json_t* jInData, json_t* response)
{
   json_t* jSelect = json_object_get(jInData, "select");
   json_t* jEnabled = json_object_get(jInData, "enabled");
   const char* variant = getStringFromJson(jInData, "variant");
   const auto& variants = cChannelLogo::variants();
   int status {success};
   size_t index {0};
   json_t* o {};

   auto validVariant = [&](const char* v) { return std::find(variants.begin(), variants.end(), v) != variants.end(); };

   if ((variant && !validVariant(variant)) || (jSelect && !json_is_array(jSelect)))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Error: Got unexpected json object");

   connection->startTransaction();

   json_array_foreach(jSelect, index, o)
   {
      const char* id = getStringFromJson(o, "id", "");
      const char* source = getStringFromJson(o, "source", "");
      const char* v = getStringFromJson(o, "variant", "");
      bool found {false};
      std::string name = getListName(id, &found);

      if (!found || (!isEmpty(v) && !validVariant(v))
          || (!isEmpty(source) && strcmp(source, cChannelLogo::srcCustom) != 0 && strcmp(source, cChannelLogo::srcImport) != 0
              && strcmp(source, cChannelLogo::srcPicons) != 0))
      {
         connection->rollback();
         return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Error: Got unexpected channel '%s' or logo", id);
      }

      status += selectLogo(id, name.c_str(), source, v);
   }

   if (jEnabled)
      status += setParameter("epgd", "channelLogos", json_is_true(jEnabled) ? 1L : 0L);

   if (variant)
      status += setParameter("epgd", "channelLogoVariant", variant);

   status += logosChanged();

   if (status != success)
   {
      connection->rollback();
      return buildResponse(response, MHD_HTTP_INTERNAL_SERVER_ERROR, "Speichern der Logos fehlgeschlagen");
   }

   connection->commit();

   return buildResponse(response, MHD_HTTP_OK, "success");
}

//***************************************************************************
// Logos Changed
//  - newest change of the settings, for the modification time of the images: the
//    browser would keep its cached one if an older logo gets active again
//***************************************************************************

int cEpgHttpd::logosChanged()
{
   return setParameter("epgd", "channelLogoStamp", (long)time(0));
}

//***************************************************************************
// Store Logo
//***************************************************************************

int cEpgHttpd::storeLogo(const char* id, const char* channelName, const char* source, const char* logoName,
                         const char* format, const char* image, int size)
{
   channelLogoDb->clear();
   channelLogoDb->setValue("CHANNELID", id);
   channelLogoDb->setValue("SOURCE", source);
   channelLogoDb->setValue("VARIANT", cChannelLogo::defaultVariant);
   channelLogoDb->find();
   channelLogoDb->setValue("FORMAT", format);
   channelLogoDb->setValue("NAME", std::string(logoName).substr(0, 100).c_str());
   channelLogoDb->setValue("CHANNELNAME", channelName);
   channelLogoDb->setValue("MATCHING", 1);
   channelLogoDb->setValue("IMAGE", image, size);

   int status = channelLogoDb->store();
   channelLogoDb->reset();

   return status;
}

//***************************************************************************
// Upload Channel Logo
//  { "id": ..., "name": "<file name>", "data": "<base64>" }, without data the own logo is removed
//***************************************************************************

int cEpgHttpd::uploadChannelLogo(json_t* jInData, json_t* response)
{
   const char* id = getStringFromJson(jInData, "id", "");
   const char* file = getStringFromJson(jInData, "name", "");
   const char* encoded = getStringFromJson(jInData, "data", "");
   const size_t maxSize = channelLogoDb->getField("IMAGE")->getSize();
   size_t length = strlen(encoded);
   bool found {false};
   std::string name = getListName(id, &found);

   if (!found)
      return buildResponse(response, MHD_HTTP_NOT_FOUND, "Der Kanal ist nicht Teil der zentralen Kanalliste");

   if (!length)
   {
      int status = channelLogoDb->deleteWhere("channelid = '%s' and source = '%s'",
                                              connection->escapeSqlString(id).c_str(), cChannelLogo::srcCustom);

      status += channelLogoSelDb->deleteWhere("channelid = '%s' and source = '%s'",
                                              connection->escapeSqlString(id).c_str(), cChannelLogo::srcCustom);
      status += logosChanged();

      return status == success ? buildResponse(response, MHD_HTTP_OK, "success")
         : buildResponse(response, MHD_HTTP_INTERNAL_SERVER_ERROR, "Löschen des Logos fehlgeschlagen");
   }

   if (length % 4 || length / 4 * 3 > maxSize + 3)
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Die Datei ist zu groß, höchstens %zu KB", maxSize / 1024);

   std::string image(length / 4 * 3, '\0');
   int size = EVP_DecodeBlock((unsigned char*)&image[0], (const unsigned char*)encoded, length);

   if (size < 3)
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Ungültige Daten");

   size -= encoded[length-1] == '=' ? (encoded[length-2] == '=' ? 2 : 1) : 0;       // padding
   image.resize(size);

   const std::string format = cChannelLogo::formatOf(image.data(), image.size());

   if (format.empty())
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Nur SVG- und PNG-Dateien sind möglich");

   if (image.size() > maxSize)
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Die Datei ist zu groß, höchstens %zu KB", maxSize / 1024);

   if (format == "svg" && cChannelLogo::isActive(image.data(), image.size()))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Die SVG-Datei enthält Skripte und wird nicht übernommen");

   if (storeLogo(id, name.c_str(), cChannelLogo::srcCustom, file, format.c_str(), image.data(), image.size()) != success
       || selectLogo(id, name.c_str(), cChannelLogo::srcCustom, "") != success || logosChanged() != success)
      return buildResponse(response, MHD_HTTP_INTERNAL_SERVER_ERROR, "Speichern des Logos fehlgeschlagen");

   tell(eloInfo, "Stored own logo of channel '%s' (%zu bytes)", id, image.size());

   return buildResponse(response, MHD_HTTP_OK, "success");
}

//***************************************************************************
// Get Former Channels
//  - id and name of channels which are not part of the list but of the done list or
//    of recordings, one id may have several names
//***************************************************************************

int cEpgHttpd::getFormerChannels(std::vector<std::pair<std::string,std::string>>& channels)
{
   if (connection->query("select distinct t.channelid, t.channelname from "
                         "(select channelid, channelname from timersdone union select channelid, channelname from recordinglist) t "
                         "left join channellist c on c.channelid = t.channelid and c.type = 'C' "
                         "where c.channelid is null and t.channelid <> '' and t.channelname <> '' "
                         "order by t.channelid, t.channelname") != success)
   {
      connection->errorSql(connection, "getFormerChannels()");
      return fail;
   }

   MYSQL_RES* result = mysql_store_result(connection->getMySql());

   if (!result)
      return fail;

   while (MYSQL_ROW row = mysql_fetch_row(result))
   {
      static const std::string obsolete {" OBSOLETE"};         // appended by VDR
      std::string name = notNull(row[1], "");

      if (name.size() > obsolete.size() && name.compare(name.size() - obsolete.size(), obsolete.size(), obsolete) == 0)
         name.erase(name.size() - obsolete.size());

      channels.push_back({ notNull(row[0], ""), name });
   }

   mysql_free_result(result);

   return success;
}

//***************************************************************************
// Import Channel Logos
//  - take the logos of the logo directory, only for channels without an imported one
//***************************************************************************

int cEpgHttpd::importChannelLogos(json_t* jInData, json_t* response)
{
   const size_t maxSize = channelLogoDb->getField("IMAGE")->getSize();
   std::vector<std::pair<std::string,std::string>> channels;
   std::map<std::string,ChannelLogos> logos;
   std::set<std::string> imported;
   int count {0};
   int former {0};
   int missing {0};
   int rejected {0};

   channelListDb->clear();

   for (int f = selectChannelList->find(); f; f = selectChannelList->fetch())
   {
      if (channelListDb->hasCharValue("TYPE", 'C'))
         channels.push_back({ notNull(channelListDb->getStrValue("CHANNELID"), ""), notNull(channelListDb->getStrValue("NAME"), "") });
   }

   selectChannelList->freeResult();
   loadLogos("", logos);

   const size_t listed = channels.size();
   getFormerChannels(channels);

   for (size_t i = 0; i < channels.size(); i++)
   {
      const auto& [id, name] = channels[i];
      const bool isFormer = i >= listed;
      const auto& list = logos[id].logos;

      if (imported.count(id) || std::any_of(list.begin(), list.end(), [](const cChannelLogo::Logo& l) { return l.source == cChannelLogo::srcImport; }))
         continue;

      const std::string file = findLogo(id.c_str(), isFormer ? name : getChannelName(id.c_str()));
      MemoryStruct data;

      if (file.empty() || loadFromFile(file.c_str(), &data) != success || !data.size)
      {
         missing += !isFormer;
         continue;
      }

      const std::string format = cChannelLogo::formatOf(data.memory, data.size);

      if (format.empty() || data.size > maxSize || (format == "svg" && cChannelLogo::isActive(data.memory, data.size)))
      {
         tell(eloWarning, "Warning: Logo '%s' not imported, %s", file.c_str(), format.empty() ? "unexpected format"
              : data.size > maxSize ? "too large" : "it contains scripts");
         rejected++;
         continue;
      }

      if (storeLogo(id.c_str(), name.c_str(), cChannelLogo::srcImport, file.substr(file.rfind('/')+1).c_str(),
                    format.c_str(), data.memory, data.size) != success)
         return buildResponse(response, MHD_HTTP_INTERNAL_SERVER_ERROR, "Speichern der Logos fehlgeschlagen");

      imported.insert(id);
      count++;
      former += isFormer;
   }

   logosChanged();
   tell(eloInfo, "Imported %d channel logos (%d of former channels) of '%s', %d not found, %d rejected", count, former, getLogoDir().c_str(), missing, rejected);

   json_object_set_new(response, "imported", json_integer(count));
   json_object_set_new(response, "former", json_integer(former));
   json_object_set_new(response, "missing", json_integer(missing));
   json_object_set_new(response, "rejected", json_integer(rejected));

   return MHD_HTTP_OK;
}

//***************************************************************************
// Load Channel Logos
//  - ask the epgd to load the logos of the repository, it resets the request when it's done
//***************************************************************************

int cEpgHttpd::loadChannelLogos(json_t* jInData, json_t* response)
{
   if (setParameter("epgd", "channelLogoRequest", (long)time(0)) != success)
      return buildResponse(response, MHD_HTTP_INTERNAL_SERVER_ERROR, "Speichern fehlgeschlagen");

   if (triggerEpgd(SIGURG) != success)
   {
      setParameter("epgd", "channelLogoRequest", 0L);
      return buildResponse(response, MHD_HTTP_BAD_GATEWAY, "Der epgd ist nicht erreichbar");
   }

   return buildResponse(response, MHD_HTTP_OK, "triggered");
}

//***************************************************************************
// Count Unreleased Logos
//  - channels whose active logo differs from the released one
//***************************************************************************

int cEpgHttpd::countUnreleasedLogos(std::map<std::string,ChannelLogos>& logos)
{
   const std::string variant = getLogoVariant();
   std::map<std::string,std::string> released;
   int count {0};

   auto keyOf = [](const std::string& name, const std::string& source, const std::string& v, long updsp)
   {
      return name + "|" + source + "|" + v + "|" + std::to_string(updsp);
   };

   channelLogoRelDb->clear();

   for (int f = selectLogoRel->find(); f; f = selectLogoRel->fetch())
      released[notNull(channelLogoRelDb->getStrValue("CHANNELID"), "")] =
         keyOf(notNull(channelLogoRelDb->getStrValue("NAME"), ""), notNull(channelLogoRelDb->getStrValue("SOURCE"), ""),
               notNull(channelLogoRelDb->getStrValue("VARIANT"), ""), channelLogoRelDb->getIntValue("LOGOUPDSP"));

   selectLogoRel->freeResult();
   channelListDb->clear();

   for (int f = selectChannelList->find(); f; f = selectChannelList->fetch())
   {
      if (!channelListDb->hasCharValue("TYPE", 'C'))
         continue;

      const std::string id = notNull(channelListDb->getStrValue("CHANNELID"), "");
      const std::string name = notNull(channelListDb->getStrValue("NAME"), "");
      const ChannelLogos& c = logos[id];
      const cChannelLogo::Logo* l = cChannelLogo::select(c.logos, c.selection, variant, name);

      if (!l)
         continue;                      // a released one is counted below

      auto it = released.find(id);

      if (it == released.end() || it->second != keyOf(name, l->source, l->variant, l->updsp))
         count++;

      if (it != released.end())
         released.erase(it);
   }

   selectChannelList->freeResult();

   return count + released.size();
}

//***************************************************************************
// Release Channel Logos
//  - store the active logos for the VDRs, epg2vdr writes them if enabled for the VDR
//***************************************************************************

int cEpgHttpd::releaseChannelLogos(json_t* jInData, json_t* response)
{
   const std::string variant = getLogoVariant();
   std::map<std::string,std::string> channels;
   std::map<std::string,ChannelLogos> logos;
   long int version {0};
   int count {0};

   if (!centralLogos())
      return buildResponse(response, MHD_HTTP_CONFLICT, "Die zentrale Pflege der Logos ist ausgeschaltet");

   channelListDb->clear();

   for (int f = selectChannelList->find(); f; f = selectChannelList->fetch())
   {
      if (channelListDb->hasCharValue("TYPE", 'C'))
         channels[notNull(channelListDb->getStrValue("CHANNELID"), "")] = notNull(channelListDb->getStrValue("NAME"), "");
   }

   selectChannelList->freeResult();
   loadLogos("", logos);

   // the VDRs read version and logos in one transaction

   connection->startTransaction();

   int status = channelLogoRelDb->deleteWhere("1 = 1");

   for (const auto& [id, name] : channels)
   {
      const ChannelLogos& c = logos[id];
      const cChannelLogo::Logo* l = cChannelLogo::select(c.logos, c.selection, variant, name);
      MemoryStruct data;

      if (!l || status != success)
         continue;

      if (centralLogoImage(id.c_str(), l->source.c_str(), l->variant.c_str(), &data) != success)
      {
         status = fail;
         break;
      }

      channelLogoRelDb->clear();
      channelLogoRelDb->setValue("CHANNELID", id.c_str());
      channelLogoRelDb->setValue("NAME", name.c_str());
      channelLogoRelDb->setValue("SOURCE", l->source.c_str());
      channelLogoRelDb->setValue("VARIANT", l->variant.c_str());
      channelLogoRelDb->setValue("LOGOUPDSP", (long)l->updsp);
      channelLogoRelDb->setValue("FORMAT", l->format.c_str());
      channelLogoRelDb->setValue("IMAGE", data.memory, data.size);
      status += channelLogoRelDb->insert();
      count++;
   }

   channelLogoRelDb->reset();

   getParameter("epgd", "channelLogoVersion", version);
   version = std::max((long)time(0), version + 1);

   if (status == success && count)
      status += setParameter("epgd", "channelLogoVersion", version);

   if (status != success || !count)
   {
      connection->rollback();
      return buildResponse(response, count ? MHD_HTTP_INTERNAL_SERVER_ERROR : MHD_HTTP_CONFLICT,
                           count ? "Ausrollen der Logos fehlgeschlagen" : "Es gibt noch keine Logos");
   }

   connection->commit();
   tell(eloInfo, "Released %d channel logos, version %ld", count, version);
   triggerVdrs("LOGOS", "epg2vdr");

   json_object_set_new(response, "count", json_integer(count));

   return MHD_HTTP_OK;
}

//***************************************************************************
// Save Vdr Logos
//  { "uuid": ..., "enabled": true, "dir": "" }      - dir empty: default of epg2vdr
//***************************************************************************

int cEpgHttpd::saveVdrLogos(json_t* jInData, json_t* response)
{
   const char* uuid = getStringFromJson(jInData, "uuid", "");
   const std::string dir = getStringFromJson(jInData, "dir", "");
   const bool enabled = json_is_true(json_object_get(jInData, "enabled"));

   if (isEmpty(uuid) || strcmp(uuid, "epgd") == 0)
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Error: Got unexpected json object");

   if (!dir.empty() && (dir.size() > 200 || dir.size() < 2 || dir[0] != '/' || (dir + "/").find("/../") != std::string::npos
                        || std::any_of(dir.begin(), dir.end(), [](unsigned char c) { return c < ' '; })))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Das Verzeichnis muss ein absoluter Pfad sein");

   // only this columns, reset the version to write the logos again

   if (connection->query("update vdrs set logosync = %d, logodir = '%s', logover = 0 where uuid = '%s'", enabled ? 1 : 0,
                         connection->escapeSqlString(dir.c_str()).c_str(), connection->escapeSqlString(uuid).c_str()) != success)
   {
      connection->errorSql(connection, "saveVdrLogos()");
      return buildResponse(response, MHD_HTTP_INTERNAL_SERVER_ERROR, "Speichern fehlgeschlagen");
   }

   const char* ip {};
   int port {0};

   if (ipOfVdr(uuid, ip, port) && port > 0 && !isEmpty(ip))
      triggerVdr(std::string(ip).c_str(), port, "LOGOS", "epg2vdr");

   return buildResponse(response, MHD_HTTP_OK, "stored");
}
