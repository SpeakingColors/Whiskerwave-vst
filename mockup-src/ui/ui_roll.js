/* ===== ARP piano roll: draw notes, play them on the sound, loop, import and export MIDI, pick a pattern or generate one =====
   Same rules in the plugin (src/EditorRoll.inc and the processor): 24 ticks per beat, 4/4, 1 to 8 bars, the tempo is the Tempo knob of the ARP page. */
const ROLL={bars:2,notes:[],loop:true,snap:6,playing:false,pos:0,top:84,rows:26,name:'',seed:1,key:0,mode:0,style:0,sel:-1,libSel:'',held:[],acc:0,last:0,timer:0,draw:null};
const RT=24,RSNAP=[['1/4',24],['1/8',12],['1/16',6],['1/32',3],['1/16 triplet',4],['1/8 triplet',8]];
function rollLen(){return ROLL.bars*4*RT;}
function rollBpm(){return S.p.bpm||140;}
function rollFit(){if(!ROLL.notes.length){ROLL.top=84;return;}let lo=127,hi=0;for(const n of ROLL.notes){lo=Math.min(lo,n.n);hi=Math.max(hi,n.n);}ROLL.top=clamp(Math.round((lo+hi)/2)+Math.floor(ROLL.rows/2),ROLL.rows,127);}
function rollSet(notes,bars,name){rollStop();ROLL.notes=notes;ROLL.bars=clamp(bars,1,8);ROLL.name=name||'';ROLL.sel=-1;rollFit();if(ROLL.ui)ROLL.ui();if(ROLL.redraw)ROLL.redraw();}
function rollFromFlat(f,bars,name){const a=[];for(let i=0;i+3<f.length;i+=4)a.push({t:f[i],d:f[i+1],n:f[i+2],v:f[i+3]});rollSet(a,bars,name);}
function rollStop(){if(ROLL.timer){clearInterval(ROLL.timer);ROLL.timer=0;}for(const x of ROLL.held)noteOff(x.n);ROLL.held=[];ROLL.playing=false;ROLL.pos=0;if(ROLL.ui)ROLL.ui();}
function rollPlay(){if(ROLL.playing){return;}if(!ROLL.notes.length){toast('The roll is empty. Draw notes, pick a pattern, or press Generate');return;}
  startAudio().then(()=>{ROLL.playing=true;ROLL.acc=0;ROLL.last=-1;ROLL.nowT=performance.now();ROLL.timer=setInterval(rollTick,6);if(ROLL.ui)ROLL.ui();});}
function rollTick(){const now=performance.now(),tl=60000/rollBpm()/RT;ROLL.acc+=(now-ROLL.nowT)/tl;ROLL.nowT=now;const L=rollLen();const cur=Math.floor(ROLL.acc);
  for(let k=ROLL.last+1;k<=cur;k++){if(k>=L&&!ROLL.loop){rollStop();return;}const t=k%L;
    ROLL.held=ROLL.held.filter(x=>{if(x.end<=k){noteOff(x.n);return false;}return true;});
    for(const n of ROLL.notes)if(n.t===t){if(ROLL.held.some(x=>x.n===n.n)){noteOff(n.n);ROLL.held=ROLL.held.filter(x=>x.n!==n.n);}noteOn(n.n,n.v/127);ROLL.held.push({n:n.n,end:k+Math.max(1,n.d)});}}
  ROLL.last=cur;ROLL.pos=cur%L;}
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
function rollImport(file){const fr=new FileReader();fr.onload=()=>{try{const r=rollParseMidi(new Uint8Array(fr.result));if(!r.ev.length){toast('No notes found in that file (drums on channel 10 are skipped)');return;}
    let end=0;for(const e of r.ev)end=Math.max(end,e.t+e.d);const bars=Math.max(1,Math.ceil(end/96));const cut=Math.min(8,bars);rollSet(r.ev.filter(e=>e.t<cut*96),cut,file.name.replace(/\.[^.]+$/,''));
    if(r.bpm&&PR.bpm)setV('bpm',clamp(Math.round(r.bpm),PR.bpm.min||40,PR.bpm.max||300));toast('Loaded '+r.ev.length+' notes'+(bars>8?' (first 8 bars)':''));}catch(e){toast('That is not a standard MIDI file');}};fr.readAsArrayBuffer(file);}
function rollExport(){const b=new Blob([rollMidi()],{type:'audio/midi'});const a=document.createElement('a');a.href=URL.createObjectURL(b);a.download=(ROLL.name||'whiskerwave-roll').replace(/[^A-Za-z0-9#\- ]+/g,' ').trim().slice(0,60)+'.mid';document.body.appendChild(a);a.click();setTimeout(()=>{URL.revokeObjectURL(a.href);a.remove();},500);}
function rollGenerate(seed){if(!window.JPGen){toast('The generator is not in this build');return;}if(!seed)seed=1+Math.floor(Math.random()*16777214);ROLL.seed=seed;const g=JPGen.generate({seed,key:ROLL.key,mode:ROLL.mode,style:ROLL.style});if(!g||!g.ev){toast('No melody this time, try again');return;}
  rollSet(g.ev.map(e=>({t:Math.round(e[0]*RT),d:Math.max(1,Math.round(e[1]*RT)),n:e[2],v:e[3]})),Math.ceil(g.beats/4),g.name);if(PR.bpm)setV('bpm',clamp(g.bpm,PR.bpm.min||40,PR.bpm.max||300));toast(g.name);}
function rollPanel(){
  const pn=h('div',{class:'pn rollpn','data-native':'1',style:'flex:1;min-height:250px'});const cv=h('canvas',{class:'rollcv'});
  const btn=(t,tip,fn,cls)=>h('button',{class:'btn sm'+(cls?' '+cls:''),text:t,'data-tip':tip,onclick:fn});
  const play=btn('Play','Plays the notes on the sound. The speed is the Tempo knob above.',()=>ROLL.playing?rollStop():rollPlay(),'on'),stop=btn('Stop','Stops and goes back to the start.',rollStop),loop=btn('Loop','Repeat the roll. Off: it plays once.',()=>{ROLL.loop=!ROLL.loop;ROLL.ui();});
  const bars=h('div',{class:'seg tight','data-tip':'Length of the roll in bars (4/4).'},[1,2,4,8].map(n=>h('b',{text:n,onclick:()=>{ROLL.bars=n;ROLL.notes=ROLL.notes.filter(x=>x.t<n*96);ROLL.ui();}})));
  const snap=h('select',{class:'sel','data-tip':'Grid for drawing and moving notes.',onchange:function(){ROLL.snap=+this.value;}},RSNAP.map(s=>h('option',{value:s[1],text:s[0],selected:s[1]===ROLL.snap})));
  const lib=h('select',{class:'sel',style:'max-width:210px','data-tip':'Load a ready made pattern: generic melody grids and the SupurrSaw patterns (chords, riffs, basslines). The tempo follows the pattern.',onchange:function(){if(!this.value)return;const [g,i]=this.value.split(',').map(Number);const it=ROLLLIB.groups[g].items[i];rollFromFlat(it[3],it[2],it[0]);if(PR.bpm)setV('bpm',clamp(it[1],PR.bpm.min||40,PR.bpm.max||300));toast('Loaded '+it[0]+' at '+it[1]+' BPM');this.value='';}},
    [h('option',{value:'',text:'Pattern library...'})].concat(ROLLLIB.groups.map((g,gi)=>h('optgroup',{label:g.name},g.items.map((it,i)=>h('option',{value:gi+','+i,text:it[0]}))))));
  const NN=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'];
  const key=h('select',{class:'sel','data-tip':'Key of the generated melody.',onchange:function(){ROLL.key=+this.value;}},NN.map((n,i)=>h('option',{value:i,text:n})));
  const mode=h('select',{class:'sel','data-tip':'Minor, major, or either.',onchange:function(){ROLL.mode=+this.value;}},['Minor','Major','Either'].map((n,i)=>h('option',{value:i,text:n})));
  const style=h('select',{class:'sel','data-tip':'Rhythm family of the generated melody.',onchange:function(){ROLL.style=+this.value;}},(window.JPGen?JPGen.STYLE_NAMES:['Any']).map((n,i)=>h('option',{value:i,text:n})));
  const seed=h('input',{type:'text',class:'txt',style:'width:78px','data-tip':'Seed of the last melody. Type a number and press Enter to get that melody again.',value:'1'});seed.onkeydown=e=>{e.stopPropagation();if(e.key==='Enter')rollGenerate(clamp(parseInt(seed.value)||1,1,16777215));};
  const gen=btn('Generate','Writes a new 8 bar uplifting trance melody (the JPurrr-8000 generator). Same seed, key, mode and style give the same notes.',()=>{rollGenerate(0);seed.value=ROLL.seed;},'on');
  const file=h('input',{type:'file',accept:'.mid,.midi,audio/midi',hidden:true});file.onchange=()=>{if(file.files[0])rollImport(file.files[0]);file.value='';};
  const bar=h('div',{class:'row w',style:'align-items:center;gap:6px'},[h('h3',{text:'PIANO ROLL',style:'margin:0 6px 0 0'}),play,stop,loop,h('span',{class:'cap',text:'Bars'}),bars,h('span',{class:'cap',text:'Snap'}),snap,lib,h('span',{class:'sp'}),h('span',{class:'cap',text:'Generate'}),key,mode,style,seed,gen,
    btn('Import MIDI','Load a .mid file into the roll (drums on channel 10 are skipped, at most 8 bars).',()=>file.click()),btn('Export MIDI','Save the roll as a .mid file for your DAW.',rollExport),btn('Clear','Remove all notes.',()=>{rollSet([],ROLL.bars,'');}),file]);
  const wrap=h('div',{style:'flex:1;min-height:0;position:relative'},[cv]);pn.append(bar,wrap);
  const sync=()=>{play.textContent=ROLL.playing?'Pause':'Play';loop.classList.toggle('on',ROLL.loop);[...bars.children].forEach(b=>b.classList.toggle('on',+b.textContent===ROLL.bars));};ROLL.ui=sync;sync();
  /* drawing */
  const KW=40,RH=14,VH=38;let W=0,H=0,ctx=cv.getContext('2d');
  const geo=()=>{const gx=KW,gw=W-KW-6,gy=RH,gh=H-RH-VH-4;return {gx,gw,gy,gh,rh:gh/ROLL.rows,vy:H-VH,vh:VH-4};};
  const tx=(g,t)=>g.gx+t/rollLen()*g.gw,xt=(g,x)=>(x-g.gx)/g.gw*rollLen(),ny=(g,n)=>g.gy+(ROLL.top-n)*g.rh;
  const col=n=>getComputedStyle(document.documentElement).getPropertyValue(n).trim();
  const paint=()=>{if(S.page!=='arp')return;const cw=wrap.clientWidth,ch=wrap.clientHeight,rr=wrap.getBoundingClientRect(),dpr=(window.devicePixelRatio||1)*(rr.width/Math.max(1,cw));if(cw<10||ch<10)return;if(cw!==W||ch!==H||cv.width!==Math.round(cw*dpr)){W=cw;H=ch;cv.width=Math.round(W*dpr);cv.height=Math.round(H*dpr);cv.style.width=W+'px';cv.style.height=H+'px';}
    ctx.setTransform(dpr,0,0,dpr,0,0);ctx.clearRect(0,0,W,H);const g=geo();const acc=col('--acc')||'#02ebba',pur=col('--acc2')||'#a43dff',gold=col('--acc4')||'#ffd400',line=col('--line')||'#2a2d36',dim=col('--dim')||'#a9adb8';
    ctx.fillStyle='#06080a';ctx.fillRect(g.gx,g.gy,g.gw,g.gh);ctx.font='10px "JetBrains Mono",monospace';ctx.textBaseline='middle';
    for(let n=ROLL.top;n>ROLL.top-ROLL.rows;n--){const y=ny(g,n),pc=((n%12)+12)%12,blk=[1,3,6,8,10].includes(pc);ctx.fillStyle=blk?'rgba(255,255,255,.035)':'rgba(255,255,255,.075)';ctx.fillRect(g.gx,y,g.gw,g.rh);ctx.fillStyle=pc===0?'rgba(255,255,255,.14)':'transparent';if(pc===0)ctx.fillRect(g.gx,y+g.rh-1,g.gw,1);
      ctx.fillStyle=blk?'#15161a':'#d9dbe2';ctx.fillRect(0,y,KW-2,g.rh-.5);if(pc===0){ctx.fillStyle='#15161a';ctx.fillText('C'+(Math.floor(n/12)-1),4,y+g.rh/2);}}
    const L=rollLen(),sub=ROLL.snap>0?ROLL.snap:6;ctx.lineWidth=1;for(let t=0;t<=L;t+=Math.max(3,sub)){const x=Math.round(tx(g,t))+.5;ctx.strokeStyle=t%96===0?'rgba(255,255,255,.35)':t%24===0?'rgba(255,255,255,.16)':'rgba(255,255,255,.05)';ctx.beginPath();ctx.moveTo(x,g.gy);ctx.lineTo(x,g.gy+g.gh);ctx.stroke();}
    ctx.fillStyle=dim;for(let b=0;b<ROLL.bars;b++)ctx.fillText(String(b+1),tx(g,b*96)+4,RH/2);
    ROLL.notes.forEach((n,i)=>{if(n.n>ROLL.top||n.n<=ROLL.top-ROLL.rows)return;const x=tx(g,n.t),w=Math.max(3,tx(g,n.t+n.d)-x-1),y=ny(g,n.n);ctx.fillStyle=i===ROLL.sel?gold:acc;ctx.globalAlpha=.35+.65*n.v/127;ctx.fillRect(x,y+1,w,g.rh-2);ctx.globalAlpha=1;});
    ctx.fillStyle='#06080a';ctx.fillRect(g.gx,g.vy,g.gw,g.vh);ctx.strokeStyle=line;ctx.strokeRect(g.gx+.5,g.vy+.5,g.gw-1,g.vh-1);ctx.fillStyle=dim;ctx.fillText('VEL',4,g.vy+g.vh/2);
    ROLL.notes.forEach((n,i)=>{const x=tx(g,n.t),h2=g.vh*n.v/127;ctx.fillStyle=i===ROLL.sel?gold:pur;ctx.fillRect(x,g.vy+g.vh-h2,3,h2);});
    if(ROLL.playing){const x=tx(g,ROLL.pos);ctx.fillStyle='#ff1383';ctx.fillRect(x,g.gy,2,g.gh+VH);}};
  ROLL.redraw=paint;animators.push({draw:paint});
  /* editing */
  const hit=(g,x,y)=>{for(let i=ROLL.notes.length-1;i>=0;i--){const n=ROLL.notes[i],nx=tx(g,n.t),w=Math.max(3,tx(g,n.t+n.d)-nx),ny0=ny(g,n.n);if(x>=nx&&x<=nx+w&&y>=ny0&&y<=ny0+g.rh)return i;}return -1;};
  const sn=t=>Math.round(t/ROLL.snap)*ROLL.snap;let dr=null;const aud=n=>{noteOn(n,.8);setTimeout(()=>noteOff(n),140);};
  cv.addEventListener('contextmenu',e=>e.preventDefault());
  cv.addEventListener('pointerdown',e=>{const r=cv.getBoundingClientRect(),sc=r.width/Math.max(1,cv.clientWidth),x=(e.clientX-r.left)/sc,y=(e.clientY-r.top)/sc,g=geo();cv.setPointerCapture(e.pointerId);
    if(y>=g.vy&&x>=g.gx){let b=-1,bd=1e9;ROLL.notes.forEach((n,i)=>{const d=Math.abs(tx(g,n.t)-x);if(d<bd){bd=d;b=i;}});if(b>=0&&bd<12){ROLL.sel=b;ROLL.notes[b].v=clamp(Math.round((1-(y-g.vy)/g.vh)*127),1,127);dr={k:'vel',g};}return;}
    if(x<g.gx||y<g.gy||y>g.gy+g.gh)return;const i=hit(g,x,y);
    if(e.button===2){if(i>=0){ROLL.notes.splice(i,1);ROLL.sel=-1;}return;}
    if(i>=0){const n=ROLL.notes[i],nx=tx(g,n.t+n.d);ROLL.sel=i;dr={k:x>nx-6?'size':'move',i,x0:x,y0:y,t0:n.t,d0:n.d,n0:n.n};if(dr.k==='move')aud(n.n);return;}
    const n=ROLL.top-Math.floor((y-g.gy)/g.rh),t=clamp(Math.floor(xt(g,x)/ROLL.snap)*ROLL.snap,0,rollLen()-1);ROLL.notes.push({t,d:ROLL.snap,n,v:100});ROLL.sel=ROLL.notes.length-1;dr={k:'move',i:ROLL.sel,x0:x,y0:y,t0:t,d0:ROLL.snap,n0:n};aud(n);});
  cv.addEventListener('pointermove',e=>{if(!dr)return;const r=cv.getBoundingClientRect(),sc=r.width/Math.max(1,cv.clientWidth),x=(e.clientX-r.left)/sc,y=(e.clientY-r.top)/sc,g=dr.g||geo();
    if(dr.k==='vel'){let b=-1,bd=1e9;ROLL.notes.forEach((n,i)=>{const d=Math.abs(tx(g,n.t)-x);if(d<bd){bd=d;b=i;}});if(b>=0&&bd<12){ROLL.sel=b;ROLL.notes[b].v=clamp(Math.round((1-(y-g.vy)/g.vh)*127),1,127);}return;}
    const n=ROLL.notes[dr.i];if(!n)return;const dt=xt(g,x)-xt(g,dr.x0);
    if(dr.k==='size')n.d=clamp(sn(dr.d0+dt),ROLL.snap,rollLen()-n.t);else{n.t=clamp(sn(dr.t0+dt),0,rollLen()-n.d);const nn=clamp(dr.n0-Math.round((y-dr.y0)/g.rh),0,127);if(nn!==n.n){n.n=nn;aud(nn);}}});
  cv.addEventListener('pointerup',()=>{dr=null;});
  cv.addEventListener('dblclick',e=>{const r=cv.getBoundingClientRect(),sc=r.width/Math.max(1,cv.clientWidth),g=geo(),i=hit(g,(e.clientX-r.left)/sc,(e.clientY-r.top)/sc);if(i>=0){ROLL.notes.splice(i,1);ROLL.sel=-1;}});
  cv.addEventListener('wheel',e=>{e.preventDefault();ROLL.top=clamp(ROLL.top+(e.deltaY>0?-2:2),ROLL.rows-1,127);},{passive:false});
  cv.dataset.tip='Click an empty spot to add a note, drag a note to move it, drag its right edge to change the length, right click or double click to delete. Drag in the VEL strip for velocity. Mouse wheel scrolls the pitch.';
  ROLL.pnEl=pn;return pn;}
