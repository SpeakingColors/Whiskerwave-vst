/* ===== pages 1: Sound, Filter, Mod ===== */
const PAGES={};
const OSCN={a:'OSC A',b:'OSC B',c:'OSC C',d:'OSC D',e:'OSC E',f:'OSC F'};
const RECIPE_LIST=D.recipeNames();
const RCATS=[];for(const r of RECIPE_LIST)if(!RCATS.includes(r.cat))RCATS.push(r.cat);
function tableSelect(o){const k='abcdef'[o];const s=h('select',{class:'sel',style:'width:128px','data-tip':'Wavetable of this oscillator. Open the Wave Lab to draw, import, morph or make your own.'});
  for(const c of RCATS){const g=h('optgroup',{label:c});for(const r of RECIPE_LIST)if(r.cat===c)g.appendChild(h('option',{value:r.name,text:r.name}));s.appendChild(g);}
  {const g=h('optgroup',{label:'Algorithms'});listOf(specOf(k+'.alg')).forEach((n,i)=>g.appendChild(h('option',{value:'__alg'+i,text:n})));s.appendChild(g);}
  const upd=()=>{if(!alive(s))return false;if(S.p[k+'.eng']===3){s.value='__alg'+(S.p[k+'.alg']|0);return;}if(S.frames[k]){if(!s.querySelector('option[data-user]'))s.insertBefore(h('option',{value:'__user',text:'User wave','data-user':1}),s.firstChild);s.value='__user';}else s.value=S.tabs[k];};
  s.onchange=()=>{if(s.value==='__user')return;if(s.value.startsWith('__alg')){const ai=+s.value.slice(5);setV(k+'.alg',ai);setV(k+'.eng',3);return;}if(S.p[k+'.eng']===3)setV(k+'.eng',0);loadTable(o,s.value);};tableBinds.push(upd);bind(k+'.eng',upd);bind(k+'.alg',upd);upd();return s;}
const tableBinds=[];
function loadTable(o,name){const k='abcdef'[o];S.tabs[k]=name;delete S.frames[k];send({t:'table',o,name,sw:S.p[k+'.sw'],sk:S.p[k+'.sk']});tableCache[k]=null;tableBinds.forEach(f=>f());}
const tableCache={};
function framesOf(k){if(S.frames[k])return S.frames[k];if(!tableCache[k]||tableCache[k].name!==S.tabs[k]){const t=D.makeTable(S.tabs[k],32);tableCache[k]={name:S.tabs[k],fr:t.src};}return tableCache[k].fr;}
const WFS={};
/* the display shows what the oscillator plays: Spec and Smear (spectral), both warps and the unison stack */
const SPC={};function shownFrames(k){const base=framesOf(k),sw=S.p[k+'.sw']||0,sk=S.p[k+'.sk']||0;if(!sw&&!sk)return base;
  const key=(S.frames[k]?'u':S.tabs[k])+'|'+sw.toFixed(3)+'|'+sk.toFixed(3);const c=SPC[k];if(c&&c.key===key&&c.base===base)return c.fr;
  const t=D.WTfromFrames('x','',base.map(f=>Float64Array.from(f.length>2048?f.subarray(0,2048):f))).build(sw,sk);const fr=t.lv[0];SPC[k]={key,base,fr};return fr;}
function warpRead(k,fr,i){const w1=S.p[k+'.w1']|0,a1=S.p[k+'.w1a']||0,w2=S.p[k+'.w2']|0,a2=S.p[k+'.w2a']||0;let q=i/128;if(q>=1)q=.99999;
  if(D.wIsPh(w1)&&a1>0)q=D.wph(w1,a1,q);if(D.wIsPh(w2)&&a2>0)q=D.wph(w2,a2,q);q-=Math.floor(q);let s=fr[Math.floor(q*2047)];
  if(D.wIsAmp(w1)&&a1>0)s=D.wamp(w1,a1,s,q);if(D.wIsAmp(w2)&&a2>0)s=D.wamp(w2,a2,s,q);if(D.wwin)s*=D.wwin(w1,a1,i/128)*D.wwin(w2,a2,i/128);return s;}
function drawWaterfall(c,k){if(S.p[k+'.eng']===3){drawAlg(c,k);return;}if(S.p[k+'.eng']>=9){drawVa(c,k);return;}if(S.p[k+'.eng']===4||S.p[k+'.eng']===8){drawClassic(c,k);return;}if(S.p[k+'.eng']===1||S.p[k+'.eng']===2){drawSmp(c,k);return;}const g=c.g,W=c.W,H=c.H,fr=shownFrames(k),nf=fr.length;g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);
  const t=performance.now()/1000,st=WFS[k]||(WFS[k]={p:S.p[k+'.pos'],l:0,ph:0});
  const pos=S.p[k+'.pos'],live=S.V&&S.V.nv>0&&S.V.pos&&S.V.pos['abcdef'.indexOf(k)]!==undefined;
  const tgt=live?S.V.pos['abcdef'.indexOf(k)]:pos;st.p+=(tgt-st.p)*.22;st.l+=((live?1:0)-st.l)*.08;st.ph+=.02+.05*st.l;
  const fp=Math.max(0,Math.min(1,st.p))*(nf-1),f0=Math.floor(fp),f1=Math.min(nf-1,f0+1),fx=fp-f0;
  const A=H*.2,base=H-6-A-3,rise=H-12-2*A-8,w=W*.78,sx=W*.18,cs=cssv('--selbd'),ca=cssv('--acc'),amp=.5+2.2*st.l,drift=Math.sin(t*.45)*2.5;
  const trace=(wave,ox,oy,ph,a,fam)=>{g.beginPath();for(let i=0;i<=128;i++){const v=wave(i);const x=ox+i/128*w,y=oy-v*A+Math.sin(ph+i*.11)*a+Math.sin(ph*.7-i*.05)*a*.5;i?g.lineTo(x,y):g.moveTo(x,y);}};
  for(let f=nf-1;f>=0;f--){const d=f-fp,near=Math.exp(-d*d/5),ox=8+drift*(f/nf)+(f/nf)*sx,oy=base-(f/nf)*rise;
    trace(i=>warpRead(k,fr[f],i),ox,oy,st.ph*3+f*.4,amp*(.35+near),0);
    g.strokeStyle=cs;g.globalAlpha=Math.min(1,.2+.35*(f/nf)+.55*near*(.5+.5*st.l));g.lineWidth=1;g.stroke();}
  /* the live morphed frame: glows, travels through the stack as the position moves */
  const ox=8+drift*(fp/nf)+(fp/nf)*sx,oy=base-(fp/nf)*rise;
  const wv=i=>warpRead(k,fr[f0],i)*(1-fx)+warpRead(k,fr[f1],i)*fx;
  {const nu=Math.max(1,S.p[k+'.uv']|0),dt=S.p[k+'.ud']||0;if(nu>1&&dt>0){ // unison: the detuned copies drift against each other, drawn as shifted ghosts
    for(let u=0;u<Math.min(nu,8);u++){const sh=(u/(Math.min(nu,8)-1)-.5)*dt*.35*Math.sin(t*.7+u*1.3);trace(i=>wv(((i+sh*128)%128+128)%128),ox,oy,st.ph*3+fp*.4+u,amp,1);g.strokeStyle=ca;g.globalAlpha=.22;g.lineWidth=1;g.stroke();}g.globalAlpha=1;}}
  trace(wv,ox,oy,st.ph*3+fp*.4,amp*1.3,1);g.shadowColor=ca;g.shadowBlur=6+8*st.l;g.strokeStyle=ca;g.globalAlpha=1;g.lineWidth=1.8;g.stroke();g.shadowBlur=0;
  /* a soft light that sweeps along the live trace */
  const sw=((t*(.35+.5*st.l))%1);const sxp=ox+sw*w;g.globalAlpha=.55;const gr=g.createRadialGradient(sxp,oy,0,sxp,oy,16);gr.addColorStop(0,ca);gr.addColorStop(1,'transparent');g.fillStyle=gr;g.fillRect(sxp-16,oy-18,32,36);
  g.globalAlpha=1;g.fillStyle=cssv('--dim');g.font='9px JetBrains Mono,monospace';g.fillText(S.frames[k]?'User wave':S.tabs[k],5,10);
  g.fillText('frame '+(fp+1).toFixed(1)+'/'+nf,W-76,10);}
function drawSmallFrame(c,k){/* live single frame */}
/* engine Algorithm: what the algorithm plays, run with the real engine code (4 cycles at a low note; String and Modal show their decay) */
const ALGC={};
function algWave(k){const a=S.p[k+'.alg']|0,sh=S.p[k+'.ash'],md=S.p[k+'.amd'],key=a+'|'+sh.toFixed(3)+'|'+md.toFixed(3)+(a===7?'|'+S.say[k]:'');if(ALGC[k]&&ALGC[k].key===key)return ALGC[k].w;
  if(a===7){/* Speech: the loudness of the whole text, said once at a low note */const sr=44100,f=sr/256,P=D.spCompile(S.say[k]),V=D.spNew(),w=new Float32Array(512);D.spStart(V,P,P.segA[0],48,0);let n=0;for(let i=0;i<sr*4&&V.i<V.b;i++){const v=Math.abs(D.spTick(V,P,sh,md,f/sr,sr,false));n++;const j=Math.min(511,Math.floor(i/(sr*4)*512));if(v>w[j])w[j]=v;}
    const used=Math.max(1,Math.ceil(n/(sr*4)*512)),o=new Float32Array(512);for(let i=0;i<512;i++)o[i]=w[Math.min(used-1,Math.floor(i*used/512))];let m=1e-9;for(const v of o)m=Math.max(m,v);for(let i=0;i<512;i++)o[i]/=m;o.bars=true;ALGC[k]={key,w:o};return o;}
  const sr=44100,f=sr/256,A=D.algInit(null,48,0),w=new Float32Array(1024);D.algCtl(A,a,sh,md,f,sr);for(let i=0;i<1024;i++)w[i]=D.algTick(A,a,sh,md,f/sr,sr);let m=1e-9;for(const v of w)m=Math.max(m,Math.abs(v));for(let i=0;i<1024;i++)w[i]/=m;ALGC[k]={key,w};return w;}
function drawAlg(c,k){const g=c.g,W=c.W,H=c.H,w=algWave(k),ca=cssv('--acc');g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);
  g.strokeStyle=cssv('--grid');g.globalAlpha=.6;g.beginPath();g.moveTo(0,H/2);g.lineTo(W,H/2);g.stroke();g.globalAlpha=1;
  if(w.bars){g.fillStyle=ca;for(let i=0;i<w.length;i++){const x=6+i/w.length*(W-12),hh=w[i]*(H/2-14);g.fillRect(x,H/2-hh,Math.max(1,(W-12)/w.length),hh*2||1);}g.fillStyle=cssv('--dim');g.font='9px JetBrains Mono,monospace';g.fillText('Speech: '+(S.say[k]||''),5,10);return;}
  g.beginPath();for(let i=0;i<w.length;i++){const x=6+i/(w.length-1)*(W-12),y=H/2-w[i]*(H/2-14);i?g.lineTo(x,y):g.moveTo(x,y);}g.strokeStyle=ca;g.lineWidth=1.5;g.shadowColor=ca;g.shadowBlur=5;g.stroke();g.shadowBlur=0;
  g.fillStyle=cssv('--dim');g.font='9px JetBrains Mono,monospace';g.fillText('Algorithm: '+D.ALG_NAMES[S.p[k+'.alg']|0],5,10);}
/* engine VA Algo: two cycles of the real engine code, kept until a knob moves */
const VAC={};
function vaPars(k){return S.p[k+'.eng']===10?[40+(S.p[k+'.chp']|0),S.p[k+'.cha'],S.p[k+'.chb']]:[S.p[k+'.vat']|0,S.p[k+'.vaa'],S.p[k+'.vab']];}
function vaWave(k){const [al,a,b]=vaPars(k),key=al+'|'+a.toFixed(3)+'|'+b.toFixed(3),C=VAC[k];if(C&&C.key===key)return C.w;const V=new D.VaState(),n=512,w=new Float32Array(n),ph=new Float64Array(16),inc=new Float64Array(16).fill(1/256),g=new Float64Array(16).fill(1);V.start(60,0);V.ctl(al,a,b,1/256,44100);V.ctl(al,a,b,1/256,44100);
  for(let i=0;i<n*2+19;i++){V.run(ph,inc,1,g,g,1,0,44100);if(i>=n+19)w[i-n-19]=V.L;}let m=1;for(let i=0;i<n;i++)m=Math.max(m,Math.abs(w[i]));for(let i=0;i<n;i++)w[i]/=m;VAC[k]={key,w};return w;}
function drawVa(c,k){const g=c.g,W=c.W,H=c.H,w=vaWave(k),ca=cssv('--acc'),al=vaPars(k)[0];g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);
  g.strokeStyle=cssv('--grid');g.globalAlpha=.6;g.beginPath();g.moveTo(0,H/2);g.lineTo(W,H/2);g.stroke();g.globalAlpha=1;
  g.beginPath();for(let i=0;i<w.length;i++){const x=6+i/(w.length-1)*(W-12),y=H/2-w[i]*(H/2-14);i?g.lineTo(x,y):g.moveTo(x,y);}g.strokeStyle=ca;g.lineWidth=1.5;g.shadowColor=ca;g.shadowBlur=5;g.stroke();g.shadowBlur=0;
  g.fillStyle=cssv('--dim');g.font='9px JetBrains Mono,monospace';g.fillText(D.VA_NAMES[al]+(al>=40?' ('+D.CH_CON[al-40]+')':'')+': A '+D.VA_AB[al][0]+', B '+D.VA_AB[al][1],5,10);}
/* engine Classic: two cycles of the wave the oscillator plays (same tables and maths as the engine) */
let CLT=null;
function classicWave(k,n){if(!CLT){const mk=nm=>{const t=D.makeTable(nm,32);t.build(0,0);return t;};CLT={s1:mk('Spectral Waves 1'),s2:mk('Spectral Waves 2'),saw:mk('Sine to Saw')};}
  const sh=S.p[k+'.csh'],pw=S.p[k+'.cpw']/100,wv=Math.max(0,Math.min(63,(S.p[k+'.cwv']|0)-1)),TS=wv<32?CLT.s1:CLT.s2,m=3,rd=(T,f,p)=>{const A=T.lv[m][f],ix=p*2048,i0=ix|0,fq=ix-i0;return A[i0]+(A[i0+1]-A[i0])*fq;},w=new Float32Array(n);
  if(S.p[k+'.eng']===8){const r=1+(S.p[k+'.hsy']||0)*7,sb=S.p[k+'.hsb']||0,gN=1/(1+.5*sb);for(let i=0;i<n;i++){const q=(i/n*2)%1,qq=i/n;w[i]=(rd(CLT.saw,31,(q*r)%1)+sb*rd(CLT.saw,31,qq))*gN;}return w;} // HyperSaw: one saw with its sync and sub, over two cycles
  for(let i=0;i<n;i++){const q=(i/n*2)%1,sw=rd(CLT.saw,31,q);if(sh<=.5){const sp=rd(TS,wv&31,q),x=sh*2;w[i]=sp+(sw-sp)*x*x*x;}else{const q2=(q+pw)%1,pl=(sw-rd(CLT.saw,31,q2))*.5;w[i]=sw+(pl-sw)*(sh-.5)*2;}}return w;}
function drawClassic(c,k){const g=c.g,W=c.W,H=c.H,w=classicWave(k,512),ca=cssv('--acc');g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);
  g.strokeStyle=cssv('--grid');g.globalAlpha=.6;g.beginPath();g.moveTo(0,H/2);g.lineTo(W,H/2);g.stroke();g.globalAlpha=1;
  g.beginPath();for(let i=0;i<w.length;i++){const x=6+i/(w.length-1)*(W-12),y=H/2-w[i]*(H/2-14);i?g.lineTo(x,y):g.moveTo(x,y);}g.strokeStyle=ca;g.lineWidth=1.5;g.shadowColor=ca;g.shadowBlur=5;g.stroke();g.shadowBlur=0;
  const sh=S.p[k+'.csh'];g.fillStyle=cssv('--dim');g.font='9px JetBrains Mono,monospace';if(S.p[k+'.eng']===8){g.fillText('HyperSaw: sync '+Math.round((S.p[k+'.hsy']||0)*100)+'%, sub '+Math.round((S.p[k+'.hsb']||0)*100)+'%',5,10);return;}g.fillText('Classic: '+(sh<.02?'wave '+(S.p[k+'.cwv']|0):sh<.48?'wave '+(S.p[k+'.cwv']|0)+' to saw':sh<=.52?'saw':sh>.98?'pulse '+Math.round(S.p[k+'.cpw'])+'%':'saw to pulse '+Math.round(S.p[k+'.cpw'])+'%'),5,10);}
function oscPanel(o){const k='abcdef'[o],p=k+'.';
  const disp=cv(476,112);disp.dataset.osc=k;
  const L=(arr)=>h('div',{class:'row',style:'gap:2px'},arr.map(x=>knob(p+x[0],{sm:true,label:x[1]})));
  const kn=(x)=>knob(p+x[0],{sm:true,label:x[1]});
  const stepSel=(key)=>{const e=sel(key);e.style.width='70px';const mk=(t,d,tip)=>h('button',{class:'btn sm stp',text:t,'data-tip':tip,onclick:()=>{const n=listOf(specOf(key)).length;setV(key,(getV(key)+d+n)%n);}});return h('div',{class:'row',style:'gap:1px;align-items:center;flex:none'},[mk('<',-1,'Previous warp mode.'),e,mk('>',1,'Next warp mode.')]);};
  const tsel=tableSelect(o);tsel.style.width='92px';
  // compact layout: each segment = a header line (menus or caption) right above its knobs; no boxes
  const SG=(head,ks,slots,cls,sw)=>h('div',{class:'sg'+(cls?' '+cls:''),style:'width:'+(slots*(sw||48))+'px'},[h('div',{class:'sgh'},head.map(x=>typeof x==='string'?h('span',{class:'cap gc',text:x}):x)),h('div',{class:'row',style:'gap:0'},ks.map(kn))]);
  const msel=(key,w,o)=>{const e=sel(key,o);e.style.width=w+'px';return e;};
  const engSel=selStep(p+'eng',86);engSel.classList.add('engsel');
  const tbar=h('div',{class:'row',style:'gap:1px;align-items:center;flex:none'},[tsel,h('button',{class:'btn sm stp',text:'<','data-tip':'Previous wavetable.',onclick:()=>stepTable(o,-1)}),h('button',{class:'btn sm stp',text:'>','data-tip':'Next wavetable.',onclick:()=>stepTable(o,1)})]);
  const C1=(key,w,kk,lab,o2)=>h('div',{class:'sg sgc',style:'width:'+w+'px'},[h('div',{class:'sgh'},[w>=80?selStep(key,w-38,o2):msel(key,w-4,o2)]),h('div',{class:'row',style:'gap:0;justify-content:center'},[kn([kk,lab])])]); // one menu with its own knob right under it
  const wtHead=h('span',{style:'display:contents'},[tbar]);const wtRow=h('div',{class:'sgrow'},[SG([wtHead],[['pos','Wave Pos'],['sw','Spec'],['sk','Smear']],3),C1(p+'w1',90,'w1a','Warp 1'),C1(p+'w2',90,'w2a','Warp 2')]);
  const hsRow=h('div',{class:'sgrow',style:'display:none'},[SG(['HyperSaw'],[['hsy','Sync'],['hsb','Sub']],2,'',51)]); // HyperSaw engine: Voices and Detune in the unison row set the saws
  const vaRow=h('div',{class:'sgrow',style:'display:none'},[SG([selStep(p+'vat',132)],[['vaa','A'],['vab','B']],3,'',60)]); // VA Algo engine
  const chRow=h('div',{class:'sgrow',style:'display:none'},[SG([selStep(p+'chp',118)],[['cha','A'],['chb','B']],3,'',60),C1(p+'chr',74,'chs','Arp spd')]); // Retro Chip engine
  const pwHead=h('span',{style:'display:contents'});const pwRow=h('div',{class:'sgrow',style:'display:none'},[SG([pwHead],[['pos','Wave Pos'],['cpw','Pulse W'],['sk','Smear']],3),C1(p+'w1',90,'w1a','Warp 1'),C1(p+'w2',90,'w2a','Warp 2')]); // Wavetable PWM: Pulse width in place of Spectral
  const algHead=h('span',{style:'display:contents'}),sayBtn=h('button',{class:'btn sm saytxt',id:'saytxt-'+k,style:'width:140px;overflow:hidden;white-space:nowrap;text-overflow:ellipsis;text-align:left','data-tip':'Speech: the words this oscillator says. Click to type. Plain English works; for an exact sound type ARPAbet in brackets, like [HH AX L OW]. Commas and full stops make short pauses.',onclick:()=>sayPop(k,sayBtn)}),
    sayG=h('div',{class:'sg','data-tip':'Speech: what it says and how the keys step through it.'},[h('div',{class:'sgh'},[h('span',{class:'cap gc',text:'Speech'})]),h('div',{class:'col',style:'gap:3px;margin-top:4px'},[sayBtn,h('div',{class:'row',style:'gap:4px'},[msel(p+'spm',96),msel(p+'spr',80)])])]),
    algRow=h('div',{class:'sgrow',style:'display:none'},[SG([algHead],[['ash','Shape'],['amd','Mod']],3),sayG]);
  const sayUpd=()=>{if(!alive(sayBtn))return false;sayBtn.textContent='Say: '+(S.say[k]||'');sayG.style.display=(S.p[p+'alg']|0)===7?'':'none';};bind(p+'alg',sayUpd);sayBinds.push(sayUpd);sayUpd();
  const kt=tog(p+'skt','Key');kt.style.flex='none';
  const smpRow=h('div',{class:'sgrow',style:'display:none'},[SG([smpSel(o,124),msel(p+'sloop',74),msel(p+'sch',66),kt],[['sroot','Root'],['sst','Start'],['sen','End'],['sls','L.start'],['sle','L.end'],['sxf','X-fade']],6,'',51)]);
  const grnRow=h('div',{class:'sgrow',style:'display:none'},[SG([smpSel(o,124)],[['sroot','Root'],['gp','G.pos'],['gs','G.size'],['gd','Dens.'],['gj','Jitter']],5,'',51)]);
  const clsRow=h('div',{class:'sgrow',style:'display:none'},[SG(['Classic'],[['csh','Shape'],['cwv','Wave'],['cpw','Pulse W']],3,'',51)]);
  const gtHead=h('span',{style:'display:contents'}),gtRow=h('div',{class:'sgrow',style:'display:none'},[SG([gtHead],[['pos','Wave Pos'],['gfs','Formant'],['gip','Interp']],3),SG([msel(p+'gtm',72)],[['gsp','Spread'],['gld','L.detune']],2,'',46)]);
  const engUpd=()=>{if(!alive(wtRow))return false;const e=S.p[p+'eng'];wtRow.style.display=e===0?'':'none';pwRow.style.display=e===7?'':'none';hsRow.style.display=e===8?'':'none';vaRow.style.display=e===9?'':'none';chRow.style.display=e===10?'':'none';smpRow.style.display=e===1?'':'none';grnRow.style.display=e===2?'':'none';algRow.style.display=e===3?'':'none';clsRow.style.display=e===4?'':'none';gtRow.style.display=e===5||e===6?'':'none';const hd=e===3?algHead:e===5||e===6?gtHead:e===7?pwHead:wtHead;if(tbar.parentNode!==hd)hd.insertBefore(tbar,hd.firstChild);};bind(p+'eng',engUpd);engUpd();
  const semiStep=d=>h('button',{class:'btn sm stp',text:d<0?'<':'>','data-tip':(d<0?'Down':'Up')+' one octave (12 semitones). Tip: hold Ctrl, Cmd or Alt while dragging or scrolling the Semi knob to do the same.',onclick:()=>{const sp=specOf(p+'semi');setV(p+'semi',clamp(S.p[p+'semi']+12*d,sp.min,sp.max));}});
  const pitchSG=h('div',{class:'sg',style:'width:188px'},[h('div',{class:'sgh'},[h('span',{class:'cap gc',text:'Pitch'})]),h('div',{class:'row',style:'gap:0;align-items:flex-start'},[h('span',{style:'margin-top:10px'},[semiStep(-1)]),knob(p+'semi',{sm:true,label:'Semi',coarse:true}),h('span',{style:'margin-top:10px'},[semiStep(1)]),kn(['fine','Fine']),kn(['pit','Pitch'])])]);
  const pn=panel(null,[
    h('div',{class:'row',style:'align-items:center'},[oscPower(p+'on'),h('h3',{text:'OSC',style:'margin:0;font-size:14px'}),oscSwitch(o%3),engSel,h('span',{class:'sp'}),h('span',{class:'cap',text:'Vintage'}),(()=>{const e=sel(p+'vin');e.style.width='70px';e.classList.add('vinsel');return e;})(),h('span',{class:'cap',text:'To'}),sel(p+'rt')]),
    disp,
    h('div',{class:'row',style:'gap:0;align-items:flex-start'},[h('div',{class:'col',style:'gap:0'},[wtRow,pwRow,hsRow,vaRow,chRow,smpRow,grnRow,algRow,clsRow,gtRow]),C1(p+'mm',74,'ma','Mod amt'),C1(p+'ms',78,'fb','Fdbk',{prefix:'by '})]),
    h('div',{class:'sgrow'},[SG(['Unison',selStep(p+'us',72)],[['uv','Voices'],['ud','Detune'],['ub','Blend'],['usp','Spread']],4,'',47),
      h('div',{class:'sg',style:'width:98px','data-tip':'Wave travel: the wavetable position moves by itself with each note (Loop, Once or Ping-pong), at the Rate or locked to the tempo.'},[h('div',{class:'sgh'},[h('span',{class:'cap gc',text:'Travel'})]),
        h('div',{class:'row',style:'gap:2px;align-items:flex-start'},[kn(['trr','Rate']),h('div',{class:'col',style:'gap:2px;margin-top:0'},[msel(p+'tr',50),msel(p+'trs',50),h('button',{class:'btn sm wenvb',text:'Env','data-tip':'Opens the 6 point wave envelope of this oscillator. Set Travel to Env Once or Env Loop to use it: drag the points up and down to set the wave position at each step.',onclick:e=>waveEnvPop(p,e.currentTarget)})])])]),pitchSG]),
    h('div',{class:'sgrow tight'},[SG(['Start',(()=>{const t=seg(p+'frn',{short:['Trig','Free']});t.classList.add('tight','tiny');return t;})()],[['ph','Phase'],['rnd','Rand']],2,'',47),SG(['Dive'],[['dv','Dive'],['dt','Time']],2,'',47),SG(['Analog'],[['anl','Analog']],1,'',47),SG(['Atk',selStep(p+'ck',64)],[['ckl','Level'],['ckh','Low cut'],['ckt','High cut']],3,'',47),h('span',{class:'sp'}),SG(['Out',msel(p+'env',62)],[['lvl','Level'],['pan','Pan']],2,'',47)])],'flex:1;min-width:0');
  const mmUpd=()=>{if(!alive(pn))return false;const m=S.p[p+'mm'],ka=pn.querySelector('[data-p="'+p+'ma"]');if(ka){const l=ka.querySelector('.l');if(l)l.textContent=['Mod amt','FM amt','AM amt','Ring amt'][m]||'Mod amt';}};bind(p+'mm',mmUpd);setTimeout(mmUpd,0);
  const ckUpd=()=>{if(!alive(pn))return false;const on=S.p[p+'ck']>0;for(const k of ['ckl','ckh','ckt']){const e=pn.querySelector('[data-p="'+p+k+'"]');if(e)e.style.opacity=on?1:.4;}};bind(p+'ck',ckUpd);setTimeout(ckUpd,0);
  /* controls that do nothing with the chosen engine, style or mod type are dimmed, and their info bubble says why */
  const useUpd=()=>{if(!alive(pn))return false;const e=S.p[p+'eng'],us=S.p[p+'us'],m=S.p[p+'mm'],uni=!(e===2||e===3||e===5||e===6),sm=us===1||us===2||us===6,fmNo=(m===1||m===4)&&(e===2||e===3),mo=m>0&&!fmNo,fbOk=e===0||e===4||e>=7;
    const set=(k,ok,why)=>{for(const el of pn.querySelectorAll('[data-p="'+p+k+'"]')){el.style.opacity=ok?1:.35;if(el.dataset.tip0===undefined)el.dataset.tip0=el.dataset.tip||'';el.dataset.tip=ok?el.dataset.tip0:why+' '+el.dataset.tip0;}};
    for(const k of ['uv','ud','us','usp'])set(k,uni,'Not used by this engine: it plays one voice per note. Use Stack for more.');
    set('ub',uni&&sm,uni?'Blend works in the Supersaw, JP Super and HyperSaw styles only.':'Not used by this engine.');{const kb=pn.querySelector('[data-p="'+p+'ub"]'),l=kb&&kb.querySelector('.l');if(l)l.textContent=sm?'Side mix':'Blend';}
    set('ma',mo,fmNo?'FM does nothing on this engine: use AM or Ring mod.':'Pick a Mod type first.');set('ms',mo,'Pick a Mod type first.');set('fb',fbOk,'Not used by this engine.');};
  for(const k of ['eng','us','mm'])bind(p+k,useUpd);setTimeout(useUpd,0);
  smpDropTarget(pn,o);smpDispMouse(disp,k);
  const offUpd=()=>{if(!alive(pn))return false;pn.classList.toggle('oscoff',!S.p[p+'on']);};bind(p+'on',offUpd);offUpd();
  pn.dataset.zoom='Osc '+'ABC'[o%3];{const zb=zoomBtn(()=>'Osc '+'ABC'[o%3]);zb.classList.add('zbo');pn.appendChild(zb);}
  return pn;}
const oscPg=[0,0,0],oscWrap=[];
function oscSwitch(slot){const L='abcdef',sw=h('div',{class:'seg oscsw','data-tip':'Each oscillator slot has two pages. Switch between OSC '+L[slot].toUpperCase()+' and OSC '+L[slot+3].toUpperCase()+'. A dot means the other page is on.'});
  [0,1].forEach(pgi=>{const k=L[slot+3*pgi];const b=h('b',{text:k.toUpperCase(),onclick:()=>setOscPg(slot,pgi)});sw.appendChild(b);
    bind(k+'.on',()=>{if(!alive(b))return false;const cur=oscPg[slot];b.classList.toggle('lit',!!S.p[k+'.on']&&cur!==pgi);});});
  const upd=()=>{if(!alive(sw))return false;$$('b',sw).forEach((b,i)=>{b.classList.toggle('on',i===oscPg[slot]);b.classList.toggle('lit',!!S.p[L[slot+3*i]+'.on']&&i!==oscPg[slot]);});};
  sw._upd=upd;(oscSwitch.all=oscSwitch.all||[]).push(sw);upd();return sw;}
function setOscPg(slot,pgi){oscPg[slot]=pgi;if(oscWrap[slot])[...oscWrap[slot].children].forEach((c,i)=>c.style.display=i===pgi?'':'none');(oscSwitch.all||[]).forEach(w=>w._upd&&w._upd());}
function oscPair(slot){const w=h('div',{class:'col',style:'gap:0;flex:1;min-width:0'},[oscPanel(slot),oscPanel(slot+3)]);oscWrap[slot]=w;w.children[1].style.display='none';return w;}
function stepTable(o,d){const k='abcdef'[o];if(S.p[k+'.eng']===3){const n=listOf(specOf(k+'.alg')).length;setV(k+'.alg',((S.p[k+'.alg']|0)+d+n)%n);return;}const i=RECIPE_LIST.findIndex(r=>r.name===S.tabs[k]);loadTable(o,RECIPE_LIST[(i+d+RECIPE_LIST.length)%RECIPE_LIST.length].name);}
/* envelope preview using the real envelope code */
function envPoints(o,w){const a=o.a,hd=o.h||0,d=o.d,sv=o.s,r=o.r,ca=o.ca||0,c=o.c===undefined?-.4:o.c,bs=o.tb?(x=>D.bsnap(x,S.p.bpm)):(x=>x);
  const A=bs(a),Hh=bs(hd),Dd=bs(d),Rr=bs(r);
  const ea=Math.min(A,4000),ed=Math.min(Dd,4000),er=Math.min(Rr,4000),eh=Math.min(Hh,2000),sus=Math.max(120,(ea+eh+ed)*.35),T=o.T||(ea+eh+ed+sus+er);const e=new D.Env();e.an=o.em|0;e.on();const out=[];let off=false;
  for(let i=0;i<w;i++){const t=i/(w-1)*T;if(!off&&t>=ea+eh+ed+sus){e.off();off=true;}out.push(e.tick(T/w/1000,A,Hh,Dd,sv,Rr,ca,c));}
  out.T=T;out.seg=[ea,ea+eh,ea+eh+ed,ea+eh+ed+sus,ea+eh+ed+sus+er];return out;}
function envOf(pre){const g=k=>S.p[pre+k];return {a:g('a'),h:g('h'),d:g('d'),s:g('s'),r:g('r'),ca:g('ca'),c:g('c'),tb:g('tb')|0,em:g('em')|0};}
const fmtMs=ms=>ms>=1000?(ms/1000).toFixed(ms>=10000?0:2)+' s':ms<10?ms.toFixed(1)+' ms':Math.round(ms)+' ms';
const fmtBeat=ms=>{const q=60000/Math.max(20,S.p.bpm||120)/16,u=Math.round(ms/q);if(u<=0)return '0';if(u%64===0)return (u/64)+(u===64?' bar':' bars');let n=u,d=64;while(n%2===0&&d>1){n/=2;d/=2;}return n+'/'+d;}; // note value of a time: 1/64 steps, shown as a fraction of a bar
const dbOf=v=>v<=0.0001?'-inf':(20*Math.log10(v)).toFixed(1)+' dB';
/* ADSR display, Serum style: time grid with labels, nodes you can drag (attack peak, decay end and sustain level, release end), values row on top */
function drawEnv(cvs,o,live){const g=cvs.g,W=cvs.W,H=cvs.H,big=H>=40,PT=big?16:3,PB=big?11:3;g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);
  const pts=envPoints(o,W),T=pts.T,Y=v=>H-PB-v*(H-PB-PT),X=ms=>ms/T*(W-1);cvs.T=T;
  g.strokeStyle=cssv('--grid');g.lineWidth=1;for(let i=0;i<=4;i++){g.globalAlpha=i===0||i===4?.6:.3;const y=Math.round(Y(i/4))+.5;g.beginPath();g.moveTo(0,y);g.lineTo(W,y);g.stroke();}
  if(o.tb){const q=60000/Math.max(20,S.p.bpm||120)/4;let st=q;while(T/st>16)st*=2;for(let t=st,k=1;t<T;t+=st,k++){g.globalAlpha=(t/(q*4))%1<1e-6?.75:.3;const x=Math.round(X(t))+.5;g.beginPath();g.moveTo(x,PT);g.lineTo(x,H-PB);g.stroke();}}
  else{const C=[1,2,5,10,20,50,100,200,500,1000,2000,5000,10000];let st=C[C.length-1];for(const c of C)if(T/c<=7){st=c;break;}
    for(let t=st;t<T;t+=st){g.globalAlpha=.35;const x=Math.round(X(t))+.5;g.beginPath();g.moveTo(x,PT);g.lineTo(x,H-PB);g.stroke();if(big){g.globalAlpha=.9;g.fillStyle=cssv('--dim');g.font='8px JetBrains Mono,monospace';g.fillText(fmtMs(t).replace(' ',''),x+2,H-2);}}}
  g.globalAlpha=1;
  g.beginPath();g.moveTo(1,Y(0));pts.forEach((v,i)=>{g.lineTo(Math.max(1,i),Y(v));});g.strokeStyle=cssv('--acc4'); // starts at the floor, so a short attack shows as a straight vertical lineg.lineWidth=2;g.stroke();
  g.lineTo(W,H-PB);g.lineTo(0,H-PB);g.fillStyle=cssv('--acc4');g.globalAlpha=.12;g.fill();g.globalAlpha=1;
  const sg=pts.seg,nodes=[{k:'a',x:X(sg[0]),y:Y(1)},{k:'d',x:X(sg[2]),y:Y(o.s)},{k:'r',x:X(sg[4]),y:Y(0)}];cvs.nodes=nodes;
  if(big)nodes.forEach(n=>{g.beginPath();g.arc(n.x,n.y,cvs.hov===n.k?5:3.5,0,7);g.fillStyle=cvs.hov===n.k?cssv('--acc'):cssv('--text');g.fill();g.strokeStyle='#000';g.lineWidth=1;g.stroke();});
  if(big){const bs=o.tb?(x=>D.bsnap(x,S.p.bpm)):(x=>x),f=o.tb?fmtBeat:fmtMs;g.font='8.5px JetBrains Mono,monospace';g.fillStyle=cssv('--text');
    const txt='A '+f(bs(o.a))+'  H '+f(bs(o.h||0))+'  D '+f(bs(o.d))+'  S '+dbOf(o.s)+'  R '+f(bs(o.r));g.fillText(txt.replace(/ ms/g,'ms').replace(/ dB/g,'dB'),3,10);}
  if(live!==undefined&&live>0){g.fillStyle=cssv('--m1');g.fillRect(2,Y(live),W-4,1);}}
/* drag the ADSR nodes: attack peak sets Att, the decay node sets Dec (left/right) and Sus (up/down), the release end sets Rel */
function envDrag(cvs,pre){let dr=null,T0=0;const pos=e=>{const r=cvs.getBoundingClientRect();return [(e.clientX-r.left)*cvs.W/r.width,(e.clientY-r.top)*cvs.H/r.height];};
  const near=e=>{const [x,y]=pos(e);let b=null,bd=10;for(const n of cvs.nodes||[]){const d=Math.hypot(n.x-x,n.y-y);if(d<bd){bd=d;b=n.k;}}return b;};
  cvs.addEventListener('pointermove',e=>{if(!dr){const k=near(e);if(k!==cvs.hov){cvs.hov=k;cvs.style.cursor=k?'move':'';cvs.draw&&cvs.draw();}return;}
    const [x,y]=pos(e),ms=Math.max(0,x/(cvs.W-1)*T0),o=envOf(pre),H=cvs.H,lv=clamp((H-11-y)/(H-28),0,1),sp=k=>specOf(pre+k),cl=(k,v)=>clamp(v,sp(k).min,sp(k).max);
    if(dr==='a')setV(pre+'a',cl('a',ms));
    else if(dr==='d'){setV(pre+'d',cl('d',ms-o.a-(o.h||0)));setV(pre+'s',lv);}
    else if(dr==='r'){const sg=envPoints(Object.assign({},o,{T:T0}),4).seg;setV(pre+'r',cl('r',ms-sg[3]));}});
  cvs.addEventListener('pointerdown',e=>{const k=near(e);if(!k)return;dr=k;T0=cvs.T||1000;cvs.setPointerCapture(e.pointerId);e.preventDefault();});
  const up=()=>{dr=null;};cvs.addEventListener('pointerup',up);cvs.addEventListener('pointercancel',up);
  cvs.addEventListener('pointerleave',()=>{if(!dr&&cvs.hov){cvs.hov=null;cvs.draw&&cvs.draw();}});
  cvs.dataset.tip='Drag the dots: the top dot sets the attack time, the middle dot sets decay (left and right) and sustain (up and down), the last dot sets the release. Values show on top; ms or BPM below the knobs.';}
const SRCK=['a','b','c','sub','nz','d','e','f'],SRCSHOW=['a','b','c','d','e','f','sub','nz'],SRCLBL={a:'A',b:'B',c:'C',d:'D',e:'E',f:'F',sub:'Sub',nz:'Noise'};
function sourceEnvPanel(){let cur='sub';const ed=cv(146,54),sv=h('div',{class:'seg'}),body=h('div',{class:'col'});
  const build=()=>{body.innerHTML='';body.append(h('div',{class:'row'},[ed,h('div',{class:'col',style:'gap:3px'},[tog(cur+'.eo','Own envelope'),h('span',{class:'cap',style:'max-width:150px;white-space:normal;text-transform:none',text:'Off: follows Env 1. On: this source has its own attack and tail.'})])]),knobs([cur+'.ea',cur+'.ed',cur+'.es',cur+'.er'],{sm:true}));
    $$('b',sv).forEach((b,i)=>b.classList.toggle('on',SRCSHOW[i]===cur));};
  SRCSHOW.forEach(x=>sv.appendChild(h('b',{text:SRCLBL[x],onclick:()=>{cur=x;build();}})));
  ed.draw=()=>drawEnv(ed,{a:S.p[cur+'.ea'],d:S.p[cur+'.ed'],s:S.p[cur+'.es'],r:S.p[cur+'.er'],h:0,ca:0,c:-.4},S.V&&S.V.sen?S.V.sen[SRCK.indexOf(cur)]:undefined);
  build();animators.push({draw:()=>{if(S.page==='mod')ed.draw();}});return panel('SOURCE ENVELOPES',[sv,body],'width:316px');}
const animators=[];
/* a menu with < and > beside it to step through its items quickly */
function selStep(key,w,o){const e=sel(key,o);if(w)e.style.width=w+'px';const n=()=>listOf(specOf(key)).length,mk=(t,d)=>h('button',{class:'btn sm stp',text:t,'data-p':key,'data-tip':(d<0?'Previous':'Next')+': '+(specOf(key).l||key)+'.',onclick:()=>setV(key,(getV(key)+d+n())%n())});
  return h('div',{class:'row',style:'gap:1px;align-items:center;flex:none'},[mk('<',-1),e,mk('>',1)]);}
/* FILTER module on the Sound page: pick filter 1, 2 or 3 to edit (filter 3 comes after 1 and 2), ALL moves the same knob on every filter at once.
   Every filter also has an extra high-pass and low-pass with 6 to 96 dB slopes, whatever its type. */
S.fsel=S.fsel||1;S.flink=S.flink||false;
/* sub display: the real sub wave code, 1.5 cycles */
function drawSubWave(c){const g=c.g,W=c.W,H=c.H;g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);g.strokeStyle=cssv('--grid');g.lineWidth=1;g.beginPath();g.moveTo(0,H/2+.5);g.lineTo(W,H/2+.5);g.stroke();
  const p=S.p,w=p['s.sw']|0,pw=w===2?.5:p['s.spw'],th=p['s.sth']||0,dr=p['s.sdr']||0,ph=p['s.sph']||0,on=!!p['s.sub'];g.beginPath();
  for(let x=0;x<W;x++){const q=x/W*1.5;let v=D.subWave(w,(q+ph+4)%1,.004,pw);if(th>.001){const gg=th*.7;v=(v+gg*D.subWave(w,(q*1.004+ph+4)%1,.004,pw))/(1+gg);}if(dr>.001){const k=1+dr*6;v=Math.tanh(v*k)/Math.tanh(k);}const y=H/2+4-v*(H/2-9);x?g.lineTo(x,y):g.moveTo(x,y);}
  g.strokeStyle=on?cssv('--acc'):cssv('--dim');g.lineWidth=2;g.stroke();g.fillStyle=cssv('--dim');g.font='9px JetBrains Mono,monospace';g.fillText(listOf(specOf('s.sw'))[w]+(on?'':'  (off)'),4,10);}
/* noise display: a short stretch from the real noise code with its HP, LP and tone */
function drawNoise(c){const g=c.g,W=c.W,H=c.H,sr=48000;g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);g.strokeStyle=cssv('--grid');g.lineWidth=1;g.beginPath();g.moveTo(0,H/2+.5);g.lineTo(W,H/2+.5);g.stroke();
  const p=S.p,nt=p['s.nt']|0,nlp=p['s.nlp'],nhp=p['s.nhp'],nf=Math.min(.45,(p['s.ntn']>0?1200:1000)/sr),TAU=Math.PI*2;
  const pcs={nd:p['s.nd']||0,nrp:sr/Math.max(1,p['s.nr']||4000),lpc:nlp>=19000?0:1-Math.exp(-TAU*nlp/sr),hpc:nhp<=25?0:1-Math.exp(-TAU*nhp/sr),ntn:p['s.ntn']||0,ng:2*Math.sin(Math.PI*nf),tc:.25/Math.sqrt(Math.max(1e-5,2*Math.sin(Math.PI*nf)*.04)),g1:.7,sw:.7,rp:.5};
  const St={a:0,b:0,c:0,pw:0,pd:0,sh:0,cnt:0,gp:0,lp1:0,lp2:0,hp1:0,hp2:0,v1:0,v2:0,lg:.4,en:0,lf:1,sg:1,th:0,bf:0,bp:0,be:0},N=W*24,buf=new Float32Array(N);let pk=1e-6;for(let i=0;i<2000;i++)D.Voice.prototype.nzGen(St,nt,pcs,sr);for(let i=0;i<N;i++){buf[i]=D.Voice.prototype.nzGen(St,nt,pcs,sr);pk=Math.max(pk,Math.abs(buf[i]));}
  const sc=(H/2-4)/Math.max(.25,pk);g.fillStyle=p['s.nz']?cssv('--acc2'):cssv('--dim');for(let x=0;x<W;x++){let lo=1e9,hi=-1e9;for(let j=0;j<24;j++){const v=buf[x*24+j];if(v<lo)lo=v;if(v>hi)hi=v;}g.globalAlpha=.85;g.fillRect(x,H/2-hi*sc,1,Math.max(1,(hi-lo)*sc));}g.globalAlpha=1;
  g.fillStyle=cssv('--dim');g.font='9px JetBrains Mono,monospace';const nzl=listOf(specOf('s.nt'))[nt]+(p['s.nz']?'':'  (off)');g.fillStyle=cssv('--disp');g.globalAlpha=.8;g.fillRect(1,1,g.measureText(nzl).width+7,fsPx(9)+3);g.globalAlpha=1;g.fillStyle=cssv('--text');g.fillText(nzl,4,fsPx(9)+.5);}
function filterStrip(){const wrap=h('div',{class:'col',style:'gap:4px'});
  const c=cv(452,50);c.dataset.fmod='1';c.dataset.tip='The filter you are editing (bright) and the other two (faint), measured from the real filter code with the extra high-pass and low-pass. Drag left and right to move the cutoff.';
  let drag=false;const fromPtr=e=>{const r=c.getBoundingClientRect(),x=(e.clientX-r.left)/r.width*c.W;if(S.fsel<=3)setV('f'+S.fsel+'.cut',20*Math.pow(1000,clamp((x-24)/(c.W-24),0,1)));};
  c.addEventListener('pointerdown',e=>{drag=true;c.setPointerCapture(e.pointerId);fromPtr(e);});c.addEventListener('pointermove',e=>{if(drag)fromPtr(e);});c.addEventListener('pointerup',()=>drag=false);
  c.draw=()=>{drawFilterMod(c);};
  const tabs=h('div',{class:'seg ftabs','data-tip':'Which filter the knobs below edit. Filter 3 always comes after filters 1 and 2.'},[1,2,3,4].map(n=>h('b',{text:n===4?'R':String(n),'data-tip':n===4?'Routing and saturation: the saturation stage after filter 1, the filter balance, and quick setups (Serial 4, Serial 6, Parallel 4, Split).':'',onclick:()=>{S.fsel=n;build();}})));
  const link=h('button',{class:'btn sm flink'+(S.flink?' on':''),text:'ALL','data-tip':'All filters at once: turning a knob here moves the same knob on filters 1, 2 and 3 together (cutoffs keep their distance).',onclick:()=>{S.flink=!S.flink;link.classList.toggle('on',S.flink);}});
  const body=h('div',{class:'col',style:'gap:2px'}),typeBox=h('div',{class:'row',style:'flex:none'});
  const build=()=>{$$('b',tabs).forEach((b,i)=>b.classList.toggle('on',i+1===S.fsel));body.innerHTML='';const k='f'+S.fsel+'.';
    if(S.fsel===4){typeBox.innerHTML='';typeBox.append(selStep('fsat',128));
      const su=(t,tip,fn)=>h('button',{class:'btn sm fsetup',text:t,'data-tip':tip,onclick:()=>{fn();toast(t+' set up');}}),rts=v=>{for(const o of 'abcdef')setV(o+'.rt',v);setV('s.srt',v);setV('s.rt',v);};
      body.append(h('div',{class:'row',style:'gap:6px;align-items:flex-start'},[knob('fsd',{sm:true,label:'Sat drive'}),knob('fbal',{sm:true,label:'Balance'}),
        h('div',{class:'col',style:'gap:3px;margin-left:6px'},[h('span',{class:'cap',text:'Quick setup'}),h('div',{class:'row',style:'gap:3px'},[
          su('Serial 4','Filter 1 and filter 2 in series, 12 dB each (4 poles in all). Every source goes through both.',()=>{setV('frt',0);setV('f1.type',2);setV('f2.type',2);rts(3);}),
          su('Serial 6','Filter 1 at 24 dB into filter 2 at 12 dB (6 poles in all). Every source goes through both.',()=>{setV('frt',0);setV('f1.type',3);setV('f2.type',2);rts(3);}),
          su('Parallel 4','Filter 1 and filter 2 side by side, 12 dB each; Balance blends them. Every source goes through both.',()=>{setV('frt',1);setV('f1.type',2);setV('f2.type',2);rts(3);}),
          su('Split','OSC A and the sub go to filter 1; OSC B to F and the noise go to filter 2. Filter types stay as they are.',()=>{setV('frt',1);for(const o of 'abcdef')setV(o+'.rt',o==='a'?1:2);setV('s.srt',1);setV('s.rt',2);})])])]),
        h('span',{class:'cap',style:'white-space:normal;text-transform:none;line-height:1.3',text:'Saturation sits right after filter 1. Balance: Parallel blends filter 1 and 2; Serial lets more of filter 1 alone through when turned left.'}));return;}
    const es=sel(k+'es');es.style.width='84px';es.dataset.tip='Which envelope moves this filter (Env amount knob sets how far).';es.addEventListener('change',()=>{const v=S.p[k+'es'];if(v>=1&&bank_set)bank_set(v);updHandles();});
    typeBox.innerHTML='';typeBox.append(selStep(k+'type',128,{groups:filterGroups()}));
    const cutK=x=>knob(k+x,{sm:true,label:x==='hpf'?'HP cut':'LP cut'}),slope=x=>{const e=sel(k+x);e.style.width='62px';return e;};
    body.append(h('div',{class:'row',style:'gap:1px;align-items:flex-start;justify-content:space-between'},[['cut','Cutoff'],['res','Reso'],['env','Env'],['drv','Drive'],['kt','Key'],['sh','Shape'],['mix','Mix']].map(x=>knob(k+x[0],{sm:true,label:x[1]}))),
      h('div',{class:'row fcuts',style:'gap:4px;align-items:center;justify-content:space-between'},[h('div',{class:'col',style:'gap:2px'},[es,(()=>{const d=sel(k+'dm');d.style.width='84px';return d;})()]),cutK('hpf'),slope('hps'),cutK('lpf'),slope('lps'),tog(k+'rc','Res comp')]));};
  build();
  wrap.append(h('div',{class:'row',style:'align-items:center;gap:5px'},[tabs,link,(()=>{const e=sel('flm');e.style.width='82px';e.classList.add('flmsel');return e;})(),typeBox,h('span',{class:'sp'}),seg('frt',{short:['Ser','Par']})]),c,body);
  animators.push({draw:()=>{if(S.page==='sound'&&c.offsetParent)c.draw();}});
  return panel('FILTER',[wrap],'width:470px');}
function filterRespFull(fi,W){const k='f'+fi+'.';if(!S.p[k+'type']&&!S.p[k+'hps']&&!S.p[k+'lps'])return null;
  const key=['full',fi,S.p[k+'type'],S.p[k+'cut'].toFixed(1),S.p[k+'res'].toFixed(3),S.p[k+'sh'].toFixed(2),S.p[k+'hpf'].toFixed(1),S.p[k+'hps'],S.p[k+'lpf'].toFixed(1),S.p[k+'lps'],W].join('|');if(fresp.has(key))return fresp.get(key);
  const sr=44100,N=16384,f=new D.VFilt();f.set(S.p[k+'type'],S.p[k+'cut'],S.p[k+'res'],0,1,sr,S.p[k+'sh'],0);f.cuts(S.p[k+'hpf'],S.p[k+'hps'],S.p[k+'lpf'],S.p[k+'lps'],sr);
  const x=new Float64Array(N),im=new Float64Array(N),o=[0,0];for(let i=0;i<N;i++){f.proc(i===0?.01:0,0,o);x[i]=o[0]*100;}D.fft(x,im);const out=[];
  for(let i=0;i<W;i++){const fr=20*Math.pow(1000,i/(W-1)),b=fr/sr*N,b0=Math.floor(b),t=b-b0,a=Math.hypot(x[b0],im[b0])*(1-t)+Math.hypot(x[b0+1],im[b0+1])*t;out.push(20*Math.log10(a+1e-6));}if(fresp.size>200)fresp.clear();fresp.set(key,out);return out;}
function drawFilterMod(c){const g=c.g,W=c.W,H=c.H;freqHover(c,px=>20*Math.pow(1000,(px-24)/(W-24)));g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);
  g.font='8px JetBrains Mono,monospace';g.fillStyle=cssv('--dim');g.strokeStyle=cssv('--grid');g.lineWidth=1;const toY=v=>clamp(H-10-(v+48)/66*(H-14),0,H);
  for(const db of [-36,-12,12]){const y=toY(db);g.beginPath();g.moveTo(24,y);g.lineTo(W,y);g.stroke();g.fillText(db,2,y+3);}
  for(const f of [100,1000,10000]){const x=24+Math.log(f/20)/Math.log(1000)*(W-24);g.beginPath();g.moveTo(x,0);g.lineTo(x,H-10);g.stroke();g.fillText(fmtHz(f),x-8,H-1);}
  const col=['--acc4','--m1','--acc2'];
  for(const fi of [1,2,3]){const r=filterRespFull(fi,W-24);if(!r)continue;const me=fi===S.fsel;g.beginPath();r.forEach((v,i)=>{const y=toY(v),x=24+i;i?g.lineTo(x,y):g.moveTo(x,y);});g.strokeStyle=cssv(me?'--acc':col[fi-1]);g.globalAlpha=me?1:.35;g.lineWidth=me?2:1;g.stroke();g.globalAlpha=1;}
  if(S.fsel>3){g.fillStyle=cssv('--acc4');g.fillText('Sat '+listOf(specOf('fsat'))[S.p.fsat|0]+'  Balance '+Math.round(S.p.fbal*100)+'%',30,10);return;}const k='f'+S.fsel+'.';g.fillStyle=cssv('--acc4');g.fillText('F'+S.fsel+'  '+D.FT[S.p[k+'type']][0]+'  '+fmtHz(S.p[k+'cut'])+'Hz',30,10);}
function soundPage(){const pg=h('div',{class:'page on','data-page':'sound',style:'flex-direction:column'});
  const top=h('div',{class:'row',style:'gap:8px'},[oscPair(0),oscPair(1),oscPair(2)]);
  const kr=(pre,l)=>h('div',{class:'row',style:'gap:1px;align-items:flex-start;justify-content:center'},l.map(x=>knob(pre+x[0],{sm:true,label:x[1]})));
  const ns=(k,w)=>{const e=sel(k);e.style.width=w+'px';return e;};
  const subC=cv(282,46),nzC=cv(282,46);subC.dataset.disp='sub';nzC.dataset.disp='noise';subC.dataset.tip='One and a half cycles of the sub as it is set now: wave, pulse width, phase, Thick (left channel) and Drive.';nzC.dataset.tip='A short stretch of the noise as it is set now: type, density, HP, LP and tone. Crackle, dust and vinyl show their pops.';
  subC.draw=()=>drawSubWave(subC);nzC.draw=()=>drawNoise(nzC);['s.sw','s.spw','s.sph','s.sth','s.sdr','s.sub'].forEach(k=>bind(k,()=>{if(!alive(subC))return false;subC.draw();}));['s.nt','s.nd','s.nhp','s.nlp','s.ntn','s.nr','s.nz'].forEach(k=>bind(k,()=>{if(!alive(nzC))return false;nzC.draw();}));setTimeout(()=>{subC.draw();nzC.draw();},0);
  const sub=panel('SUB',[h('div',{class:'row',style:'align-items:center;gap:4px;justify-content:center'},[tog('s.sub','On'),selStep('s.sw',72),ns('s.srt',76),ns('sub.env',58)]),subC,
    kr('s.',[['so','Oct'],['sfn','Fine'],['sl','Level'],['spn','Pan'],['sph','Phase'],['spw','PW']]),
    h('div',{class:'row',style:'gap:1px;align-items:flex-start;justify-content:center'},[knob('s.sth',{sm:true,label:'Thick'}),knob('s.sfm',{sm:true,label:'FM A'}),knob('s.sdr',{sm:true,label:'Drive'}),knob('s.sfh',{sm:true,label:'Fixed'}),h('div',{class:'col',style:'gap:3px;margin-left:6px'},[tog('s.skt','Key track'),tog('s.srs','Retrig')])])],'width:300px');
  const nz=panel('NOISE',[h('div',{class:'row',style:'align-items:center;gap:4px;justify-content:center'},[tog('s.nz','On'),selStep('s.nt',94),ns('s.rt',76),ns('nz.env',58)]),nzC,
    kr('s.',[['nl','Level'],['npn','Pan'],['nw','Width'],['nhp','HP'],['nlp','LP'],['pk','Punch']]),
    kr('s.',[['ntn','Tone'],['nd','Density'],['nr','S&H rate']])],'width:300px');
  const glob=panel('VOICES AND MASTER',[h('div',{class:'row',style:'align-items:center'},[seg('vmode',{short:['Poly','Mono','Legato']}),tog('lim','Limiter')]),h('div',{class:'row w'},[...[['poly','Voices'],['glide','Glide'],['bendr','Bend'],['vel','Vel'],['anlg','Analog'],['bpm','Tempo'],['master','Master'],['ceil','Ceil']].map(x=>knob(x[0],{sm:true,label:x[1]})),h('button',{class:'btn sm','data-tip':'Sets every active oscillator to Supersaw style: 7 voices, a centre voice plus detuned sides, wide spread, free phase. Works with any wavetable, not only saws. Fine tune with each oscillator\'s Detune, Blend and Spread.',text:'Supersaw all',style:'align-self:center;margin-left:6px;width:120px',onclick:supersawAll})])],'width:296px');
  pg.append(top,h('div',{class:'row',style:'gap:8px;align-items:stretch;flex:1'},[sub,nz,filterStrip(),envBank()]));window.GLOBPANEL=glob;
  animators.push({draw:()=>{if(S.page!=='sound')return;$$('canvas[data-osc]',pg).forEach(c=>{if(c.offsetParent)drawWaterfall(c,c.dataset.osc);});}});
  return pg;}
/* ---------- filter page ---------- */
const FT=D.FT;const FCATS=[];for(const f of FT)if(!FCATS.includes(f[1]))FCATS.push(f[1]);
function filterGroups(){return FCATS.map(c=>[c==='-'?'Off':c,FT.map((f,i)=>f[1]===c?i:-1).filter(i=>i>=0)]);}
const fresp=new Map();
function filterResponse(type,cut,res,sh,W){const key=type+'|'+cut.toFixed(1)+'|'+res.toFixed(3)+'|'+sh.toFixed(2)+'|'+W;if(fresp.has(key))return fresp.get(key);
  const sr=44100,N=4096,f=new D.VFilt();f.set(type,cut,res,0,1,sr,sh,0);const x=new Float64Array(N),im=new Float64Array(N),o=[0,0];
  for(let i=0;i<N;i++){f.proc(i===0?.01:0,0,o);x[i]=o[0]*100;}D.fft(x,im);const out=[];
  for(let i=0;i<W;i++){const fr=20*Math.pow(1000,i/(W-1)),b=fr/sr*N,b0=Math.floor(b),a=Math.hypot(x[b0],im[b0]);out.push(20*Math.log10(a+1e-6));}
  if(fresp.size>200)fresp.clear();fresp.set(key,out);return out;}
function drawFilter(c,fi){const g=c.g,W=c.W,H=c.H,k='f'+fi+'.';freqHover(c,px=>20*Math.pow(1000,(px-24)/(W-24)));g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);
  g.font='9px JetBrains Mono,monospace';g.fillStyle=cssv('--dim');g.strokeStyle=cssv('--grid');g.lineWidth=1;
  for(const db of [-48,-36,-24,-12,0,12,24]){const y=H-(db+60)/96*H;g.beginPath();g.moveTo(24,y);g.lineTo(W,y);g.stroke();g.fillText(db,2,y+3);}
  for(const f of [50,100,200,500,1000,2000,5000,10000]){const x=24+Math.log(f/20)/Math.log(1000)*(W-24);g.beginPath();g.moveTo(x,0);g.lineTo(x,H-10);g.stroke();g.fillText(fmtHz(f),x-8,H-1);}
  const r=filterResponse(S.p[k+'type'],S.p[k+'cut'],S.p[k+'res'],S.p[k+'sh'],W-24);g.beginPath();r.forEach((v,i)=>{const y=clamp(H-(v+60)/96*H,0,H),x=24+i;i?g.lineTo(x,y):g.moveTo(x,y);});
  g.strokeStyle=cssv('--acc');g.lineWidth=2;g.stroke();
  const cx=24+Math.log(S.p[k+'cut']/20)/Math.log(1000)*(W-24);g.strokeStyle=cssv('--acc2');g.lineWidth=1;g.setLineDash([3,3]);g.beginPath();g.moveTo(cx,0);g.lineTo(cx,H-10);g.stroke();g.setLineDash([]);
  g.fillStyle=cssv('--acc4');g.fillText(D.FT[S.p[k+'type']][0]+'  '+fmtHz(S.p[k+'cut'])+'Hz',30,11);}
function filterPanel(fi){const k='f'+fi+'.',c=cv(360,170);c.dataset.f=fi;let drag=false;
  const tipLine=h('div',{class:'cap',style:'height:26px;white-space:normal;text-transform:none;color:var(--dim)'});
  const updTip=()=>{if(!alive(tipLine))return false;tipLine.textContent=D.FTIP[S.p[k+'type']];};bind(k+'type',updTip);updTip();
  const fromPtr=e=>{const r=c.getBoundingClientRect(),x=(e.clientX-r.left)/r.width*c.W;setV(k+'cut',20*Math.pow(1000,clamp((x-24)/(c.W-24),0,1)));};
  c.addEventListener('pointerdown',e=>{drag=true;c.setPointerCapture(e.pointerId);fromPtr(e);});c.addEventListener('pointermove',e=>{if(drag)fromPtr(e);});c.addEventListener('pointerup',()=>drag=false);
  c.dataset.tip='Drag left and right to move the cutoff. The curve is measured from the real filter code.';
  return panel('FILTER '+fi,[h('div',{class:'row',style:'align-items:center'},[sel(k+'type',{groups:filterGroups()}),sel(k+'dm')]),c,tipLine,knobs([k+'cut',k+'res',k+'drv',k+'sh',k+'kt',k+'env',k+'mix']),...filterExtras(fi)],'width:392px');}
function filterPage(){const pg=h('div',{class:'page','data-page':'filter'});
  const comb=cv(380,200);comb.dataset.tip='Both filters together as set on this page, in the routing you picked.';comb.draw=()=>{const g=comb.g,W=comb.W,H=comb.H;freqHover(comb,px=>20*Math.pow(1000,(px-24)/(W-24)));g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);g.font='9px JetBrains Mono,monospace';g.fillStyle=cssv('--dim');g.strokeStyle=cssv('--grid');
    for(const db of [-48,-36,-24,-12,0,12,24]){const y=H-(db+60)/96*H;g.beginPath();g.moveTo(24,y);g.lineTo(W,y);g.stroke();g.fillText(db,2,y+3);}
    for(const f of [50,100,200,500,1000,2000,5000,10000]){const x=24+Math.log(f/20)/Math.log(1000)*(W-24);g.beginPath();g.moveTo(x,0);g.lineTo(x,H-10);g.stroke();g.fillText(fmtHz(f),x-8,H-1);}
    const r1=filterResponse(S.p['f1.type'],S.p['f1.cut'],S.p['f1.res'],S.p['f1.sh'],W-24),r2=filterResponse(S.p['f2.type'],S.p['f2.cut'],S.p['f2.res'],S.p['f2.sh'],W-24),ser=S.p.frt===0;g.beginPath();
    for(let i=0;i<W-24;i++){const a=Math.pow(10,r1[i]/20),b=Math.pow(10,r2[i]/20);const m=S.p['f1.type']===0&&S.p['f2.type']===0?1:ser?a*b:(S.p['f2.type']===0?a:S.p['f1.type']===0?b:(a+b)*.5);const y=clamp(H-(20*Math.log10(m+1e-6)+60)/96*H,0,H);i?g.lineTo(24+i,y):g.moveTo(24,y);}g.strokeStyle=cssv('--acc4');g.lineWidth=2;g.stroke();g.fillStyle=cssv('--acc4');g.fillText('Combined, '+(ser?'serial':'parallel'),30,11);};
  animators.push({draw:()=>{if(S.page==='filter')comb.draw();}});
  const mid=panel('ROUTING',[seg('frt'),comb,h('span',{class:'cap',style:'white-space:normal;text-transform:none',text:'Serial runs filter 1 into filter 2. Parallel runs both and blends them. Each oscillator picks which filter it goes through in the Sound page (To).'}),
...filterXY(),h('span',{class:'cap',style:'white-space:normal;text-transform:none;margin-top:6px',text:'Each filter has its own Envelope menu: None, or Env 1 to 8. The Env knob sets how far it opens the cutoff. The same envelope can also drive anything else.'}),h('span',{class:'cap',style:'white-space:normal;text-transform:none',text:'47 filter types: clean, analog, comb, voice, phase and creative. Try Disperser, Dual Peak, Harmonic Bank, Rate Crush and Fold LP.'})],'flex:1');
  pg.append(filterPanel(1),mid,filterPanel(2));
  animators.push({draw:()=>{if(S.page!=='filter')return;$$('canvas[data-f]',pg).forEach(c=>drawFilter(c,+c.dataset.f));}});return pg;}
/* ---------- mod page ---------- */
function envBody(i,bank){const EW=bank?398:274;const pre='e'+i+'.',c=cv(EW,bank?84:64);let draw=true;const CH=bank?44:48;
  const dcv=draw?envEditor(i-1,EW,bank?46:80,false):cv(EW,46);dcv.style.display='none';if(!dcv.draw)dcv.draw=()=>{};
  const getMode=()=>draw?S.p[pre+'mode']:0;
  const row1=h('div',{class:'row envk env8',style:'gap:0'},[pre+'dly',pre+'a',pre+'h',pre+'d',pre+'s',pre+'r',pre+'ca',pre+'c'].map((k,j)=>knob(k,{sm:true,label:['Delay','Att','Hold','Dec','Sus','Rel','A.crv','Curve'][j]}))),rowS=h('div',{class:'row',style:'gap:4px;align-items:center;margin:2px 0 0 2px'},[h('span',{class:'cap',text:'Time'}),(()=>{const t=seg(pre+'tb',{short:['ms','BPM']});t.classList.add('tight','tiny');t.dataset.tip='ms: free times. BPM: attack, hold, decay and release snap to 1/64 notes at the song tempo and the display shows note values.';return t;})(),h('span',{class:'cap',text:'Loop',style:'margin-left:3px'}),(()=>{const t=seg(pre+'elp',{short:['Off','AD','ADSR']});t.classList.add('tight','tiny');t.dataset.tip='Loop the envelope while the key is held: AD repeats attack and decay, ADSR repeats attack, decay and release. Off is a normal envelope.';return t;})(),h('span',{class:'cap',text:'Char',style:'margin-left:3px'}),(()=>{const t=seg(pre+'em',{short:['Dig','Ana','PPG']});t.classList.add('tight','tiny');t.dataset.tip='Digital: exact segments shaped by the curve knobs (Serum style). Analog: capacitor style curves like hardware envelopes; the curve knobs are not used.';return t;})()]),row2=draw?h('div',{class:'row envk',style:'align-items:center;gap:0'},[knob(pre+'len',{sm:true,label:'Length'}),knob(pre+'r',{sm:true,label:'Release'}),knob(pre+'slew',{sm:true,label:'Smooth'}),h('div',{class:'col',style:'gap:3px;margin-left:2px'},[(()=>{const e=sel(pre+'sync');e.style.width='62px';return e;})(),(()=>{const e=sel(pre+'loop');e.style.width='62px';return e;})()]),h('div',{class:'col',style:'gap:3px;margin-left:3px'},[h('button',{class:'btn sm',text:'Shapes','data-tip':'Open the shape browser: previews by category, plus your own saved shapes.',onclick:()=>shapeBrowser('e'+(i-1))}),h('button',{class:'btn sm acc editbig',text:'✎ Edit','data-tip':'Open the large editor: beat grid, loop markers, curves and all tools.',onclick:()=>envBigDialog(i-1)})])]):h('div');
  const lc=cv(EW,bank?46:48);lc.dataset.tip='Preview of the LFO or random shape over two cycles. Each note restarts it.';
  const ss=(key,w)=>{const e=sel(key);e.style.width=(w||66)+'px';return e;};
  const row3=h('div',{class:'col',style:'gap:2px'},[h('div',{class:'row envk',style:'align-items:center;gap:0'},[knob(pre+'lr',{sm:true,label:'Rate'}),knob(pre+'lph',{sm:true,label:'Phase'}),knob(pre+'ldl',{sm:true,label:'Delay'}),knob(pre+'lfd',{sm:true,label:'Rise'}),knob(pre+'lsm',{sm:true,label:'Smooth'})]),h('div',{class:'row',style:'gap:6px;align-items:center;margin-left:4px'},[ss(pre+'lsh',96),ss(pre+'lsy',70),(()=>{const t=seg(pre+'lmd',{short:['Retrig','Env']});t.classList.add('tight');return t;})()])]);
  const row5=h('div',{class:'col',style:'gap:2px'},[h('div',{class:'row envk env8',style:'align-items:center;gap:0'},[['lr','Rate'],['ka','Steps A'],['kb','Steps B'],['ksa','Patt A'],['ksb','Patt B'],['kbl','Blend'],['ken','Entropy']].map(x=>knob(pre+x[0],{sm:true,label:x[1]}))),
    h('div',{class:'row',style:'gap:6px;align-items:center;margin-left:4px'},[ss(pre+'kc',80),ss(pre+'lsy',70),h('button',{class:'btn sm','data-tip':'New random patterns for both curves.',text:'Dice',onclick:()=>{setV(pre+'ksa',Math.floor(Math.random()*100));setV(pre+'ksb',Math.floor(Math.random()*100));}})])]);
  const row6=h('div',{class:'col',style:'gap:2px'},[h('div',{class:'row envk',style:'align-items:center;gap:0'},[knob(pre+'lr',{sm:true,label:'Rate'}),knob(pre+'lph',{sm:true,label:'Phase'}),knob(pre+'px',{sm:true,label:'X'}),knob(pre+'py',{sm:true,label:'Y'}),h('div',{class:'col',style:'gap:2px;align-items:center;margin-left:6px','data-tip':'Y output of this Path: drag it onto any knob (X is the main circle of this modulator).'},[src('y'+i,'Y'),h('span',{class:'cap',text:'Y out'})])]),
    h('div',{class:'row',style:'gap:6px;align-items:center;margin-left:4px'},[ss(pre+'pth',96),ss(pre+'lsy',70)])]);
  const row4=h('div',{class:'row envk',style:'align-items:center;gap:0'},[knob(pre+'lr',{sm:true,label:'Rate'}),knob(pre+'lsm',{sm:true,label:'Smooth'}),knob(pre+'lfd',{sm:true,label:'Fade in'}),h('div',{class:'col',style:'gap:3px;margin-left:4px'},[ss(pre+'rsh',84),ss(pre+'lsy',84)])]);
  lc.draw=()=>{const g=lc.g,W=lc.W,H=lc.H,md=S.p[pre+'mode'];g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);g.strokeStyle=cssv('--grid');g.beginPath();g.moveTo(0,H/2);g.lineTo(W,H/2);g.stroke();g.beginPath();
    if(md===5){const sh=S.p[pre+'pth']|0,n=sh===6?4:1,X=x=>6+x*(W-12),Y=y=>H-3-y*(H-6);for(let j=0;j<=400;j++){const p=D.pathXY(sh,j/400*n,S.p[pre+'px'],S.p[pre+'py']);j?g.lineTo(X(p[0]),Y(p[1])):g.moveTo(X(p[0]),Y(p[1]));}
      if(sh!==7){g.strokeStyle=srcColor('e'+i);g.lineWidth=1.5;g.stroke();g.beginPath();}const t=performance.now()/1000*(S.p[pre+'lr']||1),p=D.pathXY(sh,sh===7?0:t%n,S.p[pre+'px'],S.p[pre+'py']);g.arc(X(p[0]),Y(p[1]),4,0,7);g.fillStyle=srcColor('e'+i);g.fill();return;}
    if(md===4){for(let x=0;x<W;x++){const v=D.komplex(x/W*2,S.p[pre+'ka']|0,S.p[pre+'kb']|0,S.p[pre+'ksa']|0,S.p[pre+'ksb']|0,S.p[pre+'kc']|0,S.p[pre+'kbl'],S.p[pre+'ken'])*2-1,y=H/2+4-v*(H/2-9);x?g.lineTo(x,y):g.moveTo(x,y);}}
    else if(md===2&&(S.p[pre+'lsh']|0)>=15){const lf=new D.Lfo();lf.start(0,0);for(let k=0;k<200;k++)lf.tick(.01,1,S.p[pre+'lsh']|0,0,0,[0]);for(let x=0;x<W;x++){const v=lf.tick(2/W,1,S.p[pre+'lsh']|0,0,0,[0]),y=H/2+4-v*(H/2-9);x?g.lineTo(x,y):g.moveTo(x,y);}} // chaos: run the real LFO code (it never repeats)
    else if(md===2){for(let x=0;x<W;x++){const ph=(x/W*2+S.p[pre+'lph'])%1;const v=D.lfoShape(S.p[pre+'lsh'],ph,S.custom[3+i]||[0]);const y=H/2+4-v*(H/2-9);x?g.lineTo(x,y):g.moveTo(x,y);}}
    else{let sd=7+(S.p[pre+'rsh']|0)*13;const rn=()=>{sd=(sd*16807)%2147483647;return sd/2147483647*2-1;};let a=rn(),b=rn();const n=12,sm=S.p[pre+'rsh']!==0&&S.p[pre+'rsh']!==2&&S.p[pre+'rsh']!==3&&S.p[pre+'rsh']!==7;
      for(let x=0;x<W;x++){const q=x/W*n,f=q-Math.floor(q);if(x&&Math.floor(q)!==Math.floor((x-1)/W*n)){a=b;b=rn();}const v=sm?a+(b-a)*(f*f*(3-2*f)):(S.p[pre+'rsh']===7?(a>0?.9:-.9):a);const y=H/2+4-v*(H/2-9);x?g.lineTo(x,y):g.moveTo(x,y);}}
    g.strokeStyle=srcColor('e'+i);g.lineWidth=2;g.stroke();};
  const CI=3+i,led=envEditor(CI,EW,bank?46:48,false,'l');led.style.display='none';const ltools=h('div',{class:'row ltl',style:'gap:3px;align-items:center;display:none'},envTools(CI,false,'l'+CI).filter((x,j)=>j===1).concat([h('button',{class:'btn sm',text:'Big',onclick:()=>lfoBigDialog(CI)})]));const lw=h('div',{class:'ledwrap'},[led,ltools]);animators.push({draw:()=>{if(led.offsetParent)led.draw();}});
  const upd=()=>{if(!alive(row1))return false;const md=draw?(S.p[pre+'mode']|0):0,m=md===1;if(m&&!(S.draw[i-1]&&S.draw[i-1].length>1)&&typeof epBake==='function')epBake('e'+(i-1),true);c.style.display=md===0?'':'none';dcv.style.display=m?'':'none';const cu=md===2&&(S.p[pre+'lsh']|0)===7;lc.style.display=(md>=2&&!cu)?'':'none';led.style.display=cu?'':'none';ltools.style.display=cu?'flex':'none';lw.style.display=cu?'block':'none';row1.style.display=md===0?'':'none';rowS.style.display=md===0?'':'none';row2.style.display=m?'':'none';row3.style.display=md===2?'':'none';row4.style.display=md===3?'':'none';row5.style.display=md===4?'':'none';row6.style.display=md===5?'':'none';if(md>=2)lc.draw();};
  {let pd=false;const pset=e=>{const b=lc.getBoundingClientRect();setV(pre+'px',clamp((e.clientX-b.left-6)/(b.width-12),0,1));setV(pre+'py',clamp((b.bottom-3-e.clientY)/(b.height-6),0,1));lc.draw();}; // Path Manual XY: drag the point (a joystick for two targets)
    lc.addEventListener('pointerdown',e=>{if((S.p[pre+'mode']|0)!==5||(S.p[pre+'pth']|0)!==7)return;pd=true;lc.setPointerCapture(e.pointerId);pset(e);});lc.addEventListener('pointermove',e=>{if(pd)pset(e);});lc.addEventListener('pointerup',()=>{pd=false;});}
  animators.push({draw:()=>{if(lc.offsetParent&&(S.p[pre+'mode']|0)===5)lc.draw();}});
  ['lsh','lph','rsh','ka','kb','ksa','ksb','kc','kbl','ken','pth','px','py'].forEach(x=>bind(pre+x,()=>{if(!alive(lc))return false;if(lc.style.display!=='none')lc.draw();upd();}));
  if(draw)bind(pre+'mode',upd);
  const ROLE=i===1?'Main amp envelope, shapes the volume of every source by default (ADSR or Draw)':i===2?'Filter envelope, raise Env on a filter to use it':'Free modulator: ADSR, drawn shape, LFO or random';
  const modeSeg=draw?seg(pre+'mode',{short:['ADSR','Draw']}):null;if(modeSeg)modeSeg.classList.add('tight');
  const header=bank?null:h('div',{class:'row',style:'align-items:center'},[src('e'+i),h('span',{class:'sp'}),draw?seg(pre+'mode',{short:['ADSR','Draw']}):null]);
  c.draw=()=>{const live=S.V&&S.V.env?S.V.env[i-1]:undefined;drawEnv(c,envOf(pre),live);};envDrag(c,pre);
  animators.push({draw:()=>{if(S.page!==(bank?'sound':'mod')||!c.offsetParent&&!dcv.offsetParent)return;c.draw();dcv.draw();}});upd();
  const out=[header,c,dcv,lc,lw,row1,rowS,row2,row3,row4,row5,row6].filter(Boolean);out.modeSeg=modeSeg;out.role=ROLE;return out;}
function envPanel(i){return panel('ENVELOPE '+i,envBody(i),'width:292px');}
const MODTYPE=['ADSR','Draw','LFO','Random','Komplex','Path'];
function envBank(){let cur=1;const N=16;const parts=[];for(let i=1;i<=N;i++)parts.push(envBody(i,true));const bodies=parts.map((p,i)=>h('div',{class:'col',style:'gap:2px;display:'+(i===0?'':'none')},p));
  const names=['AMP','FLT'];for(let i=3;i<=N;i++)names.push(String(i));
  const tabs=h('div',{class:'seg tight mtabs'},names.map((n,j)=>h('b',{text:n,'data-tip':'Modulator '+(j+1)+': '+parts[j].role,onclick:()=>{cur=j+1;upd();}})));
  const asel=h('select',{class:'sel',style:'width:104px','data-tip':'Assign this modulator to any parameter. It is added to the modulation matrix, where you can set the amount.'});
  asel.appendChild(h('option',{value:'',text:'Assign to...'}));for(const [g,list] of destOptions()){const og=h('optgroup',{label:g});list.forEach(([k,l])=>og.appendChild(h('option',{value:k,text:l.replace(/ \(.*\)$/,'')})));asel.appendChild(og);}
  asel.onchange=()=>{if(asel.value){addSlot('e'+cur,asel.value);asel.value='';upd();}};
  const tbtn=h('button',{class:'btn sm on mtype','data-tip':'Type of this slot. Click to cycle: ADSR, Draw (your own shape), LFO, Random, Komplex (two step curves), Path (a point on a shape, two outputs X and Y). An LFO slot has every wave and random shape in its Shape menu. Slot 1 (amp) can be ADSR or Draw.',onclick:()=>{const k='e'+cur+'.mode',n=cur===1?2:6;setV(k,((S.p[k]|0)+1)%n);upd();}});
  const holder=h('span',{});
  const upd=()=>{$$('b',tabs).forEach((b,j)=>{b.classList.toggle('on',j+1===cur);b.classList.toggle('lfo',(S.p['e'+(j+1)+'.mode']|0)>=2);});bodies.forEach((b,j)=>b.style.display=j+1===cur?'':'none');holder.innerHTML='';holder.appendChild(src('e'+cur,(cur===1?'AMP':cur===2?'FILT':'ENV '+cur)));tbtn.textContent=MODTYPE[S.p['e'+cur+'.mode']|0];updHandles();};
  for(let i=1;i<=N;i++)bind('e'+i+'.mode',()=>{if(!alive(tbtn))return false;upd();});
  upd();bank_upd=upd;bank_set=n=>{cur=n;upd();};
  const pn=panel('MODULATORS',[tabs,...bodies,h('div',{class:'row',style:'align-items:center;gap:4px'},[holder,h('span',{class:'sp'}),asel,tbtn])],'flex:1;min-width:296px;position:relative');return pn;}
let bank_upd=null,bank_set=null;
function lfoPanel(i){const k='l'+i+'.',c=cv(274,48);c.classList.add('lfoprev');
  c.draw=()=>{const g=c.g,W=c.W,H=c.H;g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);g.strokeStyle=cssv('--grid');g.beginPath();g.moveTo(0,H/2);g.lineTo(W,H/2);g.stroke();
    g.beginPath();for(let x=0;x<W;x++){const p=(x/W*2+S.p[k+'ph'])%1;const v=D.lfoShape(S.p[k+'shape'],p,S.custom[i-1]);const y=H/2+4-v*(H/2-9);x?g.lineTo(x,y):g.moveTo(x,y);}g.strokeStyle=cssv('--m1');g.lineWidth=2;g.stroke();
    const lv=S.V&&S.V.lfo?S.V.lfo[i-1]:0;g.fillStyle=cssv('--acc2');g.beginPath();g.arc(W-8,H/2-lv*(H/2-5),4,0,7);g.fill();};
  let dr=false;const edit=e=>{if(S.p[k+'shape']!==7)return;const r=c.getBoundingClientRect(),x=((e.clientX-r.left)/r.width*2)%1,y=clamp(1-(e.clientY-r.top)/r.height,0,1)*2-1;S.custom[i-1][Math.round(clamp(x,0,.999)*32)%32]=y;send({t:'custom',i:i-1,pts:S.custom[i-1]});};
  c.addEventListener('pointerdown',e=>{dr=true;c.setPointerCapture(e.pointerId);edit(e);});c.addEventListener('pointermove',e=>{if(dr)edit(e);});c.addEventListener('pointerup',()=>dr=false);
  c.dataset.tip='Shows two cycles of the LFO shape.';animators.push({draw:()=>{if(S.page==='mod')c.draw();}});
  const led=envEditor(i-1,274,72,false,'l');led.style.display='none';const ltools=h('div',{class:'row',style:'gap:4px;align-items:center;display:none'},envTools(i-1,false,'l'+(i-1)).filter((x,j)=>j<2).concat([h('button',{class:'btn sm',text:'Big',onclick:()=>lfoBigDialog(i-1)})]));
  const lupd=()=>{if(!alive(c))return false;const cu=S.p[k+'shape']===7;c.style.display=cu?'none':'';led.style.display=cu?'':'none';ltools.style.display=cu?'flex':'none';};bind(k+'shape',lupd);setTimeout(lupd,0);animators.push({draw:()=>{if(S.page==='mod'&&led.offsetParent)led.draw();}});
  return panel('LFO '+i,[h('div',{class:'row',style:'align-items:center'},[src('l'+i),sel(k+'shape'),seg(k+'mode',{short:['Retrig','Free','Env']})]),c,led,ltools,h('div',{class:'row',style:'align-items:center'},[sel(k+'sync')]),knobs([[k+'rate','Rate'],[k+'ph','Phase'],[k+'dly','Delay'],[k+'fade','Rise'],[k+'sm','Smooth']],{sm:true})],'width:292px');}
function destOptions(sel0){const opts=[];const add=(grp,list)=>{if(list.length)opts.push([grp,list]);};
  const pk=Object.keys(PR).filter(k=>modulatable(k));const gr=(re)=>pk.filter(k=>re.test(k)).map(k=>[k,PR[k].l+' ('+k+')']);
  add('OSC A',gr(/^a\./).filter(x=>!/^a\.(ea|ed|es|er)$/.test(x[0])));add('OSC B',gr(/^b\./).filter(x=>!/^b\.(ea|ed|es|er)$/.test(x[0])));add('OSC C',gr(/^c\./).filter(x=>!/^c\.(ea|ed|es|er)$/.test(x[0])));for(const q of 'def')add('OSC '+q.toUpperCase(),gr(new RegExp('^'+q+'\\.')).filter(x=>!/\.(ea|ed|es|er)$/.test(x[0])));
  add('Sub and Noise',gr(/^(s|sub|nz)\./).filter(x=>!/^(sub|nz)\.(ea|ed|es|er)$/.test(x[0])));add('Source envelopes',gr(/^(a|b|c|d|e|f|sub|nz)\.(ea|ed|es|er)$/));
  add('Filter 1',gr(/^f1\./));add('Filter 2',gr(/^f2\./));for(let i=1;i<=16;i++)add('Envelope '+i,gr(new RegExp('^e'+i+'\\.')));for(let i=1;i<=4;i++)add('LFO '+i,gr(new RegExp('^l'+i+'\\.')));add('Macros',gr(/^m[1-4]$/));add('Voice, Arp, Master',gr(/^(glide|vel|master|ceil|arp\.(gate|swing|rate))$/));add('Mixer',gr(/^bus\./));
  const fxo=[];const walk=(l,pfx)=>{for(const n of l){const d=FXDEF[n.type];for(const s of d.order)if(s.k!=='list')fxo.push(['fx:'+n.id+':'+s.key,pfx+d.name+': '+s.l]);if(n.bands)n.bands.forEach((b,j)=>walk(b,pfx+d.name+' band '+(j+1)+' > '));}};
  const BN={t0:'OSC A',t1:'OSC B',t2:'OSC C',t4:'OSC D',t5:'OSC E',t6:'OSC F',t3:'Sub',t7:'Noise',x1:'FX 1',x2:'FX 2',mst:'Master'};for(const b in BN)walk(S.chains[b],BN[b]+' > ');add('Effects',fxo);return opts;}
function matrixRow(s){const row=h('div',{class:'row',style:'align-items:center;gap:4px;width:100%'});
  const ss=h('select',{class:'sel',style:'width:84px'});for(const id of D.SRCS)if(srcShown(id)||id===s.s)ss.appendChild(h('option',{value:id,text:SRCNAME[id]}));ss.value=s.s;ss.onchange=()=>{s.s=ss.value;sendSlots();refreshAll();};
  const ds=h('select',{class:'sel',style:'width:190px'});for(const g of destOptions()){const og=h('optgroup',{label:g[0]});for(const o of g[1])og.appendChild(h('option',{value:o[0],text:o[1]}));ds.appendChild(og);}
  if(!ds.querySelector('option[value="'+s.d+'"]'))ds.appendChild(h('option',{value:s.d,text:s.d}));ds.value=s.d;ds.onchange=()=>{s.d=ds.value;sendSlots();refreshAll();};
  const val=h('span',{class:'mono',style:'width:36px;text-align:right',text:Math.round(s.a*100)+'%'});const rg=h('input',{type:'range',class:'rg',min:-100,max:100,value:Math.round(s.a*100),style:'flex:1;min-width:50px'});
  rg.oninput=()=>{s.a=rg.value/100;val.textContent=rg.value+'%';sendSlots();refreshAll();};
  row.append(ss,h('span',{class:'cap',text:'>'}),ds,rg,val,h('button',{class:'btn sm','data-tip':'Remove this route.',text:'x',onclick:()=>{S.slots.splice(S.slots.indexOf(s),1);sendSlots();refreshAll();buildMatrix();}}));return row;}
let matrixEl=null;
function buildMatrix(){if(!matrixEl)return;matrixEl.innerHTML='';const a=h('div',{class:'col',style:'flex:1;gap:3px'}),b=h('div',{class:'col',style:'flex:1;gap:3px'});
  S.slots.forEach((s,i)=>(i<16?a:b).appendChild(matrixRow(s)));if(!S.slots.length)a.appendChild(h('span',{class:'cap',style:'text-transform:none',text:'Empty. Drag any modulator above onto any knob, or press Add.'}));
  matrixEl.append(a,b);const cnt=$('#slotcount');if(cnt)cnt.textContent=S.slots.length+' / 64';buildGrid();}
setRebuildMatrix(buildMatrix);
function modPage(){const pg=h('div',{class:'page','data-page':'mod',style:'flex-direction:column'});
  const lfos=h('div',{class:'row lfostrip',style:'gap:8px'},[lfoPanel(1),lfoPanel(2),lfoPanel(3),lfoPanel(4)]);
  const grp=(t,ids)=>h('div',{class:'col',style:'gap:3px'},[h('span',{class:'cap gc',text:t}),h('div',{class:'row w',style:'gap:4px'},ids.map(id=>src(id)))]);
  const envs=[];for(let i=1;i<=16;i++)envs.push('e'+i);
  const srcs=panel('SOURCES',[grp('Modulators (Sound page)',envs),grp('Global LFOs',['l1','l2','l3','l4']),grp('Fast controls',['m1','m2','m3','m4','m5','m6','m7','m8']),grp('Playing',['vel','key','wheel','bend','at','rnd']),
    h('span',{class:'cap',style:'text-transform:none;white-space:normal',text:'Drag any circle onto any knob. Right click a knob to bypass, remove or route modulation. In the grid, scroll a cell to change the amount.'})],'width:296px');
  const left=h('div',{class:'col',style:'gap:8px'},[srcs]);
  const mat=matrixPanel();mat.style.flex='1';
  pg.append(lfos,h('div',{class:'row',style:'gap:8px;align-items:stretch;flex:1;min-height:0'},[left,mat]));return pg;}
const MGROUPS=['OSC A','OSC B','OSC C','OSC D','OSC E','OSC F','Sub + Noise','Filter 1','Filter 2','Envelopes','LFOs','Macros','Effects','Mixer','Voice + Arp'];
function groupOf(k){if(k.startsWith('fx:'))return 'Effects';let m;if((m=/^([a-f])\./.exec(k)))return 'OSC '+m[1].toUpperCase();if(/^(s|sub|nz)\./.test(k))return 'Sub + Noise';if(/^f1\./.test(k))return 'Filter 1';if(/^f2\./.test(k))return 'Filter 2';if(/^e\d\./.test(k))return 'Envelopes';if(/^l\d\./.test(k))return 'LFOs';if(/^m\d$/.test(k))return 'Macros';if(/^bus\./.test(k))return 'Mixer';return 'Voice + Arp';}
function srcShort(id){return /^[elm]\d$/.test(id)?id.toUpperCase():({vel:'VEL',key:'KEY',wheel:'WHL',bend:'BND',at:'AT',rnd:'RND'}[id]||id.toUpperCase().slice(0,4));}
let matrixMode='grid',gridEl=null;
function cellDialog(src,grp){const body=h('div',{class:'col',style:'min-width:520px;gap:5px'});
  const opts=[];for(const g of destOptions())for(const o of g[1])if(groupOf(o[0])===grp)opts.push(o);
  const draw=()=>{body.innerHTML='';const mine=S.slots.filter(x=>x.s===src&&groupOf(x.d)===grp);
    if(!mine.length)body.appendChild(h('span',{class:'cap',style:'text-transform:none',text:'No routes yet. Press Add route.'}));
    for(const sl of mine){const row=h('div',{class:'row',style:'align-items:center;gap:6px'});
      const ds=h('select',{class:'sel',style:'width:230px'});for(const o of opts)ds.appendChild(h('option',{value:o[0],text:o[1]}));if(!opts.some(o=>o[0]===sl.d))ds.appendChild(h('option',{value:sl.d,text:nameOf(sl.d)}));ds.value=sl.d;ds.onchange=()=>{sl.d=ds.value;sendSlots();refreshAll();buildMatrix();};
      const val=h('span',{class:'mono',style:'width:40px;text-align:right',text:Math.round(sl.a*100)+'%'});const rg=h('input',{type:'range',class:'rg',min:-100,max:100,value:Math.round(sl.a*100),style:'flex:1'});rg.oninput=()=>{sl.a=rg.value/100;val.textContent=rg.value+'%';sendSlots();refreshAll();buildMatrix();};
      row.append(ds,rg,val,h('button',{class:'btn sm',text:'x','data-tip':'Remove this route.',onclick:()=>{S.slots.splice(S.slots.indexOf(sl),1);sendSlots();refreshAll();buildMatrix();draw();}}));body.appendChild(row);}
    body.appendChild(h('button',{class:'btn sm on',text:'+ Add route',onclick:()=>{if(S.slots.length>=64){toast('Matrix is full');return;}const used=new Set(mine.map(x=>x.d)),d=(opts.find(o=>!used.has(o[0]))||opts[0]);if(!d)return;S.slots.push({s:src,d:d[0],a:.5,u:0});sendSlots();refreshAll();buildMatrix();draw();}}));};
  draw();dialog(SRCNAME[src]+' to '+grp,body,[['Done',null,true]]);}
function buildGrid(){if(!gridEl)return;gridEl.innerHTML='';const srcs=(typeof MSRC==='function'?MSRC():D.SRCS),n=srcs.length;
  gridEl.style.gridTemplateColumns='104px repeat('+n+',minmax(0,1fr))';
  gridEl.appendChild(h('div',{}));for(const id of srcs){const hd=h('div',{class:'mgh','data-tip':SRCNAME[id]+': click a cell below to route it.',text:srcShort(id)});hd.style.color=srcColor(id);gridEl.appendChild(hd);}
  for(const grp of MGROUPS){gridEl.appendChild(h('div',{class:'mgl',text:grp}));
    for(const id of srcs){const mine=S.slots.filter(x=>x.s===id&&groupOf(x.d)===grp);const cell=h('div',{class:'mgc'+(mine.length?' on':'')});
      const paint=()=>{if(mine.length){const mx=Math.max(...mine.map(x=>Math.abs(x.a)));cell.style.background=srcColor(id);cell.style.opacity=mine.every(x=>x.b)?.15:.35+.65*mx;cell.textContent=mine.length>1?mine.length+'x':(mine[0].a>0?'+':'')+Math.round(mine[0].a*100);cell.dataset.tip=mine.map(x=>SRCNAME[id]+' > '+nameOf(x.d)+' '+Math.round(x.a*100)+'%').join('\n')+'\nScroll to change the amount (Shift = fine). Right click or click to edit.';}
        else{cell.dataset.tip=SRCNAME[id]+' to '+grp+': click to add a route.';}};paint();
      cell.addEventListener('wheel',e=>{if(!mine.length)return;e.preventDefault();const st=(e.shiftKey?.01:.05)*-Math.sign(e.deltaY);for(const x of mine)x.a=Math.round(clamp(x.a+st,-1,1)*100)/100;sendSlots();refreshAll();paint();},{passive:false});
      cell.addEventListener('contextmenu',e=>{e.preventDefault();cellDialog(id,grp);});
      cell.onclick=()=>cellDialog(id,grp);gridEl.appendChild(cell);}}}
function matrixPanel(){matrixEl=h('div',{class:'row',style:'gap:10px;align-items:flex-start'});gridEl=h('div',{class:'mgrid'});
  const body=h('div',{class:'col',style:'gap:6px;width:100%'},[gridEl,matrixEl]);const mat=panel('MODULATION MATRIX',[body],'flex:1');
  const setMode=m=>{matrixMode=m;gridEl.style.display=m==='grid'?'':'none';matrixEl.style.display=m==='list'?'':'none';$$('b',seg0).forEach((b,i)=>b.classList.toggle('on',['grid','list'][i]===m));};
  const seg0=h('div',{class:'seg','data-tip':'Grid shows every possible route: a source on top, a target group on the left. Colored cells are in use. List shows every route as a row.'},[h('b',{text:'Grid',onclick:()=>setMode('grid')}),h('b',{text:'List',onclick:()=>setMode('list')})]);
  mat.firstChild.append(h('span',{class:'sp'}),seg0,h('span',{id:'slotcount',class:'mono cap',text:'0 / 32'}),h('button',{class:'btn sm',text:'Add','data-tip':'Add a route in the list view.',onclick:()=>{if(S.slots.length>=64){toast('Matrix is full');return;}S.slots.push({s:'l1',d:'f1.cut',a:.5,u:0});sendSlots();refreshAll();buildMatrix();setMode('list');}}),h('button',{class:'btn sm',text:'Clear all','data-tip':'Remove every modulation route.',onclick:()=>{S.slots=[];sendSlots();refreshAll();buildMatrix();}}));
  buildMatrix();setMode(matrixMode);return mat;}
function matrixPage(){const pg=h('div',{class:'page','data-page':'matrix'});pg.append(matrixPanel());return pg;}
PAGES.sound=soundPage;PAGES.matrix=matrixPage;PAGES.filter=filterPage;PAGES.mod=modPage;PAGES._modExtras={srcs:()=>0};

function supersawAll(){let n=0;for(const k of 'abcdef'){if(!S.p[k+'.on'])continue;S.p[k+'.us']=1;S.p[k+'.uv']=Math.max(S.p[k+'.uv'],7);if(S.p[k+'.ud']<.3)S.p[k+'.ud']=.38;S.p[k+'.ub']=.55;S.p[k+'.usp']=.85;S.p[k+'.rnd']=1;n++;}
  syncAll();refreshAll();toast(n?'Supersaw on '+n+' oscillator'+(n>1?'s':'')+'. Shape it with Detune, Blend and Spread':'Turn an oscillator on first');}

/* the 6 point wave envelope editor (Travel Env Once / Env Loop): a small popup, drag a point up or down */
function waveEnvPop(p,at){const old=document.querySelector('.wepop');if(old){old.remove();if(old.dataset.p===p)return;}
  const W=264,H=124,cv=h('canvas',{width:W,height:H,style:'display:block;cursor:ns-resize;border-radius:6px;background:var(--bg2,#14161c)'});
  const pop=h('div',{class:'wepop','data-p':p,style:'position:fixed;z-index:60;padding:8px;border-radius:9px;background:var(--panel,#1c1f27);border:1px solid var(--acc,#e0a040);box-shadow:0 8px 28px #0009'},[
    h('div',{class:'row',style:'align-items:center;gap:6px;margin-bottom:6px'},[h('b',{text:'Wave envelope, OSC '+p[0].toUpperCase(),style:'font-size:12px'}),h('span',{class:'sp'}),h('button',{class:'btn sm',text:'Ramp','data-tip':'Resets the six points to a straight ramp from 0 to 100%.',onclick:()=>{for(let n=1;n<=6;n++)setV(p+'we'+n,(n-1)/5);draw();}}),h('button',{class:'btn sm',text:'Close',onclick:()=>pop.remove()})]),cv,
    h('div',{class:'cap',style:'margin-top:4px;font-size:10px;opacity:.8',text:'Dashed line: the way back from 6 to 1 in Env Loop.'})]);
  document.body.appendChild(pop);const r=at.getBoundingClientRect();pop.style.left=Math.max(4,Math.min(innerWidth-W-24,r.left-90))+'px';pop.style.top=Math.max(4,Math.min(innerHeight-H-70,r.bottom+4))+'px';
  const X=i=>14+i*(W-28)/5,Y=v=>H-12-v*(H-24);
  function draw(){if(!pop.isConnected)return false;const g=cv.getContext('2d'),cs=getComputedStyle(document.body),acc=cs.getPropertyValue('--acc').trim()||'#e0a040';g.clearRect(0,0,W,H);
    g.strokeStyle='#ffffff18';g.lineWidth=1;for(let i=0;i<=4;i++){g.beginPath();g.moveTo(8,Y(i/4));g.lineTo(W-8,Y(i/4));g.stroke();}
    const v=[];for(let n=1;n<=6;n++)v.push(S.p[p+'we'+n]);
    g.strokeStyle=acc;g.lineWidth=2;g.beginPath();v.forEach((y,i)=>i?g.lineTo(X(i),Y(y)):g.moveTo(X(i),Y(y)));g.stroke();
    g.setLineDash([4,4]);g.globalAlpha=.5;g.beginPath();g.moveTo(X(5),Y(v[5]));g.lineTo(W-4,Y((v[5]+v[0])/2));g.stroke();g.setLineDash([]);g.globalAlpha=1;
    v.forEach((y,i)=>{g.fillStyle=acc;g.beginPath();g.arc(X(i),Y(y),5,0,7);g.fill();g.fillStyle='#000';g.font='9px sans-serif';g.fillText(String(i+1),X(i)-2.5,Y(y)+3);});return true;}
  let dn=-1;const pick=e=>{const b=cv.getBoundingClientRect(),x=e.clientX-b.left;let best=0,bd=1e9;for(let i=0;i<6;i++){const d=Math.abs(X(i)-x);if(d<bd){bd=d;best=i;}}return best;};
  const mv=e=>{if(dn<0)return;const b=cv.getBoundingClientRect(),y=e.clientY-b.top;setV(p+'we'+(dn+1),clamp((H-12-y)/(H-24),0,1));draw();};
  cv.addEventListener('pointerdown',e=>{dn=pick(e);cv.setPointerCapture(e.pointerId);mv(e);});cv.addEventListener('pointermove',mv);cv.addEventListener('pointerup',()=>{dn=-1;});
  for(let n=1;n<=6;n++)bind(p+'we'+n,draw);draw();
  setTimeout(()=>{const off=e=>{if(!pop.isConnected){document.removeEventListener('pointerdown',off,true);return;}if(!pop.contains(e.target)&&!e.target.classList.contains('wenvb')){pop.remove();document.removeEventListener('pointerdown',off,true);}};document.addEventListener('pointerdown',off,true);},0);}

/* Speech: type the words (a small popup), sent to the engine */
const sayBinds=[];
function setSay(k,t){S.say[k]=String(t||'').slice(0,200);histMark('Speech words');send({t:'say',o:'abcdef'.indexOf(k),text:S.say[k]});sayBinds.forEach(f=>f());}
function sayPop(k,at){const old=document.querySelector('.saypop');if(old){old.remove();if(old.dataset.k===k)return;}
  const inp=h('input',{class:'inp',type:'text',value:S.say[k]||'',maxlength:200,style:'width:300px'});
  const ph=h('div',{class:'cap',style:'margin-top:6px;font-size:10px;opacity:.85;max-width:320px;white-space:normal'});
  const show=()=>{const P=D.spCompile(inp.value);ph.textContent='Sounds: '+P.ids.map(i=>D.SP_NAMES[i]).filter(n=>!/^(PC|TC|KC|BC|DC|GC|ASP|IX|UX)$/.test(n)).join(' ').replace(/(P|T|K|B|D|G)B/g,'$1').replace(/SHs/g,'SH').replace(/ZHs/g,'ZH')+'  ('+P.segW.length+' words, '+P.segS.length+' syllables)';};
  const pop=h('div',{class:'saypop','data-k':k,style:'position:fixed;z-index:60;padding:10px;border-radius:9px;background:var(--panel,#1c1f27);border:1px solid var(--acc,#e0a040);box-shadow:0 8px 28px #0009'},[
    h('div',{class:'row',style:'align-items:center;gap:6px;margin-bottom:6px'},[h('b',{text:'Speech words, OSC '+k.toUpperCase(),style:'font-size:12px'}),h('span',{class:'sp'}),h('button',{class:'btn sm',text:'OK',onclick:()=>{setSay(k,inp.value);pop.remove();}})]),inp,ph]);
  inp.addEventListener('input',show);inp.addEventListener('keydown',e=>{if(e.key==='Enter'){setSay(k,inp.value);pop.remove();}if(e.key==='Escape')pop.remove();});
  document.body.appendChild(pop);const r=at.getBoundingClientRect();pop.style.left=Math.max(4,Math.min(innerWidth-340,r.left))+'px';pop.style.top=Math.max(4,Math.min(innerHeight-120,r.bottom+4))+'px';show();inp.focus();inp.select();}
