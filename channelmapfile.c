/*
 * channelmapfile.c
 *
 * See the README file for copyright information
 *
 */

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <fstream>
#include <functional>
#include <regex>
#include <sstream>

#include "lib/common.h"

#include "channelmapfile.h"

//***************************************************************************
// Helper
//***************************************************************************

static std::string leftSide(const cChannelMapFile::Source& s)
{
   std::string left = s.source + ":" + s.extid;

   if (s.vps || (s.merge != 1 && s.source != "vdr"))
      left += ":" + std::to_string(s.merge);

   if (s.vps)
      left += ":1";

   return left;
}

//***************************************************************************
// Object
//***************************************************************************

cChannelMapFile::cChannelMapFile(const char* confDir)
   : path(std::string(confDir) + "/channelmap.conf")
{
   char real[PATH_MAX+TB] {};

   if (realpath(path.c_str(), real))      // don't replace a link by a file
      path = real;
}

int cChannelMapFile::failed(const char* what)
{
   error = std::string(what) + " '" + path + "' failed, " + strerror(errno);
   return fail;
}

std::string cChannelMapFile::getStamp() const
{
   return std::to_string(std::hash<std::string>{}(content));
}

//***************************************************************************
// Load
//  - fails on syntax errors, the other lines are available nevertheless
//***************************************************************************

int cChannelMapFile::load()
{
   std::ifstream file(path);
   std::stringstream buffer;
   std::string text;

   lines.clear();
   syntaxErrors.clear();
   error.clear();

   if (file.fail())
      return failed("Reading");

   buffer << file.rdbuf();
   content = buffer.str();

   while (std::getline(buffer, text))
   {
      Line line;
      line.text = text;

      if (parse(line) != success)
      {
         line.channels.clear();
         syntaxErrors.push_back({ lines.size()+1, text });
      }

      lines.push_back(line);
   }

   if (!syntaxErrors.empty())
   {
      error = "Syntax error in '" + path + "' at line " + std::to_string(syntaxErrors[0].line);
      return fail;
   }

   return success;
}

//***************************************************************************
// Parse Line
//***************************************************************************

int cChannelMapFile::parse(Line& line) const
{
   std::string s = line.text;

   removeChars(s, " \f\n\r\t\v");

   size_t p = s.find('/');             // remove comments

   if (p != std::string::npos)
      s.erase(p);

   if (s.empty())
      return success;

   if ((p = s.find('=')) == std::string::npos)
      return fail;

   std::vector<std::string> left = split(s.substr(0, p), ':');

   line.channels = split(s.substr(p+1), ',');

   if (left.size() < 2 || line.channels.empty())
      return fail;

   line.source.source = left[0];
   line.source.extid = left[1];
   line.source.merge = left[0] == "vdr" ? 0 : left.size() > 2 ? atoi(left[2].c_str()) : 1;
   line.source.vps = left.size() > 3 && strchr("1yY", left[3][0]);

   return success;
}

//***************************************************************************
// Get Problem
//***************************************************************************

std::string cChannelMapFile::getProblem(const Line& line) const
{
   static const std::regex channelId("[A-Za-z][A-Za-z0-9.]*(-[0-9]+){3,4}");

   if (line.channels.empty())
      return "";

   std::string left = line.text.substr(0, line.text.find('='));
   removeChars(left, " \f\n\r\t\v");

   std::vector<std::string> fields = split(left, ':');

   if (left.find("::") != std::string::npos || left.front() == ':' || left.back() == ':')
      return "Leeres Feld in '" + left + "'";

   if (fields.size() > 4)
      return "Zu viele Felder in '" + left + "'";

   if (fields.size() > 2 && (fields[2].length() != 1 || !strchr("0123", fields[2][0])))
      return "Ungültiger Merge-Wert '" + fields[2] + "', erlaubt sind 0 bis 3";

   if (fields.size() > 3 && (fields[3].length() != 1 || !strchr("01yYnN", fields[3][0])))
      return "Ungültiger VPS-Wert '" + fields[3] + "', erlaubt sind 0, 1, y und n";

   for (const auto& channel : line.channels)
   {
      if (!std::regex_match(channel, channelId))
         return "Ungültige Kanal-ID '" + channel + "'";
   }

   return "";
}

//***************************************************************************
// Store
//  - the previous version is kept as channelmap.conf.bak
//***************************************************************************

int cChannelMapFile::store()
{
   struct stat sb;
   std::string tmp = path + ".tmp";
   std::string bak = path + ".bak";
   std::string text;

   error.clear();

   for (const auto& line : lines)
      text += line.text + "\n";

   if (stat(path.c_str(), &sb) != 0)
      return failed("Reading");

   for (const auto& [name, data] : { std::pair<std::string,std::string>{bak, content}, {tmp, text} })
   {
      std::ofstream file(name, std::ios::trunc);

      file << data;
      file.close();

      if (file.fail())
         return failed("Writing backup or new version of");
   }

   if (chmod(tmp.c_str(), sb.st_mode & 07777) != 0 || chown(tmp.c_str(), sb.st_uid, sb.st_gid) != 0 ||
       rename(tmp.c_str(), path.c_str()) != 0)
   {
      failed("Writing");
      unlink(tmp.c_str());
      return fail;
   }

   content = text;

   return success;
}

//***************************************************************************
// Get Sources
//***************************************************************************

std::vector<cChannelMapFile::Source> cChannelMapFile::getSources(const std::string& channel) const
{
   std::vector<Source> result;

   for (const auto& line : lines)
   {
      if (std::find(line.channels.begin(), line.channels.end(), channel) != line.channels.end())
         result.push_back(line.source);
   }

   return result;
}

//***************************************************************************
// Build Line
//***************************************************************************

cChannelMapFile::Line cChannelMapFile::build(const Source& source, const std::string& channel,
                                             const std::string& name) const
{
   Line line;
   std::string left = leftSide(source);

   left.resize(std::max(left.length(), (size_t)14), ' ');

   line.source = source;
   line.channels = { channel };
   line.text = left + " = " + channel + (name.empty() ? "" : "\t// " + name);

   return line;
}

bool cChannelMapFile::isSeparator(size_t i) const
{
   if (i >= lines.size())
      return false;

   std::string s = lines[i].text;
   removeChars(s, " \f\n\r\t\v");

   return s.empty() || s == "//";
}

//***************************************************************************
// Take Out
//  - remove a channel (with its comma) from a line with more than one
//***************************************************************************

void cChannelMapFile::takeOut(Line& line, const std::string& channel)
{
   size_t eq = line.text.find('=');
   size_t comment = line.text.find('/', eq);
   std::string right = line.text.substr(eq + 1, comment == std::string::npos ? comment : comment - eq - 1);
   std::string rest;

   line.channels.erase(std::remove(line.channels.begin(), line.channels.end(), channel), line.channels.end());

   for (const auto& c : line.channels)
      rest += (rest.empty() ? " " : ",") + c;

   rest += right.substr(right.find_last_not_of(" \t\r") + 1);
   line.text = line.text.substr(0, eq + 1) + rest + (comment == std::string::npos ? "" : line.text.substr(comment));
}

//***************************************************************************
// Disable / Enable
//***************************************************************************

static const std::string disabledPrefix {"//- "};

bool cChannelMapFile::parseDisabled(const Line& line, const std::string& channel, Line& result) const
{
   if (line.text.compare(0, disabledPrefix.length(), disabledPrefix) != 0)
      return false;

   result = Line();
   result.text = line.text.substr(disabledPrefix.length());

   return parse(result) == success && result.channels.size() == 1 && result.channels[0] == channel;
}

bool cChannelMapFile::disable(const std::string& channel, const std::string& name)
{
   bool changed {false};

   for (size_t i = 0; i < lines.size(); i++)
   {
      if (std::find(lines[i].channels.begin(), lines[i].channels.end(), channel) == lines[i].channels.end())
         continue;

      Line line;
      changed = true;

      if (lines[i].channels.size() == 1)
      {
         line.text = disabledPrefix + lines[i].text;
         lines[i] = line;
         continue;
      }

      line.text = disabledPrefix + build(lines[i].source, channel, name).text;
      takeOut(lines[i], channel);
      lines.insert(lines.begin() + ++i, line);
   }

   return changed;
}

bool cChannelMapFile::enable(const std::string& channel)
{
   bool changed {false};
   Line line;

   for (size_t i = 0; i < lines.size(); i++)
   {
      if (!parseDisabled(lines[i], channel, line))
         continue;

      std::vector<Source> active = getSources(channel);
      changed = true;

      // source configured again in the meantime?

      if (std::any_of(active.begin(), active.end(), [&line](const Source& s) { return s.source == line.source.source; }))
         lines.erase(lines.begin() + i--);
      else
         lines[i] = line;
   }

   return changed;
}

//***************************************************************************
// Set Sources
//***************************************************************************

void cChannelMapFile::setSources(const std::string& channel, std::vector<Source> sources,
                                 const std::string& name, const std::vector<std::string>& predecessors)
{
   size_t pos {std::string::npos};     // where to insert the added sources
   Line disabled;

   // lines commented out by disable() are replaced by the new ones

   for (size_t i = lines.size(); i-- > 0;)
   {
      if (parseDisabled(lines[i], channel, disabled))
         lines.erase(lines.begin() + i);
   }

   for (size_t i = 0; i < lines.size(); i++)
   {
      Line& line = lines[i];
      auto id = std::find(line.channels.begin(), line.channels.end(), channel);

      if (id == line.channels.end())
         continue;

      // the source of this line, unchanged or with other values

      auto it = std::find(sources.begin(), sources.end(), line.source);

      if (it != sources.end())
      {
         sources.erase(it);
         pos = i + 1;
         continue;
      }

      it = std::find_if(sources.begin(), sources.end(), [&line](const Source& s) { return s.source == line.source.source; });

      size_t eq = line.text.find('=');

      if (line.channels.size() == 1)
      {
         if (it != sources.end())
         {
            std::string left = leftSide(*it);

            left.resize(std::max(left.length() + 1, eq), ' ');
            line.text = left + line.text.substr(eq);
            line.source = *it;
            sources.erase(it);
            pos = i + 1;
         }
         else
         {
            lines.erase(lines.begin() + i);
            pos = i--;
         }

         continue;
      }

      // more channels in this line, take only this one out

      takeOut(line, channel);
      pos = i + 1;

      if (it != sources.end())
      {
         Line added = build(*it, channel, name);
         sources.erase(it);
         lines.insert(lines.begin() + pos, added);
         pos = ++i + 1;
      }
   }

   if (sources.empty())
   {
      // all lines of the channel removed -> not two separators in a row

      if (pos != std::string::npos && pos > 0 && getSources(channel).empty() && isSeparator(pos) && isSeparator(pos-1))
         lines.erase(lines.begin() + pos);

      return;
   }

   // new channel -> behind the lines of its predecessor

   if (pos == std::string::npos)
   {
      for (const auto& p : predecessors)
      {
         for (size_t i = 0; i < lines.size(); i++)
         {
            if (std::find(lines[i].channels.begin(), lines[i].channels.end(), p) != lines[i].channels.end())
               pos = i + 1;
         }

         if (pos != std::string::npos)
            break;
      }

      if (pos == std::string::npos)
         pos = lines.size();

      if (isSeparator(pos))            // separated by blank or empty comment lines -> this one too
      {
         Line separator;
         separator.text = lines[pos].text;
         lines.insert(lines.begin() + pos++, separator);
      }
   }

   for (const auto& s : sources)
      lines.insert(lines.begin() + pos++, build(s, channel, name));
}
