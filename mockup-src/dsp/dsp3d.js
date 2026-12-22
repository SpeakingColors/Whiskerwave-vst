/* part 3d: band splitter node, chains, mixer, engine, worklet source */

/* ================= Band splitter node ================= */
class SplitInst{
  constructor(E){this.E=E;this.xs=null;this.nb=0;this.bf=[];this.pk=[0,0,0,0];this.pm=undefined;}
  proc(L,R,n,P,node,depth){const E=this.E,ms2=P('mode')===1,nb=ms2?2:(node.n||3);
    if(this.nb!==nb){this.nb=nb;this.xs=new XSplit(nb);this.bf=[];for(let j=0;j<nb;j++)this.bf.push({l:new Float32Array(64),r:new Float32Array(64)});}
    if(ms2){const a=this.bf[0],b=this.bf[1];for(let i=0;i<n;i++){const m=(L[i]+R[i])*.5,s=(L[i]-R[i])*.5;a.l[i]=m;a.r[i]=m;b.l[i]=s;b.r[i]=-s;}} // mid branch hears the centre, side branch the sides; they add back to the original
    else{const f=[P('x1'),P('x2'),P('x3')].slice(0,nb-1);this.xs.set(f,E.sr);this.xs.split(L,R,n,this.bf);}
    const so=node.so||[],ms=node.ms||[],solo=so.some(Boolean);
    for(let j=0;j<nb;j++){const b=this.bf[j];const ch=node.bands&&node.bands[j];if(ch&&ch.length)E.runChain(ch,b.l,b.r,n,depth+1);}
    for(let i=0;i<n;i++){L[i]=0;R[i]=0;}
    for(let j=0;j<nb;j++){const b=this.bf[j];let pk=0;
      const mute=ms[j]||(solo&&!so[j]),g=mute?0:dbv(P('g'+(j+1)));
      for(let i=0;i<n;i++){const l=b.l[i]*g,r=b.r[i]*g;L[i]+=l;R[i]+=r;const a=Math.abs(l)>Math.abs(r)?Math.abs(l):Math.abs(r);if(a>pk)pk=a;}
      this.pk[j]=Math.max(this.pk[j]*.9,pk);}
    E.bandMeter[node.id]=this.pk;}}
fx('split','Band Split','Routing','Splits the sound into 2 to 4 frequency bands, or into mid and side. Each part gets its own effect chain and level. Parts can hold more splitters.',[
 ['x1','Split 1',40,1000,150,{k:'exp',u:' Hz',tip:'First crossover. Modulate it to sweep the band edge.'}],['x2','Split 2',200,8000,1800,{k:'exp',u:' Hz',tip:'Second crossover.'}],['x3','Split 3',1000,16000,6000,{k:'exp',u:' Hz',tip:'Third crossover.'}],
 ['g1','Band 1 level',-60,12,0,{u:' dB',tip:'Level of band 1 after its chain.'}],['g2','Band 2 level',-60,12,0,{u:' dB',tip:'Level of band 2 after its chain.'}],['g3','Band 3 level',-60,12,0,{u:' dB',tip:'Level of band 3 after its chain.'}],['g4','Band 4 level',-60,12,0,{u:' dB',tip:'Level of band 4 after its chain.'}],
 ['mode','Split by',0,0,0,{list:['Frequency','Mid / Side'],tip:'Frequency: 2 to 4 bands by pitch range. Mid / Side: part 1 is the centre of the sound, part 2 the sides. Put an EQ, a reverb or a drive on only one of them, and set each level.'}]
],SplitInst,1);
FXORDER.pop();FXDEF.split.special=true;

let NID=0;
G.newNode=function(type,over){
  const d=FXDEF[type];if(!d)return null;const p={};for(const s of d.order)p[s.key]=s.d;
  const node={id:'n'+(++NID)+'_'+Math.floor(Math.random()*1e6).toString(36),type,on:1,p};
  if(type==='tgate')node.pat=[1,0,1,1,0,1,0,1,1,0,1,1,0,1,1,0];
  if(type==='split'){node.n=3;node.bands=[[],[],[],[]];node.so=[0,0,0,0];node.ms=[0,0,0,0];}
  if(over)Object.assign(p,over);return node;};
G.defaultChains=()=>({t0:[],t1:[],t2:[],t3:[],t4:[],t5:[],t6:[],t7:[],x1:[G.newNode('verb',{mix:1})],x2:[G.newNode('delay',{mix:1})],mst:[]});
/* Effect families: Add effect lists one entry per family (its first type is the default); inside a module the Type menu switches to another type of the same family. */
const FXFAM=[['Drive',['fatcat','dist','dbdist','mbdist','dcol','fat','tape','deck','charfx','purrvc','crush','folder','exciter']],['EQ',['eq','eqa','eqd','eqp','deq']],['Dynamics',['comp','squeeze','mbc','dmaster','thick','lapcat','maxi','gate','trans']],
  ['Rhythm',['tgate','pump','stutter']],['Filter',['filt','envf','vowel']],['Modulation',['chorus','unison','flanger','phaser','rotary','trem','ring','fshift']],['Delay',['delay','xdelay','taps','sdelay']],['Reverb',['verb','purr']],
  ['Width',['wider','image','mbw','disp','haas']],['Pitch and texture',['pitch','gran','freeze']],['Voice',['vocal','voc','talk','tune']],['Tools',['util','subx','split']]];
for(const [f,l] of FXFAM)for(const t of l)if(FXDEF[t])FXDEF[t].cat=f;
for(const t in FXDEF)if(!FXFAM.some(([,l])=>l.includes(t)))FXDEF[t].cat='Tools';
G.FXFAM=FXFAM;G.FXCATS=FXFAM.map(x=>x[0]);G.FXHIDE=['haas']; // haas lives on as the Haas mode of the Widener; old saves still load it

/* ================= Engine ================= */
const TNAMES=['t0','t1','t2','t3','t4','t5','t6','t7'];const GMODKEY=/^(bus\.[a-z0-9]+\.(vol|pan|s1|s2|wid)|master)$/; // mixer and master targets of the matrix
/* voice stack (better than a plain unison): every stacked voice is a whole voice (all oscillators, filters, envelopes).
   Notes: which interval each stacked voice plays. Detune: spread in cents, centre voices closer (curve). Width: alternating pan.
   Vintage: each stacked voice gets its own small fixed offsets in pitch, level and pan, new for every note, from a hash, so it is the same in the plugin. */
/* step sequencer: up to 64 steps, each with on, velocity, semitones, ratchet, and 4 lanes of values (0..1) that are modulation sources (Seq lane 1 to 4) */
G.seqNew=()=>{const q={len:16,on:[],vel:[],semi:[],rat:[],lane:[[],[],[],[]]};for(let i=0;i<64;i++){q.on.push(1);q.vel.push(1);q.semi.push(0);q.rat.push(1);for(const l of q.lane)l.push(0);}return q;};
G.seqFix=q=>{const d=G.seqNew();if(!q)return d;d.len=Math.max(1,Math.min(64,q.len|0||16));for(const k of ['on','vel','semi','rat'])if(q[k])for(let i=0;i<64;i++)if(q[k][i]!==undefined)d[k][i]=+q[k][i];
  if(q.lane)for(let l=0;l<4;l++)if(q.lane[l])for(let i=0;i<64;i++)d.lane[l][i]=+q.lane[l][i]||0;return d;};
/* the built-in test beat for the audio input: a kick on each beat and a short hat between (same maths in the plugin) */
function testBeat(b,spb){const t=(b-Math.floor(b))*spb,b2=b+.5,t2=(b2-Math.floor(b2))*spb;return Math.sin(2*Math.PI*(50*t+6*(1-Math.exp(-25*t))))*Math.exp(-6*t)*.8+Math.sin(2*Math.PI*3000*t2)*Math.exp(-60*t2)*.3;}
/* arp rhythms: 16 steps, 1 plays, 0 rests (our own set); Euclid n: n hits spread evenly */
const ARPRHY=['1111111111111111','1010101010101010','0101010101010101','1001001001001001','1001001001001000','1001001010010010','1001001000101000','0010100010010010','1011101110111011','1101110111011101','1110111011101110','1011011010110110','1101101101101101','1100110011001100','0111011101110111','1111000011110000','1000100010001000','1010010100101001','0110011001100110'];
function arpRhy(r,i){i&=15;if(r<=0)return 1;if(r<ARPRHY.length)return ARPRHY[r][i]==='1'?1:0;const k=[5,7,9,11,13][Math.min(4,r-ARPRHY.length)];return (i*k)%16<k?1:0;}
function arpIdx(mode,idx,len){if(len<=1)return 0;if(mode===6){const per=2*len,p=idx%per;return p<len?p:per-1-p;}
  if(mode===7||mode===8){let p=idx%len;if(mode===8)p=len-1-p;return p%2===0?p/2:len-1-(p-1)/2;}
  if(mode===10||mode===11){const p=idx%(2*(len-1));if(mode===10)return p%2===0?0:1+(p-1)/2;return p%2===0?len-1:(p-1)/2;}return idx%len;}
const STKIV=[[0],[0,12],[0,7],[0,12,7,19],[0,-12],[0,12,24,36],[0,7,12,19,24],[0,-12,12],[0,7,-12],[0,5,12,17],[0,12,-12,24]];
/* chord invert: octave offset for the note at place r (0 = lowest) of the chord; Shuffle orders 2 to 4 are our own */
const CINVSH=[[1,2,3],[2,1,3],[3,1,2],[1,3,2]];
function cinvOct(c,r){if(c<=0)return 0;if(c<=7)return r<c?1:0;if(c<=14)return r<c-7?2:1;const i=r+1;if(c<=18)return i%2===0&&i/2<=c-14?1:0;if(c<=22)return i%2===1&&(i+1)/2<=c-18?1:0;return r===0?0:CINVSH[(c-23)&3][(r-1)%3];}
function shash(a,b){const x=Math.sin(a*12.9898+b*78.233)*43758.5453;return x-Math.floor(x);}
function stackSet(v,pv,j,k,ser){const u=k>1?j/(k-1)*2-1:0,cu=Math.sign(u)*Math.pow(Math.abs(u),.8),IV=STKIV[pv.stki|0]||STKIV[0],iv=IV[j%IV.length],vin=pv.stkv||0;
  const r1=shash(j+1,ser)*2-1,r2=shash(j+7,ser)*2-1,r3=shash(j+13,ser)*2-1;
  const p=clamp(cu*pv.stkw*(j%2?-1:1)+r3*vin*.25,-1,1),g=Math.pow(k,-.35)*Math.pow(10,r2*vin*1.5/20); // more voices = louder and thicker (the limiter keeps the peaks), not quieter
  v.sc=j===(k>>1)?1/g:0; // sub and attack sounds: one stacked voice plays them, at the level of an unstacked note (in phase they would add up far louder than the detuned oscillators)
  v.stkOff=cu*pv.stkd/100+iv+r1*vin*.15;v.cOct=0;v.pgL=g*(p>0?1-p:1);v.pgR=g*(p<0?1+p:1);
  const dr=k>1?(pv.stkdr||0):0;v.drA=dr*.12;v.drR=.12+.55*shash(j+19,ser);v.drP=shash(j+23,ser);v.stkT=0;} // drift: each stacked voice slowly wanders around its pitch on its own
class Engine{
  constructor(sr){
    this.sr=sr;this.pv={};this.bn={};for(const k in PR){this.pv[k]=PR[k].d;this.bn[k]=toN(k,PR[k].d);}
    this.slots=[];this.fxSlots=[];this.gl=[0,0,0,0];this.glfo=[new Lfo(),new Lfo(),new Lfo(),new Lfo()];
    this.custom=Array.from({length:20},(_, _i)=>_i).map(()=>{const a=[];for(let i=0;i<32;i++)a.push(Math.sin(i/32*TAU));return a;});
    this.draw=[];for(let j=0;j<16;j++)this.draw.push([]);for(let i=0;i<32;i++){for(let j=0;j<16;j++)if(j!==2&&j!==3)this.draw[j].push(Math.exp(-i/8));this.draw[2].push(Math.exp(-i/8));this.draw[3].push(i/31);}
    this.wheelT=0;this.bendT=0;this.atT=0;this.psm={};
    this.tab=[null,null,null,null,null,null];this.smp=[null,null,null,null,null,null];
    this.wheel=0;this.bend=0;this.at=0;this.serial=0;this.glideFrom=null;this.beat=0;
    this.voices=[];for(let i=0;i<32;i++)this.voices.push(new Voice(this,i));
    this.tk=[0,1,2,3,4,5,6,7].map(()=>({l:new Float32Array(BLK),r:new Float32Array(BLK)}));
    this.aux=[0,1].map(()=>({l:new Float32Array(BLK),r:new Float32Array(BLK)}));this.mst={l:new Float32Array(BLK),r:new Float32Array(BLK)};this.fxo={l:new Float32Array(BLK),r:new Float32Array(BLK)};
    this.dry=[];for(let i=0;i<6;i++)this.dry.push({l:new Float32Array(BLK),r:new Float32Array(BLK)});
    this.chains={t0:[],t1:[],t2:[],t3:[],t4:[],t5:[],t6:[],t7:[],x1:[],x2:[],mst:[]};this.rt={};this.nodeById={};this.nodeMeter={};this.bandMeter={};this.nodeVis={};
    this.meter={};for(const b of [...TNAMES,'x1','x2','fx','mst'])this.meter[b]={l:0,r:0};
    this.bg={};for(const b of [...TNAMES,'x1','x2','fx','mst'])this.bg[b]={l:0,r:0,init:false};
    this.held=[];this.mstack=[];this.down=0;this.evq=[];this.nextStep=0;this.si=0;this.arpWas=false;this.lastVel=.6;this.lastKey=.5;this.lastRnd=0;this.lastNote=60;this.curPitch=60;
    this.seq=G.seqNew();this.qv=[0,0,0,0];this.rv=[0,0];this.rvT=[0,0];
    this.scope=new Float32Array(2048);this.sp=0;
    this.ml=new Float32Array(BLK);this.mr=new Float32Array(BLK);
    const r=G.RECIPES&&G.RECIPES[0];if(r){const t=G.makeTable(r[0],32);if(t){t.build(0,0);this.tab=[t,t,t,t,t,t];}}
  }
  gsrc(name,v){return v.sv[name]||0;}
  /* ---- parameters ---- */
  setParam(k,v){const p=PR[k];if(!p)return;this.pv[k]=v;this.bn[k]=toN(k,v);}
  /* Speech: the words of each oscillator (compiled once here, then every voice reads them) */
  setSay(o,text){if(!this.spProg){this.spProg=[];this.spText=[];this.spCnt=new Int32Array(6);}this.spText[o]=String(text||'');this.spProg[o]=spCompile(this.spText[o]);this.spCnt[o]=0;}
  classicTabs(){if(!this._cl){const mk=n=>{const t=G.makeTable(n,32);t.build(0,0);return t;};this._cl={s1:mk('Spectral Waves 1'),s2:mk('Spectral Waves 2'),saw:mk('Sine to Saw')};}return this._cl;} // the Classic oscillator's own tables (built once)
  setTable(o,name,sw,sk){const t=G.makeTable(name,32);if(!t)return;t.build(sw||0,sk||0);this.tab[o]=t;}
  setFrames(o,name,frames,sw,sk){const fr=frames.map(f=>f instanceof Float32Array?f:Float32Array.from(f));const t=new WT(name,'User',fr);t.build(sw||0,sk||0);this.tab[o]=t;}
  setSlots(s){this.slots=(s||[]).filter(x=>x&&!x.b); // bypassed routes are ignored
   this.fxSlots=[];this.gSlots=[];for(const x of this.slots){if(x&&x.d&&!x.b&&x.d.slice(0,3)==='fx:'){const q=x.d.split(':');this.fxSlots.push({s:x,id:q[1],key:q[2]});}else if(x&&x.d&&!x.b&&GMODKEY.test(x.d))this.gSlots.push(x);}}
  setChains(c){this.chains=Object.assign({t0:[],t1:[],t2:[],t3:[],x1:[],x2:[],mst:[]},c);
    const map={};const walk=list=>{for(const nd of list){map[nd.id]=nd;if(nd.bands)for(const b of nd.bands)walk(b);}};
    for(const k in this.chains)walk(this.chains[k]);this.nodeById=map;
    for(const id in this.rt)if(!map[id])delete this.rt[id];}
  /* ---- FX chain running ---- */
  mkP(node){const def=FXDEF[node.type];return k=>{const s=def.ps[k];if(!s)return k==='mix'?1:0;const v=node.p[k]===undefined?s.d:node.p[k],m=node.m&&node.m[k];if(!m)return v;return fxV(s,fxN(s,v)+m);};}
  runChain(list,L,R,n,depth){if(!list)return; // a chain that an older save does not have
    for(let q=0;q<list.length;q++){const node=list[q];if(!node.on)continue;
      const def=FXDEF[node.type];if(!def)continue;
      let inst=this.rt[node.id];if(!inst||inst.type!==node.type){inst=new def.ctor(this);inst.type=node.type;this.rt[node.id]=inst;}
      const P=node._P||(Object.defineProperty(node,'_P',{value:this.mkP(node),enumerable:false,writable:true}),node._P);
      const mix=P('mix'),pm=inst.pm===undefined?mix:inst.pm,wm=def.ps.wmid?P('wmid'):1,ws=def.ps.wside?P('wside'):1,msx=wm<.999||ws<.999,wet=mix<.999||pm<.999||msx,dry=this.dry[depth];
      if(wet){for(let i=0;i<n;i++){dry.l[i]=L[i];dry.r[i]=R[i];}}
      inst.proc(L,R,n,P,node,depth);
      if(wet&&inst.alignDry)inst.alignDry(dry.l,dry.r,n);
      if(wet&&!msx){for(let i=0;i<n;i++){const a=pm+(mix-pm)*(i+1)/n;L[i]=dry.l[i]*(1-a)+L[i]*a;R[i]=dry.r[i]*(1-a)+R[i]*a;}}
      else if(wet){for(let i=0;i<n;i++){const a=pm+(mix-pm)*(i+1)/n,am=a*wm,as=a*ws,dm=(dry.l[i]+dry.r[i])*.5,ds=(dry.l[i]-dry.r[i])*.5,m=dm+((L[i]+R[i])*.5-dm)*am,s=ds+((L[i]-R[i])*.5-ds)*as;L[i]=m+s;R[i]=m-s;}} // the effect on the mid and the sides at their own amounts
      inst.pm=mix;
      if(inst.gr!==undefined)this.nodeMeter[node.id]=inst.gr;if(inst.vb)this.nodeVis[node.id]=inst.vb;
      for(let i=0;i<n;i++){const l=L[i],r=R[i];if(!(l>-8&&l<8)||!(r>-8&&r<8)){for(let j=0;j<n;j++){L[j]=0;R[j]=0;}if(inst.reset)inst.reset();break;}}}}
  applyFxMod(dt){dt=dt||128/this.sr;
    for(const id in this.nodeById){const m=this.nodeById[id].m;if(m)for(const k in m)m[k]=0;}
    for(const f of this.fxSlots){const nd=this.nodeById[f.id];if(!nd||!FXDEF[nd.type]||!FXDEF[nd.type].ps[f.key])continue;
      const s=f.s;let v=this.gsrc(s.s);
      v=G.mshape(s,v,this.fxsm||(this.fxsm=[]),this.fxSlots.indexOf(f),dt);
      nd.m=nd.m||{};nd.m[f.key]=(nd.m[f.key]||0)+v*s.a;}
    /* mixer and master routes: pan, level and sends of every track and bus can be modulated too (same sources as the FX routes) */
    const gm=this.gm||(this.gm={});for(const k in gm)delete gm[k];this.gSlots=this.gSlots||[];
    for(let i=0;i<this.gSlots.length;i++){const s=this.gSlots[i];const v=G.mshape(s,this.gsrc(s.s),this.gsm||(this.gsm=[]),i,dt);gm[s.d]=(gm[s.d]||0)+v*s.a;}}
  gsrc(id){let v=0;
      switch(id){case 'l1':case 'l2':case 'l3':case 'l4':v=this.gl[+id[1]-1];break;
        case 'm1':case 'm2':case 'm3':case 'm4':case 'm5':case 'm6':case 'm7':case 'm8':v=this.pv[id];break;case 'wheel':v=this.wheel;break;case 'bend':v=this.bend;break;case 'at':v=this.at;break;
        case 'q1':case 'q2':case 'q3':case 'q4':v=this.qv[+id[1]-1];break;case 'r1':case 'r2':v=this.rv[+id[1]-1];break;case 'in':v=this.inf||0;break;case 'ap':v=this.ap||0;break;case 'av':v=this.av||0;break;case 'vel':v=this.lastVel;break;case 'key':v=this.lastKey;break;case 'rnd':v=this.lastRnd;break;case 'out':v=this.outLev||0;break;
        case 'e1':case 'e2':case 'e3':case 'e4':case 'e5':case 'e6':case 'e7':case 'e8':case 'e9':case 'e10':case 'e11':case 'e12':case 'e13':case 'e14':case 'e15':case 'e16':{let mx=0;for(const vo of this.voices)if(vo.active&&vo.sv[id]>mx)mx=vo.sv[id];v=mx;break;}
        default:if(id[0]==='y'){let mx=0;for(const vo of this.voices)if(vo.active&&vo.sv[id]>mx)mx=vo.sv[id];v=mx;}}
      return v;}
  gv(k){const a=this.gm&&this.gm[k];return a===undefined?this.pv[k]:fromN(k,this.bn[k]+a);} // a mixer or master value with its modulation
  /* ---- notes, voices, arp ---- */
  alloc(poly){const vs=this.voices;let live=0;for(const v of vs)if(v.active&&!v.kfd)live++;
    const free=()=>{for(const v of vs)if(!v.active)return v;return null;};
    if(live<poly){const f=free();if(f)return f;}
    let best=null;for(const v of vs){if(!v.active||v.kfd)continue;if(!v.gate&&(!best||v.serial<best.serial))best=v;}
    if(!best)for(const v of vs){if(!v.active||v.kfd)continue;if(!best||v.serial<best.serial)best=v;}
    if(best)best.fadeKill(6); // stolen voice fades out over 6 ms on a spare voice slot instead of being cut
    const f=free();if(f)return f;
    let o=null;for(const v of vs)if(v.kfd&&(!o||v.kf<o.kf))o=v;if(o){o.kill();return o;}
    if(best){best.kill();return best;}return vs[0];}
  trigger(note,vel){const pv=this.pv,mode=pv.vmode;
    this.lastVel=vel;this.lastKey=clamp((note-36)/60,0,1);this.lastNote=note;this.lastRnd=Math.random()*2-1;
    if(mode===0){for(const x of this.voices)if(x.active&&!x.kfd&&x.note===note){x.fadeKill(x.gate?6:40);x.gate=false;} // same note again: new voice, the old one (held or still ringing out) fades, so repeated notes do not pile up
      while(this.voices.length<Math.min(256,pv.poly*Math.max(1,Math.round(pv.stk||1))))this.voices.push(new Voice(this,this.voices.length)); // more voices are made when the limit is raised; polyphony counts notes, a stack does not cut it
      const k=Math.max(1,Math.round(pv.stk||1)),ser=this.serial||0;
      for(let j=0;j<k;j++){const v=this.alloc(Math.min(pv.poly*k,this.polyCap||256));if(v.active)v.kill();this.glideFrom=null; // a stack of whole voices per note
        stackSet(v,pv,j,k,ser);v.start(note,vel,true);v.cClk=this.clk||0;}
      if(pv.cinv|0)this.applyCinv();}
    else{const k=Math.max(1,Math.min(16,Math.round(pv.stk||1))),v=this.voices[0],leg=mode===2&&v.active&&v.gate;this.glideFrom=v.active?v.noteCur:null;const ser=this.serial||0;
      while(this.voices.length<k)this.voices.push(new Voice(this,this.voices.length));
      for(let j=k;j<16&&j<this.voices.length;j++){const w=this.voices[j];if(w.active&&!w.kfd)w.fadeKill(6);} // mono and legato stack too: voices 1 to k-1 follow voice 0
      for(let j=0;j<k;j++){const w=this.voices[j];stackSet(w,pv,j,k,ser);if(j>0&&!leg&&w.active)w.kill();if(j>0){w.noteCur=v.active?v.noteCur:note;}}
      this.mstack=this.mstack.filter(x=>x.n!==note);this.mstack.push({n:note,v:vel});for(let j=k-1;j>=0;j--){const w=this.voices[j];w.start(note,vel,!(leg&&w.active&&w.gate));}}}
  applyCinv(){const c=this.pv.cinv|0,now=this.clk||0,win=.03*this.sr,g=this.voices.filter(v=>v.active&&v.gate&&!v.kfd),keys=[...new Set(g.map(v=>v.note))].sort((a,b)=>a-b); // the chord = keys held now; only notes started in the last 30 ms move
    for(const v of g){if(now-(v.cClk||0)>win)continue;const o=cinvOct(c,keys.indexOf(v.note));v.stkOff+=12*(o-(v.cOct||0));v.cOct=o;}}
  untrigger(note){const pv=this.pv;
    if(pv.vmode===0){for(const v of this.voices)if(v.active&&v.gate&&v.note===note)v.release();}
    else{this.mstack=this.mstack.filter(x=>x.n!==note);const v=this.voices[0];
      if(!v.active||!v.gate||v.note!==note)return;
      const k=Math.max(1,Math.min(16,Math.round(pv.stk||1),this.voices.length));
      if(this.mstack.length){const b=this.mstack[this.mstack.length-1];this.glideFrom=v.noteCur;for(let j=k-1;j>=0;j--)this.voices[j].start(b.n,b.v,pv.vmode===1);}else for(let j=0;j<k;j++){const w=this.voices[j];if(w.active&&w.gate)w.release();}}}
  noteOn(note,vel){vel=vel===undefined?.8:vel;
    if(this.pv['arp.on']){if(this.pv['arp.hold']&&this.down===0)this.held=[];this.down++;this.held=this.held.filter(x=>x.n!==note);this.held.push({n:note,v:vel});return;}
    this.trigger(note,vel);}
  noteOff(note){
    if(this.pv['arp.on']){this.down=Math.max(0,this.down-1);if(!this.pv['arp.hold'])this.held=this.held.filter(x=>x.n!==note);return;}
    this.untrigger(note);}
  panic(){for(const v of this.voices)v.kill();this.held=[];this.mstack=[];this.evq=[];this.down=0;this.sus=0;for(const id in this.rt){const r=this.rt[id];if(r.reset)r.reset();else delete this.rt[id];}} // also clears every effect tail (reverb, delay ...)
  arpNotes(){const pv=this.pv,oc=pv['arp.oct'];let base=this.held.map(x=>x.n);const vel={};for(const x of this.held)vel[x.n]=x.v;
    if(pv['arp.mode']===9)base=base.slice().sort((a,b)=>vel[b]-vel[a]||a-b);else if(pv['arp.mode']!==4)base=base.slice().sort((a,b)=>a-b);
    const out=[];for(let o=0;o<oc;o++)for(const n of base)out.push({n:n+12*o,v:vel[n]});return out;}
  tickArp(bb){const pv=this.pv,div=[1,.5,.25,.125,1/3,1/6][pv['arp.rate']],end=this.beat+bb;
    if(!this.arpWas){this.arpWas=true;this.si=Math.ceil(this.beat/div);this.nextStep=this.si*div;}
    while(this.nextStep<end){
      const t=this.nextStep,list=this.arpNotes();
      if(list.length){const L=this.seq.len,i=this.si%L,mode=pv['arp.mode'],ty=pv['arp.type']|0,Q=this.seq,son=(ty===0?1:Q.on[i])&&arpRhy(pv['arp.rhy']|0,this.si),svel=ty===0?1:Q.vel[i],ssemi=ty===0?0:Q.semi[i],srat=ty===0?1:(Q.rat[i]||1);this.apT=(this.si%16)/15;this.avT=0; // Plays: 0 Arp (grid ignored), 1 Sequencer (grid from the lowest key), 2 Both
        if(son){const swing=(this.si%2)?pv['arp.swing']*div:0;let notes=[];
          if(ty===1){let lo=list[0];for(const x of list)if(x.n<lo.n)lo=x;notes=[lo];}
          else if(mode===5)notes=list;
          else{const len=list.length;let idx=this.si;
            if(mode===0||mode===4)idx=idx%len;else if(mode===1)idx=len-1-(idx%len);
            else if(mode===2){const per=Math.max(1,2*len-2),p=idx%per;idx=p<len?p:per-p;}else if(mode===3)idx=Math.floor(Math.random()*len);else idx=arpIdx(mode,idx,len);
            notes=[list[idx]];}
          if(notes.length)this.avT=clamp(notes[0].v*svel,.05,1);
          const r=srat,sub=div/r,gl=sub*pv['arp.gate'];
          for(let k=0;k<r;k++)for(const nt of notes){const n=nt.n+ssemi,v=clamp(nt.v*svel,.05,1),t0=t+swing+k*sub;
            this.evq.push({t:t0,on:1,n,v});this.evq.push({t:t0+gl,on:0,n,v:0});}}}
      this.si++;this.nextStep=this.si*div;}
    this.evq.sort((a,b)=>a.t-b.t);
    while(this.evq.length&&this.evq[0].t<end){const e=this.evq.shift();if(e.on)this.trigger(e.n,e.v);else this.untrigger(e.n);}}
  /* ---- blocks ---- */
  setSmooth(k,v){const p=PR[k];if(!p)return;if(p.k==='list'||p.k==='int'||typeof v!=='number'||!(k in this.pv)){delete this.psm[k];this.setParam(k,v);return;}
    const n0=this.bn[k],n1=toN(k,v),steps=Math.max(1,Math.round(this.sr*.015/BLK)); // knob moves glide over about 15 ms (linear, in the knob's own scale)
    if(Math.abs(n1-n0)<1e-9){this.setParam(k,v);delete this.psm[k];return;}this.psm[k]={n:n1,d:(n1-n0)/steps,left:steps,v};}
  block(m){const pv=this.pv,sr=this.sr,dt=m/sr,bb=m*pv.bpm/60/sr;
    {const M=this.inM||(this.inM=new Float32Array(BLK)),g=Math.pow(10,(pv['inf.gain']||0)/20),ka=1-Math.exp(-1/((pv['inf.att']||10)*.001*sr)),kr=1-Math.exp(-1/((pv['inf.rel']||200)*.001*sr)),L=this.inL,Rr=this.inR,p0=this.inPos||0,tb=(pv['inf.src']|0)===1,spb=60/Math.max(20,pv.bpm||120);let e=this.infE||0; // Input follower and the input signal for this block
      for(let i=0;i<m;i++){const x=tb?testBeat(this.beat+i/sr/spb,spb)*g:L?(L[p0+i]+(Rr?Rr[p0+i]:L[p0+i]))*.5*g:0;M[i]=x;const a=Math.abs(x);e+=(a-e)*(a>e?ka:kr);}this.infE=e;this.inf=Math.min(1,e);}
    for(const k in this.psm){const q=this.psm[k];q.left--;if(q.left<=0){this.setParam(k,q.v);delete this.psm[k];}else{const nn=this.bn[k]+q.d;this.bn[k]=nn;this.pv[k]=fromN(k,nn);}}
    {const kk=1-Math.exp(-dt/.008);this.wheel+=(this.wheelT-this.wheel)*kk;this.bend+=(this.bendT-this.bend)*kk;this.at+=(this.atT-this.at)*kk;} // 8 ms smoothing on wheel, bend and aftertouch
    {const Q=this.seq,div=[1,.5,.25,.125,1/3,1/6][pv['arp.rate']|0],L=Math.max(1,Q.len|0);let st=Math.floor(this.beat/div)%L;if(st<0)st+=L;this.qStep=st;const kk=1-Math.exp(-dt/.005); // sequencer lanes: one value per step at the arp rate, always running with the tempo; 5 ms glide so steps never click
      for(let k=0;k<4;k++){const ln=Q.lane&&Q.lane[k];this.qv[k]+=((ln?+ln[st]||0:0)-this.qv[k])*kk;}for(let k=0;k<2;k++)this.rv[k]+=(this.rvT[k]-this.rv[k])*kk;if(!pv['arp.on']){this.apT=0;this.avT=0;}this.ap=(this.ap||0)+((this.apT||0)-(this.ap||0))*kk;this.av=(this.av||0)+((this.avT||0)-(this.av||0))*kk;} // Arp step and Arp accent (arp to matrix): set on each arp step, same 5 ms glide
    if(pv['arp.on'])this.tickArp(bb);else if(this.arpWas){this.arpWas=false;for(const e of this.evq)if(!e.on)this.untrigger(e.n);this.evq=[];for(const v of this.voices)if(v.active&&v.gate)v.release();this.held=[];this.down=0;}
    for(let i=0;i<4;i++){const k='l'+(i+1)+'.',sy=pv[k+'sync'];const rate=sy>0?pv.bpm/60/SYNCDIV[sy]:pv[k+'rate'];
      this.gl[i]=this.glfo[i].tick(dt,rate,pv[k+'shape'],pv[k+'sm'],pv[k+'fade'],this.custom[i]);}
    {let b=null;for(const v of this.voices)if(v.active&&!v.kfd&&(!b||v.serial>b.serial))b=v;this.curPitch=(b?b.noteCur:this.lastNote)+this.bend*pv.bendr;} // pitch of the newest voice, for the Autotune and Vocoder FX
    this.applyFxMod(dt);
    for(let t=0;t<8;t++){this.tk[t].l.fill(0,0,m);this.tk[t].r.fill(0,0,m);}
    {let g=false;for(const v of this.voices)if(v.active&&v.gate){g=true;break;}this.spIdle=g?0:(this.spIdle||0)+m;} // Speech restart after a pause
    for(let i=0;i<this.voices.length;i++){const v=this.voices[i];if(v.active){if(v.control(m))v.render(m);}}
    this.mixdown(m);this.beat+=bb;this.clk=(this.clk||0)+m;}
  wswap(name,v){const w=this.wd||(this.wd={});const o=w[name]===undefined?v:w[name];w[name]=v;return [o,v];} // width of a channel, ramped over the block
  swap(name,tl,tr){const g=this.bg[name];if(!g.init){g.l=tl;g.r=tr;g.init=true;}const o=[g.l,g.r];g.l=tl;g.r=tr;return o;}
  mixdown(m){const pv=this.pv,mt=this.mst;mt.l.fill(0,0,m);mt.r.fill(0,0,m);this.fxo.l.fill(0,0,m);this.fxo.r.fill(0,0,m);for(const a of this.aux){a.l.fill(0,0,m);a.r.fill(0,0,m);}
    const peak=(name,L,R)=>{let pl=0,pr=0;for(let i=0;i<m;i++){const a=L[i]<0?-L[i]:L[i],b=R[i]<0?-R[i]:R[i];if(a>pl)pl=a;if(b>pr)pr=b;}
      const me=this.meter[name];me.l=Math.max(me.l*.92,pl);me.r=Math.max(me.r*.92,pr);};
    for(let t=0;t<8;t++){const tk=this.tk[t],nm=TNAMES[t],P='bus.'+nm+'.';
      this.runChain(this.chains[nm],tk.l,tk.r,m,0);
      const s1=this.gv(P+'s1'),s2=this.gv(P+'s2');
      const v=this.gv(P+'vol'),pn=this.gv(P+'pan'),tv=v<=-59.9?0:dbv(v),tl=tv*Math.cos((pn*.5+.5)*PI/2)*1.414,tr=tv*Math.sin((pn*.5+.5)*PI/2)*1.414;
      const [pl,pr]=this.swap(nm,tl,tr);
      let dest=pv[P+'dest'];let target=null;if(dest>=3){const tt=dest-2;if(tt>t)target=this.tk[tt];else dest=0;}
      const a1=this.aux[0],a2=this.aux[1];
      const [w0,w1]=this.wswap(nm,this.gv(P+'wid'));
      for(let i=0;i<m;i++){const w=(i+1)/m,gl=pl+(tl-pl)*w,gr=pr+(tr-pr)*w,wd=w0+(w1-w0)*w;let l=tk.l[i]*gl,r=tk.r[i]*gr;if(wd!==1){const md=(l+r)*.5,sd=(l-r)*.5*wd;l=md+sd;r=md-sd;}tk.l[i]=l;tk.r[i]=r;
        if(s1>0){a1.l[i]+=l*s1;a1.r[i]+=r*s1;}if(s2>0){a2.l[i]+=l*s2;a2.r[i]+=r*s2;}
        if(target){target.l[i]+=l;target.r[i]+=r;}else if(dest===1){a1.l[i]+=l;a1.r[i]+=r;}else if(dest===2){a2.l[i]+=l;a2.r[i]+=r;}else{mt.l[i]+=l;mt.r[i]+=r;}}
      peak(nm,tk.l,tk.r);}
    for(let x=0;x<2;x++){const a=this.aux[x],nm='x'+(x+1),P='bus.'+nm+'.';
      this.runChain(this.chains[nm],a.l,a.r,m,0);
      const v=this.gv(P+'vol'),pn=this.gv(P+'pan'),tv=v<=-59.9?0:dbv(v),tl=tv*Math.cos((pn*.5+.5)*PI/2)*1.414,tr=tv*Math.sin((pn*.5+.5)*PI/2)*1.414;
      const [pl,pr]=this.swap(nm,tl,tr);
      const xd=x===0?pv['bus.x1.dest']:(pv['bus.x2.dest']===1?2:0);
      const [w0,w1]=this.wswap(nm,this.gv(P+'wid'));
      for(let i=0;i<m;i++){const w=(i+1)/m,wd=w0+(w1-w0)*w;let l=a.l[i]*(pl+(tl-pl)*w),r=a.r[i]*(pr+(tr-pr)*w);if(wd!==1){const md=(l+r)*.5,sd=(l-r)*.5*wd;l=md+sd;r=md-sd;}a.l[i]=l;a.r[i]=r;if(xd===1){this.aux[1].l[i]+=l;this.aux[1].r[i]+=r;}else if(xd===2){mt.l[i]+=l;mt.r[i]+=r;}else{this.fxo.l[i]+=l;this.fxo.r[i]+=r;}}
      peak(nm,a.l,a.r);}
    {const fo=this.fxo,v=this.gv('bus.fx.vol'),pn=this.gv('bus.fx.pan'),tv=v<=-59.9?0:dbv(v),tl=tv*Math.cos((pn*.5+.5)*PI/2)*1.414,tr=tv*Math.sin((pn*.5+.5)*PI/2)*1.414;const [pl,pr]=this.swap('fx',tl,tr);
      const [w0,w1]=this.wswap('fx',this.gv('bus.fx.wid')),dir=pv['bus.fx.dest']===1,dl=this.fxdir||(this.fxdir={l:new Float32Array(BLK),r:new Float32Array(BLK)});
      for(let i=0;i<m;i++){const w=(i+1)/m,wd=w0+(w1-w0)*w;let l=fo.l[i]*(pl+(tl-pl)*w),r=fo.r[i]*(pr+(tr-pr)*w);if(wd!==1){const md=(l+r)*.5,sd=(l-r)*.5*wd;l=md+sd;r=md-sd;}fo.l[i]=l;fo.r[i]=r;if(dir){dl.l[i]=l;dl.r[i]=r;}else{dl.l[i]=0;dl.r[i]=0;mt.l[i]+=l;mt.r[i]+=r;}}
      peak('fx',fo.l,fo.r);}
    this.runChain(this.chains.mst,mt.l,mt.r,m,0);
    {const v=this.gv('bus.mst.vol')+this.gv('master'),pn=this.gv('bus.mst.pan'),tv=v<=-59.9?0:dbv(v),tl=tv*Math.cos((pn*.5+.5)*PI/2)*1.414,tr=tv*Math.sin((pn*.5+.5)*PI/2)*1.414;
      const [pl,pr]=this.swap('mst',tl,tr);
      const lim=pv.lim,ce=dbv(pv.ceil);
      const [w0,w1]=this.wswap('mst',this.gv('bus.mst.wid')),dl=this.fxdir;
      for(let i=0;i<m;i++){const w=(i+1)/m,wd=w0+(w1-w0)*w;let l=mt.l[i]*(pl+(tl-pl)*w),r=mt.r[i]*(pr+(tr-pr)*w);if(wd!==1){const md=(l+r)*.5,sd=(l-r)*.5*wd;l=md+sd;r=md-sd;}if(dl){l+=dl.l[i];r+=dl.r[i];} // FX out on Direct joins here, after the master chain and fader
        if(!(l>-40&&l<40))l=0;if(!(r>-40&&r<40))r=0;mt.l[i]=l;mt.r[i]=r;}
      if(!this.mlim||this.mlim.sr!==this.sr)this.mlim=new G.LookLim(this.sr);
      if(lim)this.mlim.proc(mt.l,mt.r,m,ce,140);
      this.limGR=this.mlim.gr;
      for(let i=0;i<m;i++){let l=mt.l[i],r=mt.r[i];if(l>ce)l=ce;else if(l<-ce)l=-ce;if(r>ce)r=ce;else if(r<-ce)r=-ce;if(!lim){if(l>1)l=1;else if(l<-1)l=-1;if(r>1)r=1;else if(r<-1)r=-1;}
        mt.l[i]=l;mt.r[i]=r;this.ml[i]=l;this.mr[i]=r;this.scope[this.sp]=(l+r)*.5;this.sp=(this.sp+1)&2047;}
      peak('mst',mt.l,mt.r);{const pk=Math.max(this.meter.mst.l,this.meter.mst.r);this.outLev=pk>1e-6?Math.min(1,Math.max(0,(20*Math.log10(pk)+48)/48)):0;}}} // Audio Out source: the synth's own output level, -48 to 0 dB as 0 to 1
  setInput(l,r){this.inL=l||null;this.inR=r||null;} // audio input (the track the plugin sits on): for the Input follower and the Input modulation source
  process(oL,oR,n){let pos=0;
    while(pos<n){const m=Math.min(BLK,n-pos);this.inPos=pos;this.block(m);for(let i=0;i<m;i++){oL[pos+i]=this.ml[i];oR[pos+i]=this.mr[i];}pos+=m;}}
  vis(){let nv=0,nw=null;for(const x of this.voices)if(x.active){nv++;if(!nw||x.serial>nw.serial)nw=x;}
    const sc=new Float32Array(2048);for(let i=0;i<2048;i++)sc[i]=this.scope[(this.sp+i)&2047];
    return {meter:this.meter,lgr:this.limGR||0,nodes:this.nodeMeter,bands:this.bandMeter,fxv:this.nodeVis,gl:this.gl.slice(),nv,
      env:(()=>{const a=[];for(let i=1;i<=16;i++)a.push(nw?nw.sv['e'+i]:0);return a;})(),lfo:nw?[nw.sv.l1,nw.sv.l2,nw.sv.l3,nw.sv.l4]:this.gl.slice(),
      sen:nw?Array.from(nw.senV):[0,0,0,0,0,0,0,0],pos:nw&&nw.pcache?nw.pcache.map(c=>c.pos):[0,0,0,0,0,0],steps:this.si%(this.seq.len||16),qstep:this.qStep|0,qv:this.qv.slice(),scope:sc};}
  msg(m){switch(m.t){
    case 'on':this.noteOn(m.n,m.v);break;case 'off':this.noteOff(m.n);break;case 'panic':this.panic();break;
    case 'set':this.setSmooth(m.k,m.v);break;case 'setm':for(const k in m.p)this.setParam(k,m.p[k]);break;
    case 'slots':this.setSlots(m.s);break;case 'chains':this.setChains(m.c);break;
    case 'wheel':this.wheelT=m.v;break;case 'rlane':this.rvT[m.k]=m.v;break;case 'bend':this.bendT=m.v;break;case 'at':this.atT=m.v;break;
    case 'table':this.setTable(m.o,m.name,m.sw,m.sk);break;case 'frames':this.setFrames(m.o,m.name,m.frames,m.sw,m.sk);break;case 'say':this.setSay(m.o,m.text);break;
    case 'sample':this.smp[m.o]=m.z?{z:m.z.map(z=>({d:z.d instanceof Float32Array?z.d:Float32Array.from(z.d),sd:z.sd&&z.sd.length===z.d.length?(z.sd instanceof Float32Array?z.sd:Float32Array.from(z.sd)):null,sr:z.sr||44100,root:z.root===undefined?60:z.root,tune:z.tune||0,lo:z.lo===undefined?0:z.lo,hi:z.hi===undefined?127:z.hi,vlo:z.vlo||0,vhi:z.vhi===undefined?127:z.vhi,ls:z.ls||0,le:z.le||0,nl:!!z.nl,g:z.g===undefined?1:z.g})),name:m.name||''}:m.d?{z:[{d:m.d instanceof Float32Array?m.d:Float32Array.from(m.d),sr:m.sr,root:60,tune:0,lo:0,hi:127,vlo:0,vhi:127,ls:0,le:0}]}:null;break;
    case 'draw':this.draw[m.i]=m.pts;break;case 'custom':this.custom[m.i]=m.pts;break;case 'seq':this.seq=G.seqFix(m.seq);break;
    case 'beat':this.beat=m.v;break;}}
}
G.Engine=Engine;

/* source of the AudioWorklet module (the whole DSP is sent along so it runs on the audio thread) */
G.workletSource=function(){
  return "const WWMAKE="+WWMAKE.toString()+";\n"+
  "class WWP extends AudioWorkletProcessor{constructor(){super();const G={};WWMAKE(G);this.E=new G.Engine(sampleRate);this.t=0;this.bad=false;this.ld=0;this.ln=0;this.load=0;\n"+
  " this.port.onmessage=e=>{try{this.E.msg(e.data);}catch(x){this.port.postMessage({t:'err',m:String(x&&x.stack||x)});}};\n"+
  " this.port.postMessage({t:'ready'});}\n"+
  " process(i,o){const c=o[0],L=c[0],R=c[1]||c[0];\n"+
  "  const t0=Date.now();if(!this.bad){try{this.E.process(L,R,L.length);}catch(x){this.bad=true;this.port.postMessage({t:'err',m:String(x&&x.stack||x)});}}\n"+
  // browser safety net: when this page cannot render in real time, play fewer voices instead of stuttering (the plugin has no such limit)
  "  this.ld+=Date.now()-t0;this.ln+=L.length;if(this.ln>=sampleRate*.25){const E=this.E,load=this.ld/(this.ln/sampleRate*1000);this.ld=0;this.ln=0;this.load=load;let cap=E.polyCap||256;const act=E.voices.filter(v=>v.active&&!v.kfd);\n"+
  "   if(load>.8){cap=Math.max(3,Math.min(cap,act.length)-(load>1.1?3:1));const rel=act.filter(v=>!v.gate).sort((a,b)=>a.serial-b.serial);for(let k=0;k<rel.length&&act.length-k>cap;k++)rel[k].fadeKill(20);}else if(load<.45&&cap<256)cap+=2;E.polyCap=cap;}\n"+
  "  this.t+=L.length;if(this.t>=2048){this.t=0;try{this.port.postMessage(Object.assign({t:'vis',load:this.load,cap:this.E.polyCap||256},this.E.vis()));}catch(x){}}\n"+
  "  return true;}}\n"+
  "registerProcessor('ww',WWP);";};
} // end WWMAKE
