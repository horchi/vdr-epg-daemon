/*
 * parameters.h
 *
 * See the README file for copyright information and how to reach the author.
 *
 */

#pragma once

#include "db.h"

//***************************************************************************
// Parameters
//***************************************************************************

class cParameters
{
   public:

      enum Type
      {
         ptNum,
         ptTime,     // unix time
         ptBool,
         ptAscii,
         ptBitMask,
      };

      struct Parameter
      {
         const char* owner;
         const char* name;
         int type;
         const char* def;
         const char* regexp;
         int readonly;
         int visible;
         int admin {no};        // only changeable with the admin right
      };

      cParameters();

      int initDb(cDbConnection* connection);
      int exitDb();

      int hasParameter(const char* owner, const char* name);
      int getParameter(const char* owner, const char* name)   { return getParameter(owner, name, nullptr, 0); }
      int getParameter(const char* owner, const char* name, char* value, size_t size);   // size of the buffer
      int getParameter(const char* owner, const char* name, long int& value);
      int setParameter(const char* owner, const char* name, const char* value);
      int setParameter(const char* owner, const char* name, long int value);

   protected:

      cDbTable* parametersDb;
      cDbStatement* selectParameters;

      static Parameter parameters[];
      static Parameter* getDefinition(const char* owner, const char* name);
};
