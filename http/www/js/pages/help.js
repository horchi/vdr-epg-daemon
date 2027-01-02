// Page "Hilfe" – table of contents + sections; helpButton(topic) for context help elsewhere

import { dialog } from '../ui.js';
import { icon } from '../icons.js';
import { sections } from '../../lang/help.de.js';
import tr from '../../lang/de.js';

export function render($content, params = {}) {
   const $toc = $('<nav class="help-toc">').append(sections.map((s) =>
      $('<a>').attr('href', '#help?t=' + s.id).text(s.title)));

   const $body = $('<div class="help-body">').append(sections.map((s) =>
      $('<section class="card help-section">').attr('id', 'help-' + s.id).append($('<h2>').text(s.title), $('<div>').html(s.html))));

   $content.empty().append($('<section class="page page-help">').append($toc, $body));

   // history / todo are loaded on first open

   $body.find('details.help-file').one('toggle', async function () {
      const $pre = $(this).find('pre').text('…');

      try {
         const res = await fetch($(this).attr('data-src'), { cache: 'no-cache' });
         if (!res.ok) throw new Error(res.status);
         $pre.text((await res.text()).replace(/^#.*\n/gm, '').trim());
      }
      catch (e) { $pre.text(tr.error.noData); }
   });

   if (params.t)
      requestAnimationFrame(() => {
         const el = document.getElementById('help-' + params.t) || document.getElementById('h_' + params.t);
         if (el) {
            el.scrollIntoView({ block: 'start' });
            window.scrollBy(0, -70);
            $(el).addClass('flash');
         }
      });

   $toc.find('a').filter((i, a) => a.getAttribute('href') === '#help?t=' + (sections.some((s) => s.id === params.t) ? params.t : sectionOf(params.t))).addClass('active');
}

// small '?' button showing a help topic (id as in the help sections, e.g. 'sTNameMode') in a dialog

export function helpButton(topic) {
   return $('<button type="button" class="btn btn-icon btn-flat help-btn">').attr('title', tr.menu.help).html(icon('help'))
      .on('click', (ev) => { ev.preventDefault(); ev.stopPropagation(); showHelp(topic); });
}

// text link showing a help topic in a dialog (instead of a long hint text on a page)

export function helpLink(topic, text = 'Hilfe zu dieser Seite') {
   return $('<p class="help-link small">').append($('<a href="#">').append(icon('help'), $('<span>').text(text))
      .on('click', (ev) => { ev.preventDefault(); showHelp(topic); }));
}

export function showHelp(topic) {
   const $all = $('<div>').append(sections.map((s) => s.html));
   const $topic = $all.find('#h_' + topic);
   const section = sections.find((s) => s.id === topic);

   // a table row (e.g. one parameter in a table of settings) -> heading + text

   const $text = $topic.is('tr') ? [$('<h5>').html($topic.children('th').html()), $('<p>').html($topic.children('td').html())]
      : $topic.length ? $topic.children().clone() : section ? $(section.html) : $('<p>').text('Keine Hilfe vorhanden.');

   const $dlg = dialog({
      title: tr.menu.help, cls: 'dlg-help',
      content: $('<div class="help-popup">').append($text,
         $('<p class="small">').append($('<a class="help-full">').attr('href', '#help?t=' + (section || $topic.length ? topic : 'intro')).text('Ganze Hilfe öffnen …')))
   });

   // links to other help topics open them in the dialog (the page behind, e.g. a form, stays as it is),
   //   other links inside the app close the dialog

   $dlg.on('click', 'a[href^="#"]', function (ev) {
      const href = $(this).attr('href');
      const m = !$(this).hasClass('help-full') && href.match(/^#help\?t=([\w-]+)$/);

      $dlg[0].close();

      if (m) {
         ev.preventDefault();
         showHelp(m[1]);
      }
   });
}

// is there a help text for topic?

export function hasHelp(topic) {
   return sections.some((s) => s.id === topic || s.html.includes('id="h_' + topic + '"'));
}

function sectionOf(topic) {
   return sections.find((s) => s.html.includes('id="h_' + topic + '"'))?.id || 'intro';
}
