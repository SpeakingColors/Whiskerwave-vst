// Exports what the FX page of the mockup knows about each effect to data/fxui.json: module presets, control groups and whole chain presets.
// Usage: node tools/export_fxui.js /path/to/ww-dsp.js /path/to/ui7.js /path/to/ui7b.js
const fs = require('fs');
const G = {}; new Function('G', fs.readFileSync(process.argv[2], 'utf8') + ';WWMAKE(G);')(G);
const r = new Function('FXDEF', fs.readFileSync(process.argv[3], 'utf8') + '\n' + fs.readFileSync(process.argv[4], 'utf8') + ';return {FXMOD,FXCHAINS,FXG};')(G.FXDEF);
const mod = {}; for (const t in r.FXMOD) if (G.FXDEF[t]) mod[t] = r.FXMOD[t].map(e => ({ name: e[0], p: e[1], tip: e[2] || '' }));
const groups = {}; for (const t in r.FXG) groups[t] = r.FXG[t].map(g => ({ label: g[0], keys: g[1].split(' ') }));
const node = s => { const o = { type: s[0], p: s[1] || {} }; if (s[2]) { o.n = s[2].n; o.bands = s[2].b.map(b => b.map(node)); } return o; };
const chains = []; for (const cat in r.FXCHAINS) for (const name in r.FXCHAINS[cat]) { const c = r.FXCHAINS[cat][name], o = { cat, name, tip: c.d || '', buses: {}, sends: c.sends || c.p || {} };
  for (const b of ['t0', 't1', 't2', 't3', 'x1', 'x2', 'mst']) if (c[b]) o.buses[b] = c[b].map(node); chains.push(o); }
fs.writeFileSync('data/fxui.json', JSON.stringify({ mod, groups, chains }));
console.log(Object.values(mod).reduce((a, l) => a + l.length, 0), 'module presets,', chains.length, 'chain presets,', Object.keys(groups).length, 'grouped effects');
