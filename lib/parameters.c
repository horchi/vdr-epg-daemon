/*
 * parameters.c
 *
 * See the README file for copyright information and how to reach the author.
 *
 */

#include "parameters.h"

//***************************************************************************
// Parameters
// !!!  Array initialize is epgd/epg2vdr specific
//    -> therefore it hase to be move to epg code outside lib!
//    maybe by using addItem Methods for each line
//***************************************************************************

cParameters::Parameter cParameters::parameters[] =
{
   // owner,     name,                             type,      default,                    regexp,           readonly,  visible, admin

   // --------------------------------------------
   // epgd / epghttpd

   { "epgd",     "manualTimer2Done",               ptBool,    "1",                        "^[01]$",               no,    yes },
   { "epgd",     "timerJobFailedHistory",          ptNum,     "10",                       "^[0-9]{1,3}$",         no,    yes },
   { "epgd",     "timerWakeupHours",               ptNum,     "48",                       "^[0-9]{1,3}$",         no,    yes },
   { "epgd",     "messageHistory",                 ptNum,     "30",                       "^[0-9]{1,4}$",         no,    yes },
   { "epgd",     "updateAt",                       ptAscii,   "",                         "^(([01]?[0-9]|2[0-3]):[0-5][0-9])?$", no, yes },
   { "epgd",     "updateTime",                    ptNum,     "12",                      "^([1-9]|[1-9][0-9]|1[0-9]{2})$", no, yes },
   { "epgd",     "checkInitial",                  ptBool,    "1",                       "^[01]$", no, yes },
   { "epgd",     "daysInAdvance",                 ptNum,     "8",                       "^([1-9]|[12][0-9]|30)$", no, yes },
   { "epgd",     "daysToUpdate",                  ptNum,     "4",                       "^([0-9]|[12][0-9]|30)$", no, yes },
   { "epgd",     "xmlStoreToFs",                  ptBool,    "0",                       "^[01]$", no, yes },
   { "epgd",     "updateThreshold",               ptNum,     "500",                     "^[1-9][0-9]{0,4}$", no, yes },

   { "epgd",     "getEpgImages",                  ptBool,    "1",                       "^[01]$", no, yes },
   { "epgd",     "maxImagesPerEvent",             ptNum,     "1",                       "^([1-9]|10)$", no, yes },

   { "epgd",     "seriesEnabled",                 ptBool,    "1",                       "^[01]$", no, yes },
   { "epgd",     "seriesUrl",                     ptAscii,   "www.eplists.de",          "^[A-Za-z0-9._-]{1,150}$", no, yes },
   { "epgd",     "seriesPort",                    ptNum,     "2006",                    "^[1-9][0-9]{0,4}$", no, yes },
   { "epgd",     "seriesMail",                    ptAscii,   "",                        "^[^ ]{0,150}$", no, yes },
   { "epgd",     "seriesStoreToFs",               ptBool,    "0",                       "^[01]$", no, yes },

   { "epgd",     "scrapEpg",                      ptBool,    "1",                       "^[01]$", no, yes },
   { "epgd",     "scrapRecordings",               ptBool,    "1",                       "^[01]$", no, yes },
   { "epgd",     "scrapMovieDbApiKey",            ptAscii,   "",                        "^[A-Za-z0-9]{0,100}$", no, yes },

   { "epgd",     "netDevice",                     ptAscii,   "",                        "^[A-Za-z0-9_.:@-]{0,20}$", no, yes },

   { "epgd",     "recCompleteMinPct",              ptNum,     "98",                       "^([0-9]|[1-9][0-9]|100)$", no, yes },
   { "epgd",     "recCompleteMinPctVps",           ptNum,     "90",                       "^([0-9]|[1-9][0-9]|100)$", no, yes },
   { "epgd",     "recCheckLateManualTimer",        ptBool,    "1",                        "^[01]$",               no,    yes },
   { "epgd",     "recMaxInterruption",             ptNum,     "60",                       "^[0-9]{1,4}$",         no,    yes },   // seconds

   { "epgd",     "logoUpperCase",                  ptBool,    "0",                        "^[01]$",               no,    yes },
   { "epgd",     "logoById",                       ptBool,    "0",                        "^[01]$",               no,    yes },
   { "epgd",     "logoSuffix",                     ptAscii,   "png",                      "^.{1,5}$",             no,    yes },
   { "epgd",     "logoPath",                       ptAscii,   "",                         "^(/.{0,149})?$",       no,    yes, yes },
   { "epgd",     "logoShowName",                   ptBool,    "1",                        "^[01]$",               no,    yes },

   { "epgd",     "channelLogoUrl",                 ptAscii,   "https://raw.githubusercontent.com/picons/picons/master/build-source",
                                                                                          "^https?://[^ ]{1,240}$", no,  yes },
   { "epgd",     "channelLogos",                   ptBool,    "0",                        "^[01]$",               yes,   no  },   // set by the channels page
   { "epgd",     "channelLogoVariant",             ptAscii,   "light",                    "^[a-z]{1,20}$",        yes,   no  },
   { "epgd",     "channelLogoRequest",             ptTime,    "0",                        "^[0-9]{1,20}$",        yes,   no  },
   { "epgd",     "channelLogoLoadedAt",            ptTime,    "0",                        "^[0-9]{1,20}$",        yes,   no  },
   { "epgd",     "channelLogoStamp",               ptTime,    "0",                        "^[0-9]{1,20}$",        yes,   no  },
   { "epgd",     "channelLogoVersion",             ptTime,    "0",                        "^[0-9]{1,20}$",        yes,   no  },   // released to the VDRs
   { "epgd",     "channelLogoState",               ptAscii,   "",                         "^.{0,250}$",           yes,   no  },

   // no blanks and special characters, plugins use the cache path in shell commands

   { "epgd",     "cachePath",                      ptAscii,   "",                         "^(/[A-Za-z0-9_.+-][A-Za-z0-9_./+-]{0,148})?$", no, yes, yes },
   { "epgd",     "hlsPath",                        ptAscii,   "",                         "^(/[A-Za-z0-9_.+-][A-Za-z0-9_./+-]{0,148})?$", no, yes, yes },

   { "epgd",     "mailScript",                     ptAscii,   BINDEST"/epgd-sendmail",    "^.{0,150}$",           no,    yes, yes },
   { "epgd",     "vdrStartScript",                 ptAscii,   "",                         "^.{0,150}$",           no,    yes, yes },

   { "epgd",     "liveStreamUrl",                  ptAscii,   "",                         "^(https?://.{1,140})?$", no,  yes },
   { "epgd",     "streamEncoder",                  ptAscii,   "auto",                     "^(auto|vaapi|x264)$",  no,    yes },
   { "epgd",     "streamX264Preset",               ptAscii,   "veryfast",                 "^(ultrafast|superfast|veryfast|faster|fast|medium)$", no, yes },
   { "epgd",     "streamMaxHeight",                ptNum,     "0",                        "^(0|360|480|540|576|720|1080)$", no, yes },

   { "epgd",     "mergeStart",                     ptTime,    "0",                        "^[0-9]{1,20}$",        yes,   no  },
   { "epgd",     "lastMergeAt",                    ptTime,    "0",                        "^[0-9]{1,20}$",        yes,   no  },
   { "epgd",     "channelListVersion",             ptTime,    "0",                        "^[0-9]{1,20}$",        yes,   no  },
   { "epgd",     "lastScrRefUpdate",               ptTime,    "0",                        "^[0-9]{1,20}$",        yes,   no  },
   { "epgd",     "lastEpisodeRun",                 ptTime,    "0",                        "^[0-9]{1,20}$",        yes,   no  },
   { "epgd",     "lastEpisodeFullRun",             ptTime,    "0",                        "^[0-9]{1,20}$",        yes,   no  },
   { "epgd",     "lastTvDvScrap",                  ptTime,    "0",                        "^[0-9]{1,20}$",        yes,   no  },

   { "epgd",     "maxEventTime",                   ptTime,    "0",                        "^[0-9]{1,20}$",        yes,   yes },
   { "epgd",     "minEventTime",                   ptTime,    "0",                        "^[0-9]{1,20}$",        yes,   yes },
   { "epgd",     "eloquence",                      ptBitMask, "Error,Warning",            "^[A-Za-z, ]{0,250}$",   no,   yes },

   { "epgd",     "md5",                            ptAscii,   "",                         "^.{0,150}$",           yes,   no  },

   // --------------------------------------------
   // epg2vdr / scraper2vdr

   { "uuid",     "lastEventsUpdateAt",             ptNum,     NULL,                       "^[0-9]{1,20}$",        yes,   yes },

   // --------------------------------------------
   // webif

   { "webif",    "needLogin",                      ptBool,    "0",                        "^[01]$",               no,    yes, yes },

   // --------------------------------------------
   // user

   { "@",        "chFormat",                       ptAscii,   "",                         "^.{0,150}$",           no,    yes },
   { "@",        "defaultVDRuuid",                 ptAscii,   "",                         "^.{0,150}$",           no,    yes },
   { "@",        "startPage",                      ptAscii,   "menu_magazine",            "^.{0,150}$",           no,    yes },
   { "@",        "logoPage",                       ptAscii,   "menu_now",                 "^.{0,150}$",           no,    yes },
   { "@",        "timerDefaultVDRuuid",            ptAscii,   "",                         "^.{0,150}$",           no,    yes },
   { "@",        "timerDefaultPriority",           ptAscii,   "",                         "^[0-9]{0,2}$",         no,    yes },   // ptAscii -> empty is 'not set', not 0
   { "@",        "timerDefaultLifetime",           ptAscii,   "",                         "^[0-9]{0,2}$",         no,    yes },
   { "@",        "quickTimes",                     ptAscii,   "Jetzt=@Now~Nächste=@Next~PrimeTime=20:20~EarlyNight=!22:20~MidNight=!00:00~LateNight=!02:00",
                                                                                    "^(~?[^=]+=!?(([0-1]?[0-9]|2[0-4]):[0-5]?[0-9]|@Now|@Next|@[A-Za-z0-9]*))*$",
                                                                                                                  no,    yes },
   { "@",        "startWithSched",                 ptBool,    "0",                        "^[01]$",               no,    yes },
   { "@",        "searchAdv",                      ptBool,    "1",                        "^[01]$",               no,    yes },
   { "@",        "namingModeSerie",                ptNum,     "1",                        "^[0-6]$",              no,    yes },
   { "@",        "namingModeSearchSerie",          ptNum,     "1",                        "^[0-6]$",              no,    yes },
   { "@",        "namingModeMovie",                ptNum,     "1",                        "^[0-6]$",              no,    yes },
   { "@",        "namingModeSearchMovie",          ptNum,     "1",                        "^[0-6]$",              no,    yes },
   { "@",        "constabelLoginPath",             ptAscii,   "",                         "^.{0,150}$",           no,    yes },
   { "@",        "mailReceiver",                   ptAscii,   "",                         "^.{0,150}$",           no,    yes },
   { "@",        "maxListEntries",                 ptNum,     "100",                      "^[0-9]{0,3}$",         no,    yes },
   { "@",        "recordSubFolderSort",            ptNum,     "1",                        "^[1-6]$",              no,    yes },
   { "@",        "messageMailTypes",               ptAscii,   "FEW",                      "^[EWIF]{0,5}$"  ,      no,    yes },
   { "@",        "namingModeSerieTemplate",        ptAscii,   "",                         "^.{0,150}$",           no,    yes },
   { "@",        "namingModeSearchSerieTemplate",  ptAscii,   "",                         "^.{0,150}$",           no,    yes },
   { "@",        "namingModeMovieTemplate",        ptAscii,   "",                         "^.{0,150}$",           no,    yes },
   { "@",        "namingModeSearchMovieTemplate",  ptAscii,   "",                         "^.{0,150}$",           no,    yes },
   { "@",        "osdTimerNotify",                 ptBool,    "0",                        "^[01]$",               no,    yes },

   { 0, 0, 0, 0, 0, 0, 0 }
};

//***************************************************************************
// Get Definition
//***************************************************************************

cParameters::Parameter* cParameters::getDefinition(const char* owner, const char* name)
{
   if (isEmpty(owner) || isEmpty(name))
      return 0;

   // some specials for dynamic owner or name

   if (owner[0] == '@')
      owner = "@";

   if (strcmp(owner, "epgd") == 0 && strstr(name, ".md5"))
      name = "md5";

   // lookup

   for (int i = 0; parameters[i].name != 0; i++)
   {
      if (strcmp(parameters[i].owner, owner) == 0 && strcasecmp(parameters[i].name, name) == 0)
         return &parameters[i];
   }

   tell(eloWarning, "Warning: Requested parameter '%s/%s' not known, ignoring", owner, name);

   return 0;
}

//***************************************************************************
// Object / Init / Exit
//***************************************************************************

cParameters::cParameters()
{
   parametersDb = 0;
   selectParameters = 0;
}

int cParameters::initDb(cDbConnection* connection)
{
   int status = success;

   parametersDb = new cDbTable(connection, "parameters");
   if (parametersDb->open() != success) return fail;

   // ----------
   // select * from parameters
   //   where owner = ?

   selectParameters = new cDbStatement(parametersDb);

   selectParameters->build("select ");
   selectParameters->bindAllOut();
   selectParameters->build(" from %s", parametersDb->TableName());

   status += selectParameters->prepare();

   return status;
}

int cParameters::exitDb()
{
   delete parametersDb;      parametersDb = 0;
   delete selectParameters;  selectParameters = 0;

   return done;
}

//***************************************************************************
// Has Parameter - already stored at the database?
//***************************************************************************

int cParameters::hasParameter(const char* owner, const char* name)
{
   if (!parametersDb)      // no database connection
      return no;

   parametersDb->clear();
   parametersDb->setValue("OWNER", owner);
   parametersDb->setValue("NAME", name);

   int found = parametersDb->find();
   parametersDb->reset();

   return found;
}

//***************************************************************************
// Get String Parameter
//***************************************************************************

int cParameters::getParameter(const char* owner, const char* name, char* value, size_t size)
{
   int found;
   Parameter* definition = getDefinition(owner, name);

   if (!size)
      value = nullptr;

   if (value)
      *value = 0;

   if (!definition || !parametersDb)      // unknown or no database connection
      return no;

   parametersDb->clear();
   parametersDb->setValue("OWNER", owner);
   parametersDb->setValue("NAME", name);

   if ((found = parametersDb->find()))
   {
      if (value && snprintf(value, size, "%s", parametersDb->getStrValue("Value")) >= (int)size)
         tell(eloWarning, "Warning: Value of parameter '%s/%s' is too long, truncated to %zu bytes", owner, name, size-1);
   }
   else if (value && definition->def)
   {
      snprintf(value, size, "%s", definition->def);
      found = yes;
      setParameter(owner, name, definition->def);
   }

   parametersDb->reset();

   return found;
}

//***************************************************************************
// Get Integer Parameter
//***************************************************************************

int cParameters::getParameter(const char* owner, const char* name, long int& value)
{
   char txt[100] {};
   int found;

   found = getParameter(owner, name, txt, sizeof(txt));

   if (!isEmpty(txt))
      value = atol(txt);
   else
      value = 0;

   return found;
}

//***************************************************************************
// Set String Parameter
//***************************************************************************

int cParameters::setParameter(const char* owner, const char* name, const char* value)
{
   Parameter* definition = getDefinition(owner, name);

   if (!definition || !parametersDb)      // unknown or no database connection
      return fail;

   if (!value)
      return fail;

   tell(eloDetail, "Storing '%s' for '%s' with value '%s'", name, owner, value);

   // validate parameter

   if (definition->regexp)
   {
      if (rep(value, definition->regexp) != success)
      {
         tell(eloWarning, "Warning: Ignoring '%s' for parameter '%s/%s' don't match expression '%s'",
              value, owner, name, definition->regexp);

         return fail;
      }
   }

   parametersDb->clear();
   parametersDb->setValue("OWNER", owner);
   parametersDb->setValue("NAME", name);
   parametersDb->setValue("VALUE", value);

   return parametersDb->store();
}

int cParameters::setParameter(const char* owner, const char* name, long int value)
{
   char txt[16];

   snprintf(txt, sizeof(txt), "%ld", value);

   return setParameter(owner, name, txt);
}
