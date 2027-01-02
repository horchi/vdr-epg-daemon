/*
 * logoloader.c
 *
 * See the README file for copyright information
 *
 */

#include <curl/curl.h>

#include <algorithm>
#include <map>
#include <set>

#include "lib/common.h"

#include "epgd.h"
#include "channellogo.h"

//***************************************************************************
// Class cLogoDownload
//  - several requests at once, most of them are small or answered by 304 / 404
//***************************************************************************

class cLogoDownload
{
   public:

      struct Request
      {
         std::string url;
         std::string ifNoneMatch;
         size_t maxSize {0};

         // result

         long code {0};                   // http code or 0 on errors
         std::string data;
         std::string etag;
         // while it's active

         CURL* handle {};
         struct curl_slist* headers {};
      };

      // perform all requests, stops on shutdown or if nearly nothing works

      static int perform(std::vector<Request*>& requests, cSystemNotification* notification)
      {
         const size_t maxParallel {8};
         const int maxErrors {20};
         size_t next {0};
         int active {0};
         int errors {0};
         CURLM* multi = curl_multi_init();

         if (!multi)
            return fail;

         curl_multi_setopt(multi, CURLMOPT_MAX_HOST_CONNECTIONS, (long)maxParallel);

         while ((next < requests.size() || active) && !cEpgd::doShutDown() && errors < maxErrors)
         {
            CURLMsg* msg {};
            int running {0};
            int queued {0};

            while (next < requests.size() && active < (int)maxParallel)
            {
               if (CURL* handle = create(requests[next++]))
               {
                  curl_multi_add_handle(multi, handle);
                  active++;
               }
            }

            curl_multi_perform(multi, &running);

            while ((msg = curl_multi_info_read(multi, &queued)))
            {
               if (msg->msg != CURLMSG_DONE)
                  continue;

               CURL* handle = msg->easy_handle;
               CURLcode res = msg->data.result;
               Request* r {};

               curl_easy_getinfo(handle, CURLINFO_PRIVATE, &r);

               if (res == CURLE_OK)
                  curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &r->code);
               else
                  tell(eloWarning, "Warning: Download of '%s' failed, %s", r->url.c_str(), curl_easy_strerror(res));

               if (r->code != 200 && r->code != 304 && r->code != 404)
                  errors++;

               remove(multi, handle, r);
               active--;
            }

            notification->check();

            if (active)
               curl_multi_wait(multi, nullptr, 0, 200, nullptr);
         }

         // still active ones after an abort

         for (auto r : requests)
         {
            if (r->handle)
               remove(multi, r->handle, r);
         }

         curl_multi_cleanup(multi);

         return next >= requests.size() && !active ? success : fail;
      }

   private:

      static CURL* create(Request* r)
      {
         CURL* handle = curl_easy_init();

         if (!handle)
            return nullptr;

         if (!isEmpty(EpgdConfig.proxy))
         {
            curl_easy_setopt(handle, CURLOPT_PROXYTYPE, CURLPROXY_HTTP);
            curl_easy_setopt(handle, CURLOPT_PROXY, EpgdConfig.proxy);
         }

         if (!r->ifNoneMatch.empty())
            r->headers = curl_slist_append(nullptr, ("If-None-Match: " + r->ifNoneMatch).c_str());

         r->handle = handle;
         curl_easy_setopt(handle, CURLOPT_PRIVATE, r);
         curl_easy_setopt(handle, CURLOPT_URL, r->url.c_str());
         curl_easy_setopt(handle, CURLOPT_HTTPHEADER, r->headers);
         curl_easy_setopt(handle, CURLOPT_FOLLOWLOCATION, 1L);
         curl_easy_setopt(handle, CURLOPT_MAXREDIRS, 5L);
         curl_easy_setopt(handle, CURLOPT_NOSIGNAL, 1L);
         curl_easy_setopt(handle, CURLOPT_CONNECTTIMEOUT, 10L);
         curl_easy_setopt(handle, CURLOPT_TIMEOUT, 30L);
         curl_easy_setopt(handle, CURLOPT_USERAGENT, "epgd");
         curl_easy_setopt(handle, CURLOPT_ACCEPT_ENCODING, "");
         curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, onData);
         curl_easy_setopt(handle, CURLOPT_WRITEDATA, r);
         curl_easy_setopt(handle, CURLOPT_HEADERFUNCTION, onHeader);
         curl_easy_setopt(handle, CURLOPT_HEADERDATA, r);

         return handle;
      }

      static void remove(CURLM* multi, CURL* handle, Request* r)
      {
         curl_multi_remove_handle(multi, handle);
         curl_easy_cleanup(handle);
         curl_slist_free_all(r->headers);
         r->headers = nullptr;
         r->handle = nullptr;
      }

      static size_t onData(char* ptr, size_t size, size_t nmemb, void* request)
      {
         Request* r = (Request*)request;

         if (r->data.size() + size*nmemb > r->maxSize)
            return 0;                                    // abort

         r->data.append(ptr, size*nmemb);
         return size*nmemb;
      }

      static size_t onHeader(char* ptr, size_t size, size_t nmemb, void* request)
      {
         std::string line(ptr, size*nmemb);

         if (strncasecmp(line.c_str(), "etag:", 5) == 0)
         {
            size_t from = line.find_first_not_of(" \t\r\n", 5);
            size_t to = line.find_last_not_of(" \t\r\n");

            if (from != std::string::npos && to >= from && to - from < 100)
               ((Request*)request)->etag = line.substr(from, to - from + 1);
         }

         return size*nmemb;
      }
};

//***************************************************************************
// Update Channel Logos
//  - load the logos of the channels of the central list from the repository:
//      <channelLogoUrl>/srp.index, <channelLogoUrl>/logos/<name>.<variant>.<svg|png>
//  - on request of the web interface, after changes of the channel list and weekly
//***************************************************************************

int cEpgd::updateChannelLogos()
{
   static time_t lastTryAt {0};

   long int enabled {0};
   long int request {0};
   long int loadedAt {0};
   long int listVersion {0};

   getParameter("epgd", "channelLogos", enabled);
   getParameter("epgd", "channelLogoRequest", request);

   if (!request)
   {
      if (!enabled || lastTryAt > time(0) - tmeSecondsPerHour)
         return done;

      getParameter("epgd", "channelLogoLoadedAt", loadedAt);
      getParameter("epgd", "channelListVersion", listVersion);

      if (loadedAt > time(0) - 7 * tmeSecondsPerDay && listVersion <= loadedAt)
         return done;
   }

   lastTryAt = time(0);

   std::string result;
   int status = loadChannelLogos(result);

   if (status == success)
      setParameter("epgd", "channelLogoLoadedAt", (long)lastTryAt);

   tell(status == success ? eloInfo : eloWarning, "Channel logos: %s", result.c_str());

   setParameter("epgd", "channelLogoState", result.substr(0, 250).c_str());
   setParameter("epgd", "channelLogoRequest", 0L);         // at last, the web interface is waiting for it

   return status;
}

//***************************************************************************
// Load Channel Logos
//***************************************************************************

int cEpgd::loadChannelLogos(std::string& result)
{
   struct Channel
   {
      std::string id;
      std::string name;
   };

   struct Known                           // logo already stored
   {
      std::string name;
      std::string format;
      std::string etag;
   };

   char url[sizeMaxParameterValue+TB] {};
   std::vector<Channel> channels;
   std::map<std::string,std::map<std::string,Known>> known;       // by channel and variant
   std::map<std::string,std::string> selected;                    // channel -> name of the selected logo

   // the channels of the central list

   cDbStatement selectChannels(channelListDb);

   selectChannels.build("select ");
   selectChannels.bind("CHANNELID", cDBS::bndOut);
   selectChannels.bind("NAME", cDBS::bndOut, ", ");
   selectChannels.build(" from %s where type = 'C' order by pos", channelListDb->TableName());

   cDbStatement selectLogos(channelLogoDb);

   selectLogos.build("select ");
   selectLogos.bind("CHANNELID", cDBS::bndOut);
   selectLogos.bind("VARIANT", cDBS::bndOut, ", ");
   selectLogos.bind("FORMAT", cDBS::bndOut, ", ");
   selectLogos.bind("NAME", cDBS::bndOut, ", ");
   selectLogos.bind("ETAG", cDBS::bndOut, ", ");
   selectLogos.build(" from %s where source = '%s'", channelLogoDb->TableName(), cChannelLogo::srcPicons);

   cDbStatement selectSelected(channelLogoSelDb);

   selectSelected.build("select ");
   selectSelected.bind("CHANNELID", cDBS::bndOut);
   selectSelected.bind("LOGONAME", cDBS::bndOut, ", ");
   selectSelected.build(" from %s where source = '%s'", channelLogoSelDb->TableName(), cChannelLogo::srcPicons);

   if (selectChannels.prepare() != success || selectLogos.prepare() != success || selectSelected.prepare() != success)
   {
      result = "Fehler beim Zugriff auf die Datenbank";
      return fail;
   }

   channelListDb->clear();

   for (int f = selectChannels.find(); f; f = selectChannels.fetch())
      channels.push_back({ channelListDb->getStrValue("CHANNELID"), notNull(channelListDb->getStrValue("NAME"), "") });

   selectChannels.freeResult();

   if (channels.empty())
   {
      result = "Es gibt keine zentrale Kanalliste";
      return fail;
   }

   channelLogoDb->clear();

   for (int f = selectLogos.find(); f; f = selectLogos.fetch())
      known[channelLogoDb->getStrValue("CHANNELID")][channelLogoDb->getStrValue("VARIANT")]
         = { notNull(channelLogoDb->getStrValue("NAME"), ""), notNull(channelLogoDb->getStrValue("FORMAT"), ""), notNull(channelLogoDb->getStrValue("ETAG"), "") };

   selectLogos.freeResult();
   channelLogoSelDb->clear();

   for (int f = selectSelected.find(); f; f = selectSelected.fetch())
      selected[channelLogoSelDb->getStrValue("CHANNELID")] = notNull(channelLogoSelDb->getStrValue("LOGONAME"), "");

   selectSelected.freeResult();

   // index: '<key>=<name>'

   getParameter("epgd", "channelLogoUrl", url, sizeof(url));

   std::string base = url;

   while (!base.empty() && base.back() == '/')
      base.pop_back();

   tell(eloInfo, "Loading logos of %zu channels from '%s'", channels.size(), base.c_str());

   cLogoDownload::Request indexFile;
   std::vector<cLogoDownload::Request*> requests { &indexFile };

   indexFile.url = base + "/srp.index";
   indexFile.maxSize = 20*1024*1024;
   cLogoDownload::perform(requests, this);

   if (indexFile.code != 200)
   {
      result = "Der Logo-Index konnte nicht geladen werden" + (indexFile.code ? " (HTTP " + std::to_string(indexFile.code) + ")" : std::string());
      return fail;
   }

   std::map<std::string,std::string> index;
   std::map<std::string,std::string> byName;          // normalized name -> logo name

   for (size_t pos = 0; pos < indexFile.data.size(); )
   {
      size_t end = indexFile.data.find('\n', pos);

      if (end == std::string::npos)
         end = indexFile.data.size();

      std::string line = indexFile.data.substr(pos, end - pos);
      size_t eq = line.find('=');
      pos = end + 1;

      if (eq == std::string::npos)
         continue;

      std::string key = line.substr(0, eq);
      std::string name = line.substr(eq+1);

      while (!name.empty() && isspace((unsigned char)name.back()))
         name.pop_back();

      // it will be part of the url

      if (name.empty() || name.length() > 90 || name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-") != std::string::npos)
         continue;

      std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return toupper(c); });
      index[key] = name;
      byName.emplace(cChannelLogo::normalize(name), name);
   }

   if (index.empty())
   {
      result = "Der Logo-Index ist leer oder hat ein unbekanntes Format";
      return fail;
   }

   // find the logo of the channels

   struct Job                             // one variant of a logo
   {
      std::string variant;
      std::string format;
      cLogoDownload::Request request;
   };

   struct Work
   {
      const Channel* channel {};
      std::string name;
      bool match {false};
      std::vector<Job> jobs;
   };

   const int maxSize = channelLogoDb->getField("IMAGE")->getSize();
   std::vector<Work> works;

   for (const auto& channel : channels)
   {
      Work work;
      bool byId {false};

      auto it = index.find(cChannelLogo::indexKey(channel.id));

      if (it != index.end())
      {
         work.name = it->second;
         byId = true;
      }
      else
      {
         auto i = byName.find(cChannelLogo::normalize(channel.name));

         if (i != byName.end() && !i->first.empty())
            work.name = i->second;
      }

      if (work.name.empty())
         continue;

      // ids are reused by other channels and the index follows later -> the name has to match.
      //   Only by name it's always doubtful, there are channels with the same name in other countries

      work.channel = &channel;
      work.match = byId && cChannelLogo::isMatching(channel.name, work.name);

      // never replace a logo selected by the user with a doubtful one

      const auto& stored = known[channel.id];
      auto sel = selected.find(channel.id);

      if (!work.match && sel != selected.end() && sel->second != work.name && !stored.empty())
         continue;

      for (const auto& variant : cChannelLogo::variants())
      {
         Job job;
         auto k = stored.find(variant);
         const bool same = k != stored.end() && k->second.name == work.name;

         job.variant = variant;
         job.format = same ? k->second.format : "svg";

         if (same)
            job.request.ifNoneMatch = k->second.etag;

         work.jobs.push_back(job);
      }

      works.push_back(work);
   }

   // load them, the ones not available as svg as png (or vice versa)

   for (int pass = 0; pass < 2; pass++)
   {
      requests.clear();

      for (auto& work : works)
      {
         for (auto& job : work.jobs)
         {
            if (pass)
            {
               if (job.request.code != 404)
                  continue;

               job.format = job.format == "svg" ? "png" : "svg";
               job.request = cLogoDownload::Request();
            }

            job.request.url = base + "/logos/" + work.name + "." + job.variant + "." + job.format;
            job.request.maxSize = maxSize;
            requests.push_back(&job.request);
         }
      }

      if (cLogoDownload::perform(requests, this) != success)
      {
         result = doShutDown() ? "Abgebrochen" : "Der Download der Logos ist fehlgeschlagen (siehe Log)";
         return fail;
      }
   }

   // store

   int found {0};
   int doubtful {0};
   int changed {0};
   int errors {0};

   for (const auto& work : works)
   {
      std::set<std::string> loaded;
      bool complete {true};

      cSystemNotification::check();

      for (const auto& job : work.jobs)
      {
         const auto& r = job.request;

         if (r.code == 404)
            continue;

         if (r.code != 200 && r.code != 304)
         {
            tell(eloWarning, "Warning: Loading logo '%s' failed, http code %ld", r.url.c_str(), r.code);
            complete = false;
            errors++;
            continue;
         }

         if (r.code == 200 && (cChannelLogo::formatOf(r.data.data(), r.data.size()) != job.format
                               || (job.format == "svg" && cChannelLogo::isActive(r.data.data(), r.data.size()))))
         {
            tell(eloWarning, "Warning: Ignoring logo '%s', unexpected content", r.url.c_str());
            continue;
         }

         channelLogoDb->clear();
         channelLogoDb->setValue("CHANNELID", work.channel->id.c_str());
         channelLogoDb->setValue("SOURCE", cChannelLogo::srcPicons);
         channelLogoDb->setValue("VARIANT", job.variant.c_str());

         bool exists = channelLogoDb->find();

         channelLogoDb->clearChanged();
         channelLogoDb->setValue("FORMAT", job.format.c_str());
         channelLogoDb->setValue("NAME", work.name.c_str());
         channelLogoDb->setValue("CHANNELNAME", work.channel->name.c_str());
         channelLogoDb->setValue("MATCHING", work.match ? 1 : 0);

         if (r.code == 200)
         {
            channelLogoDb->setValue("ETAG", r.etag.c_str());
            channelLogoDb->setValue("IMAGE", r.data.data(), r.data.size());
         }

         int status = !exists || channelLogoDb->getChanges() ? channelLogoDb->store() : success;

         channelLogoDb->reset();

         if (status != success)
         {
            result = "Fehler beim Speichern der Logos";
            return fail;
         }

         if (r.code == 200)
            changed++;

         loaded.insert(job.variant);
      }

      if (loaded.empty())
         continue;

      found++;

      if (!work.match)
         doubtful++;

      // variants which are no longer available

      for (const auto& s : known[work.channel->id])
      {
         if (complete && !loaded.count(s.first))
            channelLogoDb->deleteWhere("channelid = '%s' and source = '%s' and variant = '%s'",
                                       connection->escapeSqlString(work.channel->id.c_str()).c_str(), cChannelLogo::srcPicons,
                                       connection->escapeSqlString(s.first.c_str()).c_str());
      }
   }

   if (errors)
   {
      result = "Unvollständig geladen, " + std::to_string(errors) + " Fehler (siehe Log)";
      return fail;
   }

   // logos of channels which are no longer part of the list are kept, they are
   //   still used by old recordings and the done list

   result = std::to_string(found) + " von " + std::to_string(channels.size()) + " Kanälen mit Logo, "
      + std::to_string(doubtful) + " zu prüfen, " + std::to_string(changed) + " Bilder neu oder geändert";

   return success;
}
