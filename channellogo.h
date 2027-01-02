/*
 * channellogo.h
 *
 * See the README file for copyright information
 *
 */

#pragma once

#include <time.h>

#include <map>
#include <string>
#include <vector>

//***************************************************************************
// Channel Logos
//  - common part of the centrally maintained logos (table channellogos)
//***************************************************************************

class cChannelLogo
{
   public:

      static constexpr const char* srcCustom {"custom"};       // uploaded by the user
      static constexpr const char* srcImport {"import"};       // taken from the logo directory
      static constexpr const char* srcPicons {"picons"};       // loaded from the repository

      static constexpr const char* defaultVariant {"default"};

      struct Logo
      {
         std::string source;
         std::string variant;
         std::string format;              // svg, png
         std::string name;                // name of the logo at the repository or the file
         std::string channelName;         // name of the channel when the logo was loaded
         bool match {false};              // name of the logo fits to the channel
         int size {0};
         time_t updsp {0};
      };

      struct Selection                    // choice of the user, source is empty if there is none
      {
         std::string source;
         std::string variant;             // empty -> the global one
         std::string logoName;            // both as they were when selected
         std::string channelName;
         time_t updsp {0};
      };

      static const std::vector<std::string>& variants();
      static const Logo* select(const std::vector<Logo>& logos, const Selection& selection, const std::string& variant,
                                const std::string& channelName);
      static bool needCheck(const std::vector<Logo>& logos, const Selection& selection, const std::string& channelName);

      static std::string formatOf(const char* data, size_t size);          // svg, png or empty
      static bool isActive(const char* data, size_t size);                 // svg with scripts

      static std::string normalize(const std::string& name);
      static bool isMatching(const std::string& channelName, const std::string& logoName);
      static std::string indexKey(const std::string& channelId);           // empty if not possible

   private:

      static const Logo* variantOf(const std::vector<Logo>& logos, const std::string& source, const std::string& variant);
};
