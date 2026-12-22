/* ---------- audio formats, SoundFont (.sf2, .sf3) and SFZ for the sampler, and the drop choice ----------
   Same rules as src/SampleFormats.h in the plugin. Zones: {d, sr, root, tune (cents the sample is sharp), lo, hi, vlo, vhi, ls, le, nl (no loop), g (gain)} */
const AUDIO_EXT=/\.(wav|wave|aif|aiff|aifc|flac|ogg|oga|mp3|m4a|opus)$/i,SF_EXT=/\.(sf2|sf3)$/i,SFZ_EXT=/\.sfz$/i;
/* AIFF and AIFF-C (browsers do not read them): 8, 16, 24, 32 bit integer, 32 and 64 bit float, big or little endian (sowt) */
function aiffDecode(ab){const v=new DataView(ab);if(v.byteLength<12)return null;const id=String.fromCharCode(v.getUint8(0),v.getUint8(1),v.getUint8(2),v.getUint8(3)),ty=String.fromCharCode(v.getUint8(8),v.getUint8(9),v.getUint8(10),v.getUint8(11));
  if(id!=='FORM'||(ty!=='AIFF'&&ty!=='AIFC'))return null;let p=12,ch=1,nf=0,bits=16,sr=44100,comp='NONE',data=-1;
  const f80=o=>{const e=v.getUint16(o)&0x7fff,hi=v.getUint32(o+2),lo=v.getUint32(o+6);if(!e&&!hi&&!lo)return 0;return (hi*4294967296+lo)*Math.pow(2,e-16383-63);};
  while(p+8<=v.byteLength){const cid=String.fromCharCode(v.getUint8(p),v.getUint8(p+1),v.getUint8(p+2),v.getUint8(p+3)),n=v.getUint32(p+4);
    if(cid==='COMM'){ch=v.getUint16(p+8);nf=v.getUint32(p+10);bits=v.getUint16(p+14);sr=f80(p+16);if(ty==='AIFC'&&n>=22)comp=String.fromCharCode(v.getUint8(p+26),v.getUint8(p+27),v.getUint8(p+28),v.getUint8(p+29));}
    else if(cid==='SSND')data=p+16+v.getUint32(p+8);p+=8+n+(n&1);}
  if(data<0||!nf)return null;const le=comp==='sowt',fl=comp==='fl32'||comp==='FL32'||comp==='fl64'||comp==='FL64';if(fl)bits=comp.toLowerCase()==='fl64'?64:32;else if(comp!=='NONE'&&comp!=='sowt')return null;
  const B=bits>>3,d=new Float32Array(nf),sd=ch>1?new Float32Array(nf):null; // sd: half of left minus right (the side), for stereo playback
  for(let i=0;i<nf;i++){let s=0;for(let c=0;c<ch;c++){const o=data+(i*ch+c)*B;if(o+B>v.byteLength)break;let x;
      if(fl)x=B===8?v.getFloat64(o,le):v.getFloat32(o,le);else if(B===1)x=v.getInt8(o)/128;else if(B===2)x=v.getInt16(o,le)/32768;else if(B===3){const a=v.getUint8(o),b=v.getUint8(o+1),c2=v.getUint8(o+2);let y=le?(c2<<16|b<<8|a):(a<<16|b<<8|c2);if(y&0x800000)y-=0x1000000;x=y/8388608;}else x=v.getInt32(o,le)/2147483648;s+=x;if(sd){if(c===0)sd[i]=x*.5;else if(c===1)sd[i]-=x*.5;}}d[i]=s/ch;}
  return sd?{d,sr,sd}:{d,sr};}
/* the loop a WAV file carries (smpl chunk), as [start, end) in frames; null when it has none */
function wavLoop(ab){try{const v=new DataView(ab);if(v.getUint32(0)!==0x52494646||v.getUint32(8)!==0x57415645)return null;let p=12;
  while(p+8<=v.byteLength){const id=v.getUint32(p),n=v.getUint32(p+4,true);if(id===0x736d706c&&n>=60&&v.getUint32(p+8+28,true)>0){const a=v.getUint32(p+8+36+8,true),b=v.getUint32(p+8+36+12,true);return b>a?[a,b+1]:null;}p+=8+n+(n&1);}}catch(e){}return null;}
/* any audio file to mono at its own rate (WAV rate read from the header; AIFF by our own reader) */
function decodeBytes(ab,rate){const a=aiffDecode(ab);if(a)return Promise.resolve(a);return new Promise((ok,no)=>{const C=window.OfflineAudioContext||window.webkitOfflineAudioContext;const wr=rate||wavRate(ab);let ctx;try{ctx=new C(1,1,wr>=8000&&wr<=384000?wr:48000);}catch(e){no(e);return;}
  ctx.decodeAudioData(ab.slice(0),b=>{const d=b.getChannelData(0),m=new Float32Array(d.length);let sd=null;if(b.numberOfChannels>1){const e=b.getChannelData(1);sd=new Float32Array(d.length);for(let i=0;i<d.length;i++){m[i]=(d[i]+e[i])*.5;sd[i]=(d[i]-e[i])*.5;}}else m.set(d);ok(sd?{d:m,sr:b.sampleRate,sd}:{d:m,sr:b.sampleRate});},no);});}
const readAB=f=>new Promise((ok,no)=>{const r=new FileReader();r.onload=()=>ok(r.result);r.onerror=no;r.readAsArrayBuffer(f);});

/* ---- SoundFont 2 and 3 ---- */
function sf2Parse(ab){const v=new DataView(ab),u8=new Uint8Array(ab);const str=(o,n)=>{let s='';for(let i=0;i<n;i++){const c=u8[o+i];if(!c)break;s+=String.fromCharCode(c);}return s.trim();};const four=o=>String.fromCharCode(u8[o],u8[o+1],u8[o+2],u8[o+3]);
  if(four(0)!=='RIFF'||four(8)!=='sfbk')return null;const ck={};
  const walk=(a,b)=>{let p=a;while(p+8<=b){const id=four(p),n=v.getUint32(p+4,true);if(id==='LIST')walk(p+12,p+8+n);else ck[id]={o:p+8,n};p+=8+n+(n&1);}};walk(12,v.byteLength);
  if(!ck.phdr||!ck.pbag||!ck.pgen||!ck.inst||!ck.ibag||!ck.igen||!ck.shdr||!ck.smpl)return null;
  const rec=(c,sz)=>Math.floor(ck[c].n/sz);
  const phdr=[];for(let i=0;i<rec('phdr',38);i++){const o=ck.phdr.o+i*38;phdr.push({name:str(o,20),prog:v.getUint16(o+20,true),bank:v.getUint16(o+22,true),bag:v.getUint16(o+24,true)});}
  const bags=(c)=>{const r=[];for(let i=0;i<rec(c,4);i++)r.push(v.getUint16(ck[c].o+i*4,true));return r;};const pbag=bags('pbag'),ibag=bags('ibag');
  const gens=(c)=>{const r=[];for(let i=0;i<rec(c,4);i++){const o=ck[c].o+i*4;r.push([v.getUint16(o,true),v.getInt16(o+2,true),v.getUint8(o+2),v.getUint8(o+3)]);}return r;};const pgen=gens('pgen'),igen=gens('igen');
  const inst=[];for(let i=0;i<rec('inst',22);i++){const o=ck.inst.o+i*22;inst.push({name:str(o,20),bag:v.getUint16(o+20,true)});}
  const shdr=[];for(let i=0;i<rec('shdr',46);i++){const o=ck.shdr.o+i*46;shdr.push({name:str(o,20),start:v.getUint32(o+20,true),end:v.getUint32(o+24,true),sl:v.getUint32(o+28,true),el:v.getUint32(o+32,true),sr:v.getUint32(o+36,true),pitch:v.getUint8(o+40),corr:v.getInt8(o+41),link:v.getUint16(o+42,true),type:v.getUint16(o+44,true)});}
  const presets=phdr.slice(0,-1).map((p,i)=>({i,name:p.name,bank:p.bank,prog:p.prog})).sort((a,b)=>a.bank-b.bank||a.prog-b.prog);
  return {ab,v,ck,phdr,pbag,ibag,pgen,igen,inst,shdr,presets};}
/* generators of one zone: oper -> [signed amount, low byte, high byte] */
function sfZone(G,a,b){const z={};for(let i=a;i<b&&i<G.length;i++)z[G[i][0]]=G[i];return z;}
/* the zones of one preset (index into phdr), before the sample data is read */
function sf2Zones(F,pi){const out=[],P=F.phdr[pi];if(!P||pi+1>=F.phdr.length)return out;const pb0=P.bag,pb1=F.phdr[pi+1].bag;let pglob={};
  const rng=(z,k)=>z[k]?[z[k][2],z[k][3]]:[0,127],val=(z,k,d)=>z[k]?z[k][1]:d;
  for(let b=pb0;b<pb1;b++){const pz=Object.assign({},pglob,sfZone(F.pgen,F.pbag[b],F.pbag[b+1]));if(!pz[41]){if(b===pb0)pglob=sfZone(F.pgen,F.pbag[b],F.pbag[b+1]);continue;}
    const ii=pz[41][1]&0xffff,I=F.inst[ii],I2=F.inst[ii+1];if(!I||!I2)continue;let iglob={};
    for(let c=I.bag;c<I2.bag;c++){const iz=Object.assign({},iglob,sfZone(F.igen,F.ibag[c],F.ibag[c+1]));if(!iz[53]){if(c===I.bag)iglob=sfZone(F.igen,F.ibag[c],F.ibag[c+1]);continue;}
      const kr=rng(iz,43),kp=rng(pz,43),vr=rng(iz,44),vp=rng(pz,44),lo=Math.max(kr[0],kp[0]),hi=Math.min(kr[1],kp[1]),vlo=Math.max(vr[0],vp[0]),vhi=Math.min(vr[1],vp[1]);if(lo>hi||vlo>vhi)continue;
      const si=iz[53][1]&0xffff,S=F.shdr[si];if(!S||(S.type&0x8000))continue;if((S.type&7)===2&&S.link<F.shdr.length&&(F.shdr[S.link].type&7)===4)continue; // the right half of a stereo pair: mixed into its left half
      const ov=val(iz,58,-1),root=ov>=0?ov:(S.pitch<=127?S.pitch:60),tune=-((val(iz,51,0)+val(pz,51,0))*100+val(iz,52,0)+val(pz,52,0)+S.corr),att=Math.max(0,val(iz,48,0)+val(pz,48,0)),lm=val(iz,54,0)&3;
      const off=(k,kc)=>val(iz,k,0)+32768*val(iz,kc,0);
      out.push({si,lo,hi,vlo,vhi,root,tune,g:Math.pow(10,-att/200),nl:!(lm===1||lm===3),os:off(0,4),oe:off(1,12),ols:off(2,45),ole:off(3,50)});}}
  return out;}
/* one sample of the font as mono floats: 16 bit (plus 24 bit sm24), or Ogg Vorbis in .sf3; a stereo left sample gets its right half mixed in */
async function sf2Sample(F,si,cache){if(cache[si])return cache[si];const S=F.shdr[si],v=F.v,o=F.ck.smpl.o;let d,sd=null;
  const one=async(s)=>{if(s.type&0x10){const bytes=F.ab.slice(o+s.start,o+s.end);const a=await decodeBytes(bytes,s.sr).catch(()=>null);if(!a){sf2Sample.skipped=(sf2Sample.skipped||0)+1;return {d:new Float32Array(0),sr:s.sr,rel:true,sd:null};}return {d:a.d,sr:a.sr,rel:true,sd:a.sd||null};} // the browser cannot decode some very short Vorbis samples: they are left out here (the plugin reads them)
    const n=Math.max(0,s.end-s.start),x=new Float32Array(n),sm=F.ck.sm24;for(let i=0;i<n;i++){const k=s.start+i;if(o+k*2+1>=v.byteLength)break;let y=v.getInt16(o+k*2,true)*256;if(sm&&sm.o+k<v.byteLength)y+=v.getUint8(sm.o+k);x[i]=y/8388608;}return {d:x,sr:s.sr,rel:false};};
  const a=await one(S);if((S.type&7)===4&&S.link<F.shdr.length&&(F.shdr[S.link].type&7)===2){const b=await one(F.shdr[S.link]);const n=Math.min(a.d.length,b.d.length);d=new Float32Array(n);sd=new Float32Array(n);for(let i=0;i<n;i++){d[i]=(a.d[i]+b.d[i])*.5;sd[i]=(a.d[i]-b.d[i])*.5;}}else{d=a.d;sd=a.sd||null;} // a linked left and right pair becomes one stereo zone
  return cache[si]={d,sr:a.sr,rel:a.rel,sd};}
async function sf2Load(F,pi){const zs=sf2Zones(F,pi),cache={},out=[];
  for(const z of zs){const S=F.shdr[z.si],A=await sf2Sample(F,z.si,cache);const n=A.d.length;if(n<2)continue;
    // in .sf2 the sample start and loop points count from the start of the whole sample data; in .sf3 (compressed) the loop points count from the start of this sample
    const ls0=A.rel?S.sl:S.sl-S.start,le0=A.rel?S.el:S.el-S.start;const a=clamp(z.os,0,n-1),b=clamp(n+z.oe,a+1,n);const d=A.d.subarray(a,b),sd=A.sd?A.sd.subarray(a,b):null;
    const ls=clamp(ls0+z.ols-a,0,d.length),le=clamp(le0+z.ole-a,0,d.length);
    out.push({d,sd,sr:A.sr,root:z.root,tune:z.tune,lo:z.lo,hi:z.hi,vlo:z.vlo,vhi:z.vhi,ls:z.nl||le-ls<16?0:ls,le:z.nl||le-ls<16?0:le,nl:z.nl||le-ls<16,g:z.g});}
  return out;}

/* ---- SFZ: a text map of sample files ---- */
const SFZ_NOTE={c:0,d:2,e:4,f:5,g:7,a:9,b:11};
function sfzNote(s){s=String(s).trim().toLowerCase();if(/^-?\d+$/.test(s))return +s;const m=s.match(/^([a-g])(#|b)?(-?\d+)$/);if(!m)return NaN;return (+m[3]+1)*12+SFZ_NOTE[m[1]]+(m[2]==='#'?1:m[2]==='b'?-1:0);}
/* regions with their opcodes merged from control, global, master and group; sample paths as written */
function sfzParse(text){text=text.replace(/\/\*[\s\S]*?\*\//g,' ').replace(/\/\/[^\n]*/g,' ');const defs={};
  text=text.replace(/^[ \t]*#define[ \t]+(\$\w+)[ \t]+([^\r\n]+)/gm,(m,k,v)=>{defs[k]=v.trim();return ' ';});for(const k of Object.keys(defs).sort((a,b)=>b.length-a.length))text=text.split(k).join(defs[k]);
  const L={control:{},global:{},master:{},group:{}},out=[];let cur=null,head='';
  const re=/<(\w+)>|(\w+)=/g;let m,last=null;const toks=[];while((m=re.exec(text))){if(last)last.end=m.index;if(m[1])toks.push(last={h:m[1].toLowerCase(),end:text.length});else toks.push(last={k:m[2].toLowerCase(),at:re.lastIndex,end:text.length});}
  for(const t of toks){if(t.h){head=t.h;if(head==='region'){cur=Object.assign({},L.control,L.global,L.master,L.group);out.push(cur);}else if(L[head]){if(head==='global'){L.global={};L.master={};L.group={};}else if(head==='master'){L.master={};L.group={};}else if(head==='group')L.group={};else if(head==='control')L.control={};cur=null;}else cur=null;continue;}
    let val=text.slice(t.at,t.end);val=t.k==='sample'?val.replace(/[\r\n].*$/s,'').trim():val.trim().split(/\s+/)[0]||'';
    if(head==='region'&&cur)cur[t.k]=val;else if(L[head])L[head][t.k]=val;}
  return out;}
/* zones from parsed regions; files: Map of lower-case relative path (and bare name) -> File */
async function sfzLoad(regs,files,base){const out=[],cache={};
  const find=p=>{p=(base+p).replace(/\\/g,'/').replace(/\/\.\//g,'/');let q=p;while(/[^/]+\/\.\.\//.test(q))q=q.replace(/[^/]+\/\.\.\//,'');q=q.replace(/^\.\//,'').toLowerCase();return files.get(q)||files.get(q.split('/').pop());};
  for(const r of regs){if(!r.sample||r.sample.startsWith('*'))continue;const path=(r.default_path||'')+r.sample,f=find(path);if(!f)continue;
    if(!cache[path]){const ab=await readAB(f);const a=await decodeBytes(ab).catch(()=>null);if(!a)continue;cache[path]={d:a.d,sd:a.sd||null,sr:a.sr,lp:wavLoop(ab)};}
    const A=cache[path],num=(k,d)=>{const x=parseFloat(r[k]);return isFinite(x)?x:d;},note=(k,d)=>{if(r[k]===undefined)return d;const x=sfzNote(r[k]);return isFinite(x)?x:d;};
    let lo=note('lokey',0),hi=note('hikey',127),pc=note('pitch_keycenter',60);if(r.key!==undefined){const k=sfzNote(r.key);if(isFinite(k)){lo=hi=pc=k;if(r.pitch_keycenter!==undefined)pc=note('pitch_keycenter',k);}}
    const n=A.d.length,a=clamp(Math.round(num('offset',0)),0,n-1),b=clamp(r.end!==undefined?Math.round(num('end',n-1))+1:n,a+1,n),d=A.d.subarray(a,b),sd=A.sd?A.sd.subarray(a,b):null;
    const lm=(r.loop_mode||r.loopmode||'').toLowerCase();let ls=-1,le=-1;
    if(r.loop_start!==undefined||r.loopstart!==undefined){ls=num('loop_start',num('loopstart',0));le=num('loop_end',num('loopend',n-1))+1;}else if(A.lp){ls=A.lp[0];le=A.lp[1];}
    const loops=lm==='loop_continuous'||lm==='loop_sustain'||(lm===''&&ls>=0);ls-=a;le-=a;
    const ok=loops&&ls>=0&&le-ls>=16&&le<=d.length;
    out.push({d,sd,sr:A.sr,root:clamp(pc,0,127),tune:-(num('tune',0)+num('transpose',0)*100),lo:clamp(lo,0,127),hi:clamp(hi,0,127),vlo:clamp(num('lovel',0),0,127),vhi:clamp(num('hivel',127),0,127),ls:ok?ls:0,le:ok?le:0,nl:!ok,g:Math.pow(10,num('volume',0)/20)});}
  return out;}

/* ---- loading into an oscillator ---- */
function smpZoneSummary(zs){return zs.map(z=>{let a=0;for(const x of z.d)a+=Math.abs(x);return [a.toFixed(2),z.root,z.lo,z.hi,z.vlo,z.vhi,z.d.length,Math.round(z.ls),Math.round(z.le),z.nl?1:0,Math.round(z.tune),z.g.toFixed(3)].join(' ')+(z.sd&&z.sd.length===z.d.length&&z.sd.length?(()=>{let b=0;for(const x of z.sd)b+=Math.abs(x);return ' st '+b.toFixed(2);})():'');}).join('\n');}
function smpSetZones(o,zs,name){if(!zs.length){toast('Nothing playable found in '+name);return false;}S.samples=S.samples||{};S.samples[o]={name,z:zs};smpSend(o);smpEngOn(o);
  const k='abcdef'[o];if(zs.some(z=>!z.nl)&&!(S.p[k+'.sloop']>0))setV(k+'.sloop',1);toast(name+': '+zs.length+(zs.length>1?' zones':' zone')+' in '+OSCN[k]);return true;}
async function sfontPick(o,file){const ab=await readAB(file);const F=sf2Parse(ab);if(!F||!F.presets.length){toast('That SoundFont could not be read');return;}
  if(F.presets.length===1){smpSetZones(o,await sf2Load(F,F.presets[0].i),F.presets[0].name);return;}
  const sel=h('select',{class:'sel',size:12,style:'width:340px'},F.presets.map(p=>h('option',{value:p.i,text:String(p.bank).padStart(3,'0')+':'+String(p.prog).padStart(3,'0')+'  '+p.name})));sel.selectedIndex=0;
  const go=async()=>{const p=F.presets.find(x=>x.i===+sel.value);if(p)smpSetZones(o,await sf2Load(F,p.i),p.name);};sel.ondblclick=()=>{go();$('#dlg').classList.remove('on');};
  dialog(file.name+': pick an instrument',h('div',{class:'col',style:'gap:6px'},[h('span',{class:'cap',text:F.presets.length+' presets (bank:program)'}),sel]),[['Cancel'],['Load',()=>{go();},1]]);}
async function sfzOpen(o,sfz,all){const text=await sfz.text();const regs=sfzParse(text);const map=new Map();
  const rel=f=>(f.relPath||f.webkitRelativePath||f.name).replace(/\\/g,'/');const sd=rel(sfz).split('/').slice(0,-1).join('/');
  for(const f of all){let r=rel(f);if(sd&&r.toLowerCase().startsWith(sd.toLowerCase()+'/'))r=r.slice(sd.length+1);map.set(r.toLowerCase(),f);if(!map.has(f.name.toLowerCase()))map.set(f.name.toLowerCase(),f);}
  const zs=await sfzLoad(regs,map,'');if(!zs.length&&regs.length){toast('Drop the .sfz together with its sample files (or its whole folder)');return;}smpSetZones(o,zs,sfz.name.replace(/\.sfz$/i,''));}
/* files from a drop, folders included (each File gets relPath) */
async function dropFiles(dt){const out=[],items=[...(dt.items||[])].map(i=>i.webkitGetAsEntry&&i.webkitGetAsEntry()).filter(Boolean);
  if(!items.length)return [...dt.files];
  const walk=(e,p)=>new Promise(ok=>{if(e.isFile)e.file(f=>{f.relPath=p+f.name;out.push(f);ok();},()=>ok());else if(e.isDirectory){const r=e.createReader(),all=[];const next=()=>r.readEntries(async es=>{if(!es.length){for(const c of all)await walk(c,p+e.name+'/');ok();}else{all.push(...es);next();}},()=>ok());next();}else ok();});
  for(const e of items)await walk(e,'');return out;}
/* what to do with dropped files: SoundFont and SFZ load as instruments; audio files get the choice */
async function smpDropChoice(o,files){const sf=files.find(f=>SF_EXT.test(f.name)),sz=files.find(f=>SFZ_EXT.test(f.name)),au=files.filter(f=>AUDIO_EXT.test(f.name));
  if(sf){sfontPick(o,sf);return;}if(sz){sfzOpen(o,sz,files);return;}if(!au.length){toast('Drop audio files (WAV, AIFF, FLAC, OGG, MP3), a SoundFont (.sf2, .sf3) or an .sfz');return;}
  const k='abcdef'[o],one=au.length===1,wt=(mode)=>async()=>{const ab=await readAB(au[0]);const a=await decodeBytes(ab).catch(()=>null);if(!a){toast('Could not read that audio file');return;}
    const r=framesFromAudio(a.d.slice(0,Math.min(a.d.length,a.sr*20)),a.sr,mode,mode>=256);if(!r){toast('No clear pitch found in that file');return;}applyFrames(o,r.frames,au[0].name.replace(/\.[^.]+$/,'').slice(0,18));setV(k+'.eng',0);if(r.msg)toast(r.msg);};
  const B=(t,tip,fn)=>h('button',{class:'btn',text:t,'data-tip':tip,style:'text-align:left',onclick:()=>{fn();$('#dlg').classList.remove('on');}});
  dialog((one?au[0].name:au.length+' files')+' on '+OSCN[k],h('div',{class:'col',style:'gap:6px;min-width:330px'},[
    B(one?'Sample: play it across the keys':'Sample: key map of the '+au.length+' files','Plays the sound on every key (several files: each on its own keys, from the note in the name or the pitch).',()=>smpLoadFiles(o,au)),
    B('Granular','The same sound in the Granular engine.',async()=>{await smpLoadFiles(o,au);setV(k+'.eng',2);}),
    ...(one?[h('span',{class:'cap',text:'Wavetable'}),B('Auto (short = 1 frame)','A short file is one frame, a longer one becomes 32 cycles found by pitch.',wt(0)),B('Whole file = 1 frame','The whole file squeezed into one wave.',wt(1)),B('One cycle = 1 frame','One cycle about a quarter into the sound.',wt(2)),B('32 cycles found by pitch','From the attack to the end.',async()=>{const ab=await readAB(au[0]);const a=await decodeBytes(ab).catch(()=>null);if(!a)return;const r=audioToTable(a.d.slice(0,Math.min(a.d.length,a.sr*20)),a.sr);if(!r){toast('No clear pitch found in that file');return;}applyFrames(o,r.frames,au[0].name.replace(/\.[^.]+$/,'').slice(0,18));setV(k+'.eng',0);}),B('Cut every 2048 samples','Each 2048 samples of the file is one frame.',wt(2048))]:[])]),[['Cancel']]);}
