/*
 * searchtimer.h
 *
 * See the README file for copyright information
 *
 */

#ifndef __SEARCHTIMER_H
#define __SEARCHTIMER_H

#include <list>
#include <string>

#include "common.h"
#include "configuration.h"
#include "db.h"
#include "epgservice.h"
#include "json.h"

class Python;

//***************************************************************************
// Search Timer
//***************************************************************************

class cSearchTimer
{
   public:

      explicit cSearchTimer(cFrame* aParent);
      ~cSearchTimer();

      int init(const char* confDir);
      int initDb();
      int exitDb();
      int checkConnection();
      int dbConnected(int force = no) { return connection && (!force || connection->check() == success); }

      int modified();  // check if a search timer is modified by user
      int updateSearchTimers(int force = yes, const char* reason = "");
      int checkTimers();
      int hasRejectedTimers() { return !rejectedTimers.empty(); }
      int reportRejectedTimers();

      int getSearchMatches(cDbRow* searchTimer, json_t* obj, int start = 0, int max = na, int hideDone = no);
      int getDoneFor(cDbRow* searchTimer, cDbRow* useevent, json_t* obj);
      int checkTimerConflicts(std::string& mailBody);
      int getUsedTransponderAt(time_t lStartTime, time_t lEndTime, std::string& mailPart, std::string& timerIds);

   private:

      struct cTccTimerData
      {
         long id;
         int begin;
         int end;
         time_t startTime;
         time_t endTime;
         std::string transponder;
         std::string channel;
         std::string file;
      };

      struct cTccTransponder
      {
         std::list<cTccTimerData> timers;
      };

      // timers rejected by checkTimers() since their event is no longer in the EPG,
      //   reported after the search timer run (replaced or not)

      struct RejectedTimer
      {
         long timerId {0};
         long eventId {0};
         long autotimerId {0};
         std::string autotimerName;
         std::string file;
         std::string compTitle;
         std::string compShortText;
      };

      std::list<RejectedTimer> rejectedTimers;

      int checkReplacedTimer(int newTimerId, const char* file, const char* channelname);

      cDbStatement* prepareSearchStatement(cDbRow* searchTimer);
      int matchCriterias(cDbRow* searchTimer, cDbRow* event);
      std::string matchKey();
      int isAlreadyDone(int repeatfields, json_t* obj = 0, int silent = no);
      int createTimer(int id);
      int modifyCreateTimer(cDbRow* timerRow, int& newid, int createRetry = no);
      // int rejectTimer(cDbRow* timerRow);
      int modifyTimer(cDbTable* timerDb, TimerAction action);

      // data

      Python* ptyRecName {};

      cDbConnection* connection {};

      cDbTable* searchtimerDb {};
      cDbTable* useeventsDb {};
      cDbTable* timersDoneDb {};
      cDbTable* timerDb {};
      cDbTable* mapDb {};
      cDbTable* vdrDb {};
      // cDbTable* messageDb {};

      cDbStatement* selectChannelFromMap {};
      cDbStatement* selectDoneTimer {};
      cDbStatement* selectActiveSearchtimers {};
      cDbStatement* selectSearchtimerMaxModSp {};
      cDbStatement* selectSearchTimerByName {};
      cDbStatement* selectSearchTimerById {};
      // cDbStatement* selectActiveVdrs {};
      cDbStatement* selectAllTimer {};
      cDbStatement* selectRPTimerByEvent {};
      cDbStatement* selectTimerByEventId {};
      cDbStatement* selectConflictingTimers {};
      cDbStatement* selectFailedTimerByEvent {};
      cDbStatement* selectEvent {};
      cDbStatement* selectEventByChannelTime {};

      cDbValue startValue;
      cDbValue endValue;

      time_t lastSearchTimerUpdate {0};

      static int searchField[];
      static const char* searchFieldName[];
      static int repeadCheckField[];
      static const char* repeadCheckFieldName[];

      cFrame* parent {};
};

//***************************************************************************
#endif // __SEARCHTIMER_H
