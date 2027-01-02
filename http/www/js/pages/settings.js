// Page "Einstellungen" – tabs: profile, channels, users, system (epgd backend)

import { state, hasRight, rights } from '../state.js';
import { get, post } from '../api.js';
import { busy, toast, toastError, dialog, confirmBox, stickyBar, saveBar, saveButton } from '../ui.js';
import { formatDateTime, sizeText, agoText } from '../utils.js';
import { icon } from '../icons.js';
import { vdrState, epgdState, startButton, remoteButton } from '../vdrstate.js';
import { field, checkbox, select } from '../forms.js';
import { adminLogin } from '../session.js';
import { loadProfile, loadChannels, loadVdrs, groupSort } from '../data.js';
import { md5 } from '../lib/md5.js';
import { getTheme, setTheme, accents } from '../theme.js';
import tr from '../../lang/de.js';
import { helpLink, helpButton, hasHelp } from './help.js';
import { logoButton, sourceBadges, visibleBox } from '../channelrow.js';
import { channelListTab, requestChannelList } from './channellist.js';

const trp = tr.pages.profile;
const trt = tr.pages.timerList;
const tre = tr.pages.eventDetail;

const tabs = {
   profile:  { label: 'Profil', build: profileTab },
   vdrs:     { label: 'VDRs', right: rights.configEdit, build: vdrsTab },
   channels: { label: tr.pages.options.editChannels.replace(' bearbeiten', ''), right: rights.configEdit, build: channelsTab },
   users:    { label: tr.pages.editUser.user, right: rights.configEdit, orAdmin: true, build: usersTab },
   system:   { label: 'System', right: rights.configEdit, orAdmin: true, build: systemTab }
};

const isAdmin = () => hasRight(rights.admin);

let cleanup = null;

// selected tab, kept while visiting other pages and in the browser (localStorage,
//   a convenience only - works without it too)

const TAB_KEY = 'epgd.tab.settings';
let lastTab = null;

try { lastTab = localStorage.getItem(TAB_KEY); }
catch (e) { /* no storage */ }

export function render($content, params = {}) {
   destroy();

   const avail = Object.keys(tabs).filter((k) => !tabs[k].right || hasRight(tabs[k].right) || (tabs[k].orAdmin && isAdmin()));
   const id = [params.tab, lastTab].find((t) => avail.includes(t)) || avail[0];

   lastTab = id;            // the menu link has no tab -> back to the last selected one

   try { localStorage.setItem(TAB_KEY, id); }
   catch (e) { /* no storage */ }
   const $body = $('<div class="tab-body">');

   $content.empty().append($('<section class="page page-settings">').append(
      $('<nav class="tabs" role="tablist">').append(avail.map((k) =>
         $('<a role="tab">').attr('href', '#settings?tab=' + k).text(tabs[k].label).toggleClass('active', k === id))),
      $body));

   cleanup = tabs[id].build($body) || null;
}

export function destroy() {
   cleanup?.();
   cleanup = null;
}

// ---------------------------------------------------------------------------
// helpers

async function loadParameters() {
   const data = await busy(get('data/parameters'));
   return data.parameters || [];
}

// save [{ name, value, owner }] – shows failed entries

async function saveParameters(list, labelOf = (p) => p.name) {
   if (!list.length) {
      toast('Keine Änderungen');
      return true;
   }

   try {
      const res = await busy(post('data/save-parameters', { parameters: list }));

      if (res.result && res.result.state != 200)
         throw Object.assign(new Error(res.result.message), { failed: res.result.failed });

      toast(tr.dataSaved);
      await loadProfile();
      return true;
   }
   catch (e) {
      const failed = e.failed || [];
      toast(failed.length ? tr.error.invalid + ': ' + failed.map((i) => labelOf(list[i])).join(', ') : e.message, { error: true });
      return false;
   }
}

// '?' button with the help of a setting (topic 'p_<name>' in the help section 'Einstellungen')
//   behind the label of a field, a checkbox or a parameter row

function withHelp($el, topic) {
   if (!hasHelp(topic))
      return $el;

   const $label = $el.children('.field-label, span, .sys-name').first();
   ($label.length ? $label : $el).append(helpButton(topic));
   return $el.addClass('has-help');
}

const hfield = (label, $input, topic, cls) => withHelp(field(label, $input, cls), topic);

const card = (title, ...content) => $('<section class="card settings-card">').append($('<h3>').text(title), ...content);

// hint how to get the admin right, needed for users, rights and critical parameters

function adminCard() {
   const tra = tr.pages.admin;

   return card(tra.label,
      $('<p>').text(tra.needed),
      state.profile.needLogin == 0
         ? $('<div class="btn-row">').append($('<button type="button" class="btn">').append(icon('user'), $('<span>').text(tr.pages.login.adminLogin)).on('click', () => adminLogin()))
         : null,
      $('<p class="dim small">').append(document.createTextNode(tra.howTo + ' '), $('<code>').text('epghttpd -A <' + tr.pages.login.userName + '>')));
}

const stripHtml = (s) => $('<div>').html(s).text();

// ---------------------------------------------------------------------------
// profile (user parameters, owner '@user')

function profileTab($body) {
   (async () => {
      let params;

      try { params = await loadParameters(); }
      catch (e) { return toastError(e); }

      const byName = Object.fromEntries(params.map((p) => [p.name, p]));
      const val = (n) => byName[n]?.value ?? byName[n]?.default ?? '';
      const controls = {};          // name -> () => value

      const vdrOpts = (auto) => (auto ? [{ value: '', label: 'Auto' }] : [])
         .concat(Object.values(state.vdrs).map((v) => ({ value: v.uuid, label: v.name })));

      // start page (stored as 'menu_<page>')

      const menuPages = ['overview', 'now', 'magazine', 'timeline', 'timerList', 'records', 'search'].map((k) =>
         ({ value: 'menu_' + k, label: k === 'timerList' ? tr.menu.timer : tr.menu[k] }));
      const startPages = menuPages.concat({ value: 'menu_last', label: 'zuletzt besuchte Seite' });

      const $start = select(startPages, val('startPage') || 'menu_now');
      const $logoPage = select(menuPages, val('logoPage') || 'menu_now');
      const $defVdr = select([{ value: '', label: '(erster VDR)' }, ...vdrOpts(false)], val('defaultVDRuuid'));
      const $quick = $('<textarea class="input" rows="5">').val(String(val('quickTimes')).replace(/~/g, '\n'));
      const $maxList = $('<input type="number" class="input input-num" min="1" max="999">').val(val('maxListEntries'));
      const $constabel = $('<input class="input" placeholder="https://www.eplists.de/eplist.cgi?action=login&login=…&secret=…">').val(val('constabelLoginPath'));

      controls.startPage = () => $start.val();
      controls.logoPage = () => $logoPage.val();
      controls.defaultVDRuuid = () => $defVdr.val() || '';
      controls.quickTimes = () => $quick.val().split('\n').map((l) => l.trim()).filter(Boolean).join('~');
      controls.maxListEntries = () => $maxList.val();
      controls.constabelLoginPath = () => $constabel.val();

      // naming modes

      const naming = [
         ['namingModeSerie', tre.scrapperSerieInfo + ' – ' + tr.pages.timer.timerList],
         ['namingModeSearchSerie', tre.scrapperSerieInfo + ' – ' + tr.pages.timer.searchTimerList],
         ['namingModeMovie', 'Filme / Sonstiges – ' + tr.pages.timer.timerList],
         ['namingModeSearchMovie', 'Filme / Sonstiges – ' + tr.pages.timer.searchTimerList]
      ].map(([name, label]) => {
         const $mode = select(trt.namingModes, parseInt(val(name), 10) || 0);
         const $tpl = $('<input class="input" placeholder="Template">').val(val(name + 'Template'));
         const sync = () => $tpl.toggle($mode.val() == 6);
         $mode.on('change', sync);
         sync();
         controls[name] = () => String($mode.val());
         controls[name + 'Template'] = () => $tpl.val();
         return hfield(label, $('<div class="stack">').append($mode, $tpl), 'p_namingMode');
      });

      const $chFormat = $('<input class="input" placeholder="z.B. HD,SD">').val(val('chFormat'));
      const $timerVdr = select(vdrOpts(true), val('timerDefaultVDRuuid'));
      const numInput = (name) => $('<input type="number" class="input input-num" min="0" max="99">').val(val(name));
      const $timerPrio = numInput('timerDefaultPriority');
      const $timerLife = numInput('timerDefaultLifetime');
      const $mail = $('<input type="email" class="input">').val(val('mailReceiver'));
      const mailTypes = Object.entries(trt.messageTypes).map(([k, l]) => ({ k, cb: checkbox(l, String(val('messageMailTypes')).includes(k)) }));
      const searchAdv = checkbox('Suchoptionen standardmäßig anzeigen', val('searchAdv') == 1);
      const sched = checkbox(trp.vdr.startWithSched, val('startWithSched') == 1);
      const notify = checkbox(trp.vdr.osdTimerNotify, val('osdTimerNotify') == 1);
      const $recSort = select([
         { value: 6, label: 'Neueste zuerst' }, { value: 5, label: 'Älteste zuerst' },
         { value: 1, label: 'Titel A–Z' }, { value: 2, label: 'Titel Z–A' }], val('recordSubFolderSort') || 6);

      controls.chFormat = () => $chFormat.val();
      controls.timerDefaultVDRuuid = () => $timerVdr.val() || '';
      controls.timerDefaultPriority = () => $timerPrio.val();
      controls.timerDefaultLifetime = () => $timerLife.val();
      controls.mailReceiver = () => $mail.val();
      controls.messageMailTypes = () => mailTypes.filter((m) => m.cb.$cb.prop('checked')).map((m) => m.k).join('');
      controls.searchAdv = () => searchAdv.$cb.prop('checked') ? '1' : '0';
      controls.startWithSched = () => sched.$cb.prop('checked') ? '1' : '0';
      controls.osdTimerNotify = () => notify.$cb.prop('checked') ? '1' : '0';
      controls.recordSubFolderSort = () => String($recSort.val());

      const $mailTest = $('<button type="button" class="btn">').text(tr.test).on('click', async () => {
         try {
            const res = await busy(post('data/sendmail', { receiver: $mail.val(), subject: 'checkMailAddress', body: 'it works', mimetype: '' }));
            res.result?.state == 200 ? toast(tr.dataSend) : toast(res.result?.message || tr.error.common, { error: true });
         }
         catch (e) { toastError(e); }
      });

      // compare against the values the form was initialized with (parameters may be missing in the response)

      const initial = Object.fromEntries(Object.entries(controls).map(([k, g]) => [k, g()]));

      const labels = {
         startPage: 'Startseite', logoPage: 'Seite hinter dem Logo', quickTimes: 'Schnellzeiten', maxListEntries: 'Max. Einträge',
         mailReceiver: trp.mailReceiver, chFormat: trt.chFormat,
         timerDefaultPriority: trt.prio, timerDefaultLifetime: trt.lifetime
      };

      $body.append($('<div class="settings-grid">').append(
         appearanceCard(),
         card('Oberfläche',
            hfield('Startseite', $start, 'p_startPage'),
            hfield('Seite hinter dem Logo', $logoPage, 'p_logoPage'),
            hfield('Standard-VDR', $defVdr, 'p_defaultVDRuuid'),
            hfield('Schnellzeiten (eine pro Zeile)', $('<div class="stack">').append($quick,
               $('<p class="dim small">').text('Bezeichnung=hh:mm, z.B. Primetime=20:15 – mit „!“ (Primetime=!20:15) keine Linie im Magazin. '
                  + 'Jetzt=@Now, Danach=@Next, gespeicherte Suche=@Name')), 'p_quickTimes'),
            hfield(stripHtml(trp.maxListEntries), $maxList, 'p_maxListEntries'),
            hfield('Constabel-Login', $constabel, 'p_constabelLoginPath')),
         card(tr.pages.timer.timerList,
            ...naming,
            $('<div class="row">').append(hfield(trt.chFormat, $chFormat, 'p_chFormat', 'grow'), hfield('VDR', $timerVdr, 'p_timerDefaultVDRuuid', 'grow')),
            $('<div class="row">').append(hfield(trt.prio, $timerPrio, 'p_timerDefaultPriority'), hfield(trt.lifetime, $timerLife, 'p_timerDefaultLifetime'))),
         card('Benachrichtigungen',
            hfield(trp.mailReceiver, $('<div class="row row-tight">').append($mail, $mailTest), 'p_mailReceiver'),
            hfield(trp.sendMessages, $('<div class="check-row">').append(mailTypes.map((m) => m.cb.$el)), 'p_mailReceiver')),
         card('Suche, Aufnahmen & VDR',
            withHelp(searchAdv.$el, 'p_searchAdv'),
            hfield(trp.record.subFolderSort, $recSort, 'p_recordSubFolderSort'),
            withHelp(sched.$el, 'p_startWithSched'), withHelp(notify.$el, 'p_osdTimerNotify'))),
         saveBar(async () => {
            const lines = $quick.val().split('\n').map((l) => l.trim()).filter(Boolean);
            const bad = lines.find((l) => !/^[^=]+=!?((([0-1]?[0-9]|2[0-4]):[0-5]?[0-9])|@\S*)$/.test(l));

            if (bad)
               return toast(tr.error.invalid + ': ' + bad, { error: true });

            const list = [];

            for (const [name, getter] of Object.entries(controls)) {
               const v = getter();
               if (String(initial[name]) !== String(v))
                  list.push({ name, value: v, owner: byName[name]?.owner || '@' + state.login.user });
            }

            if (await saveParameters(list, (p) => labels[p.name] || p.name))
               list.forEach((p) => { initial[p.name] = p.value; });
         }));
   })();
}

// appearance – stored per device, applied immediately

function appearanceCard() {
   const t = getTheme();

   const mode = $('<div class="seg seg-radio">').append(
      [['auto', 'Automatisch'], ['light', 'Hell'], ['dark', 'Dunkel']].map(([v, l]) =>
         $('<button type="button" class="btn">').text(l).toggleClass('active', t.mode === v)
            .on('click', function () { setTheme({ mode: v }); $(this).addClass('active').siblings().removeClass('active'); })));

   const $swatches = $('<div class="swatches">').append(accents.map((a) =>
      $('<button type="button" class="swatch">').attr({ title: a.name, 'aria-label': a.name })
         .css('--swatch', a.color || 'var(--accent-default)')
         .toggleClass('active', (t.accent || '') === a.color)
         .on('click', function () { setTheme({ accent: a.color }); $(this).addClass('active').siblings().removeClass('active'); })));

   return card('Darstellung',
      hfield('Theme', mode, 'p_theme'),
      hfield('Akzentfarbe', $swatches, 'p_theme'),
      $('<p class="dim small">').text('Gilt für dieses Gerät und wird sofort übernommen. „Automatisch“ folgt der Einstellung des Betriebssystems.'));
}

// ---------------------------------------------------------------------------
// channels: with a central channel list (table channellist) see channellist.js, else the order of the channelmap

function channelsTab($body) {
   let cleanup = null;
   let stopped = false;

   async function build() {
      let list = null;
      let error = null;

      // not available with an older epghttpd -> only the order of the channelmap

      try { list = await busy(get('data/channellist')); }
      catch (e) { /* ignore */ }

      // no central list so far -> create it by the channels of the master VDR

      if (!stopped && list && !list.entries.length) {
         $body.empty().append($('<p class="dim">').text('Kanalliste wird vom VDR geladen …'));

         try { list = await busy(requestChannelList()); }
         catch (e) { error = e.message; }
      }

      // EPG sources, not editable if the channelmap.conf can't be read

      let map = null;

      if (!stopped && list?.entries?.length) {
         try { map = await busy(get('data/channelmap')); }
         catch (e) { if (e.status !== 404) toastError(e); }
      }

      if (stopped)
         return;

      cleanup?.();
      $body.empty();
      cleanup = list?.entries?.length ? channelListTab($body, list, map, build) : channelOrderTab($body, error, build);
   }

   build();

   return () => {
      stopped = true;
      cleanup?.();
   };
}

// ---------------------------------------------------------------------------
// channel order of the channelmap: order (drag), visibility; reference list (channels.conf) to take the order from
//   name and group are maintained by the epg2vdr master from the VDR channels (read only here),
//   the list is ordered by the groups, a channel can be moved only within its group

function channelOrderTab($body, error, retry) {
   const trc = tr.pages.editChannels;
   let rows = buildRows();
   let ref = null;           // reference list [{ id, name }]
   let dirty = false;

   // stored order not yet grouped (e.g. after the groups were taken from the VDR) -> already grouped
   //   by loadChannels, ask to save

   const regrouped = state.channelsRegrouped;
   dirty = regrouped;

   const $regrouped = $('<p class="ch-regrouped">').append(icon('info'),
      $('<span>').text('Die Kanäle wurden nach ihren Gruppen geordnet, innerhalb der Gruppen in der bisherigen Reihenfolge. Zum Übernehmen speichern.')).toggle(regrouped);

   const $filter = $('<input type="search" class="input" placeholder="Filter (Name, Gruppe oder ID) …">').on('input', renderList);
   const head = visibleBox((on) => setVisible(filtered(), on));
   let boxes = [];           // the ones of the groups: { box, rows }
   const $list = $('<ol class="ch-list">');
   const $refBox = $('<div class="ch-ref">').hide();

   const $menu = $('<div class="seg seg-wrap">').append(
      $('<button type="button" class="btn">').append(icon('copy'), $('<span>').text(trc.menu.referenceList)).on('click', referenceDialog));

   $body.append(
      helpLink('optChannels'),
      error ? $('<div class="ch-regrouped ch-create">').append(icon('info'),
         $('<span>').text('Die Kanäle konnten nicht vom Master-VDR geladen werden: ' + error
            + ' Bis dahin lassen sich Kanäle nur innerhalb ihrer Gruppe verschieben.'),
         $('<button type="button" class="btn">').append(icon('refresh'), $('<span>').text('Erneut versuchen')).on('click', retry)) : null,
      $regrouped,
      stickyBar($('<div>').append($('<div class="toolbar">').append($filter, $menu, saveButton(save).addClass('ch-save')), $('<div class="ch-head">').append(head.$el))),
      $('<div class="ch-layout">').append($list, $refBox));

   function buildRows() {
      return state.channelOrder.map((id) => {
         const c = state.channels[id];
         return { id, name: c.name || '', group: c.group || '', visible: c.visible ?? 1, sources: c.sources || {} };
      });
   }

   function filtered() {
      const f = $filter.val().toLowerCase().trim();
      return f ? rows.filter((r) => r.name.toLowerCase().includes(f) || r.group.toLowerCase().includes(f) || r.id.toLowerCase().includes(f)) : rows;
   }

   function setVisible(rows, on) {
      rows.forEach((r) => { r.visible = on ? (r.visible | 1) : (r.visible & ~1); });
      dirty = true;
      renderList();
   }

   function renderList() {
      const list = filtered();
      const sortable = list.length === rows.length;

      head.update(list, sortable ? rows.length + ' Kanäle' : list.length + ' / ' + rows.length + ' Kanälen');
      $list.empty().toggleClass('no-sort', !sortable);

      const counts = {};
      list.forEach((r) => { counts[r.group] = (counts[r.group] || 0) + 1; });
      let group = null;
      boxes = [];

      for (const r of list) {
         if (r.group !== group) {
            group = r.group;
            const rows = list.filter((x) => x.group === r.group);
            const box = visibleBox((on) => setVisible(rows, on));
            box.update(rows);
            boxes.push({ box, rows });
            $('<li class="ch-group-head">').append($('<span class="ch-gap">'), box.$el, $('<span>').text(group || 'Ohne Gruppe'), $('<span class="dim">').text(counts[group]))
               .appendTo($list);
         }

         const vis = checkbox('', r.visible & 1);
         vis.$cb.attr('title', trc.checkWeb).on('change', function () { r.visible = this.checked ? r.visible | 1 : r.visible & ~1; dirty = true; head.update(filtered()); boxes.forEach((b) => b.box.update(b.rows)); });

         $('<li class="ch-item">').data('row', r).toggleClass('hidden-ch', !(r.visible & 1)).append(
            $('<span class="ch-handle">').attr('title', sortable ? 'Ziehen zum Sortieren' : 'Sortieren nur ohne Filter').html(icon('menu')),
            vis.$el,
            logoButton(r),
            $('<span class="ch-name">').append(
               r.name ? $('<span>').text(r.name) : $('<span class="dim">').text('(kein Name)')),
            $('<span class="ch-id dim">').text(r.id),
            sourceBadges(r.sources))
            .appendTo($list);
      }
   }

   // drag & drop with pointer events (mouse + touch)

   $list.on('pointerdown', '.ch-handle', function (ev) {
      if ($list.hasClass('no-sort'))
         return;

      ev.preventDefault();
      const $item = $(this).closest('.ch-item').addClass('dragging');
      const scroller = setInterval(() => {
         if (lastY < 70) window.scrollBy(0, -12);
         else if (lastY > window.innerHeight - 76) window.scrollBy(0, 12);
      }, 30);
      let lastY = ev.clientY;

      $(document).on('pointermove.chdrag', (e) => {
         lastY = e.clientY;
         const el = document.elementFromPoint(e.clientX, e.clientY)?.closest('.ch-item');

         // only within the group of the channel

         if (el && el !== $item[0] && $(el).data('row').group === $item.data('row').group) {
            const r = el.getBoundingClientRect();
            e.clientY < r.top + r.height / 2 ? $item.insertBefore(el) : $item.insertAfter(el);
         }
      }).on('pointerup.chdrag pointercancel.chdrag', () => {
         clearInterval(scroller);
         $(document).off('.chdrag');
         $item.removeClass('dragging');
         rows = $list.children('.ch-item').toArray().map((li) => $(li).data('row'));
         dirty = true;
      });
   });

   // reference list

   function referenceDialog() {
      const $text = $('<textarea class="input" rows="10" placeholder="channels.conf hier einfügen …">');

      dialog({
         title: trc.menu.referenceList, cls: 'dlg-form dlg-wide',
         content: $('<div class="form">').append(
            $('<p class="dim small">').text('Kanalliste (Format channels.conf) eines VDR einfügen. Danach lässt sich die Reihenfolge übernehmen.'),
            field(trc.menu.insertAsText, $text)),
         buttons: [
            { text: tr.cancel },
            { text: tr.apply, primary: true, click: () => { setReference(parseChannelsConf($text.val())); } }]
      });
   }

   function parseChannelsConf(text) {
      const list = [];

      for (const line of text.split('\n')) {
         const t = line.split(':');

         if (t.length > 11 && t[0] && line[0] !== ':')
            list.push({ name: t[0].split(/[,;]/)[0], id: t[3] + '-' + t[10] + '-' + t[11] + '-' + t[9] });
      }

      return list;
   }

   function setReference(list) {
      ref = list;

      if (!ref.length) {
         $refBox.hide();
         return toast(tr.error.noData, { error: true });
      }

      const known = new Set(rows.map((r) => r.id));

      $refBox.show().empty().append(
         $('<h4>').text(trc.menu.referenceList + ' (' + ref.length + ')'),
         $('<div class="btn-row">').append(
            $('<button type="button" class="btn btn-sm">').text(trc.menu.applyChannelSort).on('click', applyOrder),
            $('<button type="button" class="btn btn-sm btn-flat">').html(icon('close')).attr('title', tr.close).on('click', () => { ref = null; $refBox.hide(); })),
         $('<ul class="ch-ref-list">').append(ref.map((c) =>
            $('<li>').toggleClass('dim', !known.has(c.id)).append($('<b>').text(c.name), ' ', $('<span class="dim small">').text(c.id)))));
   }

   function applyOrder() {
      const pos = new Map(ref.map((c, i) => [c.id, i]));
      rows = rows.map((r, i) => ({ r, i })).sort((a, b) =>
         (pos.has(a.r.id) ? pos.get(a.r.id) : 1e6 + a.i) - (pos.has(b.r.id) ? pos.get(b.r.id) : 1e6 + b.i)).map((x) => x.r);
      rows = groupSort(rows);            // keep the groups together, the reference gives the order of the groups too
      dirty = true;
      toast('Reihenfolge übernommen');
      renderList();
   }

   async function save() {
      const channels = {};

      rows.forEach((r, i) => {
         channels[r.id] = { visible: r.visible, order: i + 1 };
      });

      try {
         const res = await busy(post('data/save-channels', { channels }));
         if (res.result && res.result.state != 200) throw new Error(res.result.message);
         toast(tr.dataSaved);
         dirty = false;
         $regrouped.hide();
         await loadChannels();

         // show the reloaded data: name and group may have been set by the epg2vdr master in the meantime,
         //   a channel which got its group that way is moved into it by loadChannels -> ask to save again

         rows = buildRows();
         dirty = state.channelsRegrouped;
         $regrouped.toggle(dirty);
         renderList();
      }
      catch (e) { toastError(e); }
   }

   renderList();

   const warn = (ev) => { if (dirty) { ev.preventDefault(); ev.returnValue = ''; } };
   window.addEventListener('beforeunload', warn);
   return () => window.removeEventListener('beforeunload', warn);
}

// ---------------------------------------------------------------------------
// users

const rightList = [
   ['config', 'umConfig'], ['configEdit', 'umConfigEdit'], ['admin', 'umAdmin'],
   ['timer', 'umTimer'], ['timerEdit', 'umTimerEdit'], ['searchTimer', 'umSearchTimer'], ['searchTimerEdit', 'umSearchTimerEdit'],
   ['fsk', 'umFsk'], ['recordings', 'umRecordings'], ['recordingsEdit', 'umRecordingsEdit']
];

function usersTab($body) {
   const tru = tr.pages.editUser;
   const $list = $('<div class="user-list">');
   const $edit = $('<div class="user-edit">');

   if (!isAdmin()) {
      $body.append($('<div class="settings-grid settings-grid-1">').append(adminCard()));
      return;
   }

   $body.append($('<div class="users-layout">').append(
      $('<div>').append($list, $('<button type="button" class="btn">').append(icon('plus'), $('<span>').text(tru.add)).on('click', () => editUser(null))),
      $edit));

   async function load(select) {
      try {
         const data = await busy(get('data/users'));
         const users = Object.values(data.users || {}).sort((a, b) => a.user.localeCompare(b.user));

         $list.empty().append(users.map((u) =>
            $('<button type="button" class="user-item">').toggleClass('inactive', u.active != 1).append(icon('user'),
               $('<span>').text(u.user), u.active != 1 ? $('<span class="dim small">').text(tru.inActive) : null)
               .on('click', function () { $list.find('.active').removeClass('active'); $(this).addClass('active'); editUser(u); })));

         if (!users.length)
            $list.append($('<p class="dim">').text('Noch keine Benutzer.'));

         if (select !== undefined)
            $list.find('.user-item').filter((i, el) => $(el).text().startsWith(select)).first().trigger('click');
      }
      catch (e) { toastError(e); }
   }

   function editUser(u) {
      const isNew = !u;
      u ||= { user: '', active: 1, rights: rights.timerEdit | rights.searchTimerEdit | rights.recordings };

      const $name = $('<input class="input" autocomplete="off">');
      const active = checkbox(tru.active, u.active == 1);
      const $pass = $('<input type="password" class="input" autocomplete="new-password">').attr('placeholder', isNew ? '' : 'leer lassen = unverändert');
      const boxes = rightList.map(([key, label]) => ({ mask: rights[key], cb: checkbox(tru.rights[label] || label, (u.rights & rights[key]) === rights[key]) }));

      // a right includes its sub rights -> check and lock them

      function syncRights() {
         for (const b of boxes) {
            const implied = boxes.some((o) => o !== b && o.mask > b.mask && (o.mask & b.mask) === b.mask && o.cb.$cb.prop('checked'));
            b.cb.$cb.prop('disabled', implied);
            if (implied) b.cb.$cb.prop('checked', true);
         }
      }

      let rightsChanged = false;
      boxes.forEach((b) => b.cb.$cb.on('change', () => { rightsChanged = true; syncRights(); }));
      syncRights();

      $edit.empty().append($('<div class="card">').append(
         $('<h3>').text(isNew ? tru.add : tru.user + ' ' + u.user),
         $('<div class="form">').append(
            isNew ? field(tr.pages.login.userName, $name) : null,
            active.$el,
            field(tr.pages.login.password, $pass),
            field(tru.rights.label, $('<div class="rights">').append(boxes.map((b) => b.cb.$el)))),
         $('<div class="btn-row">').append(
            !isNew && u.user !== state.login.user ? $('<button type="button" class="btn btn-danger">').append(icon('trash'), $('<span>').text(tr.del)).on('click', () => saveUser('D')) : null,
            $('<span class="dl-spacer">'),
            $('<button type="button" class="btn btn-primary">').append(icon('check'), $('<span>').text(tr.save)).on('click', () => saveUser(isNew ? 'C' : 'M')))));

      if (isNew)
         $name.trigger('focus');

      async function saveUser(st) {
         const d = { user: isNew ? $name.val().trim() : u.user, state: st };

         if (st === 'D') {
            if (!await confirmBox(tr.confirmDelete + ' (' + u.user + ')'))
               return;
         }
         else {
            if (!d.user)
               return toast(tr.error.emptyField.replace('$field$', tr.pages.login.userName), { error: true });

            const r = boxes.reduce((s, b) => s | (b.cb.$cb.prop('checked') ? b.mask : 0), 1);
            const a = active.$cb.prop('checked') ? 1 : 0;

            if (isNew || (rightsChanged && r !== u.rights)) d.rights = r;
            if (isNew || a !== u.active) d.active = a;
            if (isNew || $pass.val()) d.passwd = md5(d.user + $pass.val());
         }

         try {
            const res = await busy(post('data/save-users', { users: [d] }));
            if (res.Error || (res.result && res.result.state != 200)) throw new Error(res.Error || res.result.message);
            toast(st === 'D' ? tr.dataDeleted : tr.dataSaved);
            $edit.empty();
            load(st === 'D' ? undefined : d.user);
         }
         catch (e) { toastError(e); }
      }
   }

   load();
}

// ---------------------------------------------------------------------------
// VDRs: all rows of the vdrs table with details, delete a row, wake on lan

function vdrsTab($body) {
   const $grid = $('<div class="settings-grid vdr-grid">');

   $body.append(
      helpLink('optVdrs'),
      $grid);

   let canStart = false;          // start script configured
   let logoVersion = 0;           // released version of the central logos
   let centralLogos = false;
   let listVersion = 0;           // released version of the central channel list
   let jobs = null;               // pending timer jobs (shown at the epgd while it is busy)
   let pollTimer = null;          // refresh of the epgd card while it is busy (no push from the server)
   let watchUntil = 0;            // after 'EPG-Update starten' poll until the epgd reports busy
   let stopped = false;

   const POLL = 5000;             // [ms]

   async function loadJobs() {
      const tj = hasRight(rights.timer) ? await get('data/timers?notaction=A').catch(() => null) : null;
      jobs = tj ? (tj.timers || []).length : null;
   }

   async function load() {
      try {
         const [data] = await busy(Promise.all([get('data/vdrs?all=1&probe=1'), loadJobs()]));
         canStart = !!data.vdrstart;
         listVersion = data.channellistversion || 0;
         logoVersion = data.logoversion || 0;
         centralLogos = !!data.centrallogos;
         const vdrs = Object.entries(data.vdrs || {}).map(([uuid, v]) => ({ uuid, ...v }))
            .sort((a, b) => (a.uuid === 'epgd' ? -1 : b.uuid === 'epgd' ? 1 : 0)
               || (a.state === 'attached' ? 0 : 1) - (b.state === 'attached' ? 0 : 1)
               || (a.name || '').localeCompare(b.name || ''));

         $grid.empty().append(vdrs.map(vdrCard));

         if (!vdrs.length)
            $grid.append($('<p class="dim">').text(tr.error.noData));

         schedule(data.vdrs?.epgd);
      }
      catch (e) { toastError(e); }
   }

   // silent refresh of the epgd card only (without probing the VDRs)

   async function poll() {
      pollTimer = null;

      if (stopped)
         return;

      if (document.hidden)
         return schedule({ state: 'busy' });

      try {
         const [data] = await Promise.all([get('data/vdrs?all=1'), loadJobs()]);
         const v = data.vdrs?.epgd;

         if (stopped)
            return;

         if (v)
            $grid.children('.epgd-card').replaceWith(vdrCard({ uuid: 'epgd', ...v }));

         schedule(v);
      }
      catch (e) { schedule({ state: 'busy' }); }      // retry, the epgd may be restarting
   }

   function schedule(v) {
      clearTimeout(pollTimer);
      pollTimer = null;

      if (!stopped && v && ((v.state || '').startsWith('busy') || Date.now() < watchUntil))
         pollTimer = setTimeout(poll, POLL);
   }

   function vdrCard(v) {
      const isEpgd = v.uuid === 'epgd';
      const st = isEpgd ? null : vdrState(v, canStart);
      const es = isEpgd ? epgdState(v, jobs) : null;
      const kv = [];
      const add = (label, value) => value !== undefined && value !== null && value !== '' && kv.push($('<dt>').text(label), $('<dd>').append(value));

      add('UUID', $('<code class="small">').text(v.uuid));
      add('Version', v.version);
      add('Status', isEpgd ? $('<span>').append($('<span>').toggleClass('state-wait', es.long).toggleClass('state-ok', v.state === 'standby').text(es.text),
         es.wait ? $('<div class="small state-wait">').text(es.wait) : null)
         : $('<span>').toggleClass('state-ok', v.state === 'attached').text(st.text + (v.state && v.state !== 'attached' ? ' (' + v.state + ')' : '')));
      add('Master', v.master === 'Y' ? 'ja' : v.master === 'n' ? 'nein' : null);
      add('Aktiv', v.lastupdate ? $('<span>').attr('title', formatDateTime(v.lastupdate)).text(agoText(v.lastupdate)) : null);
      add('IP', v.ip);
      add('MAC', v.mac);
      add('SVDRP-Port', v.svdrp);
      add('osd2web-Port', isEpgd ? null : v.osd2webp > 0 ? $('<a target="_blank" rel="noopener">').attr('href', 'http://' + v.ip + ':' + v.osd2webp).text(v.osd2webp)
         : $('<span class="dim">').text('<unknown>'));
      add('PID', v.pid);
      add('DB-API', v.dbapi);
      add('Tuner', v.tunercount);
      add('Im Web freigegeben', isEpgd ? null : v.shareinweb ? 'ja' : 'nein');
      add('Gemeinsame Aufnahmen', isEpgd ? null : v.usecommonrecfolder ? 'ja' : 'nein');
      add('Videoverzeichnis', v.videodir);

      if (!isEpgd && listVersion && v.channelsync) {
         add('Kanalliste', channelSyncState(v));
         add('Kanäle aktualisieren', updateChannelsState(v));
      }

      if (!isEpgd && centralLogos && v.logosync)
         add('Kanallogos', logoState(v));

      if (v.videototal) {
         const used = v.videototal - (v.videofree || 0);
         add('Belegung', $('<div class="vdr-disk">').append(
            $('<div class="progress">').append($('<div>').css('width', Math.round(used * 100 / v.videototal) + '%')),
            $('<span class="dim small">').text(sizeText(used) + ' von ' + sizeText(v.videototal) + ', frei ' + sizeText(v.videofree || 0))));
      }

      return $('<section class="card settings-card vdr-card">').toggleClass('attached', v.state === 'attached').toggleClass('epgd-card', isEpgd).append(
         $('<h3 class="vdr-head">').append(icon(isEpgd ? 'disk' : 'tv'), $('<span>').text(v.name || v.uuid),
            $('<span class="badge vdr-state">').text(isEpgd ? 'epgd' : v.state || '?')),
         $('<dl class="kv">').append(kv),
         !isEpgd && listVersion && v.dbapi >= 9 ? channelSyncOption(v) : null,
         !isEpgd && centralLogos && v.logostate ? logoOption(v) : null,       // reported by epg2vdr if it is able to write logos
         isEpgd ? $('<div class="btn-row">').append(
            $('<button type="button" class="btn">').attr('title', 'Startet jetzt den EPG-Update-Lauf (Download bei den Providern, Abgleich, ...), sonst automatisch (siehe System › Uhrzeit des täglichen EPG-Updates).\nNur im Zustand standby möglich.')
               .prop('disabled', v.state !== 'standby').append(icon('refresh'), $('<span>').text('EPG-Update starten'))
               .on('click', () => updateEpg())) :
         $('<div class="btn-row">').append(
            remoteButton(v, ''),
            startButton(v, st, 'btn-ok'),
            $('<span class="dl-spacer">'),
            $('<button type="button" class="btn btn-danger">').append(icon('trash'), $('<span>').text(tr.del)).on('click', () => remove(v))));
   }

   // central channel list: state of the last sync ('sorted=85 missing=1 local=3 added=2 ...' or 'error=...')

   function channelSyncState(v) {
      const res = Object.fromEntries((v.channelsyncstate || '').split(' ').filter(Boolean).map((t) => t.split('=')));
      const errors = { nomatch: 'kein Kanal der Liste ist auf dem VDR vorhanden oder empfangbar, nichts geändert', backup: 'Sicherung der channels.conf fehlgeschlagen, nichts geändert' };
      const $s = $('<span>');

      if (res.error)
         return $s.addClass('state-wait').text('Fehler: ' + (errors[res.error] || res.error));

      if (v.channellistver !== listVersion)
         return $s.addClass('state-wait').text('neue Version noch nicht übernommen');

      const missing = (+res.missing || 0) - (+res.foreign || 0) - (+res.invalid || 0);

      return $s.append($('<span class="state-ok">').text('aktuell'),
         $('<div class="small dim">').text([+res.sorted ? res.sorted + ' sortiert' : null,
            +res.added ? res.added + ' angelegt' : null,
            +res.updated ? res.updated + ' aktualisiert' : null,
            +res.deleted ? res.deleted + ' gelöscht' : null,
            +res.foreign ? res.foreign + ' nicht empfangbar' : null,
            +res.invalid ? res.invalid + ' mit ungültigen Daten' : null,
            missing > 0 ? missing + ' fehlen auf dem VDR' : null,
            +res.local ? res.local + ' nicht in der Liste (Gruppe Lokal)' : null].filter(Boolean).join(', ')),
         +res.deferred ? $('<div class="small dim">').text(res.deferred + ' noch nicht gelöscht, weil benutzt (Timer, laufender Kanal, Übertragung oder OSD offen), wird alle 5 Minuten erneut versucht') : null,
         +res.blocked ? $('<div class="small state-wait vdr-blocked">').append(
            $('<span>').text(res.blocked + ' Kanäle nicht gelöscht: mehr als ein Viertel der Kanäle dieses VDR.'),
            $('<button type="button" class="btn">').append(icon('trash'), $('<span>').text('Trotzdem löschen')).on('click', () => deleteBlocked(v, res.blocked))) : null);
   }

   // setup option 'Update channels' of the VDR, reported by epg2vdr as part of the sync state ('auto' by older versions)
   //   the names of the list are taken from the master, he has to update them by himself and all others should not

   function updateChannelsState(v) {
      const modes = ['nein', 'nur Namen', 'nur PIDs', 'Namen und PIDs', 'neue Kanäle hinzufügen', 'neue Transponder hinzufügen'];
      const match = (v.channelsyncstate || '').match(/ (?:mode|auto)=(\d)/);

      if (!match)
         return null;

      const mode = +match[1];
      const master = v.master === 'Y';
      const best = master ? 3 : 2;
      const hint = mode === best ? null
         : mode > 3 ? 'Der VDR legt selbst neue Kanäle an, beim Sortieren landen sie in der Gruppe Lokal.'
         : master ? 'Der Abgleich der Kanalliste liest Namen und PIDs von diesem VDR, er sollte sie selbst aktualisieren.'
         : mode === 0 ? 'Geänderte PIDs kommen erst mit der nächsten gespeicherten Kanalliste, bis dahin können Bild oder Ton fehlen.'
         : (v.channelsync & 1) ? 'Der VDR übernimmt geänderte Namen nicht aus der Kanalliste, sondern erst wenn er den Sender empfängt.' : null;

      return $('<span>').append($('<span>').text(modes[mode] || mode),
         hint ? $('<div class="small state-wait vdr-hint">').append(
            $('<span>').text(hint + ' Empfohlen: „' + modes[best] + '“.'),
            $('<button type="button" class="btn">').append(icon('check'), $('<span>').text('Umstellen'))
               .prop('disabled', v.state !== 'attached').attr('title', v.state === 'attached' ? 'Ändert das Setup des VDR' : 'Nur bei verbundenem VDR möglich')
               .on('click', () => setUpdateChannels(v, best, modes[best]))) : null);
   }

   async function setUpdateChannels(v, mode, text) {
      if (!await confirmBox('Im Setup von ' + v.name + ' wird „Kanäle aktualisieren“ auf „' + text + '“ gestellt. Fortfahren?', 'Kanäle aktualisieren'))
         return;

      try {
         await busy(post('data/save-vdr', { uuid: v.uuid, channelsync: v.channelsync, updatechannels: mode }));
         toast(tr.dataSaved);
         setTimeout(() => { if (!stopped) load(); }, 2500);       // time for the VDR to apply it
      }
      catch (e) { toastError(e); }
   }

   // delete once without the limit of epg2vdr (bit 8)

   async function deleteBlocked(v, count) {
      if (!await confirmBox('Auf ' + v.name + ' werden ' + count + ' Kanäle gelöscht, die nicht in der zentralen Kanalliste stehen. Fortfahren?', 'Kanäle löschen'))
         return;

      try {
         await busy(post('data/save-vdr', { uuid: v.uuid, channelsync: v.channelsync | 8 }));
         toast(tr.dataSaved);
         setTimeout(() => { if (!stopped) load(); }, 2500);
      }
      catch (e) { toastError(e); }
   }

   // options of a VDR, bitmask 'channelsync'

   function channelSyncOption(v) {
      const options = [
         { bit: 1, label: 'Fehlende Kanäle anlegen und vorhandene aktualisieren',
            confirm: 'Auf ' + v.name + ' werden ab jetzt Kanäle der zentralen Kanalliste angelegt, die dort fehlen und empfangbar sind, und die Empfangsdaten vorhandener Kanäle aktualisiert.' },
         { bit: 2, label: 'Kanäle nach der zentralen Kanalliste sortieren',
            confirm: 'Die Kanalliste von ' + v.name + ' wird ab jetzt nach der zentralen Kanalliste sortiert. Kanäle, die dort fehlen, kommen ans Ende in die Gruppe „Lokal“.' },
         { bit: 4, label: 'Kanäle löschen, die nicht in der zentralen Kanalliste stehen',
            confirm: 'Auf ' + v.name + ' werden ab jetzt Kanäle gelöscht, die nicht in der zentralen Kanalliste stehen (nur Quellen, die in der Liste vorkommen). '
               + 'Kanäle mit Timer und gerade benutzte bleiben, bis sie frei sind.' }];

      return $('<div class="vdr-sync">').append(options.map((o) => {
         const cb = checkbox(o.label, v.channelsync & o.bit);

         cb.$cb.on('change', async function () {
            const on = this.checked;

            if (on && !await confirmBox(o.confirm, 'Kanalliste übernehmen')) {
               this.checked = false;
               return;
            }

            const sync = (on ? v.channelsync | o.bit : v.channelsync & ~o.bit) & 7;

            try {
               await busy(post('data/save-vdr', { uuid: v.uuid, channelsync: sync }));
               v.channelsync = sync;
               toast(tr.dataSaved);
               setTimeout(() => { if (!stopped) load(); }, sync ? 2500 : 0);       // time for the VDR to apply it
            }
            catch (e) { this.checked = !on; toastError(e); }
         });

         return cb.$el;
      }));
   }

   // logos: state of epg2vdr ('files=78 written=3 ... dir=/path', dir is the last one)

   function logoState(v) {
      const errors = { foreign: 'das Verzeichnis enthält fremde Dateien, bitte ein leeres angeben', write: 'das Verzeichnis ist nicht beschreibbar', empty: 'keine Logos erhalten', path: 'ungültiges Verzeichnis' };
      const [, values, dir] = (v.logostate || '').match(/^(.*?) ?(?:dir=(.*))?$/);
      const res = Object.fromEntries(values.split(' ').filter(Boolean).map((t) => t.split('=')));
      const $dir = dir ? $('<div class="small dim">').text(dir) : null;

      if (!logoVersion)
         return $('<span class="state-wait">').text('noch nicht ausgerollt (Kanäle › Aktionen › Kanallogos)');

      if (res.error)
         return $('<span>').append($('<span class="state-wait">').text('Fehler: ' + (errors[res.error] || res.error)), $dir);

      if (v.logover !== logoVersion)
         return $('<span class="state-wait">').text('neue Version noch nicht übernommen');

      return $('<span>').append($('<span class="state-ok">').text('aktuell, ' + (res.files || 0) + ' Logos'), $dir);
   }

   function logoOption(v) {
      const cb = checkbox('Kanallogos auf diesen VDR schreiben', v.logosync);
      const $dir = $('<input type="text" maxlength="200" spellcheck="false">').val(v.logodir || '').attr('placeholder', 'Vorgabe von epg2vdr');
      const $field = field('Logo-Verzeichnis auf dem VDR', $dir).toggle(!!v.logosync);

      const store = async () => {
         try {
            await busy(post('data/save-vdrlogos', { uuid: v.uuid, enabled: cb.$cb.prop('checked'), dir: $dir.val().trim() }));
            toast(tr.dataSaved);
            setTimeout(() => { if (!stopped) load(); }, 2500);       // time for the VDR to apply it
         }
         catch (e) {
            cb.$cb.prop('checked', !!v.logosync);
            toastError(e);
         }
      };

      cb.$cb.on('change', store);
      $dir.on('change', store);

      cb.$el.append(helpButton('chLogos'));

      return $('<div class="vdr-sync">').append(cb.$el, $field);
   }

   async function updateEpg() {
      try {
         const res = await busy(get('data/updateepg'));
         if (res.result && res.result.state != 200) throw new Error(res.result.message);
         toast('EPG-Update gestartet, das dauert einige Minuten');
         watchUntil = Date.now() + 30000;      // the epgd needs some seconds to report busy
         schedule({ state: 'busy' });
      }
      catch (e) { toastError(e); }
   }

   async function remove(v) {
      const warn = v.state === 'attached' ? '\nDer VDR ist verbunden und trägt sich wieder ein!' : '';

      if (!await confirmBox(tr.confirmDelete + ' (VDR ' + v.name + ', ' + v.ip + ')' + warn))
         return;

      try {
         const res = await busy(post('data/delete-vdrs', { delete: [v.uuid] }));
         toast(res.result?.message || tr.dataDeleted);
         await loadVdrs().catch(() => {});      // VDR selection of the top bar
         load();
      }
      catch (e) { toastError(e); }
   }

   load();

   return () => {
      stopped = true;
      clearTimeout(pollTimer);
   };
}

// ---------------------------------------------------------------------------
// system: login requirement + epgd backend parameters (generic by type)

const ptNum = 0, ptTime = 1, ptBool = 2, ptAscii = 3, ptBitMask = 4;

// parameters sharing one help text

const helpAlias = {
   updateTime: 'updateAt',
   minEventTime: 'eventTime', maxEventTime: 'eventTime',
   maxImagesPerEvent: 'getEpgImages',
   seriesEnabled: 'series', seriesUrl: 'series', seriesPort: 'series', seriesMail: 'series', seriesStoreToFs: 'series',
   scrapEpg: 'scrap', scrapRecordings: 'scrap', scrapMovieDbApiKey: 'scrap',
   hlsPath: 'cachePath',
   recCompleteMinPctVps: 'recCompleteMinPct',
   logoPath: 'logo', logoSuffix: 'logo', logoById: 'logo', logoUpperCase: 'logo', logoShowName: 'logo', channelLogoUrl: 'logo'
};

// what a valid value of the parameter looks like

function formatHint(p) {
   return trp.system.paramFormats?.[p.name] || 'Format: ' + p.valexp;
}

function systemTab($body) {
   (async () => {
      let params;

      try { params = await loadParameters(); }
      catch (e) { return toastError(e); }

      const controls = [];
      const needLogin = params.find((p) => p.name === 'needLogin');
      const nl = checkbox(tr.pages.login.needLogin, needLogin?.value == 1);

      nl.$cb.on('change', async function () {
         if (!this.checked)
            return;

         // only allow if there is an active user (else one would lock oneself out)

         try {
            const data = await get('data/users');
            if (!Object.values(data.users || {}).some((u) => u.active == 1)) {
               this.checked = false;
               toast('Zuerst einen aktiven Benutzer anlegen (Tab „Benutzer“).', { error: true });
            }
         }
         catch (e) { this.checked = false; toastError(e); }
      });

      if (needLogin?.admin && !isAdmin())
         nl.$cb.prop('disabled', true);
      else if (needLogin)
         controls.push({ p: needLogin, get: () => nl.$cb.prop('checked') ? '1' : '0' });

      // groups, order and titles from the language file, unknown parameters in a group at the end (by name)

      const titles = trp.system.params || {};
      const groups = (trp.system.groups || []).map((g) => ({ ...g, $table: $('<div class="sys-params">') }));
      const others = { label: trp.system.others, params: [], $table: $('<div class="sys-params">') };
      const groupOf = (p) => groups.find((g) => g.params.includes(p.name)) || others;
      const rank = (p) => groupOf(p).params.indexOf(p.name);

      for (const p of params.filter((x) => x.owner === 'epgd').sort((a, b) => (rank(a) - rank(b)) || a.name.localeCompare(b.name))) {
         const v = p.value ?? p.default ?? '';
         let $ctl;

         if (p.admin && !isAdmin())
            $ctl = $('<input class="input" disabled>').val(v).attr('title', tr.pages.admin.needed);
         else if (p.type === ptTime || p.readonly)
            $ctl = $('<span class="field-value">').text(p.type === ptTime && +v ? formatDateTime(+v) : v);
         else if (p.type === ptBool) {
            const cb = checkbox('', v == 1);
            $ctl = cb.$el;
            controls.push({ p, get: () => cb.$cb.prop('checked') ? '1' : '0' });
         }
         else if (p.type === ptBitMask) {
            const set = String(v).split(',');
            const cbs = (p.options || []).map((o) => ({ o, cb: checkbox(o, set.includes(o)) }));
            $ctl = $('<div class="check-row">').append(cbs.map((x) => x.cb.$el));
            controls.push({ p, get: () => cbs.filter((x) => x.cb.$cb.prop('checked')).map((x) => x.o + ',').join(''), bitmask: true });
         }
         else if (p.options?.length) {
            // fixed values (e.g. the encoders available on the epgd host), labels from the language file,
            //   a stored value which isn't possible (any more) is kept and marked

            const labels = trp.system.paramOptions?.[p.name] || {};
            const label = (o) => typeof labels === 'function' ? labels(o, p.options) : labels[o] ?? o;
            const opts = p.options.map((o) => ({ value: o, label: label(o) }));

            if (!p.options.includes(String(v)))
               opts.push({ value: String(v), label: label(String(v)) + ' (nicht verfügbar)' });

            const $sel = select(opts, v);
            $ctl = $sel;
            controls.push({ p, get: () => $sel.val(), $in: $sel });
         }
         else {
            const $in = $('<input class="input">').val(v).attr('placeholder', p.default || '');
            if (p.type === ptNum) $in.addClass('input-num').attr('inputmode', 'numeric');
            $ctl = $in;
            controls.push({ p, get: () => $in.val(), $in });

            // check while typing, an invalid value is marked with a hint to the format

            if (p.valexp) {
               const re = new RegExp(p.valexp);
               const $hint = $('<div class="field-error">').text(formatHint(p)).hide();
               const check = () => {
                  const ok = re.test($in.val());
                  $in.toggleClass('invalid', !ok).attr('aria-invalid', ok ? null : 'true');
                  $hint.toggle(!ok);
               };

               $in.on('input', check);
               $ctl = $('<div class="field-check">').append($in, $hint);
               check();
            }
         }

         const topic = 'p_' + (helpAlias[p.name] || p.name);

         groupOf(p).$table.append($('<div class="sys-row">').append(withHelp($('<label class="sys-name">').append($('<span>').text(titles[p.name] || p.name))
            .attr('title', p.name + (p.valexp ? ' – Format: ' + p.valexp : '')), topic), $ctl));
      }

      $body.append($('<div class="settings-grid settings-grid-1">').append(
         isAdmin() ? null : adminCard(),
         card(tr.pages.login.label, withHelp(nl.$el, 'p_needLogin')),
         [...groups, others].filter((g) => g.$table.children().length).map((g) => card(g.label, g.$table))),
         saveBar(async () => {
            const list = [];

            for (const c of controls) {
               const v = c.get();
               const old = c.p.value ?? c.p.default ?? '';
               const norm = (s) => c.bitmask ? String(s).split(',').filter(Boolean).sort().join(',') : String(s);

               if (norm(v) === norm(old))
                  continue;

               if (c.p.valexp && c.$in && !new RegExp(c.p.valexp).test(v)) {
                  c.$in.trigger('focus');
                  return toast('Ungültiger Wert bei „' + (titles[c.p.name] || c.p.name) + '“: ' + formatHint(c.p), { error: true });
               }

               list.push({ name: c.p.name, value: v, owner: c.p.owner });
            }

            if (await saveParameters(list, (p) => titles[p.name] || p.name)) {
               list.forEach((x) => { const p = params.find((q) => q.name === x.name && q.owner === x.owner); if (p) p.value = x.value; });

               if (list.some((x) => x.name === 'needLogin'))
                  setTimeout(() => location.reload(), 800);
            }
         }));
   })();
}
