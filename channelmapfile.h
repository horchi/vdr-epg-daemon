/*
 * channelmapfile.h
 *
 * See the README file for copyright information
 *
 */

#ifndef __CHANNELMAPFILE_H
#define __CHANNELMAPFILE_H

#include <string>
#include <vector>

//***************************************************************************
// Class Channel Map File
//  - the channelmap.conf, <source>:<extid>[:<merge>[:<vps>]] = <cid1>[,<cid2>[,<cid3>]]
//  - changes touch only the lines of the changed channels, all others (and the
//    comments) are kept
//***************************************************************************

class cChannelMapFile
{
   public:

      struct Source
      {
         std::string source;
         std::string extid;
         int merge {1};
         bool vps {false};

         bool operator==(const Source& o) const
         { return source == o.source && extid == o.extid && merge == o.merge && vps == o.vps; }
      };

      struct Line
      {
         std::string text;                   // as in the file
         Source source;
         std::vector<std::string> channels;  // empty for comments and blank lines
      };

      struct SyntaxError
      {
         size_t line;                        // 1 ... n
         std::string text;
      };

      explicit cChannelMapFile(const char* confDir);

      int load();
      int store();

      const std::vector<Line>& getLines() const     { return lines; }
      const std::string& getPath() const            { return path; }
      const std::string& getError() const           { return error; }
      const std::vector<SyntaxError>& getSyntaxErrors() const { return syntaxErrors; }
      std::string getProblem(const Line& line) const;   // wrong values which don't break the syntax, empty if ok
      std::string getStamp() const;               // changes with the content of the file

      std::vector<Source> getSources(const std::string& channel) const;

      // replace the sources of a channel, a new channel is added behind the first known
      //  one of 'predecessors', at the end if there is none

      void setSources(const std::string& channel, std::vector<Source> sources,
                      const std::string& name, const std::vector<std::string>& predecessors);

      // comment out the lines of a channel ('//- '), resp. activate the lines commented out this way

      bool disable(const std::string& channel, const std::string& name);
      bool enable(const std::string& channel);

   private:

      bool parseDisabled(const Line& line, const std::string& channel, Line& result) const;
      static void takeOut(Line& line, const std::string& channel);

      int parse(Line& line) const;
      Line build(const Source& source, const std::string& channel, const std::string& name) const;
      bool isSeparator(size_t i) const;           // comment line without text
      int failed(const char* what);

      std::string path;
      std::string error;
      std::string content;
      std::vector<Line> lines;
      std::vector<SyntaxError> syntaxErrors;
};

#endif // __CHANNELMAPFILE_H
