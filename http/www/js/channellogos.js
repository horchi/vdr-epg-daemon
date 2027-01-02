// Centrally maintained channel logos: compare the previous, the own and the ones of the repository
//   and select them per channel. Changes are stored immediately.

import { state } from './state.js';
import { get, post, mediaUrl } from './api.js';
import { busy, dialog, confirmBox, toast, toastError } from './ui.js';
import { select, checkbox } from './forms.js';
import { formatDateTime } from './utils.js';
import { icon, iconButton } from './icons.js';
import { helpButton } from './pages/help.js';
import tr from '../lang/de.js';

const sources = { custom: 'Eigenes', import: 'Bisher', picons: 'Neu' };
const variantNames = { default: 'Standard', light: 'Helle Schrift', white: 'Weiß', dark: 'Dunkel' };
const rank = { import: 0, custom: 1, picons: 2 };

// onClose(changed): called after the dialog was closed

export async function channelLogosDialog(onClose) {
   let data;
   let changed = false;
   let open = true;

   try { data = await busy(get('data/channellogos')); }
   catch (e) { return toastError(e); }

   const on = checkbox('Logos zentral pflegen', data.enabled);
   const $variant = select(data.variants.map((v) => ({ value: v, label: variantNames[v] || v })), data.variant)
      .attr('title', 'Fassung der neuen Logos, fehlt sie wird die Standard-Fassung verwendet');
   const $view = select([{ value: '', label: 'Alle Kanäle' }, { value: 'check', label: 'Bitte prüfen' }, { value: 'none', label: 'Ohne Logo' }], '').on('change', render);
   const $hint = $('<p class="dim small">').text('Jede Änderung wird sofort gespeichert und gilt für das Web-Interface, für die VDRs erst nach dem Ausrollen.');
   const $status = $('<p class="dim small">');
   const $usage = $('<span class="dim small">');
   const $list = $('<ul class="lg-list">');
   const $off = $('<p class="dim small">').text('Ausgeschaltet: Das Web-Interface verwendet weiter das Logo-Verzeichnis. Die Auswahl lässt sich trotzdem schon vorbereiten.');
   const button = (ic, text, title, click) => $('<button type="button" class="btn">').attr('title', title).append(icon(ic), $('<span>').text(text)).on('click', click);
   const $load = button('down', 'Neue laden', 'Der epgd lädt die Logos der Kanäle aus dem Internet (Adresse unter Einstellungen › System)', load);

   const $release = button('tv', 'Ausrollen', 'Die verwendeten Logos an die VDRs verteilen, bei denen es unter Einstellungen › VDRs eingeschaltet ist', release);
   const $released = $('<span class="dim small">');

   on.$cb.on('change', () => save({ enabled: on.$cb.prop('checked') }));
   $variant.on('change', () => save({ variant: $variant.val() }));

   const $dlg = dialog({
      title: 'Kanallogos', cls: 'dlg-wide dlg-logos',
      content: $('<div class="lg">').append(
         $('<div class="lg-bar">').append(on.$el, $('<label class="lg-variant">').append($('<span>').text('Fassung der neuen Logos:'), $variant), $usage, $('<span class="dl-spacer">'), helpButton('chLogos')),
         $('<div class="lg-bar">').append(
            button('folder', 'Bisherige importieren', 'Logos aus ' + data.dir + ' übernehmen, bereits importierte bleiben unverändert', importLogos),
            $load,
            button('check', 'Alle bisherigen behalten', 'Für alle Kanäle mit bisherigem Logo dieses fest auswählen', () => selectAll('import')),
            button('swap', 'Alle passenden neuen', 'Für alle Kanäle das neue Logo auswählen, außer bei den zu prüfenden', () => selectAll('picons'))),
         $('<div class="lg-bar">').append($release, $released),
         $hint, $off, $status,
         $('<div class="lg-bar">').append($view),
         $list),
      buttons: [{ text: tr.close }],
      onClose: () => { open = false; onClose?.(changed); }
   });

   $(window).one('hashchange', () => { if (open) $dlg[0].close(); });       // e.g. by a link of the help

   render();

   if (data.request)
      waitForLoad();

   // ------------------------------------------------------------------------

   function render() {
      const count = { check: data.channels.filter((c) => c.check).length, none: data.channels.filter(isMissing).length };

      $view.children('[value=check]').prop('disabled', !count.check).text('Bitte prüfen (' + count.check + ')');
      $view.children('[value=none]').prop('disabled', !count.none).text('Ohne Logo (' + count.none + ')');

      if ($view.children(':selected').prop('disabled'))
         $view.val('');

      $off.toggle(!data.enabled);
      $status.text(data.request ? 'Der epgd lädt die Logos … (während eines EPG-Updates erst danach)'
         : [data.state, data.loadedat ? 'zuletzt geladen ' + formatDateTime(data.loadedat) : null].filter(Boolean).join(' – ') || 'Es wurden noch keine neuen Logos geladen (Knopf „Neue laden“).');
      showLoading(!!data.request);

      $release.prop('disabled', !data.enabled || !data.unreleased);
      $released.text(!data.enabled ? '' : data.unreleased ? data.unreleased + (data.unreleased === 1 ? ' Änderung' : ' Änderungen') + ' noch nicht ausgerollt'
         : 'Alles ausgerollt' + (data.version ? ' (' + formatDateTime(data.version) + ')' : ''));

      // the variant has no effect on the previous and the own logos

      const total = (v) => data.channels.filter((c) => c.logos.some((l) => l.source === 'picons' && l.variant === v)).length;

      if (data.channels.some(freshLogo))
         $variant.children().each(function () { $(this).text((variantNames[this.value] || this.value) + ' (' + total(this.value) + ')'); });

      const users = data.channels.filter((c) => c.logos.some((l) => l.used && l.source === 'picons')).length;

      $usage.text(users ? users + (users === 1 ? ' Kanal nutzt' : ' Kanäle nutzen') + ' ein neues Logo'
         : 'Noch nutzt kein Kanal ein neues Logo (sie dient nur dem Vergleich)');

      const view = $view.val();
      $list.empty().append(data.channels.filter((c) => view === 'check' ? c.check : view === 'none' ? isMissing(c) : true).map(row));
   }

   // the button shows that the epgd is working in the background

   function showLoading(busy) {
      $load.prop('disabled', busy).toggleClass('lg-loading', busy).attr('aria-busy', busy)
         .empty().append(icon(busy ? 'refresh' : 'down'), $('<span>').text(busy ? 'Lädt …' : 'Neue laden'));
   }

   function isMissing(c) { return !c.logos.some((l) => l.used); }

   function row(c) {
      const fresh = freshLogo(c);
      const logos = c.logos.filter((l) => l.source !== 'picons' || l === fresh).sort((a, b) => rank[a.source] - rank[b.source]);
      const $file = $('<input type="file" accept=".svg,.png,image/svg+xml,image/png" hidden>').on('change', function () { upload(c, this.files[0]); this.value = ''; });

      return $('<li class="lg-row">').append(
         $('<div class="lg-name">').append(
            $('<span>').text(c.name || c.id),
            c.check ? $('<span class="badge ch-problem">').attr('title', fresh && !fresh.match ? 'Der Name des neuen Logos („' + fresh.name + '“) passt nicht zum Kanal' : 'Der Kanal wurde umbenannt, seit sein Logo ausgewählt wurde')
               .append(icon('alert'), $('<span>').text('prüfen')) : null,
            $('<span class="lg-btns">').append($file,
               iconButton('plus', 'Eigenes Logo hochladen (SVG oder PNG)').addClass('btn-flat').on('click', () => $file.trigger('click')),
               c.logos.some((l) => l.source === 'custom') ? iconButton('trash', 'Eigenes Logo löschen').addClass('btn-flat').on('click', () => removeOwn(c)) : null,
               c.selected ? iconButton('repeat', 'Auswahl aufheben (automatisch: eigenes, bisheriges, dann passendes neues Logo)').addClass('btn-flat')
                  .on('click', () => save({ select: [{ id: c.id, source: '' }] })) : null)),
         $('<div class="lg-cards">').append(logos.length ? logos.map((l) => card(c, l)) : $('<span class="dim small">').text('kein Logo vorhanden'), exception(c)));
   }

   function card(c, l) {
      const label = sources[l.source];
      const title = label + ' (' + l.name + (l.source === 'picons' ? ', ' + (variantNames[l.variant] || l.variant) : '') + ', ' + l.format + ')';

      return $('<button type="button" class="lg-card">').toggleClass('used', l.used).attr({ title, 'aria-pressed': l.used })
         .append($('<img loading="lazy" alt="">').attr('src', mediaUrl(state.profile.channelLogoPath, { id: c.id, source: l.source, variant: l.variant, t: l.updsp })),
            $('<span class="lg-label">').append(l.used ? icon('check') : null, $('<span>').text(label)))
         .on('click', () => { if (!l.used || !c.selected) save({ select: [{ id: c.id, source: l.source, variant: '' }] }); });
   }

   // the logo of the repository: the used one, else the one of the global variant (if missing the default one)

   function freshLogo(c) {
      const list = c.logos.filter((l) => l.source === 'picons');
      const of = (v) => list.find((l) => l.variant === v);

      return list.find((l) => l.used) || of(data.variant) || of('default') || list[0];
   }

   // exception of the global variant, only for channels which use a new logo

   function exception(c) {
      const list = c.logos.filter((l) => l.source === 'picons');

      if (list.length < 2 || !list.some((l) => l.used))
         return null;

      return $('<label class="lg-exception">').append($('<span class="dim">').text('Fassung'),
         select([{ value: '', label: 'wie oben' }, ...data.variants.filter((v) => list.some((l) => l.variant === v))
            .map((v) => ({ value: v, label: 'immer ' + (variantNames[v] || v) }))], c.variant || '')
            .on('change', function () { save({ select: [{ id: c.id, source: 'picons', variant: $(this).val() }] }); }));
   }

   // ------------------------------------------------------------------------

   async function refresh() {
      const top = $list.closest('.dlg-body').scrollTop();
      data = await get('data/channellogos');

      if (!open)
         return;

      on.$cb.prop('checked', data.enabled);
      $variant.val(data.variant);
      render();
      $list.closest('.dlg-body').scrollTop(top);
   }

   async function run(work) {
      try {
         const res = await busy(work());
         changed = true;
         await refresh();
         return res;
      }
      catch (e) {
         toastError(e);
         refresh().catch(() => {});
      }
   }

   const save = (body) => run(() => post('data/save-channellogos', body));

   async function importLogos() {
      const res = await run(() => post('data/import-channellogos', {}));

      if (res)
         toast(res.imported + ' Logos importiert' + (res.former ? ' (davon ' + res.former + ' früherer Kanäle)' : '') + (res.missing ? ', ' + res.missing + ' Kanäle ohne Datei' : '') + (res.rejected ? ', ' + res.rejected + ' abgelehnt (siehe Log)' : ''));
   }

   async function selectAll(source) {
      const list = data.channels.map((c) => {
         const l = c.logos.find((x) => x.source === source && (source !== 'picons' || x.match));
         return l && { id: c.id, source, variant: '' };
      }).filter(Boolean);

      if (!list.length)
         return toast(source === 'import' ? 'Es gibt noch keine importierten Logos' : 'Es gibt noch keine passenden neuen Logos', { error: true });

      if (await confirmBox((source === 'import' ? 'Das bisherige' : 'Das neue') + ' Logo für ' + list.length + ' Kanäle auswählen? Eine andere Auswahl bei diesen Kanälen wird ersetzt.', 'Kanallogos'))
         save({ select: list });
   }

   async function upload(c, file) {
      if (!file)
         return;

      if (file.size > 1900 * 1024)
         return toast('Die Datei ist zu groß, höchstens 1,9 MB', { error: true });

      const url = await new Promise((resolve, reject) => {
         const reader = new FileReader();
         reader.onload = () => resolve(reader.result);
         reader.onerror = () => reject(reader.error);
         reader.readAsDataURL(file);
      }).catch(toastError);

      if (url)
         run(() => post('data/upload-channellogo', { id: c.id, name: file.name, data: url.slice(url.indexOf(',') + 1) }));
   }

   async function removeOwn(c) {
      if (await confirmBox('Das eigene Logo von „' + (c.name || c.id) + '“ löschen?', 'Kanallogos'))
         run(() => post('data/upload-channellogo', { id: c.id }));
   }

   async function release() {
      const res = await run(() => post('data/release-channellogos', {}));

      if (res)
         toast(res.count + ' Logos ausgerollt, die VDRs übernehmen sie innerhalb von 5 Minuten');
   }

   async function load() {
      showLoading(true);                          // at once, render() resets it on errors
      await run(() => post('data/load-channellogos', {}));
      waitForLoad();
   }

   // the epgd resets the request when it's done

   async function waitForLoad() {
      while (open && data.request) {
         await new Promise((r) => setTimeout(r, 2000));

         if (!open)
            return;

         try {
            const res = await get('data/channellogos');

            if (!res.request) {
               changed = true;
               await refresh();
               toast(data.state);
            }
         }
         catch (e) { return toastError(e); }
      }
   }
}
