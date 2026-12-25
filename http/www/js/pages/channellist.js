// Tab "Kanäle" of the settings with a central channel list (table channellist): groups and channels
//   in the order of the VDRs, saving releases the list to the VDRs which take it (see tab VDRs)

import { state } from '../state.js';
import { get, post } from '../api.js';
import { busy, toast, toastError, dialog, confirmBox, stickyBar, saveButton } from '../ui.js';
import { icon, iconButton } from '../icons.js';
import { field, checkbox, select } from '../forms.js';
import { loadChannels } from '../data.js';
import { logoButton, sourceBadges } from '../channelrow.js';
import { channelpediaDialog, mergeData } from '../channelpedia.js';
import { sourcesDialog, sourceProblems } from '../channelsources.js';
import { helpLink } from './help.js';
import tr from '../../lang/de.js';

// name without decoration prefix like '->' (as epg2vdr does)

const cleanName = (name) => name.replace(/^[->=*~ ]+/, '') || name;

// ---------------------------------------------------------------------------
// let the master VDR store its channels as central list, done asynchronous by epg2vdr -> wait for it
//   stamp: the one of the actual list which is to be replaced, 0 if there is none

export async function requestChannelList(stamp = 0) {
   try { await post('data/init-channellist', { force: !!stamp }); }
   catch (e) { if (stamp || e.status !== 409) throw e; }          // 409: created by someone else in the meantime

   for (let i = 0; i < 20; i++) {
      await new Promise((r) => setTimeout(r, 1000));
      const list = await get('data/channellist');

      if (list.entries.length && list.stamp !== stamp)
         return list;
   }

   throw new Error('Der VDR hat die Kanalliste noch nicht gespeichert (siehe Log des VDR).');
}

// list which was taken by the user from the VDR -> show it in the order of the VDR

let takenStamp = null;

async function replaceByVdr(stamp, done) {
   if (!await confirmBox('Die Kanalliste wird durch die Kanäle und Gruppen des Master-VDR ersetzt, Reihenfolge und Gruppen von hier gehen verloren. Fortfahren?', 'Vom VDR übernehmen'))
      return;

   try {
      takenStamp = (await busy(requestChannelList(stamp))).stamp;
      toast('Kanalliste vom VDR übernommen');
      await done();
   }
   catch (e) { toastError(e); }
}

// ---------------------------------------------------------------------------
// apply the previous order of the web interface (channelmap) to a list which was just created by the VDR:
//   channels unknown to the web interface go to the end of their group, groups without
//   any known channel stay behind the group they follow at the VDR

export function mergeOrder(entries, order) {
   const rank = new Map(order.map((id, i) => [id, i]));
   const blocks = [{ head: [], channels: [], rank: -1 }];         // the first one: channels without group

   for (const e of entries) {
      if (e.type === 'G') blocks.push({ head: [e], channels: [], rank: Infinity });
      else blocks[blocks.length - 1].channels.push(e);
   }

   const pos = (e) => rank.get(e.id) ?? Infinity;

   blocks.forEach((b, i) => {
      b.channels = b.channels.map((e, n) => ({ e, n })).sort((a, c) => (pos(a.e) === pos(c.e) ? a.n - c.n : pos(a.e) - pos(c.e))).map((x) => x.e);

      if (i > 0) {
         const first = b.channels.length ? pos(b.channels[0]) : Infinity;
         b.rank = first < Infinity ? first : blocks[i - 1].rank;  // same rank -> stable behind the previous one
      }
   });

   return blocks.sort((a, b) => a.rank - b.rank).flatMap((b) => [...b.head, ...b.channels]);
}

// ---------------------------------------------------------------------------
// map: EPG sources of the channels by the channelmap.conf (data/channelmap), null if not available,
//   read only if it has syntax errors (map.errors)

export function channelListTab($body, list, map, reload) {
   const trc = tr.pages.editChannels;

   // items: { type: 'G', name, number } or { type: 'C', id, name, visible, sources, data, state }
   //   state: 'neu' or 'aktualisiert' if imported and not saved yet, removed: dropped with the next save

   //   never saved so far -> keep the order known from the web interface

   const fresh = !list.version && list.stamp !== takenStamp;
   const entries = fresh ? mergeOrder(list.entries, state.channelOrder) : list.entries;
   const syntaxErrors = map?.errors || [];
   const editable = !!map && !syntaxErrors.length;
   const mapChanges = new Map();                  // channel id -> changed EPG sources
   let items = entries.map((e) => e.type === 'G' ? { type: 'G', name: e.name || '', number: e.number || 0 } : channelItem(e.id, e.name, e.data));
   const listed = new Set(items.map((i) => i.id));

   // channels which are only part of the channelmap - the epgd removes the ones without a source with a delay

   let others = state.channelOrder.filter((id) => !listed.has(id) && (!editable || map.channels[id])).map((id) => channelItem(id));
   let unreleased = list.stamp > list.version;
   let dirty = false;
   const $save = saveButton(save).addClass('ch-save');

   const $filter = $('<input type="search" class="input" placeholder="Filter (Name, Gruppe oder ID) …">').on('input', renderList);
   const $count = $('<span class="dim">');
   const $unmapped = button('alert', 'Ohne EPG-Quelle', () => { $unmapped.toggleClass('active'); renderList(); })
      .attr('title', 'Nur Kanäle ohne Zuordnung zu einer EPG-Quelle zeigen').toggle(!!map);
   const $faulty = button('alert', 'Fehlerhaft', () => { $faulty.toggleClass('active'); renderList(); })
      .attr('title', 'Nur Kanäle mit fehlerhafter Zuordnung der EPG-Quellen zeigen').hide();
   const $list = $('<ol class="ch-list ch-central">');
   const $others = $('<ol class="ch-list no-sort">');

   $body.append(
      helpLink('optChannels'),
      unreleased ? $('<p class="ch-regrouped">').append(icon('info'),
         $('<span>').text(fresh ? 'Das ist deine bisherige Kanalliste, ergänzt um die übrigen Kanäle des VDR. Kanäle lassen sich jetzt auch in andere Gruppen verschieben. An die VDRs geht die Liste erst nach dem Speichern.'
            : 'Diese Liste ist noch nicht gespeichert, die VDRs übernehmen sie erst nach dem Speichern.')) : null,
      fileErrors(),
      stickyBar($('<div class="toolbar">').append($filter, $count, $('<div class="seg seg-wrap">').append(
         $unmapped, $faulty,
         button('plus', 'Neue Gruppe', () => groupDialog()),
         button('check', 'Alle sichtbar', () => setVisible(true)),
         button('close', 'Alle ausblenden', () => setVisible(false)),
         button('down', 'channelpedia …', importDialog).attr('title', 'Neue Kanäle und geänderte Empfangsdaten von channelpedia.yavdr.com importieren'),
         button('tv', 'Vom VDR übernehmen', () => replaceByVdr(list.stamp, reload))), $save)),
      $('<p class="dim small">').text(list.vdrs?.length ? 'Speichern verteilt die Liste an: ' + list.vdrs.join(', ')
         : 'Bisher übernimmt kein VDR diese Liste, einschalten unter Einstellungen › VDRs.'),
      $list, $others);

   // the button is active only if there is something to save

   function setDirty(on) {
      dirty = on;
      const any = dirty || mapChanges.size > 0 || others.some((i) => i.removed);
      $save.prop('disabled', !any && !unreleased).attr('title', any ? 'Es gibt ungespeicherte Änderungen' : unreleased ? 'Die Liste ist noch nicht gespeichert' : 'Keine Änderungen');
   }

   function button(ico, label, fn) {
      return $('<button type="button" class="btn">').append(icon(ico), $('<span>').text(label)).on('click', fn);
   }

   function channelItem(id, name, data) {
      const c = state.channels[id] || {};
      return { type: 'C', id, name: c.name || name || '', visible: c.visible ?? 1, data,
         sources: map ? mapChanges.get(id) || map.channels[id] || [] : c.sources || {} };
   }

   // number like VDR does it: consecutive, a group may set a higher start number

   function numbers() {
      const map = new Map();
      let n = 1;

      for (const i of items) {
         if (i.type === 'C') { if (!i.removed) map.set(i, n++); }
         else if (i.number > n) n = i.number;
      }

      return map;
   }

   const isUnmapped = (i) => !!map && !i.removed && !i.sources.length;

   // what is wrong with the EPG sources of a channel -> list of messages

   function problemsOf(i) {
      if (!map || i.removed)
         return [];

      const res = sourceProblems(i.sources, map);

      // problems of the lines in the file, solved if the sources are changed here

      if (!mapChanges.has(i.id)) {
         (map.problems || []).filter((p) => p.channels.includes(i.id)).forEach((p) => res.push('Zeile ' + p.line + ': ' + p.text));
         syntaxErrors.filter((e) => e.text.split('/')[0].split(/[\s=,]+/).includes(i.id)).forEach((e) => res.push('Zeile ' + e.line + ': Syntaxfehler, ' + e.text.trim()));
      }

      return res;
   }

   // syntax errors and the problems of channels which are not part of the page

   function fileErrors() {
      const shown = new Set([...items, ...others].map((i) => i.id));
      const rest = (map?.problems || []).filter((p) => !p.channels.some((id) => shown.has(id)));

      if (!syntaxErrors.length && !rest.length)
         return null;

      return $('<div class="ch-regrouped ch-errors">').append(icon('alert'), $('<div>').append(
         $('<div>').text(syntaxErrors.length ? 'Die channelmap.conf hat Syntaxfehler. Der epgd übernimmt sie nicht und die EPG-Quellen lassen sich hier nicht bearbeiten, bis die Datei korrigiert ist:'
            : 'Fehlerhafte Zeilen in der channelmap.conf:'),
         $('<ul>').append(syntaxErrors.map((e) => $('<li>').append('Zeile ' + e.line + ': ', $('<code>').text(e.text.trim()))),
            rest.map((p) => $('<li>').text('Zeile ' + p.line + ': ' + p.text)))));
   }

   function problemBadge(i) {
      const list = problemsOf(i);

      return list.length ? $('<button type="button" class="badge ch-problem">').attr('title', list.join('\n')).append(icon('alert'), $('<span>').text('Fehler'))
         .on('click', () => dialog({
            title: 'EPG-Quellen: ' + (i.name || i.id),
            content: $('<ul>').append(list.map((t) => $('<li>').text(t))),
            buttons: [{ text: tr.close }]
         })) : null;
   }

   // filtered items with the group they belong to, matching the group name shows the whole group

   function filtered() {
      const f = $filter.val().toLowerCase().trim();
      const unmapped = $unmapped.hasClass('active');
      const faulty = $faulty.hasClass('active');
      const match = (i, group) => (!unmapped || isUnmapped(i)) && (!faulty || problemsOf(i).length > 0) && (!f || [i.name, i.id, group?.name || ''].some((t) => t.toLowerCase().includes(f)));
      const res = [];
      let group = null;

      for (const i of items) {
         if (i.type === 'G') group = i;
         else if (match(i, group)) res.push({ i, group });
      }

      return { all: !f && !unmapped && !faulty, res, others: others.filter((i) => match(i)) };
   }

   function setVisible(on) {
      const { res, others: rest } = filtered();
      [...res.map((r) => r.i), ...rest].forEach((i) => { i.visible = on ? i.visible | 1 : i.visible & ~1; });
      setDirty(true);
      renderList();
   }

   // ------------------------------------------------------------------------
   // list

   function renderList() {
      const faulty = [...items, ...others].filter((i) => i.type === 'C' && problemsOf(i).length).length;

      $faulty.toggle(faulty > 0).children('span').text('Fehlerhaft (' + faulty + ')');

      if (!faulty)
         $faulty.removeClass('active');         // the last one is solved

      const { all, res, others: rest } = filtered();
      const no = numbers();
      const total = items.filter((i) => i.type === 'C' && !i.removed).length;

      $unmapped.children('span').text('Ohne EPG-Quelle (' + [...items, ...others].filter((i) => i.type === 'C' && isUnmapped(i)).length + ')');
      $count.text(all ? total + ' Kanäle' : res.length + ' / ' + total);
      $list.empty().toggleClass('no-sort', !all);

      if (all)
         items.forEach((i) => $list.append(i.type === 'G' ? groupRow(i, true) : channelRow(i, no.get(i))));
      else {
         let group = null;

         for (const r of res) {
            if (r.group && r.group !== group)
               $list.append(groupRow(r.group, false));

            group = r.group;
            $list.append(channelRow(r.i, no.get(r.i)));
         }
      }

      $others.empty().toggle(rest.length > 0);

      if (rest.length)
         $others.append($('<li class="ch-group-head">').append($('<span>').text('Nicht in der Kanalliste'),
            $('<span class="dim">').text(rest.length + ' – nur aus der channelmap, wird nicht verteilt'),
            editable ? $('<span class="ch-group-btns">').append(iconButton('trash', 'EPG-Quellen aller angezeigten Kanäle auskommentieren').addClass('btn-flat')
               .on('click', () => disableSources(rest, true))) : null), rest.map((i) => channelRow(i, 0, false)));
   }

   function handle() {
      return $('<span class="ch-handle">').attr('title', 'Ziehen zum Sortieren (nur ohne Filter)').html(icon('menu'));
   }

   function groupRow(g, sortable) {
      const at = items.indexOf(g);
      const next = items.findIndex((i, n) => n > at && i.type === 'G');

      return $('<li class="ch-group-head">').data('item', g).append(
         sortable ? handle().attr('title', 'Ziehen, um die ganze Gruppe zu verschieben') : null,
         $('<span>').attr('title', g.name).text(cleanName(g.name)),
         $('<span class="dim">').text((next < 0 ? items.length : next) - at - 1 + (g.number ? ', ab Nr. ' + g.number : '')),
         $('<span class="ch-group-btns">').append(
            iconButton('edit', 'Gruppe bearbeiten').addClass('btn-flat').on('click', () => groupDialog(g)),
            iconButton('trash', 'Gruppe auflösen, die Kanäle bleiben erhalten und gehören dann zur Gruppe darüber').addClass('btn-flat').on('click', () => {
               items.splice(items.indexOf(g), 1);
               changed();
            })));
   }

   function channelRow(i, number, listed = true) {
      const vis = checkbox('', i.visible & 1);
      const $li = $('<li class="ch-item">').data('item', i).toggleClass('hidden-ch', !(i.visible & 1)).toggleClass('ch-removed', !!i.removed);

      vis.$cb.attr('title', trc.checkWeb).on('change', function () {
         i.visible = this.checked ? i.visible | 1 : i.visible & ~1;
         $li.toggleClass('hidden-ch', !this.checked);
         setDirty(true);
      });

      return $li.append(
         listed ? handle() : $('<span>'),
         vis.$el,
         logoButton(i),
         $('<span class="ch-name">').append(
            number ? $('<span class="ch-no dim">').text(number) : null,
            i.name ? $('<span>').text(i.name) : $('<span class="dim">').text('(kein Name)')),
         $('<span class="ch-id dim">').text(i.id),
         $('<span class="ch-tail">').append(i.state ? $('<span class="badge ch-state">').text(i.state) : null,
            problemBadge(i),
            isUnmapped(i) ? $('<span class="badge ch-unmapped">').attr('title', 'Der Kanal ist keiner EPG-Quelle zugeordnet').text('ohne EPG-Quelle') : sourceBadges(i.sources),
            editable && !i.removed ? iconButton('edit', 'EPG-Quellen bearbeiten').addClass('btn-flat').on('click', () => editSources(i)) : null,
            i.removed ? $('<span class="badge">').text(listed ? 'wird entfernt' : 'wird auskommentiert') : null,
            !listed && editable ? iconButton(i.removed ? 'repeat' : 'trash', i.removed ? 'Doch nicht auskommentieren' : 'EPG-Quellen des Kanals auskommentieren')
               .addClass('btn-flat').on('click', () => disableSources([i], !i.removed)) : null,
            listed ? iconButton(i.removed ? 'repeat' : 'trash', i.state === 'neu' ? 'Doch nicht übernehmen' : i.removed ? 'Doch nicht entfernen' : 'Aus der Kanalliste entfernen')
               .addClass('btn-flat').on('click', () => {
                  if (i.state === 'neu') {
                     items.splice(items.indexOf(i), 1);
                     mapChanges.delete(i.id);
                  }
                  else i.removed = !i.removed;
                  changed();
               }) : null,
            number ? iconButton('folder', 'In eine andere Gruppe verschieben').addClass('btn-flat').on('click', () => moveDialog(i)) : null));
   }

   function changed() {
      setDirty(true);
      renderList();
   }

   // ------------------------------------------------------------------------
   // dialogs

   function groupDialog(g) {
      const $name = $('<input class="input" maxlength="60">').val(g?.name || '');
      const $number = $('<input class="input" type="number" min="0" max="99999">').val(g?.number || '');

      dialog({
         title: g ? 'Gruppe bearbeiten' : 'Neue Gruppe', cls: 'dlg-form',
         content: $('<div class="form">').append(field('Name', $name), field('Kanalnummern ab (leer = fortlaufend)', $number),
            g ? null : $('<p class="dim small">').text('Die Gruppe wird am Ende angelegt. Danach Kanäle hineinziehen oder über das Ordner-Symbol verschieben.')),
         buttons: [
            { text: tr.cancel },
            { text: tr.apply, primary: true, click: () => {
               const name = $name.val().trim();
               const number = Math.max(0, parseInt($number.val(), 10) || 0);

               if (!name) {
                  toast('Bitte einen Namen eingeben', { error: true });
                  return false;
               }

               if (g)
                  Object.assign(g, { name, number });
               else {
                  $filter.val('');
                  items.push({ type: 'G', name, number });
               }

               changed();

               if (!g)
                  $list.children().last()[0].scrollIntoView({ block: 'center' });
            } }]
      });
   }

   // comment out the EPG sources of channels which are not part of the list

   function disableSources(rows, on) {
      for (const i of rows) {
         i.removed = on;
         mapChanges.delete(i.id);
         i.sources = map.channels[i.id] || [];
      }

      setDirty(dirty);
      renderList();
   }

   // EPG sources of a channel

   function editSources(i) {
      sourcesDialog({
         channel: i, available: map.sources, providers: map.providers,
         onApply: (sources) => {
            const key = (list) => JSON.stringify(list.map((s) => [s.source, s.extid, s.merge, !!s.vps]).sort());

            i.sources = sources;
            key(sources) === key(map.channels[i.id] || []) ? mapChanges.delete(i.id) : mapChanges.set(i.id, sources);
            setDirty(dirty);
            renderList();
         }
      });
   }

   // new channels and changed tuning data of channelpedia

   function importDialog() {
      const groups = items.filter((x) => x.type === 'G');

      channelpediaDialog({
         known: new Map(items.filter((i) => i.type === 'C').map((i) => [i.id, i.data || ''])),
         groups: groups.map((g) => cleanName(g.name)),
         onApply: ({ added, updated, group }) => {
            for (const c of updated) {
               const i = items.find((x) => x.id === c.id);
               i.data = i.data ? mergeData(i.data, c.data) : c.data;
               i.state = i.state || 'aktualisiert';
               i.removed = false;
            }

            for (const c of added) {
               const name = group === 'new' ? 'Neu' : c.group;
               let g = group === 'new' || group === 'source' ? items.find((x) => x.type === 'G' && cleanName(x.name) === name) : groups[+group];

               if (!g)
                  items.push(g = { type: 'G', name, number: 0 });

               insertInto(g, { ...channelItem(c.id, c.name, c.data), state: 'neu' });
            }

            const ids = new Set(added.map((c) => c.id));
            others = others.filter((i) => !ids.has(i.id));
            $filter.val('');
            changed();
            toast([added.length ? added.length + ' neue Kanäle' : null, updated.length ? updated.length + ' aktualisiert' : null].filter(Boolean).join(', ') + ' – noch nicht gespeichert');
            $list.find('.ch-state').first().closest('li')[0]?.scrollIntoView({ block: 'center' });
         }
      });
   }

   // to the end of a group

   function insertInto(g, i) {
      const next = items.findIndex((x, n) => n > items.indexOf(g) && x.type === 'G');
      items.splice(next < 0 ? items.length : next, 0, i);
   }

   // move a channel to the end of another group

   function moveDialog(i) {
      const groups = items.filter((x) => x.type === 'G');

      if (!groups.length)
         return toast('Zuerst eine Gruppe anlegen', { error: true });

      const own = items.slice(0, items.indexOf(i)).filter((x) => x.type === 'G').pop();
      const $sel = select(groups.map((g, n) => ({ value: n, label: cleanName(g.name) })), Math.max(0, groups.indexOf(own)));

      dialog({
         title: i.name || i.id, cls: 'dlg-form',
         content: $('<div class="form">').append(field('Gruppe', $sel)),
         buttons: [
            { text: tr.cancel },
            { text: 'Verschieben', primary: true, click: () => {
               const g = groups[+$sel.val()];

               if (g === own)
                  return;

               items.splice(items.indexOf(i), 1);
               insertInto(g, i);
               changed();
            } }]
      });
   }

   // ------------------------------------------------------------------------
   // drag & drop with pointer events (mouse + touch): a channel to any position, a group with all
   //   its channels (they are hidden while dragging)

   $list.on('pointerdown', '.ch-handle', function (ev) {
      if ($list.hasClass('no-sort'))
         return;

      ev.preventDefault();
      const $item = $(this).closest('li').addClass('dragging');
      const isGroup = $item.hasClass('ch-group-head');
      let lastY = ev.clientY;

      if (isGroup) {
         $list.addClass('drag-group');
         window.scrollBy(0, $item[0].getBoundingClientRect().top - ev.clientY + 15);     // keep it at the pointer
      }

      const scroller = setInterval(() => {
         if (lastY < 110) window.scrollBy(0, -12);
         else if (lastY > window.innerHeight - 76) window.scrollBy(0, 12);
      }, 30);

      $(document).on('pointermove.chdrag', (e) => {
         lastY = e.clientY;
         const el = document.elementFromPoint(e.clientX, e.clientY)?.closest('li');

         if (el && el !== $item[0] && el.parentNode === $list[0]) {
            const r = el.getBoundingClientRect();
            e.clientY < r.top + r.height / 2 ? $item.insertBefore(el) : $item.insertAfter(el);
         }
      }).on('pointerup.chdrag pointercancel.chdrag', () => {
         clearInterval(scroller);
         $(document).off('.chdrag');
         $list.removeClass('drag-group');

         if (isGroup) {
            // blocks of the old order in the new order of the heads, channels without group stay on top

            const blocks = new Map([[null, []]]);
            let head = null;

            for (const i of items) {
               if (i.type === 'G') blocks.set(head = i, [i]);
               else blocks.get(head).push(i);
            }

            items = [null, ...$list.children('.ch-group-head').toArray().map((li) => $(li).data('item'))].flatMap((g) => blocks.get(g));
         }
         else
            items = $list.children().toArray().map((li) => $(li).data('item'));

         changed();

         if (isGroup)
            $list.children().filter((n, li) => $(li).data('item') === $item.data('item'))[0]?.scrollIntoView({ block: 'center' });
      });
   });

   // ------------------------------------------------------------------------

   async function save() {
      const removed = items.filter((i) => i.removed);

      if (removed.length && !await confirmBox((removed.length === 1 ? 'Der Kanal „' + removed[0].name + '“ wird' : removed.length + ' Kanäle werden')
            + ' aus der zentralen Kanalliste entfernt. VDRs, bei denen das Löschen eingeschaltet ist, löschen '
            + (removed.length === 1 ? 'ihn' : 'sie') + ' ebenfalls. Ihre EPG-Quellen werden in der channelmap.conf auskommentiert. Fortfahren?', 'Kanäle entfernen'))
         return;

      for (const i of removed) mapChanges.delete(i.id);          // commented out by the server

      if (mapChanges.size && !await confirmBox('Die EPG-Quellen von ' + (mapChanges.size === 1 ? 'einem Kanal' : mapChanges.size + ' Kanälen')
            + ' wurden geändert. Der epgd löscht die Sendungen der geänderten Quellen und lädt sie neu, bis dahin fehlen sie im EPG. Fortfahren?', 'EPG-Quellen geändert'))
         return;

      const listChanged = dirty || unreleased;
      const disable = others.filter((i) => i.removed).map((i) => i.id);
      const channelmap = mapChanges.size || disable.length ? { stamp: map.stamp, channels: Object.fromEntries(mapChanges), disable } : undefined;

      try {
         const res = await busy(listChanged ? post('data/save-channellist', {
            version: list.version,
            entries: items.filter((i) => !i.removed).map((i) => i.type === 'G' ? { type: 'G', name: i.name, number: i.number } : { type: 'C', id: i.id, visible: i.visible, data: i.state ? i.data : undefined }),
            others: others.map((i) => ({ id: i.id, visible: i.visible })),
            channelmap
         }) : post('data/save-channelmap', channelmap));

         const triggered = res.triggered !== false;               // missing: channelmap not changed
         mapChanges.clear();
         others.forEach((i) => { i.removed = false; });
         unreleased = false;
         setDirty(false);

         if (res.warning)
            toast('Die EPG-Quellen wurden nicht angepasst: ' + res.warning, { error: true });

         toast(!triggered ? tr.dataSaved + ', der epgd ist nicht erreichbar und übernimmt die EPG-Quellen mit seinem nächsten Start'
            : listChanged && list.vdrs?.length ? tr.dataSaved + ', wird an die VDRs verteilt' : tr.dataSaved, triggered ? {} : { timeout: 8000 });
         await loadChannels();
         await reload();
      }
      catch (e) { toastError(e); }
   }

   setDirty(false);
   renderList();

   const warn = (ev) => { if (dirty || mapChanges.size || others.some((i) => i.removed)) { ev.preventDefault(); ev.returnValue = ''; } };
   window.addEventListener('beforeunload', warn);
   return () => window.removeEventListener('beforeunload', warn);
}
