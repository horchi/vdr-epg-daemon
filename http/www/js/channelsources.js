// Dialog to edit the EPG sources of a channel (lines of the channelmap.conf)

import { dialog, toast } from './ui.js';
import { iconButton, icon } from './icons.js';
import { checkbox, select } from './forms.js';
import { mergeRoles } from './channelrow.js';
import { rankChannels, actualName } from './channelmatch.js';
import { helpButton } from './pages/help.js';
import tr from '../lang/de.js';

const DVB = 'vdr';
const MAX_HITS = 50;

// contradictions in the sources of a channel, they can't be saved this way -> list of messages

export function checkSources(sources) {
   const external = sources.filter((s) => s.source !== DVB);
   const leading = external.filter((s) => s.merge === 1).length;
   const res = [];

   if (new Set(sources.map((s) => s.source)).size !== sources.length)
      res.push('Jede Quelle kann nur einmal zugeordnet werden');

   for (const s of external) {
      if (!s.extid)
         res.push(s.source + ': Die ID des Kanals beim Anbieter fehlt');
      else if (!/^[\w.-]+$/.test(s.extid) || /^0+$/.test(s.extid))
         res.push(s.source + ': Die ID „' + s.extid + '“ ist ungültig (Buchstaben, Ziffern, . _ -, nicht 0)');
   }

   if (leading > 1)
      res.push('Nur eine Quelle kann führend sein (Merge 1)');

   // the mergeepg procedure would exchange the pictures between the donors

   if (external.filter((s) => s.merge === 3).length > 1)
      res.push('Nur eine Quelle kann die Bilder liefern (Merge 3), weitere bitte als Fallback (Merge 2)');

   if (!leading && external.some((s) => s.merge > 1))
      res.push('Eine der Quellen muss führend sein (Merge 1)');

   return res;
}

// all what looks wrong, additionally the hints which don't prevent saving
// map: data/channelmap

export function sourceProblems(sources, map) {
   const res = checkSources(sources);

   for (const s of sources.filter((q) => q.source !== DVB)) {
      const list = map.providers?.[s.source];

      if (map.plugins?.length && !map.plugins.includes(s.source))
         res.push(s.source + ': Für diese Quelle ist kein Plugin installiert');
      else if (list && Object.keys(list).length && s.extid && !/^0+$/.test(s.extid) && !list[s.extid])
         res.push(s.source + ': Die ID „' + s.extid + '“ steht nicht in der Kanalliste des Anbieters');
   }

   return res;
}

// channel: { id, name, sources: [{ source, extid, merge, vps }] }, available: names of all known sources
// providers: channels of the providers as far as known, { <source>: { <extid>: <name> } }

export function sourcesDialog({ channel, available, providers = {}, onApply }) {
   const $rows = $('<div class="src-rows">');
   const $add = $('<button type="button" class="btn">').append(icon('plus'), $('<span>').text('Quelle hinzufügen')).on('click', () => {
      const rows = read();
      const used = rows.map((s) => s.source);
      const free = available.filter((s) => !used.includes(s));

      // prefer the external sources: the first one leads, the second one is fallback and picture donor, all others fallback

      const merge = [1, 3].find((m) => !rows.some((s) => s.merge === m)) ?? 2;

      const source = free.find((s) => providers[s]) || free.find((s) => s !== DVB) || free[0];

      if (source)
         addRow({ source, extid: '', merge, vps: false }).find('.src-id').trigger('focus');
      else
         toast('Alle Quellen sind bereits zugeordnet', { error: true });
   });

   function addRow(s) {
      const $source = select(available.map((a) => ({ value: a, label: a === DVB ? 'vdr (nur DVB)' : a })), s.source).addClass('src-name').attr('title', 'Quelle');
      const $id = $('<input class="input src-id" maxlength="50" autocomplete="off" placeholder="ID beim Anbieter">').val(s.source === DVB ? '' : s.extid);
      const $hits = $('<ul class="src-hits">').hide();
      const $name = $('<div class="src-prov dim small">');
      const $merge = select(Object.entries(mergeRoles).map(([value, label]) => ({ value, label: value + ' – ' + label })), s.merge).addClass('src-merge').attr('title', 'Merge');
      const vps = checkbox('VPS', s.vps, 'src-vps');
      vps.$el.attr('title', 'Neue Timer des Kanals nutzen VPS (Suchtimer immer, bei manuellen Timern vorausgewählt)').append(helpButton('sTVps'));

      // the DVB stream has neither an ID nor a role

      const update = () => {
         const dvb = $source.val() === DVB;
         $id.prop('disabled', dvb).attr('placeholder', dvb ? '–' : providers[$source.val()] ? 'Name oder ID suchen' : 'ID beim Anbieter');
         $merge.prop('disabled', dvb);
         if (dvb) $id.val('');
         showName();
      };

      // name of the channel at the provider, to see at once if the id is the right one

      function showName() {
         const list = providers[$source.val()];
         const id = $id.val().trim();
         const name = list?.[id];

         $name.text(!list || !id ? '' : name ? 'Beim Anbieter: ' + label(name) : 'Diese ID steht nicht in der Kanalliste des Anbieters')
            .toggleClass('src-unknown', !!list && !!id && !name);
      }

      function label(name) {
         const actual = actualName($source.val(), name);
         return actual === name ? name : name + ' (' + actual + ')';
      }

      // channels of the provider: best matches for this channel first, filtered by the input (name or id)

      function showHits(all) {
         const list = providers[$source.val()];
         const f = all ? '' : $id.val().toLowerCase().trim();

         if (!list)
            return $hits.hide();

         const hits = rankChannels($source.val(), Object.entries(list).map(([id, name]) => ({ id, name })), channel.name || '')
            .filter((c) => !f || c.id.toLowerCase().startsWith(f) || label(c.name).toLowerCase().includes(f)).slice(0, MAX_HITS);

         $hits.empty().toggle(hits.length > 0).append(hits.map((c) =>
            $('<li>').toggleClass('active', c.id === $id.val().trim()).append($('<span>').text(label(c.name)), $('<span class="dim">').text(c.id))
               .on('pointerdown', (ev) => ev.preventDefault())            // keep the focus until the click
               .on('click', () => { $id.val(c.id); $hits.hide(); showName(); })));
         $hits.scrollTop(0);
      }

      $id.on('focus', () => showHits(true))
         .on('input', () => { showName(); showHits(false); })
         .on('blur', () => $hits.hide())
         .on('keydown', (ev) => {
            if (ev.key === 'Escape' && $hits.is(':visible')) { ev.preventDefault(); ev.stopPropagation(); $hits.hide(); }
            if (ev.key === 'Enter' && $hits.is(':visible') && !providers[$source.val()]?.[$id.val().trim()]) { ev.preventDefault(); $hits.children().first().trigger('click'); }
         });

      $source.on('change', () => { $id.val(''); update(); });      // the ids of the providers differ
      update();

      const $row = $('<div class="src-row">').append($source, $id, $merge, vps.$el,
         iconButton('trash', 'Quelle entfernen').addClass('btn-flat').on('click', () => $row.remove()),
         $hits, $name);

      return $row.appendTo($rows);
   }

   function read() {
      return $rows.children().toArray().map((el) => {
         const source = $(el).find('.src-name').val();
         const dvb = source === DVB;

         return {
            source,
            extid: dvb ? '000' : $(el).find('.src-id').val().trim(),
            merge: dvb ? 0 : Number($(el).find('.src-merge').val()),
            vps: $(el).find('.src-vps input')[0].checked
         };
      });
   }

   channel.sources.forEach(addRow);

   dialog({
      title: 'EPG-Quellen: ' + (channel.name || channel.id), cls: 'dlg-wide',
      content: $('<div class="form">').append($rows, $('<div>').append($add),
         $('<p class="dim small">').text('Ohne Quelle bekommt der Kanal vom epgd kein EPG. Die ID ist die Nummer des Kanals beim Anbieter. Kennt der epgd dessen Kanalliste, stehen beim Klick in das Feld die besten Treffer oben, sonst die ID von Hand eintragen. Übernommen wird erst mit dem Speichern der Kanalliste.')),
      buttons: [
         { text: tr.cancel },
         { text: tr.apply, primary: true, click: () => {
            const sources = read();
            const [error] = checkSources(sources);

            if (error) {
               toast(error, { error: true });
               return false;
            }

            onApply(sources);
         } }]
   });
}
