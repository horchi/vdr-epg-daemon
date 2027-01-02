/*
 * channellogo.c
 *
 * See the README file for copyright information
 *
 */

#include <string.h>

#include <algorithm>

#include "lib/common.h"
#include "channellogo.h"

//***************************************************************************
// Variants
//  - of the logos at the repository: 'light' has a light lettering for dark skins
//***************************************************************************

const std::vector<std::string>& cChannelLogo::variants()
{
   static const std::vector<std::string> list {"default", "light", "white", "dark"};
   return list;
}

//***************************************************************************
// Variant Of
//  - the logo of the source in this variant, if missing 'default' or any other
//***************************************************************************

const cChannelLogo::Logo* cChannelLogo::variantOf(const std::vector<Logo>& logos, const std::string& source,
                                                  const std::string& variant)
{
   const Logo* fallback {};

   for (const auto& l : logos)
   {
      if (l.source != source)
         continue;

      if (l.variant == variant)
         return &l;

      if (!fallback || l.variant == defaultVariant)
         fallback = &l;
   }

   return fallback;
}

//***************************************************************************
// Select
//  - the logo to be used: the choice of the user, else the own one, the imported one
//    and at last the one of the repository if its name fits to the channel
//***************************************************************************

const cChannelLogo::Logo* cChannelLogo::select(const std::vector<Logo>& logos, const Selection& selection,
                                               const std::string& variant, const std::string& channelName)
{
   const Logo* logo {};

   if (!selection.source.empty())
   {
      const std::string& v = selection.variant.empty() ? variant : selection.variant;

      if ((logo = variantOf(logos, selection.source, v)))
         return logo;
   }

   if ((logo = variantOf(logos, srcCustom, defaultVariant)))
      return logo;

   if ((logo = variantOf(logos, srcImport, defaultVariant)))
      return logo;

   logo = variantOf(logos, srcPicons, variant);

   return logo && logo->match && logo->channelName == channelName ? logo : nullptr;
}

//***************************************************************************
// Need Check
//  - the logo of the repository is doubtful, or the channel was renamed since
//    the user has selected its logo (the ids are reused by other channels)
//***************************************************************************

bool cChannelLogo::needCheck(const std::vector<Logo>& logos, const Selection& selection, const std::string& channelName)
{
   if (!selection.source.empty())
      return selection.channelName != channelName;

   // imported for another channel which had this id before

   const Logo* logo = variantOf(logos, srcImport, defaultVariant);

   if (logo && logo->channelName != channelName && !variantOf(logos, srcCustom, defaultVariant))
      return true;

   logo = variantOf(logos, srcPicons, defaultVariant);

   return logo && (!logo->match || logo->channelName != channelName);
}

//***************************************************************************
// Format Of
//***************************************************************************

std::string cChannelLogo::formatOf(const char* data, size_t size)
{
   if (size > 8 && memcmp(data, "\x89PNG\r\n\x1a\n", 8) == 0)
      return "png";

   // the root element, behind comments and the doctype

   std::string head(data, std::min(size, (size_t)8192));
   size_t start = head.find_first_not_of(" \t\r\n\xef\xbb\xbf");

   if (start != std::string::npos && head[start] == '<' && head.find("<svg") != std::string::npos
       && head.find("<html") == std::string::npos)
      return "svg";

   return "";
}

//***************************************************************************
// Is Active
//  - svg with scripts or event handlers
//***************************************************************************

bool cChannelLogo::isActive(const char* data, size_t size)
{
   std::string s(data, size);

   std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return tolower(c); });

   if (s.find("<script") != std::string::npos || s.find(":script") != std::string::npos || s.find("javascript:") != std::string::npos)
      return true;

   // attribute ' on...='

   for (size_t p = s.find("on"); p != std::string::npos; p = s.find("on", p+2))
   {
      if (!p || !strchr(" \t\r\n\"'/", s[p-1]))
         continue;

      size_t e = p + 2;

      while (e < s.length() && s[e] >= 'a' && s[e] <= 'z')
         e++;

      if (e == p + 2)
         continue;

      while (e < s.length() && isspace((unsigned char)s[e]))
         e++;

      if (e < s.length() && s[e] == '=')
         return true;
   }

   return false;
}

//***************************************************************************
// Normalize
//  - 'Pro7 MAXX HD' -> 'prosiebenmaxx'
//***************************************************************************

std::string cChannelLogo::normalize(const std::string& name)
{
   static const std::vector<std::pair<std::string,std::string>> chars
   {
      {"ä", "a"}, {"ö", "o"}, {"ü", "u"}, {"Ä", "a"}, {"Ö", "o"}, {"Ü", "u"}, {"ß", "ss"}, {"+", " plus "}, {"&", " und "}
   };

   static const std::map<std::string,std::string> words
   {
      {"hd", ""}, {"uhd", ""}, {"sd", ""}, {"fs", ""}, {"television", ""}, {"fernsehen", ""},
      {"austria", ""}, {"osterreich", ""}, {"oesterreich", ""}, {"germany", ""}, {"deutschland", ""},
      {"ii", "2"}, {"iii", "3"}
   };

   std::string s = name;
   std::string res;
   std::string word;

   for (const auto& [from, to] : chars)
   {
      for (size_t p = s.find(from); p != std::string::npos; p = s.find(from, p + to.length()))
         s.replace(p, from.length(), to);
   }

   auto flush = [&]()
   {
      auto it = words.find(word);

      res += it != words.end() ? it->second : word;
      word.clear();
   };

   for (unsigned char c : s)
   {
      if (isalnum(c) && c < 0x80)
         word += tolower(c);
      else if (c == ' ' || c == '/' || c == '-' || c == '_')
         flush();
   }

   flush();

   for (size_t p = res.find("pro7"); p != std::string::npos; p = res.find("pro7", p+1))
      res.replace(p, 4, "prosieben");

   return res;
}

//***************************************************************************
// Is Matching
//  - 'logoName' is the one of the repository like 'prosiebenmaxxhd', it may be the
//    beginning of a regional channel ('wdr' for 'WDR HD Dortmund')
//***************************************************************************

bool cChannelLogo::isMatching(const std::string& channelName, const std::string& logoName)
{
   const std::string channel = normalize(channelName);
   std::string logo = logoName.substr(0, logoName.find('-'));

   for (const char* suffix : { "uhd", "hd", "fernsehen", "television" })
   {
      size_t len = strlen(suffix);

      if (logo.length() > len + 1 && logo.compare(logo.length() - len, len, suffix) == 0)
         logo.erase(logo.length() - len);
   }

   if (channel.empty() || logo.empty())
      return false;

   if (channel == logo)
      return true;

   return logo.length() >= 3 && channel.length() > logo.length() && channel.compare(0, logo.length(), logo) == 0
      && !isdigit((unsigned char)channel[logo.length()]);
}

//***************************************************************************
// Index Key
//  - channel id of the VDR as key of the 'srp.index':
//      <source>-<nid>-<tid>-<sid>[-<rid>]  ->  <SID>_<TID>_<NID>_<NAMESPACE>  (hex)
//***************************************************************************

std::string cChannelLogo::indexKey(const std::string& channelId)
{
   char source[20+TB] {};
   unsigned int nid {0}, tid {0}, sid {0};
   unsigned int nameSpace {0};
   char key[50+TB] {};

   if (sscanf(channelId.c_str(), "%20[^-]-%u-%u-%u", source, &nid, &tid, &sid) != 4)
      return "";

   if (source[0] == 'S')
   {
      // '19.2E' as tenth of a degree - no strtod(), its decimal point depends on the locale

      char* end {};
      long pos = strtol(source+1, &end, 10) * 10;

      if (*end == '.' && isdigit((unsigned char)end[1]))
      {
         pos += end[1] - '0';
         end += 2;
      }

      if ((*end != 'E' && *end != 'W') || pos < 0 || pos > 1800)
         return "";

      nameSpace = (unsigned int)(*end == 'W' ? 3600 - pos : pos) << 16;
   }
   else if (source[0] == 'C')
      nameSpace = 0xFFFF0000;
   else if (source[0] == 'T')
      nameSpace = 0xEEEE0000;
   else
      return "";

   snprintf(key, sizeof(key), "%X_%X_%X_%X", sid, tid, nid, nameSpace);

   return key;
}
