/*
 * channelmap.c
 *
 * See the README file for copyright information
 *
 */

#include <string.h>
#include <jansson.h>

#include "lib/common.h"

#include "epgd.h"
#include "channelmapfile.h"

//***************************************************************************
// Load Channelmap
//***************************************************************************

int cEpgd::loadChannelmap()
{
   cChannelMapFile file(confDir);
   int count {0};

   int status = file.load();
   channelmapStamp = file.getStamp();

   if (status != success)
   {
      tell("Error: %s, channelmap not updated!", file.getError().c_str());
      return fail;
   }

   tell(eloInfo, "Loading '%s'", file.getPath().c_str());

   connection->startTransaction();

   mapDb->clear();
   cDbStatement updateFlag(mapDb);
   updateFlag.build("update %s set updflg = 'D'", mapDb->TableName());
   updateFlag.prepare();
   updateFlag.execute();

   for (const auto& line : file.getLines())
   {
      for (const auto& channel : line.channels)
      {
         updateMapRow(line.source.extid.c_str(), line.source.source.c_str(), channel.c_str(),
                      line.source.merge, line.source.vps);
         count++;
      }
   }

   updateMapOrder();
   updateMapNames();

   connection->commit();

   tell(eloInfo, "%d channel mappings read.", count);

   return success;
}

//***************************************************************************
// Reload Channelmap
//  - called on demand by the web interface, only if the file was changed
//***************************************************************************

int cEpgd::reloadChannelmap()
{
   int changes {0};
   cChannelMapFile file(confDir);

   file.load();

   if (file.getStamp() == channelmapStamp)
      return done;

   if (loadChannelmap() != success)
      return fail;

   mapDb->countWhere("updflg in ('D','I','U')", changes);
   applyChannelmapChanges();

   if (changes)
      scheduleAutoUpdate(10);          // load and merge the events of the changed channels

   return success;
}

//***************************************************************************
// Update Channel Lists
//  - store the channels offered by the providers, once a day, for the selection
//    of the external id in the web interface:
//      <cachePath>/channels-<source>.json,  { "<extid>": "<name>", ... }
//***************************************************************************

void cEpgd::updateChannelLists()
{
   for (auto loader : plugins)
   {
      const char* source = loader->getPlugin()->getSource();
      std::string path = std::string(EpgdConfig.cachePath) + "/channels-" + source + ".json";
      PluginLoader::Channels channels;

      if (doShutDown())
         return;

      if (!loader->hasChannels() || (fileExists(path.c_str()) && fileModTime(path.c_str()) > time(0) - tmeSecondsPerDay))
         continue;

      if (loader->getChannels(channels) != success || channels.empty())
      {
         tell(eloWarning, "Warning: Can't get the channel list of '%s'", source);
         continue;
      }

      json_t* list = json_object();

      for (const auto& [id, name] : channels)
         json_object_set_new(list, id.c_str(), json_string(name.c_str()));

      std::string tmp = path + ".tmp";

      if (json_dump_file(list, tmp.c_str(), JSON_INDENT(1)) != 0 || rename(tmp.c_str(), path.c_str()) != 0)
         tell("Error: Storing '%s' failed, %s", path.c_str(), strerror(errno));
      else
         tell(eloInfo, "Stored %zu channels of '%s' to '%s'", channels.size(), source, path.c_str());

      json_decref(list);
   }
}

//***************************************************************************
// Update Map Order
//  - take the order of the central channel list (if there is a released one), the
//    web interface does the same on saving the list -> here for rows added since then
//***************************************************************************

int cEpgd::updateMapOrder()
{
   long int version {0};
   int unreleased {0};
   cDbTable list(connection, "channellist");

   getParameter("epgd", "channelListVersion", version);

   if (version <= 0)
      return done;

   if (list.countWhere(("updsp > " + std::to_string(version)).c_str(), unreleased) != success || unreleased)
      return done;

   if (connection->query("update channelmap m join "
                         "(select a.channelid, (select count(1) from channellist b where b.type = 'C' and b.pos <= a.pos) n "
                         " from channellist a where a.type = 'C') l on l.channelid = m.channelid "
                         "set m.ord = l.n where not (m.ord <=> l.n)") != success)
   {
      connection->errorSql(connection, "updateMapOrder()");
      return fail;
   }

   return success;
}

//***************************************************************************
// Update Map Names
//  - name and group of new channels by the central channel list, later on they
//    are maintained by the epg2vdr master
//***************************************************************************

int cEpgd::updateMapNames()
{
   int count {0};
   cDbTable list(connection, "channellist");

   if (mapDb->countWhere("ifnull(channelname, '') = ''", count) != success || !count)
      return done;

   if (list.open() != success)
      return fail;

   cDbStatement select(&list);

   select.build("select ");
   select.bindAllOut();
   select.build(" from %s order by %s", list.TableName(), list.getField("POS")->getDbName());

   if (select.prepare() != success)
      return fail;

   std::string group;

   list.clear();

   for (int f = select.find(); f; f = select.fetch())
   {
      std::string name = notNull(list.getStrValue("NAME"), "");

      if (list.hasCharValue("TYPE", 'G'))
      {
         size_t start = name.find_first_not_of("->=*~ ");      // decoration prefix like '->', see epg2vdr
         group = start == std::string::npos ? "" : name.substr(start);
      }
      else if (!name.empty())
      {
         std::string id = connection->escapeSqlString(list.getStrValue("CHANNELID"));

         if (connection->query("update channelmap set channelname = '%s', channelgroup = '%s' "
                               "where channelid = '%s' and ifnull(channelname, '') = ''",
                               connection->escapeSqlString(name.c_str()).c_str(),
                               connection->escapeSqlString(group.c_str()).c_str(), id.c_str()) != success)
            connection->errorSql(connection, "updateMapNames()");
      }
   }

   select.freeResult();

   return success;
}

//***************************************************************************
// Update Map Row
//***************************************************************************

int cEpgd::updateMapRow(const char* extid, const char* source, const char* chan, int merge, int vps)
{
   int insert {no};
   int changed {0};

   // updflg:
   // I - insert
   // U - updated
   // S - stay unchanged
   // D - no more used -> delete

   // force id of vdr source to 0

   if (!isZero(extid) && strcmp(source, "vdr") == 0)
   {
      tell(eloInfo, "Force extid of for channel '%s' to 0, due to source 'vdr'", chan);
      extid = "0";
      merge = 0;
   }
   else if (strcmp(source, "vdr") == 0)
   {
      merge = 0;
   }
   else if (isZero(extid))
   {
      tell(eloInfo, "Ignoring config with empty external ID for channel '%s', '%s'", chan, source);
      return fail;
   }

   //

   mapDb->clear();
   mapDb->setValue("EXTERNALID", extid);
   mapDb->setValue("CHANNELID", chan);
   mapDb->setValue("SOURCE", source);

   // defaults

   mapDb->setValue("ORDER", 0);
   mapDb->setValue("VISIBLE", 3);

   // lookup

   insert = !mapDb->find();

   if (insert)
   {
      // select by channelid ...
      //   - to fill order an visible

      if (!selectMapOrdOf->find())
      {
         if (selectMaxMapOrd->find())
            mapDb->setValue("ORDER", mapDb->getIntValue("ORDER") + 1);
      }

      // visible and order was set by selectMapOrdOf

      selectMapOrdOf->freeResult();
      selectMaxMapOrd->freeResult();
   }

   // take the channel name and format from another row of this channel (if one is known),
   //  otherwise the web interface may pick a nameless row (no name, no logo)

   if (isEmpty(mapDb->getStrValue("CHANNELNAME")) || isEmpty(mapDb->getStrValue("FORMAT")))
   {
      selectMapNameOf->find();
      selectMapNameOf->freeResult();
   }

   mapDb->setValue("VPS", vps);

   if (!mapDb->hasValue("MERGE", (long)merge))
   {
      changed++;
      mapDb->setValue("MERGE", merge);
   }

   if (changed || insert)
   {
      tell(eloInfo, "Channel '%s' %s, source '%s', extid %s, merge %d",
           chan, insert ? "inserted" : "updated", source, extid, merge);

      mapDb->setValue("MERGESP", 0L);   // reset mergesp!
      mapDb->setValue("UPDFLG", insert ? "I" : "U");

      // force initial check

      if (!EpgdConfig.checkInitial)
      {
         tell(eloInfo, "At least one channelmap change detected, force initial check!");
         EpgdConfig.checkInitial = yes;
      }
   }
   else
   {
      mapDb->setValue("UPDFLG", "S");  // 'S'tay - no change
   }

   mapDb->store();
   mapDb->reset();

   return done;
}

//***************************************************************************
// Is Known Channel
//  - channel has other sources in the channelmap or is part of the central channel list
//***************************************************************************

bool cEpgd::isKnownChannel(const std::string& channelId)
{
   int count {0};
   cDbTable list(connection, "channellist");
   std::string where = "channelid = '" + connection->escapeSqlString(channelId.c_str()) + "'";

   if (mapDb->countWhere((where + " and updflg <> 'D'").c_str(), count) == success && count)
      return true;

   return list.countWhere(where.c_str(), count) == success && count;
}

//***************************************************************************
// Apply Channelmap Changes to Events
//***************************************************************************

int cEpgd::applyChannelmapChanges()
{
   connection->startTransaction();

   mapDb->clear();
   mapDb->setValue("UPDFLG", "D");

   // search matching 'I'nserted rows for all 'D'eleted rows to check if only the channelid has changed

   for (int f = selectMapByUpdFlg->find(); f; f = selectMapByUpdFlg->fetch())
   {
      std::string oldChannelId = mapDb->getStrValue("CHANNELID");

      // channel still in use, only its source was changed -> nothing to rename

      if (isKnownChannel(oldChannelId))
         continue;

      mapDb->setValue("UPDFLG", "I");

      if (selectMapByExt->find())
      {
         std::string newChannelId = mapDb->getStrValue("CHANNELID");

         tell(eloInfo, "channelid '%s' was changed to '%s'", oldChannelId.c_str(), newChannelId.c_str());

         // change the 'I'nserted row and remove the 'D'eleted row -> no further action is necessary later on

         mapDb->find();
         mapDb->setValue("UPDFLG", "S");
         mapDb->update();
         mapDb->deleteWhere("channelid = '%s' and extid = '%s' and source = '%s'",
                            oldChannelId.c_str(), mapDb->getStrValue("EXTERNALID"), mapDb->getStrValue("SOURCE"));

         // now patch tables with channelid field

         std::map<std::string, cDbTableDef*>::iterator t;

         for (t = dbDict.getFirstTableIterator(); t != dbDict.getTableEndIterator(); ++t)
         {
            cDbTableDef* td = t->second;

            if (td->hasName("CHANNELMAP"))
               continue;

            if (td->hasName("CHANNELLIST"))      // the channels of the VDRs, id and tuning data belong together
               continue;

            if (td->getField("CHANNELID", yes))
            {
               tell(eloDetail, "Table '%s' has a channelid field", td->getName());

               cDbTable* table = new cDbTable(connection, t->first.c_str());
               char* stmt;

               asprintf(&stmt, "update %s set %s = '%s' where %s = '%s'",
                        td->getName(),
                        table->getField("CHANNELID")->getDbName(), newChannelId.c_str(),
                        table->getField("CHANNELID")->getDbName(), oldChannelId.c_str());

               tell(eloInfo, "Executing '%s'", stmt);
               connection->query("%s", stmt);

               free(stmt);
               delete table;
            }
         }
      }
   }

   mapDb->clear();

   for (int f = selectAllMap->find(); f; f = selectAllMap->fetch())
   {
      char flg = mapDb->getStrValue("UpdFlg")[0];

      // remove all fileref entrys for deleted 'D', updated 'U' or inserted 'I'
      // channelmap rows

      if (flg == 'U' || flg == 'D' || flg == 'I')
      {
         tell(eloInfo, "Removing fileref and event entrys for channel '%s' "
              "(extid %s) of '%s' due to channelmap change (%c)",
              mapDb->getStrValue("CHANNELID"),
              mapDb->getStrValue("EXTERNALID"),
              mapDb->getStrValue("SOURCE"),
              flg);

         if (!isZero(mapDb->getStrValue("EXTERNALID")))
         {
            // delete coresponding fileref entrys

            fileDb->deleteWhere("extid = '%s' and source = '%s'",
                                mapDb->getStrValue("EXTERNALID"),
                                mapDb->getStrValue("SOURCE"));
         }

         // delete events

         eventsDb->deleteWhere("channelid = '%s' and source = '%s'",
                               mapDb->getStrValue("CHANNELID"),
                               mapDb->getStrValue("SOURCE"));
      }
   }

   selectAllMap->freeResult();

   // now delete wasted map entries

   mapDb->deleteWhere("updflg = 'D'");

   // done, don't apply them again

   connection->query("%s", "update channelmap set updflg = 'S' where updflg in ('I','U')");

   connection->commit();

   return done;
}
