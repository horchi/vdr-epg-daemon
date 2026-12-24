// Find the channel of an EPG provider by the name of a VDR channel (fuzzy, proposals only)

// abbreviations used in the channel names

const WORDS = { pro7: 'prosieben', fs: '', hh: 'hamburg', mv: 'mecklenburgvorpommern', sh: 'schleswigholstein',
   nds: 'niedersachsen', rlp: 'rp', ii: '2', iii: '3', television: '', fernsehen: '', tv: '', hd: '', uhd: '', sd: '',
   germany: '', deutschland: '', austria: '', oesterreich: '', österreich: '' };

// outdated names in the list of the provider -> actual name

const RENAMED = {
   tvm: { ARD: 'Das Erste', Kabel: 'kabel eins', PRO7: 'ProSieben', 'S RTL': 'Super RTL', H3: 'hr-fernsehen', B3: 'BR Fernsehen', DSF: 'SPORT1', N24: 'WELT',
      XXP: 'DMAX', EinsFestival: 'ONE', EinsExtra: 'tagesschau24', 'BR Alpha': 'ARD alpha', EUROSPORT: 'Eurosport 1', 'RTL Nitro': 'NITRO',
      'RTL Plus': 'RTLup', 'RTL II': 'RTLZWEI', 'Sat.1 Emotions': 'SAT.1 emotions', 'Glitz*': 'TNT Glitz',
      'SF 1': 'SRF 1', 'SF 2': 'SRF zwei', 'SCI FI': 'SYFY', 'TNT Serie': 'Warner TV Serie', 'Turner Classic Movies': 'Warner TV Film' }
};

export const actualName = (source, name) => RENAMED[source]?.[name] || name;

function norm(name) {
   return name.toLowerCase().replace(/&/g, 'und').replace(/\+/g, ' plus ').split(/[\s_-]+/)
      .map((w) => WORDS[w] ?? w).join('').replace(/[^a-z0-9äöüß]/g, '');
}

function pairs(s) {
   const list = [];
   for (let i = 0; i < s.length - 1; i++) list.push(s.slice(i, i + 2));
   return list;
}

// 0 ... 1

function similarity(a, b) {
   if (!a || !b) return 0;
   if (a === b) return 1;

   const pa = pairs(a), pb = pairs(b);
   const rest = pb.slice();
   let hits = 0;

   for (const p of pa) {
      const i = rest.indexOf(p);
      if (i >= 0) { hits++; rest.splice(i, 1); }
   }

   const dice = pa.length + pb.length ? 2 * hits / (pa.length + pb.length) : 0;

   // one starts with the other one: a regional channel ('WDR Münster' - 'WDR') or a variant

   const [short, long] = a.length < b.length ? [a, b] : [b, a];
   return short.length > 2 && long.startsWith(short) ? Math.max(dice, 0.6 + 0.3 * short.length / long.length) : dice;
}

// channels: [{ id, name }] of the provider, best match first with its 'score'

export function rankChannels(source, channels, name) {
   const n = norm(name);

   return channels.map((c) => ({ ...c, score: Math.max(similarity(n, norm(actualName(source, c.name))), similarity(n, norm(c.name))) }))
      .sort((a, b) => b.score - a.score || a.name.length - b.name.length || a.name.localeCompare(b.name));
}
