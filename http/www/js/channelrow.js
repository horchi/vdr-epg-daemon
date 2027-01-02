// Parts of a channel row (settings, channels): logo with details, sources of the channelmap

import { state } from './state.js';
import { get, mediaUrl } from './api.js';
import { busy, dialog, toastError } from './ui.js';
import { checkbox } from './forms.js';
import { formatDateTime } from './utils.js';
import { icon } from './icons.js';
import tr from '../lang/de.js';

// check box to show / hide several channels at once (the list or a group)
//   update(rows, text): rows with 'visible', text only if changed

export function visibleBox(onChange) {
   const all = checkbox('', false);

   all.$cb.on('change', function () { onChange(this.checked); });

   return {
      $el: all.$el,
      update(rows, text) {
         const on = rows.filter((r) => r.visible & 1).length;

         all.$cb.prop({ checked: rows.length > 0 && on === rows.length, indeterminate: on > 0 && on < rows.length, disabled: !rows.length });
         all.$el.attr('title', on === rows.length ? 'Alle angezeigten Kanäle ausblenden' : 'Alle angezeigten Kanäle einblenden');

         if (text !== undefined)
            all.$el.children('span').text(text);
      }
   };
}

// after changes of the logos: new urls, the browser keeps the images some minutes

let logoStamp;

export const logosChanged = () => { logoStamp = Date.now(); };
const logoUrl = (params) => mediaUrl(state.profile.channelLogoPath, logoStamp ? { ...params, t: logoStamp } : params);

// channel logo, click shows how it is looked up (file, path, ...)

export function logoButton(r) {
   const $btn = $('<button type="button" class="ch-logo-btn">').attr('title', 'Logo-Details')
      .on('click', () => logoDialog(r));
   const $none = () => $('<span class="ch-logo-none">').html(icon('alert'));

   if (r.name)
      $btn.append($('<img loading="lazy" alt="">').attr('src', logoUrl({ maxW: 70, maxH: 50, id: r.id }))
         .on('error', function () { $(this).replaceWith($none()); }));
   else
      $btn.append($none());

   return $btn;
}

async function logoDialog(r) {
   let info;

   try { info = await busy(get('data/channellogoinfo?' + new URLSearchParams({ id: r.id }))); }
   catch (e) { return toastError(e); }

   const kv = (k, v) => v === undefined || v === null || v === '' ? null : $('<tr>').append($('<th>').text(k), $('<td>').append(v));
   const mono = (t) => $('<code>').text(t);
   const size = info.size !== undefined ? (info.size < 10240 ? info.size + ' Byte' : Math.round(info.size / 1024) + ' KB') : null;

   dialog({
      title: 'Logo: ' + (r.name || r.id), cls: 'dlg-wide',
      content: $('<div class="logo-info">').append(
         info.file || info.central ? $('<div class="logo-info-img">').append($('<img alt="">').attr('src', logoUrl({ maxW: 300, maxH: 200, id: r.id })))
                   : $('<p class="logo-info-missing">').append(icon('alert'), $('<span>').text(!info.key ? 'Kein Logo – der Kanal hat keinen Namen.' : 'Kein Logo gefunden.')),
         $('<table class="logo-info-kv">').append(
            kv('Kanal-ID', mono(info.channelid)),
            kv('Name', info.name || '–'),
            info.central ? [
               kv('Quelle', 'zentrale Logos (' + ({ custom: 'eigenes', import: 'importiert', picons: 'aus dem Internet geladen' }[info.central.source] || info.central.source) + ')'),
               kv('Logo', mono(info.central.name + (info.central.source === 'picons' ? '.' + info.central.variant + '.' + info.central.format : ''))),
               kv('Geändert', formatDateTime(info.central.modtime))] : [
            kv('Suche nach', (info.byId ? 'Kanal-ID' : 'Name') + (info.upperCase ? ', Großbuchstaben' : ', Kleinbuchstaben')),
            kv('Schlüssel', info.key !== undefined ? mono(info.key) : null),
            kv('Verzeichnis', mono(info.dir)),
            kv('Verweist auf', info.dirTarget && info.dirTarget !== info.dir ? mono(info.dirTarget) : null),
            kv('Datei', info.file ? mono(info.file) : null),
            kv('Echter Pfad', info.realpath && info.realpath !== info.file ? mono(info.realpath) : null),
            kv('Größe', size),
            kv('Geändert', info.modtime ? formatDateTime(info.modtime) : null),
            kv('Gesucht', info.tried?.length ? $('<ul class="logo-info-tried">').append(info.tried.map((t) =>
               $('<li>').toggleClass('dim', !t.exists).append(t.exists ? icon('check') : icon('close'), mono(t.path)))) : null)])),
      buttons: [{ text: tr.close }]
   });
}

export const mergeRoles = { 0: 'kein Merge', 1: 'führend', 2: 'Fallback', 3: 'Fallback + Bilder' };

// sources of the channel with their merge role, either the channelmap rows of data/channels
//   ({ <source>: { externalid, merge } }) or the ones of data/channelmap ([{ source, extid, merge, vps }])

export function sourceBadges(sources) {
   const rank = (m) => m === 0 ? 9 : m;
   const rows = Array.isArray(sources) ? sources : Object.entries(sources).map(([source, s]) => ({ ...s, source }));
   const list = rows.map((s) => ({ src: s.source, extid: s.externalid ?? s.extid ?? '', merge: Number(s.merge ?? 0), vps: s.vps }))
      .sort((a, b) => rank(a.merge) - rank(b.merge) || a.src.localeCompare(b.src));

   return $('<span class="ch-src">').append(list.map((s) =>
      $('<span class="badge ch-src-badge">').addClass('merge-' + s.merge)
         .attr('title', s.src + (s.extid && s.extid !== '000' ? ' (ID ' + s.extid + ')' : '') + ' – Merge ' + s.merge + ': ' + (mergeRoles[s.merge] || '?') + (s.vps ? ', VPS' : ''))
         .text(s.src + ':' + s.merge)));
}
