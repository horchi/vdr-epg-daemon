/*
 * epgd.h
 *
 * See the README file for copyright information and how to reach the author.
 *
 */

#pragma once

#include <libxslt/transform.h>
#include <libxslt/xsltutils.h>
#include <libexslt/exslt.h>

#include <unistd.h>

#include <vector>

#include "lib/common.h"
#include "lib/db.h"
#include "lib/epgservice.h"
#include "lib/configuration.h"
#include "lib/searchtimer.h"

#include "epgdconfig.h"
#include "series.h"
#include "tvdbmanager.h"
#include "moviedbmanager.h"

#include "HISTORY.h"

#define confDirDefault "/etc/epgd"

extern const char* confDir;

//***************************************************************************
// Statistic
//***************************************************************************

struct Statistic
{
   int bytes {0};
   int files {0};
   int rejected {0};
   int nonUpdates {0};
};

class cEpgd;

//***************************************************************************
// Plugin
//***************************************************************************

class Plugin
{
   public:

      Plugin() {}
      virtual ~Plugin() {}

      virtual int init(cEpgd* aObject, int aUtf8)
      {
         obj = aObject;
         utf8 = aUtf8;
         return success;
      }

      virtual int exit()   { return done; }
      virtual int initDb() { return done; }
      virtual int exitDb() { return done; }

      virtual int atConfigItem(const char* Name, const char* Value) = 0;
      virtual const char* getSource() = 0;
      virtual int hasSource(const char* source) { return strcmp(getSource(), source) == 0; }
      virtual int getPicture(const char* imagename, const char* fileRef, MemoryStruct* data) = 0;

      virtual char* fsNameOfPicture(const char* imagename)  // caller has to free the result!
      {
         char* buffer = strdup(imagename);
         replaceChars(buffer, "<>:\"/\\:|?*", '_');
         return buffer;
      }

      virtual int processDay(int day, int fullupdate, Statistic* stat) = 0;
      virtual int cleanupBefore()  { return done; }
      virtual int cleanupAfter()   { return done; }
      virtual int ready() = 0;

   protected:

      cEpgd* obj {};
      bool utf8 {true};
};

//***************************************************************************
// Plugin Loader
//***************************************************************************

class PluginLoader
{
   public:

      explicit PluginLoader(const char* name, Plugin* p = nullptr);
      virtual ~PluginLoader();

      // channels of the provider, id -> name (UTF-8)

      typedef std::map<std::string,std::string> Channels;

      int load();
      Plugin* getPlugin() { return plugin; }
      bool hasChannels()  { return channelsFct; }
      int getChannels(Channels& channels) { return channelsFct ? channelsFct(plugin, channels) : fail; }

   private:

      char* fileName {};
      void* handle {};
      Plugin* plugin {};
      int (*channelsFct)(Plugin* plugin, Channels& channels) {};
};

//***************************************************************************
// EPG Deamon
//***************************************************************************

class cEpgd : public cFrame, public cSystemNotification
{
   public:

      cEpgd();
      virtual ~cEpgd();

      int init();
      int initUuid();
      void loop();
      void scheduleAutoUpdate(int wait = 0);
      time_t calcNextUpdate(time_t now);
      int atConfigItem(const char* Name, const char* Value) override;
      int parseEvent(cDbRow* event, xmlNode* node);

      // get the event id for the id of the provider, unique over all sources, 0 on error -> skip the event

      tEventId getEventId(const char* source, uint64_t origId);

      int dbConnected(int force = no)
      { return connection && connection->isConnected() && (!force || connection->check() == success); }

      // static stuff

      static void downF(int signal) { tell(eloWarning, "Shutdown triggered with signal %d", signal); shutdown = true; }
      static bool doShutDown()      { return shutdown; }
      static void triggerF(int aSignal);
      void loadEloquence();
      void loadCachePath();
      bool loadUpdateAt();
      void reloadSettings();

      int wakeupVdr(const char* uuid);
      int wakeupVdrsForTimers();
      int triggerVdrs(const char* trg, const char* plug = 0, const char* options = 0);
      int __attribute__ ((format(printf, 5, 6))) message(int level, char type, const char* title, const char* format, ...) override;
      int sendTccMail(const std::string& mailBody);
      int sendTccTestMail();

      xmlDocPtr transformXml(const char* buffer, int size, xsltStylesheetPtr stylesheet, const char* fileRef);
      int storeToFs(MemoryStruct* data, const char* filename, const char* subPath);
      int loadFromFs(MemoryStruct* data, const char* filename, const char* subPath);
      int downloadFile(const char* url, int& size, MemoryStruct* data, int timeout = 30, const char* userAgent = "libcurl-agent/1.0");

      // public for plugins access

      cDbConnection* connection {};

      cDbTable* eventsDb {};
      cDbTable* useeventsDb {};
      cDbTable* compDb {};
      cDbTable* fileDb {};
      cDbTable* imageDb {};
      cDbTable* imageRefDb {};
      cDbTable* episodeDb {};
      cDbTable* mapDb {};
      cDbTable* vdrDb {};
      cDbTable* parameterDb {};
      cDbTable* channelListDb {};
      cDbTable* channelLogoDb {};
      cDbTable* channelLogoSelDb {};
      cDbTable* recordingListDb {};
      cDbTable* timerDb {};
      cDbTable* messageDb {};

      cDbStatement* selectAllMap {};
      cDbStatement* selectMapByUpdFlg {};
      cDbStatement* selectMapByExt {};
      cDbStatement* selectByCompTitle {};
      cDbStatement* selectMaxUpdSp {};
      cDbStatement* selectDistCompname {};
      cDbStatement* selectByCompName {};
      cDbStatement* selectByCompNames {};
      cDbStatement* selectByCompNamesCombined {};
      cDbStatement* selectByCompNamesCombinedLv {};
      cDbStatement* updateEpisodeAtEvents {};
      cDbStatement* updateScrReference {};
      cDbStatement* selectMaxMapOrd {};
      cDbStatement* selectMapOrdOf {};
      cDbStatement* selectMapNameOf {};
      cDbStatement* countDvbChanges {};
      cDbStatement* selectNewRecordings {};
      cDbStatement* countNewRecordings {};
      cDbStatement* selectRecordingEvent {};
      cDbStatement* selectRecOtherClient {};
      cDbStatement* selectActiveVdrs {};
      cDbStatement* selectWebUsers {};
      cDbStatement* cleanupTimerActions {};
      cDbStatement* selectNotAssumedTimers {};
      cDbStatement* countMergedImages {};

      cDbValue changeCount;
      cDbValue newRecCount;
      cDbValue mergedImageCount;
      cDbValue maxLvDistance;

      cDbProcedure* procMergeEpg {};
      cDbProcedure* procUser {};

   private:

      int initDb();
      int exitDb();
      int checkDbDdl();

      // int migrateFromDbApi6();
      // int migrateFromDbApi7();
      int tryFillEmptyRecTableFields();
      int checkProcedure(const char* name, cDBS::ProcType type, cDbProcedure* fp = 0);
      int checkView(const char* name, const char* file);
      int registerMe();

      int loadPlugins();
      int initPlugins();
      int initPluginDb();
      int exitPluginDb();

      void setState(cEpgdState::State state, time_t lastUpdate = 0, int silent = no);

      int loadChannelmap();
      int reloadChannelmap();
      void updateChannelLists();
      int updateChannelLogos();
      int loadChannelLogos(std::string& result);
      int updateMapOrder();
      int updateMapNames();
      bool isKnownChannel(const std::string& channelId);
      int updateMapRow(const char* extid, const char* source, const char* chan, int merge, int vps);
      int applyChannelmapChanges();
      int checkConnection();

      // work

      int update();
      int cleanupEvents();
      int cleanupPictures();
      int cleanupImageRefs();
      int updateSearchTimers(int force = yes, const char* reason = "");
      int getPictures();
      void checkEventIdConflict();
      int assignEventIdRange(const char* source, int64_t& offset);
      int storeImageRefs(tEventId evtId, const char* source, const char* images, const char* ext, const char* fileref);
      int scrapNewEvents();
      int cleanupSeriesAndMovies();
      void scrapNewRecordings(int count);

      // plugin interface

      int cleanupBefore();
      int cleanupAfter();
      int getPicture(const char* source, const char* imagename, const char* fileRef, MemoryStruct* data);
      int processDay(int day, int fullupdate, Statistic* stat);

      // series

      int evaluateEpisodes();
      int updateEpisodes();
      int markChangedEpisodeRecordings();
      int lookupSeriesDataForRecording(cDbRow* recording, cTVDBManager::SeriesLookupData& lookupData);

      // scraper stuff

      int initScrapers();
      void exitScrapers();
      void checkScrapers();
      bool checkEventsForRecording(int eventId, const std::string& channelId, int& seriesId, int& episodeId, int& movieId);

      // data

      bool withutf8 {false};
      bool scrapAndExit {false};
      time_t nextUpdateAt {0};
      int updateAtMinute {na};              // time of the daily update (minute of the day), na -> not set
      time_t lastUpdateAt {0};
      time_t lastMergeAt {0};
      std::string channelmapStamp;          // of the loaded channelmap.conf

      bool fullupdate {false};
      bool fullreload {false};

      std::vector<PluginLoader*> plugins;

      cTVDBManager* tvdbManager {};
      cMovieDBManager* movieDbManager {};
      cSearchTimer* search {};

      // each source has its own range of event ids, all below 2^32 since the event id of the VDR has 32 bit

      static constexpr uint64_t eventIdRangeSize {500000000};
      static constexpr int eventIdRangeCount {8};
      std::map<std::string,int64_t> eventIdOffsets;      // by source, na -> no range available

      cDbStatement* selectIdConflict {};
      cDbValue conflictSource;
      std::map<std::string,size_t> eventIdConflicts;     // by 'source/source', of the current update

      static bool shutdown;
      static bool epgTrigger;
      static bool searchTimerTrigger;
      static bool recTableFixTrigger;
      static bool eloquenceTrigger;
};
