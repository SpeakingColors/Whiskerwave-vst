/* ===== ARP piano roll: draw and edit notes like a DAW piano roll, play them on the sound, loop, own tempo or synced, key and scale, import and export MIDI, patterns and a generator =====
   Same rules in the plugin (src/EditorRoll.inc and the processor): 24 ticks per beat, 4/4, 1 to 8 bars.
   Tempo: its own BPM, or Sync: the DAW tempo, and while the DAW plays the roll plays locked to its bars (in this web page Sync follows the Tempo knob). */
const ROLL={bars:2,notes:[],loop:true,snap:6,playing:false,pos:0,top:84,rowPx:11,rows:20,name:'',seed:1,style:0,held:[],acc:0,last:0,timer:0,
  bpm:140,sync:false,tool:0,cur:0,pend:-1,chain:false,midiOut:0,lane:'vel',lanes:{},slots:[],lastLv:{},scale:{on:false,root:0,type:1},follow:true,keepPlay:true,fold:false,vx:0,vspan:0,cursor:0,lastLen:6,undo:[],redo:[],clip:null,box:null,hover:-1};
const RT=24,RSNAP=[['1/4',24],['1/8',12],['1/16',6],['1/32',3],['1/16 triplet',4],['1/8 triplet',8]];
const RNN=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'];
const RSCALES=[['Major',[0,2,4,5,7,9,11]],['Minor',[0,2,3,5,7,8,10]],['Dorian',[0,2,3,5,7,9,10]],['Phrygian',[0,1,3,5,7,8,10]],['Lydian',[0,2,4,6,7,9,11]],['Mixolydian',[0,2,4,5,7,9,10]],['Locrian',[0,1,3,5,6,8,10]],
  ['Harmonic Minor',[0,2,3,5,7,8,11]],['Melodic Minor',[0,2,3,5,7,9,11]],['Phrygian Dominant',[0,1,4,5,7,8,10]],['Hungarian Minor',[0,2,3,6,7,8,11]],['Major Pentatonic',[0,2,4,7,9]],['Minor Pentatonic',[0,3,5,7,10]],
  ['Blues',[0,3,5,6,7,10]],['Whole Tone',[0,2,4,6,8,10]],['Hirajoshi',[0,2,3,7,8]],['In Sen',[0,1,5,7,10]],['Chromatic',[0,1,2,3,4,5,6,7,8,9,10,11]]];
const rName=n=>RNN[((n%12)+12)%12]+(Math.floor(n/12)-1); // C4 = 60
const rIn=n=>RSCALES[ROLL.scale.type][1].includes((((n-ROLL.scale.root)%12)+12)%12);
function rSnapPitch(n,force){if(!ROLL.scale.on&&!force)return n;for(let d=0;d<12;d++){if(n+d<=127&&rIn(n+d))return n+d;if(n-d>=0&&rIn(n-d))return n-d;}return n;}
function rStep(n,dir){if(!ROLL.scale.on)return clamp(n+dir,0,127);let m=n;do m+=dir;while(m>=0&&m<=127&&!rIn(m));return m<0||m>127?n:m;}
function rGenMode(){const t=RSCALES[ROLL.scale.type][0];return t==='Chromatic'?2:(/Major|Lydian|Mixolydian|Whole/.test(t)&&!/Minor/.test(t))?1:0;}
/* key detection (same integer maths as RollPanel::detectKey in the plugin): every scale except Chromatic and every root is scored by how long the notes sit
   in the scale, plus the Krumhansl-Kessler key profile (major profile for major-like scales, minor profile for the rest) and a small minor-key lean,
   tuned on 167 patterns with a known key (72 percent right; the misses are mostly the relative major or minor); ties keep the earlier scale and the lower root */
const RKKM=[635,223,348,233,438,409,252,519,239,366,229,288],RKKN=[633,268,352,538,260,353,254,475,398,269,334,317],RMAJF=[0,4,5,11,14];
function rDetectKey(notes){if(!notes.length)return null;const dur=new Array(12).fill(0);let tot=0;for(const n of notes){dur[((n.n%12)+12)%12]+=n.d;tot+=n.d;}
  const cen=a=>{const s=a.reduce((x,y)=>x+y,0);return a.map(x=>12*x-s);},PM=cen(RKKM),PN=cen(RKKN);let best=-Infinity,br=0,bt=1;
  for(let t=0;t<RSCALES.length-1;t++){const S=RSCALES[t][1],maj=RMAJF.includes(t),P=maj?PM:PN;for(let r=0;r<12;r++){let sc=maj?0:600*tot;
    for(let pc=0;pc<12;pc++){const rel=(pc-r+12)%12;sc+=(S.includes(rel)?10000:-15000)*dur[pc]+3*P[rel]*dur[pc];}if(sc>best){best=sc;br=r;bt=t;}}}
  return {root:br,type:bt};}
/* move a note from one key and scale to another by scale degree (same maths as RollPanel::mapNote): the root moves the shortest way (-5 to +6),
   degrees map by position when the scales differ in length, notes outside the old scale keep their distance to the degree below (colour notes stay colour notes) */
function rMapNote(n,r0,t0,r1,t1){const S=RSCALES[t0][1],T=RSCALES[t1][1],L=S.length,M=T.length;let sh=((r1-r0)%12+12)%12;if(sh>6)sh-=12;
  if(L===12||M===12)return clamp(n+sh,0,127);const rel=n-r0,oct=Math.floor(rel/12),pc=rel-oct*12;let i=L-1;while(i>0&&S[i]>pc)i--;const off=pc-S[i];
  let j=Math.floor((2*i*M+L)/(2*L)),o=oct;if(j>=M){j-=M;o++;}return clamp(r0+sh+o*12+T[j]+off,0,127);}
function rSetKey(root,type){const r0=ROLL.scale.root,t0=ROLL.scale.type;if(root===r0&&type===t0)return;
  if(ROLL.follow){const mv=a=>{for(const n of a)n.n=rMapNote(n.n,r0,t0,root,type);};rEdit(()=>{mv(ROLL.notes);ROLL.slots.forEach((o,i)=>{if(o&&i!==ROLL.cur&&o.notes)mv(o.notes);});ROLL.scale.root=root;ROLL.scale.type=type;});}
  else{ROLL.scale.root=root;ROLL.scale.type=type;}ROLL.ui();}
function rFindKey(quiet){const k=rDetectKey(ROLL.notes);if(!k){if(!quiet)toast('No notes to read the key from');return;}ROLL.scale.root=k.root;ROLL.scale.type=k.type;ROLL.scale.on=true;if(ROLL.ui)ROLL.ui();const t='key '+RNN[k.root]+' '+RSCALES[k.type][0];if(!quiet)toast('Found '+t);return t;}
function rRowsAll(){const a=[];for(let n=127;n>=0;n--)if(!(ROLL.fold&&ROLL.scale.on)||rIn(n))a.push(n);return a;}
function rollLen(){return ROLL.bars*4*RT;}
function rollBpm(){return ROLL.sync?(S.p.bpm||140):ROLL.bpm;}
const rSel=()=>ROLL.notes.filter(n=>n.s),rTargets=()=>{const s=rSel();return s.length?s:ROLL.notes;};
/* pattern slots A to H and automation lanes (mod wheel, pitch bend, aftertouch, lane A and B: modulation sources) */
const RSLOTN='ABCDEFGH',RLANES=[['vel','Velocity'],['wheel','Mod wheel'],['bend','Pitch bend'],['at','Aftertouch'],['ra','Lane A'],['rb','Lane B']];
for(let i=0;i<8;i++)ROLL.slots.push({bars:2,notes:[],name:'',lanes:{}});
function rSlotSave(){ROLL.slots[ROLL.cur]={bars:ROLL.bars,notes:ROLL.notes,name:ROLL.name,lanes:ROLL.lanes};}
function rSlotLoad(i){rSlotSave();ROLL.cur=i;const o=ROLL.slots[i];ROLL.bars=o.bars;ROLL.notes=o.notes;ROLL.name=o.name;ROLL.lanes=o.lanes||{};ROLL.undo=[];ROLL.redo=[];ROLL.vspan=0;rChanged();rollFitV();}
const rSlotFull=i=>{const o=i===ROLL.cur?{notes:ROLL.notes,lanes:ROLL.lanes}:ROLL.slots[i];return o.notes.length>0||Object.values(o.lanes||{}).some(a=>a&&a.length);};
function rollLaneHas(k){const nm=k?'rb':'ra';rSlotSave();return ROLL.slots.some(o=>o.lanes&&o.lanes[nm]&&o.lanes[nm].length);}
function rLaneAt(pts,t){if(!pts||!pts.length)return null;if(t<=pts[0].t)return pts[0].v;for(let i=1;i<pts.length;i++)if(t<pts[i].t){const a=pts[i-1],b=pts[i];return a.v+(b.v-a.v)*(t-a.t)/(b.t-a.t);}return pts[pts.length-1].v;}
/* which slot and tick a running count k lands on: Chain plays the filled slots in order, each once */
function rSlotAt(k){if(!ROLL.chain){const o=ROLL.cur;const L=(o===ROLL.cur?ROLL.bars:ROLL.slots[o].bars)*96;return [ROLL.cur,(k-(ROLL.kOff||0))%L];}
  rSlotSave();const fl=[];for(let i=0;i<8;i++)if(rSlotFull(i))fl.push(i);if(!fl.length)return [ROLL.cur,0];let tot=0;for(const i of fl)tot+=ROLL.slots[i].bars*96;let r=((k%tot)+tot)%tot;for(const i of fl){const L=ROLL.slots[i].bars*96;if(r<L)return [i,r];r-=L;}return [fl[0],0];}
/* undo: whole roll snapshots (notes and bars) */
const rSnap=()=>JSON.stringify({b:ROLL.bars,n:ROLL.notes,l:ROLL.lanes});
function rPush(){ROLL.undo.push(rSnap());if(ROLL.undo.length>200)ROLL.undo.shift();ROLL.redo=[];}
function rRestore(s){const o=JSON.parse(s);ROLL.bars=o.b;ROLL.notes=o.n;ROLL.lanes=o.l||{};rChanged();}
function rUndo(){if(!ROLL.undo.length){toast('Nothing to undo in the roll');return;}ROLL.redo.push(rSnap());rRestore(ROLL.undo.pop());}
function rRedo(){if(!ROLL.redo.length){toast('Nothing to redo in the roll');return;}ROLL.undo.push(rSnap());rRestore(ROLL.redo.pop());}
function rChanged(){const L=rollLen();ROLL.notes=ROLL.notes.filter(n=>n.t<L&&n.n>=0&&n.n<=127);for(const k in ROLL.lanes)ROLL.lanes[k]=(ROLL.lanes[k]||[]).filter(p=>p.t<L);for(const n of ROLL.notes)n.d=clamp(n.d,1,L-n.t);if(!ROLL.vspan||ROLL.vspan>L)ROLL.vspan=L;ROLL.vx=clamp(ROLL.vx,0,L-ROLL.vspan);if(ROLL.ui)ROLL.ui();}
function rollFitV(){const all=rRowsAll(),rows=ROLL.rows;if(!ROLL.notes.length){ROLL.top=84;return;}let lo=127,hi=0;for(const n of ROLL.notes){lo=Math.min(lo,n.n);hi=Math.max(hi,n.n);}const c=(lo+hi)/2;let i=all.findIndex(p=>p<=c);if(i<0)i=all.length-1;ROLL.top=all[clamp(i-Math.floor(rows/2),0,Math.max(0,all.length-rows))];}
function rollFit(){ROLL.vx=0;ROLL.vspan=rollLen();rollFitV();}
function rollSet(notes,bars,name){rPush();if(!ROLL.chain){if(ROLL.keepPlay&&ROLL.playing){for(const x of ROLL.held)noteOff(x.n);ROLL.held=[];}else rollStop();}ROLL.notes=notes.map(n=>({t:n.t,d:n.d,n:n.n,v:n.v}));ROLL.bars=clamp(bars,1,8);ROLL.name=name||'';ROLL.cursor=0;rChanged();rollFit();}
function rollFromFlat(f,bars,name){const a=[];for(let i=0;i+3<f.length;i+=4)a.push({t:f[i],d:f[i+1],n:f[i+2],v:f[i+3]});rollSet(a,bars,name);}
/* edits: on the selected notes, or on all notes when none is selected */
function rEdit(fn){rPush();fn();rChanged();}
const rBounds=a=>{let lo=1e9,hi=0;for(const n of a){lo=Math.min(lo,n.t);hi=Math.max(hi,n.t+n.d);}return [lo,hi];};
function rCopy(){const s=rSel();if(!s.length){toast('Select notes first (click, Shift click, or drag a box)');return false;}const [a,b]=rBounds(s);const span=Math.max(ROLL.snap,Math.ceil((b-a)/ROLL.snap)*ROLL.snap);ROLL.clip={span,notes:s.map(n=>({t:n.t-a,d:n.d,n:n.n,v:n.v}))};ROLL.cursor=Math.min(rollLen(),a+span);return true;}
function rPaste(){if(!ROLL.clip){toast('Copy some notes first');return;}const at=ROLL.cursor;
  rEdit(()=>{while(at+ROLL.clip.span>ROLL.bars*96&&ROLL.bars<8)ROLL.bars*=2;const L=rollLen();if(at>=L){toast('No room after the end of the roll (8 bars at most): set the paste point in the ruler');return;}for(const n of ROLL.notes)n.s=false;for(const c of ROLL.clip.notes)if(at+c.t<L)ROLL.notes.push({t:at+c.t,d:c.d,n:c.n,v:c.v,s:true});ROLL.cursor=Math.min(L,at+ROLL.clip.span);});if(ROLL.vspan<rollLen())rollFit();}
const RED={
  del:()=>{if(!rSel().length)return;rEdit(()=>{ROLL.notes=ROLL.notes.filter(n=>!n.s);});},
  all:()=>{for(const n of ROLL.notes)n.s=true;},none:()=>{for(const n of ROLL.notes)n.s=false;},
  copy:()=>{rCopy();},cut:()=>{if(rCopy())RED.del();},paste:rPaste,dup:()=>{if(rCopy())rPaste();},
  tr:(d,oct)=>rEdit(()=>{for(const n of rTargets())n.n=oct?clamp(n.n+12*d,0,127):rStep(n.n,d);}),
  nudge:d=>rEdit(()=>{for(const n of rTargets())n.t=clamp(n.t+d,0,rollLen()-n.d);}),
  len:d=>rEdit(()=>{for(const n of rTargets())n.d=clamp(n.d+d,1,rollLen()-n.t);}),
  vel:d=>rEdit(()=>{for(const n of rTargets())n.v=clamp(n.v+d,1,127);}),
  quant:()=>rEdit(()=>{const q=ROLL.snap;for(const n of rTargets())n.t=clamp(Math.round(n.t/q)*q,0,rollLen()-1);}),
  legato:()=>rEdit(()=>{const a=rTargets().slice().sort((x,y)=>x.t-y.t);for(const n of a){const nx=a.find(m=>m.t>n.t);if(nx)n.d=nx.t-n.t;}}),
  rev:()=>rEdit(()=>{const a=rTargets(),[lo,hi]=rBounds(a);for(const n of a)n.t=lo+hi-(n.t+n.d);}),
  stretch:f=>rEdit(()=>{const a=rTargets(),[lo]=rBounds(a);for(const n of a){n.t=lo+Math.round((n.t-lo)*f);n.d=Math.max(1,Math.round(n.d*f));}}),
  human:()=>rEdit(()=>{for(const n of rTargets()){n.t=clamp(n.t+Math.round(Math.random()*4-2),0,rollLen()-1);n.v=clamp(n.v+Math.round(Math.random()*20-10),1,127);}}),
  fit:()=>rEdit(()=>{for(const n of rTargets())n.n=rSnapPitch(n.n,true);}),
  chord:()=>rEdit(()=>{const add=[];for(const n of rTargets()){let m=n.n;for(let k=0;k<2;k++){m=rStep(rStep(m,1),1);if(!ROLL.scale.on)m=n.n+(k?7:3);add.push({t:n.t,d:n.d,n:clamp(m,0,127),v:n.v,s:n.s});}}ROLL.notes.push(...add);})};
const REDMENU=[['Undo','Ctrl+Z',rUndo],['Redo','Ctrl+Shift+Z',rRedo],null,['Cut','Ctrl+X',RED.cut],['Copy','Ctrl+C',RED.copy],['Paste','Ctrl+V',RED.paste],['Duplicate','Ctrl+D',RED.dup],['Delete','Del',RED.del],['Select all','Ctrl+A',RED.all],null,
  ['Quantize','Q',RED.quant],['Legato','L',RED.legato],['Reverse','',RED.rev],['Stretch x2','',()=>RED.stretch(2)],['Stretch x0.5','',()=>RED.stretch(.5)],['Humanize','H',RED.human],['Fit to scale','',RED.fit],['Add chord (3 notes in the scale)','',RED.chord],null,
  ['Copy slot to next empty slot','',()=>{rSlotSave();const j=[...Array(8).keys()].find(i=>i!==ROLL.cur&&!rSlotFull(i));if(j===undefined){toast('All 8 slots are in use');return;}ROLL.slots[j]=JSON.parse(JSON.stringify(ROLL.slots[ROLL.cur]));rSlotLoad(j);toast('Copied to slot '+RSLOTN[j]);}],
  ['Clear this automation lane','',()=>{if(ROLL.lane==='vel'){toast('Pick an automation lane first (Lane menu)');return;}rEdit(()=>{ROLL.lanes[ROLL.lane]=[];});}],null,
  ['Transpose +1','Up',()=>RED.tr(1)],['Transpose -1','Down',()=>RED.tr(-1)],['Octave up','Shift+Up',()=>RED.tr(1,1)],['Octave down','Shift+Down',()=>RED.tr(-1,1)],['Velocity +10','',()=>RED.vel(10)],['Velocity -10','',()=>RED.vel(-10)]];
/* player: a 6 ms timer here, sample-timed in the plugin */
function rollStop(){if(ROLL.timer){clearInterval(ROLL.timer);ROLL.timer=0;}for(const x of ROLL.held)noteOff(x.n);ROLL.held=[];ROLL.playing=false;ROLL.pos=0;ROLL.pend=-1;if(ROLL.lastLv.bend!==undefined)send({t:'bend',v:0});ROLL.lastLv={};if(ROLL.ui)ROLL.ui();}
function rollPlay(){if(ROLL.playing){return;}if(!ROLL.notes.length){toast('The roll is empty. Draw notes, pick a pattern, or press Generate');return;}
  startAudio().then(()=>{ROLL.playing=true;ROLL.acc=0;ROLL.last=-1;ROLL.kOff=0;ROLL.nowT=performance.now();ROLL.timer=setInterval(rollTick,6);if(ROLL.ui)ROLL.ui();});}
function rollTick(){const now=performance.now(),tl=60000/rollBpm()/RT;ROLL.acc+=(now-ROLL.nowT)/tl;ROLL.nowT=now;const L=rollLen();const cur=Math.floor(ROLL.acc);
  for(let k=ROLL.last+1;k<=cur;k++){
    if(!ROLL.chain&&ROLL.pend>=0&&(k-(ROLL.kOff||0))%96===0){const p=ROLL.pend;ROLL.pend=-1;rSlotLoad(p);ROLL.kOff=k;} // a slot picked while playing starts at the next bar
    let [si,t]=rSlotAt(k);if(ROLL.chain&&si!==ROLL.cur)rSlotLoad(si);const Lc=rollLen();if(!ROLL.chain&&k-(ROLL.kOff||0)>=Lc&&!ROLL.loop){rollStop();return;}
    ROLL.held=ROLL.held.filter(x=>{if(x.end<=k){noteOff(x.n);return false;}return true;});
    for(const [nm] of RLANES.slice(1)){const v=rLaneAt(ROLL.lanes[nm],t);if(v===null||v===ROLL.lastLv[nm])continue;ROLL.lastLv[nm]=v;
      if(nm==='wheel')send({t:'wheel',v});else if(nm==='bend')send({t:'bend',v:v*2-1});else if(nm==='at')send({t:'at',v});else send({t:'rlane',k:nm==='ra'?0:1,v});}
    for(const n of ROLL.notes)if(n.t===t){if(ROLL.held.some(x=>x.n===n.n)){noteOff(n.n);ROLL.held=ROLL.held.filter(x=>x.n!==n.n);}noteOn(n.n,n.v/127);ROLL.held.push({n:n.n,end:k+Math.max(1,n.d)});}}
  ROLL.last=cur;ROLL.pos=rSlotAt(cur)[1];}
/* MIDI files */
function rollMidi(){const PPQ=480,k=PPQ/RT,L=rollLen();const vl=v=>{const o=[v&127];while((v>>=7))o.unshift((v&127)|128);return o;};const E=[];
  for(const n of ROLL.notes){const a=Math.round(n.t*k),e=Math.min(L*k,a+Math.max(1,Math.round(n.d*k)));E.push([a,1,n.n,clamp(n.v|0,1,127)]);E.push([Math.max(a+1,e),0,n.n,0]);}
  E.sort((x,y)=>x[0]-y[0]||x[1]-y[1]);const T=[];const meta=(d,t,...b)=>T.push(...vl(d),0xFF,t,...b);const us=Math.round(60000000/rollBpm());
  const nm=Array.from(new TextEncoder().encode('WhiskerWave '+(ROLL.name||'roll'))).slice(0,100);meta(0,3,nm.length,...nm);meta(0,0x58,4,4,2,24,8);meta(0,0x51,3,(us>>16)&255,(us>>8)&255,us&255);
  let t=0;for(const e of E){T.push(...vl(e[0]-t),e[1]?0x90:0x80,e[2],e[3]);t=e[0];}meta(Math.max(0,L*k-t),0x2F,0);
  const hd=[0x4D,0x54,0x68,0x64,0,0,0,6,0,0,0,1,PPQ>>8,PPQ&255],th=[0x4D,0x54,0x72,0x6B,(T.length>>>24)&255,(T.length>>16)&255,(T.length>>8)&255,T.length&255];return new Uint8Array([...hd,...th,...T]);}
function rollParseMidi(u){const be=(i,n)=>{let v=0;for(let k=0;k<n;k++)v=v*256+u[i+k];return v;};if(String.fromCharCode(u[0],u[1],u[2],u[3])!=='MThd')throw 0;const ntr=be(10,2),div=be(12,2);if(div&0x8000)throw 0;let p=8+be(4,4);const ev=[];let bpm=0,name='';
  for(let tr=0;tr<ntr&&p+8<=u.length;tr++){const len=be(p+4,4);let i=p+8;const end=Math.min(u.length,i+len);let t=0,rs=0;const on={};
    const vl=()=>{let v=0,b;do{b=u[i++];v=v*128+(b&127);}while(b&128&&i<end);return v;};
    while(i<end){t+=vl();let s=u[i];if(s===0xFF){const ty=u[i+1];i+=2;const l=vl();if(ty===0x51&&l===3&&!bpm)bpm=60000000/be(i,3);if(ty===3&&!name)name=String.fromCharCode(...u.slice(i,i+l));i+=l;continue;}
      if(s===0xF0||s===0xF7){i++;i+=vl();continue;}if(s&128){rs=s;i++;}else s=rs;const ty=s&0xF0,ch=s&15;
      if(ty===0x90||ty===0x80){const n=u[i],v=u[i+1];i+=2;if(ch===9)continue;const key=ch*128+n;if(ty===0x90&&v>0){on[key]=[t,v];}else if(on[key]){ev.push({t:Math.round(on[key][0]*RT/div),d:Math.max(1,Math.round((t-on[key][0])*RT/div)),n,v:on[key][1]});delete on[key];}}
      else if(ty===0xC0||ty===0xD0)i+=1;else i+=2;}
    p+=8+len;}
  return {ev,bpm,name};}
function rollSetBpm(b){ROLL.bpm=clamp(Math.round(b),40,300);if(ROLL.ui)ROLL.ui();}
function rollImport(file){const fr=new FileReader();fr.onload=()=>{try{const r=rollParseMidi(new Uint8Array(fr.result));if(!r.ev.length){toast('No notes found in that file (drums on channel 10 are skipped)');return;}
    let end=0;for(const e of r.ev)end=Math.max(end,e.t+e.d);const bars=Math.max(1,Math.ceil(end/96));const cut=Math.min(8,bars);rollSet(r.ev.filter(e=>e.t<cut*96),cut,file.name.replace(/\.[^.]+$/,''));
    if(r.bpm)rollSetBpm(r.bpm);const kt=rFindKey(true);toast('Loaded '+r.ev.length+' notes'+(bars>8?' (first 8 bars)':'')+(kt?', '+kt:''));}catch(e){toast('That is not a standard MIDI file');}};fr.readAsArrayBuffer(file);}
function rollExport(){wwSave((ROLL.name||'whiskerwave-roll').replace(/[^A-Za-z0-9#\- ]+/g,' ').trim().slice(0,60)+'.mid',rollMidi());}
function rollGenerate(seed){if(!window.JPGen){toast('The generator is not in this build');return;}if(!seed)seed=1+Math.floor(Math.random()*16777214);ROLL.seed=seed;const g=JPGen.generate({seed,key:ROLL.scale.root,mode:rGenMode(),style:ROLL.style});if(!g||!g.ev){toast('No melody this time, try again');return;}
  rollSet(g.ev.map(e=>({t:Math.round(e[0]*RT),d:Math.max(1,Math.round(e[1]*RT)),n:e[2],v:e[3]})),Math.ceil(g.beats/4),g.name);rollSetBpm(g.bpm);toast(g.name);}
/* the panel */
function rollPanel(){
  const pn=h('div',{class:'pn rollpn','data-native':'1',style:'flex:1;min-height:250px'});const cv=h('canvas',{class:'rollcv',tabindex:'0'});
  const btn=(t,tip,fn,cls)=>h('button',{class:'btn sm'+(cls?' '+cls:''),text:t,'data-tip':tip,onclick:fn});
  const sel=(opts,tip,fn,st)=>{const e=h('select',{class:'sel','data-tip':tip,style:st||''},opts.map((o,i)=>h('option',{value:i,text:o})));e.onchange=()=>{fn(+e.value);if(!window.kbChange)cv.focus();};return e;}; // arrow keys keep the focus on the list, so they keep stepping it
  const play=btn('Play','Plays the notes on the sound (Space). With Sync on, the roll in the plugin also starts and stops with your DAW.',()=>ROLL.playing?rollStop():rollPlay(),'on'),stop=btn('Stop','Stops and goes back to the start.',rollStop),loop=btn('Loop','Repeat the roll. Off: it plays once.',()=>{ROLL.loop=!ROLL.loop;ROLL.ui();});
  const bpm=h('input',{type:'text',class:'txt',style:'width:42px;text-align:center','data-tip':'Tempo of the roll in BPM. Type a number, or use the mouse wheel or the arrow keys on it. Off when Sync is on.'});
  const setB=v=>{rollSetBpm(v);};bpm.onkeydown=e=>{e.stopPropagation();if(e.key==='Enter'){setB(parseFloat(bpm.value)||ROLL.bpm);bpm.blur();}if(e.key==='ArrowUp'||e.key==='ArrowDown'){e.preventDefault();setB(ROLL.bpm+(e.key==='ArrowUp'?1:-1)*(e.shiftKey?10:1));}};bpm.onblur=()=>setB(parseFloat(bpm.value)||ROLL.bpm);
  bpm.addEventListener('wheel',e=>{e.preventDefault();if(!ROLL.sync)setB(ROLL.bpm+(e.deltaY<0?1:-1)*(e.shiftKey?10:1));},{passive:false});
  const sync=btn('Sync','Sync to the host: the roll uses the DAW tempo, and while the DAW plays, the roll plays with it, locked to its bars and beats. Off: its own tempo and its own Play button. In this web page Sync follows the Tempo knob.',()=>{ROLL.sync=!ROLL.sync;ROLL.ui();});
  const bars=h('div',{class:'seg tight','data-tip':'Length of the roll in bars (4/4). Notes after the end are removed (Undo brings them back).'},[1,2,4,8].map(n=>h('b',{text:n,onclick:()=>{if(n===ROLL.bars)return;rEdit(()=>{ROLL.bars=n;});rollFit();}})));
  const snap=sel(RSNAP.map(s=>s[0]),'Grid for drawing, moving and quantizing notes. Hold Alt while dragging to move freely.',i=>{ROLL.snap=RSNAP[i][1];});snap.value=2;
  const tool=h('div',{class:'seg tight','data-tip':'Draw: click an empty spot to add a note. Select: drag a box to select, double click to add a note. B switches. Shift drag always draws a box.'},['Draw','Select'].map((t,i)=>h('b',{text:t,onclick:()=>{ROLL.tool=i;ROLL.ui();cv.focus();}})));
  const undo=btn('Undo','Undo the last change in the roll (Ctrl+Z).',rUndo),redo=btn('Redo','Redo (Ctrl+Shift+Z or Ctrl+Y).',rRedo);
  const edit=h('select',{class:'sel','data-tip':'Edit the selected notes (or all notes when none is selected). The shortcut is shown after each name.'},[h('option',{value:'',text:'Edit...'})].concat(REDMENU.map((m,i)=>m?h('option',{value:i,text:m[0]+(m[1]?'   '+m[1]:'')}):h('option',{disabled:true,text:'----------'}))));
  edit.onchange=()=>{const m=REDMENU[+edit.value];edit.value='';if(m)m[2]();if(!window.kbChange)cv.focus();};
  const quant=btn('Quantize','Moves the selected notes (or all) onto the Snap grid (Q).',RED.quant);
  const file=h('input',{type:'file',accept:'.mid,.midi,audio/midi',hidden:true});file.onchange=()=>{if(file.files[0])rollImport(file.files[0]);file.value='';};
  const slotSeg=h('div',{class:'seg tight','data-tip':'Pattern slots A to H: 8 patterns in one roll. Click one to edit it; while playing it starts at the next bar. Filled slots are bright. Chain plays the filled slots one after the other (a little song).'},[...RSLOTN].map((c,i)=>h('b',{text:c,onclick:()=>{if(i===ROLL.cur)return;if(ROLL.playing&&!ROLL.chain){ROLL.pend=i;ROLL.ui();toast('Slot '+c+' starts at the next bar');}else rSlotLoad(i);cv.focus();}})));
  const keep=btn('Keep playing','Keep playing: new MIDI (a pattern, an import, Generate, Clear) replaces the notes while the roll keeps playing in time. Off: loading new MIDI stops the roll.',()=>{ROLL.keepPlay=!ROLL.keepPlay;ROLL.ui();});
  const chain=btn('Chain','Plays the filled slots A to H one after the other, each once, then starts again.',()=>{ROLL.chain=!ROLL.chain;ROLL.pend=-1;ROLL.ui();});
  const row1=h('div',{class:'row',style:'align-items:center;gap:6px'},[h('h3',{text:'PIANO ROLL',style:'margin:0 6px 0 0'}),play,stop,loop,h('span',{class:'cap',text:'BPM'}),bpm,sync,h('span',{class:'cap',text:'Bars'}),bars,h('span',{class:'cap',text:'Snap'}),snap,tool,undo,redo,edit,quant,h('span',{class:'cap',text:'Slot'}),slotSeg,chain,keep,h('span',{class:'sp'}),
    btn('Import MIDI','Load a .mid file into the roll (drums on channel 10 are skipped, at most 8 bars).',()=>file.click()),btn('Export MIDI','Save the roll as a .mid file for your DAW.',rollExport),btn('Clear','Remove all notes (Undo brings them back).',()=>rollSet([],ROLL.bars,'')),file]);
  const scl=btn('Scale','Scale mode: rows in the key and scale are lit, the root rows are marked, and new or moved notes land on scale notes. Arrow keys step through the scale.',()=>{ROLL.scale.on=!ROLL.scale.on;ROLL.ui();cv.focus();});
  const root=sel(RNN,'Key (root note) of the scale. The generator writes in this key too. With Follow on, the notes move to the new key.',i=>{rSetKey(i,ROLL.scale.type);});
  const stype=sel(RSCALES.map(s=>s[0]),'Scale. The generator writes major for major scales, minor for the others, either for Chromatic. With Follow on, the notes move to the new scale by scale step.',i=>{rSetKey(ROLL.scale.root,i);});stype.value=1;
  const follow=btn('Follow','Follow: when you change the key or the scale, the notes move with it (by scale step, all slots), so you can browse keys and scales and hear the same melody in each. Notes outside the scale stay outside. Undo, or pick the old key, to go back.',()=>{ROLL.follow=!ROLL.follow;ROLL.ui();});
  const fkey=btn('Find key','Reads the notes and sets the key and scale they fit best (also done when you import a MIDI file or load a pattern).',()=>rFindKey(false));
  const fold=btn('Fold','Show only the rows of the scale (needs Scale on).',()=>{ROLL.fold=!ROLL.fold;if(ROLL.fold&&!ROLL.scale.on)ROLL.scale.on=true;rollFitV();ROLL.ui();});
  const zo=btn('-','Zoom out in time (Ctrl + mouse wheel). Shift + wheel or drag the ruler to scroll.',()=>rZoom(1.5)),zi=btn('+','Zoom in in time (Ctrl + mouse wheel).',()=>rZoom(1/1.5)),zf=btn('Fit','Show the whole roll and centre the notes.',()=>{rollFit();});
  const lib=h('select',{class:'sel',style:'max-width:190px','data-tip':'Load a ready made pattern: generic melody grids and the SupurrSaw patterns (chords, riffs, basslines). The roll tempo follows the pattern.',onchange:function(){if(!this.value)return;const [g,i]=this.value.split(',').map(Number);const it=ROLLLIB.groups[g].items[i];rollFromFlat(it[3],it[2],it[0]);rollSetBpm(it[1]);const kt=rFindKey(true);toast('Loaded '+it[0]+' at '+it[1]+' BPM'+(kt?', '+kt:''));this.value='';if(!window.kbChange)cv.focus();}},
    [h('option',{value:'',text:'Pattern library...'})].concat(ROLLLIB.groups.map((g,gi)=>h('optgroup',{label:g.name},g.items.map((it,i)=>h('option',{value:gi+','+i,text:it[0]}))))));
  const status=h('span',{class:'cap',style:'flex:1;min-width:0;text-align:right;text-transform:none;color:var(--acc);overflow:hidden;white-space:nowrap;text-overflow:ellipsis'});
  const style=sel(window.JPGen?JPGen.STYLE_NAMES:['Any'],'Rhythm family of the generated melody.',i=>{ROLL.style=i;});
  const seed=h('input',{type:'text',class:'txt',style:'width:72px','data-tip':'Seed of the last melody. Type a number and press Enter to get that melody again.',value:'1'});seed.onkeydown=e=>{e.stopPropagation();if(e.key==='Enter')rollGenerate(clamp(parseInt(seed.value)||1,1,16777215));};
  const gen=btn('Generate','Writes a new 8 bar uplifting trance melody (the JPurrr-8000 generator) in the key and scale on the left. Same seed, key, scale and style give the same notes.',()=>{rollGenerate(0);seed.value=ROLL.seed;},'on');
  const laneSel=sel(RLANES.map(x=>x[1]),'What the bottom lane shows and edits: note velocity, or an automation lane drawn over time. Mod wheel, pitch bend and aftertouch play into the synth (and out of the plugin with MIDI out); Lane A and B are modulation sources (Roll lane A and B on the Matrix page). Click and drag to draw, right click to delete a point.',i=>{ROLL.lane=RLANES[i][0];});
  const mout=btn('MIDI out','The plugin sends the notes of the roll and of the arp (and the roll mod wheel, pitch bend and aftertouch) out to your DAW, to record them or to play another instrument. Turn on the MIDI output of this track in your DAW. (Only in the plugin, not in this web page.)',()=>{ROLL.midiOut=ROLL.midiOut?0:1;ROLL.ui();});
  const drag=h('span',{class:'btn sm',draggable:'true',text:'Drag MIDI','data-tip':'Drag this onto a track in your DAW (or onto the desktop) to drop the slot shown as a .mid clip.',style:'cursor:grab'});
  drag.addEventListener('dragstart',e=>{const u8=rollMidi();let b='';for(const x of u8)b+=String.fromCharCode(x);const nm=(ROLL.name||'whiskerwave-roll').replace(/[^A-Za-z0-9#\- ]+/g,' ').trim().slice(0,60)+'.mid';
    e.dataTransfer.setData('DownloadURL','audio/midi:'+nm+':data:audio/midi;base64,'+btoa(b));e.dataTransfer.effectAllowed='copy';});
  const row2=h('div',{class:'row',style:'align-items:center;gap:6px'},[h('span',{class:'cap',text:'Key'}),scl,root,stype,follow,fkey,fold,h('span',{class:'cap',text:'Zoom'}),zo,zi,zf,lib,h('span',{class:'cap',text:'Lane'}),laneSel,mout,drag,status,h('span',{class:'cap',text:'Generate'}),style,seed,gen]);
  const wrap=h('div',{style:'flex:1;min-height:0;position:relative'},[cv]);pn.append(row1,row2,wrap);
  const ui=()=>{play.textContent=ROLL.playing?'Pause':'Play';keep.classList.toggle('on',ROLL.keepPlay);loop.classList.toggle('on',ROLL.loop);sync.classList.toggle('on',ROLL.sync);bpm.disabled=ROLL.sync;if(document.activeElement!==bpm)bpm.value=ROLL.sync?Math.round(S.p.bpm||140):ROLL.bpm;bpm.style.opacity=ROLL.sync?.5:1;
    [...bars.children].forEach(b=>b.classList.toggle('on',+b.textContent===ROLL.bars));[...tool.children].forEach((b,i)=>b.classList.toggle('on',i===ROLL.tool));scl.classList.toggle('on',ROLL.scale.on);fold.classList.toggle('on',ROLL.fold);
    root.value=ROLL.scale.root;stype.value=ROLL.scale.type;follow.classList.toggle('on',ROLL.follow);[...slotSeg.children].forEach((b,i)=>{b.classList.toggle('on',i===ROLL.cur);b.classList.toggle('dim',!rSlotFull(i)&&i!==ROLL.cur);b.classList.toggle('pend',i===ROLL.pend);});chain.classList.toggle('on',ROLL.chain);mout.classList.toggle('on',!!ROLL.midiOut);laneSel.value=RLANES.findIndex(x=>x[0]===ROLL.lane);undo.disabled=!ROLL.undo.length;redo.disabled=!ROLL.redo.length;const ns=rSel().length;
    status.textContent=(ROLL.hover>=0?rName(ROLL.hover)+'   ':'')+(ROLL.notes.length?ROLL.notes.length+' notes'+(ns?', '+ns+' selected':''):'')+(ROLL.name?'   '+ROLL.name:'');};ROLL.ui=ui;ui();
  /* geometry: KW keys, RH ruler, VH velocity lane; time view vx..vx+vspan ticks */
  const KW=44,RH=16,VH=40;let W=0,H=0,ctx=cv.getContext('2d'),vis=[];
  const geo=()=>{const gx=KW,gw=W-KW-6,gy=RH,gh=H-RH-VH-4;return {gx,gw,gy,gh,rh:gh/Math.max(1,vis.length),vy:H-VH,vh:VH-4};};
  const tx=(g,t)=>g.gx+(t-ROLL.vx)/ROLL.vspan*g.gw,xt=(g,x)=>ROLL.vx+(x-g.gx)/g.gw*ROLL.vspan;
  const ny=(g,n)=>{const i=vis.indexOf(n);return i<0?null:g.gy+i*g.rh;},rowAt=(g,y)=>vis[clamp(Math.floor((y-g.gy)/g.rh),0,vis.length-1)];
  const layout=()=>{const g0=H-RH-VH-4;ROLL.rows=Math.max(6,Math.floor(g0/ROLL.rowPx));const all=rRowsAll();let i0=all.findIndex(p=>p<=ROLL.top);if(i0<0)i0=all.length-1;i0=clamp(i0,0,Math.max(0,all.length-ROLL.rows));vis=all.slice(i0,i0+ROLL.rows);ROLL.top=vis[0];};
  window.rZoom=(f,at)=>{const L=rollLen(),c=at!==undefined?at:ROLL.vx+ROLL.vspan/2,ns=clamp(ROLL.vspan*f,24,L);ROLL.vx=clamp(c-(c-ROLL.vx)*ns/ROLL.vspan,0,L-ns);ROLL.vspan=ns;};
  const col=n=>getComputedStyle(document.documentElement).getPropertyValue(n).trim();
  const paint=()=>{if(S.page!=='arp')return;const cw=wrap.clientWidth,ch=wrap.clientHeight,rr=wrap.getBoundingClientRect(),dpr=(window.devicePixelRatio||1)*(rr.width/Math.max(1,cw));if(cw<10||ch<10)return;if(cw!==W||ch!==H||cv.width!==Math.round(cw*dpr)){W=cw;H=ch;cv.width=Math.round(W*dpr);cv.height=Math.round(H*dpr);cv.style.width=W+'px';cv.style.height=H+'px';}
    if(!ROLL.vspan)ROLL.vspan=rollLen();layout();ctx.setTransform(dpr,0,0,dpr,0,0);ctx.clearRect(0,0,W,H);const g=geo(),L=rollLen();const acc=col('--acc')||'#02ebba',pur=col('--acc2')||'#a43dff',gold=col('--acc4')||'#ffd400',line=col('--line')||'#2a2d36',dim=col('--dim')||'#a9adb8';
    ctx.fillStyle='#06080a';ctx.fillRect(g.gx,g.gy,g.gw,g.gh);ctx.font='10px "JetBrains Mono",monospace';ctx.textBaseline='middle';const sc=ROLL.scale.on;
    vis.forEach((n,i)=>{const y=g.gy+i*g.rh,pc=((n%12)+12)%12,blk=[1,3,6,8,10].includes(pc),inS=rIn(n),isRoot=pc===ROLL.scale.root;
      ctx.fillStyle=sc?(isRoot?'rgba(164,61,255,.20)':inS?'rgba(255,255,255,.085)':'rgba(0,0,0,.25)'):(blk?'rgba(255,255,255,.035)':'rgba(255,255,255,.075)');ctx.fillRect(g.gx,y,g.gw,g.rh);
      if(pc===0||(ROLL.fold&&sc&&isRoot)){ctx.fillStyle='rgba(255,255,255,.14)';ctx.fillRect(g.gx,y+g.rh-1,g.gw,1);}
      ctx.fillStyle=blk?'#15161a':'#d9dbe2';ctx.fillRect(0,y,KW-2,g.rh-.5);if(sc&&inS){ctx.fillStyle=isRoot?pur:acc;ctx.fillRect(KW-6,y,4,g.rh-.5);}
      if(pc===0||(g.rh>=11&&(ROLL.fold||isRoot&&sc))){ctx.fillStyle=blk?'#d9dbe2':'#15161a';ctx.fillText(rName(n),3,y+g.rh/2);}});
    let st=ROLL.snap;while(st/ROLL.vspan*g.gw<5)st*=2;ctx.lineWidth=1;ctx.save();ctx.beginPath();ctx.rect(g.gx,0,g.gw,H);ctx.clip();
    for(let t=Math.floor(ROLL.vx/st)*st;t<=ROLL.vx+ROLL.vspan;t+=st){const x=Math.round(tx(g,t))+.5;ctx.strokeStyle=t%96===0?'rgba(255,255,255,.35)':t%24===0?'rgba(255,255,255,.16)':'rgba(255,255,255,.05)';ctx.beginPath();ctx.moveTo(x,g.gy);ctx.lineTo(x,g.gy+g.gh);ctx.stroke();}
    ctx.fillStyle='#0b0d10';ctx.fillRect(g.gx,0,g.gw,RH);ctx.fillStyle=dim;for(let b=0;b<ROLL.bars;b++){const x=tx(g,b*96);ctx.fillRect(x,RH-5,1,5);ctx.fillText(String(b+1),x+4,RH/2);}
    for(let q=24;q<L;q+=24)if(q%96){const x=tx(g,q);ctx.fillRect(x,RH-3,1,3);}
    if(ROLL.vspan<L){ctx.fillStyle='rgba(164,61,255,.55)';ctx.fillRect(g.gx+ROLL.vx/L*g.gw,RH-2,ROLL.vspan/L*g.gw,2);}
    {const x=tx(g,ROLL.cursor);ctx.fillStyle=gold;ctx.beginPath();ctx.moveTo(x-4,1);ctx.lineTo(x+4,1);ctx.lineTo(x,7);ctx.fill();}
    ctx.textBaseline='middle';ctx.font='9px "JetBrains Mono",monospace';
    for(const n of ROLL.notes){const y=ny(g,n.n);if(y===null)continue;const x=tx(g,n.t),w=Math.max(3,tx(g,n.t+n.d)-x-1);if(x+w<g.gx||x>g.gx+g.gw)continue;
      ctx.fillStyle=n.s?gold:acc;ctx.globalAlpha=.4+.6*n.v/127;ctx.fillRect(x,y+1,w,g.rh-2);ctx.globalAlpha=1;
      if(n.s){ctx.strokeStyle='#fff';ctx.strokeRect(x+.5,y+1.5,w-1,g.rh-3);}else if(sc&&!rIn(n.n)){ctx.strokeStyle='#ff1383';ctx.strokeRect(x+.5,y+1.5,w-1,g.rh-3);}
      if(g.rh>=11&&w>26){ctx.fillStyle='#06080a';ctx.fillText(rName(n.n),x+3,y+g.rh/2);}}
    if(ROLL.box){const b=ROLL.box;ctx.fillStyle='rgba(255,212,0,.10)';ctx.strokeStyle=gold;const x=Math.min(b.x0,b.x1),y=Math.min(b.y0,b.y1);ctx.fillRect(x,y,Math.abs(b.x1-b.x0),Math.abs(b.y1-b.y0));ctx.strokeRect(x+.5,y+.5,Math.abs(b.x1-b.x0),Math.abs(b.y1-b.y0));}
    ctx.fillStyle='#06080a';ctx.fillRect(g.gx,g.vy,g.gw,g.vh);ctx.strokeStyle=line;ctx.strokeRect(g.gx+.5,g.vy+.5,g.gw-1,g.vh-1);
    if(ROLL.lane==='vel'){for(const n of ROLL.notes){const x=tx(g,n.t),h2=g.vh*n.v/127;if(x<g.gx||x>g.gx+g.gw)continue;ctx.fillStyle=n.s?gold:pur;ctx.fillRect(x,g.vy+g.vh-h2,3,h2);ctx.fillRect(x,g.vy+g.vh-h2,7,2);}}
    else{const pts=ROLL.lanes[ROLL.lane]||[],ly=v=>g.vy+g.vh-v*g.vh;if(ROLL.lane==='bend'){ctx.fillStyle='rgba(255,255,255,.18)';ctx.fillRect(g.gx,ly(.5),g.gw,1);}
      if(pts.length){ctx.strokeStyle=gold;ctx.lineWidth=1.5;ctx.beginPath();ctx.moveTo(g.gx,ly(pts[0].v));for(const p of pts)ctx.lineTo(tx(g,p.t),ly(p.v));ctx.lineTo(g.gx+g.gw,ly(pts[pts.length-1].v));ctx.stroke();ctx.fillStyle=gold;for(const p of pts){const x=tx(g,p.t);if(x>=g.gx-3&&x<=g.gx+g.gw+3)ctx.fillRect(x-2,ly(p.v)-2,4,4);}}
      else{ctx.fillStyle=dim;ctx.font='10px "JetBrains Mono",monospace';ctx.fillText('Draw '+RLANES.find(x=>x[0]===ROLL.lane)[1].toLowerCase()+' here',g.gx+8,g.vy+g.vh/2);}}
    if(ROLL.playing){const x=tx(g,ROLL.pos);if(x>=g.gx&&x<=g.gx+g.gw){ctx.fillStyle='#ff1383';ctx.fillRect(x,g.gy,2,g.gh+VH);}}
    ctx.restore();ctx.fillStyle=dim;ctx.font='10px "JetBrains Mono",monospace';ctx.fillText({vel:'VEL',wheel:'MOD',bend:'BEND',at:'AT',ra:'A',rb:'B'}[ROLL.lane],4,g.vy+g.vh/2);};
  ROLL.redraw=paint;animators.push({draw:paint});
  /* mouse */
  const P=e=>{const r=cv.getBoundingClientRect(),sc=r.width/Math.max(1,cv.clientWidth);return {x:(e.clientX-r.left)/sc,y:(e.clientY-r.top)/sc};};
  const hit=(g,x,y)=>{for(let i=ROLL.notes.length-1;i>=0;i--){const n=ROLL.notes[i],y0=ny(g,n.n);if(y0===null)continue;const nx=tx(g,n.t),w=Math.max(3,tx(g,n.t+n.d)-nx);if(x>=nx&&x<=nx+w&&y>=y0&&y<=y0+g.rh)return i;}return -1;};
  const edge=(g,n,x)=>{const a=tx(g,n.t),b=tx(g,n.t+n.d);return b-a>14&&x<a+5?'left':x>b-6?'size':'move';};
  const aud=n=>{noteOn(n,.8);setTimeout(()=>noteOff(n),140);};
  let dr=null;cv.addEventListener('contextmenu',e=>e.preventDefault());
  const laneAt=(g,x,y,erase)=>{const a=(ROLL.lanes[ROLL.lane]=ROLL.lanes[ROLL.lane]||[]);if(erase){const i=a.findIndex(p=>Math.abs(tx(g,p.t)-x)<6);if(i>=0)a.splice(i,1);return;}
    const t=clamp(Math.round(xt(g,x)/ROLL.snap)*ROLL.snap,0,rollLen()-1),v=clamp(Math.round((1-(y-g.vy)/g.vh)*100)/100,0,1);const i=a.findIndex(p=>p.t===t);if(i>=0)a[i].v=v;else{a.push({t,v});a.sort((p,q)=>p.t-q.t);}};
  const velAt=(g,x,y,base)=>{let b=-1,bd=1e9;ROLL.notes.forEach((n,i)=>{const d=Math.abs(tx(g,n.t)-x);if(d<bd){bd=d;b=i;}});if(b<0||bd>=12)return;const n=ROLL.notes[b],v=clamp(Math.round((1-(y-g.vy)/g.vh)*127),1,127);
    if(n.s&&base&&rSel().length>1){const dv=v-(base.get(n)??n.v);for(const m of rSel())m.v=clamp((base.get(m)??m.v)+dv,1,127);}else n.v=v;};
  cv.addEventListener('pointerdown',e=>{cv.focus();const {x,y}=P(e),g=geo();cv.setPointerCapture(e.pointerId);
    if(x<g.gx&&y>=g.gy&&y<g.gy+g.gh){aud(rowAt(g,y));return;}
    if(y<g.gy&&x>=g.gx){dr={k:'ruler',x0:x,vx0:ROLL.vx,moved:false};return;}
    if(y>=g.vy&&x>=g.gx){rPush();if(ROLL.lane!=='vel'){dr={k:'lane',erase:e.button===2};laneAt(g,x,y,dr.erase);return;}const base=new Map(ROLL.notes.map(n=>[n,n.v]));dr={k:'vel',base};velAt(g,x,y,base);return;}
    if(x<g.gx||y<g.gy||y>g.gy+g.gh)return;const i=hit(g,x,y);
    if(e.button===2){dr={k:'erase',pushed:i>=0};if(i>=0){rPush();const n=ROLL.notes[i];ROLL.notes=n.s?ROLL.notes.filter(m=>!m.s):ROLL.notes.filter(m=>m!==n);rChanged();}return;}
    if(i>=0){const n=ROLL.notes[i];if(e.shiftKey){n.s=!n.s;ROLL.ui();return;}if(!n.s){for(const m of ROLL.notes)m.s=false;n.s=true;}
      rPush();if(e.altKey){const cp=rSel().map(m=>({t:m.t,d:m.d,n:m.n,v:m.v,s:false}));ROLL.notes.push(...cp);}
      const k=edge(g,n,x);dr={k,n,x0:x,y0:y,base:rSel().map(m=>({m,t:m.t,d:m.d,n:m.n})),t0:n.t,d0:n.d,n0:n.n,free:false};if(k==='move')aud(n.n);ROLL.ui();return;}
    if(e.shiftKey||ROLL.tool===1){if(!e.shiftKey)for(const m of ROLL.notes)m.s=false;dr={k:'box',add:e.shiftKey,x0:x,y0:y};ROLL.box={x0:x,y0:y,x1:x,y1:y};return;}
    rAdd(g,x,y);});
  const rAdd=(g,x,y)=>{rPush();const n=rSnapPitch(rowAt(g,y)),t=clamp(Math.floor(xt(g,x)/ROLL.snap)*ROLL.snap,0,rollLen()-1);for(const m of ROLL.notes)m.s=false;
    const nn={t,d:Math.min(ROLL.lastLen,rollLen()-t),n,v:100,s:true};ROLL.notes.push(nn);dr={k:'move',n:nn,x0:x,y0:y,base:[{m:nn,t,d:nn.d,n}],t0:t,d0:nn.d,n0:n};aud(n);rChanged();};
  cv.addEventListener('pointermove',e=>{const {x,y}=P(e),g=geo();
    if(!dr){const i=x>=g.gx&&y>=g.gy&&y<g.gy+g.gh?hit(g,x,y):-1;cv.style.cursor=i>=0?(edge(g,ROLL.notes[i],x)==='move'?'grab':'ew-resize'):y<g.gy?'ew-resize':x<g.gx?'pointer':ROLL.tool?'default':'crosshair';
      const hv=y>=g.gy&&y<g.gy+g.gh?rowAt(g,y):-1;if(hv!==ROLL.hover){ROLL.hover=hv;ROLL.ui();}return;}
    if(dr.k==='ruler'){if(Math.abs(x-dr.x0)>3)dr.moved=true;if(dr.moved)ROLL.vx=clamp(dr.vx0-(x-dr.x0)/g.gw*ROLL.vspan,0,rollLen()-ROLL.vspan);return;}
    if(dr.k==='vel'){velAt(g,x,y,dr.base);return;}if(dr.k==='lane'){laneAt(g,x,y,dr.erase);return;}
    if(dr.k==='erase'){const i=hit(g,x,y);if(i>=0){if(!dr.pushed){rPush();dr.pushed=true;}ROLL.notes.splice(i,1);rChanged();}return;}
    if(dr.k==='box'){ROLL.box.x1=x;ROLL.box.y1=y;return;}
    const L=rollLen(),q=e.altKey?1:ROLL.snap,sn=t=>Math.round(t/q)*q,dt=xt(g,x)-xt(g,dr.x0);
    if(dr.k==='size'){const nd=Math.max(q,sn(dr.d0+dt)),dd=nd-dr.d0;for(const b of dr.base)b.m.d=clamp(b.d+dd,1,L-b.m.t);ROLL.lastLen=dr.n.d;return;}
    if(dr.k==='left'){const nt=clamp(sn(dr.t0+dt),0,dr.t0+dr.d0-1),dt2=nt-dr.t0;for(const b of dr.base){const e2=b.t+b.d;b.m.t=clamp(b.t+dt2,0,e2-1);b.m.d=e2-b.m.t;}ROLL.lastLen=dr.n.d;return;}
    let dtq=sn(dr.t0+dt)-dr.t0;let lo=1e9,hi=-1e9;for(const b of dr.base){lo=Math.min(lo,b.t);hi=Math.max(hi,b.t+b.d);}dtq=clamp(dtq,-lo,L-hi);
    const tgt=rSnapPitch(clamp(rowAt(g,y),0,127)),dn=clamp(tgt-dr.n0,-127,127);let nlo=127,nhi=0;for(const b of dr.base){nlo=Math.min(nlo,b.n);nhi=Math.max(nhi,b.n);}const dnq=clamp(dn,-nlo,127-nhi);
    const was=dr.n.n;for(const b of dr.base){b.m.t=b.t+dtq;b.m.n=b.n+dnq;}if(dr.n.n!==was)aud(dr.n.n);});
  cv.addEventListener('pointerup',e=>{if(!dr)return;const g=geo();
    if(dr.k==='ruler'&&!dr.moved){ROLL.cursor=clamp(Math.round(xt(g,dr.x0)/ROLL.snap)*ROLL.snap,0,rollLen());}
    if(dr.k==='box'){const b=ROLL.box,x0=Math.min(b.x0,b.x1),x1=Math.max(b.x0,b.x1),y0=Math.min(b.y0,b.y1),y1=Math.max(b.y0,b.y1);
      if(x1-x0<3&&y1-y0<3){if(!dr.add){ROLL.cursor=clamp(Math.floor(xt(g,x0)/ROLL.snap)*ROLL.snap,0,rollLen());}}
      else for(const n of ROLL.notes){const yy=ny(g,n.n);if(yy===null)continue;const a=tx(g,n.t),c=tx(g,n.t+n.d);if(c>=x0&&a<=x1&&yy+g.rh>=y0&&yy<=y1)n.s=true;}ROLL.box=null;}
    if((dr.k==='move'||dr.k==='size'||dr.k==='left')&&dr.base.length===1)ROLL.lastLen=dr.n.d;
    dr=null;rChanged();});
  cv.addEventListener('pointerleave',()=>{if(ROLL.hover>=0){ROLL.hover=-1;ROLL.ui();}});
  cv.addEventListener('dblclick',e=>{const {x,y}=P(e),g=geo();if(x<g.gx||y<g.gy||y>g.gy+g.gh)return;const i=hit(g,x,y);if(i>=0){rPush();ROLL.notes.splice(i,1);rChanged();}else if(ROLL.tool===1){rAdd(g,x,y);dr=null;}});
  cv.addEventListener('wheel',e=>{e.preventDefault();const {x}=P(e),g=geo();
    if(e.ctrlKey||e.metaKey){rZoom(e.deltaY>0?1.25:0.8,xt(g,x));return;}
    if(e.shiftKey||Math.abs(e.deltaX)>Math.abs(e.deltaY)){const d=(e.shiftKey?e.deltaY:e.deltaX)>0?1:-1;ROLL.vx=clamp(ROLL.vx+d*ROLL.vspan/8,0,rollLen()-ROLL.vspan);return;}
    if(e.altKey){ROLL.rowPx=clamp(ROLL.rowPx+(e.deltaY>0?-1:1),7,24);return;}
    const all=rRowsAll();let i=all.indexOf(ROLL.top);ROLL.top=all[clamp(i+(e.deltaY>0?2:-2),0,Math.max(0,all.length-ROLL.rows))];},{passive:false});
  /* keys: only while the roll has the focus (click it) */
  cv.addEventListener('keydown',e=>{const c=e.ctrlKey||e.metaKey,k=e.key.toLowerCase();let done=true;
    if(c&&k==='z')(e.shiftKey?rRedo:rUndo)();else if(c&&k==='y')rRedo();else if(c&&k==='a'){RED.all();}else if(c&&k==='c')RED.copy();else if(c&&k==='x')RED.cut();else if(c&&k==='v')RED.paste();else if(c&&k==='d')RED.dup();
    else if(e.key==='Delete'||e.key==='Backspace')RED.del();else if(e.key==='Escape')RED.none();
    else if(e.key==='ArrowUp'||e.key==='ArrowDown'){const d=e.key==='ArrowUp'?1:-1;if(c)RED.vel(d*10);else RED.tr(d,e.shiftKey);}
    else if(e.key==='ArrowLeft'||e.key==='ArrowRight'){const d=(e.key==='ArrowRight'?1:-1)*ROLL.snap;if(e.shiftKey)RED.len(d);else RED.nudge(d);}
    else if(!c&&k==='q')RED.quant();else if(!c&&k==='l')RED.legato();else if(!c&&k==='h')RED.human();else if(!c&&k==='b'){ROLL.tool=1-ROLL.tool;}else if(e.key===' '){ROLL.playing?rollStop():rollPlay();}else done=false;
    if(done){e.preventDefault();e.stopPropagation();ROLL.ui();}});
  cv.dataset.tip='Draw: click to add a note (length = the last one you set). Drag a note to move it (Alt: no grid, Alt at the start: copy), drag its edges to change start or length. Shift click or Shift drag a box to select. Right click or right drag deletes. Ruler: click to set the paste point, drag to scroll. Wheel: pitch; Ctrl wheel: zoom; Shift wheel: scroll; Alt wheel: row height. Keys: Ctrl+Z, Ctrl+C, X, V, D, A, Delete, arrows (Shift: octave or length), Q, L, H, B, Space.';
  ROLL.pnEl=pn;return pn;}
