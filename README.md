# epgd

This daemon is used to download EPG data from the internet and manage it in a MariaDB database.

| | |
|---|---|
| C++/SQL | Jörg Wendel (vdr at jwendel dot de) |
| SQL/Procedures | Christian Kaiser |
| Documentation | Ingo Prochaska |

- Homepage: https://github.com/horchi/vdr-epg-daemon
- Source code: https://github.com/horchi/vdr-epg-daemon.git

This software is released under the GPL, version 2 (see [COPYING](COPYING)).
Additionally, compiling, linking, and/or using the OpenSSL toolkit in
conjunction with this software is allowed.

## Contents

- [Description](#description)
- [EPG Merge](#epg-merge)
- [VPS](#vps)
- [Get the source from git](#get-the-source-from-git)
- [Requirements](#requirements)
- [MariaDB Setup](#mariadb-setup)
- [epgd Installation](#epgd-installation)
- [epgd Update](#epgd-update)
- [Backup](#backup)
- [Starting epgd and init scripts](#starting-epgd-and-init-scripts)
- [epgd Configuration](#epgd-configuration)
- [Access from outside / login](#access-from-outside--login)
- [Central channel list](#central-channel-list)
- [Streaming in the browser (recordings and live TV)](#streaming-in-the-browser-recordings-and-live-tv)
- [Hints / Pitfalls](#hints--pitfalls)
- [MariaDB Hints](#mariadb-hints)
- [Considerations](#considerations)
- [HOWTOs](#howtos)

## Description

epgd is part of the double team epgd+epg2vdr to effectively retrieve, store and import EPG data to VDR.
It is designed to handle large amounts of data and pictures in a distributed environment with one
EPG server and many possible VDR clients - therefore it relies on MariaDB.

Though it is possible to use epgd alone with MariaDB it only makes sense to use it as backend to the
VDR plugin epg2vdr. That being said you need to install, setup and configure MariaDB, epgd and epg2vdr
in order to get a working environment.

## EPG Merge

The DVB and external events will be merged for the next 72 hours. DVB EPG is the main event provider which will
be enhanced by the external EPG and series data from constabel.net.
If events can be merged, just start time, duration and VPS flag of the DVB event will be used
from the external provider. The epgd can mix events with up to 20 minutes difference of the start time
depending on title and duration. If DVB and external EPG can't be merged (due to late program changes or similar),
the DVB event will be placed in your EPG to avoid wrong events.

Due to the EPG merge the x-components delivered by DVB are also available. Notice that they can only be handled for
DVB and merged events, not for events which are only provided by the external source.

The merge behavior is configured in the `channelmap.conf` by the `<merge>` value of each line. It defines the
role of the provider on this channel (it is no alias of a provider, each provider can get any role on each channel):

| merge | role |
|:-----:|------|
| 0 | no merge with the DVB events for this channel |
| 1 | leading provider (default), its events are merged with the DVB events |
| 2 | fall-back, hold in background and used if the merge 1 provider delivers poor data (no matching event, no picture, ...) |
| 3 | like 2, additionally the pictures of this provider replace the pictures of the matching event of the leading provider (same channel, start time ±60 seconds, similar duration) - e.g. to combine the texts of one provider with the better pictures of another one |

Example - texts from tvm, pictures from a second provider `xyz`:

```
tvm:1     = S19.2E-1-1019-10301   // merge 1 (default)
xyz:373:3 = S19.2E-1-1019-10301   // fall-back + picture donor
```

> **Notice:** changing the merge value of a line removes and reloads the events of this provider for the channel.

## VPS

Timers can be controlled by VPS, the recording then follows the actual start and end of the broadcast. This needs
epg2vdr >= 1.2.33 on each VDR which records, and a station which transmits the VPS time **and** the running status.

- The VPS time is taken from the DVB event, therefore it is available only for DVB and merged events.
- VPS is set per timer or per search timer.
- A timer whose event has no VPS time yet (e.g. not merged up to now) is a normal timer with the margins of the VDR.
  epg2vdr switches it to VPS as soon as the VPS time is available. Repeating timers are not switched.
- With VPS the timer starts at the VPS time, the margins of the VDR are not used.

VPS can be enabled per channel by the `<vps>` value of the `channelmap.conf`, or in the web interface at the EPG sources
of the channel. It is sufficient to set it for one source of the channel:

```
tvm:1:1:1 = S19.2E-1-1019-10301   // merge 1, VPS on
```

| new timer | behavior if VPS is enabled for the channel |
|-----------|--------------------------------------------|
| by a search timer | always with VPS, even if it's not set for the search timer |
| web interface, by an event | VPS is preselected, the selection in the dialog counts |
| OSD menu of epg2vdr | created with VPS, can be switched off by editing the timer |

Existing timers, switch timers and timers without an event are not affected.

> **Notice:** if a station transmits VPS times but no (or a wrong) running status, a VPS timer does **not** record.
> Check it before you enable VPS for a channel, epg2vdr logs the changes of the running status for events with a timer
> (`VPS, running status of event ... changed from 0 to 4`, 4 = running).

## Get the source from git

Get the source - probably done, when you are reading this locally:

```sh
git clone https://github.com/horchi/vdr-epg-daemon.git
```

Update the source:

```sh
cd /to/your/source/epgd
git pull
```

Throw away local changes and update to the latest source:

```sh
cd /to/your/source/epgd
git checkout -f master
git reset --hard
git pull
```

## Requirements

- libarchive-dev
- libcurl 7.10+
- libxslt 1.1.24+
- libxml2
- libmariadb >= 10.x
- libz
- libssl-dev
- uuid uuid-dev
- libjansson4 libjansson-dev
- libmicrohttpd libmicrohttpd-dev (epghttpd)
- libimlib2 libimlib2-dev (epghttpd)
- libjpeg libjpeg-dev (epghttpd)
- python libpython libpython-dev python-dev
- mailutils (deinstall heirloom-mailx) **!!**
- libsystemd-daemon-dev (if you like to use the systemd status interface)
  - Debian previous to 'sid' maybe libsystemd-dev?
- ffmpeg (incl. ffprobe, with libx264) (epghttpd, optional, only at runtime)
  - needed to play recordings and live TV in the browser, see [Streaming in the browser](#streaming-in-the-browser-recordings-and-live-tv)
- VAAPI driver, e.g. i965-va-driver or intel-media-va-driver (epghttpd, optional, only at runtime)
  - encoding of the browser streams by the GPU instead of the CPU

### Example for Ubuntu (21.10)

- libarchive12, libarchive-dev
- libz, libz-dev
- libssl-dev
- libcurl4-nss-dev (or libcurl3-nss-dev)
- libxslt1.1 libxslt1-dev libxml2 libxml2-dev
- libmariadb-dev mariadb-common
- libjpeg62-dev libjpeg62
- uuid uuid-dev
- libjansson4 libjansson-dev
- libmicrohttpd libmicrohttpd-dev (epghttpd)
- libimlib2 libimlib2-dev (epghttpd)
- libjpeg libjpeg-dev (epghttpd)
- python libpython libpython-dev python-dev
- mailutils (deinstall heirloom-mailx) **!!**
- libsystemd-daemon-dev (if you like to use the systemd status interface)
- ffmpeg (epghttpd, optional, recordings and live TV in the browser)
- i965-va-driver / intel-media-va-driver (epghttpd, optional, GPU encoding of the browser streams)

## MariaDB Setup

You need a running MariaDB database.
Consult the manual of your Linux flavour how to install and configure MariaDB.
Remember to put your DB files in a large enough filesystem: with many channels,
many prefetched days and many pictures you will easily need 3 or more GB of disk space.
When MariaDB is up and running you need to prepare the database and
access rights for use with epgd.

Login as root:

```sh
mysql -u root -p
```

```sql
CREATE DATABASE epg2vdr charset utf8;
CREATE USER 'epg2vdr'@'%' IDENTIFIED BY 'epg';
GRANT ALL PRIVILEGES ON epg2vdr.* TO 'epg2vdr'@'%';
GRANT ALL PRIVILEGES ON epg2vdr.* TO 'epg2vdr'@'localhost' IDENTIFIED BY 'epg';
FLUSH PRIVILEGES;
```

- Make sure the database character set (`character_set_database`) is set to latin1,
  otherwise the index size will be exceeded. You can adjust the client and session
  character sets as you like.

- Adjust the bind address in your `my.cnf` (mostly found below `/etc/mysql/`):

  ```ini
  bind-address = 127.0.0.1
  ```

  Set it to the address where the MariaDB server should listen on - or comment it out if it should listen on all interfaces.

- Switch off binary logging: comment out the line starting with `log_bin` in your `my.cnf`.

### Login as epg2vdr

```sh
mysql -u epg2vdr -pepg -Depg2vdr
# or remote
mysql -u epg2vdr -pepg -Depg2vdr -h <host>
```

If you have problems with setting up and granting access rights to your epg2vdr
read [MariaDB Hints](#mariadb-hints) near the end of this file.

Show all users:

```sql
use mysql
SELECT * FROM user;
```

### Possible create index problems

If you get this error on epgd start while epgd is creating indexes and tables:

```
Index column size too large. The maximum column size is 767 bytes
```

Make sure the server character set is set to latin1 (`character-set-server = latin1`).
Remove all other collations from your MariaDB config.
We use UTF-8 only on client side!

## epgd Installation

epgd is source distributed only. So you have to build your binary and make some
adjustments to your system. We try to help with some stuff in the `contrib` directory,
it's not a bad idea to learn something about your Linux's init system and init scripts.

- Unpack
- Modify `Make.config` (`BINDEST`, `PLGDEST` and `INIT_SYSTEM`) to meet your local system's requirements
- Call `make`
- Call `make plugins` (to exclude a plugin rename its folder in `./PLUGINS` to `<name>.bak`)
- Call `make install`
- Call `make install-plugins`
- Create directory `/etc/epgd`
- `cp configs/* /etc/epgd`
- Merge(\*) the config parts of the epgd plugins (`./PLUGINS/*/configs`) to `/etc/epgd`
  - merge `/etc/epgd/channelmap.conf` and `/etc/epgd/epgd.conf`
  - copy `./PLUGINS/*/configs/*.xsl` to `/etc/epgd`
- Modify the config (`/etc/epgd/channelmap.conf` and `/etc/epgd/epgd.conf`) to your needs
- Create the database (see [MariaDB Setup](#mariadb-setup))
- Install epglv - the lib is installed by `make install`, the functions are installed
  as described in [epglv/README](epglv/README)
- Start epgd (see [Starting epgd](#starting-epgd-and-init-scripts))

(\*) If you don't know how to merge you can start off with

```sh
cat ./PLUGINS/*/configs/channelmap.conf >> /etc/epgd/channelmap.conf
cat ./PLUGINS/*/configs/epgd.conf >> /etc/epgd/epgd.conf
```

This is only true if you use all plugins. If you use only one of them replace `*` with the plugin you use.

Look carefully through your generated files!

How to write a plugin for another EPG provider is described in [PLUGINS.md](PLUGINS.md).

## epgd Update

If a table alter is required, the epgd alters and creates the tables automatically after start (if the new, modified
`epg.dat` is installed in the config directory). Therefore always start the epgd before starting the epghttpd and the
VDR after an update. Please be patient, the alter can take some time depending on the size of the table!

If the DB-API version changed (see `HISTORY.h`) all VDRs need the matching version of the epg2vdr plugin, older ones
refuse the database (no EPG and no timers) until they are updated. epgd 1.4.33 needs epg2vdr >= 1.2.29.

Databases of an epgd older than 1.3.1 have to be migrated by epgd 1.4.32 first, start it once before the update.

## Backup

```
epgd-backup [-a] [-d] [<directory>]
```

The backup is written to `<directory>` (default: the current directory), with `-d` into a sub directory per day
(`<directory>/YYYYMMDD`). The table dumps are placed in `dumps/`, beside them `config.tgz` with `/etc/epgd`.
By default only the tables with user data are saved (parameters, users, timers, search timers, central channel list),
all others are filled again by epgd and the VDRs. With `-a` all tables are saved.
The database login can be changed by the environment variables `EPGDB`, `EPGDB_USER` and `MYSQL_PWD`.

Restore a table (stop epgd and epghttpd before):

```
zcat dumps/users-dump.sql.gz | mysql -u epg2vdr -p epg2vdr
```

## Starting epgd and init scripts

There are many ways to start epgd. For a first try or debugging sessions you may want to start it simply by typing
at the root command prompt (paths have to be adjusted according to your changes to `BINDEST` and `PLGDEST` in `Make.config`):

```sh
export LANG="de_DE.UTF-8"
ulimit -c unlimited   # so you can torture the developers with back traces
/usr/local/bin/epgd -n -p /usr/local/lib/epgd/plugins
```

epgd is configured in `/etc/epgd/epgd.conf`. But you can overwrite the following options on the command line:

| Option | Description |
|---|---|
| `-n` | don't daemonize |
| `-t` | log to stdout |
| `-c <config-dir>` | use config in `<config-dir>` |
| `-p <plugin-dir>` | load plugins from `<plugin-dir>` |
| `-l <log-level>` | set log level |

For production use you should start epgd after network and MariaDB services via your init system. Some start scripts
have been put to `./contrib`, hopefully serving your needs (or at least giving you an idea of how to proceed).

## epgd Configuration

Only the settings needed to start (database, web server, views, plugins) are part of the `epgd.conf`. All others are edited in the
web interface (*Einstellungen → System*): EPG update, pictures, series, scraper and network device. epgd imports their values from an
existing `epgd.conf` once at the first start, afterwards these entries are ignored and can be removed: `UpdateTime`, `CheckInitial`,
`DaysInAdvance`, `DaysToUpdate`, `XmlStoreToFs`, `UpdateThreshold`, `GetEPGImages`, `MaxImagesPerEvent`, `SeriesEnabled`, `SeriesUrl`, `SeriesPort`, `SeriesMail`,
`SeriesStoreToFs`, `ScrapEpg`, `ScrapRecordings`, `ScrapMovieDbApiKey`, `NetDevice`.

| Parameter | Default | Description |
|---|---|---|
| `DbHost` | localhost | IP/name of the MariaDB server host |
| `DbPort` | 3306 | port of the MariaDB server |
| `DbName` | epg2vdr | name of the database |
| `DbUser` | epg2vdr | database user |
| `DbPass` | epg | database password |
| `HttpDevice` | all devices | epghttpd listens on this device |
| `CachePath` | /var/cache/epgd | path to the cache of the XML files and other downloaded files, overwritten by the parameter `cachePath` of the web interface (*Einstellungen → System*) if set there |
| `EpgView` | eventsview.sql | use this if you want to design your own view for detailed EPG views and the live plugin - `eventsview.sql` can be overwritten on updates, so use a different name |
| `EpgViewWeb` | eventsviewplain.sql | use this if you want to design your own view for detailed EPG views in the WebIF - `eventsviewplain.sql` can be overwritten on updates, so use a different name |
| `HttpProxy` | | HTTP proxy, only used by the sngtv plugin |
| `UserName` | | username of your proxy |
| `Password` | | password of your proxy |

The web files are installed to `HTTPDEST` (see `Make.config`, default `/var/epgd/www`), epghttpd looks for them there by
default. Start it with `-w <www-dir>` to use another directory. The directory of the channel logos is set in the web
interface (*Einstellungen → System*), by default it is `channellogos` below the web files.

If you are using some kind of pattern driven logfile parsing software like logchecker you may want to use
`./contrib/epgd.ignore`.

## Access from outside / login

**Important:** the login of the web interface (`needLogin`) is switched off by default. Without it, everyone who can reach
the port of epghttpd (default 9999) has access to timers, recordings and most of the settings. This is only acceptable in a trusted
home network.

Users and their rights, the login requirement, the scripts (mail, start of a VDR) and the directories can only be changed
by a user with the admin right, even if the login is switched off. Create the first admin on the host of the epghttpd:

```sh
epghttpd -c /etc/epgd -A <user>
```

An existing user gets the admin right (password and other rights are kept, an inactive user is activated), a missing user is
created with all rights. Nothing else is changed and no daemon is started. Users already logged in have to login again.

Before you make the service accessible from outside (port forwarding, reverse proxy, ...):

- Create an admin (see above) and the other users (*Einstellungen → Benutzer*) with strong passwords and switch on *Login erforderlich*
  (*Einstellungen → System*)
- Grant the right to edit the configuration only to users you trust completely
- Use an encrypted connection (`HttpTls = 1` in the `epgd.conf` with `server.key` and `server.pem` in the config
  directory, or a reverse proxy with https), otherwise the login is transferred in plain text

Safer than a port forwarding is the access by a VPN.

## Central channel list

The channels and groups of all VDRs can be maintained in the web interface (*Einstellungen → Kanäle*) and are applied by
the epg2vdr plugin, there is no need to edit the `channels.conf` of each VDR.

- All VDRs need epg2vdr >= 1.2.29.
- The list is taken once from the master VDR (the one with the active EPG handler), from then on the list in the
  database is the original.
- New channels and changed tuning data can be imported from [channelpedia](https://channelpedia.yavdr.com). To get
  EPG by epgd assign the EPG sources to new channels.
- The EPG sources of the channels (`channelmap.conf`) can be edited there too, channels without a source are marked. Only
  the lines of the changed channels are touched, the previous version is kept as `channelmap.conf.bak`. The epgd reloads
  the file and the events of the changed sources immediately.
- The lines of channels removed from the list are commented out with `//- ` in the `channelmap.conf` and activated again
  when the channel comes back.
- Saving releases the list. What a VDR does with it is selected per VDR (*Einstellungen → VDRs*), by default nothing:
  - add missing channels and update existing ones (only channels of a source the VDR can receive; names, PIDs and
    transponders are not touched as far as VDR maintains them itself, see the VDR setup option *Update channels*)
  - sort the channels like the list, all others are moved to the group *Lokal* at the end
  - delete channels which are not in the list (never channels in use, e.g. by a timer; if it would be more than a quarter
    of the channels it has to be confirmed in the web interface)
- Running VDRs apply it immediately, all others at the next start.
- Before each change the plugin stores the old list beside the `channels.conf` of the VDR as
  `channels.conf.epg2vdr.bak`, the previous backup is kept as `channels.conf.epg2vdr.bak.1`.
- VDR should not add channels by itself (*Update channels* at most *names and PIDs*).

## Streaming in the browser (recordings and live TV)

The web interface (epghttpd) plays recordings and live TV in the browser, also on iPhone / iPad.
ffmpeg on the epgd host converts the video to HLS (segments below `/var/tmp/epghttpd-hls`, see `hlsPath`),
the browsers play it with hls.js or natively (Safari / iOS).

- **Recordings:** button *Im Browser abspielen* in the event details of a recording.
  The video directory of the VDR must be accessible on the epgd host (local or NFS).

- **Live TV:** button *Live* at running events (event details, tiles of the program page, info panel
  of the timeline), 30 minutes timeshift. Needs the plugin streamdev-server on a VDR with its
  HTTP server enabled (default port 3000) and the epgd host allowed in `streamdevhosts.conf`.
  The VTP protocol (port 2004) of the streamdev clients can't be used by ffmpeg.
  Enable the HTTP server in the plugin setup (OSD, effective at once) or in the `setup.conf` while
  VDR is stopped (VDR writes the `setup.conf` back on exit):

  ```
  streamdev-server.StartHTTPServer = 1
  ```

  Each live stream needs a tuner of the VDR like a streamdev client. A stream ends at once when the
  player is closed and 30 seconds after the last request of the browser (connection lost).

- Both need the user right *Aufnahmen* (recordings).

**Video:** progressive H.264 with IDR frames (e.g. 720p) is copied; 1080i (deinterlaced), MPEG-2 (SD) and
H.264 without IDR frames (e.g. Das Erste HD, phoenix HD - the browsers can't decode their segments)
are encoded, audio always to AAC. UHD (H.265) isn't supported.
Encoding by the GPU via VAAPI needs a few percent of a CPU core for a 1080i stream, libx264 one or
two cores.

### Parameters (web interface, *Einstellungen → System*)

- **`liveStreamUrl`** (default empty = live TV off)\
  URL of the HTTP server of streamdev-server, the channel id is appended (or replaces the
  placeholder `{channelid}`), e.g. `http://vdr:3000/TS/`\
  Preset: as long as the parameter was never stored, epghttpd checks the attached VDRs at start
  (and then every 5 minutes) for port 3000 and stores the URL of the first one answering.
  A value stored by the user (also an empty one) is never changed.

- **`streamEncoder`** (default `auto`)
  - `auto` - VAAPI if a short test encode at the first use works, else libx264
  - `vaapi` - GPU (first render node `/dev/dri/renderD*`)
  - `x264` - CPU

  The web interface offers only the encoders working on the epgd host.

- **`streamX264Preset`** (default `veryfast`)\
  `ultrafast`, `superfast`, `veryfast`, `faster`, `fast` or `medium` (libx264 only),
  a faster preset needs less CPU at a higher bitrate

- **`hlsPath`** (default empty = `/var/tmp/epghttpd-hls`)\
  directory for the segments of the running streams

- **`streamMaxHeight`** (default 0 = keep)\
  scale the encoded video down to this height (1080, 720, 576, 540, 480 or 360),
  a channel higher than this is encoded even if it could be copied

## Hints / Pitfalls

- The recordings are hosted on a central storage (NAS, ...) and epg2vdr toggles some recordings in the table
  round robin without any changes on them. This can occur if:
  - the VDRs use different options for the filesystem (`--vfat` and/or `--dirnames`)
  - the VDRs use different character encoding and language settings

## MariaDB Hints

- If you cannot figure out why you get *Access denied*, remove all entries from the user table
  that have Host values with wildcards contained (entries that match `%` or `_` characters).
  A very common error is to insert a new entry with `Host='%'` and `User='some_user'`,
  thinking that this allows you to specify localhost to connect from the same machine.
  The reason that this does not work is that the default privileges include an
  entry with `Host='localhost'` and `User=''`. Because that entry has a Host value `localhost`
  that is more specific than `%`, it is used in preference to the new entry when connecting
  from localhost! The correct procedure is to insert a second entry with `Host='localhost'`
  and `User='some_user'`, or to delete the entry with `Host='localhost'` and `User=''`.
  After deleting the entry, remember to issue a `FLUSH PRIVILEGES` statement to reload the grant tables.

- **Attention** if you have binary logging (`log_bin`) enabled!
  Disable it OR add `log-bin-trust-function-creators` to your configuration and restart the database.

### Slow database

On problems with slow database performance try these settings (adjust to the available resources):

```ini
innodb_buffer_pool_size = 10G
key_buffer_size         = 10M
max_allowed_packet      = 1G
thread_stack            = 192K
thread_cache_size       = 8
query_cache_limit       = 1M
query_cache_size        = 8M
```

## Considerations

By design epgd can handle multiple clients. If you are looking for a solution for your VDR network plan your
implementation carefully. Which clients should be able to connect? Which EPG solution is in use on each client?
Has any of the clients patches or plugins running manipulating the EPG? And now the most important hint:
read the epg2vdr README before you continue.

epgd can generate large amounts of data, db data as well as logging data - so don't be surprised.
Manipulating data (read, write, move around) does not only need appropriate disk space,
but also appropriate I/O performance.

If you run into problems and want to start from a clean base, stop epgd and drop all data
(take a look at the scripts in `./scripts`) and restart epgd.

## HOWTOs

Select start times from table timers:

```sql
SELECT from_unixtime(day), starttime,
       from_unixtime(_starttime) AS 'event starttime',
       from_unixtime(day + ((starttime % 100) * 60) + ((starttime div 100) * 60 * 60)) AS 'timer starttime'
  FROM timers;
```
