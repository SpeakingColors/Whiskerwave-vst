/* ---------- seed sounds and the section randomizer ----------
   A seed (1 to 999999999) always builds the same sound, here and in the plugin (src/SeedGen.h reads the same rules, exported by
   tools/export_seed.js). The rules run in full for every seed so the random numbers line up; the sections chosen decide what is applied.
   Op forms: [section, 'set', key, value]  [s,'u',key,lo,hi] linear  [s,'e',key,lo,hi] exponential  [s,'i',key,lo,hi] whole numbers
   [s,'c',key,[values]]  [s,'p',chance,[ops]]  [s,'tab',osc,[table names]]  [s,'smp',osc,[built-in samples]]
   [s,'fx',min,max,[[type,{param:[lo,hi] or value}]],bus]  [s,'mod',min,max,[sources],[targets],lo,hi]   */
const SEED_SECTIONS=['Osc','Warp','Unison','Sub+Noise','Filter','Amp env','Mod env','LFO','Matrix','FX','Arp','Pitch'];
const SEED_SECTION_TIPS=['Oscillators: waves, wave position, levels and tuning of the oscillators.','Warps: the two warp modes and amounts.','Unison: voices, detune, spread, style and blend.','Sub oscillator and noise.','Filter 1: type, cutoff, resonance, drive, envelope and key tracking.','Amp envelope (Env 1).','Modulation envelopes (Env 2 and Env 3).','LFO 1 and 2: shapes and rates.','Modulation matrix routes.','Effects on the master and the reverb and delay sends.','Arpeggiator: on or off, order, rate, rhythm and gate.','Pitch and glide: glide time, voices and bend range.'];
const SEED_RULES={"v":1,
"common":[
 [9,"fx",1,1,[["verb",{"type":2,"size":0.5,"decay":2.6,"pre":15,"damp":7000,"lc":120,"diff":0.6,"mod":0.5,"early":0.6,"width":1,"shim":0.5,"mix":1}]],"x1"],
 [9,"fx",1,1,[["delay",{"mode":1,"syncl":11,"syncr":11,"fb":0.35,"lc":200,"hc":6000,"mix":1}]],"x2"],
 [0,"set","master",-6],[5,"set","e1.c",-0.4],[11,"set","bendr",2],[4,"set","f1.kt",0.5]],
"cats":[
{"name":"Lead","w":3,"ops":[
 [0,"tab","a",["Wide Saw Stack","Sine to Saw","Saw to Square","Hoover PWM","Soft to Buzz","Screech","Hardstyle Screech","Harmonic Stack","Spectral Tilt","Drive Stack"]],[0,"u","a.pos",0.35,1],[0,"u","a.lvl",0.6,0.8],
 [0,"p",0.6,[[0,"set","b.on",1],[0,"tab","b",["Wide Saw Stack","Saw to Square","Sine to Saw","Pulse Sweep","Brass Swell"]],[0,"c","b.semi",[0,12,-12,7,0]],[0,"u","b.fine",-12,12],[0,"u","b.pos",0.2,1],[0,"u","b.lvl",0.35,0.6]]],
 [1,"p",0.35,[[1,"c","a.w1",[2,5,9,13,18,1]],[1,"u","a.w1a",0.08,0.45]]],
 [2,"i","a.uv",3,9],[2,"u","a.ud",0.12,0.35],[2,"u","a.usp",0.6,1],[2,"c","a.us",[0,1,2]],[2,"u","a.ub",0.4,0.8],[2,"i","b.uv",1,7],[2,"u","b.ud",0.1,0.3],
 [3,"p",0.35,[[3,"set","s.sub",1],[3,"c","s.sw",[0,1]],[3,"u","s.sl",0.2,0.45]]],
 [4,"c","f1.type",[2,3,14,15,21,22,47,49,50,52]],[4,"e","f1.cut",2500,14000],[4,"u","f1.res",0.05,0.35],[4,"u","f1.env",0,0.3],[4,"u","f1.drv",0,0.35],
 [5,"e","e1.a",0.5,25],[5,"e","e1.d",200,1500],[5,"u","e1.s",0.65,1],[5,"e","e1.r",120,600],
 [6,"e","e2.a",0.5,40],[6,"e","e2.d",150,1200],[6,"u","e2.s",0.1,0.6],[6,"e","e2.r",100,500],
 [7,"c","l1.shape",[0,1,6]],[7,"e","l1.rate",0.2,6],[7,"c","l2.shape",[0,5,6]],[7,"e","l2.rate",0.1,3],
 [8,"mod",0,2,["l1","e3","wheel","vel","l2"],["a.pos","f1.cut","a.ud","b.pos","a.w1a"],0.08,0.35],
 [9,"u","bus.t0.s1",0.08,0.3],[9,"u","bus.t0.s2",0.05,0.25],[9,"u","bus.t1.s1",0.08,0.3],
 [9,"fx",0,2,[["chorus",{"mode":[0,8],"mix":[0.15,0.35]}],["phaser",{"mix":[0.1,0.3],"rate":[0.1,1]}],["wider",{"mode":1,"width":[1,1.5]}],["fat",{"mode":[0,1],"drive":[3,9],"mix":[0.3,0.7]}],["exciter",{"amount":[0.2,0.6],"mix":[0.5,1]}]],"mst"],
 [11,"u","glide",0,60],[11,"c","poly",[32,32,1]]]},
{"name":"Pluck","w":3,"ops":[
 [0,"p",0.3,[[0,"smp","a",["Synth Pizz","Dance Piano"]],[0,"set","a.eng",1]]],
 [0,"tab","a",["Trance Pluck","Sine to Saw","Saw to Square","Glass Bell","FM EP 1:1","FM Bell 1:3","Harmonic Stack","Even Only"]],[0,"u","a.pos",0.2,1],[0,"u","a.lvl",0.6,0.8],
 [0,"p",0.5,[[0,"set","b.on",1],[0,"tab","b",["Sine to Saw","Glass Bell","Trance Pluck","Organ Drawbars"]],[0,"c","b.semi",[12,0,24,7]],[0,"u","b.pos",0,1],[0,"u","b.lvl",0.25,0.5]]],
 [1,"p",0.25,[[1,"c","a.w1",[2,13,18,14]],[1,"u","a.w1a",0.05,0.35]]],
 [2,"i","a.uv",1,7],[2,"u","a.ud",0.05,0.25],[2,"u","a.usp",0.5,1],[2,"u","a.ub",0.3,0.7],
 [3,"p",0.2,[[3,"set","s.sub",1],[3,"c","s.sw",[0]],[3,"u","s.sl",0.15,0.35]]],
 [4,"c","f1.type",[2,3,14,15,21,47,49,52]],[4,"e","f1.cut",300,2500],[4,"u","f1.res",0.1,0.45],[4,"u","f1.env",0.35,0.75],[4,"u","f1.drv",0,0.25],
 [5,"set","e1.a",0.5],[5,"e","e1.d",180,700],[5,"u","e1.s",0,0.12],[5,"e","e1.r",150,500],
 [6,"set","e2.a",0.5],[6,"e","e2.d",90,500],[6,"u","e2.s",0,0.15],[6,"e","e2.r",80,400],
 [7,"c","l1.shape",[0,1]],[7,"e","l1.rate",0.2,4],
 [8,"mod",0,1,["vel","key","l1"],["f1.cut","a.pos"],0.1,0.3],
 [9,"u","bus.t0.s1",0.1,0.35],[9,"u","bus.t0.s2",0.1,0.35],[9,"u","bus.t1.s2",0.1,0.3],
 [9,"fx",0,2,[["chorus",{"mode":[0,4],"mix":[0.15,0.3]}],["wider",{"mode":1,"width":[1,1.4]}],["comp",{"thr":[-24,-12],"ratio":[2,4],"att":[5,20],"rel":[60,200]}],["eq",{"hp":[60,150]}]],"mst"],
 [11,"set","glide",0],[11,"set","poly",32]]},
{"name":"Bass","w":3,"ops":[
 [0,"tab","a",["Reese Base","Growl Bass","Sub Heavy","Sine to Saw","Saw to Square","Drive Stack","FM Growl 1:2","Wobble Harmonics"]],[0,"u","a.pos",0.1,0.9],[0,"set","a.semi",-12],[0,"u","a.lvl",0.6,0.8],
 [0,"p",0.4,[[0,"set","b.on",1],[0,"tab","b",["Saw to Square","Reese Base","Sine to Saw"]],[0,"set","b.semi",-12],[0,"u","b.fine",-15,15],[0,"u","b.lvl",0.3,0.55]]],
 [1,"p",0.4,[[1,"c","a.w1",[9,10,2,18,5]],[1,"u","a.w1a",0.1,0.5]]],
 [2,"i","a.uv",1,3],[2,"u","a.ud",0.04,0.15],[2,"u","a.usp",0,0.3],
 [3,"set","s.sub",1],[3,"c","s.sw",[0,1]],[3,"u","s.sl",0.35,0.6],[3,"set","s.so",-1],
 [4,"c","f1.type",[3,14,16,22,47,48,50]],[4,"e","f1.cut",150,1500],[4,"u","f1.res",0.1,0.5],[4,"u","f1.env",0.15,0.6],[4,"u","f1.drv",0.1,0.5],
 [5,"e","e1.a",0.5,6],[5,"e","e1.d",250,1500],[5,"u","e1.s",0.5,1],[5,"e","e1.r",40,180],
 [6,"set","e2.a",0.5],[6,"e","e2.d",80,600],[6,"u","e2.s",0,0.3],[6,"e","e2.r",40,200],
 [7,"c","l1.shape",[0,1,4]],[7,"c","l1.sync",[3,4,5,8]],
 [8,"mod",0,2,["l1","e3","wheel"],["f1.cut","a.pos","a.w1a"],0.1,0.4],
 [9,"set","bus.t0.s1",0],[9,"u","bus.t0.s2",0,0.08],
 [9,"fx",1,2,[["fat",{"mode":[0,2],"drive":[4,12],"mix":[0.4,0.8]}],["subx",{"freq":[50,90],"amount":[0.2,0.5]}],["comp",{"thr":[-24,-12],"ratio":[3,6],"att":[3,15],"rel":[50,150]}],["wider",{"mode":1,"width":[1,1.3],"bass":[150,250]}]],"mst"],
 [11,"u","glide",0,80],[11,"c","poly",[1,1,32]]]},
{"name":"Pad","w":2,"ops":[
 [0,"tab","a",["Vowel Choir","Soft to Buzz","Sine to Saw","Organ Drawbars","Formant Sweep","Wide Saw Stack","Spectral Tilt","Brass Swell","Glass Bell"]],[0,"u","a.pos",0,1],[0,"u","a.lvl",0.5,0.7],
 [0,"p",0.5,[[0,"smp","b",["Aah Stab"]],[0,"set","b.eng",2],[0,"set","b.on",1],[0,"u","b.gp",0.1,0.6],[0,"u","b.lvl",0.25,0.45]]],
 [0,"p",0.6,[[0,"set","c.on",1],[0,"tab","c",["Sine to Saw","Vowel Choir","Comb Sweep"]],[0,"c","c.semi",[12,-12,7,19]],[0,"u","c.lvl",0.2,0.4]]],
 [1,"p",0.3,[[1,"c","a.w1",[19,18,2]],[1,"u","a.w1a",0.1,0.4]]],
 [2,"i","a.uv",5,12],[2,"u","a.ud",0.15,0.4],[2,"u","a.usp",0.8,1],[2,"c","a.us",[0,1]],
 [3,"p",0.3,[[3,"set","s.nz",1],[3,"c","s.nt",[1,2,4]],[3,"u","s.nl",0.03,0.12]]],
 [4,"c","f1.type",[2,3,14,21,29,30,49,52]],[4,"e","f1.cut",900,8000],[4,"u","f1.res",0.05,0.4],[4,"u","f1.env",0,0.25],
 [5,"e","e1.a",150,2500],[5,"e","e1.d",500,3000],[5,"u","e1.s",0.6,1],[5,"e","e1.r",800,4000],
 [6,"e","e2.a",200,3000],[6,"e","e2.d",500,4000],[6,"u","e2.s",0.2,0.8],[6,"e","e2.r",600,3000],
 [7,"c","l1.shape",[0,1,6,10]],[7,"e","l1.rate",0.05,1.5],[7,"c","l2.shape",[0,6]],[7,"e","l2.rate",0.03,0.8],
 [8,"mod",1,3,["l1","l2","e3","wheel"],["a.pos","f1.cut","b.pos","a.ud","c.pos"],0.1,0.4],
 [9,"u","bus.t0.s1",0.25,0.6],[9,"u","bus.t0.s2",0.05,0.25],[9,"u","bus.t1.s1",0.25,0.6],[9,"u","bus.t2.s1",0.2,0.5],
 [9,"fx",1,2,[["chorus",{"mode":[1,7],"mix":[0.25,0.5]}],["wider",{"mode":4,"width":[1.1,1.6]}],["phaser",{"mix":[0.15,0.35],"rate":[0.05,0.4]}],["eq",{"hp":[100,250],"hg":[0,3]}]],"mst"],
 [11,"set","glide",0],[11,"set","poly",32]]},
{"name":"Keys","w":2,"ops":[
 [0,"p",0.55,[[0,"smp","a",["Dance Piano","Dance Piano","Synth Pizz"]],[0,"set","a.eng",1]]],
 [0,"tab","a",["FM EP 1:1","Organ Drawbars","Glass Bell","Sine to Saw","Even Only","Harmonic Stack","Reed"]],[0,"u","a.pos",0,0.8],[0,"u","a.lvl",0.6,0.8],
 [0,"p",0.4,[[0,"set","b.on",1],[0,"tab","b",["Glass Bell","FM Bell 1:3","Sine to Saw"]],[0,"c","b.semi",[12,24,0]],[0,"u","b.lvl",0.15,0.35]]],
 [2,"i","a.uv",1,3],[2,"u","a.ud",0.03,0.12],[2,"u","a.usp",0.3,0.8],
 [4,"c","f1.type",[2,14,21,49,52]],[4,"e","f1.cut",1500,12000],[4,"u","f1.res",0,0.25],[4,"u","f1.env",0.1,0.4],
 [5,"set","e1.a",0.5],[5,"e","e1.d",600,2500],[5,"u","e1.s",0.15,0.5],[5,"e","e1.r",250,900],
 [6,"set","e2.a",0.5],[6,"e","e2.d",300,1500],[6,"u","e2.s",0.1,0.4],[6,"e","e2.r",200,800],
 [7,"c","l1.shape",[0,1]],[7,"e","l1.rate",2,6],
 [8,"mod",0,1,["vel","l1"],["f1.cut","a.lvl"],0.05,0.25],
 [9,"u","bus.t0.s1",0.12,0.35],[9,"u","bus.t0.s2",0.05,0.2],
 [9,"fx",1,2,[["comp",{"thr":[-22,-12],"ratio":[2,4],"att":[8,25],"rel":[80,250]}],["chorus",{"mode":[0,6],"mix":[0.1,0.3]}],["eq",{"hp":[60,140],"m1f":[250,450],"m1g":[-4,-1],"hg":[1,4]}],["tape",{"drive":[2,6],"wow":[0,0.1]}]],"mst"],
 [11,"set","glide",0],[11,"set","poly",32]]},
{"name":"Arp","w":2,"ops":[
 [0,"tab","a",["Trance Pluck","Sine to Saw","Saw to Square","Glass Bell","Harmonic Stack","FM Bell 1:3"]],[0,"u","a.pos",0.2,1],[0,"u","a.lvl",0.6,0.8],
 [2,"i","a.uv",1,5],[2,"u","a.ud",0.05,0.2],
 [4,"c","f1.type",[2,3,14,21]],[4,"e","f1.cut",500,4000],[4,"u","f1.res",0.1,0.45],[4,"u","f1.env",0.3,0.7],
 [5,"set","e1.a",0.5],[5,"e","e1.d",120,400],[5,"u","e1.s",0,0.2],[5,"e","e1.r",100,300],
 [6,"set","e2.a",0.5],[6,"e","e2.d",60,300],[6,"u","e2.s",0,0.2],
 [7,"c","l1.shape",[0,1,2]],[7,"c","l1.sync",[1,2,3]],
 [8,"mod",1,2,["l1","vel"],["f1.cut","a.pos"],0.1,0.35],
 [9,"u","bus.t0.s1",0.1,0.3],[9,"u","bus.t0.s2",0.15,0.4],
 [9,"fx",0,1,[["chorus",{"mix":[0.15,0.3]}],["wider",{"mode":1,"width":[1,1.4]}]],"mst"],
 [10,"set","arp.on",1],[10,"c","arp.mode",[0,1,2,3,6,7,8,10]],[10,"c","arp.rate",[1,2,2,4]],[10,"i","arp.oct",1,3],[10,"u","arp.gate",0.3,0.8],[10,"c","arp.rhy",[0,0,1,2,3,4,5,6,7,8]],
 [11,"set","glide",0],[11,"set","poly",32]]},
{"name":"Stab","w":1,"ops":[
 [0,"p",0.6,[[0,"smp","a",["Aah Stab","Dance Piano","Synth Pizz"]],[0,"set","a.eng",1]]],
 [0,"tab","a",["Wide Saw Stack","Organ Drawbars","Brass Swell","Hoover PWM","Saw to Square"]],[0,"u","a.pos",0.3,1],[0,"u","a.lvl",0.6,0.8],
 [2,"i","a.uv",1,7],[2,"u","a.ud",0.08,0.3],
 [4,"c","f1.type",[2,3,14,21,49]],[4,"e","f1.cut",1500,9000],[4,"u","f1.res",0.05,0.3],[4,"u","f1.env",0.1,0.4],
 [5,"set","e1.a",0.5],[5,"e","e1.d",250,900],[5,"u","e1.s",0,0.35],[5,"e","e1.r",150,600],
 [6,"set","e2.a",0.5],[6,"e","e2.d",150,600],[6,"u","e2.s",0,0.3],
 [8,"mod",0,1,["vel"],["f1.cut"],0.1,0.3],
 [9,"u","bus.t0.s1",0.15,0.4],[9,"u","bus.t0.s2",0.1,0.3],
 [9,"fx",0,2,[["comp",{"thr":[-20,-10],"ratio":[2,4]}],["chorus",{"mix":[0.15,0.3]}],["wider",{"mode":1,"width":[1,1.4]}]],"mst"],
 [11,"set","glide",0],[11,"set","poly",32]]}
]};
/* SEED-RULES-END */
function seedRng(seed){let a=seed>>>0;return ()=>{a=(a+0x6D2B79F5)>>>0;let t=a;t=Math.imul(t^(t>>>15),t|1);t^=t+Math.imul(t^(t>>>7),t|61);return ((t^(t>>>14))>>>0)/4294967296;};}
const pickI=(v,n)=>Math.min(n-1,Math.floor(v*n));
/* the whole target sound of a seed: params with their section, tables, built-in samples, FX chains and routes; cat forces a category (the dice still roll) */
function seedBuild(seed,cat){const r=seedRng(seed),R=SEED_RULES,g={p:{},sec:{},tabs:{},tsec:{},smpb:{},chains:{},slots:[],cat:''};
  let tot=0;for(const c of R.cats)tot+=c.w;let x=r()*tot,ci=0;for(;ci<R.cats.length-1;ci++){x-=R.cats[ci].w;if(x<0)break;}
  if(cat){const j=R.cats.findIndex(c=>c.name===cat);if(j>=0)ci=j;}g.cat=R.cats[ci].name;
  const set=(s,k,v)=>{g.p[k]=v;g.sec[k]=s;};
  const run=ops=>{for(const op of ops){const s=op[0],t=op[1];
    if(t==='set')set(s,op[2],op[3]);else if(t==='u'){const v=r();set(s,op[2],op[3]+(op[4]-op[3])*v);}
    else if(t==='e'){const v=r();set(s,op[2],op[3]*Math.pow(op[4]/op[3],v));}
    else if(t==='i'){const v=r();set(s,op[2],Math.min(op[4],op[3]+Math.floor(v*(op[4]-op[3]+1))));}
    else if(t==='c'){const v=r();set(s,op[2],op[3][pickI(v,op[3].length)]);}
    else if(t==='p'){const v=r();if(v<op[2])run(op[3]);}
    else if(t==='tab'){const v=r();g.tabs[op[2]]=op[3][pickI(v,op[3].length)];g.tsec[op[2]]=s;}
    else if(t==='smp'){const v=r();g.smpb[op[2]]=op[3][pickI(v,op[3].length)];g.tsec['smp'+op[2]]=s;}
    else if(t==='fx'){const bus=op[5],n=op[2]+pickI(r(),op[3]-op[2]+1);g.chains[bus]=g.chains[bus]||[];
      const used=[];for(let i=0;i<n&&i<op[4].length;i++){let j=pickI(r(),op[4].length);while(used.includes(j))j=(j+1)%op[4].length;used.push(j);const d=op[4][j],p={}; /* no effect twice in one pick */for(const k of Object.keys(d[1]).sort()){const v=d[1][k];p[k]=Array.isArray(v)?v[0]+(v[1]-v[0])*r():v;}
        const sp=D.FXDEF[d[0]];if(sp)for(const k in p){const q=sp.order.find(o=>o.key===k);if(q&&q.list)p[k]=Math.round(p[k]);}g.chains[bus].push({type:d[0],p});}}
    else if(t==='mod'){const n=op[2]+pickI(r(),op[3]-op[2]+1);for(let i=0;i<n;i++){const sr=op[4][pickI(r(),op[4].length)],ds=op[5][pickI(r(),op[5].length)],a=op[6]+(op[7]-op[6])*r(),sg=r()<.5?-1:1;if(!g.slots.some(q=>q.s===sr&&q.d===ds))g.slots.push({s:sr,d:ds,a:sg*a,u:0});}}
  }};
  run(R.common);run(R.cats[ci].ops);
  for(const k in g.p){const sp=PR[k];if(sp&&(sp.k==='int'||sp.k==='list'))g.p[k]=Math.round(g.p[k]);}
  return g;}
/* the full preset of a seed */
function seedPreset(seed){const g=seedBuild(seed);const chains=D.defaultChains();for(const b in g.chains)chains[b]=g.chains[b].map(n=>D.newNode(n.type,n.p));
  const tabs={a:'Sine to Saw',b:'Sine to Saw',c:'Sine to Saw',d:'Sine to Saw',e:'Sine to Saw',f:'Sine to Saw'};Object.assign(tabs,g.tabs);
  return {name:'Seed '+seed,type:g.cat,genre:'Seed',v:10,p:Object.assign({},g.p),slots:g.slots,chains,tabs,smpb:g.smpb};}
/* sections of the target on the current sound: Amount blends smooth values, switches change from 50 percent */
function seedMerge(cur,g,mask,amt){const st=JSON.parse(JSON.stringify(cur));st.p=st.p||{};
  for(const k in g.p){const s=g.sec[k];if(!(mask&(1<<s))||!PR[k])continue;const sp=PR[k],c=st.p[k]!==undefined?st.p[k]:sp.d,t=g.p[k];
    st.p[k]=(sp.k==='int'||sp.k==='list')?(amt>=.5?t:c):c+(t-c)*amt;}
  if(mask&1&&amt>=.5){st.tabs=Object.assign({},st.tabs||{},g.tabs);st.smpb=Object.assign({},g.smpb);}
  if(mask&(1<<8))st.slots=g.slots.map(x=>Object.assign({},x));
  if(mask&(1<<9)){st.chains=st.chains||{};for(const b in g.chains)st.chains[b]=g.chains[b].map(n=>D.newNode(n.type,n.p));}
  return st;}
const SEEDG={mask:(1<<12)-1,last:0};
function seedNew(){return 1+Math.floor(Math.random()*999999999);}
function seedMake(seed){seed=Math.floor(+seed);if(!(seed>=1&&seed<=999999999)){toast('A seed is a whole number from 1 to 999999999');return;}
  snap();const pr=seedPreset(seed);loadState(pr,pr.name,null);S.pid=null;SEEDG.last=seed;$('#pname').textContent=S.name;applyAfter();refreshPresetUI();toast('Seed '+seed+': '+pr.type);}
function seedRandomize(amt){const seed=seedNew();snap();const all=SEEDG.mask===(1<<12)-1&&amt>=1;
  if(all){seedMake(seed);return;}
  const cur=curPreset(),g=seedBuild(seed,cur?cur.type:null),st=seedMerge(presetState(),g,SEEDG.mask,amt);loadState(st,'Random '+seed,null);S.pid=null;SEEDG.last=seed;
  $('#pname').textContent=S.name;applyAfter();refreshPresetUI();toast('Randomized ('+SEED_SECTIONS.filter((x,i)=>SEEDG.mask&(1<<i)).join(', ')+')');}
/* one line per value, the same text as seedgen::dump in the plugin (tests compare them) */
function seedDump(g){const L=['cat '+g.cat],ks=o=>Object.keys(o).sort();for(const k of ks(g.p))L.push('p '+k+' '+g.p[k].toFixed(6)+' s'+g.sec[k]);for(const k of ks(g.tabs))L.push('tab '+k+' '+g.tabs[k]);for(const k of ks(g.smpb))L.push('smp '+k+' '+g.smpb[k]);
  for(const b of ks(g.chains))for(const n of g.chains[b])L.push('fx '+b+' '+n.type+ks(n.p).map(k=>' '+k+'='+n.p[k].toFixed(6)).join(''));for(const s of g.slots)L.push('mod '+s.s+' '+s.d+' '+s.a.toFixed(6));return L.join('\n')+'\n';}
