// Writes data/demos.json (the patterns of the demo player) from the mockup sources.
// Usage: node tools/export_demos.js /path/to/ui9.js /path/to/ui4.js
const fs = require('fs'); const u9 = fs.readFileSync(process.argv[2], 'utf8'), u4 = fs.readFileSync(process.argv[3], 'utf8');
const a = u4.indexOf('const DEMOS=(()=>{'), r = u4.indexOf('return D2', a) >= 0 ? u4.indexOf('return D2', a) : u4.indexOf('return D_', a), b = u4.indexOf('})();', r) + 5;
const am = (u4.split('\n').find(l => /^const AM=/.test(l)) || '');
const grid = am + '\n' + u9.split('\n').filter(l => /^const (GRIDDEMOS|LEADDEMOS)=/.test(l)).join('\n');
const D = new Function(grid + '\n' + u4.slice(a, b) + ';return DEMOS;')();
fs.writeFileSync('data/demos.json', JSON.stringify(D.map(d => ({ n: d.n, bpm: d.bpm, len: d.len, ev: d.ev }))));
console.log(D.length, 'demos');
