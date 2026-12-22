/* ---------- sampler: built-in instruments, dropped files, key maps, the sample display ---------- */
const SMP_BUILTIN=['Dance Piano','Synth Pizz','Aah Stab'];
let smpPackIdx=null;const smpPackCache={};
function smpPack(){if(smpPackIdx)return smpPackIdx;const el=document.getElementById('wwsmp');if(!el)return null;
  const bin=Uint8Array.from(atob(el.textContent.trim()),c=>c.charCodeAt(0)),dv=new DataView(bin.buffer);
  const jl=dv.getUint32(8,true),j=JSON.parse(new TextDecoder().decode(bin.subarray(12,12+jl)));let pos=12+jl;
  for(const ins of j.instruments)for(const z of ins.zones){const n=dv.getUint32(pos,true);z.blob=bin.slice(pos+4,pos+4+n);pos+=4+n;}
  smpPackIdx=j.instruments;return smpPackIdx;}
function smpDecode(bytes){return new Promise((ok,no)=>{const C=window.OfflineAudioContext||window.webkitOfflineAudioContext;let ctx;try{ctx=new C(1,1,48000);}catch(e){no(e);return;}
  ctx.decodeAudioData(bytes.buffer.slice(bytes.byteOffset,bytes.byteOffset+bytes.byteLength),b=>{const d=b.getChannelData(0);let m=new Float32Array(d.length);if(b.numberOfChannels>1){const e=b.getChannelData(1);for(let i=0;i<d.length;i++)m[i]=(d[i]+e[i])*.5;}else m.set(d);ok({d:m,sr:b.sampleRate});},no);});}
async function smpBuiltinZones(name){if(smpPackCache[name])return smpPackCache[name];const P=smpPack();const ins=P&&P.find(x=>x.name===name);if(!ins)return null;
  const zs=[];for(const z of ins.zones){const a=await smpDecode(z.blob);zs.push({d:a.d,sr:a.sr,root:z.root,tune:z.tune||0,lo:z.lo,hi:z.hi,vlo:z.vlo||0,vhi:z.vhi===undefined?127:z.vhi,ls:(z.ls||0)*a.d.length/(z.len||a.d.length),le:(z.le||0)*a.d.length/(z.len||a.d.length)});}
  smpPackCache[name]=zs;return zs;}
/* note name in a file name, scientific pitch (C4 = MIDI 60): "Piano C#3.wav" -> 49; -1 when there is none */
function smpNoteFromName(nm){const b=nm.replace(/\.[A-Za-z0-9]+$/,'');const re=/(?:^|[^A-Za-z])([A-Ga-g])(#|b|s)?(-?\d)(?!\d)/g;let m,last=null;while((m=re.exec(b)))last=m;if(!last)return -1;
  const pc={c:0,d:2,e:4,f:5,g:7,a:9,b:11}[last[1].toLowerCase()]+(last[2]==='#'||last[2]==='s'?1:last[2]==='b'?-1:0);const n=(+last[3]+1)*12+pc;return n>=0&&n<=127?n:-1;}
/* pitch of a sound (YIN, 40 ms after the attack). Same steps as smpDetect in the plugin. Returns a MIDI note with cents, or -1 */
function smpDetect(d,sr){let pk=0;for(let i=0;i<d.length;i++)pk=Math.max(pk,Math.abs(d[i]));if(pk<1e-4)return -1;let on=0;while(on<d.length&&Math.abs(d[on])<pk*.1)on++;
  const W=Math.round(sr*.04),maxL=Math.round(sr/40),minL=Math.max(2,Math.round(sr/2000));let s=on+Math.round(sr*.03);if(s+W+maxL>d.length)s=Math.max(0,d.length-W-maxL);if(s+W+maxL>d.length)return -1;
  const cm=new Float64Array(maxL+1);let cum=0;cm[0]=1;
  for(let t=1;t<=maxL;t++){let df=0;for(let j=0;j<W;j++){const x=d[s+j]-d[s+j+t];df+=x*x;}cum+=df;cm[t]=cum>0?df*t/cum:1;}
  let T=-1;for(let t=minL;t<=maxL;t++)if(cm[t]<.15){while(t+1<=maxL&&cm[t+1]<cm[t])t++;T=t;break;}
  if(T<0){let b=minL;for(let t=minL;t<=maxL;t++)if(cm[t]<cm[b])b=t;if(cm[b]>.4)return -1;T=b;}
  let tt=T;if(T>minL&&T<maxL){const a=cm[T-1],b=cm[T],c=cm[T+1],den=a-2*b+c;if(Math.abs(den)>1e-12)tt=T+.5*(a-c)/den;}
  return 69+12*Math.log2(sr/tt/440);}
/* zones from decoded files: root from the file name, else from the pitch; files on the same root become velocity layers */
function smpZonesFrom(list){const zs=list.map(f=>{const nm=smpNoteFromName(f.name);let root=60,tune=0;if(nm>=0)root=nm;else{const p=smpDetect(f.d,f.sr);if(p>=0){root=Math.round(p);tune=Math.round((p-root)*100);}}
    return {d:f.d,sd:f.sd||null,sr:f.sr,root:clamp(root,0,127),tune,lo:0,hi:127,vlo:0,vhi:127,ls:f.lp?f.lp[0]:0,le:f.lp?f.lp[1]:0,name:f.name};}); // a WAV with its own loop (smpl chunk) keeps it
  zs.sort((a,b)=>a.root-b.root||(a.name<b.name?-1:1));const roots=[...new Set(zs.map(z=>z.root))];
  roots.forEach((r,i)=>{const lo=i?Math.floor((roots[i-1]+r)/2)+1:0,hi=i<roots.length-1?Math.floor((r+roots[i+1])/2):127,L=zs.filter(z=>z.root===r);
    L.forEach((z,j)=>{z.lo=lo;z.hi=hi;z.vlo=Math.round(j*128/L.length);z.vhi=Math.round((j+1)*128/L.length)-1;});});
  return zs;}
function smpSend(o){const b=S.samples&&S.samples[o];send(b?{t:'sample',o,name:b.name,z:b.z}:{t:'sample',o,z:null});smpUpd();}
function smpEngOn(o){const k='abcdef'[o];const e=S.p[k+'.eng'];if(e!==1&&e!==2)setV(k+'.eng',1);}
async function smpLoadBuiltin(o,name,quiet){const zs=await smpBuiltinZones(name);if(!zs){if(!quiet)toast('That built-in sample is missing');return false;}
  S.samples=S.samples||{};S.samples[o]={name,builtin:name,z:zs};smpSend(o);if(!quiet){smpEngOn(o);toast(name+' loaded into '+OSCN['abcdef'[o]]);}return true;}
async function smpLoadFiles(o,files){files=[...files];const sf=files.find(f=>SF_EXT.test(f.name)),sz=files.find(f=>SFZ_EXT.test(f.name));if(sf){sfontPick(o,sf);return;}if(sz){sfzOpen(o,sz,files);return;}
  files=files.filter(f=>AUDIO_EXT.test(f.name)).slice(0,64);if(!files.length){toast('Pick audio files (WAV, AIFF, FLAC, OGG, MP3), a SoundFont (.sf2, .sf3) or an .sfz');return;}
  const list=[];for(const f of files){const ab=await readAB(f).catch(()=>null);if(!ab)continue;const a=await decodeBytes(ab).catch(()=>null);if(!a)continue;const n=Math.min(a.d.length,a.sr*20),lp=wavLoop(ab);list.push({name:f.name,d:a.d.slice(0,n),sd:a.sd?a.sd.slice(0,n):null,sr:a.sr,lp:lp&&lp[1]<=n?lp:null});}
  if(!list.length){toast('Could not read those files');return;}const zs=smpZonesFrom(list);S.samples=S.samples||{};
  S.samples[o]={name:list.length>1?list.length+' samples':list[0].name.replace(/\.[^.]+$/,''),z:zs};smpSend(o);smpEngOn(o);
  toast(list.length>1?list.length+' samples mapped across the keys of '+OSCN['abcdef'[o]]:'Sample loaded into '+OSCN['abcdef'[o]]+', root '+noteName(zs[0].root)+(zs[0].tune?' '+(zs[0].tune>0?'+':'')+zs[0].tune+' ct':''));}
function smpClear(o){if(S.samples)delete S.samples[o];smpSend(o);}
const smpSels=[];
function smpUpd(){for(const s of smpSels)smpFill(s);}
function smpFill(s){const o=+s.dataset.o,b=S.samples&&S.samples[o];s.innerHTML='';
  const add=(v,t)=>s.appendChild(h('option',{value:v,text:t}));add('','No sample');for(const n of SMP_BUILTIN)add('b:'+n,n);
  if(b&&!b.builtin)add('u','File: '+b.name);add('load','Load file (audio, .sf2, .sf3)...');add('map','Load key map (several files)...');add('dir','Load SFZ folder...');if(b){add('wt','Turn into a wavetable');add('clear','Clear');}
  s.value=b?(b.builtin?'b:'+b.builtin:'u'):'';}
function smpSel(o,w){const s=h('select',{class:'sel',id:'smpsel-'+'abcdef'[o]+'-'+smpSels.length,'data-o':o,'data-tip':'Sample: pick a built-in instrument (Dance Piano, Synth Pizz, Aah Stab), load your own file, or several files as a key map. You can also drop files on the oscillator. File names with a note (C4 = MIDI 60) set the root key; without one the pitch is detected.',style:'width:'+w+'px'});
  smpFill(s);smpSels.push(s);
  s.onchange=()=>{const v=s.value;if(v.startsWith('b:'))smpLoadBuiltin(o,v.slice(2));else if(v==='load'||v==='map'){const inp=h('input',{type:'file',accept:'audio/*,.sf2,.sf3,.sfz,.aif,.aiff',style:'display:none'});inp.multiple=v==='map';inp.onchange=()=>smpLoadFiles(o,inp.files);inp.click();smpFill(s);}
    else if(v==='dir'){const inp=h('input',{type:'file',style:'display:none'});inp.webkitdirectory=true;inp.onchange=()=>{const fs=[...inp.files],sz=fs.filter(f=>SFZ_EXT.test(f.name)).sort((a,b)=>a.webkitRelativePath<b.webkitRelativePath?-1:1);if(!sz.length){toast('No .sfz file in that folder');return;}if(sz.length===1){sfzOpen(o,sz[0],fs);return;}dialog('Pick an SFZ',h('div',{class:'col',style:'gap:6px'},sz.map(f=>h('button',{class:'btn',text:f.webkitRelativePath,onclick:()=>{sfzOpen(o,f,fs);$('#dlg').classList.remove('on');}}))),[['Cancel']]);};inp.click();smpFill(s);}
    else if(v==='wt'){smpToTable(o);smpFill(s);}
    else if(v==='clear'||v==='')smpClear(o);};return s;}
function smpDropTarget(el,o){el.addEventListener('dragover',e=>{if(e.dataTransfer&&[...e.dataTransfer.types].includes('Files')){e.preventDefault();el.classList.add('drop');}});
  el.addEventListener('dragleave',()=>el.classList.remove('drop'));el.addEventListener('drop',e=>{el.classList.remove('drop');if(!e.dataTransfer||!e.dataTransfer.files.length)return;e.preventDefault();dropFiles(e.dataTransfer).then(fs=>smpDropChoice(o,fs));});}
/* the sample display: waveform of the zone that C4 plays, the Start and End markers, the loop part */
function smpShownZone(b){if(!b||!b.z||!b.z.length)return null;let best=0,bd=1e9;b.z.forEach((z,i)=>{const dd=(60>=z.lo&&60<=z.hi?0:Math.abs(60-z.root)*4)+(z.vlo>100?1:0);if(dd<bd){bd=dd;best=i;}});return b.z[best];}
function smpMarks(Z,k){const bl=Z.d.length,c={sst:S.p[k+'.sst'],sen:S.p[k+'.sen'],sls:S.p[k+'.sls'],sle:S.p[k+'.sle']};const st=clamp(c.sst,0,1)*(bl-1),en=Math.max(st+16,clamp(c.sen,0,1)*(bl-1));let ls,le;
  if(Z.le>Z.ls+16&&c.sls<=0&&c.sle>=1){ls=Math.max(st,Z.ls);le=Math.min(en,Z.le);}else{ls=st+clamp(c.sls,0,1)*(en-st);le=st+clamp(c.sle,0,1)*(en-st);}return {bl,st,en:Math.min(bl-1,en),ls,le};}
function drawSmp(c,k){const o='abcdef'.indexOf(k),g=c.g,W=c.W,H=c.H,b=S.samples&&S.samples[o];g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);
  if(!b){g.fillStyle=cssv('--dim');g.font='11px "JetBrains Mono",monospace';g.textAlign='center';g.fillText('Drop audio files here, or pick a sample in the menu below',W/2,H/2+4);g.textAlign='left';return;}
  const Z=smpShownZone(b),d=Z.d,n=d.length,mid=H/2+6,amp=H/2-10;
  if(!Z.pk||Z.pk.length!==W*2){Z.pk=new Float32Array(W*2);for(let x=0;x<W;x++){let lo=0,hi=0;const a=Math.floor(x*n/W),e=Math.max(a+1,Math.floor((x+1)*n/W));for(let i=a;i<e;i++){const v=d[i];if(v<lo)lo=v;if(v>hi)hi=v;}Z.pk[x*2]=lo;Z.pk[x*2+1]=hi;}}
  const eng=S.p[k+'.eng'],M=smpMarks(Z,k),X=p=>p/(n-1)*W;
  if(eng===1){g.fillStyle='rgba(0,0,0,.35)';g.fillRect(0,0,X(M.st),H);g.fillRect(X(M.en),0,W-X(M.en),H);
    if((S.p[k+'.sloop']|0)>0&&M.le-M.ls>=16){g.fillStyle='rgba(32,210,170,.13)';g.fillRect(X(M.ls),12,X(M.le)-X(M.ls),H-12);}}
  g.strokeStyle=cssv('--acc');g.lineWidth=1;g.beginPath();for(let x=0;x<W;x++){g.moveTo(x+.5,mid-Z.pk[x*2+1]*amp);g.lineTo(x+.5,mid-Z.pk[x*2]*amp+1);}g.stroke();
  const ln=(p,col,lab)=>{const x=Math.round(X(p))+.5;g.strokeStyle=col;g.beginPath();g.moveTo(x,12);g.lineTo(x,H);g.stroke();g.fillStyle=col;g.font='9px "JetBrains Mono",monospace';g.fillText(lab,Math.min(W-10,x+2),21);};
  if(eng===1){ln(M.st,'#fff','S');ln(M.en,'#fff','E');if((S.p[k+'.sloop']|0)>0){ln(M.ls,'#20d2aa','L');ln(M.le,'#20d2aa','L');}}
  else{const gp=S.p[k+'.gp']*(n-1);ln(gp,'#ff5fb0','G');}
  g.fillStyle=cssv('--dim');g.font='10px "JetBrains Mono",monospace';g.fillText(b.name+(b.z.length>1?'  '+b.z.length+' zones':'')+'  '+(n/Z.sr).toFixed(2)+' s',6,10);}
/* drag the markers on the display */
function smpDispMouse(c,k){let drag=null;const o='abcdef'.indexOf(k);
  c.addEventListener('contextmenu',e=>{const e1=S.p[k+'.eng'];if(e1!==1&&e1!==2)return;e.preventDefault();smpMenu(o,e.clientX,e.clientY);});
  c.addEventListener('dblclick',e=>{const e1=S.p[k+'.eng'];if(e1!==1&&e1!==2)return;e.preventDefault();smpEditor(o);});
  c.addEventListener('pointerdown',e=>{if(e.button===2)return;const e1=S.p[k+'.eng'];if(e1!==1&&e1!==2)return;const b=S.samples&&S.samples[o];if(!b)return;const Z=smpShownZone(b),r=c.getBoundingClientRect(),x=(e.clientX-r.left)/r.width,n=Z.d.length;
    if(e1===2){drag=['gp',0,1];}else{const M=smpMarks(Z,k),pos={sst:M.st/(n-1),sen:M.en/(n-1),sls:M.ls/(n-1),sle:M.le/(n-1)};const keys=(S.p[k+'.sloop']|0)>0?['sst','sen','sls','sle']:['sst','sen'];let best=null,bd=.03;for(const q of keys){const dd=Math.abs(pos[q]-x);if(dd<bd){bd=dd;best=q;}}if(!best)return;drag=[best,M.st/(n-1),M.en/(n-1)];}
    c.setPointerCapture(e.pointerId);e.preventDefault();e.stopPropagation();move(e);});
  const move=e=>{if(!drag)return;const r=c.getBoundingClientRect();let x=clamp((e.clientX-r.left)/r.width,0,1);const [q,a,b]=drag;
    if(q==='sls'||q==='sle'){x=b>a?clamp((x-a)/(b-a),0,1):0;}setV(k+'.'+q,x);};
  c.addEventListener('pointermove',move);c.addEventListener('pointerup',()=>{drag=null;});}
/* audio to wavetable: finds the pitch, then takes 32 single cycles spread from the attack to the end of the sound (each starts on a rising zero crossing),
   stretches each to 2048 points, makes it loop cleanly, removes DC and normalizes it. Same steps as wlFromAudio in the plugin. null when no pitch is found */
function audioToTable(d,sr){const n=d.length,p=smpDetect(d,sr);if(p<0)return null;const P=sr/(440*Math.pow(2,(p-69)/12)),cP=Math.ceil(P);
  let pk=0;for(let i=0;i<n;i++)pk=Math.max(pk,Math.abs(d[i]));let on=0;while(on<n&&Math.abs(d[on])<pk*.1)on++;let end=n-1;while(end>on&&Math.abs(d[end])<pk*.01)end--;end=end-cP-2;if(on+2*cP+4>n)return null;if(end<on)end=on;
  const rd=q=>{const i=Math.floor(q),t=q-i;return d[i]*(1-t)+d[Math.min(n-1,i+1)]*t;},fr=[];
  for(let f=0;f<32;f++){const c=Math.floor(on+(end-on)*f/31);let s=c;const lim=Math.min(n-cP-2,c+cP);while(s<lim&&!(d[s]<=0&&d[s+1]>0))s++;if(s>=lim)s=c;
    const dd=d[s+1]-d[s],s0=s+(dd!==0&&d[s]<=0&&d[s+1]>0?-d[s]/dd:0),a0=rd(s0),a1=rd(s0+P),y=new Float64Array(2048);
    for(let i=0;i<2048;i++)y[i]=rd(s0+P*i/2048)-(a1-a0)*i/2048;let m=0;for(let i=0;i<2048;i++)m+=y[i];m/=2048;let mx=0;for(let i=0;i<2048;i++){y[i]-=m;mx=Math.max(mx,Math.abs(y[i]));}if(mx>1e-9)for(let i=0;i<2048;i++)y[i]/=mx;fr.push(y);}
  return {frames:fr,note:p};}
/* how a sound becomes frames (one setting for Load WAV, Audio to wavetable and Sample to wavetable): 0 Auto, 1 Whole file = 1 frame, 2 One cycle = 1 frame, 256..4096 samples per frame. Same rules as wlFrames in the plugin */
let wlImport=0;
function framesFromAudio(d,sr,mode,wav){const one=f=>Array.from({length:32},()=>Float64Array.from(f));
  if(mode===1||(mode===0&&d.length<=4096))return {frames:one(D.splitFrames(d,d.length)[0]),msg:mode===1?'Whole file as one frame':'Short file, read as one cycle'};
  if(mode===2){const r=audioToTable(d,sr);if(!r)return null;return {frames:one(r.frames[8]),msg:'One cycle, about a quarter into the sound, as one frame'};}
  if(wav)return {frames:D.splitFrames(d,mode>=256?mode:2048),msg:''};
  const r=audioToTable(d,sr);return r?{frames:r.frames,msg:'32 cycles from the attack to the end'}:null;}
function smpToTable(o){const b=S.samples&&S.samples[o];if(!b){toast('Load a sample first');return false;}const Z=smpShownZone(b),r=framesFromAudio(Z.d,Z.sr,wlImport,false);if(!r){toast('No clear pitch found in this sample');return false;}
  applyFrames(o,r.frames,(b.name+'').slice(0,18));setV('abcdef'[o]+'.eng',0);return true;}
