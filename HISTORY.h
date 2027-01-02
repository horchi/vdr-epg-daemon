/*
 * -----------------------------------
 * EPG Daemon - epgd Revision History
 * -----------------------------------
 */

#define _VERSION     "1.4.57"
#define VERSION_DATE "02.01.2027"
#define DB_API       9

#ifdef GIT_REV
#  define VERSION _VERSION "-GIT" GIT_REV
#else
#  define VERSION _VERSION
#endif

/*
 * ------------------------------------

2027-01-02: version 1.4.57 (horchi)
   - Bugfix: webif, overview, wrong time of the next EPG update while an update is running

2027-01-01: version 1.4.56 (horchi)
   - Added: webif, central maintenance of the channel logos and roll out to the VDRs (needs epg2vdr 1.2.39)
   - Change: webif, blue 'already recorded' mark if the event is only in the done list
   - Bugfix: webif, missing 'already recorded' mark for existing recordings
   - Bugfix: epgd, actions and changed settings of the webif did not always reach the epgd

2027-01-01: version 1.4.55 (horchi)
   - Added: webif, show, check and change the VDR setup option 'Update channels' (needs epg2vdr 1.2.38)

2027-01-01: version 1.4.54 (horchi)
   - Added: webif, channel list, filter for channels without logo
   - Change: webif, channel list, filters and actions combined, show/hide by checkbox for all channels or a group

2027-01-01: version 1.4.53 (horchi)
   - Added: webif, button to reload the channelmap.conf
   - Change: webif, channel list, differences to the VDR can be taken over individually

2026-12-31: version 1.4.52 (horchi)
   - Bugfix: epgd, false and repeated timer conflict messages

2026-12-31: version 1.4.51 (horchi)
   - Added: webif, search and search timer by actor
   - Bugfix: search in the description found nothing if the expression contains blanks or special characters

2026-12-31: version 1.4.50 (horchi)
   - Change: webif, log level by '/data/debug' only with the right to edit the configuration (if login is required)
   - Bugfix: epghttpd, own SVDRP commands could be sent to the VDR by channelswitch and hitkey
   - Bugfix: epghttpd, crash on requests with long parameters or without id
   - Bugfix: epghttpd, user list could be read without admin right
   - Bugfix: epghttpd, messages were not sent by mail to the users
   - Bugfix: epgd, epghttpd, crash on too long parameter values
   - Bugfix: crash on too long header lines of a download

2026-12-31: version 1.4.49 (horchi)
   - Added: script epgd-backup, backup of the tables and the configuration

2026-12-28: version 1.4.48 (horchi)
   - Added: webif, admin right for users, login requirement, scripts and directories (first admin by 'epghttpd -A <user>')
   - Change: webif, right 'configure users' removed, replaced by the admin right
   - Change: webif, common settings only with the right to edit the configuration (if login is required)
   - Bugfix: epghttpd, commands could be executed by mail, wakeup and script settings
   - Bugfix: epghttpd, files one level above the web directory could be read without login
   - Bugfix: file names of the episode server were not checked
   - Bugfix: epgd, crash if themoviedb is not reachable or the API key is wrong

2026-12-28: version 1.4.47 (horchi)
   - Added: unique event ids over all EPG sources, assigned by epgd (plugins have to use getEventId())
   - Added: log message if different EPG sources use the same event id

2026-12-28: version 1.4.46 (horchi)
   - Added: webif, tolerated interruption of a recording by a restart of the VDR (epg2vdr >= 1.2.36)

2026-12-28: version 1.4.45 (horchi)
   - Change: build, automatic make dependencies, object files of the main folder moved to obj

2026-12-28: version 1.4.44 (horchi)
   - Bugfix: movie scraper, wrong movie data and posters at events with the same id on other channels (haidi50hk78)

2026-12-28: version 1.4.43 (horchi)
   - Added: webif, default priority and lifetime for new timers and search timers (MINIXJR)
   - Added: webif, wakeup hours adjustable in the settings and per search timer (MINIXJR)
   - Bugfix: timers of search timers without priority or lifetime got 0 instead of the VDR defaults (MINIXJR)
   - Bugfix: webif, editing a timer without wakeup hours switched off the wakeup (MINIXJR)

2026-12-26: version 1.4.42 (horchi)
   - Change: webif, only the login is shown as long as not logged in (if login is required)
   - Change: webif, channels, VDRs and pictures only with login (if login is required)
   - Bugfix: epghttpd, files outside of the web directory could be read without login
   - Bugfix: epghttpd, crash on invalid session in the url
   - Removed: options HttpUser and HttpPass of the epgd.conf, use the login of the web interface instead

2026-12-26: version 1.4.41 (horchi)
   - Added: webif, time of the daily EPG update
   - Change: webif, most settings of the epgd.conf moved to the web interface (imported automatically)
   - Bugfix: pictures were missing while the EPG update was running
   - Bugfix: subtitle was only a copy of the title for many events, now the DVB subtitle is used if available

2026-12-25: version 1.4.40 (horchi)
   - Added: VPS per channel (channelmap.conf), default for new timers (needs epg2vdr >= 1.2.33)

2026-12-25: version 1.4.39 (horchi)
   - Added: webif, warning for channels with faulty EPG sources (channelmap.conf)

2026-12-24: version 1.4.38 (horchi)
   - Added: webif, edit the EPG sources of the channels (channelmap.conf)
   - Change: epgd, reload of the channelmap without restart
   - Bugfix: channel mappings got lost on syntax errors in the channelmap.conf
   - Bugfix: timers moved to another channel if its EPG source was assigned to that channel

2026-12-24: version 1.4.37 (horchi)
   - Added: webif, settings for the paths of channel logos, cache and browser streams
   - Added: epghttpd, option -w for the path of the web files

2026-12-23: version 1.4.36 (horchi)
   - Change: webif, state of the epgd moved to a new status bar, with version

2026-12-23: version 1.4.35 (horchi)
   - Added: webif, state of the epgd in the menu bar

2026-12-22: version 1.4.34 (horchi)
   - Change: channelmap, new channels take the order of the central channel list
   - Change: updated project links in README

2026-12-22: version 1.4.33 (horchi)
   - Added: webif, central channel list with groups for all VDRs (needs epg2vdr >= 1.2.29)
   - Added: webif, import of channels from channelpedia
   - Added: webif, options per VDR to add, sort and delete channels by the central list
   - Change: increased DB-API to 9, all VDRs need epg2vdr >= 1.2.29
   - Change: databases of epgd older than 1.3.1 are no longer migrated

2026-12-21: version 1.4.32 (horchi)
   - Bugfix: EPG merge aborted with 'Division by 0' on events with a duration of 0

2026-12-19: version 1.4.31 (horchi)
   - Change: movie scraper, films are found also if the year of the provider differs by one
   - Change: series scraper, films with an episode list are no longer scraped as series

2026-12-13: version 1.4.30 (horchi)
   - Bugfix: VDR is woken for not assumed timers also without EPG update, wakeup hours are respected
   - Bugfix: webif, not assumed timers showed 00:00-00:00 as time

2026-12-12: version 1.4.29 (horchi)
   - Bugfix: eplists import, empty extra columns are read correctly, removed values are cleared (MINIXJR)
   - Bugfix: webif channel list, reloaded after saving (MINIXJR)

2026-12-07: version 1.4.28 (horchi)
   - Change: webif remote control, name of the VDR passed to fb.html of osd2web

2026-12-06: version 1.4.27 (horchi)
   - Bugfix: webif live player, restart no longer stopped by an outdated keep-alive answer
   - Bugfix: live TV, interlaced channels copied instead of encoded after an incomplete probe (buffer append error)

2026-12-06: version 1.4.26 (horchi)
   - Bugfix: Fixed make dependencies
   - Change: search timer, message about a moved broadcast only after the search timer run

2026-12-02: version 1.4.25 (horchi)
   - Change: http keep-alive, keep the connection to speedup communication
   - Change: event detail, season/part/number only if set
   - Added: tipp checkboxes of the search form from existing values (data/tipps)
   - Change: moved epgdata plugin to PLUGINS/epgd-plugin-epgdata
   - Change: webif, VDRs on top of the overview, removed VDR link beside the VDR selection

2026-11-28: version 1.4.24 (horchi)
   - Change: faster check of already recorded events (timer list, search timer runs)

2026-11-27: version 1.4.23 (horchi)
   - Change: log eloquence is applied immediately when stored in the webfrontend
   - Change: default log eloquence is now Error,Warning

2026-11-26: version 1.4.22 (horchi)
   - Change: minor improvement of streaming error messages

2026-11-25: version 1.4.21 (horchi)
   - Change: webfrontend, overview: status tiles combined in one box

2026-11-24: version 1.4.20 (horchi)
   - Bugfix: webfrontend, program pages: channels of a group were split if their stored order was not grouped yet

2026-11-23: version 1.4.19 (horchi)
   - Added:  webfrontend, delete timer: optionally remove its entry from the job history too
   - Added:  webfrontend, page VDRs - busy state of the epgd with duration, waiting timer jobs are shown
   - Added:  webfrontend, page VDRs - button to start the EPG update
   - Added:  webfrontend, delete search timer: dialog lists its timers to delete them in one go
   - Added:  recordings are scraped again when their constabel episode data changed

2026-11-22: version 1.4.18 (horchi)
   - Bugfix: TheTVDB scraper wrote series data also to events with the same id on other channels
   - Bugfix: webfrontend, recent jobs: finished timers without event showed no title
   - Added:  webfrontend, timer history: loads only the newest entries, 'load all' and search over the whole history

2026-11-22: version 1.4.17 (horchi)
   - Bugfix: webfrontend, program: quick times jumped back to today instead of staying on the shown day

2026-11-22: version 1.4.16 (horchi)
   - Bugfix: epglv was installed to the plugin dir of the client lib instead of the one of the server

2026-11-22: version 1.4.15 (horchi)
   - Added:  webfrontend EPG views: events already recorded or planned on another channel/time are marked
   - Added:  webfrontend event dialog: mark an event as 'already recorded'

2026-11-21: version 1.4.14 (horchi)
   - Added:  webfrontend, program: remaining time of running events and production year on the cards

2026-11-21: version 1.4.13 (horchi)
   - Added:  new overview page (running recordings, next timers, latest recordings, notes, VDRs, disk space)
   - Bugfix: recordings of common folder were missing in web if listed by a VDR not shared in web
   - Added:  VDRs: state of the host (host off / host up, VDR off), wake on lan only if the host is off
   - Added:  start of a VDR on a running host by a configurable script (parameter vdrStartScript, sample epgd-startvdr)
   - Added:  'last visited page' to start page selection

2026-11-21: version 1.4.12 (horchi)
   - Added:  timer: hours before start the WOL to take over the timer now configurable (default 48, 0 off)

2026-11-21: version 1.4.11 (horchi)
   - Bugfix: fixed store of '//' in config parameter

2026-11-21: version 1.4.10 (horchi)
   - Added:  web frontend, EPG views refresh every minute (position and open dialogs are kept)
   - Added:  web frontend, settings: invalid values are marked while typing, with a hint to the format
   - Bugfix: 'make install' linked epgd and epghttpd again

2026-11-21: version 1.4.9 (horchi)
   - Added:  web frontend, settings: '?' buttons with an explanation of each setting
   - Change: old web interface (/old/) removed
   - Added:  make target 'restart' (install and restart of epgd and epghttpd)
   - Change: upstart support removed

2026-11-21: version 1.4.8 (horchi)
   - Bugfix: improved EPG merge speed (the picture merge mode 3 had high database load)

2026-11-21: version 1.4.7 (horchi)
   - Added:  live TV in the browser
   - Bugfix: cleanup of imagerefs locked the events table (deadlocks with the epg2vdr handler)
   - Change: deprecated libxml2 globals replaced by parser options

2026-11-20: version 1.4.6 (horchi)
   - Bugfix: build on older systems (e.g. Ubuntu 20.04, glibc < 2.34), close_range() replaced by a fallback

2026-11-19: version 1.4.5 (horchi)
   - Added:  web frontend, event details: swipe on touch devices to step to the previous / next event

2026-11-19: version 1.4.4 (horchi)
   - Added:  web frontend, settings page 'VDRs' with all VDRs and their details, delete and wake on LAN
   - Added:  web frontend, recordings: remaining recording time (HH:MM) of the free disk space, sizes in GB/TB
   - Added:  web frontend, play recordings in the browser (recording list and details), HD and SD
   - Added:  web frontend, VDRs: button 'Fernbedienung' opens the remote control of the osd2web plugin in a dialog
             (enabled if the VDR is attached and its osd2web listener answers)
   - Added:  web frontend, recordings: list of duplicate recordings (same title and short text, like epg2vdr)
   - Change: matching recordings in event details, less wrong hits
   - Change: web frontend, tab bars and tool bars fixed at scrolling
   - Change: web frontend, logout asks for confirmation
   - Change: web frontend, mionot update of search results design

2026-11-18: version 1.4.3 (horchi)
   - Added: channelmap column CHANNELGROUP, name and group of the channels are taken from the VDR by the
            epg2vdr master (>= 1.2.21), web frontend shows them read only (no more manual name editing,
            the names have to match the channel logos of the VDR OSD)
   - Added: web frontend, channel settings show the sources of a channel with their merge value
   - Added: web frontend, channel settings show the channel logo, a click shows how it is looked up
            (key, directory, file, real path, size; new request data/channellogoinfo)
   - Added: web frontend, channel group filter on the pages 'Programm', 'Magazin' and 'Zeitleiste',
            the 'Zeitleiste' shows a heading row per channel group
   - Change: web frontend, channel settings are ordered by the channel groups, a channel can be moved only within its group
   - Added: web frontend, new page 'Zeitleiste'
   - Added: config parameters for the recording complete check (min. percent with/without VPS, check of late started manual timers)
   - Added: parameter 'messageHistory', messages older than n days are deleted (default 30)
   - Added: reason of failed ('F') and rejected ('J') timers stored in timersdone (new column INFO), shown in the timer history
   - Added: web frontend, timer history with status filter in the column header and edit mode
            (select all, select by status group, delete selection)
   - Bugfix: search timer created the same timer again and again (rejected every few minutes) if the VDR
             assigned it to an other event (e.g. of the DVB EIT) with the same start time,
             now the event is also looked up by channel and start time before the timer is rejected
   - Change: web frontend, timer page: history and messages are paged, tabs and table headers stay visible

2026-11-18: version 1.4.2 (horchi)
   - Bugfix: events listed twice (web front end, search) if a channel has channelmap rows
             of several sources with different name, format, order or visibility

2026-11-17: version 1.4.1 (horchi)
   - Added: channelmap merge 3, fallback provider (like 2) whose pictures replace the ones of the leading provider
   - Added: web frontend shows the source of the picture in the event details
   - Bugfix: newly added channelmap rows got no channel name (web frontend showed the id and no logo)
   - Bugfix: missing channel logo file now answered with 404 (was an empty 304)
   - Change: png channel logos are delivered unscaled to keep their transparency
   - Change: web frontend, channel name on the program tiles only without logo,
             fixed overlapping of logos without size (svg with viewBox only)

2026-11-16: version 1.4.0 (horchi)
   - Change: rewrite of the web frontend

2025-02-13: version 1.3.29 (horchi)
   - Change: downgarded jquery(ui) du to problems

2025-02-11: version 1.3.28 (horchi)
   - Bugfix: Fixed python crash at exit

2025-02-11: version 1.3.27 (horchi)
   - Change: Updated jquery / jqueryui version

2025-01-19: version 1.3.26 (horchi)
   - Change: Fixed warnings g++ 13 warnings, minor improvements

2025-01-18: version 1.3.25 (horchi)
   - Change: Porting to python lib >= 3.12

2024-05-26: version 1.3.24 (horchi)
   - Bugfix: Fixed python init (patch from seahawk1986)

2024-02-22: version 1.3.23 (horchi)
   - Bugfix: Fixed elglvr on empty strings

2023-02-14: version 1.3.22 (horchi)
   - Added: Theme handling via build process

2023-02-13: version 1.3.21 (horchi)
   - Bugfix: Fixed search fallback to shorttext on empty episode-part-name
   - Bugfix: Fixed search timer dialog scrolling on large result set

2023-02-12: version 1.3.20 (horchi)
   - Change: Improved (or fixed?) episoden search for auto timer and WEBIF

2023-02-12: version 1.3.19 (horchi)
   - Added: Perl Compatible regular expressions (PCRE) for auto timer

2023-02-12: version 1.3.18 (horchi)
   - Added: Added log eloquence for EPG plugins
   - Bugfix: Fixed gub in json handling for WEBIF

2023-02-12: version 1.3.17 (horchi)
   - Bugfix: Fixed timer creation from WEBIF

2023-02-11: version 1.3.16 (horchi)
   - Change: Ingnoring unknown config parameters

2023-02-11: version 1.3.15 (horchi)
   - Bugfix: Fixed crash ob epghttpd start

2023-02-11: version 1.3.14 (horchi)
   - Change: Changed log message handling from level to bitmask (update and rebuild all plugins)

2023-02-11: version 1.3.13 (horchi)
   - Bugfix: Fixed crash at exit with deactivated TVDB scraper
   - Change: Trigger eplist match for new external events

2023-02-07: version 1.3.12 (horchi)
   - change: Minor code cleanup and log message improvements

2023-02-06: version 1.3.11 (horchi)
   - change: Improved series lookup and constable merge for bad provider data
             (e.g. if title and episode name are supplied together in the title of the program)

2023-02-06: version 1.3.10 (horchi)
   - change: Force category 'Serie' for recording with eplist match

2023-02-05: version 1.3.9 (horchi)
   - change: Now using LV distance of 20% for recordings eplist lookup

2023-02-05: version 1.3.8 (horchi)
   - change: Improved series scraper lookup for recordings

2023-01-29: version 1.3.7 (horchi)
   - added: Database tuning parameters to the README

2023-01-28: version 1.3.6 (horchi)
   - change: Using syslog severity (Tkx to kfb77)

2023-01-28: version 1.3.5 (horchi)
   - bugfix: Fixed initial start without tables (again)

2023-01-27: version 1.3.4 (horchi)
   - bugfix: Fixed handling of file links for constable series

2023-01-27: version 1.3.3 (horchi)
   - bugfix: Fixed initial start without tables

2023-01-22: version 1.3.2 (horchi)
   - change: More dynamic detection of python version (Thx to kfb77)

2023-01-22: version 1.3.1 (horchi)
   - change: Increased DVAPI version to 8
   - added:  Auto mirgrate database to new DBAPI and tvdb API V4

2023-01-01: version 1.3.0 (horchi)
   - added: Support of TVDB V4

2023-01-06: version 1.2.5 (horchi)
   - bugfix: Fixed delete button of page 'Timer' -> 'kürzliche Aufträge'
   - bugfix: Fixed compile problem (again)

2022-10-12: version 1.2.4 (horchi)
   - bugfix: Fixed compile problem

2022-04-25: version 1.2.3 (horchi)
   - bugfix: Fixed syntax error in Makefile (thx to Michael Schaffner)

2022-01-04: version 1.2.2 (horchi)
   - bugfix: Fixed build dependencies

2022-01-04: version 1.2.1 (horchi)
   - change: Makefile change du to more distribution compatibility

2022-01-03: version 1.2.0 (horchi)
   - change: Removed dependency to mysql-compat package

2020-11-01: version 1.1.165 (horchi)
   - change: Check HTTP Codes 600 nad 500
   - change: Add result check of fromJpeg/scaleJpegBuffer

2020-10-31: version 1.1.164 (horchi)
   - bugfix: fixed error handling in curl downloadFile (thx to Alexander Grothe)
   - bugfix: improved error handling of jpeg processing (patch by NemoN)

2020-08-17: version 1.1.163 (horchi, patch by kfb77)
   - change: Improved match of series

2020-07-28: version 1.1.162 (Alexander Grothe, horchi)
   - change: Improved curl handling

2020-07-27: version 1.1.161 (Alexander Grothe, horchi)
   - change: Porting to new libmicrohttpd

2020-07-27: version 1.1.160 (horchi)
   - change: Minor change of README

2020-02-29: version 1.1.159 (horchi)
   - change: Don't set end of timer by webif

2020-02-24: version 1.1.158 (horchi)
   - bugfix: Fixed move of timer by webif

2020-02-17: version 1.1.157 (horchi)
   - bugfix: Fixed conflicting timer start times

2020-02-12: version 1.1.156 (horchi)
   - added: New fields for future fetures

2020-02-11: version 1.1.155 (horchi)
   - bugfix: Fixed crash due to wrong handling of python object (thx to Alexander Grothe)

2020-02-10: version 1.1.154 (horchi)
   - change: Tray to fix mysterious sql result (mariaDb)

2020-02-10: version 1.1.153 (horchi)
   - added: More debug messages

2020-02-10: version 1.1.152 (horchi)
   - bugfix: Fixed problem with detection of table changes

2020-02-09: version 1.1.151 (horchi)
   - bugfix: Added missing commit after timer cleanup
   - added: Debug messages for alter table

2020-01-28: version 1.1.150 (horchi)
   - added: Using pkg-config for libxml2 (by Alexander Grothe)

2019-12-15: version 1.1.149 (horchi)
   - added: Added cleanup for old wasted timers
   - added: Added _endtime to table timers

2019-12-09: version 1.1.148 (horchi)
   - change: Improved epglv method to avoid problems on some special characters

2019-11-28: version 1.1.147 (horchi)
   - added: Support of python 3.8 (by Alexander Grothe)

2018-10-21: version 1.1.146 (horchi)
     change: Fixed gentoo compile problem

2018-10-04: version 1.1.145 (horchi)
     change: Optimized mysql password handling in epgd scripts

2018-10-03: version 1.1.144 (horchi)
     change: Fixed g++-8 warnings

2018-10-02: version 1.1.143 (horchi)
     change: Fixed compile problem of epglv

2018-09-02: version 1.1.142 (horchi)
     added: Auto update of modified channelids
     change: systemd now default in Make.config

2018-05-14: version 1.1.141 (horchi)
     added: Compatibility for newer MariaBD librarys (patch by provided by marco)
     added: execution shell to scripts

2018-04-21: version 1.1.140 (rechner)
     change: Added UI for Prepared search timer filter by channel number

2018-04-18: version 1.1.139 (horchi)
     change: Prepared search timer filter by channel number (to be added to WEBIF)

2018-03-11: version 1.1.138 (horchi)
     change: Fixed image problem with epgdata
             due to interface change by epgdata (patch by seahawk1986)

2018-03-09: version 1.1.137 (horchi)
     bugfix: Try to fixed potential problem at timer modification

2018-03-08: version 1.1.136 (rechner)
   - added: if repeatFields shorttext checked, title is also checked and disabled
   - removed: description field in repeatFields
   - added: parameter osdTimerNotify

2018-03-07: version 1.1.135 (horchi)
   - bugfix: Fixed minor problem with auto timer and empty episode/shorttext

2018-02-14: version 1.1.134 (horchi)
   - bugfix: Fixed handling of timer type change by WEBIF

2018-02-14: version 1.1.133 (horchi)
   - bugfix: Fixed display of external timer in WEBIF lists

2018-02-10: version 1.1.132 (rechner)
   - change: text for swichtimer and highlight recIcon on success

2018-02-10: version 1.1.131 (horchi)
   - added: Support delete for switch timer
   - added: Table for recording images (still under development)

2018-02-09: version 1.1.130 (rechner)
   - added: Icons for timertypes
   - added: switchtimer on eventDetail

2018-02-09: version 1.1.129 (horchi)
   - added: Table for recording images

2018-02-08: version 1.1.128 (horchi)
   - change: don't store 'switch' timer to timersdone

2018-02-08: version 1.1.127 (horchi)
   - change: store timer type to support 'switch' timer

2018-01-02: version 1.1.126 (ckone)
   - change: improved handling of reinstated events in merge procedure

2017-12-22: version 1.1.125 (horchi)
   - change: new field in 'recordinglist' to store the original description

2017-12-21: version 1.1.124 (horchi)
   - change: gcc 7 porting

2017-12-02: version 1.1.123 (horchi)
   - added: Trigger osd2web plugins of running VDRs on new recording

2017-10-09: version 1.1.122 (horchi)
   - change: Fixed curl SSL mode

2017-08-01: version 1.1.121 (rechner)
   - fixed: error, if no vdr available

2017-07-25: version 1.1.120 (rechner)
   - added: show constable in eventdetail, if episodename is available
   - added: show constable extracol 1-3 in eventdetail
   - fixed: if recording view was reloaded the functionallity in bar was lost

2017-06-28: version 1.1.119 (rechner)
   - added: Link to osd2web, if available

2017-06-25: version 1.1.119 (rechner)
   - fixed: check, if channel list is loaded in magazine View

2017-06-24: version 1.1.118 (rechner)
   - fixed: Fixed error while click on channel in pageNow View

2017-06-09: version 1.1.117 (horchi)
   - change: Fixed install of eventviews*

2017-06-08: version 1.1.116 (horchi)
   - change: Modified user views for better skin support

2017-05-16: version 1.1.115 (horchi)
   - change: Changed apple-mobile-web-app-status-bar-style to black
   - bugfix: Fixed typo in eventsviews

2017-03-23: version 1.1.114 (horchi)
   - change: Minor view change for peding features

2017-03-20: version 1.1.113 (horchi)
   - added:  Add validity check of the API key for https://www.themoviedb.org (by 3po)
   - change: Removed compiler warnings when using clang
   - added:  Added clang++ to Make.config (as optional compiler)

2017-03-18: version 1.1.112 (horchi)
   - bugfix: fixed imagecount value in events table

2017-03-18: version 1.1.111 (horchi)
   - change: modified repeaing timer check statement to handle '' values like null values again
   - added:  new view eventsview-perlbo.sql
   - change: fixed some typos

2017-03-16: version 1.1.110 (horchi)
   - added: Congig option for MovieDb api-key

2017-03-16: version 1.1.109 (horchi)
   - change: Fixed git merge problems

2017-03-16: version 1.1.108 (horchi)
   - change: Improved error message on failed downloads
   - added:  sleep 1 second every 50 scraper downloads due to server limit

2017-03-12: version 1.1.108 (rechner)
   - bugfix: namingmode searchtimer shows always 10 instead of template

2017-03-09: version 1.1.106 (rechner)
   - bugfix: default namingmode on searchtimer was shown if VDR was stored

2017-03-09: version 1.1.106 (horchi)
   - bugfix: Fixed missing INIT_AFTER in Make.config

2017-03-06: version 1.1.105 (horchi)
   - added: Added column for future features to vdrs table

2017-03-06: version 1.1.104 (horchi)
   - change: Fixed order of push/tag in Makefile

2017-03-03: version 1.1.103 (horchi)
   - bugfix: Fixed os release detection for SuSe (fixed by 3po)

2017-03-01: version 1.1.102 (horchi)
   - Added: last merge to vdrs table (only for statistics/support reason)

2017-02-27: version 1.1.101 (horchi)
   - Added: Added support for systemd support in build environment

2017-02-26: version 1.1.100 (horchi)
   - bugfix: Fixed mail spam on invalid manuel timer

2017-02-24: version 1.1.99 (ckone)
   - change: Improved merge match duration due to some verry short events

2017-02-24: version 1.1.98 (horchi)
   - bugfix: Fixed problem with empty shorttext in timersdone

2017-02-22: version 1.1.97 (horchi)
   - changed: Modified Makefile to support more simultaneously make jobs

2017-02-22: version 1.1.96 (horchi)
   - added: 'After' template for systemd init

2017-02-16: version 1.1.95 (horchi)
   - added: Optional mail notification on create of 'auto-timer'

2017-02-15: version 1.1.94 (horchi)
   - bugfix: Fixed missing ! in some mails

2017-02-14: version 1.1.93 (horchi)
   - bugfix: Fixed timer delete on missing event

2017-02-13: version 1.1.92 (horchi)
   - bugfix: Fixed problem with autotimer update on simultaneous timer adjust

2017-02-08: version 1.1.91 (horchi)
   - changed: minor log level change

2017-02-07: version 1.1.90 (rechner)
   - fixed: sorting records for title
   - fixed: multiple highlights on sorting-context-menu
   - changed: newpath on moving improved

2017-02-07: version 1.1.89 (horchi)
   - changed: Timer 'start time change' messages only on changes greater 2 minutes

2017-01-25: version 1.1.88 (horchi)
   - bugfix: fixed auto adjust of timer start time
   - bugfix: fixed handling of timer mails

2017-01-24: version 1.1.87 (rechner)
   - bugfix: fixed refresh of searchtimer-table after saving from dialog

2017-01-20: version 1.1.86 (horchi)
   - bugfix: fixed compile with python 3

2017-01-19: version 1.1.85 (rechner)
   - added: defaultvalues for namingmode template
   - added: placeholder for quicklinks in defaults
   - fixed: click onsubmenu line

2017-01-19: version 1.1.84 (horchi)
   - bugfix: fixed minor problem with naming mode for sinlge timer create via web

2017-01-19: version 1.1.83 (horchi)
   - changed: changed length of template input box

2017-01-19: version 1.1.82 (horchi)
   - added: support of namingmode 'template' by epgd/epghttpd

2017-01-19: version 1.1.81 (horchi)
   - changed: Update of web help text for timer

2017-01-18: version 1.1.80 (rechner)
   - added: namingmode 6 = template in searchdialog added (missing in backend)

2017-01-18: version 1.1.79 (horchi)
   - bugfix: Fixed double escape of recording name

2017-01-14: version 1.1.78 (horchi)
   - changed: Compatibility to libmicrohttpd version <= 0x00095102

2017-01-13: version 1.1.77 (horchi)
   - changed: Compatibility to libmicrohttpd version <= 0x00090000

2017-01-13: version 1.1.76 (horchi)
   - added: Experimental TLS support

2017-01-12: version 1.1.75 (horchi)
   - bugfix: fixed config parser

2017-01-12: version 1.1.74 (horchi)
   - bugfix: fixed handling of null values in WEBIF communication

2017-01-03: version 1.1.73 (rechner)
   - bugfix: disabled state on user-rights again

2017-01-02: version 1.1.72 (rechner)
   - bugfix: disabled state on user-rights

2017-01-02: version 1.1.71 (rechner)
   - changed: layout from edit User
   - bugfix: load users without cache

2016-12-14: version 1.1.70 (horchi)
   - bugfix: fixed sql syntax error in epgd-dropall (Thx to Michael Schaffner)

2016-12-13: version 1.1.69 (horchi)
   - bugfix: send TCC mails only once

2016-12-12: version 1.1.68 (horchi)
   - bugfix: fixed sql syntax error in epgd-dropall (Thx to Michael Schaffner)

2016-12-12: version 1.1.67 (horchi)
   - bugfix: fixed crash on epghttpd shutdown

2016-12-05: version 1.1.66 (horchi)
   - bugfix: mask ' signs at mal body

2016-12-04: version 1.1.65 (rechner)
   - bugfix: canceling von delete Timer no longer ignored

2016-12-03: version 1.1.63 (rechner)
   - added: recordigs could be selected and delete

2016-12-02: version 1.1.62 (rechner)
   - fixed: icons in WebIf

2016-12-02: version 1.1.61 (horchi)
   - change: moved TCC mails to message interface

2016-12-02: version 1.1.60 (horchi)
   - bugfix: fixed message config

2016-12-01: version 1.1.59 (rechner)
   - added: messages view in WebIf

2016-12-01: version 1.1.58 (horchi)
   - added: optional notification mails
   - change: internal API redesign

2016-12-01: version 1.1.57 (horchi)
   - change: added pause on state change to prevent seldom 'deadlocks' on epg2vdr side

2016-11-30: version 1.1.56 (horchi)
   - change: merging of lib

2016-11-30: version 1.1.55 (horchi)
   - added: Delete / Modify of timers on event changes

2016-11-28: version 1.1.54 (rechner)
   - fixed: drag and drop for mobile in recording
   - fixed: positioning of elements while drag and drop in recording

2016-11-25: version 1.1.53 (horchi)
   - change: Install systemd script only on change

2016-11-24: version 1.1.52 (rechner)
   - added: search in recordings
   - change: drag and drop in recordings
   - fixed: moving recording

2016-11-24: version 1.1.51 (horchi)
   - added: constabel test to lib/test tool

2016-11-24: version 1.1.50 (horchi)
   - bugfix: fixed sql syntax error

2016-11-24: version 1.1.49 (horchi)
   - added: recording by name service for webif requests

2016-11-24: version 1.1.48 (horchi)
   - fixed:  Fix rename of recordings for webif service

2016-11-21: version 1.1.47 (horchi)
   - change: Added curl option for "CURLOPT_UNRESTRICTED_AUTH"
   - fixed:  URL in conflict mails
   - change: Added more systemd watchdog notification

2016-11-19: version 1.1.46 (rechner)
   - fixed:  Fix app for ipad and old browser (let was not supported)

2016-11-19: version 1.1.45 (horchi)
   - change: adjusted time format of timer conflict mails

2016-11-18: version 1.1.44 (rechner)
   - fixed:  Fix app for ipad and old browser (let was not supported)
   - change: optimze html-code for conflict mails

2016-11-18: version 1.1.43 (horchi)
   - change: new format of conflict mails

2016-11-12: version 1.1.42 (rechner)
   - fixed: SQL for mysql 5.7 changed (ckone)
   - fixed: simple Aprostoph replace with special Aprostoph, because sending of Timerkonflikt-Mails failed
   - fixed: search for recordigs

2016-11-03: version 1.1.41 (horchi)
   - added: started implementaion of message service for web

2016-11-03: version 1.1.40 (horchi)
   - added: support of redirect on file download

2016-11-02: version 1.1.39 (horchi)
   - bugfix: fixed parameter name (lastEpisodeFullRun)

2016-11-01: version 1.1.38 (rechner)
  - changed: https://ssl.constabel-it.de/eplists.constabel.net to https://www.eplists.de

2016-11-01: version 1.1.37 (rechner)
  - fixed:  drag and drop not initialised

2016-11-01: version 1.1.36 (rechner)
   - added search for recordigs
   - rechanged: match-density withot gradiant
   - fixed: bug while changed between different resolutions

2016-11-01: version 1.1.35 (horchi)
   - bugfix: fixed epglv makefile

2016-10-31: version 1.1.34 (rechner)
   - changed: uses gradient for match-density and show % as title

2016-10-31: version 1.1.32 (horchi)
   - bugfix: Fixed timzone display for WEBIF

2016-10-30: version 1.1.31 (horchi)
   - change: skipping epgsearch timer at timer check

2016-10-29: version 1.1.30 (horchi)
   - change: added recording owner to event at web sercive protocol

2016-10-27: version 1.1.29 (horchi)
   - added: notify vdr on timer modification

2016-10-26: version 1.1.28 (horchi)
   - added: renaming recording on events data change (for pending timers)

2016-10-26: version 1.1.27 (horchi)
   - changed: renamed vdruuid to owner for web protocol

2016-10-25: version 1.1.26 (rechner)
   - added: show matching recording data of event detail

2016-10-25: version 1.1.25 (horchi)
   - bugfix: fixed minor error message

2016-10-20: version 1.1.24 (horchi)
   - bugfix: fixed (removed) string escape for sql bindings

2016-10-20: version 1.1.23 (horchi)
   - bugfix: minor fix of log message

2016-10-20: version 1.1.22 (horchi)
   - added: started implementaion of timer check on changed events (only log messages)
            -> to be continues ;)

2016-10-20: version 1.1.21 (horchi)
   - bugfix: minor fix

2016-10-20: version 1.1.20 (horchi)
   - bugfix: fixed error handling of mysql udf epglv

2016-10-19: version 1.1.19 (horchi)
   - added:  match density to recording data of event detail service

2016-10-18: version 1.1.18 (horchi)
   - added:  recording data to event detail service
   - change: improved epgd-dropall script

2016-10-16: version 1.1.17 (horchi)
   - change: improved db reconnect handling of searchtimer code

2016-10-11: version 1.1.16 (rechner)
   - fix: detailview on devices > 900
   - added: parameter for defaultsort in recordings

2016-09-08: version 1.1.15 (rechner)
   - fix: detailview on devices > 768 and < 1139

2016-08-30: version 1.1.14 (horchi)
   - bugfix: fixed minor webif bug according safari browser (rechner)

2016-08-29: version 1.1.13 (horchi)
   - change: Update of epgd-tool by 3po

2016-08-26: version 1.1.12 (horchi)
   - added: support of long eventids for tvsp (merged dev into master)

2016-07-25: version 1.1.11 (rechner)
   - bugfix: if wrong channelsort from backend, channel will also shown right

2016-07-21: version 1.1.10 (rechner)
   - fixed: scrping must also using int64

2016-07-20: version 1.1.9 (rechner)
   - fixed: imageid must also using int64

2016-07-19: version 1.1.8 (rechner)
   - rechange: increased event id to unsigned int64 even for searchtimer
   - change: increased event id to unsigned int64 even for lib/pytst

2016-07-16: version 1.1.7 (rechner)
   - change: increased event id to unsigned int64 even for searchtimer

2016-07-15: version 1.1.6 (horchi)
   - change: increased event id to unsigned int64 even for epghttps plugin

2016-07-15: version 1.1.5 (horchi)
   - bugfix: fixed 'optimized Makefiles' (by Alexander Grothe)
   - change: minor code review

2016-07-13: version 1.1.4 (horchi)
   - change: increased event id to unsigned int64 for epgdata plugin

2016-07-13: version 1.1.3 (horchi)
   - change: started increase of event id to unsigned int64

2016-07-08: version 1.1.2 (horchi)
   - change: optimized Makefiles (by Alexander Grothe)

2016-07-06: version 1.1.1 (horchi)
   - change: Update of epgd-tool by 3po

2016-07-04: version 1.1.0 (horchi)
   - change: Merged http branch into master

2016-06-25: version 1.0.106 (rechner)
   - fixed: avoid errormessage, if no channel has no data

2016-06-19: version 1.0.104 (rechner)
   - added: tv-switch channel icon to channels
   - fixed: edit searchtimer from timerlist

2016-06-12: version 1.0.103 (rechner)
   - changed: logs an erroe, if defaultVDR is invalid or no vdr found

2016-06-12: version 1.0.102 (rechner)
   - fixed: failed open detailview
   - added Make.config to ignore list

2016-06-03: version 1.0.101 (horchi)
   - change: Changed Makefile for epglv

2016-06-02: version 1.0.100 (rechner)
   - fix: storing of namingmode

2016-06-01: version 1.0.99 (horchi)
   - change: system notification thread more silent

2016-06-01: version 1.0.98 (horchi)
   - change: updated README
   - change: improved init system integration
             - register before tables are initialized
             - implemented notrification timeout for alter tables (alter can take a long time)

2016-06-01: version 1.0.97 (horchi)
   - added: eventsview-uti.sql

2016-06-01: version 1.0.96 (horchi)
   - added: install of init scripts with 'make install' (for upstart and systemd)
            the init system can set in Make.config

2016-05-31: version 1.0.95 (horchi)
   - change: update of views

2016-05-31: version 1.0.94 (horchi)
   - change: increased file topic to 1000 and the max image size to 512k

2016-05-31: version 1.0.93 (horchi)
   - change: log level für 'Check rights of' set to 2
   - change: adjusted path in systemd start files

2016-05-31: version 1.0.92 (horchi)
   - bugfix: set visible flag on initial create of channelmap

2016-05-26: version 1.0.91 (rechner)
   - fix: deleting of multiple timers

2016-05-26: version 1.0.90 (rechner)
   - fix: deleting of timers

2016-05-25: version 1.0.89 (rechner)
   - change: deleting and selecting from table rows are now only on visible rows
   - added: shows count of deleting entries in confirm dialog
   - fixed: 'visible' flag for channels only for flagvalue 1
   - fixed: wrong timerdialog on record in eventdetail

2016-05-25: version 1.0.88 (horchi)
   - bugfix: Fixed scrap for recordings - don't lookup events data for 'old' recordings
   - change: Chenged order of recording scrap - fist honor the user scrap info

2016-05-25: version 1.0.87 (horchi)
   - bugfix: Fixed initial 'visible' flag for new sources of existing channel

2016-05-24: version 1.0.86 (rechner)
   - added:  detail dialog for donetimer
   - bugfix: some fixes

2016-05-24: version 1.0.85 (horchi)
   - change: minor change in thread context

2016-05-24: version 1.0.84 (horchi)
   - added: data/donetimer for webif request

2016-05-23: version 1.0.83 (rechner)
   - bugfix: could not open eventdetail after view settings

2016-05-23: version 1.0.82 (horchi)
   - change: modified repeaing timer check statement to handle '' values like null values

2016-05-23: version 1.0.81 (horchi)
   - change: let unset EPISODE* fields of timersdone 'null'

2016-05-23: version 1.0.80 (horchi)
   - change: adjusted log levels

2016-05-21: version 1.0.79 (rechner)
   - bugfix:  css for thumb, if image is 4:30
   - changed: tip to Goldtip in searchdialog
   - added:   =! for quicktime, which should not be hihlighted in magazine view

2016-05-21: version 1.0.78 (rechner)
   - bugfix:  now could not open after first call
   - removed: parameter ratings
   - bugfix:  timerdone duration was wrong calculated

2016-05-20: version 1.0.77 (horchi)
   - change: update of epgdate xslt

2016-05-20: version 1.0.76 (horchi)
   - change: improved views for new rating info (ckone)

2016-05-20: version 1.0.75 (horchi)
   - change: fixed autotimer default name

2016-05-20: version 1.0.74 (horchi)
   - change: speed up web done-timers requests

2016-05-20: version 1.0.73 (horchi)
   - change: speed up web recording requests

2016-05-20: version 1.0.72 (horchi)
   - added:  new column for textual rating and commentator
   - change: removed unused info column
   - change: updated merge procedure, views and xslt for new columns (ckone)

2016-05-19: version 1.0.71 (rechner)
   - bugfix: some fixes
   - added:  commentator and txtrating to eventdetail
   - added:  magazine - quicktimes colored

2016-05-18: version 1.0.70 (rechner)
   - added: tipp to data/events and shows in now and magazine

2016-05-18: version 1.0.69 (horchi)
   - change: improved stop of system notification thread

2016-05-18: version 1.0.68 (horchi)
   - added: new timer trigger field _starttime for internal usage

2016-05-18: version 1.0.67 (horchi)
   - added: auto wakeup VDR for not assumed timers within two days

2016-05-18: version 1.0.66 (horchi)
   - change: updated sql scripts
   - change: updated merge procedure (ckone)
   - change: table row fromat (at table create) now DYNAMIC

2016-05-17: version 1.0.65 (rechner)
   - added: tipp to data/event and shows in eventdetail

2016-05-15: version 1.0.64 (rechner)
   - removed: tipp from data/event, data/evetns, data/search
   - added:   parameter ratings

2016-05-15: version 1.0.63 (rechner)
   - added:   numrating on data/event, data/evetns, data/search
   - removed: tipp/tagestipp/toptipp from webview, uses numrating instead

2016-05-15: version 1.0.62 (rechner)
   - added: WOL on VDR menu item
   - changed: topmenu has now submenus instead of tabs

2016-05-15: version 1.0.61 (horchi)
   - added: index for timers table

2016-05-13: version 1.0.60 (horchi)
   - added: wakeup vdr (WOL) for webif requests

2016-05-11: version 1.0.59 (horchi)
   - bugfix: Fixed event insert state handling for epgdata plugin
   - change: Ported 'groub by' clause to mysql 5.7
   - change: minor changes

2016-05-10: version 1.0.58 (horchi)
   - added: optional config option 'seriesMail' for constabel login

2016-05-10: version 1.0.57 (horchi)
   - change: ported some SQL statements für mysql 5.7

2016-05-09: version 1.0.56 (horchi)
   - fixed: added sql string-escape for python return

2016-05-06: version 1.0.55 (rechner)
   - fixed: magazine view for iphone

2016-05-04: version 1.0.54 (horchi)
   - change: update of eventsview-ck.sql
   - change: increased field fileref to ASCII 100

2016-05-03: version 1.0.53 (rechner)
   - bugfix: error on sort or delete record

2016-05-03: version 1.0.52 (rechner)
   - bugfix: doubled login call removed
   - added: show count of recordings in List

2016-05-03: version 1.0.51 (horchi)
   - bugfix: fixed replay recording via webif

2016-05-03: version 1.0.50 (horchi)
   - added: curl option for 'gzip'

2016-05-02: version 1.0.49 (horchi)
   - change: removed 'groub by' clause of TCC due to compatibility to new mysql versions

2016-04-29: version 1.0.48 (rechner)
   - fixed: pages_now qucksesarch position

 2016-04-28: version 1.0.47 (rechner)
   - fixed: calendar skiped a day

2016-04-27: version 1.0.46 (rechner)
   - added: global error handling with log

2016-04-27: version 1.0.45 (horchi)
   - change: new files for fedora (thx to marco)

2016-04-26: version 1.0.44 (rechner)
   - fixed: calendar starts had ignored start of week
   - added: EpgViewWeb in epgd.config configurable

2016-04-25: version 1.0.43 (rechner)
   - changed: calendar starts now with minEventDay

2016-04-24: version 1.0.42 (rechner)
   - added: now it is possible to override css via custom.css
   - changed: added owner to data/replayrecording

2016-04-24: version 1.0.41 (rechner)
   - fixed: play record on VDR

2016-04-24: version 1.0.40 (horchi)
   - change: modified log messages for systemd integration (thx to seahawk1986)

2016-04-23: version 1.0.39 (rechner)
   - added: quicklinks added to now-View
   - changed: eventdetail: if we have scrapper series info, constabel will be shown

2016-04-23: version 1.0.38 (rechner)
   - fixed: timerdialog window centered in magazine view
   - fixed: encode & in title for canstable links
   - fixed: typo in bugfix: removed timer with state '-' from web request

2016-04-22: version 1.0.37 (horchi)
   - bugfix: removed timer with state '-' from web request

2016-04-22: version 1.0.36 (horchi)
   - bugfix: fixed build of pytst

2016-04-21: version 1.0.35 (rechner)
   - fixed: error on save timer if list container not initialist
   - added: if error in loader-func, loader also closed

2016-04-20: version 1.0.34 (rechner)
   - fixed: some typos (thanks to Lars)

2016-04-20: version 1.0.33 (rechner)
   - fixed: magazine: use difference of startimes for heigt calc instead of duration

2016-04-20: version 1.0.32 (horchi)
   - bugfix: fixed done check with null values

2016-04-20: version 1.0.31 (horchi)
   - change: episodename search now case insensitiv
   - bugfix: fixed range search

2016-04-20: version 1.0.30 (horchi)
   - bugfix: fixed field format of AUTOTIMERNAME

2016-04-20: version 1.0.29 (horchi)
   - bugfix: fixed redundant recordings

2016-04-19: version 1.0.28 (rechner)
   - added: Version as parameter on epgd.js, epgd.css and common.js to prevent cached
   - added: show thump on check count hits for save searchtimer
   - added: help extended

2016-04-19: version 1.0.27 (horchi)
   - change: fix of makefile to new systemd version (thx to seahawk1986)

2016-04-19: version 1.0.26 (horchi)
   - bugfix: fixed field name

2016-04-19: version 1.0.25 (horchi)
   - change: ported makefile to new systemd version (thx to seahawk1986)

2016-04-18: version 1.0.24 (rechner)
   - fixed: data/search delete timer name on test and search
   - changed: if page changed, while recordings loading, page will not changed back to recordings
   - changed: searchdialog - delete and copy button added

2016-04-18: version 1.0.23 (horchi)
   - added: update of autotimer name (in timers and timersdone) on change
   - added: timer-name suport for data/search

2016-04-18: version 1.0.22 (horchi)
   - added: type parameter to data/searchtimers query
   - added: curl wrapper enhancement for request headers (thx to chriszero)
   - added: autotimername to table timersdone

2016-04-18: version 1.0.21 (horchi)
   - bugfix: fixed fedora files

2016-04-17: version 1.0.20 (rechner)
   - added: if button drown is pressed in searchtimerlist, the searchresult will be shown like timer from searchtimer

2016-04-17: version 1.0.19 (horchi)
   - change: new files for fedora (thx to marco)

2016-04-16: version 1.0.18 (rechner)
   - added: fixed start/max critiria for data/search
   - fixed: searchdialog not closed on save
   - added: maxListEntries as Parameter for data/search

2016-04-16: version 1.0.17 (horchi)
   - added: fixed start/max critiria for data/search

2016-04-15: version 1.0.16 (rechner)
   - added: todos now shown in help/about
   - added: copy button in Searchtimerdialog
   - added: ask on searchtimerdialog, if result > 50
   - added: quicktime < current time in calendar -1, we changed also the day
   - changed: timerdialogs: name moved to top
   - fixed: on change from timerdialog to searchtimerdialog, search-in-title is checked
   - fixed: repeat on eventdetail crashed

2016-04-15: version 1.0.15 (horchi)
   - added: start to data/search for paging

2016-04-15: version 1.0.14 (horchi)
   - added: autotimername to table timers
   - added: limit for data/search

2016-04-14: version 1.0.13 (rechner)
   - fixed: searchtimerresultlist could only be execute once
   - fixed: year in searchdialog gets also 2000-
   - added: clear button on timepicker (search)
   - changed: name from searchtimer is always visible
   - added: searchtimerlist: name or expression will shown and has now icons

2016-04-14: version 1.0.12 (horchi)
   - change: increased parameter size to 500 character

2016-04-14: version 1.0.11 (horchi)
   - added: added missing js file

2016-04-14: version 1.0.10 (horchi)
   - added: allow name of searchtimer for 'quickTimes'

2016-04-13: version 1.0.9 (rechner)
   - added: app now launchable as WepApp in fullscreen
   - changed: jquery update (2.2.3)
   - changed: search is now inherited from searchtimer
   - added: nexdays in searchdialog

2016-04-13: version 1.0.8 (horchi)
   - change: even more log messages

2016-04-13: version 1.0.7 (horchi)
   - change: minor log message changes

2016-04-05: version 1.0.6 (rechner)
   - added: filter for starttime in timer
   - changed: sort of timersdone is now desc for starttime

2016-04-04: version 1.0.5 (rechner)
   - fixed: hit table was over dialog(zIndex)

2016-03-28: version 1.0.4 (rechner)
   - fixed: search: show loading, on new search

2016-03-28: version 1.0.3 (rechner)
   - added: multiple filter in tables
   - fixed: sorting of tables

2016-03-27: version 1.0.2 (rechner)
   - fixed: daylight flag in localtime
   - changed: editchannels input field now filterlines instead of selecting
   - changed: in now view all Items have same height, mouseover on desc will expand it

2016-03-26: version 1.0.1 (rechner)
   - fixed: eventdetail headline was on wrong position in FF ESR
   - added: History with versions info in web-help
   - extend: help

2016-03-26: version 1.0.0 (rechner)
   - added: first Betarelease

2016-03-26: version 0.7.12 (horchi)
   - bugfix: fixed char compare of db API

2016-03-25: version 0.7.11 (rechner)
   - fixed: default-values for timer state and action changed to upercase
   - added: magazine view scrolled on mouseover on border area
   - changed: javascript is now minified

2016-03-25: version 0.7.10 (rechner)
   - fixed: default-values for timer state and action changed to upercase
   - added: magazine view scrolled on mouseover on border area

2016-03-24: version 0.7.9 (rechner)
   - fixed: some fixes in webIf
   - changed: fixed timer query für web requests, no default-values
   - changed: click on now or magazine set time to now
   - fixed: magzine view for iphone/ipad

2016-03-24: version 0.7.8 (horchi)
   - added: day range for autotimer

2016-03-24: version 0.7.7 (horchi)
   - bugfix: fixed handling of auto timer with vdr=auto

2016-03-24: version 0.7.6 (horchi)
   - change: fixed timer query für web requests

2016-03-23: version 0.7.5 (rechner)
   - changed: channel in timerdialog is now autocomple and contains all channels
   - added: timertype in timerdialogs
   - changed: mazineview layout changed, title on top, minheight of 20 px

2016-03-23: version 0.7.4 (horchi)
   - bugfix: fixed delete of timer attributes

2016-03-23: version 0.7.3 (horchi)
   - added: added field name to table serachtimers

2016-03-23: version 0.7.2 (horchi)
   - bugfix: fixed channel include/exclude of searchtimers

2016-03-23: version 0.7.1 (horchi)
   - change: fixed compile (missing header) on some environments
   - change: Update of TODO list
   - added:  timer-type field to timer tables (for planned features)

2016-03-22: version 0.7.0 (horchi/rechner)
   - added: advanced searchtimer: episodename, season, seasonpart, year, category, genre, tipp, noepgmatch,chexclude

2016-03-22: version 0.6.59 (horchi)
   - changed: search timer statement ordered by starttime and the configured channel order

2016-03-22: version 0.6.58 (horchi)
   - changed: removed reason from timers table

2016-03-21: version 0.6.57 (rechner)
   - changed: show timer actionflag

2016-03-21: version 0.6.56 (horchi)
   - added: auto alter for default value

2016-03-21: version 0.6.55 (rechner)
   - changed: max-width for channellogos in magazine view
   - fixed: filter in tables will be called, if table was updated
   - added: logoShowName

2016-03-21: version 0.6.54 (horchi)
   - changed: added default value für timer state

2016-03-19: version 0.6.53 (rechner)
   - changed: channellogos now img-tags

2016-03-18: version 0.6.52 (rechner)
   - bugfix: fixed content type of SVG image
   - added: support of sfg files in css
   - added: Filter in donetimers for title
   - changed: action-state in timer view

2016-03-18: version 0.6.51 (horchi)
   - added: added make update to Makefile

2016-03-18: version 0.6.5 (horchi)
   - bugfix: fixed content type of SVG image

2016-03-17: version 0.6.49 (horchi)
   - change: changed content type of SVG image

2016-03-17: version 0.6.48 (horchi)
   - bugfix: fixed path of SVG files

2016-03-16: version 0.6.47 (horchi)
   - added: extended filter of timer query (data/timers) (action, notaction and notstate)

2016-03-16: version 0.6.46 (horchi)
   - added: implemented max fail retries for autotimers with reuse of timer-row

2016-03-15: version 0.6.45 (horchi)
   - fixed: mising event id on manual timers

2016-03-15: version 0.6.44 (horchi)
   - fixed: init timezone lib
   - fixed: fixed error message at failed image load
   - fixed: fixed webif timer with 'vdr = auto'
   - added: support of SVG logos

2016-03-14: version 0.6.43 (rechner)
   - fixed: calculating from timezone to all times

2016-03-14: version 0.6.42 (horchi)
   - bugfix: fixed 'escape user defined sql strings'

2016-03-14: version 0.6.41 (horchi)
   - added: httpDevice to epgd.conf, epghttpd listen on this device instead of all devices

2016-03-14: version 0.6.40 (horchi)
   - change: merge of lib code with plugin

2016-03-14: version 0.6.39 (horchi)
   - change: Escape user defined sql strings for queries

2016-03-13: version 0.6.38 (rechner)
   - fixed: currentTime in webif is now system time from epg daemon server

2016-03-12: version 0.6.37 (rechner)
   - added: parameter for schedules menu in webif
   - added: records: headline for commonFolder
   - changed: doTimerJobs -> response-object name is now timers
   - changed: view of timersdone eual to timers
   - fixed: sort of hits is now numeric

2016-03-12: version 0.6.36 (horchi)
   - change: update of epgsearchdone.pl
   - added: README-import-epgsearch
   - added: epgsearchdone.pl to make install

2016-03-11: version 0.6.35 (horchi)
   - added: added perl script to import epgsearchdone.data

2016-03-03: version 0.6.34 (horchi)
   - added: check expression for quickTime updated (webif)

2016-03-02: version 0.6.33 (horchi)
   - added: max-age of post requests now set to 0

2016-03-02: version 0.6.32 (horchi)
   - added: @Now and @Next option to user times

2016-02-29: version 0.6.31 (horchi)
   - bugfix: fixed compile error

2016-02-29: version 0.6.30 (horchi)
   - added: config parameter for schedules menu

2016-02-25: version 0.6.29 (horchi)
   - changed: scraping now follow the category of the recoring strict

2016-02-24: version 0.6.28 (horchi)
   - changed: moved the python interface an the searchtimer api to lib/

2016-02-19: version 0.6.27 (rechner)
   - changed: records: sort also in subfolders
   - added: records: ESC canceled drag and drop and close menu

2016-02-16: version 0.6.25 (rechner)
   - change: query only pending an recording timer für timers?autotimer=x request

2016-02-15: version 0.6.24 (rechner)
   - added: show reason in timerlist

2016-02-15: version 0.6.23 (horchi)
   - bugfix: Fixed statement for already recorded check

2016-02-15: version 0.6.22 (horchi)
   - change: update searchtimer only on change

2016-02-13: version 0.6.21 (horchi)
   - change: prohibit searchtimer to create timer for already scheduled event

2016-02-11: version 0.6.20 (rechner)
   - change: help extend

2016-02-11: version 0.6.19 (horchi)
   - bugfix: Fixed searchtimer state

2016-02-11: version 0.6.18 (horchi)
   - bugfix: Removed DOS CRLF of source files

2016-02-10: version 0.6.16 (rechner)
   - change: data/save-timer and data/save-searchtimer: change start to starttime and stop to endtime
   - change: expanded suchtimer dialog

2016-02-10: version 0.6.15 (horchi)
   - bugfix: Fixed variable overflow

2016-02-10: version 0.6.14 (horchi)
   - added: Detail EPG fields to searchtimers (not used so far)

2016-02-09: version 0.6.13 (rechner)
   - bugfix: delete searchtimer form dialog failed
   - change: timerdialog: repeatFields "Episode" and "Episodenpart" deleted and season and seasonpart added
   - added: records: show recordingday

2016-02-09: version 0.6.12 (horchi)
   - bugfix: Fixed error on timer create (uninitialized variable)

2016-02-09: version 0.6.11 (horchi)
   - bugfix: Fixed problem with done states an searchtimers

2016-02-09: version 0.6.10 (horchi)
   - change: Improved log message at timer create
   - bugfix: Fixed problem with TCC mail count

2016-02-08: version 0.6.9 (horchi)
   - change: Fixed some compiler warnings
   - change: improved check for 'repeating' events aut timer creation

2016-02-07: version 0.6.8 (horchi)
   - change: Send TCC mail only one per timer
   - change: Try to fix compile problems by g++ 6

2016-02-05: version 0.6.7 (horchi)
   - bugfix: call systemd watchdog trigger at even more situations :( ....

2016-02-05: version 0.6.6 (horchi)
   - bugfix: fixed sql syntax error

2016-02-05: version 0.6.5 (horchi)
   - added: implemented store-donetimers for webif request

2016-02-05: version 0.6.4 (horchi)
   - added: support for timer creation at 'any' vdr
   - change: update of TODOs
   - added: log duration of http requests

2016-02-04: version 0.6.3 (horchi)
   - change: finelized new timerjobs design

2016-02-01: version 0.6.2 (horchi)
   - change: redesign of timerjobs, remove table timerdistribution

2016-02-01: version 0.6.1 (rechner)
   bugfix: remove deleted item from view in recordings
   change: if time could not be set in timpicker, because there are no events, automaticly a day will be added

2016-02-01: version 0.6.0 (horchi)
   - change: check constabel maximum only for full-update

2016-02-01: version 0.5.34 (horchi)
   - bugfix: Fixed parameter store

2016-02-01: version 0.5.33 (horchi)
   - bugfix: Now a maximum one constabel retries per 6 hours

2016-01-29: version 0.5.32 (horchi)
   - bugfix: Fixed delete of recording by webif

2016-01-29: version 0.5.31 (horchi)
   - change: TODO list update

2016-01-29: version 0.5.30 (horchi)
   - change: fixed field size

2016-01-28: version 0.5.29 (rechner)
   - change: all items in now-view have now the same height
   - change: recordings: new algo for print title,name and shorttext
   - bugfix: regex for quicktimes

2016-01-26: version 0.5.28 (rechner)
   - bugfix: magazine view fix, if less channels as visibile screen are available
   - bugfix: saving quicktimes
   - changed: show videofolder and available above records

2016-01-27: version 0.5.27 (horchi)
   - change: minor changes

2016-01-26: version 0.5.26 (rechner)
   - change: picktimers changed to quicktimers; no syntax label=time[~label=time...]
2016-01-26: version 0.5.25 (rechner)
   - bugfix: magazine: maxcols are depending now from screen or mac channels
   - bugfix: access deniend replaced with common error, if choose menu-item failed
   - change: get parameters in dialog options are not cached anymore
   - bugfix: no error popup at logoff
   - added: show videofolder and available in records

2016-01-20: version 0.5.24 (horchi)
   - bugfix:  fixed c&p bug in systemd notifications

2016-01-18: version 0.5.23 (horchi)
   - added:  support script epgd-showtimerat
   - added:  notification events during epg merge procedure
   - change: increased source field of table timerdistribution (to fit uuid)

2016-01-18: version 0.5.22 (horchi)
   - bugfix: implemented solution for 0.5.21

2016-01-18: version 0.5.21 (horchi)
   - bugfix: refix of 0.5.20 ;) -> workaround is to store the channellist at least once via webif

2016-01-17: version 0.5.20 (horchi)
   - bugfix: Fixed double channel listing in WEBIF/'Programme' tab

2016-01-15: version 0.5.19 (rechner)
   - change: handling of 409 -> ids for failed parameter

2016-01-15: version 0.5.18 (horchi)
   - bugfix: don't try to send mail without at leadt one receiver

2016-01-15: version 0.5.17 (horchi)
   - added: return ids of failed parameters for data/store-parameters
   - change: return all parameters, even the not yet configured for data/parameters
   - added: added watchdog notification during episode lookup and download

2016-01-15: version 0.5.16 (horchi)
   - bugfix: fixed crash at store of parameter with missing value

2016-01-14: version 0.5.15 (rechner)
   - change: add type to parameter and use it in webif
   - bugfix: parameter were cached after saving

2016-01-14: version 0.5.14 (horchi)
   - added: parameter type

2016-01-14: version 0.5.13 (horchi)
   - change: removed obsolete fields from table parameters

2016-01-13: version 0.5.12 (rechner)
   - change: show error message on state 409
   - change: save and delete timers: selected rows red, if this row failed
   - bugfix: repeat-tab on eventsdetail was empty on call same eventdetail again

2016-01-13: version 0.5.11 (horchi)
   - bugfix: fixed typo in regexp for parameter validation

2016-01-13: version 0.5.10 (horchi)
   - bugfix: fixed loglevel handling for argument (-l)
   - bugfix: fixed autoupdate on channelmap.conf changes
   - change: minor code review and adjustment of some loglevels

2016-01-13: version 0.5.9 (horchi)
   - bugfix: fixed regular expressions for parameter validation
   - bugfix: fixed return value on failed store of searchtimers
   - added:  system notification events during download

2016-01-12: version 0.5.8 (rechner)
   - change: extend search for repeats of eventdetail with shorttext
   - bugfix: dateformat uses tr (de.js)

2016-01-12: version 0.5.7 (horchi)
   -bugfix: fixed define for systemd watchdog

2016-01-12: version 0.5.6 (horchi)
   - added: sending TCC mails for all registarted web users

2016-01-12: version 0.5.5 (horchi)
   - added: new search criteria for webif
   - change: update of timer job interface for webif

2016-01-12: version 0.5.4 (horchi)
   - added: added missing parameter check by regular expression
   - added: added watchdog notifications during scraping

2016-01-11: version 0.5.3 (rechner)
   - change: frontend-parameter cleaned in parameters.c
   - bugfix: needLogin always changed to false on save-parameters

2016-01-11: version 0.5.2 (horchi)
   - change: Adapted systemd and pidfile options for epghttpd

2016-01-11: version 0.5.1 (horchi)
   - bugfix: fixed default for systemd in Make.config

2016-01-11: version 0.5.0 (horchi)
   - change: extended systemd interface (sd_watchdog_enabled)
   - added:  systemd notifications during epg update process
   - added:  support of pidfile (argument -i <pidfile>)

2016-01-08: version 0.4.2 (horchi)
   - change: extended systemd interface

2016-01-08: version 0.4.1 (horchi)
   - change: changed config parameter handling

2016-01-07: version 0.4.0 (horchi)
   - change: Cleanup history for timer jobs now configurable
   - added: Status interface for systemd -> activate/deactivate in Make.config

2016-01-06: version 0.3.2 (horchi)
   - change: Changed 'delete timer job' interface

2016-01-05: version 0.3.1b (horchi)
   - bugfix: Improved version check of revision control

2016-01-05: version 0.3.1a (horchi)
   - bugfix: Added version check to revision control

2016-01-05: version 0.3.1 (horchi)
   - added: Version control and git tagging helper functions to Makefile
   - added: Start versioning of http branch

2014-04-01: version 0.3.0a (horchi)
   - added: started new development branch - dont' use - pre alpha!
   - added: auto alter to DB API

2014-04-15: version 0.2.0 (louis)
   - added: scraper support

2014-03-23: version 0.1.16 (horchi)
   - bugfix: fixed type for userexit checksum

2014-03-21: version 0.1.15 (horchi)
   - added: added optional user defined procedure "userexit" called after data import

2014-03-19: version 0.1.14 (horchi)
   - bugfix: fixed image cleanup

2014-03-19: version 0.1.13 (horchi)
   - change: update images even if already imported
   - added:  uuid to eplists service login

2014-03-17: version 0.1.12 (horchi)
   - bugfix: major fix of 0.1.11!

2014-03-17: version 0.1.11
   - change: increased episodes.partname, episodes.comppartname to 300
   - change: added fields producer, other and camera
   - change: removed fields origtitle and team

2014-01-03: version 0.1.10
   - change: adapted epgdata plugin to modified header

2014-01-02: version 0.1.9
   - change: changed some fields to type Text due to row limit
   - change: increased shortreview to varchar 500

2013-12-31: version 0.1.8
   - change: increased field guest to 1000

2013-12-06: version 0.1.7
   - bugfix: fixed mem bug on initial start (at view create)

2013-12-05: version 0.1.6
   - bugfix: fixed mem bug on initial start (at procedure create)

2013-12-04: version 0.1.5
   - bugfix: fixed minor mem leak
   - change: changed coloum type of 'longdescription' from varchr to text

2013-12-04: version 0.1.4
   - bugfix: fixed insert handling with multimerge

2013-11-29: version 0.1.3
   - change: included procedures and views for multimerge
   - change: added 90 minutes more for series fetch at eplists.constabel.net

2013-11-20: version 0.1.2
   - change: changed merge flag in channelmap.conf yYnN not supportew anymore (preparation for feature ;))
   - change: updated bin-logging hint in README
   - change: increased shorttext and compshorttext to 300 chars, topic and guest to 500 chars
             therefore you have to alter your tables
   - change: download timeout now configurable
   - change: removed PIN from log message
   - added:  XML_PARSE_HUGE for libxml2 versions >= 20900

2013-10-28: version 0.1.1
   - change: fixed typos in README, added hint for epglv to README
   - bugfix: fixed typo of channelmap parsing
   - bugfix: Fixes at sql merge procedures by ckone
   - change: Rerouted error messages wich prohibit start of epgd to stderr
   - change: Improved epgd-tool (thanks to 3po)

2013-10-23: version 0.1.0
   - change: first release with epg merge
   - added:  new options EpgView, CheckInitial and UpdateThreshold
   - change  new layout channelmap table
   - added:  <merge>-parameter to channelmap.conf (see channelmap.conf for instructions)
   - added:  handling of the DVBs x-components (for example the audio and video track descriptions)

- Added possibilty to trigger EPG updates from your external EPG provider
    - execute "killall -HUP epgd" on command line


2013-09-27: version 0.0.8b
   - change: first alpha version with epg merge
   - added:  integrated sql procedures for epg merge (developed by ckone)
   - added:  automatic create of procedures and functions at initial start
   - added:  automatic create of analyze tables at initial start
   - change: improved reuse of stored epgdata files after dropall
   - change: improved cleanup of updated epgdata files
   - added:  new alternative view provided by 3PO
   - change: improved drop script

2013-09-23: version 0.0.8a
   - change: started devel branch for epg merge

2013-09-16: version 0.0.7
   - change: don't toggle updflg on series"
   - change: improved speed on image load"
   - bugfix: fixed bug on init with missing database (grabber plugin API changed!!)

2013-09-05: version 0.0.6
   - added:  init scripts and ebuild for gentoo - thanks to 3po
   - added:  show version (epgd -v)
   - added:  install of scripts with "make install"
   - added:  install of configuration (only if not already installed)
   - change: renamed to epgd-ls-channelids.pl to epgd-ls-channelids
   - change: updated init scripts
   - change: updated epgd-tool (request root password only if needed)
   - bugfix: fixed start with unknown parameter
   - added:  split busy state to "busy (events)" and "busy (images)"

2013-09-03: version 0.0.5
   - change: updated log message
   - change: updated db_helper and renamed to epgd-tool
   - change: improved drop-all script (now interactive) and renamed to epgd-dropall
   - change: added usage to getchannelid.pl and renamed to epgd-ls-channelids.pl
   - change: Make.config now fit PREFIX und DESTDIR rules - thanks to gda
   - added:  plausibility for channelmap.conf (ignoring ambiguous channel config)

2013-09-01: version 0.0.4
   - bugfix: fixed core on missing mysqld at start

2013-09-01: version 0.0.3
   - change: removed mysql dependency from upstart skript
   - change: improved error handling on download
   - change: 'make' and 'make install' now build/install plugins

2013-08-30: version 0.0.2
   - change: updated README
   - added:  DBAPI check on startup
   - added:  Store last update to vdrs table
   - added:  DEBUG switch to Make.config
   - bugfix: minor bug in dh_helper.sh
   - bugfix: fixed and renamend scripts/getchannelid.pl (config helper)

2013-08-28: version 0.0.1
   - first official release

2013-07-04: version 0.0.1-rc5
   - added: epgdata support

2013-07-01: version 0.0.1-rc4
   - added: 'at' now supported as lang eplist file suffix
   - added: extra coulumn 1-3 for optional eplist special fields

2013-03-11: version 0.0.1-rc3
   - minor bugfixes

2012-12-30: version 0.0.1-rc2
   - minor bugfixes

2012-12-19: version 0.0.1-rc1
   - initiale version
 * ------------------------------------
 */
