/*
 * configuration.c
 *
 * See the README file for copyright information and how to reach the author.
 *
 */

#include <algorithm>
#include <regex>

#include "configuration.h"
#include "epgservice.h"

time_t cSystemNotification::lastWatchdogAt = time(0);
const char* cSystemNotification::pidfile = "";

//***************************************************************************
// Class cSystemNotification
//***************************************************************************

cSystemNotification::cSystemNotification()
   : cThread("SystemNotification", yes)
{
   interval = 0;
   stop = no;
}

//***************************************************************************
// System Watchdog Check / notify
//***************************************************************************

void cSystemNotification::check(int force)
{
   if (interval && (force || lastWatchdogAt <= time(0) - interval))
   {
      // notify all 'n' seconds

      notify(evKeepalive);
      lastWatchdogAt = time(0);
   }
}

//***************************************************************************
// Start / Stop notification thread
//***************************************************************************

int cSystemNotification::startNotifyThread(int timeout)
{
   threadTimeout = timeout;
   Start(yes);
   return success;
}

int cSystemNotification::stopNotifyThread()
{
   stop = yes;
   sysWaitCondition.Broadcast();
   Cancel(3);
   return success;
}

//***************************************************************************
// action
//***************************************************************************

void cSystemNotification::action()
{
   cMyMutex mutex;
   time_t timeoutAt = time(0) + threadTimeout;

   stop = no;
   mutex.Lock();

   while (time(0) < timeoutAt && Running() && !stop)
   {
      // tell(0, "loop ...");

      sysWaitCondition.TimedWait(mutex, interval*1000);

      if (!stop)
         check();
   }

   if (time(0) >= timeoutAt)
      tell(eloWarning, "Warning: Ending notification thread, timeout reached!");
}

//***************************************************************************
// Notify System Deamon :o :(
//***************************************************************************

int cSystemNotification::notify(int event, const char* format, ...)
{
#ifdef USESYSD
   char* message {};
   char* tmp {};
   va_list ap;

   if (isEmpty(format))
      format = "";

   va_start(ap, format);
   vasprintf(&tmp, format, ap);

   switch (event)
   {
      case evStatus:    asprintf(&message, "%s", tmp);               break;
      case evStopping:  asprintf(&message, "STOPPING=1\n%s", tmp);   break;
      case evReady:     asprintf(&message, "READY=1\nSTATUS=Ready\nMAINPID=%d\n%s", getpid(), tmp);  break;
      case evKeepalive: asprintf(&message, "WATCHDOG=1\n%s", tmp);   break;
   }

   tell(event == evKeepalive ? eloDetail : eloInfo, "Calling sd_notify(%s)", message);
   sd_notify(0, message);

   free(tmp);
   free(message);
#endif

   // handle pidfile at evReady / evStopping

   if (!isEmpty(pidfile))
   {
      if (event == evReady)
      {
         FILE* f = fopen(pidfile, "w");

         if (f)
         {
            pid_t pid = getpid();
            tell(eloInfo, "Creating pidfile '%s'; pid %d", pidfile, pid);
            fprintf(f, "%d\n", pid);
            fclose(f);
         }
         else
            tell("Error: Can't create pid file '%s' error was (%d) '%s'", pidfile, errno, strerror(errno));
      }
      else if (event == evStopping)
      {
         if (fileExists(pidfile))
         {
            tell(eloInfo, "Removing pidfile '%s'", pidfile);
            removeFile(pidfile);
         }
      }
   }

   return done;
}

//***************************************************************************
// Get Watchdog State
//***************************************************************************

int cSystemNotification::getWatchdogState(int minInterval)
{
   interval = 0;

#ifdef USESYSD

#  ifdef SYSDWDIFO
   uint64_t us = 0;
   int sec;

   if (sd_watchdog_enabled(0, &us) > 0 && us > 0)
   {
      sec = us / tmeUsecondsPerSecond;

      if (sec < minInterval*2)
      {
         tell(eloWarning, "Warning: Systemd watchdog configured to (%ds) but min %ds are required,"
              "  ignoring watchdog", sec, minInterval * 2);
         return no;
      }

      interval = sec / 2;

      tell(eloInfo, "Info: Systemd watchdog request interval of at least(%ds), using (%ds) now!", sec, interval);

      return yes;
   }

   tell(eloInfo, "Info: Systemd watchdog not configured, epgd won't be sending keep-alive messages!");

#  else
   interval = defaultInterval;
   return yes;
#  endif

#else
   tell(1, "Info: Systemd support not enabled, epgd won't be sending notifications!");
#endif

   return no;
}

//***************************************************************************
// Class Frame
//***************************************************************************

//***************************************************************************
// Mail Receivers
//  - only plain addresses (or local users), the mail command would e.g. execute
//    '|command', write to '/file' and take '-x' as option
//  - returns them comma separated
//***************************************************************************

static std::string mailReceivers(const char* receivers)
{
   static const std::regex address("[A-Za-z0-9_][A-Za-z0-9._%+-]*(@[A-Za-z0-9][A-Za-z0-9.-]*)?");

   std::string list = notNull(receivers, "");
   std::string result;

   std::replace_if(list.begin(), list.end(), [](unsigned char c) { return isspace(c) || c == ';'; }, ',');

   for (const auto& r : split(list, ','))
   {
      if (r.empty())
         continue;

      if (r.length() > 254 || !std::regex_match(r, address))
      {
         tell(eloWarning, "Warning: Ignoring invalid mail receiver '%s'", r.c_str());
         continue;
      }

      result += (result.empty() ? "" : ",") + r;
   }

   return result;
}

//***************************************************************************
// Send Mail
//***************************************************************************

int cFrame::sendMail(const char* mimeType, const char* receivers,
                     const char* subject, const char* body)
{
   static const std::regex mimeExp("[A-Za-z0-9.+-]{1,60}/[A-Za-z0-9.+-]{1,60}");

   char mailScript[sizeMaxParameterValue+TB] {};

   getParameter("epgd", "mailScript", mailScript, sizeof(mailScript));

   if (isEmpty(mailScript) || isEmpty(receivers))
      return done;

   std::string to = mailReceivers(receivers);

   if (to.empty())
      return fail;

   std::string type = notNull(mimeType, "");

   if (!std::regex_match(type, mimeExp))
      type = "text/plain";

   // no line breaks in the header

   std::string subj = notNull(subject, "");
   std::replace_if(subj.begin(), subj.end(), [](unsigned char c) { return iscntrl(c); }, ' ');

   // some mail commands execute lines starting with '~' (tilde escapes)

   std::string text = notNull(body, "");

   for (size_t pos = 0; pos != std::string::npos && pos < text.length(); )
   {
      if (text[pos] == '~')
         text.insert(pos, " ");

      pos = text.find_first_of("\r\n", pos);

      if (pos != std::string::npos)
         pos++;
   }

   tell(eloInfo, "Send mail '%s' with [%s] to '%s' (%s)", subj.c_str(), text.c_str(), to.c_str(), type.c_str());

   int res = runCommand({ mailScript, subj, text, type, to });

   if (res != 0)
   {
      tell("Error: Result of command '%s' was (%d)", mailScript, res);
      return fail;
   }

   return success;
}
