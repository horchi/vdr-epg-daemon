/*
 * httpd.c
 *
 * See the README file for copyright information and how to reach the author.
 *
 */

#include "lib/python.h"   // at first du to symbol conflict with older python headers

#include <sys/signal.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <poll.h>
#include <termios.h>
#include <fcntl.h>
#include <chrono>

#include <vector>
#include <algorithm>

#include "lib/common.h"
#include "lib/epgservice.h"
#include "lib/curl.h"
#include "lib/wol.h"

#include "svdrpclient.h"
#include "httpd.h"

const char* logPrefix {LOG_PREFIX};

thread_local Python* cEpgHttpd::ptyRecName {};

//***************************************************************************
// EPG Http Daemon
//***************************************************************************

bool cEpgHttpd::shutdown {false};
cEpgHttpd* cEpgHttpd::singleton {};
const char* confDir {confDirDefault};

//***************************************************************************
// Rights Management
//***************************************************************************

cEpgHttpd::UserRight cEpgHttpd::userrights[] =
{
   { "/data/parameters",        umAll|umNologin          },
   { "/data/channels",          umAll                    },
   { "/data/vdrs",              umAll                    },
   { "/data/login",             umAll|umNologin          },

   { "/data/channellogo",       umAll                    },
   { "/data/channellogoinfo",   umAll                    },
   { "/data/eventimg",          umAll                    },
   { "/data/moviemedia",        umAll                    },
   { "/data/seriesmedia",       umAll                    },
   { "/data/genres",            umAll                    },
   { "/data/categories",        umAll                    },
   { "/data/tipps",             umAll                    },

   { "/data/events",            umAll                    },
   { "/data/event",             umAll                    },
   { "/data/timers",            umAll                    },
   { "/data/recordings",        umAll                    },
   { "/data/recording",         umAll                    },
   { "/data/recordingdirs",     umAll                    },
   { "/data/pendingtimerjobs",  umAll                    },
   { "/data/deltimerjob",       umTimerEdit              },
   { "/data/donetimers",        umAll                    },
   { "/data/donetimer",         umAll                    },
   { "/data/searchtimers",      umAll                    },
   { "/data/updatesearchtimer", umAll                    },
   { "/data/updaterecordings",  umAll                    },
   { "/data/updateepg",         umConfigEdit             },
   { "/data/replayrecording",   umRecordings             },
   { "/data/recstreaminfo",     umRecordings             },
   { "/data/rechlsstart",       umRecordings             },
   { "/data/rechlsstate",       umRecordings             },
   { "/data/rechlsstop",        umRecordings             },
   { "/data/rechls",            umRecordings             },     // playlist and segments (prefix)
   { "/data/osd2web",           umAll                    },     // proxy to the osd2web remote control (prefix)
   { "/data/livehlsstart",      umRecordings             },     // live TV via streamdev (state/stop/segments as rechls*)
   { "/data/channelswitch",     umAll                    },
   { "/data/hitkey",            umAll                    },
   { "/data/log",               umAll                    },
   { "/data/debug",             umConfigEdit             },
   { "/data/proxy",             umAll                    },
   { "/data/wakeupvdr",         umAll                    },
   { "/data/messages",          umAll                    },

   // needed for store of needLogin :o !

   { "/data/save-parameters",   umAll                    },

   // data request

   { "/data/users",             umAdmin                  },
   { "/data/channellist",       umConfigEdit             },
   { "/data/channelmap",        umConfigEdit             },
   { "/data/vdr-channellist",   umConfigEdit             },
   { "/data/missinglogos",      umConfigEdit             },
   { "/data/channellogos",      umConfigEdit             },

   // data store

   { "/data/sendmail",          umAll                    },
   { "/data/save-channels",     umConfigEdit             },
   { "/data/save-channellist",  umConfigEdit             },
   { "/data/save-channelmap",   umConfigEdit             },
   { "/data/init-channellist",  umConfigEdit             },
   { "/data/reload-channelmap", umConfigEdit             },
   { "/data/save-channellogos", umConfigEdit             },
   { "/data/upload-channellogo", umConfigEdit            },
   { "/data/import-channellogos", umConfigEdit           },
   { "/data/load-channellogos", umConfigEdit             },
   { "/data/release-channellogos", umConfigEdit          },
   { "/data/save-vdrlogos",     umConfigEdit             },
   { "/data/save-vdr",          umConfigEdit             },
   { "/data/delete-timerjobs",  umTimerEdit              },
   { "/data/store-donetimers",  umTimerEdit              },
   { "/data/save-timer",        umTimerEdit              },
   { "/data/save-searchtimer",  umSearchTimerEdit        },
   { "/data/search",            umSearchTimer            },
   { "/data/save-users",        umAdmin                  },
   { "/data/delete-vdrs",       umConfigEdit             },
   { "/data/renamerecording",   umRecordingsEdit         },
   { "/data/deleterecording",   umRecordingsEdit         },
   { "/data/markmessages",      umAll                    },

   { 0, umNone }
};

UserMask cEpgHttpd::toRightMask(const char* url)
{
   for (int i = 0; userrights[i].url; i++)
   {
      if (strcmp(userrights[i].url, url) == 0)
         return (UserMask)userrights[i].mask;
   }

   return umNone;
}

//***************************************************************************
// Object
//***************************************************************************

cEpgHttpd::cEpgHttpd()
{
   lastSdWatchdogAt = time(0);
   search = new cSearchTimer(this);
   setlocale(LC_CTYPE, "");
   const char* lang = setlocale(LC_CTYPE, 0);

   if (lang)
   {
      tell(eloInfo, "Set locale to '%s'", lang);

      if ((strcasestr(lang, "UTF-8") != 0) || (strcasestr(lang, "UTF8") != 0))
      {
         tell(eloInfo, "detected UTF-8");
         withutf8 = yes;
      }
   }
   else
   {
      tell(eloWarning, "Warning: Detecting locale setting for LC_CTYPE failed");
   }

   tzset();  // init timezone environment
}

cEpgHttpd::~cEpgHttpd()
{
   cSystemNotification::notify(evStopping);
   delete search;
   Python::exitGlobal();
}

//***************************************************************************
// Init /  Exit
//***************************************************************************

int cEpgHttpd::init()
{
   char* dictPath = 0;
#if MHD_VERSION >= 0x00095102
   int mhdFlags = MHD_USE_EPOLL_INTERNALLY;
#else
   int mhdFlags = MHD_USE_SELECT_INTERNALLY;
#endif
   mhdFlags |= MHD_ALLOW_UPGRADE;      // websocket of the osd2web remote control (webremote.c)
   singleton = this;

   // init python lib

   Python::initGlobal();

   if (readConfig() != success)
      return fail;

   if (search->init(confDir) != success)
      return fail;

   // initialize the dictionary

   asprintf(&dictPath, "%s/epg.dat", confDir);

   if (dbDict.in(dictPath) != success)
   {
      tell("Fatal: Dictionary not loaded, aborting!");
      return 1;
   }

   tell(eloInfo, "Dictionary '%s' loaded", dictPath);
   free(dictPath);

   // init database ...

   cDbConnection::init();
   cDbConnection::setEncoding(withutf8 ? "utf8": "latin1"); // mysql use latin1 for ISO8851-1
   cDbConnection::setHost(EpgdConfig.dbHost);
   cDbConnection::setPort(EpgdConfig.dbPort);
   cDbConnection::setName(EpgdConfig.dbName);
   cDbConnection::setUser(EpgdConfig.dbUser);
   cDbConnection::setPass(EpgdConfig.dbPass);
   cDbConnection::setConfPath(confDir);

   initDb();
   initLiveStreamUrl();             // preset of the live TV stream URL (streamdev-server of an attached VDR)

   if (EpgdConfig.httpUseTls)
   {
      int status;
      char* path = 0;

#if MHD_VERSION >= 0x00095102
      mhdFlags |= MHD_USE_TLS;
#else
      mhdFlags |= MHD_USE_SSL;
#endif
      asprintf(&path, "%s/server.key", confDir);
      status = loadFromFile(path, &keyPem);
      free(path);
      keyPem.append("\0", 1);
      asprintf(&path, "%s/server.pem", confDir);
      status += loadFromFile(path, &certPem);
      free(path);
      certPem.append("\0", 1);

      if (status != success)
      {
         tell("Error: The key/certificate files could not be loaded");
         return fail;
      }

      tell(eloInfo, "Loading key and certificate files succeeded");
   }

   // bind to net device - if configured

   if (!isEmpty(EpgdConfig.httpDevice))
   {
      struct sockaddr_in localSockAddr;
      const char* bindIp = getIpOf(EpgdConfig.httpDevice);
      in_addr_t localAddr;

      memset((char*)&localSockAddr, 0, sizeof(localSockAddr));
      localSockAddr.sin_family = AF_INET;

      if ((localAddr = inet_addr(bindIp)) == INADDR_NONE)
         return fail;

      // set local endpoint

      memcpy(&localSockAddr.sin_addr, &localAddr, sizeof(struct in_addr));
      localSockAddr.sin_port = htons(EpgdConfig.httpPort);

      tell(eloInfo, "Binding listener to '%s' at '%s'", bindIp, EpgdConfig.httpDevice);

      // establish listener

      tell(eloInfo, "Starting http server ...");

      if (!EpgdConfig.httpUseTls)
      {
         daemon = MHD_start_daemon(mhdFlags,
                                   EpgdConfig.httpPort,
                                   0, 0,                        // accept policy callback
                                   &dispatcher, 0,              // access handler callback
                                   MHD_OPTION_SOCK_ADDR, (struct sockaddr*)&localSockAddr,
                                   MHD_OPTION_END);
      }
      else
      {
         daemon = MHD_start_daemon(mhdFlags,
                                   EpgdConfig.httpPort,
                                   0, 0,                        // accept policy callback
                                   &dispatcher, 0,              // access handler callback
                                   MHD_OPTION_SOCK_ADDR, (struct sockaddr*)&localSockAddr,
                                   MHD_OPTION_HTTPS_MEM_KEY, keyPem.memory,
                                   MHD_OPTION_HTTPS_MEM_CERT, certPem.memory,
                                   MHD_OPTION_END);
      }
   }
   else
   {
      // establish listener

      tell(eloInfo, "Starting http server ...");

      if (!EpgdConfig.httpUseTls)
      {
         daemon = MHD_start_daemon(mhdFlags,
                                   EpgdConfig.httpPort,
                                   0, 0,                        // accept policy callback
                                   &dispatcher, 0,              // access handler callback
                                   MHD_OPTION_END);
      }
      else
      {
         daemon = MHD_start_daemon(mhdFlags,
                                   EpgdConfig.httpPort,
                                   0, 0,                        // accept policy callback
                                   &dispatcher, 0,              // access handler callback
                                   MHD_OPTION_HTTPS_MEM_KEY, keyPem.memory,
                                   MHD_OPTION_HTTPS_MEM_CERT, certPem.memory,
                                   MHD_OPTION_END);
      }
   }

   if (!daemon)
   {
      tell("Error: Start of http server failed");
      return fail;
   }

   tell(eloInfo, "Listener at port %d established, waiting for connections", EpgdConfig.httpPort);

   cSystemNotification::notify(evReady);
   cSystemNotification::getWatchdogState(10);

   return success;
}

int cEpgHttpd::exit()
{
   singleton = 0;

   stopRemoteTunnels();

   if (daemon)
      MHD_stop_daemon(daemon);

   exitDb();

   cDbConnection::exit();

   return done;
}

//***************************************************************************
// Init DB
//***************************************************************************

cDbFieldDef endTimeDef("ENDTIME", "cnt_starttime+cnt_duration", cDBS::ffInt, 10, cDBS::ftData);
cDbFieldDef startTimeDef("STARTTIME", "cnt_starttime", cDBS::ffInt, 10, cDBS::ftData);
cDbFieldDef mergeDef("MERGE", "merge", cDBS::ffAscii, 50, cDBS::ftData);
cDbFieldDef imageidDef("IMAGEID", "imageid", cDBS::ffUBigInt, 0, cDBS::ftData);
cDbFieldDef matchDensityTitleDef("MATCHDENSITYTITLE", "matchdensitytitle", cDBS::ffInt, 0, cDBS::ftData);
cDbFieldDef matchDensityShorttextDef("MATCHDENSITYSHORTTEXT", "matchdensityshorttext", cDBS::ffInt, 0, cDBS::ftData);
//cDbFieldDef timerStateDef("STATE", "state", cDBS::ffAscii, 100, cDBS::ftData);
//cDbFieldDef timerActionDef("ACTION", "action", cDBS::ffAscii, 100, cDBS::ftData);

//***************************************************************************

int cEpgHttpd::initDb()
{
   int status = success;

   // db connection

   tell(eloInfo, "Connecting to database at '%s:%d'", cDbConnection::getHost(), cDbConnection::getPort());

   if (!connection)
      connection = new cDbConnection();

   // open tables

   vdrDb = new cDbTable(connection, "vdrs");
   if (vdrDb->open() != success) return fail;

   useeventsDb = new cDbTable(connection, "useevents");
   if (useeventsDb->open() != success) return fail;

   mapDb = new cDbTable(connection, "channelmap");
   if (mapDb->open() != success) return fail;

   channelListDb = new cDbTable(connection, "channellist");
   if (channelListDb->open() != success) return fail;

   channelLogoDb = new cDbTable(connection, "channellogos");
   if (channelLogoDb->open() != success) return fail;

   channelLogoSelDb = new cDbTable(connection, "channellogosel");
   if (channelLogoSelDb->open() != success) return fail;

   channelLogoRelDb = new cDbTable(connection, "channellogorel");
   if (channelLogoRelDb->open() != success) return fail;

   imageDb = new cDbTable(connection, "images");
   if (imageDb->open() != success) return fail;

   imageRefDb = new cDbTable(connection, "imagerefs");
   if (imageRefDb->open() != success) return fail;

   timerDb = new cDbTable(connection, "timers");
   if (timerDb->open() != success) return fail;

   timersDoneDb = new cDbTable(connection, "timersdone");
   if (timersDoneDb->open(yes) != success) return fail;

   searchtimerDb = new cDbTable(connection, "searchtimers");
   if (searchtimerDb->open(yes) != success) return fail;

   movieDb = new cDbTable(connection, "movie");
   if (movieDb->open() != success) return fail;

   movieActorDb = new cDbTable(connection, "movie_actor");
   if (movieActorDb->open() != success) return fail;

   movieActorsDb = new cDbTable(connection, "movie_actors");
   if (movieActorsDb->open() != success) return fail;

   movieMediaDb = new cDbTable(connection, "movie_media");
   if (movieMediaDb->open() != success) return fail;

   seriesDb = new cDbTable(connection, "series");
   if (seriesDb->open() != success) return fail;

   seriesEpisodeDb = new cDbTable(connection, "series_episode");
   if (seriesEpisodeDb->open() != success) return fail;

   seriesMediaDb = new cDbTable(connection, "series_media");
   if (seriesMediaDb->open() != success) return fail;

   seriesActorsDb = new cDbTable(connection, "series_actor");
   if (seriesActorsDb->open() != success) return fail;

   recordingDirDb = new cDbTable(connection, "recordingdirs");
   if (recordingDirDb->open() != success) return fail;

   recordingListDb = new cDbTable(connection, "recordinglist");
   if ((status = recordingListDb->open()) != success) return status;

   recordingImageDb = new cDbTable(connection, "recordingimages");
   if ((status = recordingImageDb->open()) != success) return status;

   userDb = new cDbTable(connection, "users");
   if ((status = userDb->open()) != success) return status;

   messageDb = new cDbTable(connection, "messages");
   if (messageDb->open() != success) return fail;

   if ((status = cParameters::initDb(connection)) != success)
       return status;

   // eloquence

   char elo[sizeMaxParameterValue+TB] {};
   getParameter("epgd", "eloquence", elo, sizeof(elo));
   EpgdConfig.eloquence = Elo::stringToEloquence(elo);

   if (EpgdConfig.argEloquence != eloNone)
   {
      EpgdConfig.eloquence = EpgdConfig.argEloquence;
      EpgdConfig.argEloquence = eloNone;
   }

   tell(eloAlways, "Info: Eloquence set to '%s' => 0x%04x", elo, EpgdConfig.eloquence);

   loadHlsPath();
   EpgdConfig.loadParameters(this, false);     // import is done by the epgd

   // ----------
   // select *
   //    from vdrs

   selectVdrs = new cDbStatement(vdrDb);

   selectVdrs->build("select ");
   selectVdrs->bindAllOut();
   selectVdrs->build(" from %s", vdrDb->TableName());

   status += selectVdrs->prepare();

   // ----------
   // select ip, svdrp from vdrs
   //   where state = 'attached'

   selectActiveVdrs = new cDbStatement(vdrDb);

   selectActiveVdrs->build("select ");
   selectActiveVdrs->bind("IP", cDBS::bndOut);
   selectActiveVdrs->bind("SVDRP", cDBS::bndOut, ", ");
   selectActiveVdrs->bind("SHAREINWEB", cDBS::bndOut, ", ");
   selectActiveVdrs->build(" from %s where state = 'attached' and svdrp > 0", vdrDb->TableName());

   status += selectActiveVdrs->prepare();

   // ----------
   // select *
   //    from users

   selectUsers = new cDbStatement(userDb);

   selectUsers->build("select ");
   selectUsers->bindAllOut();
   selectUsers->build(" from %s", userDb->TableName());

   status += selectUsers->prepare();

   // select distinct(genre)
   //    from events

   selectGenres = new cDbStatement(useeventsDb);

   selectGenres->build("select distinct(");
   selectGenres->bind("Genre", cDBS::bndOut);
   selectGenres->build(") from %s", useeventsDb->TableName());

   status += selectGenres->prepare();

   // select distinct(category)
   //    from events

   selectCategories = new cDbStatement(useeventsDb);

   selectCategories->build("select distinct(");
   selectCategories->bind("Category", cDBS::bndOut);
   selectCategories->build(") from %s", useeventsDb->TableName());

   status += selectCategories->prepare();

   // select distinct(tipp)
   //    from events

   selectTipps = new cDbStatement(useeventsDb);

   selectTipps->build("select distinct(");
   selectTipps->bind("Tipp", cDBS::bndOut);
   selectTipps->build(") from %s", useeventsDb->TableName());

   status += selectTipps->prepare();

   // -> select events running at specific time
   //
   // select e.useid, e.channelid,
   //        e.imagecount, e.title, e.shorttext, e.shortdescription,
   //        e.starttime, e.duration, e.category, e.genre, e.tipp, e.numrating, e.year
   //    from eventsviewplain e, (select channelid, max(channelname) channelname, min(ord) ord, max(visible) visible from channelmap group by channelid) c
   //      where
   //        e.channelid = c.channelid
   //        and c.visible & 1
   //        and e.starttime <= ?
   //        and e.cnt_starttime+cnt_duration >= ?
   //        and e.channelid like ?
   //        and e.updflg in (...)
   //      order by c.ord, e.cnt_starttime

   selectEventsAt = new cDbStatement(useeventsDb);

   endTime.setField(&endTimeDef);

   selectEventsAt->build("select ");
   selectEventsAt->setBindPrefix("e.");
   selectEventsAt->bind("UseId", cDBS::bndOut);
   selectEventsAt->bind("ChannelId", cDBS::bndOut, ", ");
   // selectEventsAt->bind("UpdFlg", cDBS::bndOut, ", ");
   selectEventsAt->bind("ImageCount", cDBS::bndOut, ", ");
   selectEventsAt->bind("Title", cDBS::bndOut, ", ");
   selectEventsAt->bind("ShortText", cDBS::bndOut, ", ");
   selectEventsAt->bind("ShortDescription", cDBS::bndOut, ", ");
   selectEventsAt->bind("StartTime", cDBS::bndOut, ", ");
   selectEventsAt->bind("Duration", cDBS::bndOut, ", ");
   selectEventsAt->bind("Category", cDBS::bndOut, ", ");
   selectEventsAt->bind("Genre", cDBS::bndOut, ", ");
   selectEventsAt->bind("Tipp", cDBS::bndOut, ", ");
   selectEventsAt->bind("Numrating", cDBS::bndOut, ", ");
   selectEventsAt->bind("Year", cDBS::bndOut, ", ");
   selectEventsAt->bind("CompTitle", cDBS::bndOut, ", ");
   selectEventsAt->bind("CompShortText", cDBS::bndOut, ", ");
   selectEventsAt->bind("EpisodeCompShortName", cDBS::bndOut, ", ");
   selectEventsAt->bind("EpisodeCompPartName", cDBS::bndOut, ", ");
   selectEventsAt->build(" from eventsviewplain e, (select channelid, max(channelname) channelname, min(ord) ord, max(visible) visible from %s group by channelid) c where ", mapDb->TableName());
   selectEventsAt->build("e.%s = c.%s and c.visible & 1",
                         useeventsDb->getField("ChannelId")->getDbName(),
                         mapDb->getField("ChannelId")->getDbName());
   selectEventsAt->bindCmp(0, "StartTime", 0, "<=", " and ");
   selectEventsAt->bindCmp(0, &endTime, ">", " and ");
   selectEventsAt->bindCmp(0, "ChannelId", 0, "like", " and ");
   selectEventsAt->build(" and e.updflg in (%s) order by c.ord, e.cnt_starttime", cEventState::getVisible());

   status += selectEventsAt->prepare();

   // -> select events starting in specified range
   //
   // select e.useid, e.channelid,
   //        e.imagecount, e.title, e.shorttext, e.shortdescription,
   //        e.starttime, e.duration, e.category, e.genre, e.tipp, e.numrating, e.year
   //    from eventsviewplain e, (select distinct channelid, channelname, ord, visible from channelmap) c
   //      where
   //        e.channelid = c.channelid
   //        and c.visible & 1
   //        and e.cnt_starttime >= ?
   //        and e.cnt_starttime <= ?
   //        and e.channelid like ?
   //        and e.updflg in (...)
   //      order by c.ord, e.cnt_starttime

   selectEventsStartInRange = new cDbStatement(useeventsDb);

   startTime.setField(&startTimeDef);

   selectEventsStartInRange->build("select ");
   selectEventsStartInRange->setBindPrefix("e.");
   selectEventsStartInRange->bind("UseId", cDBS::bndOut);
   selectEventsStartInRange->bind("ChannelId", cDBS::bndOut, ", ");
   // selectEventsStartInRange->bind("UpdFlg", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("ImageCount", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("Title", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("ShortText", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("ShortDescription", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("StartTime", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("Duration", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("Category", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("Genre", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("Tipp", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("Numrating", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("Year", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("CompTitle", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("CompShortText", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("EpisodeCompShortName", cDBS::bndOut, ", ");
   selectEventsStartInRange->bind("EpisodeCompPartName", cDBS::bndOut, ", ");
   selectEventsStartInRange->build(" from eventsviewplain e, (select channelid, max(channelname) channelname, min(ord) ord, max(visible) visible from %s group by channelid) c where ", mapDb->TableName());
   selectEventsStartInRange->build("e.%s = c.%s and c.visible & 1",
                                   useeventsDb->getField("ChannelId")->getDbName(),
                                   mapDb->getField("ChannelId")->getDbName());
   selectEventsStartInRange->bindCmp(0, "StartTime", 0, ">=", " and ");
   selectEventsStartInRange->bindCmp(0, &startTime, "<=", " and ");
   selectEventsStartInRange->bindCmp(0, "ChannelId", 0, "like", " and ");
   selectEventsStartInRange->build(" and e.updflg in (%s) order by c.ord, e.cnt_starttime", cEventState::getVisible());

   status += selectEventsStartInRange->prepare();

   // -> select events running after current event
   //
   // select e.useid, e.channelid,
   //        e.imagecount, e.title, e.shorttext, e.shortdescription, e.starttime,
   //        e.duration, e.category, e.genre, e.tipp, e.numrating, e.year
   //   from
   //      (select
   //         min(concat(e.starttime,e.channelid,e.source)) PK,
   //         e.channelid,
   //         c.ord
   //       from eventsviewplain e, (select channelid, max(channelname) channelname, min(ord) ord, max(visible) visible from channelmap group by channelid) c
   //       where
   //        e.channelid = c.channelid and
   //        e.updflg in ('A','L','P') and
   //        c.visible & 1 and
   //        e.starttime between unix_timestamp() and unix_timestamp() + 127800
   //       group by e.channelid, c.ord
   //       ) s,
   //    eventsviewplain e
   //   where
   //    s.PK = concat(e.starttime, e.channelid, e.source) and
   //    e.starttime between unix_timestamp() and unix_timestamp() + 127800
   //    order by s.ord, e.starttime;

   selectEventsNext = new cDbStatement(useeventsDb);

   selectEventsNext->build("select ");
   selectEventsNext->setBindPrefix("e.");
   selectEventsNext->bind("UseId", cDBS::bndOut);
   selectEventsNext->bind("ChannelId", cDBS::bndOut, ", ");
   selectEventsNext->bind("ImageCount", cDBS::bndOut, ", ");
   selectEventsNext->bind("Title", cDBS::bndOut, ", ");
   selectEventsNext->bind("ShortText", cDBS::bndOut, ", ");
   selectEventsNext->bind("ShortDescription", cDBS::bndOut, ", ");
   selectEventsNext->bind("StartTime", cDBS::bndOut, ", ");
   selectEventsNext->bind("Duration", cDBS::bndOut, ", ");
   selectEventsNext->bind("Category", cDBS::bndOut, ", ");
   selectEventsNext->bind("Genre", cDBS::bndOut, ", ");
   selectEventsNext->bind("Tipp", cDBS::bndOut, ", ");
   selectEventsNext->bind("Numrating", cDBS::bndOut, ", ");
   selectEventsNext->bind("Year", cDBS::bndOut, ", ");
   selectEventsNext->bind("CompTitle", cDBS::bndOut, ", ");
   selectEventsNext->bind("CompShortText", cDBS::bndOut, ", ");
   selectEventsNext->bind("EpisodeCompShortName", cDBS::bndOut, ", ");
   selectEventsNext->bind("EpisodeCompPartName", cDBS::bndOut, ", ");
   selectEventsNext->build(" from (select min(concat(e.%s, e.%s, e.%s)) PK, e.%s, c.%s",
                           useeventsDb->getField("STARTTIME")->getDbName(),
                           useeventsDb->getField("CHANNELID")->getDbName(),
                           useeventsDb->getField("CNTSOURCE")->getDbName(),
                           useeventsDb->getField("CHANNELID")->getDbName(),
                           mapDb->getField("ORDER")->getDbName());
   selectEventsNext->build(" from eventsviewplain e, (select channelid, max(channelname) channelname, min(ord) ord, max(visible) visible from %s group by channelid) c where ", mapDb->TableName());

   selectEventsNext->build("e.%s = c.%s and c.visible & 1 and e.updflg in (%s)",
                           useeventsDb->getField("ChannelId")->getDbName(),
                           mapDb->getField("ChannelId")->getDbName(),
                           cEventState::getVisible());
   selectEventsNext->bindCmp(0, "STARTTIME", 0, ">", " and ");
   selectEventsNext->bindCmp(0, "STARTTIME", 0, "< 127800 +", " and ");
   selectEventsNext->build(" group by e.%s, c.%s) s,", useeventsDb->getField("CHANNELID")->getDbName(), mapDb->getField("ORDER")->getDbName());
   selectEventsNext->build(" eventsviewplain e where ");
   selectEventsNext->build("s.PK = concat(e.%s, e.%s, e.%s)",
                           useeventsDb->getField("STARTTIME")->getDbName(),
                           useeventsDb->getField("CHANNELID")->getDbName(),
                           useeventsDb->getField("CNTSOURCE")->getDbName());
   selectEventsNext->bindCmp(0, "STARTTIME", 0, ">", " and ");
   selectEventsNext->bindCmp(0, "STARTTIME", 0, "< 127800 +", " and ");
   selectEventsNext->build(" order by s.%s, e.%s",
                           mapDb->getField("ORDER")->getDbName(),
                           useeventsDb->getField("STARTTIME")->getDbName());

   status += selectEventsNext->prepare();

   // prepare fields for selects

   merge.setField(&mergeDef);
   imageid.setField(&imageidDef);

   // select imageid, merge, *
   //    from eventsviewplain  where
   //        useid = ?

   selectEvent = new cDbStatement(useeventsDb);

   selectEvent->build("select ");
   selectEvent->bind(&imageid, cDBS::bndOut);
   selectEvent->bind(&merge, cDBS::bndOut, ", ");
   selectEvent->bindAllOut(", ");
   selectEvent->build(" from eventsviewplain where ");
   selectEvent->bind("USEID",  cDBS::bndIn | cDBS::bndSet);

   status += selectEvent->prepare();

   // select imageid, merge, *
   //    from eventsviewplain  where
   //          channleid = ?
   //      and cnt_starttime <= ?
   //      and cnt_starttime+cnt_duration >= ?

   selectEventByTime = new cDbStatement(useeventsDb);

   selectEventByTime->build("select ");
   selectEventByTime->bind(&imageid, cDBS::bndOut);
   selectEventByTime->bind(&merge, cDBS::bndOut, ", ");
   selectEventByTime->bindAllOut(", ");
   selectEventByTime->build(" from eventsviewplain where ");
   selectEventByTime->bind("CHANNELID",  cDBS::bndIn | cDBS::bndSet);
   selectEventByTime->bindCmp(0, "STARTTIME", 0, "<=", " and ");
   selectEventByTime->bindCmp(0, &endTime, ">=", " and ");

   status += selectEventByTime->prepare();

   // select * from movie
   //   where movie_id = ?

   selectMovie = new cDbStatement(movieDb);

   selectMovie->build("select ");
   selectMovie->bindAllOut();
   selectMovie->build(" from %s where ", movieDb->TableName());
   selectMovie->bind("MOVIEID",  cDBS::bndIn | cDBS::bndSet);

   status += selectMovie->prepare();

   // select act.actor_id, act.actor_name, actors.actor_role, media.media_url, media.media_type,
   //      length(media.media_content)
   //   from movie_actor act, movie_actors actors
   //      left outer join movie_media media on (actors.actor_id = media.actor_id)
   //   where act.actor_id = actors.actor_id  and actors.movie_id = ?

   // imageSize.setField(&imageSizeDef);
   selectMovieActors = new cDbStatement(movieActorDb);
   selectMovieActors->build("select ");
   selectMovieActors->setBindPrefix("act.");
   selectMovieActors->bind("ActorId", cDBS::bndOut);
   selectMovieActors->bind("ActorName", cDBS::bndOut, ", ");
   selectMovieActors->setBindPrefix("actors.");
   selectMovieActors->bind(movieActorsDb, "Role", cDBS::bndOut, ", ");
   selectMovieActors->setBindPrefix("media.");
   selectMovieActors->bind(movieMediaDb, "MediaUrl", cDBS::bndOut, ", ");
   selectMovieActors->bind(movieMediaDb, "MediaType", cDBS::bndOut, ", ");
   // selectMovieActors->build(", length(");
   // selectMovieActors->bind(&imageSize, cDBS::bndOut);
   // selectMovieActors->build(")");
   selectMovieActors->clrBindPrefix();
   selectMovieActors->build(" from %s act, %s actors left outer join %s media on (actors.%s = media.%s) where ",
                            movieActorDb->TableName(), movieActorsDb->TableName(), movieMediaDb->TableName(),
                            movieActorsDb->getField("ActorId")->getDbName(),
                            movieMediaDb->getField("ActorId")->getDbName());
   selectMovieActors->build("act.%s = actors.%s ",
                            movieActorDb->getField("ActorId")->getDbName(),
                            movieActorsDb->getField("ActorId")->getDbName());
   selectMovieActors->setBindPrefix("actors.");
   selectMovieActors->bind(movieActorsDb, "MovieId", cDBS::bndIn | cDBS::bndSet, " and ");

   status += selectMovieActors->prepare();

   // select media_type, media.media_url, length(media_content)
   //   from movie_media
   //   where
   //     media.movie_id  = ?

   selectMovieMedia = new cDbStatement(movieMediaDb);

   selectMovieMedia->build("select ");
   selectMovieMedia->bind("MediaUrl", cDBS::bndOut);
   selectMovieMedia->bind("MediaType", cDBS::bndOut, ", ");
   // selectMovieMedia->build(", length(");
   // selectMovieMedia->bind(&imageSize, cDBS::bndOut);
   // selectMovieMedia->build(")");
   selectMovieMedia->build(" from %s where ", movieMediaDb->TableName());
   selectMovieMedia->bind("MovieId", cDBS::bndIn | cDBS::bndSet);

   status += selectMovieMedia->prepare();

   // select .... from series
   //   where series_id = ?

   selectSerie = new cDbStatement(seriesDb);

   selectSerie->build("select ");
   selectSerie->bindAllOut();
   selectSerie->build(" from %s where ", seriesDb->TableName());
   selectSerie->bind("SeriesId",  cDBS::bndIn | cDBS::bndSet);

   status += selectSerie->prepare();

   // select .... from series_episode
   //   where episode_id = ?

   selectSeriesEpisode = new cDbStatement(seriesEpisodeDb);

   selectSeriesEpisode->build("select ");
   selectSeriesEpisode->bindAllOut();
   selectSeriesEpisode->build(" from %s where ", seriesEpisodeDb->TableName());
   selectSeriesEpisode->bind("EPISODEID",  cDBS::bndIn | cDBS::bndSet);

   status += selectSeriesEpisode->prepare();

   // select
   //     m.episode_id, m.season_number, m.actor_id, m.media_type, m.media_url, m.media_rating,
   //     a.actor_name, a.actor_role, a.actor_sortorder
   //   from series_media m
   //     left outer join series_actor a on (a.actor_id = m.actor_id)
   //   where m.series_id = ?
   //     and (m.episode_id    = 0 or m.episode_id    = ?)
   //     and (m.season_number = 0 or m.season_number = ?)

   selectSeriesMedia = new cDbStatement(seriesMediaDb);

   selectSeriesMedia->build("select ");
   selectSeriesMedia->setBindPrefix("m.");
   selectSeriesMedia->bind("EpisodeId",    cDBS::bndOut);
   selectSeriesMedia->bind("SeasonNumber", cDBS::bndOut, ", ");
   selectSeriesMedia->bind("ActorId",      cDBS::bndOut, ", ");
   selectSeriesMedia->bind("MediaType",    cDBS::bndOut, ", ");
   selectSeriesMedia->bind("MediaUrl",     cDBS::bndOut, ", ");
   selectSeriesMedia->bind("MediaRating",  cDBS::bndOut, ", ");
   selectSeriesMedia->setBindPrefix("a.");
   selectSeriesMedia->bind(seriesActorsDb, "ActorName", cDBS::bndOut, ", ");
   selectSeriesMedia->bind(seriesActorsDb, "ActorRole", cDBS::bndOut, ", ");
   selectSeriesMedia->bind(seriesActorsDb, "SortOrder", cDBS::bndOut, ", ");
   selectSeriesMedia->clrBindPrefix();
   selectSeriesMedia->build(" from %s m left outer join %s a on (m.%s = a.%s) where ",
                           seriesMediaDb->TableName(), seriesActorsDb->TableName(),
                           seriesMediaDb->getField("ActorId")->getDbName(),
                           seriesActorsDb->getField("ActorId")->getDbName());
   selectSeriesMedia->setBindPrefix("m.");
   selectSeriesMedia->bind("SeriesId", cDBS::bndIn | cDBS::bndSet);
   selectSeriesMedia->build(" and (m.episode_id = 0 or ");
   selectSeriesMedia->bind("EpisodeId", cDBS::bndIn | cDBS::bndSet);
   selectSeriesMedia->build(") and (m.season_number = 0 or ");
   selectSeriesMedia->bind("SeasonNumber", cDBS::bndIn | cDBS::bndSet);
   selectSeriesMedia->build(")");

   status += selectSeriesMedia->prepare();

   // select *
   //    from channelmap order by ord;

   selectAllMap = new cDbStatement(mapDb);

   selectAllMap->build("select ");
   selectAllMap->bindAllOut();
   selectAllMap->build(" from %s order by %s", mapDb->TableName(),
                       mapDb->getField("ORDER")->getDbName());

   status += selectAllMap->prepare();

   // select t.*,
   //       e.eventid, e.channelid, e.title, e.shorttext, e.shortdescription, e.category, e.genre, e.tipp, e.numrating
   //    from timers t left outer join events e
   //       on (t.eventid = e.masterid and e.updflg in (...))
   //    where
   //      e.updflg in in (<visible>)

   // timerIncState.setField(&timerStateDef);
   // timerExcState.setField(&timerStateDef);
   // timerIncAction.setField(&timerActionDef);
   // timerExcAction.setField(&timerActionDef);

   selectAllTimer = new cDbStatement(timerDb);

   selectAllTimer->build("select ");
   selectAllTimer->setBindPrefix("t.");
   selectAllTimer->bindAllOut();
   selectAllTimer->setBindPrefix("e.");
   selectAllTimer->bind(useeventsDb, "USEID", cDBS::bndOut, ", ");
   selectAllTimer->bind(useeventsDb, "CHANNELID", cDBS::bndOut, ", ");
   selectAllTimer->bind(useeventsDb, "CNTSOURCE", cDBS::bndOut, ", ");
   selectAllTimer->bind(useeventsDb, "CNTEVENTID", cDBS::bndOut, ", ");
   selectAllTimer->bind(useeventsDb, "TITLE", cDBS::bndOut, ", ");
   selectAllTimer->bind(useeventsDb, "SHORTTEXT", cDBS::bndOut, ", ");
   selectAllTimer->bind(useeventsDb, "SHORTDESCRIPTION", cDBS::bndOut, ", ");
   selectAllTimer->bind(useeventsDb, "CATEGORY", cDBS::bndOut, ", ");
   selectAllTimer->bind(useeventsDb, "GENRE", cDBS::bndOut, ", ");
   selectAllTimer->bind(useeventsDb, "TIPP", cDBS::bndOut, ", ");
   selectAllTimer->bind(useeventsDb, "NUMRATING", cDBS::bndOut, ", ");
   selectAllTimer->bind(useeventsDb, "DURATION", cDBS::bndOut, ", ");
   selectAllTimer->clrBindPrefix();
   selectAllTimer->build(" from %s t left outer join %s e",
                         timerDb->TableName(), "eventsviewplain");
   selectAllTimer->build(" on (t.eventid = e.cnt_useid) and e.updflg in (%s)", cEventState::getVisible());
   // selectAllTimer->build(" where ");
   // selectAllTimer->bindInChar("t", "STATE", &timerIncState);
   // selectAllTimer->bindInChar("t", "STATE", &timerExcState, " and not ");
   // selectAllTimer->bindInChar("t", "ACTION", &timerIncAction, " and ");
   // selectAllTimer->bindInChar("t", "ACTION", &timerExcAction, " and not ");

   status += selectAllTimer->prepare();

   // select *
   //   from timers where
   //     id = ?

   selectTimerById = new cDbStatement(timerDb);

   selectTimerById->build("select ");
   selectTimerById->bindAllOut();
   selectTimerById->build(" from %s where ", timerDb->TableName());
   selectTimerById->bind("ID", cDBS::bndIn | cDBS::bndSet);

   status += selectTimerById->prepare();

   // select *
   //   from timers where
   //     state not in ('D','E','-')
   //     and ifnull(action, '') <> 'D'     -- delete requested, not yet done by the vdr
   //     eventid = ? and channelid = ?

   selectTimerByEventId = new cDbStatement(timerDb);

   selectTimerByEventId->build("select ");
   selectTimerByEventId->bindAllOut();
   selectTimerByEventId->build(" from %s where ", timerDb->TableName());
   selectTimerByEventId->build(" %s not in ('D', 'E', '-')", timerDb->getField("STATE")->getDbName());
   selectTimerByEventId->build(" and ifnull(%s, '') <> 'D'", timerDb->getField("ACTION")->getDbName());
   selectTimerByEventId->bind("EVENTID", cDBS::bndIn | cDBS::bndSet, " and ");
   selectTimerByEventId->bind("CHANNELID", cDBS::bndIn | cDBS::bndSet, " and ");

   status += selectTimerByEventId->prepare();

   // select *
   //  from searchtimers
   //  where state <> 'D'

   selectAllSearchTimer = new cDbStatement(searchtimerDb);

   selectAllSearchTimer->build("select ");
   selectAllSearchTimer->bindAllOut();
   selectAllSearchTimer->build(" from %s where ", searchtimerDb->TableName());
   selectAllSearchTimer->build(" %s <> 'D'",
                               searchtimerDb->getField("STATE")->getDbName());

   status += selectAllSearchTimer->prepare();

   // update searchtimers set autotimername = ?
   //    whrer autotimerid = ?

   updateTimerAName = new cDbStatement(timerDb);

   updateTimerAName->build("update %s set ", timerDb->TableName());
   updateTimerAName->bind("AUTOTIMERNAME", cDBS::bndIn | cDBS::bndSet);
   updateTimerAName->build(" where ");
   updateTimerAName->bind("AUTOTIMERID", cDBS::bndIn | cDBS::bndSet);

   status += updateTimerAName->prepare();

   // update timersdonedb set autotimername = ?
   //    whrer autotimerid = ?

   updateDoneAName = new cDbStatement(timersDoneDb);

   updateDoneAName->build("update %s set ", timersDoneDb->TableName());
   updateDoneAName->bind("AUTOTIMERNAME", cDBS::bndIn | cDBS::bndSet);
   updateDoneAName->build(" where ");
   updateDoneAName->bind("AUTOTIMERID", cDBS::bndIn | cDBS::bndSet);

   status += updateDoneAName->prepare();

   // select *, inssp, updsp
   //   from timers
   //   where ACTION != 'A'

   selectPendingTimerActions = new cDbStatement(timerDb);

   selectPendingTimerActions->build("select ");
   selectPendingTimerActions->bindAllOut();
   selectPendingTimerActions->bind("INSSP", cDBS::bndOut, ", ");
   selectPendingTimerActions->bind("UPDSP", cDBS::bndOut, ", ");
   selectPendingTimerActions->build(" from %s where %s != 'A'",    // taAssumed
                                 timerDb->TableName(),
                                 timerDb->getField("ACTION")->getDbName());

   status += selectPendingTimerActions->prepare();

   // select comptitle, compshorttext, episodecompshortname, episodecomppartname, state, channelid, starttime
   //   from timersdone
   //   where state in ('R','Q','C')

   selectDoneKeys = new cDbStatement(timersDoneDb);

   selectDoneKeys->build("select ");
   selectDoneKeys->bind("COMPTITLE", cDBS::bndOut);
   selectDoneKeys->bind("COMPSHORTTEXT", cDBS::bndOut, ", ");
   selectDoneKeys->bind("EPISODECOMPSHORTNAME", cDBS::bndOut, ", ");
   selectDoneKeys->bind("EPISODECOMPPARTNAME", cDBS::bndOut, ", ");
   selectDoneKeys->bind("STATE", cDBS::bndOut, ", ");
   selectDoneKeys->bind("CHANNELID", cDBS::bndOut, ", ");
   selectDoneKeys->bind("STARTTIME", cDBS::bndOut, ", ");
   selectDoneKeys->build(" from %s where %s in ('%c','%c','%c')", timersDoneDb->TableName(),
                         timersDoneDb->getField("STATE")->getDbName(),
                         tdsRecordingDone, tdsTimerRequested, tdsTimerCreated);

   status += selectDoneKeys->prepare();

   // select count(id), max(updsp)
   //   from timersdone

   selectDoneVersion = new cDbStatement(timersDoneDb);

   selectDoneVersion->build("select ");
   selectDoneVersion->bind("ID", cDBS::bndOut, "count(");
   selectDoneVersion->bind("UPDSP", cDBS::bndOut, "), max(");
   selectDoneVersion->build(") from %s", timersDoneDb->TableName());

   status += selectDoneVersion->prepare();

   // select title, shorttext, episodecompshortname, episodecomppartname, channelid, eventid
   //   from recordinglist
   //   where (state not in ('D','R') or state is null)

   selectRecordingKeys = new cDbStatement(recordingListDb);

   selectRecordingKeys->build("select ");
   selectRecordingKeys->bind("TITLE", cDBS::bndOut);
   selectRecordingKeys->bind("SHORTTEXT", cDBS::bndOut, ", ");
   selectRecordingKeys->bind("EPISODECOMPSHORTNAME", cDBS::bndOut, ", ");
   selectRecordingKeys->bind("EPISODECOMPPARTNAME", cDBS::bndOut, ", ");
   selectRecordingKeys->bind("CHANNELID", cDBS::bndOut, ", ");
   selectRecordingKeys->bind("EVENTID", cDBS::bndOut, ", ");
   selectRecordingKeys->build(" from %s where (%s not in ('D','R') or %s is null)", recordingListDb->TableName(),
                              recordingListDb->getField("STATE")->getDbName(),
                              recordingListDb->getField("STATE")->getDbName());

   status += selectRecordingKeys->prepare();

   // select count(starttime), max(updsp)
   //   from recordinglist

   selectRecordingVersion = new cDbStatement(recordingListDb);

   selectRecordingVersion->build("select ");
   selectRecordingVersion->bind("STARTTIME", cDBS::bndOut, "count(");
   selectRecordingVersion->bind("UPDSP", cDBS::bndOut, "), max(");
   selectRecordingVersion->build(") from %s", recordingListDb->TableName());

   status += selectRecordingVersion->prepare();

   // select channelname
   //    from channelmap
   //    where channelid = ?
   //      and channelname is not null

   selectMapById = new cDbStatement(mapDb);

   selectMapById->build("select ");
   selectMapById->bind("ChannelName", cDBS::bndOut);
   selectMapById->build(" from %s where ", mapDb->TableName());
   selectMapById->bind("ChannelId", cDBS::bndIn | cDBS::bndSet);
   selectMapById->build(" and channelname is not null and channelname <> ''");

   status += selectMapById->prepare();

   // update channelmap set ord = ?, visible = ?
   //    where channelid = ?
   //  (channelname and channelgroup are maintained by the epg2vdr master from the VDR channels)

   updateMap = new cDbStatement(mapDb);

   updateMap->build("update %s set ", mapDb->TableName());
   updateMap->bind("ORDER", cDBS::bndIn | cDBS::bndSet);
   updateMap->bind("VISIBLE", cDBS::bndIn | cDBS::bndSet, ", ");
   updateMap->build(" where ");
   updateMap->bind("CHANNELID", cDBS::bndIn | cDBS::bndSet);

   status += updateMap->prepare();

   // update channelmap set ord = ?, visible = ?, channelgroup = ?
   //    where channelid = ?
   //  (the groups are defined by the central channel list)

   updateMapByList = new cDbStatement(mapDb);

   updateMapByList->build("update %s set ", mapDb->TableName());
   updateMapByList->bind("ORDER", cDBS::bndIn | cDBS::bndSet);
   updateMapByList->bind("VISIBLE", cDBS::bndIn | cDBS::bndSet, ", ");
   updateMapByList->bind("CHANNELGROUP", cDBS::bndIn | cDBS::bndSet, ", ");
   updateMapByList->build(" where ");
   updateMapByList->bind("CHANNELID", cDBS::bndIn | cDBS::bndSet);

   status += updateMapByList->prepare();

   // select *, updsp from channellist order by pos

   selectChannelList = new cDbStatement(channelListDb);

   selectChannelList->build("select ");
   selectChannelList->bindAllOut();
   selectChannelList->bind("UPDSP", cDBS::bndOut, ", ");     // meta field, not part of bindAllOut()
   selectChannelList->build(" from %s order by %s", channelListDb->TableName(),
                            channelListDb->getField("POS")->getDbName());

   status += selectChannelList->prepare();

   // select name from channellist where channelid = ?

   selectListById = new cDbStatement(channelListDb);

   selectListById->build("select ");
   selectListById->bind("NAME", cDBS::bndOut);
   selectListById->build(" from %s where ", channelListDb->TableName());
   selectListById->bind("CHANNELID", cDBS::bndIn | cDBS::bndSet);

   status += selectListById->prepare();

   // channel logos (without the image) and their selection, all or by channelid

   selectAllLogos = new cDbStatement(channelLogoDb);

   selectAllLogos->build("select ");
   selectAllLogos->bind("CHANNELID", cDBS::bndOut);
   selectAllLogos->bind("SOURCE", cDBS::bndOut, ", ");
   selectAllLogos->bind("VARIANT", cDBS::bndOut, ", ");
   selectAllLogos->bind("FORMAT", cDBS::bndOut, ", ");
   selectAllLogos->bind("NAME", cDBS::bndOut, ", ");
   selectAllLogos->bind("CHANNELNAME", cDBS::bndOut, ", ");
   selectAllLogos->bind("MATCHING", cDBS::bndOut, ", ");
   selectAllLogos->bind("UPDSP", cDBS::bndOut, ", ");
   selectAllLogos->build(" from %s", channelLogoDb->TableName());

   status += selectAllLogos->prepare();

   selectLogosById = new cDbStatement(channelLogoDb);

   selectLogosById->build("select ");
   selectLogosById->bind("CHANNELID", cDBS::bndOut);
   selectLogosById->bind("SOURCE", cDBS::bndOut, ", ");
   selectLogosById->bind("VARIANT", cDBS::bndOut, ", ");
   selectLogosById->bind("FORMAT", cDBS::bndOut, ", ");
   selectLogosById->bind("NAME", cDBS::bndOut, ", ");
   selectLogosById->bind("CHANNELNAME", cDBS::bndOut, ", ");
   selectLogosById->bind("MATCHING", cDBS::bndOut, ", ");
   selectLogosById->bind("UPDSP", cDBS::bndOut, ", ");
   selectLogosById->build(" from %s where ", channelLogoDb->TableName());
   selectLogosById->bind("CHANNELID", cDBS::bndIn | cDBS::bndSet);

   status += selectLogosById->prepare();

   selectAllLogoSel = new cDbStatement(channelLogoSelDb);

   selectAllLogoSel->build("select ");
   selectAllLogoSel->bind("CHANNELID", cDBS::bndOut);
   selectAllLogoSel->bind("SOURCE", cDBS::bndOut, ", ");
   selectAllLogoSel->bind("VARIANT", cDBS::bndOut, ", ");
   selectAllLogoSel->bind("LOGONAME", cDBS::bndOut, ", ");
   selectAllLogoSel->bind("CHANNELNAME", cDBS::bndOut, ", ");
   selectAllLogoSel->bind("UPDSP", cDBS::bndOut, ", ");
   selectAllLogoSel->build(" from %s", channelLogoSelDb->TableName());

   status += selectAllLogoSel->prepare();

   selectLogoSelById = new cDbStatement(channelLogoSelDb);

   selectLogoSelById->build("select ");
   selectLogoSelById->bind("CHANNELID", cDBS::bndOut);
   selectLogoSelById->bind("SOURCE", cDBS::bndOut, ", ");
   selectLogoSelById->bind("VARIANT", cDBS::bndOut, ", ");
   selectLogoSelById->bind("LOGONAME", cDBS::bndOut, ", ");
   selectLogoSelById->bind("CHANNELNAME", cDBS::bndOut, ", ");
   selectLogoSelById->bind("UPDSP", cDBS::bndOut, ", ");
   selectLogoSelById->build(" from %s where ", channelLogoSelDb->TableName());
   selectLogoSelById->bind("CHANNELID", cDBS::bndIn | cDBS::bndSet);

   status += selectLogoSelById->prepare();

   // released logos, without the image

   selectLogoRel = new cDbStatement(channelLogoRelDb);

   selectLogoRel->build("select ");
   selectLogoRel->bind("CHANNELID", cDBS::bndOut);
   selectLogoRel->bind("NAME", cDBS::bndOut, ", ");
   selectLogoRel->bind("SOURCE", cDBS::bndOut, ", ");
   selectLogoRel->bind("VARIANT", cDBS::bndOut, ", ");
   selectLogoRel->bind("LOGOUPDSP", cDBS::bndOut, ", ");
   selectLogoRel->build(" from %s", channelLogoRelDb->TableName());

   status += selectLogoRel->prepare();

   // select name, ip, svdrp from vdrs
   //    where state = 'attached' and svdrp > 0 and master = 'Y'

   selectMasterVdr = new cDbStatement(vdrDb);

   selectMasterVdr->build("select ");
   selectMasterVdr->bind("NAME", cDBS::bndOut);
   selectMasterVdr->bind("IP", cDBS::bndOut, ", ");
   selectMasterVdr->bind("SVDRP", cDBS::bndOut, ", ");
   selectMasterVdr->build(" from %s where state = 'attached' and svdrp > 0 and master = 'Y'", vdrDb->TableName());

   status += selectMasterVdr->prepare();

   // ----------
   // select channelname
   //   from channelmap
   //   where channelid = ?

   selectChannelFromMap = new cDbStatement(mapDb);

   selectChannelFromMap->build("select ");
   selectChannelFromMap->bind("CHANNELNAME", cDBS::bndOut);
   selectChannelFromMap->bind("UNKNOWNATVDR", cDBS::bndOut, ", ");
   selectChannelFromMap->build(" from %s where ", mapDb->TableName());
   selectChannelFromMap->bind("CHANNELID", cDBS::bndIn | cDBS::bndSet);

   status += selectChannelFromMap->prepare();

   // ----------
   // select * from recordingdirs
   //   where owner = ?

   selectRecordingDirs = new cDbStatement(recordingDirDb);

   selectRecordingDirs->build("select ");
   selectRecordingDirs->bindAllOut();
   selectRecordingDirs->build(" from %s order by vdruuid, directory", recordingDirDb->TableName());

   status += selectRecordingDirs->prepare();

   // ----------
   // select * from users
   //   where passwd = ?

   selectUserByMd5 = new cDbStatement(userDb);

   selectUserByMd5->build("select ");
   selectUserByMd5->bindAllOut();
   selectUserByMd5->build(" from %s where ", userDb->TableName());
   selectUserByMd5->bind("PASSWD", cDBS::bndIn | cDBS::bndSet);
   // selectUserByMd5->bindText("md5(passwd)", userDb->getValue("passwd"), "=");

   status += selectUserByMd5->prepare();

   // ----------
   // select *
   //   from recordinglist

   selectAllRecordings = new cDbStatement(recordingListDb);

   selectAllRecordings->build("select ");
   selectAllRecordings->setBindPrefix("r.");
   selectAllRecordings->bindAllOut();
   selectAllRecordings->setBindPrefix("v.");
   selectAllRecordings->bind(vdrDb, "SHAREINWEB", cDBS::bndOut, ", ");
   selectAllRecordings->clrBindPrefix();
   selectAllRecordings->build(" from %s r, %s v where",
                              recordingListDb->TableName(),
                              vdrDb->TableName());
   selectAllRecordings->build(" r.%s = v.%s",
                              recordingListDb->getField("VDRUUID")->getDbName(),
                              vdrDb->getField("UUID")->getDbName());
   selectAllRecordings->build(" and (r.%s <> 'D' or r.%s is null)",
                              recordingListDb->getField("STATE")->getDbName(),
                              vdrDb->getField("STATE")->getDbName());

   status += selectAllRecordings->prepare();

   // ----------
   // duplicate recordings - same title and short text (like the epg2vdr menu 'Duplicate recordings'),
   //   the same recording may be listed by several VDRs -> count distinct md5path
   //
   // select r.*, v.shareinweb
   //   from recordinglist r
   //     join (select title dbl_t, ifnull(shorttext,'') dbl_s from recordinglist
   //             where (state <> 'D' or state is null)
   //             group by dbl_t, dbl_s having count(distinct md5path) > 1) d
   //       on r.title = d.dbl_t and ifnull(r.shorttext,'') = d.dbl_s,
   //     vdrs v
   //   where r.vdruuid = v.uuid and (r.state <> 'D' or r.state is null)
   //   order by r.title, r.shorttext, r.starttime

   selectDoubleRecordings = new cDbStatement(recordingListDb);

   selectDoubleRecordings->build("select ");
   selectDoubleRecordings->setBindPrefix("r.");
   selectDoubleRecordings->bindAllOut();
   selectDoubleRecordings->setBindPrefix("v.");
   selectDoubleRecordings->bind(vdrDb, "SHAREINWEB", cDBS::bndOut, ", ");
   selectDoubleRecordings->clrBindPrefix();
   selectDoubleRecordings->build(" from %s r join (select title dbl_t, ifnull(shorttext,'') dbl_s from %s"
                                 " where (state <> 'D' or state is null)"
                                 " group by dbl_t, dbl_s having count(distinct md5path) > 1) d"
                                 " on r.title = d.dbl_t and ifnull(r.shorttext,'') = d.dbl_s, %s v"
                                 " where r.vdruuid = v.uuid and (r.state <> 'D' or r.state is null)"
                                 " order by r.title, r.shorttext, r.starttime",
                                 recordingListDb->TableName(), recordingListDb->TableName(), vdrDb->TableName());

   status += selectDoubleRecordings->prepare();

   // recordings matching an event, compared normalized (lower case, without blanks and punctuation):
   //   same title, title starting with the one of the event (e.g. '<title> - Der Film', at least 6 chars)
   //   or a levenshtein distance of the title <= 15%, best matches (title, then shorttext) first
   //
   // select *,
   //    100 - ifNull(epglvr(norm(title), p.nt), 100),
   //    100 - ifNull(epglvr(norm(shorttext), p.ns), 100)
   //   from recordinglist, (select norm(?) nt, norm(?) ns) p
   //   where (state <> 'D' or state is null)
   //     and (norm(title) = p.nt
   //          or (char_length(p.nt) >= 6 and norm(title) like concat(p.nt, '%'))
   //          or epglvr(norm(title), p.nt) <= 15)
   //   order by <title match> desc, <shorttext match> desc

   const char* normTitle = "regexp_replace(lower(title), '[[:space:][:punct:]]', '')";
   const char* densTitle = "100 - ifNull(epglvr(regexp_replace(lower(title), '[[:space:][:punct:]]', ''), p.nt), 100)";
   const char* densShorttext = "100 - ifNull(epglvr(regexp_replace(lower(shorttext), '[[:space:][:punct:]]', ''), p.ns), 100)";

   matchDensityTitle.setField(&matchDensityTitleDef);
   matchDensityShorttext.setField(&matchDensityShorttextDef);

   selectRecordingForEventByLv = new cDbStatement(recordingListDb);

   selectRecordingForEventByLv->build("select ");
   selectRecordingForEventByLv->bindAllOut();
   selectRecordingForEventByLv->bindTextFree(", ", &matchDensityTitle, cDBS::bndOut);
   selectRecordingForEventByLv->build("%s", densTitle);
   selectRecordingForEventByLv->bindTextFree(", ", &matchDensityShorttext, cDBS::bndOut);
   selectRecordingForEventByLv->build("%s", densShorttext);
   selectRecordingForEventByLv->build(" from %s,", recordingListDb->TableName());
   selectRecordingForEventByLv->bindTextFree(" (select regexp_replace(lower(?), '[[:space:][:punct:]]', '') nt,",
                                             recordingListDb->getValue("TITLE"), cDBS::bndIn);
   selectRecordingForEventByLv->bindTextFree(" regexp_replace(lower(?), '[[:space:][:punct:]]', '') ns) p",
                                             recordingListDb->getValue("SHORTTEXT"), cDBS::bndIn);
   selectRecordingForEventByLv->build(" where (%s <> 'D' or %s is null)",
                                  recordingListDb->getField("STATE")->getDbName(),
                                  recordingListDb->getField("STATE")->getDbName());
   selectRecordingForEventByLv->build(" and (%s = p.nt or (char_length(p.nt) >= 6 and %s like concat(p.nt, '%%'))"
                                      " or epglvr(%s, p.nt) <= 15)", normTitle, normTitle, normTitle);
   selectRecordingForEventByLv->build(" order by %s desc, %s desc", densTitle, densShorttext);

   status += selectRecordingForEventByLv->prepare();

   // select *
   //   from recordinglist where
   //      state <> 'D'
   //     snd path = ?

   selectRecordingByPath = new cDbStatement(recordingListDb);

   selectRecordingByPath->build("select ");
   selectRecordingByPath->bindAllOut();
   selectRecordingByPath->build(" from %s where ", recordingListDb->TableName());
   selectRecordingByPath->build(" (%s <> 'D' or %s is null)",
                             recordingListDb->getField("STATE")->getDbName(),
                             recordingListDb->getField("STATE")->getDbName());
   selectRecordingByPath->bind("PATH", cDBS::bndIn | cDBS::bndSet, " and ");

   status += selectRecordingByPath->prepare();

   // select *, inssp, updsp
   //   from messages
   //   where STATE != 'D'

   selectPendingMessages = new cDbStatement(messageDb);

   selectPendingMessages->build("select ");
   selectPendingMessages->bindAllOut();
   selectPendingMessages->bind("INSSP", cDBS::bndOut, ", ");
   selectPendingMessages->bind("UPDSP", cDBS::bndOut, ", ");
   selectPendingMessages->build(" from %s where %s != 'D'",
                                messageDb->TableName(),
                                messageDb->getField("STATE")->getDbName());

   status += selectPendingMessages->prepare();

   // ----------
   // select distinct(owner) from parameters
   //   where owner like '@%';

   selectWebUsers = new cDbStatement(parametersDb);

   selectWebUsers->build("select distinct(");
   selectWebUsers->bind("OWNER", cDBS::bndOut);
   selectWebUsers->build(") from %s where %s like '@%%'",
                         parametersDb->TableName(),
                         parametersDb->getField("OWNER")->getDbName());

   status += selectWebUsers->prepare();

   // ---------
   // ....

   status += search->initDb();

   // init some DB values for faster and easier access

   status += vdrDb->init(vdrState, "State")
      + vdrDb->init(vdrIp, "Ip")
      + vdrDb->init(vdrSvdrp, "Svdrp")
      + vdrDb->init(vdrUuid, "UUID")

      + useeventsDb->init(eventsUpdSp, "UpdSp")
      + useeventsDb->init(eventsGenre, "Genre")
      + useeventsDb->init(eventsCategory, "Category")
      + useeventsDb->init(eventsTipp, "Tipp")

      + mapDb->init(mapChannelName, "ChannelName")
      + mapDb->init(mapChannelId, "ChannelId")
      + mapDb->init(mapSource, "Source")

      + imageRefDb->init(imagerefImgName, "ImgName")
      + imageDb->init(imageUpdSp, "UpdSp")
      + imageDb->init(imageImage, "Image")

      + movieActorDb->init(movieactorActorId, "ActorId")
      + movieMediaDb->init(moviemediaMediaContent, "MediaContent")
      + movieMediaDb->init(moviemediaMediaType, "MediaType")
      + seriesEpisodeDb->init(seriesepisodeSeasonNumber, "SeasonNumber")
      + seriesEpisodeDb->init(seriesepisodeEpisodeId, "EpisodeId")

      + seriesMediaDb->init(seriesmediaMediaContent, "MediaContent")
      + seriesMediaDb->init(seriesmediaMediaType, "MediaType")
      + seriesMediaDb->init(seriesmediaActorId, "ActorId");

   return status;
}

//***************************************************************************
// ExitDb
//***************************************************************************

int cEpgHttpd::exitDb()
{
   search->exitDb();
   cParameters::exitDb();

   delete selectEventsAt;            selectEventsAt = 0;
   delete selectEventsNext;          selectEventsNext = 0;
   delete selectEventsStartInRange;  selectEventsStartInRange = 0;
   delete selectGenres;              selectGenres = 0;
   delete selectCategories;          selectCategories = 0;
   delete selectTipps;               selectTipps = 0;
   delete selectEvent;               selectEvent = 0;
   delete selectEventByTime;         selectEventByTime = 0;
   delete selectAllMap;              selectAllMap = 0;
   delete selectMapById;             selectMapById = 0;
   delete selectVdrs;                selectVdrs = 0;
   delete selectUsers;               selectUsers = 0;
   delete updateMap;                 updateMap = 0;
   delete updateMapByList;           updateMapByList = 0;
   delete selectChannelList;         selectChannelList = 0;
   delete selectListById;            selectListById = 0;
   delete selectAllLogos;            selectAllLogos = 0;
   delete selectLogosById;           selectLogosById = 0;
   delete selectAllLogoSel;          selectAllLogoSel = 0;
   delete selectLogoSelById;         selectLogoSelById = 0;
   delete selectLogoRel;             selectLogoRel = 0;
   delete selectMasterVdr;           selectMasterVdr = 0;
   delete updateTimerAName;          updateTimerAName = 0;
   delete updateDoneAName;           updateDoneAName = 0;

   delete selectAllTimer;            selectAllTimer = 0;
   delete selectTimerById;           selectTimerById = 0;
   delete selectTimerByEventId;      selectTimerByEventId = 0;
   delete selectAllSearchTimer;      selectAllSearchTimer = 0;
   delete selectMovie;               selectMovie = 0;
   delete selectMovieActors;         selectMovieActors = 0;
   delete selectMovieMedia;          selectMovieMedia = 0;
   delete selectSerie;               selectSerie = 0;
   delete selectSeriesEpisode;       selectSeriesEpisode = 0;
   delete selectSeriesMedia;         selectSeriesMedia = 0;
   delete selectPendingTimerActions; selectPendingTimerActions = 0;
   delete selectDoneKeys;            selectDoneKeys = 0;
   delete selectDoneVersion;         selectDoneVersion = 0;
   delete selectRecordingKeys;       selectRecordingKeys = 0;
   delete selectRecordingVersion;    selectRecordingVersion = 0;
   delete selectActiveVdrs;          selectActiveVdrs = 0;
   delete selectRecordingDirs;       selectRecordingDirs = 0;
   delete selectRecordingByPath;     selectRecordingByPath = 0;
   delete selectRecordingForEventByLv; selectRecordingForEventByLv = 0;
   delete selectDoubleRecordings;      selectDoubleRecordings = 0;
   delete selectChannelFromMap;      selectChannelFromMap = 0;
   delete selectPendingMessages;     selectPendingMessages = 0;
   delete selectWebUsers;            selectWebUsers = 0;

   delete timerDb;                   timerDb = 0;
   delete timersDoneDb;              timersDoneDb = 0;
   delete searchtimerDb;             searchtimerDb = 0;
   delete vdrDb;                     vdrDb = 0;
   delete useeventsDb;               useeventsDb = 0;
   delete mapDb;                     mapDb = 0;
   delete channelListDb;             channelListDb = 0;
   delete channelLogoDb;             channelLogoDb = 0;
   delete channelLogoSelDb;          channelLogoSelDb = 0;
   delete channelLogoRelDb;          channelLogoRelDb = 0;
   delete imageDb;                   imageDb = 0;
   delete imageRefDb;                imageRefDb = 0;
   delete movieDb;                   movieDb = 0;
   delete movieActorsDb;             movieActorsDb = 0;
   delete movieActorDb;              movieActorDb = 0;
   delete movieMediaDb;              movieMediaDb = 0;
   delete seriesDb;                  seriesDb = 0;
   delete seriesEpisodeDb;           seriesEpisodeDb = 0;
   delete seriesMediaDb;             seriesMediaDb= 0;
   delete seriesActorsDb;            seriesActorsDb = 0;
   delete recordingDirDb;            recordingDirDb = 0;
   delete recordingListDb;           recordingListDb = 0;
   delete recordingImageDb;          recordingImageDb = 0;
   delete userDb;                    userDb = 0;
   delete messageDb;                 messageDb = 0;

   delete connection;                connection = 0;

   return done;
}

//***************************************************************************
// Loop
//***************************************************************************

int cEpgHttpd::loop()
{
   while (!doShutDown())
   {
      cSystemNotification::check();
      hlsHousekeeping();
      sleep(1);
   }

   hlsHousekeeping(yes);          // stop all ffmpeg

   return done;
}

//***************************************************************************
// Check Connection
//***************************************************************************

int cEpgHttpd::checkConnection()
{
   // check connection

   if (!dbConnected(yes))
   {
      static int retry {0};

      tell(eloWarning, "Trying to re-connect to database!");
      retry++;

      if (initDb() != success)
      {
         tell(eloWarning, "Retry #%d failed!", retry);
         exitDb();

         return fail;
      }

      retry = 0;
      tell(eloWarning, "Connection established successfull!");
   }

   return success;
}

//***************************************************************************
// Check Session
//***************************************************************************

int cEpgHttpd::setSession(const char* sessionId)
{
   std::map<std::string,Session>::iterator it;
   Session* s;

   currentSession = 0;
   loginWithSession = yes;

   if ((it = sessions.find(std::string(sessionId))) != sessions.end())
   {
      s =  &it->second;

      if (time(0) > s->last + tmeSecondsPerHour)
      {
         tell(eloInfo, "Session '%s' for user '%s' expired, removing it", s->id.c_str(), s->user.c_str());
         sessions.erase(it);
         return fail;
      }

      tell(eloDetail, "Session now '%s' for user '%s'", s->id.c_str(), s->user.c_str());

      currentSession = s;
      currentSession->last = time(0);

      return success;
   }

   return fail;
}

//***************************************************************************
// Need Login
//***************************************************************************

int cEpgHttpd::needLogin()
{
   long int need = no;

   getParameter("webif", "needLogin", need);

   return need;
}

//***************************************************************************
// Is Admin
//  - independent of 'needLogin', without a session nobody is admin
//***************************************************************************

bool cEpgHttpd::isAdmin()
{
   return currentSession && hasUserMask(currentSession->rights, umAdmin);
}

//***************************************************************************
// Has Rights
//***************************************************************************

int cEpgHttpd::hasRights(const char* url, json_t* response, int& statusCode)
{
   UserMask mask = toRightMask(url);

   statusCode = MHD_HTTP_OK;

   if (!needLogin())
   {
      if (mask != umAdmin || isAdmin())
         return yes;

      // the admin right is needed even without 'needLogin', 401 only if a session is expired

      statusCode = buildResponse(response, loginWithSession && !currentSession ? MHD_HTTP_UNAUTHORIZED : MHD_HTTP_FORBIDDEN,
                                 "Rejecting '%s' request, admin login needed!", url);
      return no;
   }

   tell(eloDetail, "Checking rights of '%s' for user '%s' with%s session", url,
        currentSession ? currentSession->user.c_str() : "<null>",
        currentSession ? "" : "out");

   if (!currentSession || !hasUserMask(currentSession->rights, mask))
   {
      if (currentSession)
      {
         statusCode = buildResponse(response, MHD_HTTP_FORBIDDEN, "Rejecting '%s' request of user "
                                    "'%s' due to insufficient rights!",
                                    url, currentSession->user.c_str());
         return no;
      }
      else if (!hasUserMask(umNologin, mask))
      {
         statusCode = buildResponse(response, MHD_HTTP_UNAUTHORIZED, "Rejecting '%s' request, missing login!", url);
         return no;
      }
   }

   // special case, request has invalid or expired session
   //  -> reject even in umNologin case

   if (!currentSession && loginWithSession)
   {
      statusCode = buildResponse(response, MHD_HTTP_UNAUTHORIZED, "Rejecting '%s' request "
                                 "due to invalid session!", url);
      return no;
   }

   return yes;
}

//***************************************************************************
// Build Response
//***************************************************************************

int cEpgHttpd::buildResponse(json_t* obj, int state, const char* format, ...)
{
   va_list ap;
   json_t* oResult = json_object();
   char* messageTxt {};

   // {"result": {"state": 200, "message": "success"}}

   va_start(ap, format);
   vasprintf(&messageTxt, format, ap);
   va_end(ap);

   if (state != MHD_HTTP_OK)
      tell("Error: %s", messageTxt);

   json_object_set_new(oResult, "state", json_integer(state));
   json_object_set_new(oResult, "message", json_string(messageTxt));
   json_object_set_new(obj, "result", oResult);

   free(messageTxt);

   return state;
}

//***************************************************************************
// Method Of
//***************************************************************************

const char* cEpgHttpd::methodOf(const char* url)
{
   const char* p;

   if (url && (p = strchr(url+1, '/')))
      return p+1;

   return "";
}

//***************************************************************************
// Perform Data Request
//***************************************************************************

int cEpgHttpd::performDataRequest(MHD_Connection* tcp, const char* url, MemoryStruct* data)
{
   const char* method = methodOf(url);
   const char* encoding = MHD_lookup_connection_value(tcp, MHD_HEADER_KIND, "Accept-Encoding");
   json_t* response = json_object();
   int statusCode = MHD_HTTP_OK;
   int jsonResponse = yes;

   if (checkConnection() != success)                // check connection ..
   {
      statusCode = buildResponse(response, MHD_HTTP_SERVICE_UNAVAILABLE, "Lost database connection, retry later");
   }

   else if (!hasRights(url, response, statusCode))  // check rights ..
   {
      // ...
   }

   else
   {
      data->modTime = time(0);

      if (strcmp(method, "events") == 0)
         statusCode = doEvents(tcp, response);
      else if (strcmp(method, "timers") == 0)
         statusCode = doTimers(tcp, response);
      else if (strcmp(method, "recordings") == 0)
         statusCode = doRecordings(tcp, response);
      else if (strcmp(method, "recording") == 0)
         statusCode = doRecording(tcp, response);
      else if (strcmp(method, "parameters") == 0)
      {
         initLiveStreamUrl();       // preset not done yet -> check again (at most every 5 minutes)
         statusCode = doParameters(tcp, response);
      }
      else if (strcmp(method, "recordingdirs") == 0)
         statusCode = doRecDirs(tcp, response);
      else if (strcmp(method, "pendingtimerjobs") == 0)
         statusCode = doTimerJobs(tcp, response);
      else if (strcmp(method, "messages") == 0)
         statusCode = doMessages(tcp, response);
      else if (strcmp(method, "donetimers") == 0)
         statusCode = doDoneTimers(tcp, response);
      else if (strcmp(method, "donetimer") == 0)
         statusCode = doDoneTimer(tcp, response);
     else if (strcmp(method, "searchtimers") == 0)
         statusCode = doSearchtimers(tcp, response);
      else if (strcmp(method, "event") == 0)
         statusCode = doEvent(tcp, response, data);
      else if (strcmp(method, "channels") == 0)
         statusCode = doChannels(tcp, response);
      else if (strcmp(method, "channellogoinfo") == 0)
         statusCode = doChannelLogoInfo(tcp, response);
      else if (strcmp(method, "genres") == 0)
         statusCode = doGenres(tcp, response);
      else if (strcmp(method, "categories") == 0)
         statusCode = doCategories(tcp, response);
      else if (strcmp(method, "tipps") == 0)
         statusCode = doTipps(tcp, response);
      else if (strcmp(method, "vdrs") == 0)
         statusCode = doVdrs(tcp, response);
      else if (strcmp(method, "channellist") == 0)
         statusCode = doChannelList(tcp, response);
      else if (strcmp(method, "channelmap") == 0)
         statusCode = doChannelMap(tcp, response);
      else if (strcmp(method, "vdr-channellist") == 0)
         statusCode = doVdrChannelList(tcp, response);
      else if (strcmp(method, "missinglogos") == 0)
         statusCode = doMissingLogos(tcp, response);
      else if (strcmp(method, "channellogos") == 0)
         statusCode = doChannelLogos(tcp, response);
      else if (strcmp(method, "users") == 0)
         statusCode = doUsers(tcp, response);
      else if (strcmp(method, "updatesearchtimer") == 0)
         statusCode = doUpdateSearchtimer(tcp, response);
      else if (strcmp(method, "updaterecordings") == 0)
         statusCode = doUpdateRecordingTable(tcp, response);
      else if (strcmp(method, "updateepg") == 0)
         statusCode = doUpdateEpg(tcp, response);
      else if (strcmp(method, "wakeupvdr") == 0)
         statusCode = doWakeupVdr(tcp, response);
      else if (strcmp(method, "renamerecording") == 0)
         statusCode = doRenameRecording(tcp, response);
      else if (strcmp(method, "replayrecording") == 0)
         statusCode = doReplayRecording(tcp, response);
      else if (strcmp(method, "deleterecording") == 0)
         statusCode = doDeleteRecording(tcp, response);
      else if (strcmp(method, "recstreaminfo") == 0)
         statusCode = doRecStreamInfo(tcp, response);
      else if (strcmp(method, "rechlsstart") == 0)
         statusCode = doRecHlsStart(tcp, response);
      else if (strcmp(method, "livehlsstart") == 0)
         statusCode = doLiveHlsStart(tcp, response);
      else if (strcmp(method, "rechlsstate") == 0)
         statusCode = doRecHlsState(tcp, response);
      else if (strcmp(method, "rechlsstop") == 0)
         statusCode = doRecHlsStop(tcp, response);
      else if (strcmp(method, "channelswitch") == 0)
         statusCode = doChannelSwitch(tcp, response);
      else if (strcmp(method, "hitkey") == 0)
         statusCode = doHitKey(tcp, response);
      else if (strcmp(method, "log") == 0)
         statusCode = doLog(tcp, response);
      else if (strcmp(method, "debug") == 0)
         statusCode = doDebug(tcp, response);
      else
      {
         // requests with *non* json response (data buffer is ready - nothing to prepare later)

         jsonResponse = no;

         if (strcmp(method, "channellogo") == 0)
            statusCode = doChannelLogo(tcp, response, data);
         else if (strcmp(method, "eventimg") == 0)
            statusCode = doImage(tcp, response, data);
         else if (strcmp(method, "moviemedia") == 0)
            statusCode = doMovieMedia(tcp, response, data);
         else if (strcmp(method, "seriesmedia") == 0)
            statusCode = doSeriesMedia(tcp, response, data);
         else if (strcmp(method, "proxy") == 0)
            statusCode = doProxy(tcp, response, data);
         else
         {
            statusCode = buildResponse(response, MHD_HTTP_NOT_FOUND, "Unexpected method '%s' requested, ignoring", method);
            jsonResponse = yes;
         }
      }
   }

   // if json response convert to data

   if (jsonResponse)
   {
      json2Data(response, data, encoding);

      if (EpgdConfig.eloquence & eloDebug2)
         json_dump_file(response, "debug-dump.json", JSON_PRESERVE_ORDER);
   }

   json_decref(response);      // free the json object

   return statusCode;
}

//***************************************************************************
// Perform Http Get
//***************************************************************************

int cEpgHttpd::performHttpGet(MHD_Connection* tcp, const char* inurl, MemoryStruct* data)
{
   int statusCode = MHD_HTTP_OK;
   std::string path = inurl;

   // never leave the directory of the web files (the url is already decoded)
   //   a path without leading '/' (e.g. '../file') isn't valid at all

   if (path.empty() || path[0] != '/' || (path + "/").find("/../") != std::string::npos)
   {
      tell(eloWarning, "Warning: Rejecting request of '%s'", inurl);
      return MHD_HTTP_NOT_FOUND;
   }

   if (!path.empty() && path.back() == '/')   // directory -> its index.html (e.g. "/" or "/next/")
      path += "index.html";

   // directory without trailing '/' (e.g. "/next") -> redirect to "/next/",
   //   otherwise relative links of its index.html would resolve one level too high

   struct stat sb;
   std::string fsPath = std::string(EpgdConfig.httpPath) + "/" + path;

   if (stat(fsPath.c_str(), &sb) == 0 && S_ISDIR(sb.st_mode))
   {
      sprintf(data->name, "%.*s", (int)sizeof(data->name)-2, path.c_str());
      strcat(data->name, "/");
      return MHD_HTTP_FOUND;
   }

   const char* url = path.c_str();

   data->modTime = getModTimeOf(url, "");

   tell(eloDebug, "file: %s; expire: %s", l2pTime(data->modTime).c_str(), l2pTime(data->expireAt).c_str());

   if (!data->expireAt || data->modTime > data->expireAt)
   {
      if (loadFromFs(data, url, "") == success)
      {
         const char* encoding = MHD_lookup_connection_value(tcp, MHD_HEADER_KIND, "Accept-Encoding");

         sprintf(data->name, "%.*s", (int)sizeof(data->name)-1, url);

         if (encoding && strstr(encoding, "gzip"))
         {
            if (data->toGzip() != success)
               statusCode = 500;
         }
      }
      else
      {
         statusCode = MHD_HTTP_NOT_FOUND;
      }
   }
   else
   {
      statusCode = MHD_HTTP_NOT_MODIFIED;
   }

   return statusCode;
}

//***************************************************************************
// Perform Post Data
//***************************************************************************

int cEpgHttpd::performPostData(const char* url, MemoryStruct* data)
{
   int statusCode = MHD_HTTP_OK;
   json_t* response = json_object();
   json_error_t error;
   json_t* jInData = json_loads(data->memory, 0, &error);

   tell(eloWebSock, "<- post (%s) '%s'", url, data->memory);

   if (!jInData)
   {
      statusCode = buildResponse(response, MHD_HTTP_UNSUPPORTED_MEDIA_TYPE, "Ignoring invalid post object [%s]", data->memory);
   }

   else if (checkConnection() != success)           // check db connection ..
   {
      statusCode = buildResponse(response, MHD_HTTP_SERVICE_UNAVAILABLE, "Lost database connection, retry later");
   }

   else if (!hasRights(url, response, statusCode))  // check rights ..
   {
      // ...
   }

   else
   {
      // dispatch post requests

      if (strcmp(url, "/data/save-channels") == 0)
         statusCode = storeChannels(jInData, response);
      else if (strcmp(url, "/data/delete-timerjobs") == 0)
         statusCode = deleteTimerJobs(jInData, response);
      else if (strcmp(url, "/data/store-donetimers") == 0)
         statusCode = storeDoneTimers(jInData, response);
      else if (strcmp(url, "/data/save-timer") == 0)
         statusCode = storeTimerJob(jInData, response);
      else if (strcmp(url, "/data/save-searchtimer") == 0)
         statusCode = storeSearchTimer(jInData, response);
      else if (strcmp(url, "/data/save-parameters") == 0)
         statusCode = storeParameters(jInData, response);
      else if (strcmp(url, "/data/search") == 0)
         statusCode = doSearch(jInData, response);
      else if (strcmp(url, "/data/sendmail") == 0)
         statusCode = doSendMail(jInData, response);
      else if (strcmp(url, "/data/save-users") == 0)
         statusCode = storeUsers(jInData, response);
      else if (strcmp(url, "/data/delete-vdrs") == 0)
         statusCode = deleteVdrs(jInData, response);
      else if (strcmp(url, "/data/save-vdr") == 0)
         statusCode = saveVdr(jInData, response);
      else if (strcmp(url, "/data/save-channellist") == 0)
         statusCode = saveChannelList(jInData, response);
      else if (strcmp(url, "/data/save-channelmap") == 0)
         statusCode = saveChannelMap(jInData, response);
      else if (strcmp(url, "/data/init-channellist") == 0)
         statusCode = initChannelList(jInData, response);
      else if (strcmp(url, "/data/reload-channelmap") == 0)
         statusCode = reloadChannelMap(jInData, response);
      else if (strcmp(url, "/data/save-channellogos") == 0)
         statusCode = saveChannelLogos(jInData, response);
      else if (strcmp(url, "/data/upload-channellogo") == 0)
         statusCode = uploadChannelLogo(jInData, response);
      else if (strcmp(url, "/data/import-channellogos") == 0)
         statusCode = importChannelLogos(jInData, response);
      else if (strcmp(url, "/data/load-channellogos") == 0)
         statusCode = loadChannelLogos(jInData, response);
      else if (strcmp(url, "/data/release-channellogos") == 0)
         statusCode = releaseChannelLogos(jInData, response);
      else if (strcmp(url, "/data/save-vdrlogos") == 0)
         statusCode = saveVdrLogos(jInData, response);
      else if (strcmp(url, "/data/login") == 0)
         statusCode = doLogin(jInData, response);
      else if (strcmp(url, "/data/markmessages") == 0)
         statusCode = markMessages(jInData, response);

      else
         statusCode = buildResponse(response, MHD_HTTP_NOT_FOUND, "Unexpected post request '%s', ignoring", url);
   }

   json_decref(jInData);            // free the json object
   data->clear();

   // prepare response data

   json2Data(response, data);
   json_decref(response);           // free the json object

   return statusCode;
}

//***************************************************************************
// Debug ...
//***************************************************************************

MHD_Result debugPrint(void *cls, enum MHD_ValueKind kind, const char *key, const char *value)
{
   if (kind == MHD_GET_ARGUMENT_KIND)
      tell(eloDebug, "Parameter: '%s' - '%s'", key, value);
   else if (kind == MHD_HEADER_KIND)
      tell(eloDebug, "Header: '%s' - '%s'", key, value);

   return MHD_YES;
}

MHD_Result parameterInfo(void* cls, enum MHD_ValueKind kind, const char* key, const char* value)
{
   if (strlen((char*)cls) + strlen(notNull(value)) + strlen(notNull(key)) + 10 < 1000)
      sprintf(eos((char*)cls), "%s:%s;", notNull(key), notNull(value));

   return MHD_YES;
}

//***************************************************************************
// Dispatcher
//***************************************************************************

MHD_Result cEpgHttpd::dispatcher(void* cls, MHD_Connection* tcp,
                                 const char* url, const char* method,
                                 const char* version, const char* upload_data,
                                 size_t* upload_data_size, void** con_cls)
{
   const char* contentNotFound = "<html><body>Page not found</body></html>";
   unsigned int statusCode = MHD_HTTP_OK;
   MHD_Response* response;
   MemoryStruct data;
   double requestStartAt = cMyTimeMs::Now();

   // int acceptRequest = no;
   MHD_Result state;

   // reset session

   singleton->currentSession = 0;
   singleton->loginWithSession = no;

   // get header infos

   const char* id = getStrParameter(tcp, "id");
   data.expireAt = getTimeHeader(tcp, "If-Modified-Since", "");           // Sat, 08 May 2010 11:25:27 GMT.
   const char* cacheTag = getStrHeader(tcp, "If-None-Match", "");         // "2a28c-73a1-6eb997c0"
   const char* cacheControl = getStrHeader(tcp, "Cache-Control", "")  ;   // max-age=0
   int checkCache = strstr(cacheControl, "max-age=0") != 0;

   int fileRequest = no;

   if (!checkCache)
      data.expireAt = 0;

   // debug

   if (EpgdConfig.eloquence & eloDebug2)
   {
      // MHD_get_connection_values(tcp, MHD_GET_ARGUMENT_KIND, debugPrint, 0);
      MHD_get_connection_values(tcp, MHD_HEADER_KIND, debugPrint, 0);
   }

   // check session in url
   //    "/sid3cf33d41332e3e2702e7a8e39429f848/data/parameters"

   if (strncmp(url, "/sid", 4) == 0)
   {
      char* session = 0;
      const char* path = strchr(url+4, '/');

      if (!path)
         path = "/";

      asprintf(&session, "%.*s", (int)strcspn(url+4, "/"), url + 4);
      url = path;

      tell(eloDebug, "SESSION: '%s'", session);
      singleton->setSession(session);
      free(session);
   }

   tell(eloDebug, "Cache info: cacheExpire = %s; cacheTag = %s; cacheControl = %s", l2pTime(data.expireAt).c_str(), cacheTag, cacheControl);

   // dispatch ...

   if (strcmp(method, "POST") == 0)
   {
      if (EpgdConfig.eloquence & eloDebug)
         tell(eloDebug, "<- '%s' / %s%s [%s](%d)", url, id ? "id=" : "", id ? id : "", upload_data, (int)(*upload_data_size));

      if (!(*con_cls))                     // start of new incoming data
      {
         *con_cls = (void*) new MemoryStruct;
         return MHD_YES;
      }

      MemoryStruct* postData = (MemoryStruct*)*con_cls;

      if (*upload_data_size)               // chunk of POST data?
      {
         // processing of POST data

         postData->append(upload_data, (int)*upload_data_size);
         *upload_data_size = 0;            // set 0 to indicate 'successfully processed'

         return MHD_YES;
      }
      else                                 // end of incoming data
      {
         postData->memory = (char*)realloc(postData->memory, postData->size+1);
         postData->memory[postData->size] = 0;
         postData->size++;

         // the body is json as it is - no url unescaping, its path normalization
         //   would e.g. turn 'http://' into 'http:/'

         data.size = postData->size;
         data.memory = (char*)malloc(data.size);
         memcpy(data.memory, postData->memory, data.size);
         delete postData;

         statusCode = singleton->performPostData(url, &data);
      }
   }

   else if (strcmp(method, "GET") == 0)
   {
      // answer not before the second call, libmicrohttpd (1.0) closes the connection
      //   ('Connection: close', no keep-alive) if the response is queued at the first call

      static int getStarted {0};

      if (!(*con_cls))
      {
         *con_cls = &getStarted;
         return MHD_YES;
      }

      if (EpgdConfig.eloquence & eloDebug)
      {
         char parmDebug[1000+TB] = "";

         MHD_get_connection_values(tcp, MHD_GET_ARGUMENT_KIND, parameterInfo, parmDebug);
         tell(eloDetail, "<- %s with [%s] (expire at %s)", url, parmDebug, l2pTime(data.expireAt).c_str());
         tell(eloDebug, "data: %s; expire: %s", l2pTime(data.modTime).c_str(), l2pTime(data.expireAt).c_str());
      }

      if (strncmp(url, "/data/rechls/", 13) == 0)                     // HLS playlist / segments of a recording
         return cEpgHttpd::singleton->serveHls(tcp, url);

      if (strncmp(url, "/data/osd2web/", 14) == 0)                    // osd2web remote control (http and websocket)
         return cEpgHttpd::singleton->serveRemote(tcp, url);

      if (strncmp(url, "/data/", 6) == 0)                             // data requested ...
         statusCode = cEpgHttpd::singleton->performDataRequest(tcp, url, &data);
      else                                                            // file request ...
      {
         // static files are sent with 'no-cache' -> the browser revalidates each time,
         //   honour If-Modified-Since always (answer 304 if unchanged)

         fileRequest = yes;
         data.expireAt = getTimeHeader(tcp, "If-Modified-Since", "");
         statusCode = cEpgHttpd::singleton->performHttpGet(tcp, url, &data);
      }

      if (statusCode == MHD_HTTP_OK)
      {
         if (data.modTime <= data.expireAt)
         {
            statusCode = MHD_HTTP_NOT_MODIFIED;
            tell(eloDetail, "-> %d 'not modified'", statusCode);
         }
         else if (!data.size)
         {
            data.memory = strdup(contentNotFound);
            data.size = strlen(data.memory);

            statusCode = MHD_HTTP_NOT_FOUND;
            tell(eloInfo, "-> %d 'file not found'", statusCode);
         }
      }
   }

   // ---------------------
   // prepare response ...

   response = createHttpResponse(&data);

   // header

   char* server {0};
   asprintf(&server, "epghttpd/%s (%s)", VERSION, VERSION_DATE);   // product/version (comment)
   addHeaderItem(response, "Server", server);

   if (strcmp(method, "POST") == 0)
      addHeaderItem(response, "Cache-Control", "max-age=0, must-revalidate");
   else if (fileRequest)
      addHeaderItem(response, "Cache-Control", "no-cache");
   else
      addHeaderItem(response, "Cache-Control", "max-age=300, must-revalidate");

   free(server);

   if (statusCode == MHD_HTTP_OK)
   {
      addHeaderItem(response, "Last-Modified", l2HttpTime(data.modTime).c_str());
      addHeaderItem(response, "Content-Type", data.contentType);

      // logos loaded from outside or uploaded, no scripts if opened directly

      if (strcmp(data.contentType, "image/svg+xml") == 0)
         addHeaderItem(response, "Content-Security-Policy", "default-src 'none'; style-src 'unsafe-inline'; img-src data:; sandbox");
   }

   if (statusCode == MHD_HTTP_FOUND)
      addHeaderItem(response, "Location", data.name);

   if (!isEmpty(data.contentEncoding))
      addHeaderItem(response, "Content-Encoding", data.contentEncoding);

   // response

   state = MHD_queue_response(tcp, statusCode, response);
   MHD_destroy_response(response);

   // log and debug ...
   {
//      const uint dspWidth = 6000;  // debug, later around 50 or 100 ...?
      const char* dump = "...";
//      uint dumpSize = 3;

      if ((strncmp(data.contentType, "test", 4) == 0 || strstr(data.contentType, "json")))
      {
         dump = data.memory;
         // dumpSize = data.size;
      }
      else if (!isEmpty(data.name))
      {
         dump = data.name;
         // dumpSize = strlen(data.name);
      }

      tell(eloDetail, "-> %s (%ld) (%s); Content-Type: %s; %s%s [%s]",
           !isEmpty(data.name) ? "file" : "data",
           data.size,
           ms2Dur(cMyTimeMs::Now()-requestStartAt).c_str(),
           data.contentType,
           !isEmpty(data.contentEncoding) ? "Content-Encoding: " : "", data.contentEncoding,
           dump);

//       tell(eloDetail, "-> %s (%ld); Content-Type: %s; %s%s [%.*s%s]",
//            !isEmpty(data.name) ? "file" : "data",
//            data.size, data.contentType,
//            !isEmpty(data.contentEncoding) ? "Content-Encoding: " : "", data.contentEncoding,
//            dspWidth,dump, dumpSize > dspWidth ? "..." : "");
   }

   return state;
}

//***************************************************************************
// Trigger Epgd
//***************************************************************************

int cEpgHttpd::triggerEpgd(int signal)
{
   int pid = na;

   vdrDb->clear();
   vdrDb->setValue("UUID", EPGDNAME);

   if (!vdrDb->find() || vdrDb->getValue("PID")->isNull())
   {
      tell("Error: Can't lookup epgd information, abort trigger");
      return fail;
   }

   vdrDb->reset();

   pid = vdrDb->getIntValue("PID");

   if (pid > 0)
   {
      if (kill(pid, signal) != 0)
      {
         tell("Error: Sending signal %d to %s (pid %d) failed, %s", signal, EPGDNAME, pid, strerror(errno));
         return fail;
      }

      tell(eloInfo, "Triggered %s at %s", signal == SIGHUP ? "EPG update"
           : signal == SIGURG ? "settings reload" : "searchtimer update", EPGDNAME);
   }

   return success;
}

//***************************************************************************
// Trigger VDRs
//***************************************************************************

int cEpgHttpd::triggerVdrs(const char* trg, const char* plug, const char* options)
{
   if (!selectActiveVdrs)  // wait for dbInit ;)
      return done;

   vdrDb->clear();

   for (int f = selectActiveVdrs->find(); f; f = selectActiveVdrs->fetch())
   {
      const char* ip = vdrDb->getStrValue("IP");
      unsigned int port = vdrDb->getIntValue("SVDRP");

      if (vdrDb->getIntValue("SHAREINWEB"))
         triggerVdr(ip, port, trg, plug, options);
   }

   selectActiveVdrs->freeResult();

   return success;
}

//***************************************************************************
// Trigger VDRs
//***************************************************************************

int cEpgHttpd::triggerVdr(const char* ip, unsigned int port, const char* trg,
                          const char* plug, const char* options, char* res)
{
   int status = success;
   char* command = 0;
   cList<cLine> result;

   cSvdrpClient cl(ip, port);

   // open tcp connection

   if (cl.open() != success)
      return fail;

   if (!isEmpty(plug))
      asprintf(&command, "PLUG %s %s %s", plug, trg, !isEmpty(options) ? options : "");
   else
      asprintf(&command, "%s %s", trg, !isEmpty(options) ? options : "");

   tell(eloInfo, "Send '%s' to '%s:%d'", command, ip, port);

   if (!cl.send(command))
   {
      status = fail;
      tell("Error: Send '%s' at '%s:%d' failed!", command, ip, port);
   }
   else
   {
      int code = cl.receive(&result);

      if (code != 900)
      {
         status = fail;

         if (res && result.First())
            sprintf(res, "%.*s", 512, result.First()->Text());
      }
   }

   free(command);
   cl.close(no);

   return status;
}

//***************************************************************************
// IP of VDR
//***************************************************************************

int cEpgHttpd::ipOfVdr(const char* uuid, const char*& ip, int& port)
{
   int alive = no;

   port = 0;
   ip = 0;

   vdrDb->clear();
   vdrDb->setValue("UUID", uuid);

   if (vdrDb->find())
   {
      ip = vdrDb->getStrValue("IP");
      port = vdrDb->getIntValue("SVDRP");
      alive = vdrDb->hasValue("STATE", "attached");
   }

   vdrDb->reset();

   return alive;
}

//***************************************************************************
// VDR of Recording
//   the VDR to rename/delete a recording: the one which listed it, for a recording of the
//   common recording folder (common) any other attached VDR using the common folder if
//   it is not alive; returns yes if one was found
//***************************************************************************

int cEpgHttpd::vdrOfRecording(const char* uuid, int common, std::string& ip, int& port, std::string& videoDir)
{
   int found {no};

   port = 0;
   ip = "";
   videoDir = "";

   vdrDb->clear();
   vdrDb->setValue("UUID", uuid);

   if (vdrDb->find() && vdrDb->hasValue("STATE", "attached") && vdrDb->getIntValue("SVDRP"))
   {
      ip = vdrDb->getStrValue("IP");
      port = vdrDb->getIntValue("SVDRP");
      videoDir = vdrDb->getStrValue("VIDEODIR");
      found = yes;
   }

   vdrDb->reset();

   if (found || !common)
      return found;

   vdrDb->clear();

   for (int f = selectVdrs->find(); f && !found; f = selectVdrs->fetch())
   {
      if (strcmp(vdrDb->getStrValue("UUID"), "epgd") != 0 && vdrDb->hasValue("STATE", "attached")
          && vdrDb->getIntValue("SVDRP") > 0 && vdrDb->getIntValue("USECOMMONRECFOLDER"))
      {
         ip = vdrDb->getStrValue("IP");
         port = vdrDb->getIntValue("SVDRP");
         videoDir = vdrDb->getStrValue("VIDEODIR");
         found = !ip.empty();

         if (found)
            tell(eloInfo, "Recording of not alive VDR '%s', using '%s' (common recording folder)", uuid, vdrDb->getStrValue("NAME"));
      }
   }

   selectVdrs->freeResult();

   return found;
}

//***************************************************************************
// Wakekup VDR
//***************************************************************************

int cEpgHttpd::wakeupVdr(const char* uuid)
{
   int status = fail;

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
// Start VDR
//   for a VDR started on demand on an always running host: call the
//   configured 'vdrStartScript' with name, ip and uuid of the VDR
//***************************************************************************

int cEpgHttpd::startVdr(const char* uuid, std::string& result)
{
   char script[sizeMaxParameterValue+TB] {};
   std::string name, ip, id;

   getParameter("epgd", "vdrStartScript", script, sizeof(script));

   if (isEmpty(script))
   {
      result = "Host läuft, VDR ist nicht gestartet - kein Start-Skript konfiguriert";
      return fail;
   }

   if (!fileExists(script))
   {
      result = std::string("Start-Skript '") + script + "' nicht gefunden";
      return fail;
   }

   vdrDb->clear();
   vdrDb->setValue("UUID", uuid);

   if (vdrDb->find())
   {
      name = vdrDb->getStrValue("NAME");
      ip = vdrDb->getStrValue("IP");
      id = vdrDb->getStrValue("UUID");
   }

   vdrDb->reset();

   if (ip.empty())
   {
      result = "IP des VDR unbekannt";
      return fail;
   }

   tell(eloInfo, "Starting VDR '%s' (%s) by '%s'", name.c_str(), ip.c_str(), script);

   int rc = runCommand({ script, name, ip, id }, &result);

   while (!result.empty() && isspace((unsigned char)result.back()))
      result.pop_back();

   if (rc != 0)
   {
      tell(eloError, "Error: Starting VDR '%s' failed (%d): %s", name.c_str(), rc, result.c_str());

      if (result.empty())
         result = "Start-Skript fehlgeschlagen";

      return fail;
   }

   if (result.empty())
      result = "VDR wird gestartet";

   return success;
}

//***************************************************************************
// Probe Hosts
//***************************************************************************

static const char* probeResult(int err)
{
   return err == 0 ? "vdr" : err == ECONNREFUSED ? "up" : "down";
}

void probeHosts(std::vector<HostProbe>& probes, int timeoutMs)
{
   using namespace std::chrono;
   auto end = steady_clock::now() + milliseconds(timeoutMs);

   for (auto& p : probes)
   {
      sockaddr_in addr {};

      addr.sin_family = AF_INET;
      addr.sin_port = htons(p.port);

      if (p.port <= 0 || inet_pton(AF_INET, p.ip.c_str(), &addr.sin_addr) != 1)
         continue;

      if ((p.fd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0)) < 0)
         continue;

      int rc = connect(p.fd, (sockaddr*)&addr, sizeof(addr));

      if (rc == 0 || errno != EINPROGRESS)
      {
         p.state = probeResult(rc == 0 ? 0 : errno);
         close(p.fd);
         p.fd = -1;
      }
   }

   while (true)
   {
      std::vector<pollfd> fds;
      std::vector<HostProbe*> open;

      for (auto& p : probes)
      {
         if (p.fd >= 0)
         {
            fds.push_back({ p.fd, POLLOUT, 0 });
            open.push_back(&p);
         }
      }

      int left = duration_cast<milliseconds>(end - steady_clock::now()).count();

      if (fds.empty() || left <= 0)
         break;

      if (poll(fds.data(), fds.size(), left) <= 0)
         break;

      for (size_t i = 0; i < fds.size(); i++)
      {
         if (!fds[i].revents)
            continue;

         int err {0};
         socklen_t len = sizeof(err);

         getsockopt(fds[i].fd, SOL_SOCKET, SO_ERROR, &err, &len);
         open[i]->state = probeResult(err);
         close(open[i]->fd);
         open[i]->fd = -1;
      }
   }

   for (auto& p : probes)       // no answer in time -> down
   {
      if (p.fd >= 0)
      {
         close(p.fd);
         p.fd = -1;
      }

      if (p.obj)
         json_object_set_new(p.obj, "hoststate", json_string(p.state));
   }
}

//***************************************************************************
// Message
//***************************************************************************

int cEpgHttpd::message(int level, char type, const char* title, const char* format, ...)
{
   va_list ap;
   char* message;
   std::string receivers;

   va_start(ap, format);
   vasprintf(&message, format, ap);
   va_end(ap);

   messageDb->setCharValue("TYPE", type);
   messageDb->setValue("TITLE", title);
   messageDb->setValue("STATE", "N");
   messageDb->setValue("TEXT", message);
   messageDb->insert();

   tell((Eloquence)level, "%s: %s", title, message);

   // loop over web users

   parametersDb->clear();

   for (int found = selectWebUsers->find(); found; found = selectWebUsers->fetch())
   {
      char receiver[sizeMaxParameterValue+TB] = "";
      char typesToMail[10+TB] = "";
      const std::string owner = parametersDb->getStrValue("OWNER");   // copy, getParameter() clears the row

      getParameter(owner.c_str(), "messageMailTypes", typesToMail, sizeof(typesToMail));

      if (!strchr(typesToMail, type))
         continue;

      getParameter(owner.c_str(), "mailReceiver", receiver, sizeof(receiver));

      if (isEmpty(receiver))
         tell(eloWarning, "Warning: Missing mail receiver, can't send mail to '%s'", owner.c_str()+1);
      else
         receivers += receiver + std::string(",");
   }

   sendMail("text/plain", receivers.c_str(), title, message);

   free(message);

   return done;
}

//***************************************************************************
// Configuration
//***************************************************************************

int cEpgHttpd::atConfigItem(const char* Name, const char* Value)
{
   // Parse setup parameters and store values.

   if      (!strcasecmp(Name, "DbHost"))             sstrcpy(EpgdConfig.dbHost, Value, sizeof(EpgdConfig.dbHost));
   else if (!strcasecmp(Name, "DbPort"))             EpgdConfig.dbPort = atoi(Value);
   else if (!strcasecmp(Name, "DbName"))             sstrcpy(EpgdConfig.dbName, Value, sizeof(EpgdConfig.dbName));
   else if (!strcasecmp(Name, "DbUser"))             sstrcpy(EpgdConfig.dbUser, Value, sizeof(EpgdConfig.dbUser));
   else if (!strcasecmp(Name, "DbPass"))             sstrcpy(EpgdConfig.dbPass, Value, sizeof(EpgdConfig.dbPass));

   else if (!strcasecmp(Name, "NetDevice"))          sstrcpy(EpgdConfig.netDevice, Value, sizeof(EpgdConfig.netDevice));

   else if (!strcasecmp(Name, "CachePath"))          sstrcpy(EpgdConfig.cachePath, Value, sizeof(EpgdConfig.cachePath));
   else if (!strcasecmp(Name, "HttpDevice"))         sstrcpy(EpgdConfig.httpDevice, Value, sizeof(EpgdConfig.httpDevice));
   else if (!strcasecmp(Name, "HttpPort"))           EpgdConfig.httpPort = atoi(Value);
   else if (!strcasecmp(Name, "HttpTls"))            EpgdConfig.httpUseTls = atoi(Value);

   return success;
}

//***************************************************************************
// Read Password
//***************************************************************************

static std::string readPassword(const char* prompt)
{
   termios saved {};
   bool tty = tcgetattr(STDIN_FILENO, &saved) == 0;
   std::string line;
   int c;

   if (tty)
   {
      termios noEcho = saved;
      noEcho.c_lflag &= ~ECHO;
      tcsetattr(STDIN_FILENO, TCSAFLUSH, &noEcho);
      printf("%s: ", prompt);
      fflush(stdout);
   }

   while ((c = getchar()) != EOF && c != '\n')
      line += (char)c;

   if (tty)
   {
      tcsetattr(STDIN_FILENO, TCSAFLUSH, &saved);
      printf("\n");
   }

   return line;
}

//***************************************************************************
// Grant Admin (option -A)
//  - unknown user: create it with all rights (ask for the password)
//  - known user: add the admin right, activate it if necessary
//  - only the users table is touched, the running epghttpd isn't affected
//***************************************************************************

int cEpgHttpd::grantAdmin(const char* user)
{
   // all rights the web interface knows

   const unsigned int allRights = umNologin | umConfig | umConfigEdit | umAdmin
      | umTimer | umTimerEdit | umSearchTimer | umSearchTimerEdit
      | umFsk | umRecordings | umRecordingsEdit;

   if (isEmpty(user) || user[0] == '-' || strlen(user) > 40)
   {
      printf("Error: Invalid user name\n");
      return fail;
   }

   std::string dictPath = std::string(confDir) + "/epg.dat";

   if (readConfig() != success || dbDict.in(dictPath.c_str()) != success)
   {
      printf("Error: Can't read the configuration in '%s'\n", confDir);
      return fail;
   }

   cDbConnection::init();
   cDbConnection::setEncoding(withutf8 ? "utf8": "latin1");
   cDbConnection::setHost(EpgdConfig.dbHost);
   cDbConnection::setPort(EpgdConfig.dbPort);
   cDbConnection::setName(EpgdConfig.dbName);
   cDbConnection::setUser(EpgdConfig.dbUser);
   cDbConnection::setPass(EpgdConfig.dbPass);
   cDbConnection::setConfPath(confDir);

   connection = new cDbConnection();
   userDb = new cDbTable(connection, "users");

   int status = userDb->open();

   if (status != success)
      printf("Error: Can't open the table 'users', database running and epgd started at least once?\n");
   else
   {
      userDb->clear();
      userDb->setValue("USER", user);

      if (userDb->find())
      {
         unsigned int rights = userDb->getIntValue("RIGHTS");
         bool active = userDb->getIntValue("ACTIVE");

         if (active && (rights & umAdmin))
            printf("User '%s' already has the admin right, nothing to do\n", user);
         else
         {
            userDb->setValue("RIGHTS", (long)(rights | umAdmin));
            userDb->setValue("ACTIVE", yes);

            if ((status = userDb->store()) == success)
               printf("User '%s'%s%s, a new login is needed\n", user,
                      rights & umAdmin ? "" : " got the admin right", active ? "" : " (activated)");
         }
      }
      else
      {
         md5Buf key {};
         std::string passwd = readPassword("Password of the new user");

         if (passwd.empty() || passwd != readPassword("Repeat password"))
         {
            printf("Error: Password is empty or doesn't match, user not created\n");
            status = fail;
         }
         else
         {
            createMd5((std::string(user) + passwd).c_str(), key);     // as done by the web interface

            userDb->clear();
            userDb->setValue("USER", user);
            userDb->setValue("PASSWD", key);
            userDb->setValue("ACTIVE", yes);
            userDb->setValue("RIGHTS", (long)allRights);

            if ((status = userDb->store()) == success)
               printf("User '%s' created with all rights\n", user);
         }
      }

      if (status != success)
         printf("Error: User '%s' not stored\n", user);

      userDb->reset();
   }

   delete userDb;      userDb = nullptr;
   delete connection;  connection = nullptr;
   cDbConnection::exit();

   return status;
}

//***************************************************************************
// Usage
//***************************************************************************

void showUsage()
{
   printf("Usage: epghttpd [-n][-c <config-dir>][-l <log-level>][-t][-w <www-dir>]\n");
   printf("    -v              show version and exit\n");
   printf("    -n              don't daemonize\n");
   printf("    -t              log to stdout\n");
   printf("    -c <config-dir> use config in <config-dir>\n");
   printf("    -l <eloquence>  set eloquence\n");
   printf("    -i <pidfile>\n");
   printf("    -w <www-dir>    use web files in <www-dir> (default %s)\n", HTTPDIR);
   printf("    -A <user>       grant the admin right to <user> and exit, a missing user is created with all rights\n");
}

//***************************************************************************
// Main
//***************************************************************************

int main(int argc, char** argv)
{
   cEpgHttpd* job;
   bool nofork {false};
   const char* adminUser {};
   int logstdout = na;
   Eloquence _eloquence {eloNone};

   // Usage ..

   if (argc > 1 && (argv[1][0] == '?' || (strcmp(argv[1], "-h") == 0) || (strcmp(argv[1], "--help") == 0)))
   {
      showUsage();
      return 0;
   }

   // Parse command line

   for (int i = 0; argv[i]; i++)
   {
      if (argv[i][0] != '-' || strlen(argv[i]) != 2)
         continue;

      switch (argv[i][1])
      {
         case 'v': printf("epghttpd version %s from %s\n", VERSION, VERSION_DATE); return 0;
         case 't': logstdout = yes;                           break;
         case 'n': nofork = true;                             break;
         case 'l': if (argv[i+1]) _eloquence = (Eloquence)atoi(argv[i+1]); break;
         case 'c': if (argv[i+1]) confDir = argv[++i];        break;
         case 'w': if (argv[i+1]) sstrcpy(EpgdConfig.httpPath, argv[++i], sizeof(EpgdConfig.httpPath)); break;
         case 'A':
         {
            if (!argv[i+1])
            {
               showUsage();
               return 1;
            }

            adminUser = argv[++i];
            break;
         }

         case 'i':
         {
            if (argv[i+1])
               cSystemNotification::setPidFile(argv[++i]);
            break;
         }

         default:
         {
            showUsage();
            return 0;
         }
      }
   }

   if (logstdout != na)
      EpgdConfig.logstdout = logstdout;

   EpgdConfig.argEloquence = _eloquence;
   EpgdConfig.eloquence = _eloquence == eloNone ? (Eloquence)(eloError|eloWarning) : _eloquence;
   EpgdConfig.logName = "epghttpd";
   EpgdConfig.logFacility = Syslog::toCode("user");

   if (adminUser)
   {
      if (logstdout == na)
         EpgdConfig.logstdout = yes;

      job = new cEpgHttpd;
      int status = job->grantAdmin(adminUser);
      delete job;

      return status == success ? 0 : 1;
   }

   // fork daemon

   if (!nofork)
   {
      int pid {0};

      if ((pid = fork()) < 0)
      {
         printf("Can't fork daemon, %s\n", strerror(errno));
         return 1;
      }

      if (pid != 0)
         return 0;
   }

   job = new cEpgHttpd;

   if (job->init() != success)
   {
      job->exit();
      delete job;
      return 1;
   }

   // register signal handler

   ::signal(SIGINT, cEpgHttpd::downF);
   ::signal(SIGTERM, cEpgHttpd::downF);

   // do work ...

   job->loop();

   // shutdown

   job->exit();
   tell(eloInfo, "epghttpd exited normally");

   delete job;

   return 0;
}
