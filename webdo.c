/*
 * webdo.c
 *
 * See the README file for copyright information and how to reach the author.
 *
 */

#include <dirent.h>

#include <algorithm>
#include <map>
#include <set>

#include "lib/imgtools.h"
#include "lib/curl.h"

#include "svdrpclient.h"

#include "httpd.h"

//***************************************************************************
// Collect Scraper Data
//***************************************************************************

int cEpgHttpd::collectScraperData(json_t* oScraperData, int movieId, int seriesId, int episodeId)
{
   tell(eloDebug, "collectScraperData for %d/%d/%d", movieId, seriesId, episodeId);

   if (movieId)
   {
      movieDb->clear();
      movieDb->setValue("MOVIEID", movieId);

      if (selectMovie->find())
      {
         json_t* oMovieData = json_object();

         addFieldToJson(oMovieData, movieDb, "MovieId");
         addFieldToJson(oMovieData, movieDb, "Title");
         addFieldToJson(oMovieData, movieDb, "OriginalTitle");
         addFieldToJson(oMovieData, movieDb, "Tagline");
         addFieldToJson(oMovieData, movieDb, "Overview");
         addFieldToJson(oMovieData, movieDb, "IsAdult");
         addFieldToJson(oMovieData, movieDb, "CollectionId");
         addFieldToJson(oMovieData, movieDb, "CollectionName");
         addFieldToJson(oMovieData, movieDb, "Budget");
         addFieldToJson(oMovieData, movieDb, "Revenue");
         addFieldToJson(oMovieData, movieDb, "Genres");
         addFieldToJson(oMovieData, movieDb, "Homepage");
         addFieldToJson(oMovieData, movieDb, "ReleaaseDate");
         addFieldToJson(oMovieData, movieDb, "Runtime");
         addFieldToJson(oMovieData, movieDb, "Popularity");
         addFieldToJson(oMovieData, movieDb, "VoteAverage");

         // movie actors and actors media

         json_t* oActorsData = json_object();

         movieActorsDb->clear();
         movieActorDb->clear();
         movieMediaDb->clear();
         movieActorsDb->setValue("MovieId", movieId);

         for (int f = selectMovieActors->find(); f; f = selectMovieActors->fetch())
         {
            json_t* oActorData = json_object();

            addFieldToJson(oActorData, movieActorDb, "ActorId");
            addFieldToJson(oActorData, movieActorDb, "ActorName");
            addFieldToJson(oActorData, movieActorsDb, "Role");
            addFieldToJson(oActorData, movieMediaDb, "MediaType");
            // addFieldToJson(oActorData, &imageSize, yes, "media_size");
            // addFieldToJson(oActorData, movieMediaDb, "MediaUrl");

            json_object_set_new(oActorsData, num2Str(movieactorActorId->getIntValue()).c_str(), oActorData);
         }

         selectMovieActors->freeResult();

         // movie media

         json_t* oMovieMedia = json_object();

         movieMediaDb->clear();
         movieMediaDb->setValue("MovieId", movieId);

         for (int f = selectMovieMedia->find(); f; f = selectMovieMedia->fetch())
            json_object_set_new(oMovieMedia, num2Str(moviemediaMediaType->getIntValue()).c_str(), json_integer(1));

         selectMovieMedia->freeResult();
         selectMovie->freeResult();

         // concaternate

         json_object_set_new(oMovieData, "media", oMovieMedia);
         json_object_set_new(oMovieData, "actors", oActorsData);
         json_object_set_new(oScraperData, "movie", oMovieData);

         return success;
      }
   }

   // series data from scraper

   if (seriesId)
   {
      seriesDb->clear();
      seriesDb->setValue("SeriesId", seriesId);

      if (selectSerie->find())
      {
         json_t* oSeriesData = json_object();

         addFieldToJson(oSeriesData, seriesDb, "SeriesId");
         addFieldToJson(oSeriesData, seriesDb, "SeriesName");
         addFieldToJson(oSeriesData, seriesDb, "SeriesOverview");
         addFieldToJson(oSeriesData, seriesDb, "SeriesFirstAired");
         addFieldToJson(oSeriesData, seriesDb, "SeriesNetwork");
         addFieldToJson(oSeriesData, seriesDb, "SeriesGenre");
         addFieldToJson(oSeriesData, seriesDb, "SeriesRating");
         addFieldToJson(oSeriesData, seriesDb, "SeriesStatus");

         // series episode

         seriesEpisodeDb->clear();
         seriesEpisodeDb->setValue("EpisodeId", episodeId);

         if (selectSeriesEpisode->find())
         {
            json_t* oSeriesEpisodeData = json_object();

            addFieldToJson(oSeriesEpisodeData, seriesEpisodeDb, "EpisodeName");
            addFieldToJson(oSeriesEpisodeData, seriesEpisodeDb, "EpisodeId");
            addFieldToJson(oSeriesEpisodeData, seriesEpisodeDb, "EpisodeNumber" );
            addFieldToJson(oSeriesEpisodeData, seriesEpisodeDb, "SeasonNumber");
            addFieldToJson(oSeriesEpisodeData, seriesEpisodeDb, "EpisodeOverview");
            addFieldToJson(oSeriesEpisodeData, seriesEpisodeDb, "EpisodeFirstAired");
            addFieldToJson(oSeriesEpisodeData, seriesEpisodeDb, "EpisodeGuestStars");
            addFieldToJson(oSeriesEpisodeData, seriesEpisodeDb, "EpisodeRating");

            // series/epidode media

            seriesMediaDb->clear();
            seriesMediaDb->setValue("SeriesId", seriesId);
            seriesMediaDb->setValue("SeasonNumber", seriesepisodeSeasonNumber->getIntValue());
            seriesMediaDb->setValue("EpisodeId", seriesepisodeEpisodeId->getIntValue());

            json_t* oSeriesMedias = json_object();
            json_t* oSeriesActors = json_object();

            for (int f = selectSeriesMedia->find(); f; f = selectSeriesMedia->fetch())
            {
               json_object_set_new(oSeriesMedias, num2Str(seriesmediaMediaType->getIntValue()).c_str(), json_integer(1));

               if (seriesmediaActorId->getIntValue())
               {
                  json_t* oSeriesActorData = json_object();

                  addFieldToJson(oSeriesActorData, seriesActorsDb, "ActorName");
                  addFieldToJson(oSeriesActorData, seriesActorsDb, "ActorRole");
                  addFieldToJson(oSeriesActorData, seriesActorsDb, "SortOrder");
                  json_object_set_new(oSeriesActors, num2Str(seriesmediaActorId->getIntValue()).c_str(), oSeriesActorData);
               }
            }

            // concaternate

            json_object_set_new(oSeriesData, "actors", oSeriesActors);
            json_object_set_new(oSeriesData, "media", oSeriesMedias);
            json_object_set_new(oSeriesData, "episode", oSeriesEpisodeData);

            selectSeriesMedia->freeResult();
            selectSeriesEpisode->freeResult();
         }
         else
         {
            tell(eloWarning, "Series episode id %d not found!", episodeId);
            json_t* oSeriesMedias = json_object();
            json_t* oSeriesActors = json_object();

            seriesMediaDb->clear();
            seriesMediaDb->setValue("SeriesId", seriesId);
            seriesMediaDb->setValue("SeasonNumber", 0);
            seriesMediaDb->setValue("EpisodeId", 0);

            for (int f = selectSeriesMedia->find(); f; f = selectSeriesMedia->fetch())
            {
               json_object_set_new(oSeriesMedias, num2Str(seriesmediaMediaType->getIntValue()).c_str(), json_integer(1));

               if (seriesmediaActorId->getIntValue())
               {
                  json_t* oSeriesActorData = json_object();

                  addFieldToJson(oSeriesActorData, seriesActorsDb, "ActorName");
                  addFieldToJson(oSeriesActorData, seriesActorsDb, "ActorRole");
                  addFieldToJson(oSeriesActorData, seriesActorsDb, "SortOrder");
                  json_object_set_new(oSeriesActors, num2Str(seriesmediaActorId->getIntValue()).c_str(), oSeriesActorData);
               }
            }

            json_object_set_new(oSeriesData, "actors", oSeriesActors);
            json_object_set_new(oSeriesData, "media", oSeriesMedias);

            selectSeriesMedia->freeResult();
         }

         selectSerie->freeResult();

         json_object_set_new(oScraperData, "serie", oSeriesData);
      }

      return success;
   }

   return fail;
}

//***************************************************************************
// Do Update Searchtimer
//***************************************************************************

int cEpgHttpd::doUpdateSearchtimer(MHD_Connection* tcp, json_t* obj)
{
   triggerEpgd();

   return buildResponse(obj, MHD_HTTP_OK, "done");
}

//***************************************************************************
// Do Update EPG
//  -> start the EPG update of the epgd (download, merge, ...) now, as on 'UpdateTime'
//***************************************************************************

int cEpgHttpd::doUpdateEpg(MHD_Connection* tcp, json_t* obj)
{
   if (triggerEpgd(SIGHUP) != success)
      return buildResponse(obj, MHD_HTTP_INTERNAL_SERVER_ERROR, "Triggering the epgd failed, see syslog");

   return buildResponse(obj, MHD_HTTP_OK, "done");
}

//***************************************************************************
// Do Update Recording Table
//***************************************************************************

int cEpgHttpd::doUpdateRecordingTable(MHD_Connection* tcp, json_t* obj)
{
   triggerVdrs("UPDR");                // trigger all vdrs re-read of the recordings directory
   triggerVdrs("UPDREC", "epg2vdr");   // trigger epg2vdr tu update their data

   return buildResponse(obj, MHD_HTTP_OK, "done");
}

//***************************************************************************
// Do Wakeup VDR
//***************************************************************************

int cEpgHttpd::doWakeupVdr(MHD_Connection* tcp, json_t* obj)
{
   const char* uuid = getStrParameter(tcp, "uuid");
   std::vector<HostProbe> probe(1);
   std::string result;

   if (isEmpty(uuid))
      return buildResponse(obj, MHD_HTTP_BAD_REQUEST, "Missing uuid");

   vdrDb->clear();
   vdrDb->setValue("UUID", uuid);

   if (!vdrDb->find())
   {
      vdrDb->reset();
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "VDR '%s' not found", uuid);
   }

   probe[0].ip = vdrDb->getStrValue("IP");
   probe[0].port = vdrDb->getIntValue("SVDRP");
   vdrDb->reset();

   // host running -> start the VDR by the start script, host off -> wake on lan

   if (probe[0].port > 0 && !probe[0].ip.empty())
      probeHosts(probe);

   if (strcmp(probe[0].state, "vdr") == 0)
      return buildResponse(obj, MHD_HTTP_OK, "VDR läuft bereits");

   if (strcmp(probe[0].state, "up") == 0)
   {
      int status = startVdr(uuid, result);
      return buildResponse(obj, status == success ? MHD_HTTP_OK : MHD_HTTP_INTERNAL_SERVER_ERROR, "%s", result.c_str());
   }

   if (wakeupVdr(uuid) != success)
      return buildResponse(obj, MHD_HTTP_INTERNAL_SERVER_ERROR, "wakeup failed");

   return buildResponse(obj, MHD_HTTP_OK, "WOL gesendet");
}

//***************************************************************************
// Do Rename Recording
//***************************************************************************

int cEpgHttpd::doRenameRecording(MHD_Connection* tcp, json_t* obj)
{
   int status {success};
   int alive {no};
   std::string ip;
   int port {0};
   std::string videoBasePath;
   char* opt {};
   char result[512+TB] {};

   const char* md5path = getStrParameter(tcp, "md5path");
   time_t starttime = getIntParameter(tcp, "starttime");
   const char* owner = getStrParameter(tcp, "owner", "");
   const char* newName = getStrParameter(tcp, "name");

   if (isEmpty(md5path) || !starttime || isEmpty(newName))
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Missing recording reference in request");

   recordingListDb->clear();
   recordingListDb->setValue("MD5PATH", md5path);
   recordingListDb->setValue("STARTTIME", starttime);
   recordingListDb->setValue("OWNER", owner);

   if (!recordingListDb->find())
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Recording '%s' not found", md5path);

   alive = vdrOfRecording(recordingListDb->getStrValue("VDRUUID"), isEmpty(recordingListDb->getStrValue("OWNER")),
                          ip, port, videoBasePath);

   recordingListDb->reset();

   if (!alive || ip.empty() || !port)
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Can't rename recording, VDR is not alive");

   asprintf(&opt, "%s/%s %s", videoBasePath.c_str(), recordingListDb->getStrValue("PATH"), newName);
   status = triggerVdr(ip.c_str(), port, "RENREC", "epg2vdr", opt, result);
   free(opt);

   if (status != success)
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "%s", result);

   return buildResponse(obj, MHD_HTTP_OK, "done");
}

//***************************************************************************
// Do Delete Recording
//***************************************************************************

int cEpgHttpd::doDeleteRecording(MHD_Connection* tcp, json_t* obj)
{
   int status {success};
   int alive {no};
   std::string ip;
   int port {0};
   char* name {};
   char result[512+TB] {};
   std::string videoBasePath;

   const char* md5path = getStrParameter(tcp, "md5path");
   time_t starttime = getIntParameter(tcp, "starttime");
   const char* owner = getStrParameter(tcp, "owner", "");

   if (isEmpty(md5path) || !starttime)
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Missing recording reference in request");

   recordingListDb->clear();
   recordingListDb->setValue("MD5PATH", md5path);
   recordingListDb->setValue("STARTTIME", starttime);
   recordingListDb->setValue("OWNER", owner);

   if (!recordingListDb->find())
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Recording '%s' not found", md5path);

   alive = vdrOfRecording(recordingListDb->getStrValue("VDRUUID"), isEmpty(recordingListDb->getStrValue("OWNER")),
                          ip, port, videoBasePath);

   recordingListDb->reset();

   if (!alive || ip.empty() || !port)
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Can't delete recording, VDR is not alive");

   asprintf(&name, "%s/%s", videoBasePath.c_str(), recordingListDb->getStrValue("PATH"));
   status = triggerVdr(ip.c_str(), port, "DELREC", "epg2vdr", name, result);
   free(name);

   if (status != success)
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "%s", result);

   return buildResponse(obj, MHD_HTTP_OK, "done");
}

//***************************************************************************
// Do Replay Recording
//***************************************************************************

int cEpgHttpd::doReplayRecording(MHD_Connection* tcp, json_t* obj)
{
   int status;
   int alive {no};
   const char* ip {};
   int port {0};
   char* opt {};
   const char* name {};
   char result[512+TB] {};
   const char* videoBasePath {};

   const char* md5path = getStrParameter(tcp, "md5path");
   const char* owner = getStrParameter(tcp, "owner", "");
   time_t starttime = getIntParameter(tcp, "starttime");
   const char* vUuid = getStrParameter(tcp, "vdruuid");
   const char* position = getStrParameter(tcp, "position", "");

   if (isEmpty(md5path) || isEmpty(vUuid) || !starttime)
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Missing recording or vdr reference in request");

   if (strcasecmp(owner, "undefined") == 0)
      owner = "";

   recordingListDb->clear();
   recordingListDb->setValue("MD5PATH", md5path);
   recordingListDb->setValue("STARTTIME", starttime);
   recordingListDb->setValue("OWNER", owner);

   if (!recordingListDb->find())
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Recording '%s/%s/%ld' not found", md5path, owner, starttime);

   alive = ipOfVdr(vUuid, ip, port);
   name = recordingListDb->getStrValue("PATH");

   recordingListDb->reset();

   vdrDb->clear();
   vdrDb->setValue("Uuid", vUuid);
   vdrDb->reset();

   if (vdrDb->find())
      videoBasePath = vdrDb->getStrValue("VIDEODIR");

   vdrDb->reset();

   if (!alive || isEmpty(ip) || !port)
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Can't replay recording, VDR is not alive");

   asprintf(&opt, "%s/%s %s", videoBasePath, name, position);
   status = triggerVdr(ip, port, "PLAYREC", "epg2vdr", opt, result);
   free(opt);

   if (status != success)
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "%s", result);

   return buildResponse(obj, MHD_HTTP_OK, "done");
}

//***************************************************************************
// Do Stop Key
//***************************************************************************

int cEpgHttpd::doHitKey(MHD_Connection* tcp, json_t* obj)
{
   const char* ip {};
   int port {0};
   char result[512+TB] {};

   const char* vUuid = getStrParameter(tcp, "vdruuid");
   const char* key = getStrParameter(tcp, "key");

   if (isEmpty(vUuid) || isEmpty(key))
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Missing at least the vdr reference or the key code");

   bool alive = ipOfVdr(vUuid, ip, port);

   if (!alive || isEmpty(ip) || !port)
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Can't send key code, VDR is not alive");

   if (triggerVdr(ip, port, "HITK", 0, key, result) != success)
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "%s", result);

   return buildResponse(obj, MHD_HTTP_OK, "done");
}

//***************************************************************************
// Do Log
//***************************************************************************

int cEpgHttpd::doLog(MHD_Connection* tcp, json_t* obj)
{
   int level = getIntParameter(tcp, "loglevel", 1);
   const char* msg = getStrParameter(tcp, "message", "");
   char* buffer = (char*)malloc(strlen(msg)+TB);

   urlUnescape(buffer, msg);

   if (!isEmpty(buffer))
      tell(eloInfo, "webif: (%d) %s", level, buffer);

   free(buffer);

   return buildResponse(obj, MHD_HTTP_OK, "done");
}

//***************************************************************************
// Do Debug
//***************************************************************************

int cEpgHttpd::doDebug(MHD_Connection* tcp, json_t* obj)
{
   // 'GET' parameters

   EpgdConfig.eloquence = (Eloquence)getIntParameter(tcp, "eloquence", EpgdConfig.eloquence);

   tell(eloInfo, "Set eloquence to (%d)", EpgdConfig.eloquence);

   return buildResponse(obj, MHD_HTTP_OK, "done");
}

//***************************************************************************
// Do Channel Switch
//***************************************************************************

int cEpgHttpd::doChannelSwitch(MHD_Connection* tcp, json_t* obj)
{
   // where channel can <number> | <name> | <id>

   const char* channelPar = getStrParameter(tcp, "channel", "");
   const char* uuidPar = getStrParameter(tcp, "uuid");
   int statusCode = MHD_HTTP_INTERNAL_SERVER_ERROR;
   char* messageTxt {};

   tell(eloInfo, "Switching vdr '%s' to channel '%s'", uuidPar, channelPar);

   vdrDb->clear();
   vdrDb->setValue("Uuid", uuidPar);

   if (vdrDb->find())
   {
      if (strcasecmp(vdrState->getStrValue(), "attached") == 0)
      {
         const char* ip = vdrIp->getStrValue();
         unsigned int port = vdrSvdrp->getIntValue();

         if (!port)
            port = 6419;

         cSvdrpClient cl(ip, port);

         // open tcp connection

         if (cl.open() == success)
         {
            char* command = 0;
            cList<cLine> result;

            asprintf(&command, "CHAN %s", channelPar);

            if (!cl.send(command))
            {
               asprintf(&messageTxt, "Error: Send '%s' failed!", command);
            }
            else
            {
               int status = cl.receive(&result);

               if (result.First() && result.First()->Text())
                  asprintf(&messageTxt, "Send '%s' succeeded; Got %d '%s'", command, status, result.First()->Text());
               else
                  asprintf(&messageTxt, "Send '%s' succeeded but missing response from vdr", command);

               statusCode = MHD_HTTP_OK;
            }

            free(command);
            cl.close(no);
         }
         else
         {
            asprintf(&messageTxt, "Error: Can't switch channel, vdr '%s' svdrp connect failed!", uuidPar);
         }
      }
      else
      {
         asprintf(&messageTxt, "Info: Can't switch channel, vdr '%s' not running!", uuidPar);
      }
   }
   else
   {
      asprintf(&messageTxt, "Info: Can't switch channel, vdr '%s' not known!", uuidPar);
   }

   tell(eloInfo, "%s", messageTxt);

   vdrDb->reset();

   buildResponse(obj, statusCode, "%s", messageTxt);
   free(messageTxt);

   return statusCode;
}

//***************************************************************************
// Logo Dir
//  - parameter 'logoPath' or, if empty, 'channellogos' below the web files
//***************************************************************************

std::string cEpgHttpd::getLogoDir()
{
   char logoPath[sizeMaxParameterValue+TB] {};

   getParameter("epgd", "logoPath", logoPath, sizeof(logoPath));

   if (isEmpty(logoPath))
      return std::string(EpgdConfig.httpPath) + "/channellogos";

   std::string dir = logoPath;

   while (dir.length() > 1 && dir.back() == '/')
      dir.pop_back();

   return dir;
}

//***************************************************************************
// Get Channel Name
//  - by the channelmap, for channels without EPG source by the central channel list
//***************************************************************************

std::string cEpgHttpd::getChannelName(const char* id)
{
   std::string name;

   mapDb->clear();
   mapDb->setValue("CHANNELID", id);

   if (selectMapById->find())
      name = notNull(mapChannelName->getStrValue(), "");

   selectMapById->freeResult();

   if (name.empty())
   {
      channelListDb->clear();
      channelListDb->setValue("CHANNELID", id);

      if (selectListById->find())
         name = notNull(channelListDb->getStrValue("NAME"), "");

      selectListById->freeResult();
   }

   return name;
}

//***************************************************************************
// Find Logo
//  - file of the channel logo, with the suffix 'svg' fallback to png, empty if there is none
//***************************************************************************

std::string cEpgHttpd::findLogo(const char* id, const std::string& name)
{
   long int logoUpper {0};
   long int logoById {0};
   char logoSuffix[sizeMaxParameterValue+TB] {};

   if (name.empty())
      return "";

   getParameter("epgd", "logoUpperCase", logoUpper);
   getParameter("epgd", "logoById", logoById);
   getParameter("epgd", "logoSuffix", logoSuffix, sizeof(logoSuffix));

   char* key = strdup(logoById ? id : name.c_str());
   toCase(logoUpper ? cUpper : cLower, key);

   std::string base = getLogoDir() + "/" + key + ".";
   free(key);

   if (fileExists((base + logoSuffix).c_str()))
      return base + logoSuffix;

   if (strcmp(logoSuffix, "svg") == 0 && fileExists((base + "png").c_str()))
      return base + "png";

   return "";
}

//***************************************************************************
// Do Missing Logos
//  - ids of all channels (channelmap and central channel list) without a logo
//***************************************************************************

int cEpgHttpd::doMissingLogos(MHD_Connection* tcp, json_t* obj)
{
   std::map<std::string,std::string> names;             // the name of the channelmap first, see getChannelName()
   json_t* oChannels = json_array();

   mapDb->clear();

   for (int f = selectAllMap->find(); f; f = selectAllMap->fetch())
   {
      std::string& name = names[notNull(mapChannelId->getStrValue(), "")];

      if (name.empty())
         name = notNull(mapDb->getStrValue("CHANNELNAME"), "");
   }

   selectAllMap->freeResult();
   channelListDb->clear();

   for (int f = selectChannelList->find(); f; f = selectChannelList->fetch())
   {
      if (!channelListDb->hasCharValue("TYPE", 'C'))
         continue;

      std::string& name = names[notNull(channelListDb->getStrValue("CHANNELID"), "")];

      if (name.empty())
         name = notNull(channelListDb->getStrValue("NAME"), "");
   }

   selectChannelList->freeResult();

   const bool central = centralLogos();

   for (const auto& [id, name] : names)
   {
      cChannelLogo::Logo logo;
      time_t modTime {0};

      if (!(central && findCentralLogo(id.c_str(), logo, modTime)) && findLogo(id.c_str(), name).empty())
         json_array_append_new(oChannels, json_string(id.c_str()));
   }

   json_object_set_new(obj, "channels", oChannels);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Channel Logo
//***************************************************************************

int cEpgHttpd::doChannelLogo(MHD_Connection* tcp, json_t* obj, MemoryStruct* data)
{
   // 'GET' parameters

   const char* id = getStrParameter(tcp, "id");
   int maxW = getIntParameter(tcp, "maxW", 100);
   int maxH = getIntParameter(tcp, "maxH", 80);

   if (isEmpty(id))
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Missing channel id in request");

   // one of the central logos, for the selection

   const char* source = getStrParameter(tcp, "source", "");

   if (!isEmpty(source))
   {
      if (centralLogoImage(id, source, getStrParameter(tcp, "variant", cChannelLogo::defaultVariant), data) != success)
         return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Logo for '%s' not found", id);

      data->modTime = time(0);

      return MHD_HTTP_OK;
   }

   long int logoStamp {0};
   getParameter("epgd", "channelLogoStamp", logoStamp);

   if (centralLogos())
   {
      cChannelLogo::Logo logo;
      time_t modTime {0};

      if (findCentralLogo(id, logo, modTime))
      {
         data->modTime = std::max(modTime, (time_t)logoStamp);

         if (data->expireAt && data->modTime <= data->expireAt)
            return MHD_HTTP_OK;                                       // not modified

         if (centralLogoImage(id, logo.source.c_str(), logo.variant.c_str(), data) == success)
            return MHD_HTTP_OK;
      }
   }

   std::string name = getChannelName(id);

   if (!name.empty())
   {
      std::string file = findLogo(id, name);
      const char* path = file.c_str();
      Imlib_Image image;
      Imlib_Load_Error err;

      if (file.empty())
      {
         tell(eloDetail, "Logo for '%s' (%s) not found", id, name.c_str());
         return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Logo for '%s' not found", id);
      }

      data->modTime = std::max(fileModTime(path), (time_t)logoStamp);

      tell(eloDetail, "file: %s; expire: %s", l2pTime(data->modTime).c_str(), l2pTime(data->expireAt).c_str());

      if (!data->expireAt || data->modTime > data->expireAt)
      {
         // svg and png are delivered as they are (scaled by the browser),
         //  converting png to jpeg would lose the transparency

         if (strcasecmp(suffixOf(path), "svg") == 0 || strcasecmp(suffixOf(path), "png") == 0)
         {
            if (loadFromFile(path, data) == success)
               sprintf(data->name, "%.*s", (int)sizeof(data->name)-1, path);
         }
         else
         {
            image = imlib_load_image_with_error_return(path, &err);

            if (image)
            {
               scaleImageToJpegBuffer(image, data, maxW, maxH);
               sprintf(data->contentType, "image/jpg");

               imlib_context_set_image(image);
               imlib_free_image();
            }
            else
               tell(eloDetail, "The image '%s' could not be loaded, error was '%s' (%d)",
                    path, strImlibError(err), err);
         }
      }
   }
   else
      tell(eloInfo, "Info: Channelname for '%s' unknown", id);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Channel Logo Info
//  - how the logo of a channel is looked up (same rules as doChannelLogo)
//***************************************************************************

int cEpgHttpd::doChannelLogoInfo(MHD_Connection* tcp, json_t* obj)
{
   long int logoUpper {0};
   long int logoById {0};
   char logoSuffix[sizeMaxParameterValue+TB] {};
   const char* id = getStrParameter(tcp, "id");

   if (isEmpty(id))
      return buildResponse(obj, MHD_HTTP_BAD_REQUEST, "Missing channel id in request");

   getParameter("epgd", "logoUpperCase", logoUpper);
   getParameter("epgd", "logoById", logoById);
   getParameter("epgd", "logoSuffix", logoSuffix, sizeof(logoSuffix));

   std::string name = getChannelName(id);
   std::string dir = getLogoDir();
   char real[PATH_MAX+TB] {};

   json_object_set_new(obj, "channelid", json_string(id));
   json_object_set_new(obj, "name", json_string(name.c_str()));
   json_object_set_new(obj, "byId", json_boolean(logoById));
   json_object_set_new(obj, "upperCase", json_boolean(logoUpper));
   json_object_set_new(obj, "suffix", json_string(logoSuffix));
   json_object_set_new(obj, "dir", json_string(dir.c_str()));

   if (realpath(dir.c_str(), real))
      json_object_set_new(obj, "dirTarget", json_string(real));

   if (centralLogos())
   {
      cChannelLogo::Logo logo;
      time_t modTime {0};

      if (findCentralLogo(id, logo, modTime))
      {
         json_t* oCentral = json_object();

         json_object_set_new(oCentral, "source", json_string(logo.source.c_str()));
         json_object_set_new(oCentral, "variant", json_string(logo.variant.c_str()));
         json_object_set_new(oCentral, "name", json_string(logo.name.c_str()));
         json_object_set_new(oCentral, "format", json_string(logo.format.c_str()));
         json_object_set_new(oCentral, "modtime", json_integer(logo.updsp));
         json_object_set_new(obj, "central", oCentral);
      }
   }

   if (!logoById && name.empty())
      return MHD_HTTP_OK;               // no name -> no logo

   char* key = strdup(logoById ? id : name.c_str());
   toCase(logoUpper ? cUpper : cLower, key);
   json_object_set_new(obj, "key", json_string(key));

   // the same candidates as doChannelLogo

   json_t* oTried = json_array();
   std::vector<std::string> suffixes { logoSuffix };

   if (strcmp(logoSuffix, "svg") == 0)
      suffixes.push_back("png");

   for (const auto& sfx : suffixes)
   {
      std::string path = dir + "/" + key + "." + sfx;
      int exists = fileExists(path.c_str());
      json_t* oPath = json_object();

      json_object_set_new(oPath, "path", json_string(path.c_str()));
      json_object_set_new(oPath, "exists", json_boolean(exists));
      json_array_append_new(oTried, oPath);

      if (exists && !json_object_get(obj, "file"))
      {
         struct stat sb;

         json_object_set_new(obj, "file", json_string(path.c_str()));

         if (realpath(path.c_str(), real))
            json_object_set_new(obj, "realpath", json_string(real));

         if (stat(path.c_str(), &sb) == 0)
         {
            json_object_set_new(obj, "size", json_integer(sb.st_size));
            json_object_set_new(obj, "modtime", json_integer(sb.st_mtime));
         }
      }
   }

   json_object_set_new(obj, "tried", oTried);
   free(key);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do EPG Image
//***************************************************************************

int cEpgHttpd::doImage(MHD_Connection* tcp, json_t* obj, MemoryStruct* data)
{
   int useId = getIntParameter(tcp, "id");
   int maxW = getIntParameter(tcp, "maxW");
   int maxH = getIntParameter(tcp, "maxH");
   int lfn = getIntParameter(tcp, "no");
   const char* imgKey = getStrParameter(tcp, "imgid", 0);

   data->clear();

   tell(eloDetail, "doImage '%s'", imgKey);

   if (!useId && isEmpty(imgKey))
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Missing event id in request");

   if (imgKey)
      tell(eloDetail, "lookup image for recording (%s/%d)", imgKey, lfn);
   else
      tell(eloDetail, "lookup image for event (%d/%d)", useId, lfn);

   int status {success};

   if (!imgKey)
      status = doEpgImage(data, useId, lfn);
   else
      status = doRecImage(data, imgKey, lfn);

   if (status == success)
   {
      sprintf(data->contentType, "image/jpg");

      if (scaleJpegBuffer(data, maxW, maxH) != success)
         data->clear();
   }

   return MHD_HTTP_OK;
}

int cEpgHttpd::doEpgImage(MemoryStruct* data, int useId, int lfn)
{
   useeventsDb->clear();
   useeventsDb->setValue("USEID", useId);

   if (selectEvent->find())
   {
      tEventId id = imageid.getBigintValue();

      tell(eloDetail, "found event for useid %d -> eventid is %llu", useId, id);

      imageRefDb->clear();
      imageRefDb->setBigintValue("EventId", id);
      imageRefDb->setValue("Lfn", no);

      if (imageRefDb->find())
      {
         const char* imageName = imagerefImgName->getStrValue();

         imageDb->clear();
         imageDb->setValue("ImgName", imageName);

         if (imageDb->find() && !imageImage->isNull())
         {
            data->modTime = imageUpdSp->getIntValue();

            tell(eloDetail, "file: %s; expire: %s", l2pTime(data->modTime).c_str(), l2pTime(data->expireAt).c_str());

            if (!data->expireAt || data->modTime > data->expireAt)
            {
               data->size = imageImage->getStrValueSize();
               data->memory = (char*)malloc(data->size);
               memcpy(data->memory, imageImage->getStrValue(), data->size);
               tell(eloDetail, "found image with %ld bytes", data->size);
            }
         }

         imageDb->reset();
      }

      imageRefDb->reset();
   }

   selectEvent->freeResult();

   return success;
}

int cEpgHttpd::doRecImage(MemoryStruct* data, const char* imgKey, int lfn)
{
   recordingImageDb->clear();
   recordingImageDb->setValue("IMGID", imgKey);
   recordingImageDb->setValue("LFN", lfn);

   if (recordingImageDb->find())
   {
      if (recordingImageDb->find() && !recordingImageDb->getValue("IMAGE")->isNull())
      {
         data->modTime = recordingImageDb->getIntValue("UPDSP");

         tell(eloDetail, "file: %s; expire: %s", l2pTime(data->modTime).c_str(), l2pTime(data->expireAt).c_str());

         if (!data->expireAt || data->modTime > data->expireAt)
         {
            data->size = recordingImageDb->getValue("IMAGE")->getStrValueSize();
            data->memory = (char*)malloc(data->size);
            memcpy(data->memory, recordingImageDb->getValue("IMAGE")->getStrValue(), data->size);
            tell(eloDetail, "Found recording image '%s/%d' with %ld bytes", imgKey, lfn, data->size);
         }
      }

      recordingImageDb->reset();
   }

   return success;
}

//***************************************************************************
// Do Movie Media (images)
//***************************************************************************

int cEpgHttpd::doMovieMedia(MHD_Connection* tcp, json_t* obj, MemoryStruct* data)
{
   // 'GET' parameters

   int movieId = getIntParameter(tcp, "movie_id", na);
   int actorId = getIntParameter(tcp, "actor_id", na);
   int mediaType = getIntParameter(tcp, "media_type", na);
   int maxW = getIntParameter(tcp, "maxW");
   int maxH = getIntParameter(tcp, "maxH");

   data->clear();

   if (actorId)
      movieId = 0;

   if (movieId == na || actorId == na || mediaType == na)
      return buildResponse(obj, MHD_HTTP_BAD_REQUEST, "Missing madatory request parameter");

   tell(eloDetail, "lookup movie media for (%d/%d/%d)", movieId, actorId, mediaType);

   movieMediaDb->clear();
   movieMediaDb->setValue("MovieId", movieId);
   movieMediaDb->setValue("ActorId", actorId);
   movieMediaDb->setValue("MediaType", mediaType);

   if (movieMediaDb->find() && !moviemediaMediaContent->isNull())
   {
      tell(eloDetail, "found movie media for %d/%d/%d", movieId, actorId, mediaType);

      // fake modTime until movieMediaDb table dont support updsp !!

      // data->modTime = movieMediaDb->getIntValue("UpdSp");

      data->modTime = data->expireAt ? data->expireAt : time(0);  // fake!!

      tell(eloDetail, "Media: modified at: %s; expire at: %s", l2pTime(data->modTime).c_str(), l2pTime(data->expireAt).c_str());

      if (!data->expireAt || data->modTime > data->expireAt)
      {
         data->size = moviemediaMediaContent->getStrValueSize();

         tell(eloDetail, "found media with %ld bytes", data->size);

         data->memory = (char*)malloc(data->size);
         memcpy(data->memory, moviemediaMediaContent->getStrValue(), data->size);

         if (scaleJpegBuffer(data, maxW, maxH) != success)
            data->clear();
         else
            sprintf(data->contentType, "image/jpg");
      }
   }

   movieMediaDb->reset();

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Series Media (images)
//***************************************************************************

int cEpgHttpd::doSeriesMedia(MHD_Connection* tcp, json_t* obj, MemoryStruct* data)
{
   // 'GET' parameters

   int seriesId = getIntParameter(tcp, "series_id", na);
   int seasonNumber = getIntParameter(tcp, "season_number", na);
   int episodeId = getIntParameter(tcp, "episode_id", na);
   int actorId = getIntParameter(tcp, "actor_id", 0);
   int lfn = getIntParameter(tcp, "lfn", 0);
   int mediaType = getIntParameter(tcp, "media_type", na);
   int maxW = getIntParameter(tcp, "maxW");
   int maxH = getIntParameter(tcp, "maxH");

   data->clear();

   if (seriesId == na || seasonNumber == na || episodeId == na || mediaType == na)
      return buildResponse(obj, MHD_HTTP_BAD_REQUEST, "Missing madatory request parameter");

   tell(eloDetail, "lookup series media for (%d/%d/%d/%d/%d/%d)", seriesId, seasonNumber, episodeId, actorId, mediaType, lfn);

   seriesMediaDb->clear();
   seriesMediaDb->setValue("SERIESID", seriesId);
   seriesMediaDb->setValue("SEASONNUMBER", seasonNumber);
   seriesMediaDb->setValue("EPISODEID", episodeId);
   seriesMediaDb->setValue("ACTORID", actorId);
   seriesMediaDb->setValue("MEDIATYPE", mediaType);
   seriesMediaDb->setValue("LFN", lfn);

   if (seriesMediaDb->find() && !seriesmediaMediaContent->isNull())
   {
      data->modTime = seriesMediaDb->getIntValue("UPDSP");

      tell(eloDetail, "Found series media for (%d/%d/%d/%d/%d)", seriesId, seasonNumber, episodeId, actorId, mediaType);
      tell(eloDetail, "Media: modified at: %s; expire at: %s", l2pTime(data->modTime).c_str(), l2pTime(data->expireAt).c_str());

      if (!data->expireAt || data->modTime > data->expireAt)
      {
         data->size = seriesmediaMediaContent->getStrValueSize();

         tell(eloDetail, "found media with %ld bytes", data->size);

         data->memory = (char*)malloc(data->size);
         memcpy(data->memory, seriesmediaMediaContent->getStrValue(), data->size);

         if (scaleJpegBuffer(data, maxW, maxH) != success)
            data->clear();
         else
            sprintf(data->contentType, "image/jpg");
      }
   }

   seriesMediaDb->reset();

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Channels
//***************************************************************************

int cEpgHttpd::doChannels(MHD_Connection* tcp, json_t* obj)
{
   json_t* oChannel = json_array();
   json_t* oChanData {};
   json_t* oSources {};
   std::string last;

   mapDb->clear();

   for (int found = selectAllMap->find(); found; found = selectAllMap->fetch())
   {
      const char* id = mapChannelId->getStrValue();

      if (last != id)
      {
         // push last object - if one

         if (oChanData)
            json_array_append_new(oChannel, oChanData);

         oChanData = json_object();
         oSources = json_object();
         json_object_set_new(oChanData, "sources", oSources);

         addFieldToJson(oChanData, mapDb, "CHANNELID", yes);
         addFieldToJson(oChanData, mapDb, "CHANNELNAME", yes, "name");
         addFieldToJson(oChanData, mapDb, "CHANNELGROUP", yes, "group");
         addFieldToJson(oChanData, mapDb, "ORDER");
         addFieldToJson(oChanData, mapDb, "VISIBLE");

         last = id;
      }

      // the first row of a channel may be nameless (e.g. a newly added source)

      if (isEmpty(json_string_value(json_object_get(oChanData, "name"))) && !isEmpty(mapDb->getStrValue("CHANNELNAME")))
         json_object_set_new(oChanData, "name", json_string(mapDb->getStrValue("CHANNELNAME")));

      if (isEmpty(json_string_value(json_object_get(oChanData, "group"))) && !isEmpty(mapDb->getStrValue("CHANNELGROUP")))
         json_object_set_new(oChanData, "group", json_string(mapDb->getStrValue("CHANNELGROUP")));

      // VPS is the default for new timers if enabled for at least one source

      if (mapDb->getIntValue("VPS"))
         json_object_set_new(oChanData, "vps", json_true());

      json_t* oSource = json_object();

      addFieldToJson(oSource, mapDb, "ExternalId");
      addFieldToJson(oSource, mapDb, "Merge");

      json_object_set_new(oSources, mapSource->getStrValue(), oSource);
   }

   if (oChanData && last.length())
      json_array_append_new(oChannel, oChanData);

   selectAllMap->freeResult();

   json_object_set_new(obj, "channels", oChannel);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Genres
//***************************************************************************

int cEpgHttpd::doGenres(MHD_Connection* tcp, json_t* obj)
{
   json_t* oGenres = json_array();

   useeventsDb->clear();

   for (int found = selectGenres->find(); found; found = selectGenres->fetch())
      if (!isEmpty(eventsGenre->getStrValue()))
          json_array_append_new(oGenres, json_string(eventsGenre->getStrValue()));

   selectGenres->freeResult();

   json_object_set_new(obj, "genres", oGenres);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Categories
//***************************************************************************

int cEpgHttpd::doCategories(MHD_Connection* tcp, json_t* obj)
{
   json_t* oCategories = json_array();

   useeventsDb->clear();

   for (int found = selectCategories->find(); found; found = selectCategories->fetch())
      if (!isEmpty(eventsCategory->getStrValue()))
         json_array_append_new(oCategories, json_string(eventsCategory->getStrValue()));

   selectCategories->freeResult();

   json_object_set_new(obj, "categories", oCategories);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Tipps
//***************************************************************************

int cEpgHttpd::doTipps(MHD_Connection* tcp, json_t* obj)
{
   json_t* oTipps = json_array();

   useeventsDb->clear();

   for (int found = selectTipps->find(); found; found = selectTipps->fetch())
      if (!isEmpty(eventsTipp->getStrValue()))
         json_array_append_new(oTipps, json_string(eventsTipp->getStrValue()));

   selectTipps->freeResult();

   json_object_set_new(obj, "tipps", oTipps);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Vdrs
//***************************************************************************

int cEpgHttpd::doVdrs(MHD_Connection* tcp, json_t* obj)
{
   json_t* oVdrs = json_object();
   int all = getIntParameter(tcp, "all", 0);       // 1 -> all rows of the table (not only the ones shared in web)
   int probe = getIntParameter(tcp, "probe", 0);   // 1 -> 'hoststate' of the not attached VDRs
   std::vector<HostProbe> probes;
   char script[sizeMaxParameterValue+TB] {};

   vdrDb->clear();

   for (int found = selectVdrs->find(); found; found = selectVdrs->fetch())
   {
      const char* uuid = vdrUuid->getStrValue();
      int share = vdrDb->getIntValue("SHAREINWEB");
      int svdrp = vdrSvdrp->getIntValue();

      if (!isEmpty(uuid) && (all || (share && svdrp && strcmp(uuid, "epgd") != 0)))
      {
         json_t* o = json_object();
         cDbTableDef* def = vdrDb->getTableDef();

         for (int i = 0; i < def->fieldCount(); i++)
         {
            if (!def->getField(i)->hasType(cDBS::ftMeta) &&
                !def->getField(i)->hasName("UUID") &&
                !vdrDb->getValue(def->getField(i))->isNull())
                addFieldToJson(o, vdrDb->getValue(def->getField(i)));
         }

         // the epgd row is written on each state change -> start of the current state

         if (strcmp(uuid, "epgd") == 0)
            json_object_set_new(o, "statesince", json_integer(vdrDb->getIntValue("UPDSP")));

         if (probe && strcmp(uuid, "epgd") != 0 && !vdrDb->hasValue("STATE", "attached") && svdrp > 0
             && !isEmpty(vdrDb->getStrValue("IP")))
         {
            probes.emplace_back();
            probes.back().ip = vdrDb->getStrValue("IP");
            probes.back().port = svdrp;
            probes.back().obj = o;
         }

         json_object_set_new(oVdrs, uuid, o);
      }
   }

   selectVdrs->freeResult();

   if (!probes.empty())
      probeHosts(probes);

   long int listVersion {0};
   getParameter("epgd", "channelListVersion", listVersion);
   json_object_set_new(obj, "channellistversion", json_integer(listVersion));

   long int logoVersion {0};
   getParameter("epgd", "channelLogoVersion", logoVersion);
   json_object_set_new(obj, "logoversion", json_integer(logoVersion));
   json_object_set_new(obj, "centrallogos", json_boolean(centralLogos()));

   getParameter("epgd", "vdrStartScript", script, sizeof(script));
   json_object_set_new(obj, "vdrstart", json_integer(!isEmpty(script)));
   json_object_set_new(obj, "vdrs", oVdrs);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Users
//***************************************************************************

int cEpgHttpd::doUsers(MHD_Connection* tcp, json_t* obj)
{
   json_t* oUsers = json_object();

   userDb->clear();

   for (int found = selectUsers->find(); found; found = selectUsers->fetch())
   {
      json_t* o = json_object();

      addFieldToJson(o, userDb, "USER");
      addFieldToJson(o, userDb, "ACTIVE");
      addFieldToJson(o, userDb, "RIGHTS");

      json_object_set_new(oUsers, userDb->getStrValue("USER"), o);
   }

   selectUsers->freeResult();

   json_object_set_new(obj, "users", oUsers);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Channel List
//  - central channel list which is rolled out to the VDRs by epg2vdr
//    'stamp' newer than 'version' -> not released yet (see saveChannelList)
//***************************************************************************

int cEpgHttpd::doChannelList(MHD_Connection* tcp, json_t* obj)
{
   json_t* oEntries = json_array();
   json_t* oVdrs = json_array();
   long int version {0};
   long int stamp {0};

   getParameter("epgd", "channelListVersion", version);
   channelListDb->clear();

   for (int f = selectChannelList->find(); f; f = selectChannelList->fetch())
   {
      json_t* o = json_object();

      addFieldToJson(o, channelListDb, "TYPE");
      addFieldToJson(o, channelListDb, "NAME");

      if (channelListDb->hasCharValue("TYPE", 'G'))
         addFieldToJson(o, channelListDb, "NUMBER");
      else
      {
         addFieldToJson(o, channelListDb, "CHANNELID", yes, "id");
         addFieldToJson(o, channelListDb, "DATA");
      }

      stamp = std::max(stamp, channelListDb->getIntValue("UPDSP"));
      json_array_append_new(oEntries, o);
   }

   selectChannelList->freeResult();

   // names of the VDRs which take the list

   vdrDb->clear();

   for (int f = selectVdrs->find(); f; f = selectVdrs->fetch())
   {
      if (vdrDb->getIntValue("CHANNELSYNC") > 0)
         json_array_append_new(oVdrs, json_string(vdrDb->getStrValue("NAME")));
   }

   selectVdrs->freeResult();

   json_object_set_new(obj, "version", json_integer(version));
   json_object_set_new(obj, "stamp", json_integer(stamp));
   json_object_set_new(obj, "vdrs", oVdrs);
   json_object_set_new(obj, "entries", oEntries);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do VDR Channel List
//  - the actual channels and groups of the master VDR, to compare them with the
//    central channel list, nothing is stored
//***************************************************************************

int cEpgHttpd::doVdrChannelList(MHD_Connection* tcp, json_t* obj)
{
   vdrDb->clear();

   int found = selectMasterVdr->find();
   std::string name = found ? vdrDb->getStrValue("NAME") : "";
   std::string ip = found ? vdrDb->getStrValue("IP") : "";
   int port = found ? vdrDb->getIntValue("SVDRP") : 0;

   selectMasterVdr->freeResult();

   if (!found)
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Kein verbundener Master-VDR gefunden");

   cList<cLine> result;
   cSvdrpClient cl(ip.c_str(), port);

   if (cl.open() != success)
      return buildResponse(obj, MHD_HTTP_BAD_GATEWAY, "VDR '%s' ist nicht erreichbar", name.c_str());

   int code = cl.send("LSTC :ids :groups") ? cl.receive(&result) : 0;

   cl.close(no);

   if (code != 250)
      return buildResponse(obj, MHD_HTTP_BAD_GATEWAY, "VDR '%s' hat keine Kanalliste geliefert", name.c_str());

   json_t* oEntries = json_array();

   for (cLine* l = result.First(); l; l = result.Next(l))
   {
      // '0 :<group>' or '<number> <id> <line of the channels.conf>'

      std::string line = notNull(l->Text(), "");
      size_t p = line.find(' ');

      if (p == std::string::npos)
         continue;

      line.erase(0, p+1);

      json_t* o = json_object();

      if (line[0] == ':')
      {
         int number {0};

         line.erase(0, 1);

         if (line[0] == '@')
         {
            number = atoi(line.c_str()+1);
            p = line.find(' ');
            line.erase(0, p == std::string::npos ? p : p+1);
         }

         std::replace(line.begin(), line.end(), '|', ':');       // like VDR

         json_object_set_new(o, "type", json_string("G"));
         json_object_set_new(o, "name", json_string(line.c_str()));
         json_object_set_new(o, "number", json_integer(number));
      }
      else if ((p = line.find(' ')) != std::string::npos)
      {
         json_object_set_new(o, "type", json_string("C"));
         json_object_set_new(o, "id", json_string(line.substr(0, p).c_str()));
         json_object_set_new(o, "data", json_string(line.substr(p+1).c_str()));
      }

      if (!json_object_get(o, "name") && !json_object_get(o, "data"))     // null if not UTF-8
      {
         json_decref(o);
         continue;
      }

      json_array_append_new(oEntries, o);
   }

   json_object_set_new(obj, "vdr", json_string(name.c_str()));
   json_object_set_new(obj, "entries", oEntries);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Channel Map
//  - EPG sources of the channels as configured in the channelmap.conf (the table
//    is updated later by the epgd) and the available sources
//***************************************************************************

int cEpgHttpd::doChannelMap(MHD_Connection* tcp, json_t* obj)
{
   cChannelMapFile file(confDir);
   std::map<std::string,json_t*> channels;
   std::set<std::string> sources {"vdr"};

   // with syntax errors deliver the readable lines and the errors, the file can't be changed then

   if (file.load() != success && file.getSyntaxErrors().empty())
      return buildResponse(obj, MHD_HTTP_INTERNAL_SERVER_ERROR, "%s", file.getError().c_str());

   json_t* oChannels = json_object();
   json_t* oErrors = json_array();
   json_t* oProblems = json_array();
   json_t* oPlugins = json_array();
   size_t lineNo {0};

   for (const auto& e : file.getSyntaxErrors())
   {
      json_t* oText = json_string(e.text.c_str());       // null if not UTF-8

      json_array_append_new(oErrors, json_pack("{s:I, s:o}", "line", (json_int_t)e.line,
                                               "text", oText ? oText : json_string("(keine UTF-8 Zeichen)")));
   }

   for (const auto& line : file.getLines())
   {
      std::string problem = file.getProblem(line);
      lineNo++;

      if (!problem.empty())
      {
         json_t* oIds = json_array();

         for (const auto& id : line.channels)
            json_array_append_new(oIds, json_string(id.c_str()));

         json_array_append_new(oProblems, json_pack("{s:I, s:s, s:o}", "line", (json_int_t)lineNo, "text", problem.c_str(), "channels", oIds));
      }

      for (const auto& id : line.channels)
      {
         json_t*& oSources = channels[id];

         if (!oSources)
         {
            oSources = json_array();
            json_object_set_new(oChannels, id.c_str(), oSources);
         }

         json_t* o = json_object();

         json_object_set_new(o, "source", json_string(line.source.source.c_str()));
         json_object_set_new(o, "extid", json_string(line.source.extid.c_str()));
         json_object_set_new(o, "merge", json_integer(line.source.merge));
         json_object_set_new(o, "vps", json_boolean(line.source.vps));
         json_array_append_new(oSources, o);
         sources.insert(line.source.source);
      }
   }

   // the installed plugins, libepgd-<source>.so

   if (DIR* dir = opendir(EpgdConfig.pluginPath))
   {
      const std::string prefix {"libepgd-"};

      while (const dirent* entry = readdir(dir))
      {
         std::string name = entry->d_name;
         size_t end = name.find(".so");

         if (name.compare(0, prefix.length(), prefix) == 0 && end != std::string::npos && end > prefix.length())
         {
            std::string plugin = name.substr(prefix.length(), end - prefix.length());

            sources.insert(plugin);
            json_array_append_new(oPlugins, json_string(plugin.c_str()));
         }
      }

      closedir(dir);
   }

   // the channel lists of the providers, stored by the epgd

   char cachePath[sizeMaxParameterValue+TB] {};
   getParameter("epgd", "cachePath", cachePath, sizeof(cachePath));

   json_t* oNames = json_array();
   json_t* oProviders = json_object();

   for (const auto& s : sources)
   {
      std::string path = std::string(isEmpty(cachePath) ? EpgdConfig.cachePath : cachePath) + "/channels-" + s + ".json";

      json_array_append_new(oNames, json_string(s.c_str()));

      if (json_t* list = json_load_file(path.c_str(), 0, nullptr))
         json_object_set_new(oProviders, s.c_str(), list);
   }

   json_object_set_new(obj, "providers", oProviders);

   json_object_set_new(obj, "stamp", json_string(file.getStamp().c_str()));
   json_object_set_new(obj, "sources", oNames);
   json_object_set_new(obj, "channels", oChannels);
   json_object_set_new(obj, "plugins", oPlugins);
   json_object_set_new(obj, "errors", oErrors);
   json_object_set_new(obj, "problems", oProblems);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Proxy (webcontent)
//***************************************************************************

int cEpgHttpd::doProxy(MHD_Connection* tcp, json_t* obj, MemoryStruct* data)
{
   // 'GET' parameters

   const char* typeId = getStrParameter(tcp, "id", "");
   char* url {};
   int size {0};
   int statusCode {MHD_HTTP_OK};

   data->clear();

   if (strcasecmp(typeId, "channelpedia") == 0)
   {
      asprintf(&url, "https://channelpedia.yavdr.com/gen/%s", getStrParameter(tcp, "path", ""));
   }

   else if (strcasecmp(typeId, "constabel") == 0)
   {
      asprintf(&url, "%s/eplist.cgi?action=show&file=%s", EpgdConfig.seriesUrl, getStrParameter(tcp, "title", ""));
   }

   if (!url)
      return buildResponse(obj, MHD_HTTP_BAD_REQUEST, "Missing id in request");

   tell(eloDebug, "Debug: Download URL '%s'", url);

   if (curl.downloadFile(url, size, data) != success)
   {
      tell(0, "Error: Download '%s' failed", url);
      statusCode = MHD_HTTP_NOT_FOUND;
   }

   if (strcasecmp(typeId, "constabel") == 0)
      tell(eloDebug, "Debug: [%s]", data->memory);

   free(url);

   return statusCode;
}

//***************************************************************************
// Do Event
//***************************************************************************

int cEpgHttpd::doEvent(MHD_Connection* tcp, json_t* obj, MemoryStruct* data)
{
   // 'GET' parameters

   int id = getIntParameter(tcp, "id");

   // or .. time and channel

   time_t time = getIntParameter(tcp, "time");
   const char* channelid = getStrParameter(tcp, "channelid");

   // check

   if (!id && !time && !channelid)
      return buildResponse(obj, MHD_HTTP_BAD_REQUEST, "Missing event id or time and channel in request");

   cDbStatement* select = id ? selectEvent : selectEventByTime;

   // ...

   useeventsDb->clear();
   useeventsDb->setValue("USEID", id);
   useeventsDb->setValue("STARTTIME", time);
   useeventsDb->setValue("CHANNELID", channelid);
   endTime.setValue(time);

   if (!select->find())
   {
      tell(eloWarning, "Warning: Event '%d' not found", id);
      select->freeResult();
      return MHD_HTTP_OK;
   }

   data->modTime = eventsUpdSp->getIntValue();

   // the 'done' state (recorded / planned) is part of the event as well

   updateDoneCache();
   data->modTime = std::max({ data->modTime, (time_t)doneCacheUpdSp, (time_t)doneCacheRecUpdSp });

   // the picture may be replaced without changing the event (channelmap merge 3),
   //  so its reference has to be part of the modification time as well

   std::string imageSource;

   if (useeventsDb->getIntValue("IMAGECOUNT") > 0)
   {
      imageRefDb->clear();
      imageRefDb->setBigintValue("EventId", imageid.getBigintValue());
      imageRefDb->setValue("Lfn", 0L);

      if (imageRefDb->find())
      {
         imageSource = imageRefDb->getStrValue("Source");
         data->modTime = std::max(data->modTime, (time_t)imageRefDb->getIntValue("UpdSp"));
      }

      imageRefDb->reset();
   }

   tell(eloDetail, "file: %s; expire: %s", l2pTime(data->modTime).c_str(), l2pTime(data->expireAt).c_str());

   if (!data->expireAt || data->modTime > data->expireAt)
   {
      json_t* oEvtData = json_object();
      json_t* oEpiData = json_object();

      addFieldToJson(oEvtData, useeventsDb, "USEID", no, "id");
      addFieldToJson(oEvtData, useeventsDb, "CHANNELID");
      addFieldToJson(oEvtData, useeventsDb, "STARTTIME");
      addFieldToJson(oEvtData, useeventsDb, "DURATION");
      addFieldToJson(oEvtData, useeventsDb, "CATEGORY");
      addFieldToJson(oEvtData, useeventsDb, "GENRE");
      addFieldToJson(oEvtData, useeventsDb, "TITLE");
      addFieldToJson(oEvtData, useeventsDb, "SHORTTEXT");
      addFieldToJson(oEvtData, useeventsDb, "IMAGECOUNT");

      addFieldToJson(oEvtData, useeventsDb, "LONGDESCRIPTION");
      addFieldToJson(oEvtData, useeventsDb, "CNTLONGDESCRIPTION");
      addFieldToJson(oEvtData, useeventsDb, "SHORTDESCRIPTION");
      addFieldToJson(oEvtData, useeventsDb, "PARENTALRATING");
      addFieldToJson(oEvtData, useeventsDb, "ACTOR");
      addFieldToJson(oEvtData, useeventsDb, "AUDIO");
      addFieldToJson(oEvtData, useeventsDb, "COUNTRY");
      addFieldToJson(oEvtData, useeventsDb, "DIRECTOR");
      addFieldToJson(oEvtData, useeventsDb, "FLAGS");
      addFieldToJson(oEvtData, useeventsDb, "MUSIC");
      addFieldToJson(oEvtData, useeventsDb, "PRODUCER");
      addFieldToJson(oEvtData, useeventsDb, "SCREENPLAY");
      addFieldToJson(oEvtData, useeventsDb, "SHORTREVIEW");
      addFieldToJson(oEvtData, useeventsDb, "NUMRATING");
      addFieldToJson(oEvtData, useeventsDb, "TXTRATING");
      addFieldToJson(oEvtData, useeventsDb, "TIPP");
      addFieldToJson(oEvtData, useeventsDb, "TOPIC");
      addFieldToJson(oEvtData, useeventsDb, "YEAR");
      addFieldToJson(oEvtData, useeventsDb, "RATING");
      addFieldToJson(oEvtData, useeventsDb, "MODERATOR");
      addFieldToJson(oEvtData, useeventsDb, "COMMENTATOR");
      addFieldToJson(oEvtData, useeventsDb, "OTHER");
      addFieldToJson(oEvtData, useeventsDb, "GUEST");
      addFieldToJson(oEvtData, useeventsDb, "CAMERA");
      addFieldToJson(oEvtData, &merge);

      // source of the (first) picture - may differ from the text source (channelmap merge 3)

      if (!imageSource.empty())
         json_object_set_new(oEvtData, "imagesource", json_string(imageSource.c_str()));

      // timer for this Event pending?

      timerDb->clear();
      timerDb->setValue("EVENTID", useeventsDb->getIntValue("USEID"));
      timerDb->setValue("CHANNELID", useeventsDb->getStrValue("CHANNELID"));

      if (selectTimerByEventId->find())
         addFieldToJson(oEvtData, timerDb, "ID", no, "TIMERID");

      selectTimerByEventId->freeResult();

      // already recorded or planned by another timer?

      if (char ds = getDoneState())
         json_object_set_new(oEvtData, "donestate", json_stringn(&ds, 1));

      if (recordingExists())
         json_object_set_new(oEvtData, "recexists", json_true());

      // epispode data

      addFieldToJson(oEpiData, useeventsDb, "EPISODENAME",      yes, "episodename");
      addFieldToJson(oEpiData, useeventsDb, "EPISODESHORTNAME", yes, "shortname");
      addFieldToJson(oEpiData, useeventsDb, "EPISODEPARTNAME",  yes, "partname");
      addFieldToJson(oEpiData, useeventsDb, "EPISODEEXTRACOL1", yes, "extracol1");
      addFieldToJson(oEpiData, useeventsDb, "EPISODEEXTRACOL2", yes, "extracol2");
      addFieldToJson(oEpiData, useeventsDb, "EPISODEEXTRACOL3", yes, "extracol3");

      // numeric episode fields only if set (no series -> NULL -> would be 0)

      if (useeventsDb->getIntValue("EPISODESEASON"))
         addFieldToJson(oEpiData, useeventsDb, "EPISODESEASON", yes, "season");
      if (useeventsDb->getIntValue("EPISODEPART"))
         addFieldToJson(oEpiData, useeventsDb, "EPISODEPART",   yes, "part");
      if (useeventsDb->getIntValue("EPISODEPARTS"))
         addFieldToJson(oEpiData, useeventsDb, "EPISODEPARTS",  yes, "parts");
      if (useeventsDb->getIntValue("EPISODENUMBER"))
         addFieldToJson(oEpiData, useeventsDb, "EPISODENUMBER", yes, "number");

      // ---------------------
      // collect scraper data

      json_t* oScraperData = json_object();

      int status = collectScraperData(oScraperData,
                                      useeventsDb->getIntValue("SCRMOVIEID"),
                                      useeventsDb->getIntValue("SCRSERIESID"),
                                      useeventsDb->getIntValue("SCRSERIESEPISODE"));

      if (status != success)
      {
         json_decref(oScraperData);
         oScraperData = nullptr;
      }

      // -----------------------
      // matching recordings

      json_t* oRecordings = json_array();

      recordingListDb->clear();
      recordingListDb->setValue("TITLE", useeventsDb->getStrValue("TITLE"));
      recordingListDb->setValue("SHORTTEXT", useeventsDb->getStrValue("SHORTTEXT"));

      for (int f = selectRecordingForEventByLv->find(); f; f = selectRecordingForEventByLv->fetch())
      {
         json_t* oRecData = json_object();

         if (recordingListDb->getIntValue("FSK") == 1)             // check FSK
         {
            if (!currentSession || !hasUserMask(currentSession->rights, umFsk))
            {
               tell(eloInfo, "Skipping recording '%s' due FSK flag", recordingListDb->getStrValue("TITLE"));
               continue;
            }
         }

         addFieldToJson(oRecData, recordingListDb, "NAME");
         addFieldToJson(oRecData, recordingListDb, "TITLE");
         addFieldToJson(oRecData, recordingListDb, "SHORTTEXT");
         addFieldToJson(oRecData, recordingListDb, "STARTTIME");
         addFieldToJson(oRecData, recordingListDb, "OWNER");
         addFieldToJson(oRecData, recordingListDb, "MD5PATH");
         addFieldToJson(oRecData, recordingListDb, "PATH");
         addFieldToJson(oRecData, recordingListDb, "DURATION");
         addFieldToJson(oRecData, recordingListDb, "OWNER");
         addFieldToJson(oRecData, &matchDensityTitle);
         addFieldToJson(oRecData, &matchDensityShorttext);

         json_array_append_new(oRecordings, oRecData);

         tell(eloDetail, "Found recording for '%s' wich a match density of (%ld%%/%ld%%)",
              recordingListDb->getStrValue("TITLE"),
              matchDensityTitle.getIntValue(), matchDensityShorttext.getIntValue());
      }

      selectRecordingForEventByLv->freeResult();

      // final

      json_object_set_new(oEvtData, "recordings", oRecordings);

      if (oScraperData)
         json_object_set_new(oEvtData, "scraper", oScraperData);

      json_object_set_new(oEvtData, "episode", oEpiData);
      json_object_set_new(obj, "event", oEvtData);
   }

   select->freeResult();

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Events
//***************************************************************************

int cEpgHttpd::doEvents(MHD_Connection* tcp, json_t* obj)
{
   json_t* oEvent = json_array();
   cDbStatement* select {};

   // 'GET' parameters

   time_t begTimePar = getIntParameter(tcp, "time");
   time_t endTimePar = getIntParameter(tcp, "endtime");
   const char* channelidPar = getStrParameter(tcp, "channelid", "%");    // !! set default to "%"
   int getNext = getIntParameter(tcp, "next", 0);

   // check ...

   if (begTimePar < time(0) - 2*tmeSecondsPerDay)
   {
      tell("Error: Requested time '%s' out of range!", l2pTime(begTimePar).c_str());
   }
   else
   {
      useeventsDb->clear();

      if (!endTimePar)                            // events running at specific time
      {
         if (getNext > 0)
         {
            select = selectEventsNext;
            useeventsDb->setValue("STARTTIME", begTimePar);

            tell(eloDetail, "Select events starting after '%s'", l2pTime(begTimePar).c_str());
         }
         else
         {
            select = selectEventsAt;
            useeventsDb->setValue("STARTTIME", begTimePar);
            endTime.setValue(begTimePar);

            tell(eloDetail, "Select events running at '%s'(%ld), channelid '%s'",
                 l2pTime(begTimePar).c_str(), begTimePar, channelidPar);
         }
      }
      else                                        // events starting in specified range
      {
         select = selectEventsStartInRange;
         useeventsDb->setValue("StartTime", begTimePar);
         startTime.setValue(endTimePar);

         tell(eloDetail, "Select events starting between '%s'(%ld) and '%s'(%ld), channelid '%s'",
              l2pTime(begTimePar).c_str(), begTimePar, l2pTime(endTimePar).c_str(), endTimePar, channelidPar);
      }

      useeventsDb->setValue("ChannelId", channelidPar);
      updateDoneCache();

      for (int found = select->find(); found; found = select->fetch())
      {
         json_t* oEvtData = json_object();

         addFieldToJson(oEvtData, useeventsDb, "USEID", no, "id");
         addFieldToJson(oEvtData, useeventsDb, "CHANNELID");
         addFieldToJson(oEvtData, useeventsDb, "STARTTIME");
         addFieldToJson(oEvtData, useeventsDb, "DURATION");
         addFieldToJson(oEvtData, useeventsDb, "CATEGORY");
         addFieldToJson(oEvtData, useeventsDb, "GENRE");
         addFieldToJson(oEvtData, useeventsDb, "TITLE");
         addFieldToJson(oEvtData, useeventsDb, "SHORTTEXT");
         addFieldToJson(oEvtData, useeventsDb, "SHORTDESCRIPTION");
         addFieldToJson(oEvtData, useeventsDb, "NUMRATING");
         addFieldToJson(oEvtData, useeventsDb, "YEAR");
         addFieldToJson(oEvtData, useeventsDb, "TIPP");
         addFieldToJson(oEvtData, useeventsDb, "IMAGECOUNT");

         // timer for this Event pending?

         timerDb->clear();
         timerDb->setValue("EVENTID", useeventsDb->getIntValue("USEID"));
         timerDb->setValue("CHANNELID", useeventsDb->getStrValue("CHANNELID"));

         if (selectTimerByEventId->find())
            addFieldToJson(oEvtData, timerDb, "ID", no, "TIMERID");

         selectTimerByEventId->freeResult();

         // already recorded or planned by another timer?

         if (char ds = getDoneState())
            json_object_set_new(oEvtData, "donestate", json_stringn(&ds, 1));

         if (recordingExists())
            json_object_set_new(oEvtData, "recexists", json_true());

         json_array_append_new(oEvent, oEvtData);
      }

      select->freeResult();
   }

   json_object_set_new(obj, "events", oEvent);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Unset Timer Options
//   - options where 'not set' (the default is used) differs from 0,
//     addFieldToJson() delivers 0 for both
//***************************************************************************

static void unsetTimerOptions2Json(json_t* obj, cDbTable* table)
{
   for (const char* name : {"PRIORITY", "LIFETIME", "WAKEUPHOURS"})
   {
      cDbFieldDef* field = table->getTableDef()->getField(name, yes);

      if (field && table->isNull(field))
      {
         std::string jName = name;
         std::transform(jName.begin(), jName.end(), jName.begin(), ::tolower);
         json_object_set_new(obj, jName.c_str(), json_null());
      }
   }
}

//***************************************************************************
// Do Timer Jobs
//***************************************************************************

int cEpgHttpd::doTimerJobs(MHD_Connection* tcp, json_t* obj)
{
   json_t* oTimer = json_array();

   timerDb->clear();

   // query pending timer actions

   for (int found = selectPendingTimerActions->find(); found; found = selectPendingTimerActions->fetch())
   {
      json_t* oData = json_object();

      cDbTableDef* def = timerDb->getTableDef();

      for (int i = 0; i < def->fieldCount(); i++)
         addFieldToJson(oData, timerDb->getValue(def->getField(i)));

      unsetTimerOptions2Json(oData, timerDb);

      json_array_append_new(oTimer, oData);
   }

   selectPendingTimerActions->freeResult();

   json_object_set_new(obj, "timers", oTimer);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Done Timers
//***************************************************************************

int cEpgHttpd::doDoneTimers(MHD_Connection* tcp, json_t* obj)
{
   // optional parameters:
   //   limit  - only the newest <limit> entries (0 -> all)
   //   search - only entries with search text in title, shorttext, search timer name or expression

   static const char* fields[] = { "ID", "STATE", "STARTTIME", "DURATION", "TITLE", "SHORTTEXT", "CHANNELID",
                                   "AUTOTIMERID", "AUTOTIMERNAME", "EXPRESSION", "INFO", nullptr };
   static const char* searchFields[] = { "TITLE", "SHORTTEXT", "AUTOTIMERNAME", "EXPRESSION", nullptr };

   int limit = std::max(getIntParameter(tcp, "limit", 0), 0);
   const char* search = getStrParameter(tcp, "search", "");

   cDbValue searchValue("search", cDBS::ffAscii, 300);
   cDbValue limitValue("limit", cDBS::ffInt, 0);
   cDbValue countValue("count", cDBS::ffInt, 0);

   if (!isEmpty(search))
   {
      std::string like = "%";

      for (const char* p = search; *p; p++)   // escape the wildcards of LIKE
      {
         if (*p == '%' || *p == '_' || *p == '\\')
            like += '\\';
         like += *p;
      }

      like += "%";
      searchValue.setValue(like.c_str());
   }

   limitValue.setValue(limit);

   auto addWhere = [&](cDbStatement* stmt)
   {
      if (isEmpty(search))
         return;

      for (int i = 0; searchFields[i]; i++)
         stmt->bindCmp(0, searchFields[i], &searchValue, "like", i ? " or " : " where (");

      stmt->build(")");
   };

   // total count (of the matching entries)

   int total {0};
   cDbStatement countStmt(timersDoneDb);

   countStmt.build("select ");
   countStmt.bindTextFree("count(*)", &countValue, cDBS::bndOut);
   countStmt.build(" from %s", timersDoneDb->TableName());
   addWhere(&countStmt);

   if (countStmt.prepare() != success)
      return buildResponse(obj, MHD_HTTP_INTERNAL_SERVER_ERROR, "Query of done timers failed");

   if (countStmt.find())
      total = countValue.getIntValue();

   countStmt.freeResult();

   // entries, newest first

   cDbStatement selectStmt(timersDoneDb);

   selectStmt.build("select ");

   for (int i = 0; fields[i]; i++)
      selectStmt.bind(fields[i], cDBS::bndOut, i ? ", " : nullptr);

   selectStmt.build(" from %s", timersDoneDb->TableName());
   addWhere(&selectStmt);
   selectStmt.build(" order by %s desc", timersDoneDb->getField("STARTTIME")->getDbName());

   if (limit > 0)
   {
      selectStmt.build(" limit");
      selectStmt.bind(&limitValue, cDBS::bndIn);
   }

   if (selectStmt.prepare() != success)
      return buildResponse(obj, MHD_HTTP_INTERNAL_SERVER_ERROR, "Query of done timers failed");

   json_t* oTimer = json_array();

   timersDoneDb->clear();

   for (int found = selectStmt.find(); found; found = selectStmt.fetch())
   {
      json_t* oData = json_object();

      for (int i = 0; fields[i]; i++)
         addFieldToJson(oData, timersDoneDb, fields[i]);

      json_array_append_new(oTimer, oData);
   }

   selectStmt.freeResult();

   json_object_set_new(obj, "donetimers", oTimer);
   json_object_set_new(obj, "total", json_integer(total));

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Done Timer
//***************************************************************************

int cEpgHttpd::doDoneTimer(MHD_Connection* tcp, json_t* obj)
{
   int id = getIntParameter(tcp, "id");

   timersDoneDb->clear();
   timersDoneDb->setValue("ID", id);

   if (timersDoneDb->find())
   {
      json_t* oTimer = json_object();
      cDbTableDef* def = timersDoneDb->getTableDef();

      for (int i = 0; i < def->fieldCount(); i++)
      {
         if (!def->getField(i)->hasType(cDBS::ftMeta))
            addFieldToJson(oTimer, timersDoneDb->getValue(def->getField(i)));
      }

      json_object_set_new(obj, "donetimer", oTimer);
   }
   else
   {
      timersDoneDb->reset();
      return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Done timer '%d' not found", id);
   }

   timersDoneDb->reset();

   return MHD_HTTP_OK;
}

//***************************************************************************
// Done Cache
//  -> keys (title / shorttext) of the timersdone table with their state,
//     to mark events which are already recorded ('R') or planned ('Q', 'C')
//     by a timer on another channel or time. Matching like the search timer
//     repeat check by 'title' and 'folge' (comptitle / compshorttext or the
//     episode names). Events without shorttext match only for movies,
//     beside that the airing itself (channel and start time) matches always.
//     The keys of the existing recordings are held separately (recordingCache).
//***************************************************************************

static std::string doneCompShort(const char* title, const char* shorttext)
{
   // like eventsviewplain: no shorttext if equal to the title or a 'S01...' season tag

   if (isEmpty(shorttext) || (title && strcmp(title, shorttext) == 0))
      return "";

   if (shorttext[0] == 'S' && isdigit(shorttext[1]))
      return "";

   return shorttext;
}

static std::string doneAiringKey(const char* channelid, long starttime)
{
   return std::string("@") + (channelid ? channelid : "") + '\t' + std::to_string(starttime);
}

static std::string doneEventKey(const char* channelid, long eventid)
{
   return std::string("#") + (channelid ? channelid : "") + '\t' + std::to_string(eventid);
}

static void doneKeysOf(const char* compTitle, const char* epiShortName,
                       const char* compShort, const char* epiPartName,
                       std::vector<std::string>& keys)
{
   std::vector<std::string> titles;
   std::vector<std::string> shorts;

   if (!isEmpty(compTitle))    titles.push_back(compTitle);
   if (!isEmpty(epiShortName)) titles.push_back(epiShortName);

   std::string cs = doneCompShort(compTitle, compShort);

   if (!cs.empty())            shorts.push_back(cs);
   if (!isEmpty(epiPartName))  shorts.push_back(epiPartName);

   if (shorts.empty())
      shorts.push_back("");

   for (const auto& t : titles)
      for (const auto& sh : shorts)
         keys.push_back(t + '\t' + sh);
}

int cEpgHttpd::updateDoneCache()
{
   timersDoneDb->clear();

   if (!selectDoneVersion->find())
   {
      selectDoneVersion->freeResult();
      return fail;
   }

   long count = timersDoneDb->getIntValue("ID");
   long updsp = timersDoneDb->getIntValue("UPDSP");

   selectDoneVersion->freeResult();

   recordingListDb->clear();

   if (!selectRecordingVersion->find())
   {
      selectRecordingVersion->freeResult();
      return fail;
   }

   long recCount = recordingListDb->getIntValue("STARTTIME");
   long recUpdsp = recordingListDb->getIntValue("UPDSP");

   selectRecordingVersion->freeResult();

   if (count == doneCacheCount && updsp == doneCacheUpdSp
       && recCount == doneCacheRecCount && recUpdsp == doneCacheRecUpdSp)
      return success;

   doneCache.clear();
   timersDoneDb->clear();

   for (int f = selectDoneKeys->find(); f; f = selectDoneKeys->fetch())
   {
      std::vector<std::string> keys;
      char state = timersDoneDb->getStrValue("STATE")[0];

      doneKeysOf(timersDoneDb->getStrValue("COMPTITLE"), timersDoneDb->getStrValue("EPISODECOMPSHORTNAME"),
                 timersDoneDb->getStrValue("COMPSHORTTEXT"), timersDoneDb->getStrValue("EPISODECOMPPARTNAME"),
                 keys);

      keys.push_back(doneAiringKey(timersDoneDb->getStrValue("CHANNELID"), timersDoneDb->getIntValue("STARTTIME")));

      for (const auto& k : keys)
      {
         auto it = doneCache.find(k);

         if (it == doneCache.end())
            doneCache[k] = state;
         else if (state == tdsRecordingDone)       // 'recorded' wins over 'planned'
            it->second = state;
      }
   }

   selectDoneKeys->freeResult();

   // existing recordings

   recordingCache.clear();
   recordingListDb->clear();

   for (int f = selectRecordingKeys->find(); f; f = selectRecordingKeys->fetch())
   {
      std::vector<std::string> keys;
      std::string compTitle = recordingListDb->getStrValue("TITLE");
      std::string compShort = recordingListDb->getStrValue("SHORTTEXT");

      prepareCompressed(compTitle);
      prepareCompressed(compShort);

      doneKeysOf(compTitle.c_str(), recordingListDb->getStrValue("EPISODECOMPSHORTNAME"),
                 compShort.c_str(), recordingListDb->getStrValue("EPISODECOMPPARTNAME"),
                 keys);

      recordingCache.insert(keys.begin(), keys.end());

      if (recordingListDb->getIntValue("EVENTID") > 0)
         recordingCache.insert(doneEventKey(recordingListDb->getStrValue("CHANNELID"), recordingListDb->getIntValue("EVENTID")));
   }

   selectRecordingKeys->freeResult();
   recordingListDb->clear();

   doneCacheCount = count;
   doneCacheUpdSp = updsp;
   doneCacheRecCount = recCount;
   doneCacheRecUpdSp = recUpdsp;

   tell(eloDetail, "Loaded %zu keys of %ld done timers", doneCache.size(), count);

   return success;
}

//***************************************************************************
// Get Done State (of the current useevents row)
//  -> 'R' recorded, 'Q' / 'C' timer planned, 0 unknown
//***************************************************************************

char cEpgHttpd::getDoneState()
{
   std::vector<std::string> keys;
   char result {0};

   // the airing itself

   auto it = doneCache.find(doneAiringKey(useeventsDb->getStrValue("CHANNELID"), useeventsDb->getIntValue("STARTTIME")));

   if (it != doneCache.end())
   {
      result = it->second;

      if (result == tdsRecordingDone)
         return result;
   }

   doneKeysOf(useeventsDb->getStrValue("COMPTITLE"), useeventsDb->getStrValue("EPISODECOMPSHORTNAME"),
              useeventsDb->getStrValue("COMPSHORTTEXT"), useeventsDb->getStrValue("EPISODECOMPPARTNAME"),
              keys);

   bool movie = useeventsDb->hasValue("CATEGORY", "Spielfilm");

   for (const auto& k : keys)
   {
      if (k.back() == '\t' && !movie)              // no shorttext, title only is too vague
         continue;

      auto it = doneCache.find(k);

      if (it == doneCache.end())
         continue;

      result = it->second;

      if (result == tdsRecordingDone)
         break;
   }

   return result;
}

//***************************************************************************
// Recording Exists (for the current useevents row)
//***************************************************************************

bool cEpgHttpd::recordingExists()
{
   if (recordingCache.count(doneEventKey(useeventsDb->getStrValue("CHANNELID"), useeventsDb->getIntValue("USEID"))))
      return true;

   std::vector<std::string> keys;

   doneKeysOf(useeventsDb->getStrValue("COMPTITLE"), useeventsDb->getStrValue("EPISODECOMPSHORTNAME"),
              useeventsDb->getStrValue("COMPSHORTTEXT"), useeventsDb->getStrValue("EPISODECOMPPARTNAME"),
              keys);

   bool movie = useeventsDb->hasValue("CATEGORY", "Spielfilm");

   for (const auto& k : keys)
   {
      if (k.back() == '\t' && !movie)              // no shorttext, title only is too vague
         continue;

      if (recordingCache.count(k))
         return true;
   }

   return false;
}

//***************************************************************************
// Do Parameters
//***************************************************************************

int cEpgHttpd::doParameters(MHD_Connection* tcp, json_t* obj)
{
   json_t* oParameters = json_array();
   int needLg = needLogin();

   parametersDb->clear();

   for (int i = 0; cParameters::parameters[i].name != 0; i++)
   {
      json_t* oData = json_object();
      const char* value;
      Parameter* definition = &cParameters::parameters[i];
      // std::string user = std::string("@") + (currentSession ? currentSession->user : std::string(""));

      // skip invisible

      if (!definition || !definition->visible)
         continue;

      std::string owner = definition->owner;

      // if login required (needLogin is set) and no session active (currentSession)
      // only reply the "needLogin" parameter

      if (!currentSession && needLg && strcasecmp(definition->name, "needLogin") != 0)
         continue;

      // without 'needLogin' all share the profile '@', also a logged in admin

      if (currentSession && needLg && definition->owner[0] == '@')
         owner = "@" + currentSession->user;

      json_object_set_new(oData, "owner", json_string(owner.c_str()));
      json_object_set_new(oData, "name", json_string(definition->name));

      parametersDb->setValue("OWNER", owner.c_str());
      parametersDb->setValue("NAME", definition->name);

      if (parametersDb->find())
         value = parametersDb->getStrValue("VALUE");
      else
         value = definition->def;

      parametersDb->reset();

      json_object_set_new(oData, "value", json_string(value));
      json_object_set_new(oData, "type", json_integer(definition->type));
      json_object_set_new(oData, "default", json_string(definition->def));
      json_object_set_new(oData, "valexp", json_string(definition->regexp));
      json_object_set_new(oData, "readonly", json_integer(definition->readonly));
      json_object_set_new(oData, "admin", json_integer(definition->admin));

      if (strcmp(definition->name, "eloquence") == 0)
      {
         json_t* oArray = json_array();
         for (int i = 0; Elo::eloquences[i]; i++)
            json_array_append_new(oArray, json_string(Elo::eloquences[i]));
         json_object_set_new(oData, "options", oArray);
      }
      else if (json_t* oArray = streamParameterOptions(definition->name))
         json_object_set_new(oData, "options", oArray);

      json_array_append_new(oParameters, oData);
   }

   json_object_set_new(obj, "parameters", oParameters);
   json_object_set_new(obj, "timezone", json_integer(isDST() ? timezone - 3600 : timezone));
   tell(eloDetail, "daylight (%d); timezone is (%ld)", isDST(), timezone);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Recording Directories
//***************************************************************************

int cEpgHttpd::doRecDirs(MHD_Connection* tcp, json_t* obj)
{
   json_t* oDirectories = json_array();

   recordingDirDb->clear();

   for (int found = selectRecordingDirs->find(); found; found = selectRecordingDirs->fetch())
   {
      json_t* oData = json_object();

      cDbTableDef* def = recordingDirDb->getTableDef();

      for (int i = 0; i < def->fieldCount(); i++)
         if (!def->getField(i)->hasType(cDBS::ftMeta))
            addFieldToJson(oData, recordingDirDb->getValue(def->getField(i)));

      json_array_append_new(oDirectories, oData);
   }

   selectRecordingDirs->freeResult();

   json_object_set_new(obj, "recordingdirs", oDirectories);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Timers
//***************************************************************************

int cEpgHttpd::doTimers(MHD_Connection* tcp, json_t* obj)
{
   json_t* oTimer = json_array();
   long autotimerid = getIntParameter(tcp, "autotimerid", na);

   const char* state = getStrParameter(tcp, "state", "");
   const char* action = getStrParameter(tcp, "action", "");
   const char* nstate = getStrParameter(tcp, "notstate", "");
   const char* naction = getStrParameter(tcp, "notaction", "");

   timerDb->clear();

   // timerIncState.setValue(incState);
   // timerExcState.setValue(excState);
   // timerIncAction.setValue(incAction);
   // timerExcAction.setValue(excAction);

   tell(eloDetail, "Searching timer with state/action '%s/%s'", state, action);

   for (int found = selectAllTimer->find(); found; found = selectAllTimer->fetch())
   {
      json_t* oData = json_object();

      // webif requested timers for specific autotimer?

      if (autotimerid != na && autotimerid != timerDb->getIntValue("AUTOTIMERID"))
         continue;

      // state / action

      if (!isEmpty(action) && !strchr(action, toupper(*timerDb->getStrValue("ACTION"))))
         continue;

      if (!isEmpty(state)&& !strchr(state, *timerDb->getStrValue("STATE")))
         continue;

      if (!isEmpty(naction) && strchr(naction, toupper(*timerDb->getStrValue("ACTION"))))
         continue;

      if (!isEmpty(nstate) && strchr(nstate, *timerDb->getStrValue("STATE")))
         continue;

      cDbTableDef* def = timerDb->getTableDef();

      for (int i = 0; i < def->fieldCount(); i++)
      {
         if (!def->getField(i)->hasType(cDBS::ftMeta))
            addFieldToJson(oData, timerDb->getValue(def->getField(i)));
      }

      unsetTimerOptions2Json(oData, timerDb);

      // event based timer not yet assumed by a VDR -> DAY/STARTTIME/ENDTIME are set by the
      //   VDR first, until then take them from the event

      if (timerDb->getValue("DAY")->isNull() && !timerDb->getValue("EVTSTARTTIME")->isEmpty())
      {
         time_t start = timerDb->getIntValue("EVTSTARTTIME");

         json_object_set_new(oData, "day", json_integer(midnightOf(start)));
         json_object_set_new(oData, "starttime", json_integer(l2hhmm(start)));

         if (!useeventsDb->getValue("USEID")->isNull())
            json_object_set_new(oData, "endtime", json_integer(l2hhmm(start + useeventsDb->getIntValue("DURATION"))));
      }

      if (!useeventsDb->getValue("USEID")->isNull())
      {
         addFieldToJson(oData, useeventsDb, "TITLE");
         addFieldToJson(oData, useeventsDb, "SHORTTEXT");
         addFieldToJson(oData, useeventsDb, "SHORTDESCRIPTION");
         addFieldToJson(oData, useeventsDb, "CATEGORY");
         addFieldToJson(oData, useeventsDb, "GENRE");
         addFieldToJson(oData, useeventsDb, "NUMRATING");
      }
      else
      {
         // event already deleted (finished timers are kept longer than the events),
         //   take title from the done entry or at least from the file name

         int found {no};

         if (!timerDb->getValue("DONEID")->isNull())
         {
            timersDoneDb->clear();
            timersDoneDb->setValue("ID", timerDb->getIntValue("DONEID"));

            if ((found = timersDoneDb->find()))
            {
               addFieldToJson(oData, timersDoneDb, "TITLE");
               addFieldToJson(oData, timersDoneDb, "SHORTTEXT");
            }

            timersDoneDb->reset();
         }

         if (!found && !timerDb->getValue("FILE")->isEmpty())
         {
            const char* file = timerDb->getStrValue("FILE");
            const char* p = strrchr(file, '~');
            json_object_set_new(oData, "title", json_string(p ? p+1 : file));
         }
      }

      // done info of the search timer, only if the event still exists (e.g. not for old finished timers)

      if (!timerDb->getValue("AUTOTIMERID")->isNull() && !useeventsDb->getValue("USEID")->isNull())
      {
         // useeventsDb->find();   // get all fields

         searchtimerDb->clear();
         searchtimerDb->setValue("ID", timerDb->getIntValue("AUTOTIMERID"));

         if (searchtimerDb->find())
            search->getDoneFor(searchtimerDb->getRow(), useeventsDb->getRow(), oData);
         else
            tell(eloInfo, "Warning: Searchtimer %ld not found", timerDb->getIntValue("AUTOTIMERID"));
      }

      json_array_append_new(oTimer, oData);
   }

   selectAllTimer->freeResult();

   json_object_set_new(obj, "timers", oTimer);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Recordings
//***************************************************************************

int cEpgHttpd::doRecordings(MHD_Connection* tcp, json_t* obj)
{
   json_t* oRecording = json_array();
   cDbStatement* select = getIntParameter(tcp, "doubles", 0) ? selectDoubleRecordings : selectAllRecordings;

   // a recording of the common recording folder (empty owner) is listed only once, by the VDR
   //   which found it first -> show it if any VDR using the common folder is shared in web

   int commonShared = no;

   vdrDb->clear();

   for (int found = selectVdrs->find(); found; found = selectVdrs->fetch())
   {
      if (strcmp(vdrDb->getStrValue("UUID"), "epgd") != 0 &&
          vdrDb->getIntValue("SHAREINWEB") && vdrDb->getIntValue("USECOMMONRECFOLDER"))
         commonShared = yes;
   }

   selectVdrs->freeResult();

   vdrDb->clear();
   recordingListDb->clear();

   for (int found = select->find(); found; found = select->fetch())
   {
      int common = isEmpty(recordingListDb->getStrValue("OWNER"));

      if (!vdrDb->getIntValue("SHAREINWEB") && !(common && commonShared))  // via join
      {
         tell(eloDetail, "Skipping recording '%s' due to not shareinweb flag", recordingListDb->getStrValue("TITLE"));
         continue;
      }

      // check FSK

      if (recordingListDb->getIntValue("FSK") == 1)
      {
         if (!currentSession || !hasUserMask(currentSession->rights, umFsk))
         {
            tell(eloInfo, "Skipping recording '%s' due FSK flag", recordingListDb->getStrValue("TITLE"));
            continue;
         }
      }

      json_t* oData = json_object();

      addFieldToJson(oData, recordingListDb, "NAME");
      addFieldToJson(oData, recordingListDb, "TITLE");
      addFieldToJson(oData, recordingListDb, "SHORTTEXT");
      addFieldToJson(oData, recordingListDb, "STARTTIME");
      addFieldToJson(oData, recordingListDb, "OWNER");
      addFieldToJson(oData, recordingListDb, "MD5PATH");
      addFieldToJson(oData, recordingListDb, "PATH");
      addFieldToJson(oData, recordingListDb, "DURATION");
      addFieldToJson(oData, recordingListDb, "VDRUUID");

      // scraper ids - image fallback in the web interface

      if (recordingListDb->getIntValue("SCRMOVIEID") > 0)
         addFieldToJson(oData, recordingListDb, "SCRMOVIEID");

      if (recordingListDb->getIntValue("SCRSERIESID") > 0)
         addFieldToJson(oData, recordingListDb, "SCRSERIESID");

      recordingImageDb->clear();
      recordingImageDb->setValue("IMGID", recordingListDb->getStrValue("IMGID"));
      recordingImageDb->setValue("LFN", 0);

      if (recordingImageDb->find())
         addFieldToJson(oData, recordingListDb, "IMGID");

      json_array_append_new(oRecording, oData);
   }

   select->freeResult();

   json_object_set_new(obj, "recordings", oRecording);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Recording
//***************************************************************************

int cEpgHttpd::doRecording(MHD_Connection* tcp, json_t* obj)
{
   json_t* oRecording = json_object();

   int starttime = getIntParameter(tcp, "starttime");
   const char* md5path = getStrParameter(tcp, "md5path");
   const char* path = getStrParameter(tcp, "path");
   const char* owner = getStrParameter(tcp, "owner", "");

   // check

   if (!starttime || (!md5path && !path))
      return buildResponse(obj, MHD_HTTP_BAD_REQUEST, "Missing event start time or md5path/path in request");

   recordingListDb->clear();
   recordingListDb->setValue("STARTTIME", starttime);
   recordingListDb->setValue("OWNER", owner);

   if (!isEmpty(md5path))
   {
      recordingListDb->setValue("MD5PATH", md5path);

      if (!recordingListDb->find())
         return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Recording '%s/%d' not found", md5path, starttime);
   }
   else if (!isEmpty(path))
   {
      recordingListDb->setValue("PATH", path);

      if (!selectRecordingByPath->find())
         return buildResponse(obj, MHD_HTTP_NOT_FOUND, "Recording '%s/%d' not found", md5path, starttime);
   }

   cDbTableDef* def = recordingListDb->getTableDef();

   for (int i = 0; i < def->fieldCount(); i++)
   {
      if (!def->getField(i)->hasType(cDBS::ftMeta))
         addFieldToJson(oRecording, recordingListDb->getValue(def->getField(i)));
   }

   // ---------------------
   // collect scraper data

   json_t* oScraperData = json_object();

   collectScraperData(oScraperData,
                      recordingListDb->getIntValue("SCRMOVIEID"),
                      recordingListDb->getIntValue("SCRSERIESID"),
                      recordingListDb->getIntValue("SCRSERIESEPISODE"));

   // final

   json_object_set_new(oRecording, "scraper", oScraperData);
      json_object_set_new(obj, "recording", oRecording);

   recordingListDb->reset();

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Searchtimers
//***************************************************************************

int cEpgHttpd::doSearchtimers(MHD_Connection* tcp, json_t* obj)
{
   json_t* oTimer = json_array();
   int count {0};

   const char* type = getStrParameter(tcp, "type", 0);

   searchtimerDb->clear();

   for (int found = selectAllSearchTimer->find(); found; found = selectAllSearchTimer->fetch())
   {
      json_t* oData = json_object();
      cDbTableDef* def = searchtimerDb->getTableDef();

      if (type && !searchtimerDb->hasValue("TYPE", type))
         continue;

      for (int i = 0; i < def->fieldCount(); i++)
      {
         if (!def->getField(i)->hasType(cDBS::ftMeta))
            addFieldToJson(oData, searchtimerDb->getValue(def->getField(i)));
      }

      unsetTimerOptions2Json(oData, searchtimerDb);

      json_array_append_new(oTimer, oData);
      count++;
   }

   selectAllSearchTimer->freeResult();
   json_object_set_new(obj, "searchtimers", oTimer);
   tell(eloDetail, "Finished searchtimer request with %d results", count);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Search
//***************************************************************************

int cEpgHttpd::doSearch(json_t* jInData, json_t* response)
{
   // {"expression":"Sturm und Drang","category":"","genre":"","tipp":"","noepgmatch":0,"searchmode":1,"searchfields":2,"casesensitiv":0,"repeatfields":0,"active":1,"channelids":"","chformat":"","chexclude":0,"chnummin":0,"chnummax":0,"vps":0,"directory":"","namingmode":1,"template":"","type":"S","name":"","max":500}

   int id = getIntFromJson(jInData, "autotimerid", na);
   const char* name = getStringFromJson(jInData, "autotimername", 0);

   int start = getIntFromJson(jInData, "start", 0);
   int dMax = getIntFromJson(jInData, "max", na);  // na -> alle, 0 - nur zählen, > 0 - limit
   int hideDone = getIntFromJson(jInData, "hidedone", no);  // only matches a timer would be created for

   // with id, use searchtimer ...

   if (id > 0 || !isEmpty(name))
   {
      cDbRow* searchTimer = new cDbRow("searchtimers");
      searchTimer->clear();
      searchTimer->setValue("ID", id);
      searchTimer->setValue("NAME", name);
      search->getSearchMatches(searchTimer, response, start, dMax, hideDone);
      delete searchTimer;
      return MHD_HTTP_OK;
   }

   // without id, use given criterias ...

   const char* expression = getStringFromJson(jInData, "expression", "");

   if (isEmpty(expression))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Ignoring search request need at least a expression or id!");

   cDbRow* searchTimer = new cDbRow("searchtimers");
   cDbTableDef* def = searchTimer->getTableDef();

   searchTimer->clear();

   for (int i = 0; i < def->fieldCount(); i++)
   {
      const char* jName {};

      if (def->getField(i)->hasType(cDBS::ftMeta) || def->getField(i)->hasType(cDBS::ftPrimary))
         continue;

      getFieldFromJson(jInData, searchTimer, def->getField(i)->getName(), jName);
   }

   search->getSearchMatches(searchTimer, response, start, dMax, hideDone);

   delete searchTimer;

   return MHD_HTTP_OK;
}

//***************************************************************************
// Send Mail
//***************************************************************************

int cEpgHttpd::doSendMail(json_t* jInData, json_t* response)
{
   char mailScript[sizeMaxParameterValue+TB] {};

   const char* receiver = getStringFromJson(jInData, "receiver", "");
   const char* body = getStringFromJson(jInData, "body", "test mail");
   const char* subject = getStringFromJson(jInData, "subject", "test");
   const char* mimeType = getStringFromJson(jInData, "mimetype", "text/plain");

   if (isEmpty(mimeType))
      mimeType = "text/plain";

   getParameter("epgd", "mailScript", mailScript, sizeof(mailScript));

   if (isEmpty(mailScript))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Missing mailScript in configuration");

   if (!fileExists(mailScript))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "File '%s' not found", mailScript);

   if (isEmpty(receiver))
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Missing mail receiver");

   if (sendMail(mimeType, receiver, subject, body) != success)
      return buildResponse(response, MHD_HTTP_BAD_REQUEST, "Sending mail to '%s' failed - see log for details", receiver);

   return buildResponse(response, MHD_HTTP_OK, "done");
}

//***************************************************************************
// Do Login
//***************************************************************************

int cEpgHttpd::doLogin(json_t* jInData, json_t* response)
{
   json_t* oLogin = json_object();
   int accepted {no};
   const char* key = getStringFromJson(jInData, "key", "");

   if (isEmpty(key))
   {
      // LOGOUT

      std::map<std::string,Session>::iterator it;

      if (currentSession && (it = sessions.find(currentSession->id)) != sessions.end())
      {
         tell(eloInfo, "User '%s' for session '%s' logged out", currentSession->user.c_str(), currentSession->id.c_str());

         sessions.erase(it);
         currentSession = 0;
      }
   }
   else
   {
      // LOGIN

      userDb->clear();
      userDb->setValue("PASSWD", key);

      accepted = selectUserByMd5->find() && userDb->getIntValue("ACTIVE");

      if (accepted)
      {
         Session session;

         session.start = time(0);
         session.last = time(0);
         session.rights = userDb->getIntValue("RIGHTS");
         session.user = userDb->getStrValue("USER");
         session.id = getUniqueId(); // userDb->getStrValue("PASSWD") + num2Str(session.start);

         sessions[session.id] = session;

         json_object_set_new(oLogin, "user", json_string(userDb->getStrValue("USER")));
         json_object_set_new(oLogin, "rights", json_integer(userDb->getIntValue("RIGHTS")));
         json_object_set_new(oLogin, "session", json_string(session.id.c_str()));

         tell(eloInfo, "Login of user '%s' for session '%s' confirmed",
              userDb->getStrValue("USER"), session.id.c_str());
      }
   }

   if (!accepted)
   {
      json_object_set_new(oLogin, "user", json_string(""));
      json_object_set_new(oLogin, "rights", json_integer(0));
      json_object_set_new(oLogin, "session", json_string(""));

      tell(eloInfo, "Warning: Login of '%s' denied", userDb->getStrValue("USER"));
   }

   json_object_set_new(response, "login", oLogin);

   return MHD_HTTP_OK;
}

//***************************************************************************
// Do Messages
//***************************************************************************

int cEpgHttpd::doMessages(MHD_Connection* tcp, json_t* obj)
{
   json_t* oMessages = json_array();

   messageDb->clear();

   for (int found = selectPendingMessages->find(); found; found = selectPendingMessages->fetch())
   {
      json_t* oData = json_object();
      cDbTableDef* def = messageDb->getTableDef();

      for (int i = 0; i < def->fieldCount(); i++)
         addFieldToJson(oData, messageDb->getValue(def->getField(i)));

      json_array_append_new(oMessages, oData);
   }

   selectPendingMessages->freeResult();

   json_object_set_new(obj, "messages", oMessages);

   return MHD_HTTP_OK;
}
