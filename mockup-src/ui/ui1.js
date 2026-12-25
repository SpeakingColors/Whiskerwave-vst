/* ===== WhiskerWave UI core ===== */
'use strict';
/* Text size (Settings): small text grows by n + (16 - n) * k; the same rule for page text (variables in build.py) and for canvas text */
const TSK={s:0,l:.5,x:.66};let TSZ='l';try{const v=localStorage.getItem('ww_text');if(v&&v in TSK)TSZ=v;}catch(e){}
const applyText=()=>{document.documentElement.className=document.documentElement.className.replace(/\bts-\w\b/g,'')+' ts-'+TSZ;};applyText();
const fsPx=n=>n<16?n+(16-n)*TSK[TSZ]:n;
{const P=CanvasRenderingContext2D.prototype,d=Object.getOwnPropertyDescriptor(P,'font');Object.defineProperty(P,'font',{configurable:true,get(){return d.get.call(this);},set(v){d.set.call(this,String(v).replace(/([\d.]+)px\s+"?JetBrains Mono"?/,"$1px 'Barlow Condensed','Arial Narrow'").replace(/([\d.]+)px/,(m,n)=>fsPx(+n)+'px'));}});}
const D={};WWMAKE(D);
const PR=D.PR,LISTS=D.LISTS,FXDEF=D.FXDEF,SRCNAME=D.SRCNAME;
const $=(s,r)=>(r||document).querySelector(s),$$=(s,r)=>Array.from((r||document).querySelectorAll(s));
function h(tag,attrs,kids){const e=document.createElement(tag);if(attrs)for(const k in attrs){const v=attrs[k];if(k==='class')e.className=v;else if(k==='style')e.style.cssText=v;else if(k==='text')e.textContent=v;else if(k==='html')e.innerHTML=v;else if(k.slice(0,2)==='on')e.addEventListener(k.slice(2),v);else if(v!==false&&v!==null&&v!==undefined)e.setAttribute(k,v===true?'':v);}
  if(kids)for(const c of [].concat(kids)){if(c==null)continue;e.appendChild(typeof c==='string'?document.createTextNode(c):c);}return e;}
const clamp=(x,a,b)=>x<a?a:x>b?b:x;
const store={get(k){try{return localStorage.getItem(k);}catch(e){return null;}},set(k,v){try{localStorage.setItem(k,v);}catch(e){}}};
const mem={}; // fallback when storage is blocked
/* ---------- state ---------- */
const S={p:{},slots:[],chains:D.defaultChains(),tabs:{a:'Sine to Saw',b:'Sine to Saw',c:'Sine to Saw',d:'Sine to Saw',e:'Sine to Saw',f:'Sine to Saw'},say:{a:'hello world',b:'hello world',c:'hello world',d:'hello world',e:'hello world',f:'hello world'},user:{},frames:{},seq:{len:16,on:[],vel:[],semi:[],rat:[]},draw:{0:[],1:[],2:[],3:[],4:[],5:[],6:[],7:[],8:[],9:[],10:[],11:[],12:[],13:[],14:[],15:[]},mnames:['Macro 1','Macro 2','Macro 3','Macro 4','Macro 5','Macro 6','Macro 7','Macro 8'],custom:[],page:'sound',theme:'b',tips:true,sel:{bus:'mst',node:null},idx:{},knobs:new Set(),binds:{},muted:{},solo:{},V:null,name:'Init',pid:null,hist:[]};
for(const k in PR)S.p[k]=PR[k].d;
S.seq=D.seqNew?D.seqNew():S.seq;
for(let i=0;i<32;i++){for(const j of [0,1,2,4,5,6,7])S.draw[j].push(Math.exp(-i/8));S.draw[3].push(i/31);}
for(let j=0;j<20;j++){const a=[];for(let i=0;i<32;i++)a.push(Math.sin(i/32*Math.PI*2));S.custom.push(a);} // 0-3 LFO 1-4, 4+n custom shape of modulator slot n (slots 2 to 16 use 5 to 19)
function reindex(){S.idx={};const w=l=>{for(const n of l){S.idx[n.id]=n;if(n.bands)for(const b of n.bands)w(b);}};for(const k in S.chains)w(S.chains[k]);}
reindex();
/* ---------- specs ---------- */
function parseKey(key){if(key.slice(0,3)==='fx:'){const q=key.split(':');return {id:q[1],pk:q[2]};}return null;}
function specOf(key){const f=parseKey(key);if(f){const n=S.idx[f.id];return n?FXDEF[n.type].ps[f.pk]:null;}return PR[key];}
function getV(key){const f=parseKey(key);if(f){const n=S.idx[f.id];if(!n)return 0;const s=specOf(key);return n.p[f.pk]!==undefined?n.p[f.pk]:(s?s.d:0);}return S.p[key];}
function listOf(sp){return Array.isArray(sp.list)?sp.list:LISTS[sp.list];}
function toN(sp,v){if(sp.k==='exp')return Math.log(Math.max(v,sp.min)/sp.min)/Math.log(sp.max/sp.min);return (v-sp.min)/((sp.max-sp.min)||1);}
function fromN(sp,n){n=clamp(n,0,1);if(sp.k==='exp')return sp.min*Math.pow(sp.max/sp.min,n);const v=sp.min+n*(sp.max-sp.min);return (sp.k==='int'||sp.k==='list')?Math.round(v):v;}
function fmt(sp,v){if(sp.k==='list'){const l=listOf(sp);return l[clamp(Math.round(v),0,l.length-1)];}
  let u=sp.u||'',a=Math.abs(v);if(u===' Hz'&&a>=1000){return (v/1000).toFixed(a>=10000?1:2)+' kHz';}if(u===' ms'&&a>=1000){return (v/1000).toFixed(2)+' s';}
  if(sp.k==='int')return Math.round(v)+u;if(sp.max-sp.min<=2&&u===''){return Math.round(v*100)+'%';}return (a>=100?v.toFixed(0):a>=10?v.toFixed(1):v.toFixed(2))+u;}
function slotsFor(key){return S.slots.filter(x=>x.d===key);}
function modulatable(key){const f=parseKey(key);if(f){const sp=specOf(key);return !!sp&&sp.k!=='list';}const sp=PR[key];return !!sp&&sp.k!=='list'&&!/^(bpm|poly|vmode|lim|bus\.[a-z0-9]+\.dest)$/.test(key);}
function nameOf(key){const f=parseKey(key);if(f){const n=S.idx[f.id];return n?FXDEF[n.type].name+' '+specOf(key).l:key;}return PR[key]?PR[key].l+' ('+key.split('.')[0]+')':key;}
/* ---------- binding ---------- */
function bind(key,fn){(S.binds[key]=S.binds[key]||[]).push(fn);}
function refresh(key){const l=S.binds[key];if(!l)return;for(let i=l.length-1;i>=0;i--){if(l[i]()===false)l.splice(i,1);}}
function refreshAll(){updHandles();for(const k in S.binds)refresh(k);for(const k of S.knobs)if(k.isConnected)k.draw();else S.knobs.delete(k);}
let chainsDirty=false;function markChains(){chainsDirty=true;}
function setV(key,v,quiet){const f=parseKey(key),sp=specOf(key);if(!sp)return;v=clamp(v,sp.min,sp.max);if(sp.k==='int'||sp.k==='list')v=Math.round(v);
  if(!quiet&&/^[a-f]\.eng$/.test(key)&&v===4&&S.p[key]!==4&&Math.abs((S.p[key[0]+'.csh']??.5)-.5)<1e-6)setV(key[0]+'.csh',0,true); // switching to Classic with Shape untouched: start on the picked wave
  if(!quiet&&/^[a-f]\.eng$/.test(key)&&v===8&&S.p[key]!==8&&!S.p[key[0]+'.us'])setV(key[0]+'.us',6); // switching to HyperSaw with the style untouched: start on its own unison style
  {const m=S.flink&&!quiet&&/^f([123])\.(cut|res|env|drv|kt|sh|mix|hpf|lpf)$/.exec(key);if(m&&!setV.linking){const old=getV(key);setV.linking=true; // ALL: the same knob on the other filters follows (frequencies by ratio, the rest by the same step)
    try{for(const o of ['1','2','3'])if(o!==m[1]){const ok='f'+o+'.'+m[2],osp=specOf(ok);if(!osp)continue;const cur=getV(ok);const lm=S.p.flm|0,ex=lm===1?-1:lm===2?.5:1;setV(ok,clamp(/cut|hpf|lpf/.test(m[2])?cur*Math.pow(v/Math.max(old,1e-6),ex):cur+(v-old)*ex,osp.min,osp.max));}}finally{setV.linking=false;}}}
  if(f){const n=S.idx[f.id];if(!n)return;n.p[f.pk]=v;markChains();}else{S.p[key]=v;send({t:'set',k:key,v});}
  if(!quiet){const cm=/^(f[123])\.(hpf|lpf)$/.exec(key);if(cm){const sk=cm[1]+(cm[2]==='hpf'?'.hps':'.lps'),atEnd=cm[2]==='hpf'?v<=20.5:v>=19500,sl=getV(sk); // the HP and LP cut switch on at 6 dB when moved off their end, and off again back at the end
    if(!atEnd&&sl===0)setV(sk,1);else if(atEnd&&sl!==0)setV(sk,0);}}
  if(!quiet)refresh(key);for(const k of S.knobs)if(k.dataset.p===key&&k.isConnected)k.draw();histMark('Changed '+(sp.l||key));}
function sendSlots(){histMark('Modulation changed');send({t:'slots',s:S.slots.map(x=>({s:x.s,d:x.d,a:x.a,u:x.u,c:x.c|0,sm:x.sm||0,v:x.v||'',b:x.b?1:0}))});}
function sendChains(){histMark('FX changed');send({t:'chains',c:JSON.parse(JSON.stringify(S.chains))});}
/* ---------- engine link ---------- */
let eng=null,actx=null,vlocal=null;const queue=[];
function send(m){if(eng)eng.post(m);}
function syncAll(){send({t:'setm',p:S.p});sendSlots();sendChains();for(const o of [0,1,2,3,4,5])send({t:'say',o,text:S.say['abcdef'[o]]});for(const o of [0,1,2,3,4,5]){const k='abcdef'[o],fr=S.frames[k];if(fr)send({t:'frames',o,name:S.tabs[k],frames:fr.map(f=>Array.from(f)),sw:S.p[k+'.sw'],sk:S.p[k+'.sk']});else send({t:'table',o,name:S.tabs[k],sw:S.p[k+'.sw'],sk:S.p[k+'.sk']});}
  for(let i=0;i<16;i++)if(S.draw[i]&&S.draw[i].length)send({t:'draw',i,pts:S.draw[i]});for(let i=0;i<20;i++)send({t:'custom',i,pts:S.custom[i]});send({t:'seq',seq:S.seq});
  if(S.samples)for(const o in S.samples)send({t:'sample',o:+o,name:S.samples[o].name,z:S.samples[o].z});}
let startP=null;function startAudio(){if(!startP)startP=startAudio_();return startP;}
async function startAudio_(){
  if(eng)return true; // already running (the button itself toggles, see audioToggle)
  try{actx=new (window.AudioContext||window.webkitAudioContext)({latencyHint:'interactive'});}catch(e){toast('Audio is not available here');return false;}
  let ok=false;
  try{const url=URL.createObjectURL(new Blob([D.workletSource()],{type:'text/javascript'}));await actx.audioWorklet.addModule(url);
    const node=new AudioWorkletNode(actx,'ww',{numberOfInputs:0,numberOfOutputs:1,outputChannelCount:[2]});
    node.port.onmessage=e=>{const m=e.data;if(m.t==='vis'){S.V=m;if(m.cap<getV('poly')&&m.load>.8&&!S.capWarned){S.capWarned=1;toast('This browser cannot play that many voices in real time, so the preview plays fewer for now. The plugin plays all of them.');}}else if(m.t==='err')console.error('engine',m.m);};node.connect(actx.destination);
    eng={post:m=>node.port.postMessage(m),mode:'worklet'};ok=true;}
  catch(err){console.warn('worklet unavailable, using fallback',err&&err.message);}
  if(!ok){const E=new D.Engine(actx.sampleRate);const sp=actx.createScriptProcessor(1024,0,2);
    sp.onaudioprocess=e=>{const oL=e.outputBuffer.getChannelData(0),oR=e.outputBuffer.getChannelData(1);E.process(oL,oR,1024);const sb=S.p.surr||0;if(sb>0){const gf=Math.cos(sb*Math.PI/2);for(let i=0;i<1024;i++){oL[i]*=gf;oR[i]*=gf;}}}; // Surround: the test page has no Rear output, so the front just gets quieter (as the plugin does without a Rear output)sp.connect(actx.destination);
    eng={post:m=>E.msg(m),mode:'script'};vlocal=E;}
  syncAll();$('#audiobtn').classList.remove('pulse');$('#audiobtn').textContent='Audio on';$('#audiobtn').classList.add('on');
  if(actx.state==='suspended')actx.resume();return true;}
function noteOn(n,v){S.lastVel=v||.8;S.lastNote=n;if(!eng){startAudio().then(()=>{send({t:'on',n,v:v||.8});});return;}send({t:'on',n,v:v||.8});}
function noteOff(n){send({t:'off',n});}
/* ---------- tooltips, toast, dialogs ---------- */
let tipT=null;const tipEl=()=>$('#tip');
document.addEventListener('pointerover',e=>{const t=e.target.closest&&e.target.closest('[data-tip]');clearTimeout(tipT);tipEl().style.display='none';if(!t||!S.tips)return;
  tipT=setTimeout(()=>{const el=tipEl();el.textContent=t.dataset.tip;el.style.display='block';const r=t.getBoundingClientRect();let x=r.left,y=r.bottom+6;const w=el.offsetWidth,hh=el.offsetHeight;if(x+w>innerWidth-4)x=innerWidth-w-4;if(y+hh>innerHeight-4)y=r.top-hh-6;el.style.left=Math.max(4,x)+'px';el.style.top=Math.max(4,y)+'px';},900);});
document.addEventListener('pointerdown',()=>{clearTimeout(tipT);tipEl().style.display='none';},true);
document.addEventListener('pointerout',e=>{if(e.target.closest&&e.target.closest('[data-tip]')){clearTimeout(tipT);tipEl().style.display='none';}});
let toastT=null;function toast(msg){const t=$('#toast');t.textContent=msg;t.style.display='block';clearTimeout(toastT);toastT=setTimeout(()=>t.style.display='none',1800);}
function dialog(title,body,buttons){const d=$('#dlg');d.innerHTML='';const foot=h('div',{class:'row',style:'justify-content:flex-end'},(buttons||[['Close']]).map(b=>h('button',{class:'btn'+(b[2]?' on':''),text:b[0],onclick:()=>{const r=b[1]?b[1]():true;if(r!==false)d.classList.remove('on');}})));const box=h('div',null,[h('h2',{text:title}),body,foot]);
  /* Enter = the main button (Save, OK...), Escape = close without changes, like the plugin's dialogs */
  box.addEventListener('keydown',e=>{if(e.key==='Escape'){e.preventDefault();e.stopPropagation();d.classList.remove('on');return;}
    if(e.key==='Enter'&&!e.shiftKey&&e.target.tagName!=='TEXTAREA'&&e.target.tagName!=='BUTTON'){const bs=[...foot.querySelectorAll('button')],pb=foot.querySelector('button.on')||bs[bs.length-1];if(pb){e.preventDefault();e.stopPropagation();pb.click();}}});
  d.appendChild(box);d.classList.add('on');d.onclick=e=>{if(e.target===d)d.classList.remove('on');};return box;}
function closeDlg(){$('#dlg').classList.remove('on');}
/* ---------- canvases ---------- */
function cv(w,hh,cls){const c=h('canvas',{class:'disp '+(cls||'')});c.width=w*2;c.height=hh*2;c.style.width=w+'px';c.style.height=hh+'px';const g=c.getContext('2d');g.scale(2,2);c.g=g;c.W=w;c.H=hh;return c;}
const cssv=n=>getComputedStyle(document.body).getPropertyValue(n).trim();
const CAT={e:'--acc4',l:'--m1',m:'--acc2'};
function srcColor(s){return cssv(CAT[s[0]]&&/^[elm]\d+$/.test(s)?CAT[s[0]]:'--dim')||'#999';}
/* ---------- knob ---------- */
function knob(key,o){o=o||{};const sp=specOf(key);if(!sp)return h('div');
  const el=h('div',{class:'knob'+(o.sm?' sm':''),'data-p':key,'data-tip':sp.tip+(modulatable(key)?' Drag a modulator onto it.':'')});
  const c=h('canvas');const S0=o.sm?32:40;c.width=S0*2;c.height=S0*2;c.style.width=S0+'px';c.style.height=S0+'px';const g=c.getContext('2d');g.scale(2,2);
  const lab=h('div',{class:'l',text:o.label||sp.l}),val=h('div',{class:'v',text:''});el.append(c,lab,val);
  el.draw=()=>{const v=getV(key),n=toN(sp,v),cx=S0/2,r=S0/2-3,a0=Math.PI*.75,a1=Math.PI*2.25;g.clearRect(0,0,S0,S0);
    g.lineWidth=3;g.lineCap='round';g.strokeStyle=cssv('--line');g.beginPath();g.arc(cx,cx,r,a0,a1);g.stroke();
    const bip=sp.min<0&&sp.max>0&&Math.abs(sp.min)===Math.abs(sp.max),z=bip?.5:0;g.strokeStyle=cssv('--acc');g.beginPath();g.arc(cx,cx,r,a0+(a1-a0)*Math.min(z,n),a0+(a1-a0)*Math.max(z,n));g.stroke();
    const an=a0+(a1-a0)*n;g.strokeStyle=cssv('--text');g.lineWidth=2;g.beginPath();g.moveTo(cx+Math.cos(an)*(r-8),cx+Math.sin(an)*(r-8));g.lineTo(cx+Math.cos(an)*(r-1),cx+Math.sin(an)*(r-1));g.stroke();
    const sl=slotsFor(key);let k=0;for(const s of sl){if(s.b){k++;continue;}const lo=clamp(n,0,1),hi=clamp(n+s.a,0,1);g.strokeStyle=srcColor(s.s);g.lineWidth=2;g.beginPath();g.arc(cx,cx,r-4-k*0+0,a0+(a1-a0)*Math.min(lo,hi),a0+(a1-a0)*Math.max(lo,hi));g.stroke();
      const lv=liveSrc(s.s),uni=(s.s[0]==='l'&&s.s.length===2)||s.s==='bend'||s.s==='rnd',lvv=(uni&&!s.u)?lv:(uni?(lv+1)*.5:lv),dn=clamp(n+lvv*s.a,0,1),da=a0+(a1-a0)*dn;g.fillStyle=cssv('--text');g.beginPath();g.arc(cx+Math.cos(da)*(r-4),cx+Math.sin(da)*(r-4),1.8,0,7);g.fill();k++;}
    el.dataset.mod=sl.length?'1':'';
    if(!val.querySelector('input'))val.textContent=o.sm?fmt(sp,v).replace(/ /g,''):fmt(sp,v);};
  let drag=null;
  el.addEventListener('pointerdown',e=>{if(e.button===2)return;el.setPointerCapture(e.pointerId);drag={y:e.clientY,n:toN(sp,getV(key))};e.preventDefault();});
  const coarse=e=>o.coarse&&(e.ctrlKey||e.metaKey||e.altKey),cK=o.coarse===true?key:o.coarse,cS=o.coarse===true?12:1; // coarse:true = the same knob moves by 12 (octaves)
  el.addEventListener('pointermove',e=>{if(!drag)return;if(coarse(e)){const st=Math.round((drag.y-e.clientY)/24);if(st!==drag.cs){const cs=specOf(cK);setV(cK,clamp(getV(cK)+(st-(drag.cs||0))*cS,cs.min,cs.max));drag.cs=st;}return;}drag.cs=0;const f=e.shiftKey?900:180;let n=drag.n+(drag.y-e.clientY)/f;setV(key,fromN(sp,n));});
  el.addEventListener('pointerup',e=>{drag=null;});
  el.addEventListener('dblclick',e=>{if(e.target===val||val.contains(e.target))return;setV(key,sp.d);}); // double click the knob: reset; double click the value text: type a value
  val.dataset.tip='Double click to type a value (250, 2.5k, 40%, 1.2s). Enter sets it, Escape cancels.';val.style.cursor='text';
  val.addEventListener('pointerdown',e=>e.stopPropagation());
  val.addEventListener('dblclick',e=>{e.stopPropagation();e.preventDefault();if(val.querySelector('input'))return;const inp=h('input',{type:'text',class:'kvin',value:String(getV(key)===Math.round(getV(key))?getV(key):fmt(sp,getV(key)))});
    inp.style.cssText='width:100%;box-sizing:border-box;font:inherit;text-align:center;background:var(--panel);color:var(--text);border:1px solid var(--acc);border-radius:3px;padding:0 2px';
    val.textContent='';val.appendChild(inp);inp.focus();inp.select();let done=false;
    const fin=ok=>{if(done)return;done=true;if(ok){const v=parseTyped(sp,inp.value);if(v!=null)setV(key,clamp(sp.k==='int'?Math.round(v):v,Math.min(sp.min,sp.max),Math.max(sp.min,sp.max)));else toast('That is not a number');}inp.remove();el.draw();};
    inp.addEventListener('keydown',ev=>{ev.stopPropagation();if(ev.key==='Enter')fin(true);else if(ev.key==='Escape')fin(false);});inp.addEventListener('blur',()=>fin(true));inp.addEventListener('pointerdown',ev=>ev.stopPropagation());});
  el.addEventListener('wheel',e=>{e.preventDefault();if(coarse(e)){const cs=specOf(cK);setV(cK,clamp(getV(cK)-Math.sign(e.deltaY)*cS,cs.min,cs.max));return;}setV(key,fromN(sp,toN(sp,getV(key))-Math.sign(e.deltaY)*(sp.k==='int'?1/(sp.max-sp.min):.02)));},{passive:false});
  el.addEventListener('contextmenu',e=>{e.preventDefault();knobMenu(key,e.clientX,e.clientY,el);});
  S.knobs.add(el);el.draw();return el;}
function alive(el){if(el.isConnected){el.__seen=1;return true;}return !el.__seen;}
/* ---------- simple controls ---------- */
function sel(key,o){o=o||{};const sp=specOf(key),l=listOf(sp);const s=h('select',{class:'sel','data-p':key,'data-tip':sp.tip});
  if(o.groups){for(const g of o.groups){const og=h('optgroup',{label:g[0]});for(const i of g[1])og.appendChild(h('option',{value:i,text:l[i]}));s.appendChild(og);}}
  else l.forEach((t,i)=>s.appendChild(h('option',{value:i,text:(o.prefix||'')+t})));
  s.value=getV(key);s.addEventListener('change',()=>setV(key,+s.value));bind(key,()=>{if(!alive(s))return false;s.value=getV(key);});return s;}
function seg(key,o){o=o||{};const sp=specOf(key),l=listOf(sp);const w=h('div',{class:'seg','data-p':key,'data-tip':sp.tip});
  const bs=l.map((t,i)=>{const b=h('b',{text:(o.short&&o.short[i])||t,onclick:()=>setV(key,i)});w.appendChild(b);return b;});
  const upd=()=>{if(!alive(w))return false;bs.forEach((b,i)=>b.classList.toggle('on',i===getV(key)));};bind(key,upd);upd();return w;}
function tog(key,label,o){const sp=specOf(key);const b=h('button',{class:'btn sm','data-p':key,'data-tip':sp.tip,text:label||sp.l,onclick:()=>setV(key,getV(key)?0:1)});
  const upd=()=>{if(!alive(b))return false;b.classList.toggle('on',!!getV(key));};bind(key,upd);upd();return b;}
const ZNAME={SUB:'Sub',NOISE:'Noise',FILTER:'Filter',MODULATORS:'Modulators'};
function panel(title,kids,style){const e=h('div',{class:'pn',style:style||''},[title?h('h3',{text:title}):null].concat(kids)),z=ZNAME[String(title).toUpperCase()];if(z){e.dataset.zoom=z;const b=zoomBtn(()=>z);b.classList.add('zbc');e.appendChild(b);}return e;}
function knobs(keys,o){return h('div',{class:'row w'},keys.map(k=>Array.isArray(k)?knob(k[0],Object.assign({},o,{label:k[1]})):knob(k,o)));}

/* live value of a modulation source, 0..1 (bipolar sources -1..1), for the rings and the source bar */
function liveSrc(id){const V=S.V;const i=+id.slice(1)-1;
  if(id[0]==='e')return V&&V.env?V.env[i]||0:0;
  if(id[0]==='l'&&id.length===2)return V&&V.lfo?V.lfo[i]||0:0;
  if(id[0]==='m')return S.p[id]||0;
  if(id==='vel')return S.lastVel||0;if(id==='key')return (S.lastNote||60)/127;
  if(id==='wheel')return S.wheelV||0;if(id==='bend')return S.bendV||0;if(id==='at')return 0;
  if(id==='rnd')return V&&V.rnd!==undefined?V.rnd:0;return 0;}
function srcRoutes(id){return S.slots.filter(x=>x.s===id);}
function srcPop(id){const sl=srcRoutes(id);const fu=/^e\d+$/.test(id)?filtEnvUsers(+id.slice(1)):[];if(!sl.length&&!fu.length){toast('Drag the circle of '+SRCNAME[id]+' onto any knob');return;}
  const uniOk=(id[0]==='l'&&id.length===2)||id==='bend'||id==='rnd';
  const frows=fu.map(f=>h('div',{class:'row',style:'align-items:center;gap:8px'},[h('span',{style:'width:150px;font-size:12px',text:'Filter '+f+' cutoff (Envelope select)'}),h('span',{style:'flex:1;font-size:12px;opacity:.7',text:'Amount is the Env knob on the filter'}),h('button',{class:'btn sm',text:'Detach',onclick:()=>{setV('f'+f+'.es',0);refreshAll();closeDlg();srcPop(id);}})]));
  const body=h('div',{class:'col',style:'min-width:380px;gap:5px'},frows.concat(sl.map(s=>{const row=h('div',{class:'row',style:'align-items:center;gap:8px'});
    const val=h('span',{class:'mono',style:'width:44px',text:Math.round(s.a*100)+'%'});
    const rg=h('input',{type:'range',class:'rg',min:-100,max:100,value:Math.round(s.a*100),style:'flex:1'});rg.oninput=()=>{s.a=rg.value/100;val.textContent=rg.value+'%';sendSlots();refreshAll();};
    row.append(h('span',{style:'width:150px;font-size:12px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap',text:nameOf(s.d),'data-tip':nameOf(s.d)}),rg,val);
    if(uniOk)row.appendChild(h('button',{class:'btn sm'+(s.u?' on':''),text:'Uni',onclick:function(){s.u=s.u?0:1;this.classList.toggle('on',!!s.u);sendSlots();}}));
    row.appendChild(h('button',{class:'btn sm',text:'Remove',onclick:()=>{S.slots.splice(S.slots.indexOf(s),1);sendSlots();refreshAll();rebuildMatrix&&rebuildMatrix();closeDlg();srcPop(id);}}));return row;})));
  const tot=sl.length+fu.length;dialog(SRCNAME[id]+' goes to '+tot+' place'+(tot>1?'s':''),body,[['Done',null,1]]);}
function filtEnvUsers(n){return [1,2].filter(f=>S.p['f'+f+'.es']===n);}
function updHandles(){const n={};for(const x of S.slots)n[x.s]=(n[x.s]||0)+1;for(const f of [1,2]){const e=S.p['f'+f+'.es'];if(e>=1)n['e'+e]=(n['e'+e]||0)+1;}document.querySelectorAll('.src[data-src]').forEach(e=>{const c=n[e.dataset.src]||0;e.classList.toggle('used',c>0);if(e.classList.contains('hg')){const b=e.querySelector('b');if(b)b.textContent=c?c:'';}});}
function src(id,label){return h('span',{class:'src hg '+id[0],'data-src':id,text:label||SRCNAME[id],'data-tip':'Drag the circle onto any knob to modulate it (+ means nothing attached yet, filled means it is in use). Right click to see its routes.'},[h('i',{class:'gl'}),h('b',{})]);}
/* ---------- modulation drag and drop ---------- */
let drag=null;
document.addEventListener('pointerdown',e=>{const s=e.target.closest&&e.target.closest('.src');if(!s||e.button)return;drag={src:s.dataset.src,hot:null};const g=$('#ghost');g.textContent=SRCNAME[drag.src];g.style.display='block';g.style.left=e.clientX+8+'px';g.style.top=e.clientY+8+'px';e.preventDefault();});
document.addEventListener('pointermove',e=>{if(!drag)return;const g=$('#ghost');g.style.left=e.clientX+8+'px';g.style.top=e.clientY+8+'px';
  const t=document.elementFromPoint(e.clientX,e.clientY),k=t&&t.closest('[data-p]');const hot=k&&modulatable(k.dataset.p)?k:null;if(drag.hot!==hot){if(drag.hot)drag.hot.classList.remove('hot');if(hot)hot.classList.add('hot');drag.hot=hot;}});
document.addEventListener('pointerup',e=>{if(!drag)return;$('#ghost').style.display='none';if(drag.hot){drag.hot.classList.remove('hot');addSlot(drag.src,drag.hot.dataset.p);}else{const t=document.elementFromPoint(e.clientX,e.clientY),k=t&&t.closest('[data-p]');if(k)toast('This control cannot be modulated');}drag=null;});
function addSlot(srcId,key){let s=S.slots.find(x=>x.s===srcId&&x.d===key);
  if(!s){if(S.slots.length>=64){toast('Modulation matrix is full (64 slots)');return;}s={s:srcId,d:key,a:.5,u:0};S.slots.push(s);sendSlots();}
  refreshAll();rebuildMatrix&&rebuildMatrix();toast(SRCNAME[srcId]+' > '+nameOf(key));const k=$$('[data-p="'+key+'"]').find(x=>x.offsetParent);if(k)modBubble(key,k);return s;}

/* quick amount bubble: no dialog, closes when you click elsewhere */
function modBubble(key,el){const old=$('#mbub');if(old)old.remove();const sl=slotsFor(key);if(!sl.length)return;
  const b=h('div',{id:'mbub'});const stage=$('#stage')||document.body;
  sl.forEach(s=>{const val=h('span',{class:'mono',style:'width:40px;text-align:right',text:Math.round(s.a*100)+'%'});
    const rg=h('input',{type:'range',class:'rg',min:-100,max:100,value:Math.round(s.a*100),style:'width:120px'});
    rg.oninput=()=>{s.a=rg.value/100;val.textContent=rg.value+'%';sendSlots();refreshAll();};
    b.appendChild(h('div',{class:'row',style:'align-items:center;gap:6px'},[h('span',{class:'mbs '+s.s[0],text:SRCNAME[s.s]}),rg,val,h('button',{class:'btn sm',text:'x','data-tip':'Remove this route',onclick:()=>{S.slots.splice(S.slots.indexOf(s),1);sendSlots();refreshAll();rebuildMatrix&&rebuildMatrix();b.remove();}})]));});
  document.body.appendChild(b);const r=el.getBoundingClientRect(),w=b.offsetWidth,hh=b.offsetHeight;
  b.style.left=Math.max(4,Math.min(innerWidth-w-4,r.left+r.width/2-w/2))+'px';b.style.top=(r.bottom+hh+8>innerHeight?Math.max(4,r.top-hh-8):r.bottom+6)+'px';
  const off=ev=>{if(!b.contains(ev.target)){b.remove();document.removeEventListener('pointerdown',off,true);}};setTimeout(()=>document.addEventListener('pointerdown',off,true),50);
  clearTimeout(modBubble.t);modBubble.t=setTimeout(()=>{if(b.isConnected&&!b.matches(':hover')){b.remove();document.removeEventListener('pointerdown',off,true);}},6000);}
function modPopSoon(key,el){const r=el.getBoundingClientRect();modPop(key,r.right,r.top);}
let rebuildMatrix=null;function setRebuildMatrix(f){rebuildMatrix=f;}
function modPop(key,x,y){const sl=slotsFor(key);if(!sl.length){toast('Drag a modulator onto this control first');return;}
  const body=h('div',{class:'col',style:'min-width:320px'},sl.map(s=>{const uni=(s.s[0]==='l'&&s.s.length===2)||s.s==='bend'||s.s==='rnd';
    const row=h('div',{class:'row',style:'align-items:center;gap:8px'});const val=h('span',{class:'mono',style:'width:48px',text:Math.round(s.a*100)+'%'});
    const rg=h('input',{type:'range',class:'rg',min:-100,max:100,value:Math.round(s.a*100),style:'flex:1'});rg.oninput=()=>{s.a=rg.value/100;val.textContent=rg.value+'%';sendSlots();refreshAll();};
    row.append(h('span',{class:'src '+s.s[0],text:SRCNAME[s.s]}),rg,val);
    if(uni)row.appendChild(h('button',{class:'btn sm'+(s.u?' on':''),text:'Uni','data-tip':'Unipolar: the bipolar source only pushes up (0 to 1).',onclick:function(){s.u=s.u?0:1;this.classList.toggle('on',!!s.u);sendSlots();}}));
    row.appendChild(h('button',{class:'btn sm',text:'Remove',onclick:()=>{S.slots.splice(S.slots.indexOf(s),1);sendSlots();refreshAll();rebuildMatrix&&rebuildMatrix();closeDlg();}}));return row;}));
  dialog('Modulation of '+nameOf(key),body,[['Done',null,1]]);}
/* ---------- meters ---------- */
const DBMIN=-60,DBMAX=6;
function dbpos(db){return clamp((db-DBMIN)/(DBMAX-DBMIN),0,1);}
function toDb(x){return 20*Math.log10(Math.max(x,1e-6));}
/* meter colours = JPurrr-8000 / cat-ui SodaPop: popOcean 398BC4 at the bottom, popSky 6CC9F5 at -34, periwinkle 774BF9 at -22, orchid A43DFF at -8, hotPink FF1383 from -1 dB up */
const METER_STOPS=[[-60,'#398BC4'],[-34,'#6CC9F5'],[-22,'#774BF9'],[-8,'#A43DFF'],[-1,'#FF1383'],[6,'#FF1383']];
function meterGrad(g,x0,y0,x1,y1){const gr=g.createLinearGradient(x0,y0,x1,y1);for(const [db,c] of METER_STOPS)gr.addColorStop(dbpos(db),c);return gr;}
const peakCol=db=>db>=-1?'#FF1383':db>-12?'#A43DFF':'#6CC9F5';
function drawMeter(c,l,r,vertical,pk){const g=c.g,W=c.W,H=c.H;g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);
  const hold=c._pk||(c._pk=[{v:DBMIN,t:0},{v:DBMIN,t:0}]),now=performance.now(),bars=[l,r];
  for(let i=0;i<2;i++){const db=toDb(bars[i]),p=dbpos(db),pkk=hold[i];if(db>=pkk.v||now-pkk.t>1500){if(db>=pkk.v)pkk.t=now;pkk.v=db>=pkk.v?db:Math.max(db,pkk.v-.6);}
    const pp=dbpos(pkk.v);
    if(vertical){const bw=(W-14)/2-1,bx=14+i*(bw+2);g.fillStyle='rgba(255,255,255,.05)';g.fillRect(bx,0,bw,H);g.save();g.beginPath();g.rect(bx,H-p*H,bw,p*H);g.clip();g.fillStyle=meterGrad(g,0,H,0,0);g.fillRect(bx,0,bw,H);g.restore();
      if(pkk.v>DBMIN+1){g.fillStyle=peakCol(pkk.v);g.fillRect(bx,Math.min(H-2,H-pp*H),bw,2);}}
    else{const bh=(H-12)/2-1,by=i*(bh+2);g.fillStyle='rgba(255,255,255,.05)';g.fillRect(0,by,W,bh);g.save();g.beginPath();g.rect(0,by,p*W,bh);g.clip();g.fillStyle=meterGrad(g,0,0,W,0);g.fillRect(0,by,W,bh);g.restore();
      if(pkk.v>DBMIN+1){g.fillStyle=peakCol(pkk.v);g.fillRect(Math.min(W-2,pp*W),by,2,bh);}}}
  g.fillStyle=cssv('--dim');g.font='8px JetBrains Mono,monospace';g.textAlign='left';
  for(const t of [-48,-36,-24,-12,-6,0]){const p=dbpos(t);if(vertical){g.fillRect(10,H-p*H,3,1);g.fillText(t,0,H-p*H+3);}else{g.fillRect(p*W,H-5,1,3);if(t!==-6||W>260)g.fillText(t,Math.min(W-g.measureText(String(t)).width-1,p*W-g.measureText(String(t)).width/2),H-1);}}}
/* ---------- view scale and handles: the default size is the design size (1520 x 960); a smaller browser window shrinks it to fit, it never opens bigger ---------- */
const VIEW={zoom:1,base:1,W:1600,H:1000};
function fit(){const vw=innerWidth,vh=innerHeight;VIEW.base=Math.min(1,vw/VIEW.W,vh/VIEW.H);const s=VIEW.base*VIEW.zoom;const st=$('#stage');if(ZM.r){const [x,y,w,hh]=ZM.r,k=Math.min((vw-12)/w,(vh-ZBAR-12)/hh);st.style.transform='translate('+(-(x+w/2)*k)+'px,'+(ZBAR/2-(y+hh/2)*k)+'px) scale('+k+')';return;}
  st.style.transform='translate('+(-VIEW.W*s/2)+'px,'+(-VIEW.H*s/2)+'px) scale('+s+')';
  const z=$('#zoomread');if(z){z.textContent=Math.round(s*100)+'%  '+Math.round(VIEW.W*s)+' x '+Math.round(VIEW.H*s);z.dataset.tip='Window size. 100% is the default size, '+VIEW.W+' x '+VIEW.H+'. Drag an edge or corner of the page to resize, double click a wood side to go back to the default.';}}
function makeHandles(){const defs=[['l',0,0,10,100,'ew-resize'],['r',0,0,10,100,'ew-resize'],['t',0,0,100,10,'ns-resize'],['b',0,0,100,10,'ns-resize'],['tl',0,0,14,14,'nwse-resize'],['tr',0,0,14,14,'nesw-resize'],['bl',0,0,14,14,'nesw-resize'],['br',0,0,14,14,'nwse-resize']];
  const els=[];for(const d of defs){const e=h('div',{class:'hnd','data-h':d[0],style:'cursor:'+d[5]+';width:'+d[3]+(d[3]===100?'%':'px')+';height:'+d[4]+(d[4]===100?'%':'px')});
    const pos={l:'left:0;top:0;height:100%',r:'right:0;top:0;height:100%',t:'left:0;top:0;width:100%',b:'left:0;bottom:0;width:100%',tl:'left:0;top:0',tr:'right:0;top:0',bl:'left:0;bottom:0',br:'right:0;bottom:0'}[d[0]];
    e.style.cssText+=';'+pos;if(d[0]==='l'||d[0]==='r')e.style.width='8px';if(d[0]==='t'||d[0]==='b')e.style.height='8px';
    let st=null;e.addEventListener('pointerdown',ev=>{e.setPointerCapture(ev.pointerId);st={x:ev.clientX,y:ev.clientY,z:VIEW.zoom};ev.preventDefault();});
    e.addEventListener('pointermove',ev=>{if(!st)return;const k=d[0];let f=1;const hw=VIEW.W*VIEW.base*st.z/2,hh=VIEW.H*VIEW.base*st.z/2;
      const dx=ev.clientX-st.x,dy=ev.clientY-st.y;let fx=1,fy=1;
      if(k.includes('r'))fx=(hw+dx/2)/hw;if(k.includes('l'))fx=(hw-dx/2)/hw;if(k.includes('b'))fy=(hh+dy/2)/hh;if(k.includes('t'))fy=(hh-dy/2)/hh;
      f=k.length===2?Math.max(fx,fy):(k==='l'||k==='r'?fx:fy);VIEW.zoom=clamp(st.z*f,.3,3);fit();});
    e.addEventListener('pointerup',()=>{st=null;});els.push(e);document.body.appendChild(e);}
}
addEventListener('resize',fit);
/* ---------- Zoom: one panel fills the window, so everything in it is easy to read. Sound page: its panels; other pages: four quarters ---------- */
const ZM={i:-1,r:null},ZBAR=44;
function zoomList(){const st=$('#stage').getBoundingClientRect(),s=st.width/VIEW.W,R=e=>{const r=e.getBoundingClientRect();return [(r.left-st.left)/s,(r.top-st.top)/s,r.width/s,r.height/s];};
  if(S.page==='sound')return $$('[data-zoom]').filter(e=>e.offsetParent).map(e=>({n:e.dataset.zoom,r:R(e)}));
  const p=R($('#pages'));return ['Top left','Top right','Bottom left','Bottom right'].map((n,i)=>({n,r:[p[0]+(i%2)*p[2]*.46,p[1]+(i>>1)*p[3]*.46,p[2]*.54,p[3]*.54]}));}
function zoomTo(i){const l=zoomList();if(!l.length)return;ZM.i=((i%l.length)+l.length)%l.length;ZM.r=l[ZM.i].r;let b=$('#zbar');
  if(!b){const mk=(t,tip,f)=>h('button',{class:'btn',text:t,'data-tip':tip,onclick:f});b=h('div',{id:'zbar'},[mk('Back','Show the whole synth again. The Esc key does the same.',zoomOut),mk('<','Previous panel.',()=>zoomTo(ZM.i-1)),h('b',{id:'zname'}),mk('>','Next panel.',()=>zoomTo(ZM.i+1))]);document.body.appendChild(b);}
  b.style.display='flex';$('#zname').textContent=l[ZM.i].n;document.body.classList.add('zoomed');document.body.appendChild($('#dlg'));fit();}
function zoomOut(){if(!ZM.r)return;ZM.r=null;$('#zbar').style.display='none';document.body.classList.remove('zoomed');$('#stage').appendChild($('#dlg'));fit();}
const zoomBtn=n=>h('button',{class:'btn zb',text:'\u2315','data-tip':'Zoom: this panel fills the window, easy to read. Esc or Back returns.',onclick:()=>{if(ZM.r){zoomOut();return;}zoomTo(Math.max(0,zoomList().findIndex(z=>z.n===n())));}});
addEventListener('keydown',e=>{if(e.key==='Escape'&&ZM.r&&!$('#dlg').classList.contains('on')){zoomOut();e.preventDefault();}});
/* helpers used by pages */
function fmtHz(f){return f>=1000?(f/1000).toFixed(f>=10000?0:1)+'k':Math.round(f)+'';}
function dbstr(x){return (x>-99?x.toFixed(1):'-inf')+' dB';}

/* ---------- right click menu on any knob ---------- */
const KCLIP={v:null}; // value copied with the right-click menu, shared by all knobs and faders
function parseTyped(sp,t){t=String(t).trim().toLowerCase().replace(',','.');let m=1;const u=(sp.u||'').trim().toLowerCase();
  if(t.endsWith('%')){t=t.slice(0,-1);if(!u||u==='%')m=u==='%'?1:.01;}else if(/k(hz)?$/.test(t)){t=t.replace(/k(hz)?$/,'');m=1000;}else if(t.endsWith('ms')){t=t.slice(0,-2);}else if(t.endsWith('s')&&u==='ms'){t=t.slice(0,-1);m=1000;}else t=t.replace(/[a-z ]+$/,'');
  const v=parseFloat(t);return isFinite(v)?v*m:null;}
function typeValueDialog(key){const sp=specOf(key);const inp=h('input',{type:'text',class:'txt',value:fmt(sp,getV(key)),style:'width:100%'});inp.onkeydown=e=>e.stopPropagation();
  dialog('Type a value: '+nameOf(key),h('div',{class:'col'},[h('span',{class:'cap',style:'white-space:normal;text-transform:none',text:'Range '+fmt(sp,sp.min)+' to '+fmt(sp,sp.max)+'. You can write 2.5k, 40% or 1.2s.'}),inp]),
    [['Cancel'],['Set',()=>{const v=parseTyped(sp,inp.value);if(v==null){toast('That is not a number');return false;}setV(key,clamp(v,Math.min(sp.min,sp.max),Math.max(sp.min,sp.max)));},1]]);setTimeout(()=>{inp.focus();inp.select();},30);}
function knobMenu(key,x,y,el){const old=$('#kmenu');if(old)old.remove();const sp=specOf(key),sl=slotsFor(key);const m=h('div',{id:'kmenu'});
  const close=()=>{m.remove();document.removeEventListener('pointerdown',off,true);};const off=ev=>{if(!m.contains(ev.target))close();};
  const item=(t,fn,tip)=>h('div',{class:'kmi','data-tip':tip||'',onclick:()=>{fn();close();}},[h('span',{text:t})]);
  m.appendChild(h('div',{class:'kmh',text:nameOf(key)+'  '+fmt(sp,getV(key))}));
  if(sl.length)m.appendChild(h('div',{class:'kmh',text:'Modulated by'}));
  for(const r of sl){const val=h('span',{class:'mono',style:'width:38px;text-align:right',text:Math.round(r.a*100)+'%'});
    const rg=h('input',{type:'range',class:'rg',min:-100,max:100,value:Math.round(r.a*100),style:'width:110px'});rg.oninput=()=>{r.a=rg.value/100;val.textContent=rg.value+'%';sendSlots();refreshAll();};
    const by=h('button',{class:'btn sm'+(r.b?'':' on'),text:r.b?'Off':'On','data-tip':'Bypass this route without removing it.',onclick:()=>{r.b=r.b?0:1;by.textContent=r.b?'Off':'On';by.classList.toggle('on',!r.b);sendSlots();refreshAll();rebuildMatrix&&rebuildMatrix();}});
    m.appendChild(h('div',{class:'row kmr',style:'align-items:center;gap:6px'},[h('span',{class:'mbs '+r.s[0],text:SRCNAME[r.s]}),rg,val,by,h('button',{class:'btn sm',text:'x','data-tip':'Remove this route.',onclick:()=>{S.slots.splice(S.slots.indexOf(r),1);sendSlots();refreshAll();rebuildMatrix&&rebuildMatrix();close();knobMenu(key,x,y,el);}})]));}
  if(sl.length){const allOff=sl.every(r=>r.b);
    m.appendChild(item(allOff?'Turn all modulation back on':'Bypass all modulation',()=>{for(const r of sl)r.b=allOff?0:1;sendSlots();refreshAll();rebuildMatrix&&rebuildMatrix();},'Keeps the routes but stops them moving this control.'));
    m.appendChild(item('Remove all modulation',()=>{S.slots=S.slots.filter(r=>r.d!==key);sendSlots();refreshAll();rebuildMatrix&&rebuildMatrix();}));}
  if(modulatable(key)){const rs=h('select',{class:'sel',style:'width:100%','data-tip':'Pick a source to route to this control. You can also drag a source circle onto the knob.'},[h('option',{value:'',text:'Route a source here...'})].concat(D.SRCS.filter(id=>!sl.some(r=>r.s===id)&&(typeof srcShown!=='function'||srcShown(id))).map(id=>h('option',{value:id,text:SRCNAME[id]}))));
    rs.onchange=()=>{if(!rs.value)return;close();addSlot(rs.value,key);};m.appendChild(h('div',{class:'kmi',style:'padding:4px 8px'},[rs]));}
  { /* the modulator this control belongs to (e3.a -> Env 3, l1.rate -> LFO 1, m2 -> Macro 2): what it modulates */
    const own=key.split('.')[0],ownY=/^e\d+$/.test(own)?'y'+own.slice(1):'';
    if(SRCNAME[own]&&!parseKey(key)){const out=S.slots.filter(r=>r.s===own||(ownY&&r.s===ownY));m.appendChild(h('div',{class:'kmh',text:SRCNAME[own]+' modulates'}));
      if(!out.length)m.appendChild(h('div',{class:'kmi',style:'opacity:.6;cursor:default'},[h('span',{text:'Nothing yet: drag its circle onto a control, or right-click a control and pick it'})]));
      for(const r of out){const val=h('span',{class:'mono',style:'width:38px;text-align:right',text:Math.round(r.a*100)+'%'});
        const rg=h('input',{type:'range',class:'rg',min:-100,max:100,value:Math.round(r.a*100),style:'width:110px'});rg.oninput=()=>{r.a=rg.value/100;val.textContent=rg.value+'%';sendSlots();refreshAll();};
        const by=h('button',{class:'btn sm'+(r.b?'':' on'),text:r.b?'Off':'On','data-tip':'Bypass this route without removing it.',onclick:()=>{r.b=r.b?0:1;by.textContent=r.b?'Off':'On';by.classList.toggle('on',!r.b);sendSlots();refreshAll();rebuildMatrix&&rebuildMatrix();}});
        m.appendChild(h('div',{class:'row kmr',style:'align-items:center;gap:6px'},[h('span',{class:'mbs '+r.s[0],text:nameOf(r.d)+(r.s===ownY?' (Y)':'')}),rg,val,by,h('button',{class:'btn sm',text:'x','data-tip':'Remove this route.',onclick:()=>{S.slots.splice(S.slots.indexOf(r),1);sendSlots();refreshAll();rebuildMatrix&&rebuildMatrix();close();knobMenu(key,x,y,el);}})]));}}}
  m.appendChild(item('Reset to default ('+fmt(sp,sp.d)+')',()=>setV(key,sp.d)));
  m.appendChild(item('Type a value...',()=>typeValueDialog(key),'Type the exact value with the keyboard: 250, 2.5k, 40%, 1.2s.'));
  m.appendChild(item('Copy value',()=>{KCLIP.v=getV(key);toast('Copied '+fmt(sp,KCLIP.v));}));
  if(KCLIP.v!=null)m.appendChild(item('Paste value ('+fmt(sp,clamp(KCLIP.v,Math.min(sp.min,sp.max),Math.max(sp.min,sp.max)))+')',()=>setV(key,clamp(KCLIP.v,Math.min(sp.min,sp.max),Math.max(sp.min,sp.max)))));
  document.body.appendChild(m);const w=m.offsetWidth,hh=m.offsetHeight;m.style.left=Math.max(4,Math.min(innerWidth-w-4,x))+'px';m.style.top=Math.max(4,Math.min(innerHeight-hh-4,y))+'px';
  setTimeout(()=>document.addEventListener('pointerdown',off,true),30);}
/* hover readout on frequency displays: a thin line plus Hz and note at the mouse, only while hovering (scientific note names, C4 = MIDI 60) */
function noteOfHz(f){const m=Math.round(69+12*Math.log2(f/440)),c=Math.round(100*(69+12*Math.log2(f/440)-m));return ['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'][((m%12)+12)%12]+(Math.floor(m/12)-1)+(c?(c>0?' +':' ')+c+'c':'');}
function freqHover(c,x2f){if(c._fh)return;c._fh=1;let tag=null;
  const hide=()=>{if(tag){tag.remove();tag=null;}};
  c.addEventListener('mousemove',e=>{const r=c.getBoundingClientRect(),px=(e.clientX-r.left)/r.width*c.W;const f=x2f(px);if(!(f>=10&&f<=24000)){hide();return;}
    if(!tag){tag=h('div',{class:'fhover'},[h('i'),h('span')]);document.body.appendChild(tag);}
    tag.style.left=(e.clientX)+'px';tag.style.top=r.top+'px';tag.style.height=r.height+'px';const t=tag.lastChild;t.textContent=(f>=1000?(f/1000).toFixed(f>=10000?1:2)+' kHz':f.toFixed(f<100?1:0)+' Hz')+'  '+noteOfHz(f);
    const tw=t.offsetWidth||90,cx=e.clientX-r.left;let lx=cx+6+tw>r.width?-tw-6:6;lx=Math.max(2-cx,Math.min(lx,r.width-cx-tw-2));t.style.left=lx+'px';}); // kept inside the display, so the text is never cut
  c.addEventListener('mouseleave',hide);c.addEventListener('pointerdown',hide);}

/* the Audio button: starts the engine the first time, then switches the sound off and on (the engine keeps its state) */
async function audioToggle(){const b=$('#audiobtn');if(!eng){await startAudio();return;}
  if(actx.state==='running'){send({t:'panic'});await actx.suspend();b.textContent='Audio off';b.classList.remove('on');}
  else{await actx.resume();b.textContent='Audio on';b.classList.add('on');}}
