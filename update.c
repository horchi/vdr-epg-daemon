/*
 * update.c
 *
 * See the README file for copyright information
 *
 */

#include "lib/python.h"

#include <dirent.h>
#include <unistd.h>
#include <inttypes.h>
#include <set>
#include <locale.h>
#include <stdio.h>
#include <signal.h>

#include "lib/curl.h"
#include "lib/searchtimer.h"
#include "lib/wol.h"

#include "epgd.h"

//***************************************************************************
// Class cEpgd
//***************************************************************************

bool cEpgd::shutdown {false};
bool cEpgd::epgTrigger {false};
bool cEpgd::searchTimerTrigger {false};
bool cEpgd::recTableFixTrigger {false};
bool cEpgd::eloquenceTrigger {false};

//***************************************************************************
// Signal Handler
//***************************************************************************

void cEpgd::triggerF(int aSignal)
{
   if (aSignal == SIGHUP)
      epgTrigger = true;

   else if (aSignal == SIGUSR1)
      searchTimerTrigger = true;

   else if (aSignal == SIGUSR2)
      recTableFixTrigger = true;

   else if (aSignal == SIGURG)
      eloquenceTrigger = true;
}

//***************************************************************************
// Class Update
//***************************************************************************

cEpgd::cEpgd()
{
   nextUpdateAt = time(0) + 10;
   search = new cSearchTimer((cFrame*)this);

   // create global cCurl instance

   cCurl::create();
   curl.init(EpgdConfig.proxy);
   curl.setSystemNotification(this);

   // registers all available EXSLT extensions (libexslt API)

   exsltRegisterAll();

   // set a locale to "" means 'reset it to the environment'
   // as defined by the ISO-C standard the locales after start are C

   // #TODO - did we have to use LC_ALL at least for strftime ?!!

   setlocale(LC_CTYPE, "");
   const char* lang = setlocale(LC_CTYPE, 0);  // 0 for query the setting

   if (lang)
   {
      tell(eloInfo, "Set locale to '%s'", lang);

      if ((strcasestr(lang, "UTF-8") != 0) || (strcasestr(lang, "UTF8") != 0))
      {
         tell(eloDetail, "detected UTF-8");
         withutf8 = yes;
      }
   }
   else
   {
      tell(eloInfo, "Info: Detecting locale setting for LC_CTYPE failed");
   }

	Python::exitGlobal();
}

cEpgd::~cEpgd()
{
   cSystemNotification::notify(evStopping);

   xsltCleanupGlobals();
   xmlCleanupParser();
   exitDb();

   delete search;

   cDbConnection::exit();

   for (auto it = plugins.begin(); it < plugins.end(); ++it)
      delete *it;

   plugins.clear();

   // destroy global cCurl instance

   curl.exit();
   cCurl::destroy();
}

//***************************************************************************
// Init
//***************************************************************************

int cEpgd::init()
{
   char* dictPath {};
   int status {success};

   // register at systems 'init' service

   cSystemNotification::notify(evReady);
   cSystemNotification::getWatchdogState(10);

   // first - prepare my uuid

   initUuid();

   // init python lib

   Python::initGlobal();

   // initialize the dictionary

   asprintf(&dictPath, "%s/epg.dat", confDir);
   dbDict.setFilterFromNameFct(toFieldFilter);

   if (dbDict.in(dictPath, ffEpgd) != success)
   {
      tell("Fatal: Dictionary not loaded, aborting!");
      return 1;
   }

   tell(eloInfo, "Starting epgd");
   tell(eloDetail, "Dictionary '%s' loaded", dictPath);
   free(dictPath);

   if (search->init(confDir) != success)
      return fail;

   // load plugins

   loadPlugins();

   // read configuration ..

   if (readConfig() != success)
      return fail;

   tell(eloDetail, "Using syslog facility '%s' (%d)", Syslog::toName(EpgdConfig.logFacility), EpgdConfig.logFacility);

   // init database ...

   cDbConnection::init();
   cDbConnection::setEncoding(withutf8 ? "utf8": "latin1"); // mysql uses latin1 for ISO8851-1
   cDbConnection::setHost(EpgdConfig.dbHost);
   cDbConnection::setPort(EpgdConfig.dbPort);
   cDbConnection::setName(EpgdConfig.dbName);
   cDbConnection::setUser(EpgdConfig.dbUser);
   cDbConnection::setPass(EpgdConfig.dbPass);
   cDbConnection::setConfPath(confDir);

   // cDbStatement::explain = EpgdConfig.eloquence & eloDebugDb;

   initPlugins();

   // open tables ..

   if ((status = initDb()) != success)
   {
      exitDb();

      // abort on fatal errors like configuration, dictionary, ...

      if (status == abrt)
         return status;
   }

   // sendTccTestMail();

   return success;
}

//***************************************************************************
// Init Uuid
//***************************************************************************

int cEpgd::initUuid()
{
   MemoryStruct data;
   char* uuidFile {};

   asprintf(&uuidFile, "%s/uuid", confDir);

   if (fileExists(uuidFile))
   {
      if (loadFromFile(uuidFile, &data) == success)
      {
         memset(EpgdConfig.uuid, 0, sizeof(EpgdConfig.uuid));
         memcpy(EpgdConfig.uuid, data.memory, min(data.size, sizeof(EpgdConfig.uuid)));
         tell(eloInfo, "Loading uuid from '%s' succeeded [%s]", uuidFile, EpgdConfig.uuid);
      }
      else
      {
         tell("Error: Load of uuid from '%s' failed, using '<unknown>' instead", uuidFile);
         sstrcpy(EpgdConfig.uuid, "<unknown>", sizeof(EpgdConfig.uuid));
      }
   }
   else
   {
      tell(eloInfo, "Initially creating uuid, storing to '%s'", uuidFile);
      sstrcpy(EpgdConfig.uuid, getUniqueId(), sizeof(EpgdConfig.uuid));
      storeToFile(uuidFile, EpgdConfig.uuid, strlen(EpgdConfig.uuid));
   }

   free(uuidFile);

   return done;
}

//***************************************************************************
// Configuration
//***************************************************************************

int cEpgd::atConfigItem(const char* Name, const char* Value)
{
   char* par {};
   char* plug = strdup(Name);

   // config for plugin ?

   if ((par = strchr(plug, '.')))
   {
      vector<PluginLoader*>::iterator it;

      *par++ = 0;

      for (it = plugins.begin(); it < plugins.end(); ++it)
      {
         Plugin* p = (*it)->getPlugin();

         if (p->hasSource(plug))
         {
            int status = p->atConfigItem(par, Value);
            free(plug);
            return status;
         }
      }

      free(plug);

      return success;
   }

   free(plug);

   // Parse setup parameters and store values. Most of them are only used to import them
   //   once to the parameters, see cEpgdConfig::loadParameters()

   if      (!strcasecmp(Name, "DbHost"))             sstrcpy(EpgdConfig.dbHost, Value, sizeof(EpgdConfig.dbHost));
   else if (!strcasecmp(Name, "DbPort"))             EpgdConfig.dbPort = atoi(Value);
   else if (!strcasecmp(Name, "DbName"))             sstrcpy(EpgdConfig.dbName, Value, sizeof(EpgdConfig.dbName));
   else if (!strcasecmp(Name, "DbUser"))             sstrcpy(EpgdConfig.dbUser, Value, sizeof(EpgdConfig.dbUser));
   else if (!strcasecmp(Name, "DbPass"))             sstrcpy(EpgdConfig.dbPass, Value, sizeof(EpgdConfig.dbPass));

   else if (!strcasecmp(Name, "EpgView"))            sstrcpy(EpgdConfig.epgView, Value, sizeof(EpgdConfig.epgView));
   else if (!strcasecmp(Name, "EpgViewWeb"))         sstrcpy(EpgdConfig.epgViewWeb, Value, sizeof(EpgdConfig.epgViewWeb));
   else if (!strcasecmp(Name, "TheTvDBView"))        sstrcpy(EpgdConfig.theTvDBView, Value, sizeof(EpgdConfig.theTvDBView));

   else if (!strcasecmp(Name, "CheckInitial"))       EpgdConfig.checkInitial = atoi(Value);
   else if (!strcasecmp(Name, "DaysInAdvance"))      EpgdConfig.days = atoi(Value);
   else if (!strcasecmp(Name, "DaysToUpdate"))       EpgdConfig.upddays = atoi(Value);
   else if (!strcasecmp(Name, "UpdateTime"))         EpgdConfig.updatetime = atoi(Value);
   else if (!strcasecmp(Name, "XmlStoreToFs"))       EpgdConfig.storeXmlToFs = atoi(Value);
   else if (!strcasecmp(Name, "UpdateThreshold"))    EpgdConfig.updateThreshold = atoi(Value);

   else if (!strcasecmp(Name, "GetEPGImages"))       EpgdConfig.getepgimages = atoi(Value);
   else if (!strcasecmp(Name, "MaxImagesPerEvent"))  EpgdConfig.maximagesperevent = atoi(Value);

   else if (!strcasecmp(Name, "SeriesUrl") || !strcasecmp(Name, "SeriesHost"))
   {
      if (const char* p = strstr(Value, "://"))
         sstrcpy(EpgdConfig.seriesUrl, p+3, sizeof(EpgdConfig.seriesUrl));
      else
         sstrcpy(EpgdConfig.seriesUrl, Value, sizeof(EpgdConfig.seriesUrl));
   }

   else if (!strcasecmp(Name, "SeriesMail"))         sstrcpy(EpgdConfig.seriesMail, Value, sizeof(EpgdConfig.seriesMail));
   else if (!strcasecmp(Name, "SeriesEnabled"))      EpgdConfig.seriesEnabled = atoi(Value);
   else if (!strcasecmp(Name, "SeriesPort"))         EpgdConfig.seriesPort = atoi(Value);
   else if (!strcasecmp(Name, "SeriesStoreToFs"))    EpgdConfig.storeSeriesToFs = atoi(Value);

   else if (!strcasecmp(Name, "CachePath"))          sstrcpy(EpgdConfig.cachePath, Value, sizeof(EpgdConfig.cachePath));

   else if (!strcasecmp(Name, "HTTPProxy"))          sstrcpy(EpgdConfig.proxy, Value, sizeof(EpgdConfig.proxy));
   else if (!strcasecmp(Name, "UserName"))           sstrcpy(EpgdConfig.proxyuser, Value, sizeof(EpgdConfig.proxyuser));
   else if (!strcasecmp(Name, "Password"))           sstrcpy(EpgdConfig.proxypwd, Value, sizeof(EpgdConfig.proxypwd));

   else if (!strcasecmp(Name, "ScrapEpg"))           EpgdConfig.scrapEpg = atoi(Value);
   else if (!strcasecmp(Name, "ScrapRecordings"))    EpgdConfig.scrapRecordings = atoi(Value);
   else if (!strcasecmp(Name, "ScrapMovieDbApiKey")) sstrcpy(EpgdConfig.scrapMovieDbApiKey, Value, sizeof(EpgdConfig.scrapMovieDbApiKey));

   else if (!strcasecmp(Name, "NetDevice"))
   {
      sstrcpy(EpgdConfig.netDevice, Value, sizeof(EpgdConfig.netDevice));
      EpgdConfig.netDeviceSet = !isEmpty(Value);
   }

   else if (!strcasecmp(Name, "HttpDevice"))         sstrcpy(EpgdConfig.httpDevice, Value, sizeof(EpgdConfig.httpDevice));
   else if (!strcasecmp(Name, "HttpPort"))           EpgdConfig.httpPort = atoi(Value);
   else if (!strcasecmp(Name, "HttpTls"))            EpgdConfig.httpUseTls = atoi(Value);

   else
      return fail;

   return success;
}

int cEpgd::checkDbDdl()
{
   int status {success};

   // ------------------------------------------
   // initially create/alter tables and indices
   // ------------------------------------------

   // tell(eloInfo, "Checking database connection ...");

   // if (connection->attachConnection() != success)
   // {
   //    tell("Fatal: Initial database connect failed, aborting");
   //    return abrt;
   // }

   std::map<std::string, cDbTableDef*>::iterator t;

   tell(eloInfo, "Checking table structure and indices ...");

   for (t = dbDict.getFirstTableIterator(); t != dbDict.getTableEndIterator(); ++t)
   {
      cDbTable* table = new cDbTable(connection, t->first.c_str());

      tell(eloInfo, "Checking table '%s'", t->first.c_str());

      if (!table->exist())
      {
         if ((status += table->createTable()) != success)
            continue;
      }
      else
      {
         cSystemNotification::startNotifyThread(20*tmeSecondsPerMinute);
         status += table->validateStructure();
         cSystemNotification::stopNotifyThread();
      }

      status += table->createIndices();

      delete table;
   }

   // connection->detachConnection();

   // if (status != success)
   //    return abrt;

   tell(eloInfo, "Checking table structure and indices succeeded");

   return status;
}

//***************************************************************************
// Init/Exit Database Connections
//***************************************************************************

cDbFieldDef changeCountDef("CHG_COUNT", "count(1)", cDBS::ffUInt, 0, cDBS::ftData);
cDbFieldDef conflictSourceDef("CONFLICT_SOURCE", "max(source)", cDBS::ffAscii, 10, cDBS::ftData);
cDbFieldDef idRangeDef("ID_RANGE", "", cDBS::ffUBigInt, 0, cDBS::ftData);
cDbFieldDef idRangeSourceDef("ID_RANGE_SOURCE", "source", cDBS::ffAscii, 10, cDBS::ftData);
cDbFieldDef mergedImageCountDef("IMG_COUNT", "count(distinct r.lfn)", cDBS::ffUInt, 0, cDBS::ftData);
cDbFieldDef maxLvDistanceDef("LV_DISTANCE", "", cDBS::ffUInt, 0, cDBS::ftData);

int cEpgd::initDb()
{
   static bool initial {true};
   int status {success};

   if (!connection)
      connection = new cDbConnection();

   // -------------------------

   if (initial)
   {
      int tries {0};

      while (connection->attachConnection() != success)
      {
         if (tries++ > 5)
         {
            tell("Fatal: Initial database connect failed #%d times, aborting", tries);
            return abrt;
         }

         tell("Error: DB connection failed, retry in 2 seconds");
         sleep(2);
      }

      vdrDb = new cDbTable(connection, "vdrs");

      if (vdrDb->exist())
      {
         // query only this column, others of the dictionary may be missing up to checkDbDdl()
         //  - never migrate if the version is unknown due to an error!

         int lastApi {0};
         int state = vdrDb->countWhere("uuid = 'epgd'", lastApi, "ifnull(max(dbapi), 0)");

         delete vdrDb;
         vdrDb = nullptr;

         if (state != success)
         {
            tell("Error: Can't detect the version of the database, aborting");
            return fail;
         }

         tell(eloInfo, "Database has version %d, expected %d", lastApi, DB_API);

         // the migration of databases older than 8 (epgd < 1.3.1, 2023) is not supported anymore
         //  - 0: no epgd entry, e.g. first start was interrupted

         if (lastApi > 0 && lastApi < 8)
         {
            tell("Fatal: Database version %d is too old, update to epgd 1.4.32 first (once started it migrates "
                 "the database) or create a new database, aborting", lastApi);
            return abrt;
         }

         // if (lastApi < 7 && migrateFromDbApi6() != success)
         //    return fail;

         // if (lastApi < 8 && migrateFromDbApi7() != success)
         //    return fail;
      }

      if ((status = checkDbDdl()) == abrt)
         return abrt;

      connection->detachConnection();
   }

   initial = false;

   // ---------------------
   // create/open tables
   // ---------------------

   vdrDb = new cDbTable(connection, "vdrs");
   if ((status = vdrDb->open()) != success) return status;

   registerMe();   // and update DB_API info at vdrs table

   mapDb = new cDbTable(connection, "channelmap");
   if ((status = mapDb->open()) != success) return status;

   fileDb = new cDbTable(connection, "fileref");
   if ((status = fileDb->open()) != success) return status;

   imageDb = new cDbTable(connection, "images");
   if ((status = imageDb->open()) != success) return status;

   imageRefDb = new cDbTable(connection, "imagerefs");
   if ((status = imageRefDb->open()) != success) return status;

   episodeDb = new cDbTable(connection, "episodes");
   if ((status = episodeDb->open()) != success) return status;

   eventsDb = new cDbTable(connection, "events");
   if ((status = eventsDb->open()) != success) return status;

   useeventsDb = new cDbTable(connection, "useevents");
   if ((status = useeventsDb->open()) != success) return status;

   compDb = new cDbTable(connection, "components");
   if ((status = compDb->open()) != success) return status;

   parameterDb = new cDbTable(connection, "parameters");
   if ((status = parameterDb->open()) != success) return status;

   channelListDb = new cDbTable(connection, "channellist");
   if ((status = channelListDb->open()) != success) return status;

   channelLogoDb = new cDbTable(connection, "channellogos");
   if ((status = channelLogoDb->open()) != success) return status;

   channelLogoSelDb = new cDbTable(connection, "channellogosel");
   if ((status = channelLogoSelDb->open()) != success) return status;

   recordingListDb = new cDbTable(connection, "recordinglist");
   if ((status = recordingListDb->open()) != success) return status;

   timerDb = new cDbTable(connection, "timers");
   if ((status = timerDb->open()) != success) return status;

   messageDb = new cDbTable(connection, "messages");
   if (messageDb->open() != success) return fail;

   if ((status = cParameters::initDb(connection)) != success)
       return status;

   loadCachePath();       // needed by the initDb() of the plugins
   EpgdConfig.loadParameters(this, true);

   // ------------------------------------
   // check if epglv/epglvr are installed

   status += connection->query("%s", "select epglv('123', '123')");
   connection->queryReset();
   status += connection->query("%s", "select epglvr('123', '123')");
   connection->queryReset();

   if (status != success)
   {
      tell("Error: Missing functions epglv/epglvr, please install first!");
      return abrt;
   }

   // ---------------------------
   // prepare statements
   // ---------------------------

   maxLvDistance.setField(&maxLvDistanceDef);

   // --------------------
   // select max(ord) from channelmap

   selectMaxMapOrd = new cDbStatement(mapDb);

   selectMaxMapOrd->build("select ");
   selectMaxMapOrd->bind("ORDER", cDBS::bndOut, "max(");
   selectMaxMapOrd->build(") from %s", mapDb->TableName());

   status += selectMaxMapOrd->prepare();

   // --------------------
   // select ord from channelmap where
   //  channelid = ?

   selectMapOrdOf = new cDbStatement(mapDb);

   selectMapOrdOf->build("select ");
   selectMapOrdOf->bind("ORDER", cDBS::bndOut);
   selectMapOrdOf->bind("VISIBLE", cDBS::bndOut, ", ");
   selectMapOrdOf->build(" from %s where ", mapDb->TableName());
   selectMapOrdOf->bind("CHANNELID", cDBS::bndIn | cDBS::bndSet);

   status += selectMapOrdOf->prepare();

   // --------------------
   // select channelname, format from channelmap where
   //  channelid = ? and channelname is not null and channelname <> '' limit 1

   selectMapNameOf = new cDbStatement(mapDb);

   selectMapNameOf->build("select ");
   selectMapNameOf->bind("CHANNELNAME", cDBS::bndOut);
   selectMapNameOf->bind("FORMAT", cDBS::bndOut, ", ");
   selectMapNameOf->build(" from %s where ", mapDb->TableName());
   selectMapNameOf->bind("CHANNELID", cDBS::bndIn | cDBS::bndSet);
   selectMapNameOf->build(" and %s is not null and %s <> '' limit 1",
                          mapDb->getField("CHANNELNAME")->getDbName(),
                          mapDb->getField("CHANNELNAME")->getDbName());

   status += selectMapNameOf->prepare();

   // ----------
   // select extid, source, updflg
   //   from channelmap

   selectAllMap = new cDbStatement(mapDb);

   selectAllMap->build("select ");
   selectAllMap->bind("EXTERNALID", cDBS::bndOut);
   selectAllMap->bind("CHANNELID", cDBS::bndOut, ", ");
   selectAllMap->bind("SOURCE", cDBS::bndOut, ", ");
   selectAllMap->bind("UPDFLG", cDBS::bndOut, ", ");
   selectAllMap->build(" from %s", mapDb->TableName());

   status += selectAllMap->prepare();

   // ----------
   // select extid, source
   //   from channelmap where
   //  updflg = ?

   selectMapByUpdFlg = new cDbStatement(mapDb);

   selectMapByUpdFlg->build("select ");
   selectMapByUpdFlg->bind("EXTERNALID", cDBS::bndOut);
   selectMapByUpdFlg->bind("CHANNELID", cDBS::bndOut, ", ");
   selectMapByUpdFlg->bind("SOURCE", cDBS::bndOut, ", ");
   selectMapByUpdFlg->build(" from %s where ", mapDb->TableName());
   selectMapByUpdFlg->bind("UPDFLG", cDBS::bndIn | cDBS::bndSet);

   status += selectMapByUpdFlg->prepare();

   // ----------
   // select channelid
   //   from channelmap where
   //  updflg = ? and externalid = ? and source = ?

   selectMapByExt = new cDbStatement(mapDb);

   selectMapByExt->build("select ");
   selectMapByExt->bind("CHANNELID", cDBS::bndOut);
   selectMapByExt->build(" from %s where ", mapDb->TableName());
   selectMapByExt->bind("UPDFLG", cDBS::bndIn | cDBS::bndSet);
   selectMapByExt->bind("EXTERNALID", cDBS::bndIn | cDBS::bndSet, " and ");
   selectMapByExt->bind("SOURCE", cDBS::bndIn | cDBS::bndSet, " and ");

   status += selectMapByExt->prepare();

   // ----------
   // update useevents u, events e
   //    set
   //      u.sub_scrseriesid = e.scrseriesid,
   //      u.sub_scrseriesepisode = e.scrseriesepisode,
   //      u.sub_scrmovieid = e.scrmovieid,
   //      u.sub_scrsp = e.scrsp
   //    where
   //      e.masterid = u.cnt_useid and
   //      e.scrsp != ifnull(u.sub_scrsp, 0) and
   //      e.scrsp >= ?

   updateScrReference = new cDbStatement(useeventsDb);

   updateScrReference->build("update %s u, %s e set ", useeventsDb->TableName(), eventsDb->TableName());
   updateScrReference->build("u.%s = e.%s", useeventsDb->getField("SCRSERIESID")->getDbName(), eventsDb->getField("SCRSERIESID")->getDbName());
   updateScrReference->build(", u.%s = e.%s", useeventsDb->getField("SCRSERIESEPISODE")->getDbName(), eventsDb->getField("SCRSERIESEPISODE")->getDbName());
   updateScrReference->build(", u.%s = e.%s", useeventsDb->getField("SCRMOVIEID")->getDbName(), eventsDb->getField("SCRMOVIEID")->getDbName());
   updateScrReference->build(", u.%s = e.%s", useeventsDb->getField("SCRSP")->getDbName(), eventsDb->getField("SCRSP")->getDbName());
   updateScrReference->build(" where ");
   updateScrReference->build("e.%s = u.%s", eventsDb->getField("MASTERID")->getDbName(), useeventsDb->getField("USEID")->getDbName());
   updateScrReference->build(" and e.%s != ifnull(u.%s, 0)", eventsDb->getField("SCRSP")->getDbName(), useeventsDb->getField("SCRSP")->getDbName());
   updateScrReference->setBindPrefix("e.");
   updateScrReference->bindCmp(0, eventsDb->getValue("SCRSP"), ">=", " and ");

   status += updateScrReference->prepare();

   // ----------
   // update events set episodecompname = ?, episodecompshortname = ?, episodecomppartname = ?, episodelang = ?
   //     where eventid = ? and channelid = ?

   updateEpisodeAtEvents = new cDbStatement(eventsDb);

   updateEpisodeAtEvents->build("update %s set ", eventsDb->TableName());
   updateEpisodeAtEvents->bind("UPDSP", cDBS::bndIn | cDBS::bndSet);
   updateEpisodeAtEvents->bind("EPISODECOMPNAME", cDBS::bndIn | cDBS::bndSet, ", ");
   updateEpisodeAtEvents->bind("EPISODECOMPSHORTNAME", cDBS::bndIn | cDBS::bndSet, ", ");
   updateEpisodeAtEvents->bind("EPISODECOMPPARTNAME", cDBS::bndIn | cDBS::bndSet, ", ");
   updateEpisodeAtEvents->bind("EPISODELANG", cDBS::bndIn | cDBS::bndSet, ", ");
   updateEpisodeAtEvents->build(", %s = null", eventsDb->getField("SCRSERIESEPISODE")->getDbName());
   updateEpisodeAtEvents->build(", %s = null", eventsDb->getField("SCRSERIESID")->getDbName());
   updateEpisodeAtEvents->build(", %s = null", eventsDb->getField("SCRSP")->getDbName());
   updateEpisodeAtEvents->build(", %s = 'Serie'", eventsDb->getField("CATEGORY")->getDbName());
   updateEpisodeAtEvents->build(" where ");
   updateEpisodeAtEvents->bind("EVENTID", cDBS::bndIn | cDBS::bndSet);
   updateEpisodeAtEvents->bind("CHANNELID", cDBS::bndIn | cDBS::bndSet, " and ");

   status += updateEpisodeAtEvents->prepare();

   // ----------
   // select eventid, compshorttext, episodecomppart, episodelang
   //   from events
   //     where comptitle = ?

   selectByCompTitle = new cDbStatement(eventsDb);

   selectByCompTitle->build("select ");
   selectByCompTitle->bind("EVENTID", cDBS::bndOut);
   selectByCompTitle->bind("CHANNELID", cDBS::bndOut, ", ");
   selectByCompTitle->bind("COMPTITLE", cDBS::bndOut, ", ");
   selectByCompTitle->bind("COMPSHORTTEXT", cDBS::bndOut, ", ");
   selectByCompTitle->bind("EPISODECOMPPARTNAME", cDBS::bndOut, ", ");
   selectByCompTitle->bind("EPISODELANG", cDBS::bndOut, ", ");
   selectByCompTitle->build(" from %s where ", eventsDb->TableName());
   selectByCompTitle->bindCmp(0, "COMPTITLE", 0, " like ");

   status += selectByCompTitle->prepare();

   //---------------------
   // select count(1) from events
   //  where source = ?
   //    and updsp > ?

   changeCount.setField(&changeCountDef);

   countDvbChanges = new cDbStatement(eventsDb);

   countDvbChanges->build("select ");
   countDvbChanges->bind(&changeCount, cDBS::bndOut);
   countDvbChanges->build(" from %s where ", eventsDb->TableName());
   countDvbChanges->bind("Source", cDBS::bndIn | cDBS::bndSet);
   countDvbChanges->bindCmp(0, "UpdSp", 0, ">", " and ");

   status += countDvbChanges->prepare();

   //---------------------
   // count the pictures of an event which are taken over from an still existing event
   //   of another source (channelmap merge 3, see mergeepg.sql)
   //
   // select count(distinct r.lfn)
   //   from imagerefs r, channelmap m, events d
   //   where r.eventid = ? and r.source != ?
   //     and m.channelid = ? and m.source = r.source and m.merge = 3
   //     and d.channelid = m.channelid and d.source = r.source
   //     and d.starttime between ? - 60 and ? + 60
   //     and (d.duration+1) / (?+1) * 100 between 50 and 200
   //     and ifnull(d.delflg, 'N') != 'Y' and d.imagecount > 0

   mergedImageCount.setField(&mergedImageCountDef);

   countMergedImages = new cDbStatement(eventsDb);

   countMergedImages->build("select ");
   countMergedImages->bind(&mergedImageCount, cDBS::bndOut);
   countMergedImages->build(" from %s r, %s m, %s d where ",
                            imageRefDb->TableName(), mapDb->TableName(), eventsDb->TableName());
   countMergedImages->bindTextFree("r.eventid = ?", eventsDb->getValue("EVENTID"));
   countMergedImages->bindTextFree(" and r.source != ?", eventsDb->getValue("SOURCE"));
   countMergedImages->bindTextFree(" and m.channelid = ?", eventsDb->getValue("CHANNELID"));
   countMergedImages->build(" and m.source = r.source and m.merge = 3");
   countMergedImages->build(" and d.channelid = m.channelid and d.source = r.source");
   countMergedImages->bindTextFree(" and d.starttime between ? - 60", eventsDb->getValue("STARTTIME"));
   countMergedImages->bindTextFree(" and ? + 60", eventsDb->getValue("STARTTIME"));
   countMergedImages->bindTextFree(" and (d.duration+1) / (? + 1) * 100 between 50 and 200", eventsDb->getValue("DURATION"));
   countMergedImages->build(" and ifnull(d.delflg, 'N') != 'Y' and d.imagecount > 0");

   status += countMergedImages->prepare();

   //---------------------
   // check if the event id is already used by another external source
   //
   // select max(source)
   //   from events
   //   where eventid = ? and source != ?
   //     and source != 'vdr' and ifnull(delflg, 'N') != 'Y'

   conflictSource.setField(&conflictSourceDef);

   selectIdConflict = new cDbStatement(eventsDb);

   selectIdConflict->build("select ");
   selectIdConflict->bind(&conflictSource, cDBS::bndOut);
   selectIdConflict->build(" from %s where ", eventsDb->TableName());
   selectIdConflict->bindTextFree("eventid = ?", eventsDb->getValue("EVENTID"));
   selectIdConflict->bindTextFree(" and source != ?", eventsDb->getValue("SOURCE"));
   selectIdConflict->build(" and source != 'vdr' and ifnull(delflg, 'N') != 'Y'");

   status += selectIdConflict->prepare();

   // --------------------
   // select max(updsp) from episodes

   selectMaxUpdSp = new cDbStatement(episodeDb);

   selectMaxUpdSp->build("select ");
   selectMaxUpdSp->bind("UPDSP", cDBS::bndOut, "max(");
   selectMaxUpdSp->build(") from %s", episodeDb->TableName());

   status += selectMaxUpdSp->prepare();

   // --------------------
   // select distinct compname, compshortname from episodes

   selectDistCompname = new cDbStatement(episodeDb);

   selectDistCompname->build("select ");
   selectDistCompname->bind("COMPNAME", cDBS::bndOut, "distinct ");
   selectDistCompname->bind("COMPSHORTNAME", cDBS::bndOut, ", ");
   selectDistCompname->build(" from %s", episodeDb->TableName());

   status += selectDistCompname->prepare();

   // --------------------
   // select comppartname, lang
   //   from episodes
   //     where compname = ?

   selectByCompName = new cDbStatement(episodeDb);

   selectByCompName->build("select ");
   selectByCompName->bind("COMPPARTNAME", cDBS::bndOut);
   selectByCompName->bind("LANG", cDBS::bndOut, ", ");
   selectByCompName->build(" from %s where ", episodeDb->TableName());
   selectByCompName->bind("COMPNAME", cDBS::bndIn | cDBS::bndSet);

   status += selectByCompName->prepare();

   // --------------------
   // select *
   //   from episodes
   //     where compname = ? and comppartname = ?

   selectByCompNames = new cDbStatement(episodeDb);
   selectByCompNames->build("select ");
   selectByCompNames->bindAllOut();
   selectByCompNames->build(" from %s where ", episodeDb->TableName());
   selectByCompNames->bind("COMPNAME", cDBS::bndIn | cDBS::bndSet);
   selectByCompNames->bind("COMPPARTNAME", cDBS::bndIn | cDBS::bndSet, " and ");

   status += selectByCompNames->prepare();

   // --------------------
   // select episodename, partname, lang
   //   from episodes
   //     where epglv(CONCAT(compname,comppartname), ?) <= ?

   selectByCompNamesCombinedLv = new cDbStatement(episodeDb);
   selectByCompNamesCombinedLv->build("select ");
   selectByCompNamesCombinedLv->bindAllOut();
   selectByCompNamesCombinedLv->build(" from %s where ", episodeDb->TableName());
   selectByCompNamesCombinedLv->bindTextFree("epglv(combinedcomp,?)", episodeDb->getValue("COMBINEDCOMP"), cDBS::bndIn);
   selectByCompNamesCombinedLv->bindTextFree(" <= ?", &maxLvDistance, cDBS::bndIn);

   status += selectByCompNamesCombinedLv->prepare();

   // --------------------
   // select episodename, partname, lang
   //   from episodes
   //     where epglv(CONCAT(compname,comppartname), ?) <= ?

   selectByCompNamesCombined = new cDbStatement(episodeDb);
   selectByCompNamesCombined->build("select ");
   selectByCompNamesCombined->bindAllOut();
   selectByCompNamesCombined->build(" from %s where ", episodeDb->TableName());
   selectByCompNamesCombined->bindTextFree("combinedcomp = ?", episodeDb->getValue("COMBINEDCOMP"), cDBS::bndIn);

   status += selectByCompNamesCombined->prepare();

   // --------------------
   // select count(1)
   //   from recordinglist
   //     where scrnew = ?

   newRecCount.setField(&changeCountDef);

   countNewRecordings = new cDbStatement(recordingListDb);
   countNewRecordings->build("select ");
   countNewRecordings->bind(&newRecCount, cDBS::bndOut);
   countNewRecordings->build(" from %s where ", recordingListDb->TableName());
   countNewRecordings->bind("SCRNEW", cDBS::bndIn | cDBS::bndSet);

   status += countNewRecordings->prepare();

   // --------------------
   // select *
   //   from recordinglist
   //     where scrnew = ?

   selectNewRecordings = new cDbStatement(recordingListDb);
   selectNewRecordings->build("select ");
   selectNewRecordings->bindAllOut();
   selectNewRecordings->build(" from %s where ", recordingListDb->TableName());
   selectNewRecordings->bind("SCRNEW", cDBS::bndIn | cDBS::bndSet);

   status += selectNewRecordings->prepare();

   // --------------------
   // select scrseriesid, scrseriesepisode, scrmovieid
   //   from events
   //     where useid = ? and channelid = ? and (series_id is not null or movie_id is not null);

   selectRecordingEvent = new cDbStatement(eventsDb);
   selectRecordingEvent->build("select ");
   selectRecordingEvent->bind("ScrSeriesId", cDBS::bndOut);
   selectRecordingEvent->bind("ScrSeriesEpisode", cDBS::bndOut, ", ");
   selectRecordingEvent->bind("ScrMovieId", cDBS::bndOut, ", ");
   selectRecordingEvent->build(" from %s where ", eventsDb->TableName());
   selectRecordingEvent->bind("MasterId", cDBS::bndIn | cDBS::bndSet);
   selectRecordingEvent->bind("ChannelId", cDBS::bndIn | cDBS::bndSet, " and ");
   selectRecordingEvent->build(" and (%s is not null or %s is not null)", eventsDb->getField("ScrSeriesId")->getDbName(),
                               eventsDb->getField("ScrMovieId")->getDbName());

   status += selectRecordingEvent->prepare();

   // --------------------
   // select scrseriesid, scrseriesepisode, scrmovieid
   //   from recordinglist
   //   where vdruuid != ?
   //     and path like ?
   //     and starttime = ?
   //     and (scrseriesid > 0 or scrmovieid > 0);

   selectRecOtherClient = new cDbStatement(recordingListDb);
   selectRecOtherClient->build("select ");
   selectRecOtherClient->bind("SCRSERIESID", cDBS::bndOut);
   selectRecOtherClient->bind("SCRSERIESEPISODE", cDBS::bndOut, ", ");
   selectRecOtherClient->bind("SCRMOVIEID", cDBS::bndOut, ", ");
   selectRecOtherClient->build(" from %s where ", recordingListDb->TableName());
   selectRecOtherClient->bindCmp(0, "VDRUUID", 0, "!=");
   selectRecOtherClient->bindCmp(0, "PATH", 0, " like ", " and ");
   selectRecOtherClient->bind("STARTTIME", cDBS::bndIn | cDBS::bndSet, " and ");
   selectRecOtherClient->build(" and (%s > 0 or %s > 0)",
                               recordingListDb->getField("SCRSERIESID")->getDbName(),
                               recordingListDb->getField("SCRMOVIEID")->getDbName());

   status += selectRecOtherClient->prepare();

   // ----------
   // select ip, svdrp from vdrs
   //   where state = 'attached'

   selectActiveVdrs = new cDbStatement(vdrDb);

   selectActiveVdrs->build("select ");
   selectActiveVdrs->bind("IP", cDBS::bndOut);
   selectActiveVdrs->bind("SVDRP", cDBS::bndOut, ", ");
   selectActiveVdrs->bind("OSD2WEBP", cDBS::bndOut, ", ");
   selectActiveVdrs->build(" from %s where state = 'attached' and svdrp > 0", vdrDb->TableName());

   status += selectActiveVdrs->prepare();

   // ----------
   // select distinct(owner) from parameters
   //   where owner like '@%';

   selectWebUsers = new cDbStatement(parameterDb);

   selectWebUsers->build("select distinct(");
   selectWebUsers->bind("OWNER", cDBS::bndOut);
   selectWebUsers->build(") from %s where %s like '@%%'",
                         parameterDb->TableName(),
                         parameterDb->getField("OWNER")->getDbName());

   status += selectWebUsers->prepare();

   // delete from timers where
   //  action = ?
   //  and updsp < ?

   cleanupTimerActions = new cDbStatement(timerDb);

   cleanupTimerActions->build("delete from %s where ", timerDb->TableName());
   cleanupTimerActions->bind("ACTION", cDBS::bndIn | cDBS::bndSet);
   cleanupTimerActions->bindCmp(0, "UPDSP", 0, "<", " and ");

   status += cleanupTimerActions->prepare();

   // select * from timers where
   //  action in (....)

   selectNotAssumedTimers = new cDbStatement(timerDb);

   selectNotAssumedTimers->build("select ");
   selectNotAssumedTimers->bindAllOut();
   selectNotAssumedTimers->build(" from %s where ", timerDb->TableName());
   selectNotAssumedTimers->build("%s in ('%c', '%c')",
                                 timerDb->getField("ACTION")->getDbName(),
                                 taCreate, taModify);

   status += selectNotAssumedTimers->prepare();

   // ----------

   if (status != success)
   {
      tell("Error: At least %d statements not prepared successfully", status*-1);
      return status;
   }

   // --------------------
   // update Channel Map

   if (loadChannelmap() == success)
      applyChannelmapChanges();

   initPluginDb();

   // --------------------------
   // procedures / views

   procMergeEpg = new cDbProcedure(connection, "mergeepg");
   status += checkProcedure("mergeepg", cDbProcedure::ptProcedure, procMergeEpg);

   status += checkProcedure("reverseepg", cDbProcedure::ptProcedure);
   status += checkProcedure("getupdflg", cDbProcedure::ptFunction);
   status += checkProcedure("getcrosslvr", cDbProcedure::ptFunction);
   status += checkProcedure("getlvrmin", cDbProcedure::ptFunction);

   // optional create user procedure ...

   if (cDbProcedure::existOnFs(confDir, "userexit"))
   {
      procUser = new cDbProcedure(connection, "userexit");
      status += checkProcedure("userexit", cDbProcedure::ptProcedure, procUser);
   }

   // ------------------
   // views ...

   status += checkView("eventsview", EpgdConfig.epgView);
   status += checkView("eventsviewplain", EpgdConfig.epgViewWeb);
   status += checkView("thetvdbview", EpgdConfig.theTvDBView);

   // search timer stuff

   if (!status)
   {
      if ((status = search->initDb()) != success)
         return status;
   }

   // scraper stuff

   if (EpgdConfig.scrapEpg || EpgdConfig.scrapRecordings)
   {
      int res = initScrapers();

      // abort on fatal errors like configuration, dictionary, ...

      if (res == abrt)
         return res;

      // epgd works without the scrapers, retry later (see checkScrapers())

      if (res != success)
      {
         if (!dbConnected())
            return fail;

         tell(eloWarning, "Warning: Init of the scrapers failed, retrying later");
      }
   }

   // force initial check on start with empty tables

   int count {0};

   eventsDb->countWhere("source != 'vdr'", count);

   if (!count)
   {
      tell(eloWarning, "Info: No external events on database, force initial check!");
      EpgdConfig.checkInitial = yes;
   }

   // wakeupVdr("920654A9-28C8-439B-97F2-F6F3A7A2C583");

   loadEloquence();

   // ----------------------------------------------------------
   // init parameter 'mergeStart' (used by merge procedure)
   //   reset it on empty useevents table

   useeventsDb->countWhere("", count);
   getParameter("epgd", "mergeStart");   // if not set -> init to default

   if (!count)
      setParameter("epgd", "mergeStart", 0L);

   // lookback

   getParameter("epgd", "lastMergeAt", lastMergeAt);

   // -----------------
   // Maintanance Mode

   if (status == success && EpgdConfig.maintanance)
   {
      time_t start = time(0);
      int mCount {0};

      cDbStatement sel(eventsDb);
      sel.build("select ");
      sel.bind("EVENTID", cDBS::bndOut);
      sel.bind("CHANNELID", cDBS::bndOut, ", ");
      sel.bind("TITLE", cDBS::bndOut, ", ");
      sel.bind("SHORTTEXT", cDBS::bndOut, ", ");
      sel.build(" from events");
      sel.prepare();

      cDbStatement upd(eventsDb);
      upd.build("update events set ");
      upd.bind("COMPTITLE", cDBS::bndIn | cDBS::bndSet);
      upd.bind("COMPSHORTTEXT", cDBS::bndIn | cDBS::bndSet, ", ");
      upd.build(" where ");
      upd.bind("EVENTID", cDBS::bndIn | cDBS::bndSet);
      upd.bind("CHANNELID", cDBS::bndIn | cDBS::bndSet, " and ");
      upd.prepare();

      connection->startTransaction();

      for (int f = sel.find(); f; f = sel.fetch())
      {
         std::string comp;

         tell(eloInfo, "Update comp of %" PRId64 "in 'Maintanance Mode'", eventsDb->getBigintValue("EVENTID"));

         if (!eventsDb->isNull("TITLE"))
         {
            comp = eventsDb->getStrValue("Title");
            prepareCompressed(comp);
            eventsDb->setValue("COMPTITLE", comp.c_str());
         }

         if (!eventsDb->isNull("SHORTTEXT"))
         {
            comp = eventsDb->getStrValue("SHORTTEXT");
            prepareCompressed(comp);
            eventsDb->setValue("COMPSHORTTEXT", comp.c_str());
         }

         upd.execute();
         mCount++;
      }

      connection->commit();

      tell(eloInfo, "Info: Updated %d events in %ld seconds", mCount, time(0) - start);
      upd.freeResult();
      sel.freeResult();
      exitDb();
      exit(1);
   }

   return status;
}

int cEpgd::exitDb()
{
   exitPluginDb();
   exitScrapers();

   search->exitDb();
   cParameters::exitDb();

   delete selectMaxMapOrd;           selectMaxMapOrd = nullptr;
   delete selectMapOrdOf;            selectMapOrdOf = nullptr;
   delete selectMapNameOf;           selectMapNameOf = nullptr;
   delete selectAllMap;              selectAllMap = nullptr;
   delete selectMapByUpdFlg;         selectMapByUpdFlg = nullptr;
   delete selectMapByExt;            selectMapByExt = nullptr;
   delete selectByCompTitle;         selectByCompTitle = nullptr;
   delete selectMaxUpdSp;            selectMaxUpdSp = nullptr;
   delete selectDistCompname;        selectDistCompname = nullptr;
   delete selectByCompName;          selectByCompName = nullptr;
   delete selectByCompNames;         selectByCompNames = nullptr;
   delete selectByCompNamesCombined; selectByCompNamesCombined = nullptr;
   delete selectByCompNamesCombinedLv; selectByCompNamesCombinedLv = nullptr;
   delete updateEpisodeAtEvents;     updateEpisodeAtEvents = nullptr;
   delete updateScrReference;        updateScrReference = nullptr;
   delete countDvbChanges;           countDvbChanges = nullptr;
   delete selectNewRecordings;       selectNewRecordings = nullptr;
   delete countNewRecordings;        countNewRecordings = nullptr;
   delete selectRecordingEvent;      selectRecordingEvent = nullptr;
   delete selectRecOtherClient;      selectRecOtherClient = nullptr;
   delete selectActiveVdrs;          selectActiveVdrs = nullptr;
   delete selectWebUsers;            selectWebUsers = nullptr;
   delete cleanupTimerActions;       cleanupTimerActions = nullptr;
   delete selectNotAssumedTimers;    selectNotAssumedTimers = nullptr;
   delete countMergedImages;         countMergedImages = nullptr;
   delete selectIdConflict;          selectIdConflict = nullptr;
   eventIdOffsets.clear();

   delete procMergeEpg;              procMergeEpg = nullptr;
   delete procUser;                  procUser = nullptr;

   delete eventsDb;                  eventsDb = nullptr;
   delete useeventsDb;               useeventsDb = nullptr;
   delete fileDb;                    fileDb = nullptr;
   delete imageRefDb;                imageRefDb = nullptr;
   delete imageDb;                   imageDb = nullptr;
   delete episodeDb;                 episodeDb = nullptr;
   delete mapDb;                     mapDb = nullptr;
   delete vdrDb;                     vdrDb = nullptr;
   delete compDb;                    compDb = nullptr;
   delete parameterDb;               parameterDb = nullptr;
   delete recordingListDb;           recordingListDb = nullptr;
   delete timerDb;                   timerDb = nullptr;
   delete messageDb;                 messageDb = nullptr;
   delete channelListDb;             channelListDb = nullptr;
   delete channelLogoDb;             channelLogoDb = nullptr;
   delete channelLogoSelDb;          channelLogoSelDb = nullptr;

   delete connection; connection = nullptr;

   return done;
}

#if 0    // old migrations, see initDb()

//***************************************************************************
// Migrate From DB API 6
//***************************************************************************

int cEpgd::migrateFromDbApi6()
{
   int status {success};

   imageRefDb = new cDbTable(connection, "imagerefs");
   if ((status = imageRefDb->open()) != success) return status;

   tell(eloInfo, "Migration of table '%s' from version <= 6 ...", imageRefDb->TableName());

   cDbStatement* select = new cDbStatement(imageRefDb);

   select->build("update %s set imagenamefs = imagename where imagenamefs is null",
                 imageRefDb->TableName());

   status += select->prepare();

   if (status == success)
      select->execute();

   tell(eloInfo, "... done");

   delete select;
   delete imageRefDb; imageRefDb = nullptr;

   return status;
}

//***************************************************************************
// Migrate From DB API 7
//***************************************************************************

int cEpgd::migrateFromDbApi7()
{
   tell(eloInfo, "Migration of series tables from version < 8 ...");

   if (connection->attachConnection() != success)
   {
      tell("Fatal: Initial database connect failed, aborting");
      return abrt;
   }

   connection->query("truncate table series");
   connection->queryReset();

   connection->query("truncate table series_episode");
   connection->queryReset();

   connection->query("truncate table series_actor");
   connection->queryReset();

   connection->query("drop table series_media");
   connection->queryReset();

   connection->query("update events set scrseriesid = null, scrseriesepisode = null, scrsp = null where scrseriesid is not null");
   connection->queryReset();

   if (cParameters::initDb(connection) == success)
   {
      setParameter("epgd", "lastTvDvScrap", (long)0);
      cParameters::exitDb();
   }

   connection->detachConnection();

   return success;
}

#endif

//***************************************************************************
// Helper
//***************************************************************************

int startWith(const char* buf, const char* token)
{
   return strncmp(buf, token, strlen(token)) == 0;
}

const char* endOf(const char* buf, const char* token)
{
   if (strncmp(buf, token, strlen(token)) == 0)
      return buf + strlen(token);
   return 0;
}

const char* getLine(const char* buf, const char* startChar = nullptr, const char* endChar = nullptr)
{
   static char line[100+TB] {};
   const char* p {};
   int len = strlen(buf);

   if (startChar && strchr(buf, *startChar))
   {
      buf = strchr(buf, *startChar);
      len = strlen(buf);
   }

   if ((p = strchr(buf, '\n')))
      len = p - buf;

   if (endChar && (p = strchr(buf, *endChar)))
      len = p - buf;

   if (len > 100)
      len = 100;

   sprintf(line, "%.*s", len, buf);

   return line;
}

//***************************************************************************
// Try Fill Empty Rec Table Fields
//***************************************************************************

int cEpgd::tryFillEmptyRecTableFields()
{
   int status {success};

   recTableFixTrigger = false;

   tell(eloInfo, "tryFillEmptyRecTableFields ...");

   cDbStatement* select = new cDbStatement(recordingListDb);
   select->build("select ");
   select->bindAllOut();
   select->build(" from %s", recordingListDb->TableName());
   status += select->prepare();

   if (status == success)
   {
      for (int f = select->find(); f; f = select->fetch())
      {
         const char* description = recordingListDb->getStrValue("DESCRIPTION");
         const char* p {description};

         while (true)
         {
            const char* s {};

            if ((s = endOf(p, "Actor: ")) && recordingListDb->getValue("ACTOR")->isEmpty())
               recordingListDb->setValue("ACTOR", getLine(s));
            else if ((s = endOf(p, "Audio: ")) && recordingListDb->getValue("AUDIO")->isEmpty())
               recordingListDb->setValue("AUDIO", getLine(s));
            else if ((s = endOf(p, "Kategorie: ")) && recordingListDb->getValue("CATEGORY")->isEmpty())
               recordingListDb->setValue("CATEGORY", getLine(s));
            else if ((s = endOf(p, "Genre: ")) && recordingListDb->getValue("GENRE")->isEmpty())
               recordingListDb->setValue("GENRE", getLine(s));
            else if ((s = endOf(p, "Land: ")) && recordingListDb->getValue("COUNTRY")->isEmpty())
               recordingListDb->setValue("COUNTRY", getLine(s));
            else if (endOf(p, "Jahr: ") && recordingListDb->getValue("YEAR")->isEmpty())
            {
               // #TODO don't work
               //  Examples:  select flags, year, title, genre, category, description from recordinglist  where description like '%Jahr: 2014[%';
               // recordingListDb->setValue("YEAR", getLine(s, 0, "["));
               // if ((strchr(getLine(s, 0, "["), '[')) && recordingListDb->getValue("FLAGS")->isEmpty())
               //    recordingListDb->setValue("FLAGS", getLine(s, "["));
            }
            else if ((s = endOf(p, "Flags: ")) && recordingListDb->getValue("FLAGS")->isEmpty())
               recordingListDb->setValue("FLAGS", getLine(s));
            else if ((s = endOf(p, "Kamera: ")) && recordingListDb->getValue("CAMERA")->isEmpty())
               recordingListDb->setValue("CAMERA", getLine(s));
            else if ((s = endOf(p, "Musik: ")) && recordingListDb->getValue("MUSIC")->isEmpty())
               recordingListDb->setValue("MUSIC", getLine(s));
            else if (endOf(p, "TagesTipp") && recordingListDb->getValue("TIPP")->isEmpty())
               recordingListDb->setValue("TIPP", "TagesTipp");
            else if (endOf(p, "Tagestipp") && recordingListDb->getValue("TIPP")->isEmpty())
               recordingListDb->setValue("TIPP", "TagesTipp");
            else if (endOf(p, "TopTipp") && recordingListDb->getValue("TIPP")->isEmpty())
               recordingListDb->setValue("TIPP", "TopTipp");
            else if (endOf(p, "Toptipp") && recordingListDb->getValue("TIPP")->isEmpty())
               recordingListDb->setValue("TIPP", "TopTipp");
            else if (endOf(p, "Tipp") && recordingListDb->getValue("TIPP")->isEmpty())
               recordingListDb->setValue("TIPP", "Tipp");
            else if ((s = endOf(p, "Bewertung: ")) && recordingListDb->getValue("RATING")->isEmpty())
               recordingListDb->setValue("RATING", getLine(s));

            if (!(p = strchr(p, '\n')) || !*(p++))
               break;
         }

         recordingListDb->update();
      }
   }

   tell(eloInfo, "... done");

   delete select;

   return status;
}

//***************************************************************************
// Check Function
//***************************************************************************

int cEpgd::checkProcedure(const char* name, cDBS::ProcType type, cDbProcedure* fp)
{
   char* file {};
   char* param {};
   int status {success};
   md5Buf md5New {};
   cDbProcedure* p {};

   asprintf(&file, "%s.sql", name);

   if (createMd5OfFile(confDir, file, md5New) != success)
   {
      tell("Error: Can't access procedure '%s/%s'", confDir, file);
      free(file);
      return fail;
   }

   asprintf(&param, "%s.md5", name);
   p = fp ? fp : new cDbProcedure(connection, name, type);

   if (!connection || !connection->getMySql())
      return fail;

   if (p->created())
   {
      char md5[100+TB] {};
      getParameter("epgd", param, md5, sizeof(md5));

      if (strcmp(md5, (const char*)md5New) != 0)          // drop if changed
         p->drop();
   }

   if (!p->created())
   {
      status = p->create(confDir);
      setParameter("epgd", param, (const char*)md5New);
   }

   free(file);
   free(param);

   if (!fp)
      delete p;

   return status;
}

//***************************************************************************
// Check View
//***************************************************************************

int cEpgd::checkView(const char* name, const char* file)
{
   int status {success};
   md5Buf md5New {};
   char* param {};

   // create/check view

   cDbView view(connection, name);

   asprintf(&param, "%s.md5", name);

   if (createMd5OfFile(confDir, file, md5New) != success)
   {
      tell("Error: Can't access view '%s/%s'", confDir, file);
      status = fail;
   }

   if (status == success)
   {
      if (view.exist())
      {
         char md5[100+TB] {};
         getParameter("epgd", param, md5, sizeof(md5));

         if (strcmp(md5, (const char*)md5New) != 0)          // drop if changed
            view.drop();
      }

      if (!view.exist())
      {
         status += view.create(confDir, file);
         setParameter("epgd", param, (const char*)md5New);
      }
   }

   free(param);

   return status;
}

//***************************************************************************
// Register Me
//***************************************************************************

int cEpgd::registerMe()
{
   char* v {};

   if (!dbConnected())
      return fail;

   // -------------------------------------------
   // register me to the clients table

   asprintf(&v, "epgd %s (%s)", VERSION, VERSION_DATE);

   vdrDb->clear();
   vdrDb->setValue("UUID", "epgd");
   vdrDb->find();

   vdrDb->setValue("IP", getIpOf(EpgdConfig.netDevice));
   vdrDb->setValue("NAME", getHostName());
   vdrDb->setValue("DBAPI", DB_API);
   vdrDb->setValue("VERSION", v);
   vdrDb->setValue("MASTER", "-");
   vdrDb->setValue("PID", getpid());
   vdrDb->store();

   setState(Es::esInit);

   free(v);

   return dbConnected() ? success : fail;
}

//***************************************************************************
// Set State
//***************************************************************************

void cEpgd::setState(Es::State state, time_t lastUpdate, int silent)
{
   static Es::State actualState = Es::esUnknown;

   if (!dbConnected())
      return;

   if (actualState != state)
   {
      if (!silent)
         tell(eloInfo, "State now '%s'", Es::toName(state));

      vdrDb->clear();
      vdrDb->setValue("UUID", "EPGD");
      vdrDb->find();
      vdrDb->setValue("STATE", Es::toName(state));
      vdrDb->setValue("NextUpdate", nextUpdateAt);

      if (lastUpdate)
         vdrDb->setValue("LastUpdate", lastUpdate);

      if (actualState == Es::esBusyMatch && state == Es::esStandby)
         vdrDb->setValue("LastMerge", time(0));

      vdrDb->store();

      // inform clients about state change

      actualState = state;
      triggerVdrs("STATE", "epg2vdr", Es::toName(actualState));

      if (actualState >= Es::esBusy && actualState <= Es::esBusyScraping)
         sleep(2);      // wait until vdrs detecting the busy state
   }
}

//***************************************************************************
// Load Plugins
//***************************************************************************

int cEpgd::loadPlugins()
{
   DIR* dir {};
   dirent* dp {};

   if (!(dir = opendir(EpgdConfig.pluginPath)))
   {
      tell("Error: Opening plugin directory '%s' failed, %s", EpgdConfig.pluginPath, strerror(errno));
      return fail;
   }

   while ((dp = readdir(dir)))
   {
      if (strncmp(dp->d_name, "libepgd-", 8) == 0 && strstr(dp->d_name, ".so"))
      {
         char* path {};

         asprintf(&path, "%s/%s", EpgdConfig.pluginPath, dp->d_name);
         PluginLoader* pl = new PluginLoader(path);
         free(path);

         if (pl->load() != success)
         {
            delete pl;
            continue;
         }

         plugins.push_back(pl);
      }
   }

   closedir(dir);

   return success;
}

int cEpgd::initPlugins()
{
   vector<PluginLoader*>::iterator it;

   for (it = plugins.begin(); it < plugins.end(); ++it)
      (*it)->getPlugin()->init(this, withutf8);

   return done;
}

int cEpgd::initPluginDb()
{
   vector<PluginLoader*>::iterator it;

   for (it = plugins.begin(); it < plugins.end(); ++it)
      (*it)->getPlugin()->initDb();

   return done;
}

int cEpgd::exitPluginDb()
{
   vector<PluginLoader*>::iterator it;

   for (it = plugins.begin(); it < plugins.end(); ++it)
      (*it)->getPlugin()->exitDb();

   return done;
}

//***************************************************************************
// Calc Next Update
//  - without 'updateAt' UpdateTime hours after now
//  - else daily at this time and every UpdateTime hours after it
//***************************************************************************

time_t cEpgd::calcNextUpdate(time_t now)
{
   time_t interval = EpgdConfig.updatetime * tmeSecondsPerHour;

   if (updateAtMinute == na)
      return now + interval;

   auto dailyAt = [&](int day)
   {
      struct tm tm {};

      localtime_r(&now, &tm);
      tm.tm_mday += day;
      tm.tm_hour = updateAtMinute / 60;
      tm.tm_min = updateAtMinute % 60;
      tm.tm_sec = 0;
      tm.tm_isdst = -1;

      return mktime(&tm);
   };

   time_t last = dailyAt(0);
   time_t next = dailyAt(1);

   if (last > now)
   {
      next = last;
      last = dailyAt(-1);
   }

   if (interval <= 0 || interval >= tmeSecondsPerDay)
      return next;

   // the runs in between, not less than one hour before the daily one

   time_t between = last + ((now - last) / interval + 1) * interval;

   return between <= next - tmeSecondsPerHour ? between : next;
}

//***************************************************************************
// Schedule Auto Update
//***************************************************************************

void cEpgd::scheduleAutoUpdate(int wait)
{
   if (wait)
      nextUpdateAt = time(0) + wait;
   else
      nextUpdateAt = calcNextUpdate(time(0));

   if ((nextUpdateAt-time(0))/60 < 1)
      tell(eloInfo, "Scheduled next update in %ld second(s)",
           nextUpdateAt-time(0));
   else if ((nextUpdateAt-time(0))/60/60 < 1)
      tell(eloInfo, "Scheduled next update in %ld minute(s)",
           (nextUpdateAt-time(0))/60);
   else
      tell(eloInfo, "Scheduled next update in %ld hour(s)",
           (nextUpdateAt-time(0))/60/60);
}

//***************************************************************************
// Loop
//***************************************************************************

void cEpgd::loop()
{
   time_t lastCheckAt {0};
   time_t lastUpdCheckAt {0};
   time_t lastRecCheckAt {0};
   time_t lastTccCheckAt {0};
   time_t lastWakeupCheckAt {0};
   time_t lastChannelListCheckAt {0};
   time_t lastScraperCheckAt {time(0)};

   shutdown = false;

   // the process was forked after the init, store the actual pid - the web interface sends its signals to it

   registerMe();

   // on checkInitial run 10 seconds after start

   loadUpdateAt();
   scheduleAutoUpdate(EpgdConfig.checkInitial ? 10 : 0);

   if (scrapAndExit)
   {
      scrapNewEvents();
      return ;
   }

   while (!doShutDown())
   {
      setState(Es::esStandby);

      // wait for update and perform meanwhile actions

      while (!epgTrigger && !doShutDown() && nextUpdateAt > time(0))
      {
         sleep(1);
         cSystemNotification::check();

         if (lastCheckAt < time(0) - 60)
         {
            // check active vdrs every 60 seconds
            //   and reset if they are silent over 5 minutes

            lastCheckAt = time(0);

            if (checkConnection() != success)
               continue;

            connection->query("%s", "update vdrs set"
                              " state = 'crashed', master = 'n'"
                              " where state = 'attached'"
                              " and from_unixtime(updsp) < (now() - interval 5 minute);");


            connection->query(" update timers set"
                              " state = 'F', action = 'A', info = 'cleanuped'"
                              " where (state = 'R' or state = 'P')"
                              " and from_unixtime(_endtime) < (now() - interval 5 minute);");

            connection->commit();
         }

         if (!dbConnected())
            continue;

         // parameters or channelmap changed by the webif

         if (eloquenceTrigger)
         {
            eloquenceTrigger = false;
            loadEloquence();
            loadCachePath();
            reloadSettings();
            reloadChannelmap();
            updateChannelLogos();
         }

         // all 15 minutes perform timer conflict check

         if (!doShutDown() && lastTccCheckAt < time(0) - 15*tmeSecondsPerMinute)
         {
            std::string mailBody;

            lastTccCheckAt = time(0);

            if (search->checkTimerConflicts(mailBody) > 0)
               sendTccMail(mailBody);
         }

         // all 5 minutes check the 'not assumed' timers, wakeup their VDR if necessary

         if (!doShutDown() && lastWakeupCheckAt < time(0) - 5*tmeSecondsPerMinute)
         {
            lastWakeupCheckAt = time(0);
            wakeupVdrsForTimers();
         }

         // hourly check if the channel lists of the providers are outdated

         if (!doShutDown() && lastChannelListCheckAt < time(0) - tmeSecondsPerHour)
         {
            lastChannelListCheckAt = time(0);
            updateChannelLists();
            updateChannelLogos();
         }

         // --------

         // all 15 minutes retry the init of the scrapers if they are missing

         if (!doShutDown() && lastScraperCheckAt < time(0) - 15*tmeSecondsPerMinute)
         {
            lastScraperCheckAt = time(0);
            checkScrapers();
         }

         // check all 30 seconds if new 'recordings' are in db

         if (!doShutDown() && tvdbManager && lastRecCheckAt < time(0) - 30 && nextUpdateAt > time(0) + 30 && EpgdConfig.scrapRecordings)
         {
            lastRecCheckAt = time(0);

            // check if we need a recording scrap

            recordingListDb->clear();
            recordingListDb->setValue("SCRNEW", 1);
            countNewRecordings->execute();

            // if more than x new recordings pending ...

            if (newRecCount.getIntValue() >= 1)
            {
               setState(Es::esBusyScraping, 0, no);

               if (!doShutDown())
                  scrapNewRecordings(newRecCount.getIntValue());

               setState(Es::esStandby, 0, no);
               triggerVdrs("UPDREC", "osd2web");
            }

            countNewRecordings->freeResult();
         }

         // check all 30 seconds if we need a mergeepg call

         if (!doShutDown() && lastUpdCheckAt < time(0) - 30 && nextUpdateAt > time(0) + 30)
         {
            lastUpdCheckAt = time(0);

            // check if we need a merge

            eventsDb->clear();
            eventsDb->setValue("SOURCE", "vdr");
            eventsDb->setValue("UPDSP", lastMergeAt);
            countDvbChanges->execute();

            // if more than x DVB updates pending call mergeepg

            if (changeCount.getIntValue() > EpgdConfig.updateThreshold)
            {
               setState(Es::esBusyMatch, 0, no);

               if (!doShutDown())
               {
                  uint64_t start = cMyTimeMs::Now();

                  connection->startTransaction();

                  cSystemNotification::startNotifyThread(5*tmeSecondsPerMinute);
                  procMergeEpg->call(eloInfo);
                  cSystemNotification::stopNotifyThread();

                  connection->commit();

                  tell(eloInfo, "%ld DVB pending, mergeepg done after %s",
                       changeCount.getIntValue(), ms2Dur(cMyTimeMs::Now()-start).c_str());

                  lastMergeAt = time(0);
                  setParameter("epgd", "lastMergeAt", lastMergeAt);

                  // check searchtimer due to events have changed!

                  updateSearchTimers(yes, "events changed");
               }

               setState(Es::esStandby, 0, no);
            }

            countDvbChanges->freeResult();
         }

         // check searchtimer if searchtimer-table modified

         if (search->modified() || searchTimerTrigger)
            updateSearchTimers(searchTimerTrigger, searchTimerTrigger ? "triggered by user" : "search timer changed");

         if (recTableFixTrigger)
            tryFillEmptyRecTableFields();

         // print sql statistic for statement debugging

         if (EpgdConfig.eloquence & eloDebug2)
            connection->showStat("merge/rec-scrap");
      }

      epgTrigger = false;                      // reset SIGHUB trigger

      if (doShutDown())
         break;

      // database connection established ?

      if (checkConnection() != success)
      {
         nextUpdateAt = time(0) + 10;
         continue;
      }

      // the real work ...

      setState(Es::esBusyEvents);

      if (!doShutDown())
         if (cleanupEvents() != success)        // cleanup event and fileref table
            continue;

      if (!doShutDown())
         if (cleanupBefore() != success)        // cleanup plugins
            continue;

      if (!doShutDown())
         if (update() != success)               // update epg data
            continue;

      if (!doShutDown())
         updateEpisodes();                      // update constabel episodes

      if (!doShutDown())
         evaluateEpisodes();

      if (!doShutDown())
         markChangedEpisodeRecordings();        // scrap recordings again if their constabel data changed

      if (!doShutDown() && procUser)            // call user procedure if defined
         procUser->call();

      if (!doShutDown())
      {
         cSystemNotification::startNotifyThread(5*tmeSecondsPerMinute);
         procMergeEpg->call();
         cSystemNotification::stopNotifyThread();
      }

      lastUpdateAt = time(0);
      setState(Es::esBusyImages, lastUpdateAt);

      if (!dbConnected())
         continue;

      if (!doShutDown())
         if (cleanupPictures() != success)      // cleanup pictures
            continue;

      if (!doShutDown())
         if (getPictures() != success)          // get pictures
            continue;

      if (!doShutDown())
         if (cleanupAfter() != success)         // cleanup plugins
            continue;

      if (!doShutDown())
         if (updateSearchTimers(yes, "external epg update") != success)  // process searchtimer after epg update
            continue;

      if (!doShutDown() && EpgdConfig.scrapEpg)
      {
         setState(Es::esBusyScraping);
         checkScrapers();

         if (!doShutDown())
            if (scrapNewEvents() != success)    // scrap new events
               continue;
      }

      if (!doShutDown() && (EpgdConfig.scrapEpg || EpgdConfig.scrapRecordings))
         if (cleanupSeriesAndMovies() != success)  // cleanup scraped movies and series
            continue;

      if (dbConnected())
         scheduleAutoUpdate();

      setState(Es::esStandby, time(0));

      if (EpgdConfig.eloquence & eloDebug2)
         connection->showStat("main loop");
   }

   setState(Es::esStopped);
}

//***************************************************************************
// Load Eloquence
//***************************************************************************

void cEpgd::loadEloquence()
{
   char elo[sizeMaxParameterValue+TB] {};
   getParameter("epgd", "eloquence", elo, sizeof(elo));
   EpgdConfig.eloquence = Elo::stringToEloquence(elo);

   if (EpgdConfig.argEloquence != (Eloquence)na)
   {
      EpgdConfig.eloquence = EpgdConfig.argEloquence;
      EpgdConfig.argEloquence = (Eloquence)na;
   }

   tell(eloAlways, "Info: Eloquence set to '%s' => 0x%04x", elo, EpgdConfig.eloquence);
}

//***************************************************************************
// Load Cache Path
//  - parameter 'cachePath' or, if empty, the path of the epgd.conf
//***************************************************************************

void cEpgd::loadCachePath()
{
   static const std::string confPath {EpgdConfig.cachePath};    // as set by the epgd.conf

   char value[sizeMaxParameterValue+TB] {};
   getParameter("epgd", "cachePath", value, sizeof(value));

   std::string path = isEmpty(value) ? confPath : value;

   if (path != EpgdConfig.cachePath)
   {
      sstrcpy(EpgdConfig.cachePath, path.c_str(), sizeof(EpgdConfig.cachePath));
      tell(eloInfo, "Info: Cache path set to '%s'", EpgdConfig.cachePath);
   }

   chkDir(EpgdConfig.cachePath);
}

//***************************************************************************
// Load Update At
//  - parameter 'updateAt' (hh:mm), time of the daily update
//  - returns true if changed
//***************************************************************************

bool cEpgd::loadUpdateAt()
{
   char value[sizeMaxParameterValue+TB] {};
   int hour {0};
   int minute {0};
   int at {na};

   getParameter("epgd", "updateAt", value, sizeof(value));

   if (sscanf(value, "%d:%d", &hour, &minute) == 2)
      at = hour * 60 + minute;

   if (at == updateAtMinute)
      return false;

   updateAtMinute = at;
   tell(eloInfo, "Info: Time of the daily update set to '%s'", value);

   return true;
}

//***************************************************************************
// Reload Settings
//  - after a change by the web interface
//***************************************************************************

void cEpgd::reloadSettings()
{
   int updatetime = EpgdConfig.updatetime;
   std::string apiKey = EpgdConfig.scrapMovieDbApiKey;

   EpgdConfig.loadParameters(this, false);

   bool reschedule = loadUpdateAt();

   if (reschedule || updatetime != EpgdConfig.updatetime)
      scheduleAutoUpdate();

   // start, stop or restart (with the new key) the scrapers

   bool needScrapers = EpgdConfig.scrapEpg || EpgdConfig.scrapRecordings;

   if (needScrapers != (tvdbManager != nullptr) || apiKey != EpgdConfig.scrapMovieDbApiKey)
   {
      exitScrapers();
      checkScrapers();
   }
}

//***************************************************************************
// Check Connection
//***************************************************************************

int cEpgd::checkConnection()
{
   if (!dbConnected())
   {
      static int retry {0};

      tell(eloWarning, "Trying to re-connect to database!");
      retry++;

      if (initDb() != success)
      {
         tell(eloWarning, "Retry #%d failed, retrying in 60 seconds!", retry);
         exitDb();
         return fail;
      }

      retry = 0;
      tell(eloWarning, "Connection established successfull!");

      // settings not available up to now if the database was missing at start

      if (loadUpdateAt() && nextUpdateAt > time(0) + tmeSecondsPerMinute)
         scheduleAutoUpdate();
   }

   return success;
}

//***************************************************************************
// Download File
//***************************************************************************

int cEpgd::downloadFile(const char* url, int& size, MemoryStruct* data, int timeout, const char* userAgent)
{
   cSystemNotification::check();
   return curl.downloadFile(url, size, data, timeout, userAgent);
}

//***************************************************************************
// Update Search Timers
//***************************************************************************

int cEpgd::updateSearchTimers(int force, const char* reason)
{
   int hits {0};

   // check existing, pending timers against updated epg

   hits += search->checkTimers();

   // update searchtimers, all if a timer was rejected -> the search timer may find the moved event

   if (search->hasRejectedTimers())
      force = yes;

   hits += search->updateSearchTimers(force, reason);
   searchTimerTrigger = false;

   // report the rejected timers which are not replaced by the search timer run

   search->reportRejectedTimers();

   if (hits)
      triggerVdrs("TIMERJOB", "epg2vdr");

   return done;
}

//***************************************************************************
// Wakeup VDRs For Timers
//   - check 'not assumed' timers and wakeup their VDR to permit the takeover
//***************************************************************************

int cEpgd::wakeupVdrsForTimers()
{
   std::set<std::string> woken;
   long int defaultHours {0};

   getParameter("epgd", "timerWakeupHours", defaultHours);

   timerDb->clear();

   for (int f = selectNotAssumedTimers->find(); f; f = selectNotAssumedTimers->fetch())
   {
      if (timerDb->hasValue("VDRUUID", "any") || timerDb->hasCharValue("TYPE", ttView))
         continue;

      // timer should start in the next 'WAKEUPHOURS' hours (not set -> parameter 'timerWakeupHours', 0 -> no wakeup)

      long hours = timerDb->getValue("WAKEUPHOURS")->isNull() ? defaultHours : timerDb->getIntValue("WAKEUPHOURS");

      if (hours <= 0)
         continue;

      // start time: DAY + STARTTIME (HHMM) of manual timers, else the start of the event
      //   (event based timers of the web frontend get DAY/STARTTIME first by the VDR)

      time_t startTime {0};

      if (!timerDb->getValue("DAY")->isNull() && !timerDb->getValue("STARTTIME")->isNull())
      {
         int hhmm = timerDb->getIntValue("STARTTIME");
         startTime = timerDb->getIntValue("DAY") + hhmm / 100 * tmeSecondsPerHour + hhmm % 100 * tmeSecondsPerMinute;
      }
      else if (!timerDb->getValue("EVTSTARTTIME")->isNull())
         startTime = timerDb->getIntValue("EVTSTARTTIME");

      if (startTime && startTime > time(0) + hours*tmeSecondsPerHour)
         continue;

      if (woken.count(timerDb->getStrValue("VDRUUID")))
         continue;

      tell(eloInfo, "Info: Timer (%ld) for '%s' start in the next %ld hours, "
           "try to wakeup VDR to permit takeover",
           timerDb->getIntValue("ID"), timerDb->getStrValue("FILE"), hours);

      woken.insert(timerDb->getStrValue("VDRUUID"));
   }

   selectNotAssumedTimers->freeResult();

   for (const auto& uuid : woken)
      wakeupVdr(uuid.c_str());

   return done;
}

//***************************************************************************
// Update
//***************************************************************************

int cEpgd::update()
{
   Statistic stat {};

   cSystemNotification::notify(evStatus, "STATUS=%s %s", "Busy, started", fullupdate ? "Full-Update" : fullreload ? "Reload" : "Update");

   tell(eloInfo, "EPG %s started", fullupdate ? "Full-Update" : fullreload ? "Reload" : "Update");

   eventIdConflicts.clear();

   // loop from today over configured range ..

   for (int day = 0; day < EpgdConfig.days && !doShutDown(); day++)
   {
      processDay(day, fullupdate, &stat);

      if (!dbConnected())
         return fail;
   }

   for (const auto& e : eventIdConflicts)
      tell(eloAlways, "Error: Got %zu events with the same id at different sources (%s), pictures may be mixed up",
           e.second, e.first.c_str());

   fullupdate = no;
   double mb = (double)stat.bytes / 1024.0 / 1024.0;

   tell(eloInfo, "EPG Update finished, loaded %d files (%.3f %cB), %d non-updates "
           "skipped, %d rejected due to format error.",
           stat.files, mb > 2 ? mb : (double)stat.bytes/1024.0, mb > 2 ? 'M' : 'K',
           stat.nonUpdates, stat.rejected);

   // store max event time to parameters

   setParameter("epgd", "maxEventTime", time(0) + EpgdConfig.days * tmeSecondsPerDay);
   cSystemNotification::notify(evStatus, "STATUS=Ready");

   return success;
}

//***************************************************************************
// Transform Xml
//***************************************************************************

xmlDocPtr cEpgd::transformXml(const char* buffer, int size,
                              xsltStylesheetPtr stylesheet,
                              const char* fileRef)
{
   xmlDocPtr doc {}, transformedDoc {};
   // substitute entities and load the external DTD (e.g. the entities of the epgdata files),
   //   formerly done by the deprecated globals xmlSubstituteEntitiesDefault() / xmlLoadExtDtdDefaultValue

   int readOptions {XML_PARSE_NOENT | XML_PARSE_DTDLOAD};

#if LIBXML_VERSION >= 20900
   readOptions |=  XML_PARSE_HUGE;
#endif

   // strip trailing zero bytes, since libxml2 >= 2.13 reports
   //   'Extra content at the end of the document' for them

   while (size > 0 && !buffer[size-1])
      size--;

   if ((doc = xmlReadMemory(buffer, size, "tmp.xml.gz", 0, readOptions)))
   {
      if ((transformedDoc = xsltApplyStylesheet(stylesheet, doc, 0)) == 0)
         tell(eloWarning, "Error applying XSLT stylesheet");

      xmlFreeDoc(doc);
   }
   else
   {
      tell(eloWarning, "Error parsing XML File '%s'", fileRef);
   }

   return transformedDoc;
}

//***************************************************************************
// Get Event Id
//   the ids of the providers are only unique per source, therefore each
//   source gets its own range. The modulo is no problem since the ids of the
//   events which exist at the same time are close together
//***************************************************************************

tEventId cEpgd::getEventId(const char* source, uint64_t origId)
{
   if (isEmpty(source) || !origId)
      return 0;

   auto it = eventIdOffsets.find(source);

   if (it == eventIdOffsets.end())
   {
      int64_t offset {na};

      if (assignEventIdRange(source, offset) != success)
         return 0;              // database error, try again with the next event

      it = eventIdOffsets.emplace(source, offset).first;
   }

   if (it->second == na)
      return 0;

   return it->second + origId % eventIdRangeSize;
}

//***************************************************************************
// Assign Event Id Range
//   set offset to the one of the source or to na if no range is left, returns
//   fail only on database errors. The offset is stored at the parameters
//   (epgd / eventIdOffset.<source>)
//***************************************************************************

int cEpgd::assignEventIdRange(const char* source, int64_t& offset)
{
   const std::string prefix {"eventIdOffset."};
   const std::string name = prefix + source;
   std::set<uint64_t> assigned;           // ranges of the known sources
   std::set<uint64_t> used;               // ranges with events of other sources
   int64_t range {na};

   offset = na;

   // select name, value from parameters
   //   where owner = 'epgd' and name like 'eventIdOffset.%'

   cDbStatement selectOffsets(parameterDb);

   selectOffsets.build("select ");
   selectOffsets.bind("NAME", cDBS::bndOut);
   selectOffsets.bind("VALUE", cDBS::bndOut, ", ");
   selectOffsets.build(" from %s where %s = 'epgd' and %s like '%s%%'", parameterDb->TableName(),
                       parameterDb->getField("OWNER")->getDbName(),
                       parameterDb->getField("NAME")->getDbName(), prefix.c_str());

   if (selectOffsets.prepare() != success)
      return fail;

   parameterDb->clear();

   for (int f = selectOffsets.find(); f; f = selectOffsets.fetch())
   {
      int64_t value = atoll(parameterDb->getStrValue("VALUE"));

      if (name == parameterDb->getStrValue("NAME"))
      {
         selectOffsets.freeResult();
         offset = value;
         return success;
      }

      assigned.insert(value / eventIdRangeSize);
   }

   selectOffsets.freeResult();

   // new source, take over the range of its already existing events (if not assigned to another source)
   //
   // select distinct source, eventid div <size> from events
   //   where source != 'vdr'

   cDbValue rangeValue;
   cDbValue sourceValue;
   cDbStatement selectRanges(eventsDb);

   rangeValue.setField(&idRangeDef);
   sourceValue.setField(&idRangeSourceDef);

   selectRanges.build("select distinct ");
   selectRanges.bind(&sourceValue, cDBS::bndOut);
   selectRanges.build(", eventid div %" PRIu64, eventIdRangeSize);
   selectRanges.appendBinding(&rangeValue, cDBS::bndOut);
   selectRanges.build(" from %s where source != 'vdr'", eventsDb->TableName());

   if (selectRanges.prepare() != success)
      return fail;

   for (int f = selectRanges.find(); f; f = selectRanges.fetch())
   {
      int64_t r = rangeValue.getBigintValue();

      if (strcmp(sourceValue.getStrValue(), source) != 0)
         used.insert(r);
      else if (r < eventIdRangeCount && !assigned.count(r))
         range = std::max(range, r);
   }

   selectRanges.freeResult();

   if (!dbConnected())
      return fail;

   // else the first free one

   for (int r = 0; range == na && r < eventIdRangeCount; r++)
   {
      if (!assigned.count(r) && !used.count(r))
         range = r;
   }

   if (range == na)
   {
      tell(eloAlways, "Error: No free event id range for source '%s', ignoring its events", source);
      return success;
   }

   int64_t value = range * eventIdRangeSize;

   parameterDb->clear();
   parameterDb->setValue("OWNER", "epgd");
   parameterDb->setValue("NAME", name.c_str());
   parameterDb->setValue("VALUE", std::to_string(value).c_str());

   if (parameterDb->store() != success)
      return fail;

   offset = value;
   tell(eloInfo, "Assigned event id offset %" PRId64 " to source '%s'", offset, source);

   return success;
}

//***************************************************************************
// Check Event Id Conflict
//   the event ids have to be unique over all external sources since the
//   imagerefs are stored by event id only
//***************************************************************************

void cEpgd::checkEventIdConflict()
{
   if (selectIdConflict->execute() != success)
      return;

   std::string other = conflictSource.getStrValue();
   selectIdConflict->freeResult();

   if (other.empty())
      return;

   // log only the first one, the count is reported at the end of the update

   if (!eventIdConflicts[std::string(eventsDb->getStrValue("SOURCE")) + "/" + other]++)
      tell(eloAlways, "Error: Event id %" PRId64 " of source '%s' is already used by source '%s'",
           eventsDb->getBigintValue("EVENTID"), eventsDb->getStrValue("SOURCE"), other.c_str());
}

//***************************************************************************
// Parse XML Event
//***************************************************************************

int cEpgd::parseEvent(cDbRow* event, xmlNode* node)
{
   const char* name {};
   char* content {};
   char* images {};
   char* imagetype {};
   int imgCnt  {0};
   std::string comp;

   cSystemNotification::check();
   checkEventIdConflict();

   for (xmlNodePtr n = node->xmlChildrenNode; n; n = n->next)
   {
      if (n->type != XML_ELEMENT_NODE)
         continue;

      name = (const char*)n->name;
      content = (char*)xmlNodeGetContent(n);

      if (strcmp(name, "images") == 0)
         images = strdup(content);

      else if (strcmp(name, "imagetype") == 0)
         imagetype = strdup(content);

      else if (cDbFieldDef* f = eventsDb->getField(name))
      {
         if (strcmp(name, "starttime") == 0 && atoi(content) == 0)
            tell(eloWarning, "Warning: Invalid event, starttime is null!");

         if (f->getFormat() == cDbService::ffAscii || f->getFormat() == cDbService::ffText || f->getFormat() == cDbService::ffMText)
            event->setValue(f, content);
         else
            event->setValue(f, (long)atoi(content));
      }

      else
         tell(eloInfo, "Ignoring unexpected element <%s>\n", name);

      xmlFree(content);
   }

   // compressed

   if (!eventsDb->isNull("TITLE"))
   {
      comp = eventsDb->getStrValue("TITLE");
      prepareCompressed(comp);
      eventsDb->setValue("COMPTITLE", comp.c_str());
   }

   if (!eventsDb->isNull("SHORTTEXT"))
   {
      comp = eventsDb->getStrValue("SHORTTEXT");
      prepareCompressed(comp);
      eventsDb->setValue("COMPSHORTTEXT", comp.c_str());
   }

   if (!eventsDb->isNull("LONGDESCRIPTION"))
   {
      comp = eventsDb->getStrValue("LONGDESCRIPTION");
      prepareCompressed(comp);
      eventsDb->setValue("COMPLONGDESCRIPTION", comp.c_str());
   }

   // image references

   if (images && imagetype)
      imgCnt = storeImageRefs(event->getBigintValue("EVENTID"),
                              event->getStrValue("SOURCE"),
                              images, imagetype,
                              event->getStrValue("FILEREF"));

   else
      tell(eloDebug, "no images for event %" PRId64 " in %s",
           event->getBigintValue("EVENTID"),
           event->getStrValue("FILEREF"));

   event->setValue("IMAGECOUNT", min(imgCnt, EpgdConfig.maximagesperevent));

   free(images);
   free(imagetype);

   return success;
}

//***************************************************************************
// Store Images
//***************************************************************************

int cEpgd::storeImageRefs(tEventId evtId, const char* source, const char* images,
                          const char* ext, const char* fileRef)
{
   char* next {};
   char* image {};
   int lfn {0};
   char* imagesCsv = strdup(images);
   int count {0};

   // keep the pictures taken over from another source (merge 3), else the event would refer to
   //   a not yet loaded picture up to the end of the update. Changes are applied by mergeepg.

   countMergedImages->execute();
   int merged = mergedImageCount.getIntValue();
   countMergedImages->freeResult();

   if (merged > 0)
   {
      free(imagesCsv);
      return merged;
   }

   // #TODO limit here to EpgdConfig.maximagesperevent

   for (char* p = imagesCsv; p && *p; p = next, lfn++)
   {
      if ((next = strchr(p, ',')))
      {
         *next = 0;     // terminate
         next++;
      }

      asprintf(&image, "%s.%s", p, ext);

      imageRefDb->clear();

      imageRefDb->setBigintValue("EVENTID", evtId);
      imageRefDb->setValue("LFN", lfn);
      imageRefDb->setValue("IMGNAME", image);
      imageRefDb->setValue("SOURCE", source);
      imageRefDb->setValue("FILEREF", fileRef);

      for (auto it = plugins.begin(); it < plugins.end(); ++it)
      {
         Plugin* plg = (*it)->getPlugin();

         cSystemNotification::check();

         if (plg->ready() && plg->hasSource(source))
         {
            char* fsName = plg->fsNameOfPicture(image);
            imageRefDb->setValue("IMGNAMEFS", fsName);
            free(fsName);
            break;
         }
      }

      // strReplace(image, '/', '_');
      // imageRefDb->setValue("IMGNAMEFS", image);

      imageRefDb->store();
      count++;

      free(image);
   }

   free(imagesCsv);

   tell(eloDetail, "There are %d images for event %lld", count, evtId);

   return count;
}

//***************************************************************************
// Get Pictures
//***************************************************************************

int cEpgd::getPictures()
{
   time_t start = time(0);
   int count {0};
   int notFound {0};
   int total {0};
   unsigned int bytes {0};
   MemoryStruct data;
   int rows {-1};

   if (!EpgdConfig.getepgimages)
      return done;

   // fetch all images

   tell(eloInfo, "Start download of new images");

   char* where;
   asprintf(&where, "lfn < %d", EpgdConfig.maximagesperevent);
   imageRefDb->countWhere(where, rows, "count(distinct imagename)");
   free(where);

   cDbStatement* stmt = new cDbStatement(imageRefDb);

   stmt->build("select ");
   stmt->bind("IMGNAME", cDBS::bndOut);
   stmt->bind("SOURCE", cDBS::bndOut,", ");
   stmt->bind("FILEREF", cDBS::bndOut, ", max(");
   stmt->build(") from %s where ", imageRefDb->TableName());
   stmt->bindCmp(0, "LFN", 0, "<");
   stmt->build(" group by %s, %s",
               imageRefDb->getField("IMGNAME")->getDbName(),
               imageRefDb->getField("SOURCE")->getDbName());

   if (stmt->prepare() != success)
   {
      delete stmt;
      return fail;
   }

   imageRefDb->clear();
   imageRefDb->setValue("LFN", EpgdConfig.maximagesperevent);  // limit to config

   connection->startTransaction();

   for (int f = stmt->find(); f && !doShutDown(); f = stmt->fetch())
   {
      const char* imagename = imageRefDb->getStrValue("IMGNAME");

      cSystemNotification::check();

      if (!(++total % 500))
      {
         connection->commit();

         double mb = (double)bytes / 1024.0 / 1024.0;
         tell(eloInfo, "Still updating images, now %d of %d checked and %d loaded (%.3f %cB)",
              total, rows, count, mb > 2 ? mb : (double)bytes/1024.0, mb > 2 ? 'M' : 'K');

         connection->startTransaction();
      }

      // get image if missing

      imageDb->clear();
      imageDb->setValue("IMGNAME", imagename);

      int found = imageDb->find();

      if (!found || imageDb->isNull("IMAGE"))
      {
         int imgFileSize = getPicture(imageRefDb->getStrValue("SOURCE"), imagename,
                                      imageRefDb->getStrValue("FILEREF"), &data);

         if (imgFileSize > 0)
         {
            int maxSize = imageDb->getField("IMAGE")->getSize();

            bytes += imgFileSize;
            count++;

            tell(eloDetail, "Downloaded image '%s' with (%d) bytes", imagename, imgFileSize);

            if (imgFileSize < maxSize)
            {
               imageDb->setValue("Image", data.memory, data.size);
               imageDb->store();
            }
            else
            {
               tell(eloWarning, "Warning, skipping storage of image due to size "
                    "limit of %d byte, got image with %d bytes", maxSize, imgFileSize);
            }

            data.clear();
         }
         else
         {
            notFound++;
         }
      }

      imageDb->reset();
   }

   stmt->freeResult();
   delete stmt;

   connection->commit();

   double mb = (double)bytes / 1024.0 / 1024.0;

   tell(eloInfo, "Loaded %d images (%.3f %cB), checked %d; %d failed to load in %ld seconds",
        count, mb > 2 ? mb : (double)bytes/1024.0, mb > 2 ? 'M' : 'K',
        total, notFound, time(0)-start);

   return dbConnected() ? success : fail;
}

//***************************************************************************
// Remove Old Files
//***************************************************************************

int cEpgd::cleanupEvents()
{
   char* where;
   struct tm tm;
   time_t historyFrom;

   tell(eloInfo, "Starting cleanup of events");

   // detete all fileref entrys older than 24 hours (works only for epgdata events)

   historyFrom = time(0) - tmeSecondsPerDay;
   localtime_r(&historyFrom, &tm);

   asprintf(&where, "substr(name,1,8) <= '%4d%02d%02d' and source = 'epgdata'",
            tm.tm_year + 1900, tm.tm_mon+1, tm.tm_mday);
   tell(eloInfo, "Delete fileref [%s]", where);
   fileDb->deleteWhere("%s", where);
   free(where);

   // NOTE:
   // -> events with missing fileref entries will deleted by the plugins of epgd!

   // delete events and useevents ended (starttime+duration) before 6 hours

   time_t minEventTime = time(0) - 6 * tmeSecondsPerHour;

   asprintf(&where, "starttime+duration < %ld", minEventTime);
   tell(eloInfo, "Delete events [%s]", where);
   eventsDb->deleteWhere("%s", where);
   free(where);

   asprintf(&where, "cnt_starttime+cnt_duration < %ld", minEventTime);
   tell(eloInfo, "Delete useevents [%s]", where);
   useeventsDb->deleteWhere("%s", where);
   free(where);

   // store min event time to parameters

   setParameter("epgd", "minEventTime", minEventTime);

   // cleanup components

   compDb->deleteWhere("eventid not in (select eventid from events where source = 'vdr');");

   tell(eloInfo, "Cleanup of events finished");

   long int hist = 3;

   getParameter("epgd", "timerJobFailedHistory", hist);

   tell(eloInfo, "Starting cleanup of failed timer actions, older than %ld days", hist);

   timerDb->clear();
   timerDb->setCharValue("ACTION", taFailed);
   timerDb->setValue("UPDSP", time(0) - hist * tmeSecondsPerDay);
   cleanupTimerActions->execute();
   cleanupTimerActions->freeResult();

   tell(eloInfo, "Cleanup of timer actions finished");

   // cleanup messages (web front end 'Meldungen')

   long int msgHist {30};

   getParameter("epgd", "messageHistory", msgHist);

   if (msgHist > 0)
   {
      tell(eloInfo, "Starting cleanup of messages, older than %ld days", msgHist);
      messageDb->deleteWhere("updsp < %ld", time(0) - msgHist * tmeSecondsPerDay);
   }

   return dbConnected() ? success : fail;
}

//***************************************************************************
// Remove Pictures
//***************************************************************************

int cEpgd::cleanupPictures()
{
   if (EpgdConfig.getepgimages)
   {
      // remove unused images

      cSystemNotification::check();
      tell(eloInfo, "Starting cleanup of imagerefs");
      cleanupImageRefs();     // errors are reported there, continue as before

      cSystemNotification::check(yes);
      tell(eloInfo, "Starting cleanup of images");
      imageDb->deleteWhere("imagename not in (select imagename from imagerefs)");

      tell(eloInfo, "Image cleanup finished");
   }

   return dbConnected() ? success : fail;
}

//***************************************************************************
// Cleanup Image References
//   Don't use 'delete from imagerefs where eventid not in (select eventid from events)',
//   the subquery of a DML statement is a locking read, it holds shared locks on
//   (nearly) all rows of the events table for seconds -> deadlocks with the epg handler
//   of the VDRs, which is already active again at this point (state 'busy (images)').
//   Instead: determine the orphaned event ids by a consistent (non locking) read
//   and delete them in chunks, this locks only rows of imagerefs.
//***************************************************************************

int cEpgd::cleanupImageRefs()
{
   const size_t chunkSize {500};
   std::vector<uint64_t> orphans;

   // select distinct eventid from imagerefs
   //   where eventid not in (select eventid from events)

   cDbStatement* select = new cDbStatement(imageRefDb);

   select->build("select distinct ");
   select->bind("EVENTID", cDBS::bndOut);
   select->build(" from %s where %s not in (select %s from %s)",
                 imageRefDb->TableName(),
                 imageRefDb->getField("EVENTID")->getDbName(),
                 eventsDb->getField("EVENTID")->getDbName(),
                 eventsDb->TableName());

   if (select->prepare() != success)
   {
      delete select;
      return fail;
   }

   imageRefDb->clear();

   for (int f = select->find(); f && !doShutDown(); f = select->fetch())
      orphans.push_back(imageRefDb->getBigintValue("EVENTID"));

   select->freeResult();
   delete select;

   size_t deleted {0};

   for (size_t i = 0; i < orphans.size() && !doShutDown(); i += chunkSize)
   {
      std::string ids;

      cSystemNotification::check();

      for (size_t n = i; n < orphans.size() && n < i + chunkSize; n++)
      {
         if (!ids.empty())
            ids += ",";

         ids += std::to_string(orphans[n]);
      }

      if (imageRefDb->deleteWhere("%s in (%s)", imageRefDb->getField("EVENTID")->getDbName(), ids.c_str()) != success)
         return fail;

      deleted += std::min(chunkSize, orphans.size() - i);
   }

   tell(eloInfo, "Removed imagerefs of %zu obsolete events", deleted);

   return success;
}

//***************************************************************************
// Store to FS
//***************************************************************************

int cEpgd::storeToFs(MemoryStruct* data, const char* filename, const char* subPath)
{
   char* path {};
   char* outfile {};

   asprintf(&path, "%s/%s", EpgdConfig.cachePath, subPath);
   chkDir(path);
   asprintf(&outfile, "%s/%s", path, filename);
   free(path);

   storeToFile(outfile, data->memory, data->size);

   free(outfile);

   return success;
}

//***************************************************************************
// Load from FS
//***************************************************************************

int cEpgd::loadFromFs(MemoryStruct* data, const char* filename, const char* subPath)
{
   char* path {};
   char* infile {};

   cSystemNotification::check();

   asprintf(&path, "%s/%s", EpgdConfig.cachePath, subPath);
   chkDir(path);

   asprintf(&infile, "%s/%s", path, filename);
   free(path);

   loadFromFile(infile, data);

   free(infile);

   return success;
}

//***************************************************************************
// Plugin Interface
//***************************************************************************
//***************************************************************************
// Cleanup Before
//***************************************************************************

int cEpgd::cleanupBefore()
{
   for (auto it = plugins.begin(); it < plugins.end(); ++it)
   {
      Plugin* p = (*it)->getPlugin();

      cSystemNotification::check();

      if (p->ready())
         p->cleanupBefore();
   }

   return dbConnected() ? success : fail;
}

//***************************************************************************
// Cleanup After
//***************************************************************************

int cEpgd::cleanupAfter()
{
   for (auto it = plugins.begin(); it < plugins.end(); ++it)
   {
      Plugin* p = (*it)->getPlugin();

      cSystemNotification::check();

      if (p->ready())
         p->cleanupAfter();
   }

   return dbConnected() ? success : fail;
}

//***************************************************************************
// Get Picture
//***************************************************************************

int cEpgd::getPicture(const char* source, const char* imagename, const char* fileRef, MemoryStruct* data)
{
   for (auto it = plugins.begin(); it < plugins.end(); ++it)
   {
      Plugin* p = (*it)->getPlugin();

      cSystemNotification::check();

      if (p->ready() && p->hasSource(source))
         return p->getPicture(imagename, fileRef, data);
   }

   return 0;
}

//***************************************************************************
// Process Day
//***************************************************************************

int cEpgd::processDay(int day, int fullupdate, Statistic* stat)
{
   for (auto it = plugins.begin(); it < plugins.end(); ++it)
   {
      Plugin* p = (*it)->getPlugin();

      cSystemNotification::check();

      if (p->ready())
      {
         tell(eloInfo, "Updating '%s' day today+%d now", p->getSource(), day);
         p->processDay(day, fullupdate, stat);
      }
   }

   return dbConnected() ? success : fail;
}

//***************************************************************************
// Check Scrapers
//  - (re)try the init if they are needed but not available,
//    e.g. themoviedb was not reachable or the API key was wrong
//***************************************************************************

void cEpgd::checkScrapers()
{
   if (tvdbManager || !(EpgdConfig.scrapEpg || EpgdConfig.scrapRecordings))
      return ;

   if (initScrapers() != success)
      tell(eloWarning, "Warning: Init of the scrapers failed, retrying later");
}

//***************************************************************************
// Init Scrapers
//  - all or nothing, on error none of the managers is left
//***************************************************************************

int cEpgd::initScrapers()
{
   int status {success};

   tvdbManager = new cTVDBManager(withutf8);

   if (tvdbManager->connectScraper() != success)
   {
      tell("Error while connecting tvdb scraper");
      exitScrapers();
      return fail;
   }

   if ((status = tvdbManager->initDb(connection)) != success)
   {
      tell("Error while connecting to series database");
      exitScrapers();
      return status;
   }

   tell(eloInfo, "TVDB scraper connected");

   movieDbManager = new cMovieDBManager();

   if (!movieDbManager->ConnectScraper())
   {
      tell("Error while connecting movieDb scraper");
      exitScrapers();
      return fail;
   }

   if ((status = movieDbManager->ConnectDatabase(connection)) != success)
   {
      tell("Error while connecting to movies database");
      exitScrapers();
      return status;
   }

   tell(eloInfo, "MOVIEDB scraper connected");

   return success;
}

//***************************************************************************
// Exit Scrapers
//***************************************************************************

void cEpgd::exitScrapers()
{
   if (tvdbManager)
      tvdbManager->exitDb();

   delete tvdbManager;     tvdbManager = nullptr;
   delete movieDbManager;  movieDbManager = nullptr;
}

//***************************************************************************
// Scrap New Events
//***************************************************************************

int cEpgd::scrapNewEvents()
{
   if (!tvdbManager || !movieDbManager)
      return done;

   // ------------------------------
   // update existing series with new data from thetvdb.com

   time_t start = time(0);

   tvdbManager->ResetBytesDownloaded();

   time_t lastTvDvScrap {0};
   getParameter("epgd", "lastTvDvScrap", lastTvDvScrap);

   if (lastTvDvScrap > 0)
   {
      tell(eloInfo, "---------------------");

      if (tvdbManager->updateSeries(lastTvDvScrap) == success)
      {
         setParameter("epgd", "lastTvDvScrap", time(0));

         long long bytes = tvdbManager->GetBytesDownloaded();
         double mb = (double)bytes / 1024.0 / 1024.0;

         tell(eloInfo, "Update of series and episodes done in %ld s, downloaded %.3f %cB",
              time(0) - start, mb > 2 ? mb : (double)bytes/1024.0, mb > 2 ? 'M' : 'K');
      }
   }
   else
      setParameter("epgd", "lastTvDvScrap", time(0));

   // ------------------------------
   // scrap new series in EPG

   std::vector<cTVDBManager::SeriesLookupData> seriesToScrap;

   if (!tvdbManager->getSeriesWithEpisodesFromEPG(seriesToScrap))
      return fail;

   start = time(0);
   tvdbManager->ResetBytesDownloaded();

   int seriesCur {0};

   tell(eloInfo, "---------------------");
   tell(eloInfo, "Series for %zu new events to scrap", seriesToScrap.size());

   // for (auto it = seriesToScrap.begin(); it != seriesToScrap.end(); ++it)
   for (const auto& lookupData : seriesToScrap)
   {
      cSystemNotification::check();

      if (seriesCur++ % 10 == 0)
         tell(eloInfo, "Series episode %d / %zu scraped, continuing ...", seriesCur, seriesToScrap.size());

      tvdbManager->processSeries(lookupData); // *it

      if (doShutDown())
         break;

      if (!dbConnected())
         return fail;
   }

   long long bytes = tvdbManager->GetBytesDownloaded();
   double mb = (double)bytes / 1024.0 / 1024.0;

   tell(eloInfo, "%d of %zu series episodes scraped in %ld s, downloaded %.3f %cB",
        seriesCur, seriesToScrap.size(), time(0) - start,
        mb > 2 ? mb : (double)bytes/1024.0, mb > 2 ? 'M' : 'K');

   tell(eloInfo, "---------------------");

   // ------------------------------
   // scrap movies

   if (doShutDown())
      return success;

   start = time(0);
   vector<sMovieResult> moviesToScrap;

   tell(eloInfo, "Scraping new movies");

   movieDbManager->ResetBytesDownloaded();

   if (!movieDbManager->GetMoviesFromEPG(&moviesToScrap))
      return fail;

   size_t moviesTotal = moviesToScrap.size();
   size_t movieCur {0};

   tell(eloInfo, "Movies for %zu new events to scrap", moviesTotal);

   time_t sectionStartAt = time(0);  // split download in parts of 40

   // for (vector<sMovieResult>::iterator it = moviesToScrap.begin(); it != moviesToScrap.end(); ++it)
   for (const auto&  movie : moviesToScrap)
   {
      if (movieCur++ % 10 == 0)
         tell(eloInfo, "movie %zu / %zu scraped, continuing ...", movieCur, moviesTotal);

      if (movieCur % 40 == 0)
      {
         int duration = time(0) - sectionStartAt;

         if (duration < 10)
         {
            duration = 10 - duration;
            tell(eloInfo, "Waiting %d seconds..", duration);
            sleep(duration);
         }

         sectionStartAt = time(0);
      }

      movieDbManager->ProcessMovie(movie); // (*it);

      if (doShutDown())
         break;

      if (!dbConnected())
         return fail;
   }

   bytes = movieDbManager->GetBytesDownloaded();
   mb = (double)bytes / 1024.0 / 1024.0;

   tell(eloInfo, "%zu of %zu movies scraped in %ld s, downloaded %.3f %cB",
        movieCur, moviesTotal, time(0) - start, mb > 2 ? mb : (double)bytes/1024.0, mb > 2 ? 'M' : 'K');

   // ------------------------------
   // copy changed scraper refereces from event to useevents

   if (dbConnected())
   {
      time_t lastScrRefUpdate {0};

      getParameter("epgd", "lastScrRefUpdate", lastScrRefUpdate);
      eventsDb->clear();
      useeventsDb->clear();
      eventsDb->setValue("SCRSP", lastScrRefUpdate-5);
      updateScrReference->execute();
      setParameter("epgd", "lastScrRefUpdate", lastScrRefUpdate);
   }

   return success;
}

//***************************************************************************
// Cleanup Series and Movies
//***************************************************************************

int cEpgd::cleanupSeriesAndMovies()
{
   if (tvdbManager)
   {
      cSystemNotification::check();
      tell(eloInfo, "cleaning up series...");
      tell(eloInfo, "%d outdated series deleted", tvdbManager->CleanupSeries());
   }

   if (movieDbManager)
   {
      cSystemNotification::check();
      tell(eloInfo, "cleaning up movies...");
      tell(eloInfo, "%d outdated movies deleted", movieDbManager->CleanupMovies());
   }

   return success;
}

//***************************************************************************
// Check new Recordings
//***************************************************************************

void cEpgd::scrapNewRecordings(int count)
{
   int total {0};

   if (!tvdbManager || !movieDbManager)
      return ;

   recordingListDb->clear();
   recordingListDb->setValue("SCRNEW", 1);

   tell(eloInfo, "SCRAP: Scraping new recordings, %d pending", count);

   connection->startTransaction();

   for (int res = selectNewRecordings->find(); res; res = selectNewRecordings->fetch())
   {
      int seriesId {0};
      int episodeId {0};
      int movieId {0};

      // std::string recPath = recordingListDb->getStrValue("PATH");
      long starttime = recordingListDb->getIntValue("STARTTIME");
      std::string recTitle = recordingListDb->getStrValue("TITLE");
      std::string recSubtitle = recordingListDb->getStrValue("SHORTTEXT");
      std::string category = recordingListDb->getStrValue("CATEGORY");
      int eventId = recordingListDb->getIntValue("EVENTID");
      std::string channelId = recordingListDb->getStrValue("CHANNELID");
      int scrapInfoMovieId = recordingListDb->getIntValue("SCRINFOMOVIEID");
      int scrapInfoSeriesId = recordingListDb->getIntValue("SCRINFOSERIESID");
      int scrapInfoEpisodeId = recordingListDb->getIntValue("SCRINFOEPISODEID");

      int isSeries = category == "Serie" ? yes : no;

      cSystemNotification::check();

      total++;

      tell(eloInfo, "-------------------------------------------------------");
      tell(eloInfo, "Found new recording '%s'/'%s'", recTitle.c_str(), recSubtitle.c_str());

      // --------------------------------------------
      // first -  scrap by scrapInfo if available
      //  -> info is set by user therefore prefer it

      bool found {false};

      if (isSeries && scrapInfoSeriesId > 0)
      {
         found = tvdbManager->CheckScrapInfoDB(scrapInfoSeriesId, scrapInfoEpisodeId);

         if (!found)
            found = tvdbManager->CheckScrapInfoOnline(scrapInfoSeriesId, scrapInfoEpisodeId);
      }
      else if (!isSeries && scrapInfoMovieId > 0)
      {
         found = movieDbManager->CheckScrapInfoDB(scrapInfoMovieId);

         if (!found)
            found = movieDbManager->CheckScrapInfoOnline(scrapInfoMovieId);
      }

      if (found)
      {
         tell(eloInfo, "SCRAP: Scrap for recording '%s' successfully done by user defined scrapinfo", recTitle.c_str());
         recordingListDb->setValue("SCRNEW", 0);
         recordingListDb->setValue("SCRSP", time(0));
         recordingListDb->setValue("SCRSERIESID", scrapInfoSeriesId);
         recordingListDb->setValue("SCRSERIESEPISODE", scrapInfoEpisodeId);
         recordingListDb->setValue("SCRMOVIEID", scrapInfoMovieId);
         recordingListDb->update();

         continue;
      }

      // --------------------------------------------
      // second - for 'actual' recordings check if event with scrap info is available
      //   don't use lookup later sine the event ids can reused in between!

      if (starttime > time(0) - 3*tmeSecondsPerHour)
      {
         if (eventId > 0 && channelId.size() > 0)
            found = checkEventsForRecording(eventId, channelId, seriesId, episodeId, movieId);

         if (found)
         {
            tell(eloInfo, "SCRAP: Found active event for recording '%s'", recTitle.c_str());

            recordingListDb->setValue("SCRNEW", 0);
            recordingListDb->setValue("SCRSP", time(0));
            recordingListDb->setValue("SCRSERIESID", seriesId);
            recordingListDb->setValue("SCRSERIESEPISODE", episodeId);
            recordingListDb->setValue("SCRMOVIEID", movieId);
            recordingListDb->update();

            continue;
         }
      }

      // ----------------------------------------
      // third - try scrap by title and subtitle

      seriesId = 0;
      episodeId = 0;
      movieId = 0;

      cTVDBManager::SeriesLookupData lookupData;

      if (lookupSeriesDataForRecording(recordingListDb->getRow(), lookupData) == success)
         isSeries = true;

      if (!isSeries)
      {
         // movie ...

         tell(eloInfo, "SCRAP: Searching '%s' as movie in database", recTitle.c_str());
         found = movieDbManager->SearchRecordingDB(recTitle, movieId);

         if (found)
            tell(eloInfo, "SCRAP: Found '%s' in database", recTitle.c_str());
         else
         {
            tell(eloInfo, "SCRAP: Nothing found in db, searching '%s' as 'movie' online", recTitle.c_str());
            found = movieDbManager->SearchRecordingOnline(recTitle, movieId);

            if (found)
               tell(eloInfo, "SCRAP: Found '%s' as movie online, movieId %d", recTitle.c_str(), movieId);
         }
      }

      if (!found)
      {
         // series ...


         tell(eloInfo, "SCRAP: Searching series for recording '%s' in database", lookupData.title.c_str());

         found = tvdbManager->SearchRecordingDB(lookupData.title, lookupData.episodeName, seriesId, episodeId);

         if (found)
            tell(eloInfo, "SCRAP: Found series for recording '%s'/'%s' in database", lookupData.title.c_str(), lookupData.episodeName.c_str());
         else
         {
            tell(eloInfo, "SCRAP: Nothing found in db, searching '%s' as 'series' online", lookupData.title.c_str());
            found = tvdbManager->searchRecordingOnline(lookupData.title.c_str(), lookupData.episodeName, seriesId, episodeId);

            if (found)
               tell(eloInfo, "SCRAP: Found series for recording '%s'/'%s' online, seriesId %d, episodeId %d",
                    lookupData.title.c_str(), lookupData.episodeName.c_str(), seriesId, episodeId);
         }
      }

      tell(eloInfo, "SCRAP: Recording %s scraped '%s'", found ? "successfully" : "NOT successfully", recTitle.c_str());

      recordingListDb->setValue("SCRNEW", 0);
      recordingListDb->setValue("SCRSP", time(0));
      recordingListDb->setValue("SCRSERIESID", seriesId);
      recordingListDb->setValue("SCRSERIESEPISODE", episodeId);
      recordingListDb->setValue("SCRMOVIEID", movieId);
      recordingListDb->update();
   }

   connection->commit();

   tell(eloInfo, "-------------------------------------------------------");
   tell(eloInfo, "SCRAP: Scraping %d new recordings done", total);
}

//***************************************************************************
// Check Events For Recording
//***************************************************************************

bool cEpgd::checkEventsForRecording(int eventId, const std::string& channelId, int& seriesId,
                                    int& episodeId, int& movieId)
{
   eventsDb->clear();
   eventsDb->setValue("MASTERID", eventId);
   eventsDb->setValue("CHANNELID", channelId.c_str());

   if (!selectRecordingEvent->find())
      return false;

   seriesId = eventsDb->getIntValue("SCRSERIESID");
   episodeId = eventsDb->getIntValue("SCRSERIESEPISODE");
   movieId = eventsDb->getIntValue("SCRMOVIEID");

   if (seriesId > 0 || movieId > 0)
      return true;

   return false;
}

//***************************************************************************
// Trigger VDRs
//***************************************************************************

int cEpgd::triggerVdrs(const char* trg, const char* plug, const char* options)
{
   // wait for dbInit ;)

   if (!selectActiveVdrs)
      return done;

   vdrDb->clear();

   for (int f = selectActiveVdrs->find(); f; f = selectActiveVdrs->fetch())
   {
      const char* ip = vdrDb->getStrValue("IP");
      unsigned int port = vdrDb->getIntValue("SVDRP");

      if (strcmp(plug, "osd2web") == 0)
      {
         if (vdrDb->getIntValue("OSD2WEBP") <= 0)
            continue;
      }

      cSvdrpClient cl(ip, port);

      // open tcp connection

      if (cl.open() != success)
         continue;

      char* command {};
      cList<cLine> result;

      if (!isEmpty(plug))
         asprintf(&command, "PLUG %s %s %s", plug, trg, !isEmpty(options) ? options : "");
      else
         asprintf(&command, "%s %s", trg, !isEmpty(options) ? options : "");

      tell(eloInfo, "Send '%s' to '%s:%d'", command,ip, port);

      if (!cl.send(command))
         tell("Error: Send '%s' to '%s:%d' failed!", command, ip, port);
      else
         cl.receive(&result);

      free(command);
      cl.close();
   }

   selectActiveVdrs->freeResult();

   return success;
}

//***************************************************************************
// Wakekup VDR
//***************************************************************************

int cEpgd::wakeupVdr(const char* uuid)
{
   int status {fail};

   vdrDb->clear();
   vdrDb->setValue("UUID", uuid);

   if (vdrDb->find())
   {
      const char* mac = vdrDb->getStrValue("MAC");

      if (!isEmpty(mac))
         status = sendWol(mac, EpgdConfig.netDevice);
   }

   vdrDb->reset();

   return status;
}

//***************************************************************************
// Send TCC TEST Mail
//***************************************************************************

int cEpgd::sendTccTestMail()
{
   int conflicts {0};
   std::string mailBody;

   struct cTccTimerData
   {
      long id {0};
      int begin {0};
      int end {0};
      std::string channel;
      std::string file;
   };

   struct cTccTransponder
   {
      int count {0};
      std::list<cTccTimerData> timers;
   };

   for (int tt = 1; tt < 3; tt++)
   {
      cTccTimerData timer;
      std::string mailPart;
      conflicts++;

      mailBody +=
         "<tbody>"
         "<tr>"
         "<th style=\"text-align:left;vertical-align:top;white-space:nowrap;padding:15px 0 5px 0;border-bottom: 1px solid #ccc;\" colspan=\"6\">  conflict #" + num2Str(conflicts) + " on VDR '" + "vdrfoobar" + "' at " + l2pDate(time(0)) + "</th>"
         "</tr>";

      std::map<std::string, cTccTransponder> transponders;
      std::map<std::string, cTccTransponder>::iterator it;

      for (int f = 0; f < 3; f++)
      {
         std::string transponder = "TRA01";
         // std::string tspTxt;

         transponders[transponder].count++;

         timer.id = 8154711;
         timer.channel = "SAT 77 HD";
         timer.file = "krime/foobar.rec";
         timer.begin = 1215;
         timer.end = 1702;
         transponders[transponder].timers.push_back(timer);
      }

      for (it = transponders.begin(); it != transponders.end(); ++it)
      {
         char buf[1024+TB] {};
         std::list<cTccTimerData>::iterator li;

         for (li = it->second.timers.begin(); li != it->second.timers.end(); ++li)
         {
            tell(eloDetail, "TCC: found (%ld) '%s'", (*li).id, (*li).file.c_str());

            snprintf(buf, sizeof(buf),
                    "<tr>"
                    "<td style=\"text-align:left;vertical-align:top;white-space:nowrap;padding:3px 2px;\"><div>%s</div></td>"
                    "<td style=\"text-align:left;vertical-align:top;white-space:nowrap;padding:3px 2px;\"><div>%s</div></td>"
                    "<td style=\"text-align:left;vertical-align:top;white-space:nowrap;padding:3px 2px;\"><div>%ld</div></td>"
                    "<td style=\"text-align:left;vertical-align:top;white-space:nowrap;padding:3px 2px;\"><div>%s</div></td>"
                    "<td style=\"text-align:right;vertical-align:top;white-space:nowrap;padding:3px 2px;\"><div>%s</div></td>"
                    "<td style=\"text-align:right;vertical-align:top;white-space:nowrap;padding:3px 2px;\"><div>%s</div></td>"
                    "</tr>",
                    it->first.c_str(),
                    (*li).channel.c_str(),
                    (*li).id,
                    (*li).file.c_str(),
                    hhmm2pTime((*li).begin).c_str(),
                    hhmm2pTime((*li).end).c_str());

            mailPart += buf;
         }
      }

      mailBody += mailPart;
      mailBody += "</tbody>";
   }

   sendTccMail(mailBody);

   return done;
}

//***************************************************************************
// Send TCC Mail
//***************************************************************************

int cEpgd::sendTccMail(const std::string& mailBody)
{
   static time_t lastMailAt {0};

   const char* htmlHead =
      "<head>"
      "<title>Conflicting Timers</title>"
      "<meta http-equiv=\"Content-Type\" content=\"text/html; charset=utf-8\" />"
      "</head>";

   char* html {};

   // max one mail per hour

   if (lastMailAt > time(0) - tmeSecondsPerHour)
      return done;

   if (!mailBody.length())
      return fail;

   // build mail body ..

   asprintf(&html,
            "<!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0 Transitional//EN\" \"http://www.w3.org/TR/xhtml1/DTD/xhtml1-transitional.dtd\">"
            "<html xmlns=\"http://www.w3.org/1999/xhtml\">"
            "%s"
              "<body style=\"margin: 0; padding: 0; min-width: 100%% !important;\">"
                "<br />"
             "<!--[if (gte mso 9)|(IE)]>"
             "<table width=\"600\" align=\"center\" cellpadding=\"0\" cellspacing=\"0\" border=\"0\">"
                 "<tr>"
                     "<td>"
             "<![endif]-->"
                "<table align=\"center\" cellpadding=\"0\" cellspacing=\"0\" border=\"0\" style=\"max-width: 600px; width:100%%; background:#ffffff;  margin:0 auto 30px; font-size:12px; line-height:16px; font-family:arial, tahoma, verdana, sans-serif; color:#333333; border-collapse:collapse;\">"
                  "<tbody>"
                    "<tr>"
                      "<td style=\"min-width:20px;\">&nbsp;</td>"
                      "<td style=\"width:600px; width:700px;\">"
                        "<h2>Conflicting Timers</h2>"
                        "<table style=\"width:100%%; font-size:12px; line-height:16px; font-family:arial, tahoma, verdana, sans-serif; color:#333333; border-collapse:collapse; \">"
                          "<thead>"
                            "<tr>"
                              "<th style=\"padding:5px 2px;font-size:11px;line-height:14px;color:#999999;vertical-align:top;white-space:nowrap;border-bottom: 2px solid #ccc;text-align:  left;width: 15%%;min-width: 80px;\" >Transponder</th>"
                              "<th style=\"padding:5px 2px;font-size:11px;line-height:14px;color:#999999;vertical-align:top;white-space:nowrap;border-bottom: 2px solid #ccc;text-align:  left;width: 20%%;min-width: 100px;\">Channel</th>"
                              "<th style=\"padding:5px 2px;font-size:11px;line-height:14px;color:#999999;vertical-align:top;white-space:nowrap;border-bottom: 2px solid #ccc;text-align: right;width:  5%%;min-width: 35px;\" >Timer</th>"
                              "<th style=\"padding:5px 2px;font-size:11px;line-height:14px;color:#999999;vertical-align:top;white-space:nowrap;border-bottom: 2px solid #ccc;text-align:  left;width: 50%%;                \" >File</th>"
                              "<th style=\"padding:5px 2px;font-size:11px;line-height:14px;color:#999999;vertical-align:top;white-space:nowrap;border-bottom: 2px solid #ccc;text-align: right;width:  5%%;min-width: 35px;\" >Begin</th>"
                              "<th style=\"padding:5px 2px;font-size:11px;line-height:14px;color:#999999;vertical-align:top;white-space:nowrap;border-bottom: 2px solid #ccc;text-align: right;width:  5%%;min-width: 45px;\" >End</th>"
                            "</tr>"
                          "</thead>"
                          "%s"
                        "</table>"
                        "<br/>"
                        "<a href=\"http://%s:%d/#menu_timerList\">Timer List</a>"
                      "</td>"
                      "<td style=\"min-width:20px;\">&nbsp;</td>"
                    "</tr>"
                  "</tbody>"
                "</table>"
             "<!--[if (gte mso 9)|(IE)]>"
                     "</td>"
                 "</tr>"
             "</table>"
             "<![endif]-->"
              "</body>"
            "</html>",
            htmlHead,
            mailBody.c_str(),
            !isEmpty(EpgdConfig.httpDevice) ? getIpOf(EpgdConfig.httpDevice) : getIpOf(EpgdConfig.netDevice),
            EpgdConfig.httpPort
      );

   // printf("%s\n", html);  // #DEBUG

   message(3, 'E', "EPGD: Timer conflicts", "%s", html);
   lastMailAt = time(0);
   free(html);

   return success;
}

//***************************************************************************
// Message
//  - put message into message table to be displayed at WEBIF
//  - send message via Mail (regarding)
//***************************************************************************

int cEpgd::message(int level, char type, const char* title, const char* format, ...)
{
   char* message {};
   std::string receivers;
   const char* mimeType {"text/plain"};

   va_list ap;
   va_start(ap, format);
   vasprintf(&message, format, ap);
   va_end(ap);

   messageDb->setCharValue("TYPE", type);
   messageDb->setValue("TITLE", title);
   messageDb->setValue("STATE", "N");
   messageDb->setValue("TEXT", message);
   messageDb->insert();

   tell((Eloquence)level, "(%s) %s", title, message);

   // loop over web users

   parameterDb->clear();

   for (int found = selectWebUsers->find(); found; found = selectWebUsers->fetch())
   {
      char receiver[sizeMaxParameterValue+TB] {};
      char typesToMail[10+TB] {};
      const char* owner = parameterDb->getStrValue("OWNER");

      getParameter(owner, "messageMailTypes", typesToMail, sizeof(typesToMail));

      if (!strchr(typesToMail, type))
         continue;

      getParameter(owner, "mailReceiver", receiver, sizeof(receiver));

      if (isEmpty(receiver))
         tell(eloDetail, "Info: No mail receiver for user '%s', can't send mail", owner+1);
      else
         receivers += receiver + std::string(",");
   }

   if (strstr(message, "DOCTYPE html PUBLIC"))
      mimeType = "text/html";

   sendMail(mimeType, receivers.c_str(), title, message);
   free(message);

   return done;
}
