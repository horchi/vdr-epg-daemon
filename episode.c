/*
 * update.c
 *
 * See the README file for copyright information
 *
 */

#include <unistd.h>
#include <locale.h>
#include <zlib.h>

#include <algorithm>

#include "epgd.h"

//***************************************************************************
// Get Special
//***************************************************************************

int getSpecial(const char* line, const char* item, char* content, int max, int* count = 0)
{
   const char* p {};

   unsigned int off = strlen(item) + 1;

   if ((p = strstr(line, item)) && strlen(line) > off)
   {
      snprintf(content, max, "%s", p+off);

      if (count)
         (*count)++;

      return success;
   }

   return fail;
}

//***************************************************************************
// Split Columns
//***************************************************************************

// split an episode line at each tab, an empty column results in an empty
// string - sscanf() can't be used here since a '\t' in its format skips
// all whitespace (also several tabs) and %[^\t] doesn't match an empty column

void splitColumns(const char* line, std::vector<std::string>& columns)
{
   const char* p = line;

   columns.clear();

   while (true)
   {
      const char* e = strchr(p, '\t');
      size_t len = e ? (size_t)(e - p) : strlen(p);

      while (len && *p == ' ')    // skip leading blanks like sscanf() does
      {
         p++;
         len--;
      }

      columns.push_back(std::string(p, len));

      if (!e)
         break;

      p = e + 1;
   }
}

//***************************************************************************
// To Int
//***************************************************************************

// the column has to be a number, followed by blanks only

int toInt(const std::string& column, int& value)
{
   const char* s = column.c_str();
   char* end {};
   long v = strtol(s, &end, 10);

   if (end == s)
      return fail;

   while (*end == ' ')
      end++;

   if (*end)
      return fail;

   value = (int)v;

   return success;
}

//***************************************************************************
// Store To Table
//***************************************************************************

int cEpisodeFile::storeToTable(cDbTable* episodeDb, cDbTable* eventsDb, const cList<cLine>* linkLines)
{
   const int maxSeasons {100};

   std::string::size_type pos {0};
   std::string compName;
   std::string lang {"de"};
   std::string ename {name};

   char shortName[100] {};
   char col1Name[100] {};
   char col2Name[100] {};
   char col3Name[100] {};
   int exColCount {0};

   const cList<cLine>* theLines = linkLines ? linkLines : lines;

   if (!theLines)
      return done;

   if (isLink())
      ename = link;

   // detect language special

   if ((pos = ename.rfind('.')) != std::string::npos)
   {
      lang = ename.substr(pos+1);

      if (lang == "de" || lang == "en" || lang == "de-en" || lang == "en-de" || lang == "at")
         ename.erase(pos);
      else
         lang = "de";
   }

   // build compressed name for episode lookup

   compName = ename;
   prepareCompressed(compName);

   if (!compName.length())
      return done;

   // delete all entry of this episode

   // episodeDb->deleteWhere("compname = '%s' and lang = '%s'", compName.c_str(), lang.c_str());

   episodeDb->getConnection()->query("update %s set %s = '%c' where %s = '%s' and %s = '%s'",
                                     episodeDb->TableName(),
                                     episodeDb->getField("STATE")->getDbName(), esDelete,
                                     episodeDb->getField("COMPNAME")->getDbName(), compName.c_str(),
                                     episodeDb->getField("LANG")->getDbName(), lang.c_str());

   episodeDb->getConnection()->queryReset();

   // parse ...

   unsigned short seasons[maxSeasons+1] {};
   int seasonNr {na};
   bool insideSeasonList {false};
   char* line {};

   memset(seasons, 0, sizeof(seasons));

   for (cLine* l = theLines->First(); l; l = theLines->Next(l))
   {
      free(line);
      line = strdup(l->Text());

      if (l->Length() < 4)
         continue;

      if (line[0] == '#')
      {
         getSpecial(line, "# SHORT", shortName, 100);
         getSpecial(line, "# EXTRACOL1", col1Name, 100, &exColCount);
         getSpecial(line, "# EXTRACOL2", col2Name, 100, &exColCount);
         getSpecial(line, "# EXTRACOL3", col3Name, 100, &exColCount);

         // parse season list:
         // # SEASONLIST
         // # 1	1	10
         // # 2	11	20
         // # 3	21	30
         // # /SEASONLIST

         if (strstr(line, "SEASONLIST"))
         {
            if (strstr(line, "/SEASONLIST"))
               insideSeasonList = false;
            else
               insideSeasonList = true;

            continue;
         }

         // is season info?

         if (insideSeasonList)
         {
            int s, v, t;

            if (!isdigit(line[2]))
            {
               tell(eloWarning, "CONSTABEL: Warning: (%s) Ignoring unexpected season line [%s], missing number at position 3", name.c_str(), line);
               continue;
            }

            if (sscanf(line, "# %d\t%d\t%d", &s, &v, &t) == 3)
            {
               if (seasonNr == na)
                  seasonNr = s;

               if (s != seasonNr)
                  tell(eloWarning, "CONSTABEL: Info: (%s) Season line [%s] not in sequence, expected season %d", name.c_str(), line, seasonNr);

               if (seasonNr > maxSeasons)
               {
                  tell(eloWarning, "CONSTABEL: Warning: (%s) Ignoring unexpected season line [%s] only %d seasons expected", name.c_str(), line, maxSeasons);
                  continue;
               }

               // store part count of the season

               seasons[seasonNr] = t-(v-1);
               seasonNr++;
            }
         }

         continue;
      }

      if (!isdigit(line[0]) || !isdigit(line[1]) || line[2] != '\t')
         continue;

      // found episode line ...

      std::string partNameComp;
      char partName[200+TB] {};
      char comment[200+TB] {};
      char ex1[250+TB] {};
      char ex2[250+TB] {};
      char ex3[250+TB] {};
      char ex[250+TB] {};

      int se {0};
      int ep {0};
      int no {0};

      // get lines like:
      //    "01<tab>1<tab>1<tab>Schatten der Vergangenheit<tab>[extcol1<tab>[extcol2<tab>[extcol3]]][<tab>#comment]<tab>"
      // an extra column may be empty or missing at the end of the line

      const int exCols {std::min(exColCount, 3)};
      char* exValues[] = { ex1, ex2, ex3 };
      std::vector<std::string> columns;

      splitColumns(line, columns);

      if (columns.size() < 4 || columns[3].empty()
          || toInt(columns[0], se) != success
          || toInt(columns[1], ep) != success
          || toInt(columns[2], no) != success)
      {
         tell(eloWarning, "CONSTABEL: Warning: (%s) Got invalid episode line [%s], expected season, episode, number and title", name.c_str(), line);
         continue;
      }

      if (columns.size() < (size_t)(4 + exCols + 1))
         columns.resize(4 + exCols + 1);              // missing columns at the end are empty

      snprintf(partName, sizeof(partName), "%s", columns[3].c_str());

      for (int i = 0; i < exCols; i++)
         snprintf(exValues[i], sizeof(ex1), "%s", columns[4 + i].c_str());   // ex1..ex3 have the same size

      snprintf(comment, sizeof(comment), "%s", columns[4 + exCols].c_str());

      partNameComp = partName;
      prepareCompressed(partNameComp);

      if (!partNameComp.length() || strcmp(partName, "n.n.") == 0)
         continue;

      episodeDb->clear();

      episodeDb->setValue("COMPNAME", compName.c_str());
      episodeDb->setValue("COMPPARTNAME", partNameComp.c_str());
      episodeDb->setValue("LANG", lang.c_str());

      bool found = episodeDb->find();

      episodeDb->clearChanged();

      episodeDb->setValue("COMBINEDCOMP", (compName + partNameComp).c_str());
      episodeDb->setValue("EPISODENAME", ename.c_str());
      episodeDb->setValue("LINK", isLink());
      episodeDb->setValue("PARTNAME", partName);
      episodeDb->setValue("SEASON", se);
      episodeDb->setValue("PART", ep);
      episodeDb->setValue("PARTS", se < maxSeasons ? seasons[se] : 0);
      episodeDb->setValue("NUMBER", no);

      // the optional columns are reset if missing in the file, otherwise
      // the values of an existing row (loaded by find()) would survive
      // after they were removed at eplists

      if (!isEmpty(shortName))
      {
         std::string comp;
         comp = shortName;
         prepareCompressed(comp);

         episodeDb->setValue("SHORTNAME", shortName);
         episodeDb->setValue("COMPSHORTNAME", comp.c_str());
      }
      else
      {
         episodeDb->getValue("SHORTNAME")->setNull();
         episodeDb->getValue("COMPSHORTNAME")->setNull();
      }

      if (!isEmpty(comment))
         episodeDb->setValue("COMMENT", comment);
      else
         episodeDb->getValue("COMMENT")->setNull();

      if (!isEmpty(ex1) && !isEmpty(col1Name))
      {
         sprintf(ex, "%.20s: %.220s", col1Name, ex1);
         episodeDb->setValue("EXTRACOL1", ex);
      }
      else
         episodeDb->getValue("EXTRACOL1")->setNull();

      if (!isEmpty(ex2) && !isEmpty(col2Name))
      {
         sprintf(ex, "%.20s: %.220s", col2Name, ex2);
         episodeDb->setValue("EXTRACOL2", ex);
      }
      else
         episodeDb->getValue("EXTRACOL2")->setNull();

      if (!isEmpty(ex3) && !isEmpty(col3Name))
      {
         sprintf(ex, "%.20s: %.220s", col3Name, ex3);
         episodeDb->setValue("EXTRACOL3", ex);
      }
      else
         episodeDb->getValue("EXTRACOL3")->setNull();

      if (!found || episodeDb->getChanges())
         episodeDb->setCharValue("STATE", esChanged);
      else
         episodeDb->setCharValue("STATE", esUnchanged);

      episodeDb->store();
   }

   free(line);

   episodeDb->deleteWhere("%s = '%s' and %s = '%s' and %s = '%c'",
                          episodeDb->getField("COMPNAME")->getDbName(), compName.c_str(),
                          episodeDb->getField("LANG")->getDbName(), lang.c_str(),
                          episodeDb->getField("STATE")->getDbName(), esDelete);

   return 0;
}
