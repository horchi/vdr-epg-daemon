// Import of channels from channelpedia.yavdr.com (channels.conf files sorted by groups, one per source)

import { get } from './api.js';
import { busy, dialog, toast, toastError } from './ui.js';
import { field, checkbox, select } from './forms.js';
import tr from '../lang/de.js';

const STORAGE = 'epgd.channelpedia';

// the url is decoded by the http server, the path has to be still encoded for channelpedia

const load = (path) => get('data/proxy?id=channelpedia&path=' + encodeURIComponent(path.split('/').map(encodeURIComponent).join('/')), { as: 'text' });

const html = (text) => new DOMParser().parseFromString(text, 'text/html');

// ---------------------------------------------------------------------------
// channels.conf: name,short;provider:freq:param:source:srate:vpid:apid:tpid:ca:sid:nid:tid:rid

export const nameOfLine = (line) => line.split(':')[0].split(';')[0].replace(/,[^,]*$/, '').replaceAll('|', ':');

export function parseLine(line) {
   const t = line.split(':');

   if (t.length !== 13)
      return null;

   const [sid, nid, tid, rid] = t.slice(9).map(Number);

   if (!sid || (!nid && !tid))                        // the id depends on the transponder, not supported
      return null;

   const vpid = parseInt(t[5], 10);
   const audio = /(^|[,;])[1-9]/.test(t[6]);

   return {
      id: [t[3], nid, tid, sid].join('-') + (rid ? '-' + rid : ''),
      name: nameOfLine(line),
      data: line,
      type: vpid ? 'tv' : audio ? 'radio' : 'data',
      encrypted: !/^0*$/.test(t[8])
   };
}

export function parseChannels(text) {
   const res = [];
   const ids = new Set();
   let group = '';

   for (const line of text.replaceAll('\0', '').split(/\r?\n/)) {
      if (line.startsWith(':')) {
         group = line.slice(1).replace(/^@\d+ */, '').replace(/^\[[^\]]*\] */, '').trim();
         continue;
      }

      const c = parseLine(line);

      if (c && !ids.has(c.id)) {
         ids.add(c.id);
         res.push({ ...c, group });
      }
   }

   return res;
}

// changed fields of the tuning data (names are not compared), VDR ignores a difference of 1 at frequency and symbol rate

const FIELDS = { 1: 'Frequenz', 2: 'Parameter', 4: 'Symbolrate', 5: 'Video-PID', 6: 'Audio-PIDs', 7: 'Teletext', 8: 'CA' };

export function changesOf(data, by) {
   const a = data.split(':');
   const b = by.split(':');

   if (a.length !== 13)
      return ['Daten'];

   return Object.entries(FIELDS).filter(([n]) => a[n] !== b[n] && !((n === '1' || n === '4') && Math.abs(a[n] - b[n]) <= 1)).map(([, name]) => name);
}

// take over the tuning data but keep the name, the logos depend on it

export function mergeData(data, by) {
   const name = data.split(':')[0];
   return (/OBSOLETE/.test(name) ? by.split(':')[0] : name) + by.slice(by.indexOf(':'));
}

// filter by regular expression, an invalid one (e.g. while typing) is used as plain text

export function matcher(text) {
   let re;
   let valid = true;

   try { re = new RegExp(text, 'i'); }
   catch (e) {
      re = new RegExp(text.replace(/[.*+?^${}()|[\]\\]/g, '\\$&'), 'i');
      valid = false;
   }

   return { valid, match: (...values) => values.some((v) => re.test(v)) };
}

// ---------------------------------------------------------------------------
// known: Map id -> channels.conf line, groups: names, onApply({ added, updated, group })
//   group: index of 'groups', 'new' or 'source' (the groups of channelpedia)

export async function channelpediaDialog({ known, groups, onApply }) {
   let sources;

   try {
      sources = [...html(await busy(load(''))).querySelectorAll('a[href^="./DVB"]')].map((a) => {
         const [, label, date] = a.textContent.trim().match(/^(.*?)\s*(?:\(Last modified: (\d{4}-\d\d-\d\d).*\))?$/s) || [];
         return { value: decodeURIComponent(a.getAttribute('href').slice(2)), label: (label || a.textContent) + (date ? ' – Stand ' + date.split('-').reverse().join('.') : '') };
      });
   }
   catch (e) { return toastError(e); }

   if (!sources.length)
      return toast('channelpedia.yavdr.com liefert keine Quellen', { error: true });

   // preselect the last one or the source of most of my channels

   const count = {};
   [...known.keys()].forEach((id) => { const s = id.split('-')[0]; count[s] = (count[s] || 0) + 1; });
   const own = Object.keys(count).sort((a, b) => count[b] - count[a])[0];
   const last = localStorage.getItem(STORAGE);
   const preset = sources.find((s) => s.value === last) || sources.find((s) => s.value.split('/').filter(Boolean).pop() === own);

   let channels = [];
   const selected = new Set();

   const $source = select([{ value: '', label: 'Quelle wählen …' }, ...sources], preset?.value || '').on('change', loadSource);
   const $filter = $('<input type="search" class="input" placeholder="Filter (Regexp) …">')
      .attr('title', 'Regulärer Ausdruck für Name oder Gruppe, ohne Groß-/Kleinschreibung, z.B. ^sat|hd$').on('input', render);
   const radio = checkbox('Radio', false);
   const encrypted = checkbox('Verschlüsselte', false);
   const existing = checkbox('Vorhandene', true);
   const all = checkbox('Alle angezeigten auswählen', false);
   const $info = $('<p class="dim small">');
   const $list = $('<ul class="cp-list">');
   const $group = select([{ value: 'new', label: 'Neue Gruppe „Neu“' }, { value: 'source', label: 'Gruppen von channelpedia' },
      ...groups.map((g, n) => ({ value: n, label: g }))], 'new');

   // channels of my list without changes, shown only for information

   const isSame = (c) => !!c.changes && !c.changes.length;
   const isHidden = (c) => {
      if (isSame(c)) return !existing.$cb[0].checked;
      if (c.changes) return false;
      return (c.type === 'radio' && !radio.$cb[0].checked) || (c.encrypted && !encrypted.$cb[0].checked);
   };

   radio.$cb.on('change', render);
   encrypted.$cb.on('change', render);
   existing.$cb.on('change', render);
   all.$cb.on('change', function () {
      shown().forEach((c) => (this.checked ? selected.add(c.id) : selected.delete(c.id)));
      render();
   });

   const $dlg = dialog({
      title: 'Von channelpedia importieren', cls: 'dlg-wide',
      content: $('<div class="form">').append(
         field('Quelle', $source),
         $('<div class="toolbar">').append($filter, radio.$el, encrypted.$el, existing.$el, all.$el),
         $info, $list,
         field('Neue Kanäle einfügen in', $group),
         $('<p class="dim small">').text('Übernommen wird erst mit dem Speichern der Kanalliste. EPG vom epgd bekommen neue Kanäle nur, wenn ihnen danach eine EPG-Quelle zugeordnet wird.')),
      buttons: [
         { text: tr.cancel },
         { text: tr.apply, primary: true, click: () => {
            const sel = channels.filter((c) => selected.has(c.id));

            if (!sel.length) {
               toast('Keine Kanäle ausgewählt', { error: true });
               return false;
            }

            onApply({ added: sel.filter((c) => !c.changes), updated: sel.filter((c) => c.changes), group: $group.val() });
         } }]
   });

   if ($source.val())
      loadSource();

   return $dlg;

   async function loadSource() {
      const path = $source.val();

      channels = [];
      selected.clear();
      render();

      if (!path)
         return;

      try {
         const files = [...html(await busy(load(path))).querySelectorAll('a[href]')].map((a) => a.getAttribute('href'));
         const file = files.find((f) => f.endsWith('_complete_sorted_by_groups.channels.conf'));

         if (!file)
            throw new Error('Für diese Quelle gibt es keine Kanalliste');

         const list = parseChannels(await busy(load(path + decodeURIComponent(file).replace(/^\.\//, ''))));

         if ($source.val() !== path)                  // changed in the meantime
            return;

         channels = list.map((c) => ({ ...c, changes: known.has(c.id) ? changesOf(known.get(c.id), c.data) : null }));
         localStorage.setItem(STORAGE, path);
      }
      catch (e) { toastError(e); }

      render();
   }

   // channels which match the filter

   function matching() {
      const { valid, match } = matcher($filter.val().trim());

      $filter.toggleClass('invalid', !valid);
      return channels.filter((c) => c.type !== 'data' && match(c.name, c.group));
   }

   // shown channels which can be selected

   function shown() {
      return matching().filter((c) => !isHidden(c) && !isSame(c));
   }

   function render() {
      const hits = matching();
      const list = hits.filter((c) => !isHidden(c));
      const selectable = list.filter((c) => !isSame(c));
      const allSelected = () => selectable.length > 0 && selectable.every((c) => selected.has(c.id));
      let group = null;

      $list.empty().toggle(list.length > 0);
      all.$cb.prop('checked', allSelected());

      $info.text(!channels.length ? '' : [selected.size + ' ausgewählt', list.length + ' angezeigt',
         hits.length > list.length ? hits.length - list.length + ' ausgeblendet (Radio / Verschlüsselte / Vorhandene)' : null,
         channels.filter((c) => c.changes).length + ' schon in der Kanalliste'].filter(Boolean).join(', '));

      for (const c of list) {
         if (c.group !== group)
            $list.append($('<li class="cp-group">').text(group = c.group));

         const cb = checkbox(c.name, selected.has(c.id) || isSame(c));

         cb.$cb.prop('disabled', isSame(c)).on('change', function () {
            this.checked ? selected.add(c.id) : selected.delete(c.id);
            render.info();
         });

         $list.append($('<li>').toggleClass('cp-same', isSame(c)).attr('title', c.id).append(cb.$el, $('<span class="cp-tags">').append(
            isSame(c) ? $('<span class="badge ch-state">').text('vorhanden') : null,
            c.changes?.length ? $('<span class="badge">').text('geändert: ' + c.changes.join(', ')) : null,
            c.type === 'radio' ? $('<span class="badge">').text('Radio') : null,
            c.encrypted ? $('<span class="badge">').text('verschlüsselt') : null)));
      }

      render.info = () => {
         $info.text($info.text().replace(/^\d+/, selected.size));
         all.$cb.prop('checked', allSelected());
      };
   }
}
