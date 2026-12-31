/*
 * config.c:
 *
 * See the README file for copyright information and how to reach the author.
 *
 */

#include "lib/epgservice.h"
#include "lib/parameters.h"

#include "epgdconfig.h"

static const char* defaultMovieDbApiKey {"abb01b5a277b9c2c60ec0302d83c5ee9"};

cEpgdConfig EpgdConfig;

//***************************************************************************
// cEpgdConfig
//***************************************************************************

cEpgdConfig::cEpgdConfig()
   : cEpgConfig()
{
   strcpy(seriesUrl, "www.eplists.de");
   strcpy(cachePath, "/var/cache/epgd");
   strcpy(httpPath, HTTPDIR);
   strcpy(pluginPath, PLGDIR);
   strcpy(epgView, "eventsview.sql");
   strcpy(epgViewWeb, "eventsviewplain.sql");
   strcpy(theTvDBView, "thetvdbview.sql");
   strcpy(scrapMovieDbApiKey, defaultMovieDbApiKey);
}

//***************************************************************************
// Settings which are stored as parameter of 'epgd' (edited by the web interface)
//***************************************************************************

struct ConfigParameter
{
   const char* name;
   int* number;
   char* text;
   size_t size;
   const char* (*preset)();       // value used if the parameter is empty
};

static const ConfigParameter configParameters[] =
{
   { "updateTime",         &EpgdConfig.updatetime,        nullptr, 0, nullptr },
   { "checkInitial",       &EpgdConfig.checkInitial,      nullptr, 0, nullptr },
   { "daysInAdvance",      &EpgdConfig.days,              nullptr, 0, nullptr },
   { "daysToUpdate",       &EpgdConfig.upddays,           nullptr, 0, nullptr },
   { "xmlStoreToFs",       &EpgdConfig.storeXmlToFs,      nullptr, 0, nullptr },
   { "updateThreshold",    &EpgdConfig.updateThreshold,   nullptr, 0, nullptr },
   { "getEpgImages",       &EpgdConfig.getepgimages,      nullptr, 0, nullptr },
   { "maxImagesPerEvent",  &EpgdConfig.maximagesperevent, nullptr, 0, nullptr },
   { "seriesEnabled",      &EpgdConfig.seriesEnabled,     nullptr, 0, nullptr },
   { "seriesPort",         &EpgdConfig.seriesPort,        nullptr, 0, nullptr },
   { "seriesStoreToFs",    &EpgdConfig.storeSeriesToFs,   nullptr, 0, nullptr },
   { "scrapEpg",           &EpgdConfig.scrapEpg,          nullptr, 0, nullptr },
   { "scrapRecordings",    &EpgdConfig.scrapRecordings,   nullptr, 0, nullptr },
   { "seriesUrl",          nullptr, EpgdConfig.seriesUrl,          sizeof(EpgdConfig.seriesUrl),          nullptr },
   { "seriesMail",         nullptr, EpgdConfig.seriesMail,         sizeof(EpgdConfig.seriesMail),         nullptr },
   { "scrapMovieDbApiKey", nullptr, EpgdConfig.scrapMovieDbApiKey, sizeof(EpgdConfig.scrapMovieDbApiKey), []() { return defaultMovieDbApiKey; } },
   { "netDevice",          nullptr, EpgdConfig.netDevice,          sizeof(EpgdConfig.netDevice),          getFirstInterface },
};

bool cEpgdConfig::isParameter(const char* name)
{
   for (const auto& p : configParameters)
   {
      if (strcmp(p.name, name) == 0)
         return true;
   }

   return false;
}

//***************************************************************************
// Load Parameters
//  - import: store the actual setting (epgd.conf or default) if the parameter
//     isn't stored yet, only the first time - then the epgd.conf isn't relevant anymore
//***************************************************************************

void cEpgdConfig::loadParameters(cParameters* parameters, bool import)
{
   for (const auto& p : configParameters)
   {
      if (!parameters->hasParameter("epgd", p.name))
      {
         if (import)
         {
            std::string value = p.number ? std::to_string(*p.number) : p.text;

            // store defaults as empty, but keep an explicitly configured device

            if (p.preset && value == p.preset() && !(p.text == netDevice && netDeviceSet))
               value = "";

            if (parameters->setParameter("epgd", p.name, value.c_str()) == success)
               tell(eloInfo, "Info: Setting '%s' imported to the parameters", p.name);
         }

         continue;     // keep the actual setting
      }

      char value[sizeMaxParameterValue+TB] {};
      parameters->getParameter("epgd", p.name, value, sizeof(value));

      if (p.number)
         *p.number = atoi(value);
      else
         sstrcpy(p.text, isEmpty(value) && p.preset ? p.preset() : value, p.size);
   }
}
