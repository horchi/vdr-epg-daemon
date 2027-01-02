/*
 * httpd.h
 *
 * See the README file for copyright information and how to reach the author.
 *
 */

#pragma once

#include <sys/types.h>
#include <signal.h>
#include <arpa/inet.h>

#include <stdio.h>            // before microhttpd.h
#include <stdint.h>           // for old microhttpd.h versions

#include <microhttpd.h>

#if MHD_VERSION < 0x00097002
#  define MHD_Result int
#endif

#include "lib/epgservice.h"
#include "lib/json.h"
#include "lib/configuration.h"
#include "lib/searchtimer.h"

#include <map>
#include <set>
#include <string>
#include <vector>

#include "channelmapfile.h"
#include "channellogo.h"

//***************************************************************************
// Host Probe
//   state of a VDR host by a connect to its SVDRP port:
//     "vdr"  - the port answers (VDR is running)
//     "up"   - connection refused (host is up, VDR not running)
//     "down" - no answer in time / unreachable (host is off)
//***************************************************************************

struct HostProbe
{
   std::string ip;
   int port {0};
   json_t* obj {};            // json object to add 'hoststate' to (optional)
   int fd {-1};
   const char* state {"down"};
};

void probeHosts(std::vector<HostProbe>& probes, int timeoutMs = 800);

#include "epgdconfig.h"

#include "HISTORY.h"

#define confDirDefault "/etc/epgd"
#define EPGDNAME "epgd"

extern const char* confDir;

//***************************************************************************
// Http Tools
//***************************************************************************

class cWebTools
{
   public:

      static int loadFromFs(MemoryStruct* data, const char* filename, const char* subPath);
      static time_t getModTimeOf(const char* filename, const char* subPath);
      static int getIntParameter(MHD_Connection* tcp, const char* name, int def = 0);
      static const char* getStrParameter(MHD_Connection* tcp, const char* name, const char* def = 0);
      static const char* getStrHeader(MHD_Connection* tcp, const char* name, const char* def = 0);
      static time_t getTimeHeader(MHD_Connection* tcp, const char* name, const char* def = 0);

      static MHD_Response* createHttpResponse(MemoryStruct* data);
      static int addHeaderItem(MHD_Response* response, const char* name, const char* value);
};

//***************************************************************************
// EPG Http Daemon
//***************************************************************************

class cEpgHttpd : public cFrame, public cWebTools, public cSystemNotification
{
   public:

      struct Session
      {
         std::string id;    // session id
         std::string user;
         int rights {0};
         time_t start {0};
         time_t last {9};   // last activity
      };

      struct UserRight
      {
         const char* url;
         unsigned int mask;
      };

      cEpgHttpd();
      ~cEpgHttpd();

      int init();
      int exit();
      int initDb();
      int exitDb();
      int checkConnection();
      int setSession(const char* sessionId);
      int hasRights(const char* url, json_t* response, int& statusCode);
      int needLogin();
      bool isAdmin();
      int grantAdmin(const char* user);

      int loop();
      int atConfigItem(const char* Name, const char* Value) override;

      bool doShutDown()               { return shutdown; }

      static void downF(int signal)  { tell(eloWarning, "Shutdown triggered with signal %d", signal); shutdown = true; }

   protected:

      //

      int dbConnected(int force = no) { return connection && (!force || connection->check() == success); }

      // dispatcher

      int performHttpGet(MHD_Connection* connection, const char* inurl, MemoryStruct* data);
      int performDataRequest(MHD_Connection* connection, const char* url, MemoryStruct* data);
      int performPostData(const char* url, MemoryStruct* data);

      //

      int collectScraperData(json_t* oScraperData, int movieId, int seriesId, int episodeId);

      // action requests

      int doChannelSwitch(MHD_Connection* tcp, json_t* obj);
      int doUpdateSearchtimer(MHD_Connection* tcp, json_t* obj);
      int doUpdateEpg(MHD_Connection* tcp, json_t* obj);
      int doUpdateRecordingTable(MHD_Connection* tcp, json_t* obj);
      int doWakeupVdr(MHD_Connection* tcp, json_t* obj);

      int doRenameRecording(MHD_Connection* tcp, json_t* obj);
      int doReplayRecording(MHD_Connection* tcp, json_t* obj);
      int doDeleteRecording(MHD_Connection* tcp, json_t* obj);
      int doRecStreamInfo(MHD_Connection* tcp, json_t* obj);
      int recordingFiles(MHD_Connection* tcp, std::vector<std::string>& files, json_t* obj);
      int doRecHlsStart(MHD_Connection* tcp, json_t* obj);
      int doLiveHlsStart(MHD_Connection* tcp, json_t* obj);
      int doRecHlsState(MHD_Connection* tcp, json_t* obj);
      int doRecHlsStop(MHD_Connection* tcp, json_t* obj);
      MHD_Result serveHls(MHD_Connection* tcp, const char* url);
      MHD_Result serveRemote(MHD_Connection* tcp, const char* url);
      static void stopRemoteTunnels();
      static void hlsHousekeeping(int all = 0);
      void loadHlsPath();
      static json_t* streamParameterOptions(const char* name);
      void initLiveStreamUrl();
      int doHitKey(MHD_Connection* tcp, json_t* obj);

      // post requests

      int storeChannels(json_t* jobj, json_t* obj);
      int deleteTimerJobs(json_t* jInData, json_t* response);
      int deleteVdrs(json_t* jInData, json_t* response);
      int saveVdr(json_t* jInData, json_t* response);
      int saveChannelList(json_t* jInData, json_t* response);
      int saveChannelMap(json_t* jInData, json_t* response);

      struct ChannelMapChanges
      {
         std::map<std::string,std::vector<cChannelMapFile::Source>> channels;   // new sources by channel
         std::set<std::string> disable;                                         // comment out
         std::set<std::string> enable;                                          // activate, if commented out
      };

      int checkChannelMap(json_t* jMap, cChannelMapFile& file, ChannelMapChanges& changes, json_t* response);
      int storeChannelMap(cChannelMapFile& file, const ChannelMapChanges& changes, json_t* response, std::string& error);
      int initChannelList(json_t* jInData, json_t* response);
      int reloadChannelMap(json_t* jInData, json_t* response);
      int storeDoneTimers(json_t* jInData, json_t* response);
      int storeTimerJob(json_t* jobj, json_t* obj);
      int storeSearchTimer(json_t* jobj, json_t* obj);
      int storeParameters(json_t* jInData, json_t* response);
      int doSearch(json_t* jInData, json_t* response);
      int doSendMail(json_t* jInData, json_t* response);
      int doLogin(json_t* jInData, json_t* response);
      int storeUsers(json_t* jInData, json_t* response);
      int markMessages(json_t* jInData, json_t* response);

      // tools

      int modifyCreateTimer(cDbRow* timerRow);
      void fillDoneFromEvent(char state, const char* channelname);
      int updateDoneCache();
      char getDoneState();
      bool recordingExists();

      // query requests

      int doEvents(MHD_Connection* connection, json_t* obj);
      int doEvent(MHD_Connection* connection, json_t* obj, MemoryStruct* data);
      int doTimers(MHD_Connection* connection, json_t* obj);
      int doRecordings(MHD_Connection* connection, json_t* obj);
      int doRecording(MHD_Connection* connection, json_t* obj);
      int doParameters(MHD_Connection* tcp, json_t* obj);
      int doRecDirs(MHD_Connection* connection, json_t* obj);
      int doTimerJobs(MHD_Connection* tcp, json_t* obj);
      int doMessages(MHD_Connection* tcp, json_t* obj);
      int doDoneTimers(MHD_Connection* tcp, json_t* obj);
      int doDoneTimer(MHD_Connection* tcp, json_t* obj);
      int doSearchtimers(MHD_Connection* tcp, json_t* obj);
      int doImage(MHD_Connection* connection, json_t* obj, MemoryStruct* data);
      int doEpgImage(MemoryStruct* data, int useId, int lfn = 0);
      int doRecImage(MemoryStruct* data, const char* imgKey, int lfn = 0);
      std::string getLogoDir();
      std::string findLogo(const char* id, const std::string& name);

      // central channel logos (weblogo.c)

      struct ChannelLogos
      {
         std::vector<cChannelLogo::Logo> logos;
         cChannelLogo::Selection selection;
      };

      bool centralLogos();
      int loadLogos(const char* id, std::map<std::string,ChannelLogos>& logos);
      std::string getLogoVariant();
      std::string getListName(const char* id, bool* found = nullptr);
      bool findCentralLogo(const char* id, cChannelLogo::Logo& logo, time_t& modTime);
      int centralLogoImage(const char* id, const char* source, const char* variant, MemoryStruct* data);
      int selectLogo(const char* id, const char* channelName, const char* source, const char* variant);
      int storeLogo(const char* id, const char* channelName, const char* source, const char* logoName,
                    const char* format, const char* image, int size);
      int logosChanged();
      int getFormerChannels(std::vector<std::pair<std::string,std::string>>& channels);
      int doChannelLogos(MHD_Connection* tcp, json_t* obj);
      int saveChannelLogos(json_t* jInData, json_t* response);
      int uploadChannelLogo(json_t* jInData, json_t* response);
      int importChannelLogos(json_t* jInData, json_t* response);
      int loadChannelLogos(json_t* jInData, json_t* response);
      int countUnreleasedLogos(std::map<std::string,ChannelLogos>& logos);
      int releaseChannelLogos(json_t* jInData, json_t* response);
      int saveVdrLogos(json_t* jInData, json_t* response);
      std::string getChannelName(const char* id);
      int doChannelLogo(MHD_Connection* connection, json_t* obj, MemoryStruct* data);
      int doChannelLogoInfo(MHD_Connection* connection, json_t* obj);
      int doMissingLogos(MHD_Connection* tcp, json_t* obj);
      int doMovieMedia(MHD_Connection* connection, json_t* obj, MemoryStruct* data);
      int doSeriesMedia(MHD_Connection* connection, json_t* obj, MemoryStruct* data);
      int doGenres(MHD_Connection* connection, json_t* obj);
      int doCategories(MHD_Connection* connection, json_t* obj);
      int doTipps(MHD_Connection* connection, json_t* obj);
      int doChannels(MHD_Connection* connection, json_t* obj);
      int doVdrs(MHD_Connection* connection, json_t* obj);
      int doChannelList(MHD_Connection* tcp, json_t* obj);
      int doChannelMap(MHD_Connection* tcp, json_t* obj);
      int doVdrChannelList(MHD_Connection* tcp, json_t* obj);
      int doUsers(MHD_Connection* connection, json_t* obj);
      int doProxy(MHD_Connection* tcp, json_t* obj, MemoryStruct* data);
      int doLog(MHD_Connection* tcp, json_t* obj);
      int doDebug(MHD_Connection* tcp, json_t* obj);

      // helper ..

      int __attribute__ ((format(printf, 4, 5)))  buildResponse(json_t* obj, int state, const char* format, ...);
      int __attribute__ ((format(printf, 5, 6)))  message(int level, char type, const char* title, const char* format, ...) override;

      const char* methodOf(const char* url);
      int ipOfVdr(const char* uuid, const char*& ip, int& port);
      int startVdr(const char* uuid, std::string& result);
      int vdrOfRecording(const char* uuid, int common, std::string& ip, int& port, std::string& videoDir);
      int triggerVdrs(const char* trg, const char* plug = 0, const char* options = 0);
      int triggerVdr(const char* ip, unsigned int port, const char* trg,
                     const char* plug = 0, const char* options = 0, char* res = 0);

      int triggerEpgd(int signal = SIGUSR1);   // SIGUSR1: searchtimer update, SIGHUP: EPG update, SIGURG: reload eloquence
      int wakeupVdr(const char* uuid);

      // static

      static MHD_Result dispatcher(void* cls, struct MHD_Connection* connection,
                                   const char* url, const char* method,
                                   const char* version, const char* upload_data,
                                   size_t* upload_data_size, void** con_cls);

      // data

      MHD_Daemon* daemon {};
      MemoryStruct keyPem;
      MemoryStruct certPem;

      std::map<std::string,Session> sessions;
      Session* currentSession {0};
      int loginWithSession {no};
      time_t lastSdWatchdogAt {0};

      int withutf8 {no};
      cSearchTimer* search {};
      static thread_local Python* ptyRecName;

      // database stuff

      cDbConnection* connection {};
      cDbTable* useeventsDb {};
      cDbTable* mapDb {};
      cDbTable* channelListDb {};
      cDbTable* channelLogoDb {};
      cDbTable* channelLogoSelDb {};
      cDbTable* channelLogoRelDb {};
      cDbTable* imageDb {};
      cDbTable* imageRefDb {};
      cDbTable* vdrDb {};
      cDbTable* timerDb {};
      cDbTable* timersDoneDb {};
      cDbTable* searchtimerDb {};
      cDbTable* movieDb {};
      cDbTable* movieActorsDb {};
      cDbTable* movieActorDb {};
      cDbTable* movieMediaDb {};
      cDbTable* seriesDb {};
      cDbTable* seriesEpisodeDb {};
      cDbTable* seriesMediaDb {};
      cDbTable* seriesActorsDb {};
      cDbTable* recordingDirDb {};
      cDbTable* recordingListDb {};
      cDbTable* recordingImageDb {};
      cDbTable* userDb {};
      cDbTable* messageDb {};

      cDbStatement* updateMap {};
      cDbStatement* updateTimerAName {};
      cDbStatement* updateDoneAName {};
      cDbStatement* selectEventsAt {};
      cDbStatement* selectEventsNext {};
      cDbStatement* selectEventsStartInRange {};
      cDbStatement* selectGenres {};
      cDbStatement* selectCategories {};
      cDbStatement* selectTipps {};
      cDbStatement* selectEvent {};
      cDbStatement* selectEventByTime {};
      cDbStatement* selectAllMap {};
      cDbStatement* selectMapById {};
      cDbStatement* selectVdrs {};
      cDbStatement* selectUsers {};
      cDbStatement* selectAllTimer {};
      cDbStatement* selectTimerById {};
      cDbStatement* selectTimerByEventId {};
      cDbStatement* selectAllSearchTimer {};
      cDbStatement* selectPendingTimerActions {};
      cDbStatement* selectDoneKeys {};
      cDbStatement* selectDoneVersion {};
      cDbStatement* selectAllLogos {};
      cDbStatement* selectLogosById {};
      cDbStatement* selectAllLogoSel {};
      cDbStatement* selectLogoSelById {};
      cDbStatement* selectLogoRel {};
      cDbStatement* selectRecordingKeys {};
      cDbStatement* selectRecordingVersion {};
      cDbStatement* selectMovie {};
      cDbStatement* selectMovieActors {};
      cDbStatement* selectMovieMedia {};
      cDbStatement* selectSerie {};
      cDbStatement* selectSeriesEpisode {};
      cDbStatement* selectSeriesMedia {};
      cDbStatement* selectActiveVdrs {};
      cDbStatement* selectMasterVdr {};
      cDbStatement* selectChannelList {};
      cDbStatement* selectListById {};
      cDbStatement* updateMapByList {};
      cDbStatement* selectRecordingDirs {};
      cDbStatement* selectRecordingByPath {};
      cDbStatement* selectChannelFromMap {};
      cDbStatement* selectUserByMd5 {};
      cDbStatement* selectAllRecordings {};
      cDbStatement* selectDoubleRecordings {};
      cDbStatement* selectRecordingForEventByLv {};
      cDbStatement* selectPendingMessages {};
      cDbStatement* selectWebUsers {};

      // special values for statements

      cDbValue endTime;
      cDbValue startTime;
      cDbValue imageSize;
      cDbValue merge;
      cDbValue imageid;
      cDbValue matchDensityTitle;
      cDbValue matchDensityShorttext;

      // timersdone keys (title + shorttext) with their state, to mark events
      //   already recorded or planned in the EPG views

      std::map<std::string,char> doneCache;
      std::set<std::string> recordingCache;         // same keys of the existing recordings
      long doneCacheCount {na};
      long doneCacheUpdSp {na};
      long doneCacheRecCount {na};
      long doneCacheRecUpdSp {na};

      // just pointer to the values of cDbTable instances. Don't free them ;)

      cDbValue* vdrState {};
      cDbValue* vdrIp {};
      cDbValue* vdrSvdrp {};
      cDbValue* vdrUuid {};

      cDbValue* eventsUpdSp {};
      cDbValue* eventsGenre {};
      cDbValue* eventsCategory {};
      cDbValue* eventsTipp {};

      cDbValue* mapChannelName {};
      cDbValue* mapChannelId {};
      cDbValue* mapSource {};

      cDbValue* imagerefImgName {};
      cDbValue* imageUpdSp {};
      cDbValue* imageImage {};

      cDbValue* moviemediaMediaContent {};
      cDbValue* moviemediaMediaType {};
      cDbValue* movieactorActorId {};
      cDbValue* seriesepisodeSeasonNumber {};
      cDbValue* seriesepisodeEpisodeId {};

      cDbValue* seriesmediaMediaType {};
      cDbValue* seriesmediaActorId {};
      cDbValue* seriesmediaMediaContent {};

      // static

      static bool shutdown;
      static cEpgHttpd* singleton;
      static UserRight userrights[];

      UserMask toRightMask(const char* url);
};

//***************************************************************************
// cHttpService
//***************************************************************************

/*

class cHttpService
{
   public:

      cHttpService()
      {
         daemon = 0;
      }

      virtual int init()
      {
         if (!(daemon = MHD_start_daemon(MHD_USE_SELECT_INTERNALLY,
                                         EPG2VDRConfig.httpPort,
                                         0, 0,                        // accept policy callback
                                         &dispatcher, 0,              // access handler callback
                                         MHD_OPTION_END)))
         {
            tell(0, "Error: Start of http server failed '%s'", strerror(errno));
            return fail;
         }

         return success;
      }

      virtual int exit()
      {
         MHD_stop_daemon(daemon);
         daemon = 0;
         return success;
      }

   protected:

      static int dispatcher(void* cls, MHD_Connection* con,
                            const char* url, const char* method,
                            const char* version, const char* upload_data,
                            size_t* upload_data_size, void** con_cls);


      MHD_Daemon* daemon;
};
*/
