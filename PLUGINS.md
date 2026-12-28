# Writing plugins for epgd

epgd itself knows no EPG provider, the external events are loaded by plugins. This document describes how to write one.
Real life examples are [epgdata](PLUGINS/epgd-plugin-epgdata) (part of this repository) and
[xmltv](https://github.com/Zabrimus/epgd-plugin-xmltv).

- [Basics](#basics)
- [Methods of a plugin](#methods-of-a-plugin)
- [Update cycle](#update-cycle)
- [Channels](#channels)
- [Event ids](#event-ids)
- [Storing events](#storing-events)
- [Removing outdated events](#removing-outdated-events)
- [Pictures](#pictures)
- [Configuration and stylesheets](#configuration-and-stylesheets)
- [Example](#example)

## Basics

- A plugin is a shared library named `libepgd-<name>.so`, epgd loads all of them from its plugin directory (option `-p`).
- The source belongs to `PLUGINS/epgd-plugin-<name>` below the epgd source. `make plugins` and `make install-plugins`
  include all folders there, except the ones named `*.bak`.
- The class of the plugin is derived from `Plugin` (see `epgd.h`), the library has to export a function which creates the object:

  ```cpp
  extern "C" void* EPGPluginCreator() { return new Demo(); }
  ```

- There is no stable binary interface, rebuild the plugins after each update of epgd.
- All plugins run in the main thread of epgd, one after the other. Call `obj->doShutDown()` in longer loops and stop if it returns true.

Makefile (indent the commands by tabs):

```make
EPGD_SRC ?= ../..

include $(EPGD_SRC)/Make.config

PLUGIN = demo
SOFILE = libepgd-demo.so
OBJS   = demo.o

CFLAGS += -I$(EPGD_SRC)

all: $(SOFILE)

$(SOFILE): $(OBJS)
	$(CC) -shared $(OBJS) $(LIBS) -o $@

install: $(SOFILE)
	install -D $(SOFILE) $(_PLGDEST)/

clean:
	@-rm -f $(OBJS) *.so

demo.o: demo.c $(EPGD_SRC)/epgd.h $(EPGD_SRC)/epgdconfig.h
```

The line `PLUGIN = ...` is needed, `make install-plugins` skips folders without it. Usually `install` also copies the
stylesheets to `$(CONFDEST)`, see the Makefile of epgdata.

## Methods of a plugin

| method | required | purpose |
|--------|:--------:|---------|
| `getSource()` | yes | unique name of the source, at most 10 characters. Used in the `channelmap.conf`, the `epgd.conf` and the database |
| `atConfigItem(name, value)` | yes | called for each line `<source>.<name> = <value>` of the `epgd.conf`, returns `fail` for unknown names |
| `ready()` | yes | returns `yes` if the plugin is configured and has channels, otherwise it is skipped |
| `processDay(day, fullupdate, stat)` | yes | load the events of one day (0 is today) |
| `getPicture(imagename, fileRef, data)` | yes | load a picture to `data`, returns its size or 0 |
| `init(obj, utf8)` | | called once, call `Plugin::init()` first. The place to load the stylesheet |
| `initDb()` / `exitDb()` | | prepare / delete the database statements, called again after a reconnect to the database |
| `cleanupBefore()` / `cleanupAfter()` | | called before / after the update |
| `hasSource(source)` | | only if the plugin handles more than one source |
| `fsNameOfPicture(imagename)` | | file name of a picture, the caller frees the result. The default replaces the special characters |

`obj` is the pointer to epgd. It provides the database tables (`obj->eventsDb`, `obj->mapDb`, `obj->fileDb`, ...), the
`obj->connection` and helpers like `downloadFile()`, `transformXml()`, `storeToFs()` and `loadFromFs()`.

Optionally the library can export the channel list of the provider (external id -> name, UTF-8). epgd calls it at most once
a day, the web interface offers the channels at the channel configuration:

```cpp
extern "C" int EPGPluginChannels(Plugin* plugin, std::map<std::string,std::string>& channels);
```

## Update cycle

1. cleanup of ended events
2. `cleanupBefore()` of all plugins
3. `processDay()` for each day, for each day all plugins
4. merge of the external events with the DVB events
5. `getPicture()` for each missing picture
6. `cleanupAfter()` of all plugins

Plugins which get all days at once do the work at day 0 and return `success` for the others.

## Channels

The table `channelmap` (`obj->mapDb`) contains the lines of the `channelmap.conf`. Relevant for a plugin are the rows with
its `SOURCE`:

| field | content |
|-------|---------|
| `EXTERNALID` | channel id of the provider, at most 50 characters |
| `CHANNELID` | channel id of the VDR. The same `EXTERNALID` can be mapped to several channels, store the event for each of them |
| `MERGE` | role of the provider, see [EPG Merge](README.md#epg-merge) |
| `MERGESP` | the DVB events are merged up to this time |

## Event ids

Never use the id of the provider as event id. The pictures are stored by event id only, so the ids have to be unique
over **all** sources. epgd takes care of this:

```cpp
tEventId id = obj->getEventId(getSource(), origId);

if (!id)
   continue;    // skip this event
```

- Each source gets its own range of ids. It is assigned with the first event and stored in the database, so the ids remain
  the same after a restart. The plugin doesn't need to know any range or offset.
- `origId` is the numeric id of the provider. **It has to be unique over all channels of the provider**, epgd only separates the
  sources, not the channels. If two channels use the same id for different events, these events share their pictures.
  If the ids of the provider are only unique per channel, build one which includes the channel (see below).
- `origId` has to be the same at each run, otherwise the event is stored again with a new id and timers lose their event.
- The ranges have a size of 500,000,000. Larger ids are allowed, epgd uses the remainder. This is no problem for consecutive ids
  or hash values.
- 0 is returned for `origId` 0, on database errors and if all ranges (8) are in use.

**The provider has no numeric id, or it is only unique per channel?** Build one from the channel id of the provider and the start time (unix timestamp).
Use a fixed algorithm, the result of `std::hash` may differ between compiler versions. Don't include the title,
otherwise each correction results in a new event.

```cpp
static uint64_t createKey(const std::string& extid, time_t start)
{
   const std::string key = extid + "-" + std::to_string(start);
   uint64_t hash = 14695981039346656037ULL;      // FNV-1a

   for (unsigned char c : key)
   {
      hash ^= c;
      hash *= 1099511628211ULL;
   }

   return hash;
}
```

If a plugin doesn't use `getEventId()` and its ids conflict with another source, epgd reports
`Event id ... of source ... is already used by source ...` in the log.

## Storing events

Per event, the order is important (see `storeEvent()` of the [example](#example)):

1. `clear()` the row, set `EVENTID` and `CHANNELID` and look for the event with `find()`
2. set `SOURCE` and `FILEREF`
3. call `obj->parseEvent()` with the XML node of the event
4. set the state (`UPDFLG`) and `insert()` or `update()` the row

`parseEvent()` stores each child element of the node to the field with the same name, the fields are listed at the
table `events` in [configs/epg.dat](configs/epg.dat). Required are `title`, `starttime` (unix timestamp) and
`duration` (seconds). Unknown elements are ignored with a message in the log, so remove them by the stylesheet.

```xml
<event id="4711">
   <title>Tagesschau</title>
   <starttime>1799176500</starttime>
   <duration>900</duration>
   <shorttext>...</shorttext>
   <longdescription>...</longdescription>
   <images>4711_1,4711_2</images>
   <imagetype>jpg</imagetype>
</event>
```

State of a new event:

| condition | `UPDFLG` |
|-----------|----------|
| start time up to `MERGESP` | `cEventState::usInactive`, the merge decides |
| later, `MERGE` > 1 | `cEventState::usMergeSpare` |
| later, else | `cEventState::usActive` |

Don't change the state of an existing event, except it was deleted (`DELFLG` is `Y` or `UPDFLG` is `D`). Otherwise the result
of the merge gets lost.

## Removing outdated events

Events which are no longer delivered have to be marked as deleted by the plugin. This is done by the table `fileref`
(`obj->fileDb`), it contains one row for each loaded file:

| field | content |
|-------|---------|
| `NAME` | name of the file, e.g. date and channel |
| `SOURCE` | the source |
| `EXTERNALID` | channel id of the provider |
| `TAG` | hash or ETag, to detect changes and to skip unchanged files |
| `FILEREF` | `<name>-<tag>`, thus it changes with the content |

Each event has the `FILEREF` of the file it was loaded from. If a file has changed its row gets the new `FILEREF`, and the
events which are still contained too. All others still have the old one, `cleanupAfter()` marks them as deleted:

```sql
update events set updflg = ..., delflg = 'Y', updsp = unix_timestamp()
   where source = 'demo'
     and (source, fileref) not in (select source, fileref from fileref)
```

- Never delete the rows of the table `events`, the VDRs would not notice it.
- Include the content (`TAG`) in the `FILEREF`. If it doesn't change, removed events remain in the EPG.
- The plugin has to delete the `fileref` rows of past days itself. Wait one day, the last events run past midnight.

## Pictures

- `<images>` contains the comma separated names of the pictures without extension, `<imagetype>` the extension.
- epgd calls `getPicture()` with `<image>.<imagetype>` for each picture which isn't stored yet, limited by the
  settings of the web interface. Load it by `obj->downloadFile()` and return the size, or 0 if there is none.
- Without pictures return 0 and omit both elements.

## Configuration and stylesheets

- The options of the plugin are part of the `epgd.conf`, e.g. `demo.url = https://...`. Deliver an example at `configs/epgd.conf`.
- `loadXSLT(getSource(), confDir, utf8)` loads `<source>-utf-8.xsl` or `<source>-iso-8859-1.xsl` from the
  configuration directory. `obj->transformXml()` converts the data of the provider to the format above.
- Use `EpgdConfig.cachePath` for temporary files.

## Example

A complete plugin for a provider which delivers one XML file per channel and day. The stylesheet has to create a root element
with the `<event>` nodes described above.

```cpp
#include <map>
#include <string>

#include "epgd.h"

class Demo : public Plugin
{
   public:

      ~Demo() override
      {
         exitDb();

         if (stylesheet)
            xsltFreeStylesheet(stylesheet);
      }

      const char* getSource() override { return "demo"; }

      int init(cEpgd* aObject, int aUtf8) override;
      int initDb() override;
      int exitDb() override;
      int atConfigItem(const char* Name, const char* Value) override;
      int ready() override;
      int processDay(int day, int fullupdate, Statistic* stat) override;
      int cleanupAfter() override;
      int getPicture(const char*, const char*, MemoryStruct*) override { return 0; }

   private:

      struct Channel
      {
         std::string channelId;
         long merge;
         time_t mergesp;
      };

      typedef std::multimap<std::string,Channel> Channels;      // by external id

      int loadChannels(Channels& channels);
      int processFile(MemoryStruct* data, const char* fileRef, const std::string& extid, const Channels& channels);
      void storeEvent(xmlNodePtr node, tEventId id, const char* fileRef, const Channel& channel);

      std::string url;
      xsltStylesheetPtr stylesheet {};
      cDbStatement* selectChannels {};
      cDbStatement* markOldEvents {};
};

int Demo::init(cEpgd* aObject, int aUtf8)
{
   Plugin::init(aObject, aUtf8);
   stylesheet = loadXSLT(getSource(), confDir, utf8);

   return done;
}

int Demo::atConfigItem(const char* Name, const char* Value)
{
   if (strcasecmp(Name, "Url") != 0)
      return fail;

   url = Value;

   return success;
}

int Demo::initDb()
{
   int status {success};

   selectChannels = new cDbStatement(obj->mapDb);

   selectChannels->build("select ");
   selectChannels->bind("EXTERNALID", cDBS::bndOut);
   selectChannels->bind("CHANNELID", cDBS::bndOut, ", ");
   selectChannels->bind("MERGE", cDBS::bndOut, ", ");
   selectChannels->bind("MERGESP", cDBS::bndOut, ", ");
   selectChannels->build(" from %s where ", obj->mapDb->TableName());
   selectChannels->bind("SOURCE", cDBS::bndIn | cDBS::bndSet);

   status += selectChannels->prepare();

   markOldEvents = new cDbStatement(obj->eventsDb);

   markOldEvents->build("update %s set ", obj->eventsDb->TableName());
   markOldEvents->build("updflg = case when updflg in (%s) then 'D' else updflg end, ", cEventState::getDeletable());
   markOldEvents->build("delflg = 'Y', updsp = unix_timestamp()");
   markOldEvents->build(" where source = '%s'", getSource());
   markOldEvents->build(" and (source, fileref) not in (select source, fileref from fileref)");

   status += markOldEvents->prepare();

   return status;
}

int Demo::exitDb()
{
   delete selectChannels;   selectChannels = nullptr;
   delete markOldEvents;    markOldEvents = nullptr;

   return done;
}

int Demo::ready()
{
   Channels channels;

   return !url.empty() && stylesheet && loadChannels(channels) == success && !channels.empty();
}

int Demo::loadChannels(Channels& channels)
{
   if (!selectChannels)
      return fail;

   obj->mapDb->clear();
   obj->mapDb->setValue("SOURCE", getSource());

   for (int f = selectChannels->find(); f; f = selectChannels->fetch())
      channels.insert({ obj->mapDb->getStrValue("EXTERNALID"),
                        { obj->mapDb->getStrValue("CHANNELID"), obj->mapDb->getIntValue("MERGE"), obj->mapDb->getIntValue("MERGESP") } });

   selectChannels->freeResult();

   return success;
}

int Demo::processDay(int day, int fullupdate, Statistic* stat)
{
   Channels channels;
   char date[20];
   struct tm tm;
   time_t t = time(0) + day * tmeSecondsPerDay;

   localtime_r(&t, &tm);
   strftime(date, sizeof(date), "%Y%m%d", &tm);

   if (loadChannels(channels) != success)
      return fail;

   // once per external id

   for (auto it = channels.begin(); it != channels.end() && !obj->doShutDown(); it = channels.upper_bound(it->first))
   {
      const std::string extid = it->first;
      const std::string name = std::string(date) + "-" + extid;
      MemoryStruct data;
      md5Buf md5 {};
      int size {0};

      if (obj->downloadFile((url + "/" + name + ".xml").c_str(), size, &data) != success || data.isEmpty())
         continue;

      createMd5(std::string(data.memory, data.size).c_str(), md5);

      // skip unchanged files

      obj->fileDb->clear();
      obj->fileDb->setValue("NAME", name.c_str());
      obj->fileDb->setValue("SOURCE", getSource());

      bool unchanged = obj->fileDb->find() && obj->fileDb->hasValue("TAG", md5);
      obj->fileDb->reset();

      if (unchanged && !fullupdate)
      {
         stat->nonUpdates++;
         continue;
      }

      stat->bytes += data.size;
      stat->files++;

      const std::string fileRef = name + "-" + md5;

      obj->connection->startTransaction();

      if (processFile(&data, fileRef.c_str(), extid, channels) == success)
      {
         obj->fileDb->clear();
         obj->fileDb->setValue("NAME", name.c_str());
         obj->fileDb->setValue("SOURCE", getSource());
         obj->fileDb->setValue("EXTERNALID", extid.c_str());
         obj->fileDb->setValue("TAG", md5);
         obj->fileDb->setValue("FILEREF", fileRef.c_str());
         obj->fileDb->store();
      }
      else
      {
         stat->rejected++;
      }

      obj->connection->commit();

      if (!obj->dbConnected())
         return fail;
   }

   return success;
}

int Demo::processFile(MemoryStruct* data, const char* fileRef, const std::string& extid, const Channels& channels)
{
   xmlDocPtr doc = obj->transformXml(data->memory, data->size, stylesheet, fileRef);
   xmlNodePtr root = doc ? xmlDocGetRootElement(doc) : nullptr;

   if (!root)
   {
      xmlFreeDoc(doc);
      return fail;
   }

   for (xmlNodePtr node = root->children; node && obj->dbConnected(); node = node->next)
   {
      if (node->type != XML_ELEMENT_NODE || strcmp((const char*)node->name, "event") != 0)
         continue;

      char* prop = (char*)xmlGetProp(node, (const xmlChar*)"id");
      tEventId id = prop ? obj->getEventId(getSource(), strtoull(prop, nullptr, 10)) : 0;
      xmlFree(prop);

      if (!id)
         continue;

      auto range = channels.equal_range(extid);

      for (auto it = range.first; it != range.second; ++it)
         storeEvent(node, id, fileRef, it->second);
   }

   xmlFreeDoc(doc);

   return success;
}

void Demo::storeEvent(xmlNodePtr node, tEventId id, const char* fileRef, const Channel& channel)
{
   cDbTable* events = obj->eventsDb;

   events->clear();
   events->setBigintValue("EVENTID", id);
   events->setValue("CHANNELID", channel.channelId.c_str());

   bool exists = events->find();

   events->setValue("SOURCE", getSource());
   events->setValue("FILEREF", fileRef);

   obj->parseEvent(events->getRow(), node);

   char state = events->getIntValue("STARTTIME") <= channel.mergesp ? cEventState::usInactive
      : channel.merge > 1 ? cEventState::usMergeSpare : cEventState::usActive;

   if (!exists)
   {
      events->setValue("VERSION", 0xFF);
      events->setValue("TABLEID", 0L);
      events->setValue("USEID", 0L);
      events->setCharValue("UPDFLG", state);
      events->insert();
   }
   else
   {
      if (events->hasValue("DELFLG", "Y"))
         events->setValue("DELFLG", "N");

      if (events->hasValue("UPDFLG", "D"))
         events->setCharValue("UPDFLG", state);

      events->update();
   }

   events->reset();
}

int Demo::cleanupAfter()
{
   char date[20];
   struct tm tm;
   time_t t = time(0) - tmeSecondsPerDay;

   localtime_r(&t, &tm);
   strftime(date, sizeof(date), "%Y%m%d", &tm);

   obj->fileDb->deleteWhere("source = '%s' and substr(name, 1, 8) < '%s'", getSource(), date);

   return markOldEvents->execute();
}

extern "C" void* EPGPluginCreator() { return new Demo(); }
```
