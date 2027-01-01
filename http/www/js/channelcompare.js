// Compare the central channel list with the channels of the master VDR and take over selected differences

import { dialog, toast } from './ui.js';
import { checkbox } from './forms.js';
import { changesOf, mergeData, nameOfLine } from './channelpedia.js';
import tr from '../lang/de.js';

// name without decoration prefix like '->' (as epg2vdr does)

export const cleanName = (name) => name.replace(/^[->=*~ ]+/, '') || name;

// ---------------------------------------------------------------------------
// order the groups and their channels by a list of channel ids:
//   unknown channels go to the end of their group, groups without any known channel
//   stay behind the group they follow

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
// channels with the (clean) name of their group, null without group

function withGroups(list) {
   const res = [];
   let group = null;

   for (const e of list) {
      if (e.type === 'G') group = cleanName(e.name);
      else res.push({ e, group });
   }

   return res;
}

// differences as list of { kind, on, label, detail, ... }, 'on': preselected
//   items: central list (see channellist.js), entries: the ones of the VDR (data/vdr-channellist)

export function compareLists(items, entries) {
   const own = new Map(withGroups(items).map((c) => [c.e.id, c]));
   const vdr = withGroups(entries);
   const vdrIds = new Set(vdr.map((c) => c.e.id));
   const moved = new Set();
   const res = [];

   for (const { e, group } of vdr) {
      const name = nameOfLine(e.data);
      const obsolete = /OBSOLETE/.test(name);
      const mine = own.get(e.id);

      if (!mine) {
         res.push({ kind: 'new', on: !obsolete, id: e.id, label: name, detail: group ? 'Gruppe ' + group : 'ohne Gruppe' });
         continue;
      }

      if (mine.e.removed)
         continue;

      const data = mine.e.data || '';
      const old = nameOfLine(data);
      const changes = changesOf(data, e.data);

      if (old !== name && !obsolete)
         res.push({ kind: 'name', on: true, id: e.id, label: (old || e.id) + ' → ' + name });

      if (changes.length)
         res.push({ kind: 'data', on: true, id: e.id, label: name, detail: changes.join(', ') });

      if (mine.group !== group) {
         moved.add(e.id);
         res.push({ kind: 'group', on: false, id: e.id, label: name, detail: (mine.group || 'ohne Gruppe') + ' → ' + (group || 'ohne Gruppe') });
      }
   }

   for (const g of entries.filter((e) => e.type === 'G')) {
      const mine = items.find((i) => i.type === 'G' && cleanName(i.name) === cleanName(g.name));

      if (mine && (mine.number || 0) !== (g.number || 0))
         res.push({ kind: 'number', on: false, group: cleanName(g.name), number: g.number || 0, label: cleanName(g.name),
            detail: (mine.number ? 'ab Nr. ' + mine.number : 'fortlaufend') + ' → ' + (g.number ? 'ab Nr. ' + g.number : 'fortlaufend') });
   }

   // order of the channels both lists have in the same group

   const common = items.filter((i) => i.type === 'G' || (vdrIds.has(i.id) && !i.removed && !moved.has(i.id)));
   const sorted = mergeOrder(common, vdr.map((c) => c.e.id));

   if (sorted.some((i, n) => i !== common[n]))
      res.push({ kind: 'order', on: false, label: 'Gruppen und Kanäle wie am VDR sortieren' });

   for (const { e } of own.values()) {
      if (!vdrIds.has(e.id) && !e.removed)
         res.push({ kind: 'missing', on: false, id: e.id, label: nameOfLine(e.data || '') || e.name || e.id });
   }

   return res;
}

// ---------------------------------------------------------------------------
// take over the differences 'points' -> new list, changed channels are replaced by copies
//   create(id, name, data): new item

export function applyPoints(items, entries, points, create) {
   const vdr = withGroups(entries);
   const has = (kind, id) => points.some((p) => p.kind === kind && p.id === id);
   let res = items.map((i) => ({ ...i }));

   // head of a group, a missing one is created behind its predecessor of the VDR

   const findGroup = (name) => res.find((i) => i.type === 'G' && cleanName(i.name) === name);
   const endOf = (head) => {
      const next = res.findIndex((i, n) => n > (head ? res.indexOf(head) : -1) && i.type === 'G');
      return next < 0 ? res.length : next;
   };

   function groupOf(name) {
      if (name === null)
         return null;

      let head = findGroup(name);

      if (!head) {
         const heads = entries.filter((e) => e.type === 'G');
         const at = heads.findIndex((g) => cleanName(g.name) === name);
         const before = heads.slice(0, at).reverse().map((g) => findGroup(cleanName(g.name))).find(Boolean);

         head = { type: 'G', name: heads[at].name, number: heads[at].number || 0 };
         res.splice(before ? endOf(before) : res.length, 0, head);
      }

      return head;
   }

   // behind the predecessor of the VDR if it is part of the same group, else on top of the group

   function insert(item, n) {
      const head = groupOf(vdr[n].group);
      const start = head ? res.indexOf(head) + 1 : 0;
      const end = endOf(head);
      let at = start;

      for (let k = n - 1; k >= 0 && vdr[k].group === vdr[n].group; k--) {
         const pos = res.findIndex((i) => i.id === vdr[k].e.id);

         if (pos >= start && pos < end) {
            at = pos + 1;
            break;
         }
      }

      res.splice(at, 0, item);
   }

   vdr.forEach(({ e }, n) => {
      const i = res.find((x) => x.id === e.id);
      const name = nameOfLine(e.data);

      if (!i) {
         if (has('new', e.id))
            insert({ ...create(e.id, name, e.data), name, state: 'neu' }, n);

         return;
      }

      if (has('data', e.id)) {
         i.data = i.data ? mergeData(i.data, e.data) : e.data;
         i.state = i.state || 'aktualisiert';
      }

      if (has('name', e.id)) {
         const data = i.data || e.data;
         i.data = e.data.split(':')[0] + data.slice(data.indexOf(':'));
         i.name = name;
         i.state = i.state || 'aktualisiert';
      }

      if (has('group', e.id)) {
         res.splice(res.indexOf(i), 1);
         insert(i, n);
      }
   });

   for (const p of points) {
      if (p.kind === 'number')
         findGroup(p.group).number = p.number;
      else if (p.kind === 'missing')
         res.find((i) => i.id === p.id).removed = true;
   }

   if (points.some((p) => p.kind === 'order'))
      res = mergeOrder(res, vdr.map((c) => c.e.id));

   return res;
}

// ---------------------------------------------------------------------------
// vdr: name, items / entries / create see above, onApply(items, count)

const KINDS = {
   new: 'Neue Kanäle',
   name: 'Umbenannte Kanäle',
   data: 'Geänderte Empfangsdaten',
   group: 'Andere Gruppe',
   number: 'Kanalnummern der Gruppen',
   order: 'Reihenfolge',
   missing: 'Am VDR nicht vorhanden – aus der Liste entfernen'
};

export function compareDialog({ vdr, items, entries, create, onApply }) {
   const points = compareLists(items, entries);

   if (!points.length)
      return toast('Keine Unterschiede zur Kanalliste von ' + vdr);

   const $list = $('<ul class="cp-list">');

   for (const [kind, title] of Object.entries(KINDS)) {
      const part = points.filter((p) => p.kind === kind);

      if (!part.length)
         continue;

      const all = checkbox(title + (part.length > 1 ? ' (' + part.length + ')' : ''), false);
      const boxes = part.map((p) => {
         const cb = checkbox(p.label, p.on);
         cb.$cb.on('change', function () { p.on = this.checked; update(); });
         return cb;
      });
      const update = () => all.$cb.prop('checked', part.every((p) => p.on));

      all.$cb.on('change', function () {
         part.forEach((p, n) => { p.on = this.checked; boxes[n].$cb.prop('checked', p.on); });
      });

      update();
      $list.append($('<li class="cp-group">').append(all.$el), part.map((p, n) => $('<li>').attr('title', p.id || '').append(
         boxes[n].$el, p.detail ? $('<span class="cp-tags">').append($('<span class="badge">').text(p.detail)) : null)));
   }

   return dialog({
      title: 'Mit VDR „' + vdr + '“ abgleichen', cls: 'dlg-wide',
      content: $('<div class="form">').append(
         $('<p class="dim small">').text('Ausgewählte Änderungen werden vom VDR in die Kanalliste übernommen, gespeichert wird erst mit „Speichern“.'),
         $list,
         points.some((p) => p.kind === 'name') ? $('<p class="dim small">').text('Bei einem ganz anderen Namen hat oft der Sender gewechselt, dann auch die EPG-Quellen des Kanals prüfen.') : null),
      buttons: [
         { text: tr.cancel },
         { text: tr.apply, primary: true, click: () => {
            const sel = points.filter((p) => p.on);

            if (!sel.length) {
               toast('Keine Änderungen ausgewählt', { error: true });
               return false;
            }

            onApply(applyPoints(items, entries, sel, create), sel.length);
         } }]
   });
}
