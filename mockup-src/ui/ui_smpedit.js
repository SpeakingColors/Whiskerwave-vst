/* ---------- sample edits: right-click menu on the sample display and the Sample editor (same code as SampleEdit.h in the plugin) ----------
   Edits are a list of short codes applied in order to the sound as it was loaded (b.raw), so they can be undone, are saved with the patch (smpe)
   and give the same result in the mockup and the plugin. */
const SMPED=[['norm','Normalize','Raises the sound so its loudest peak sits at -0.3 dB.'],['rev','Reverse','Plays the sound backwards. Loop points are mirrored.'],
 ['fi','Fade in','Fades the first 10 ms in, to remove a click at the start.'],['fo','Fade out','Fades the last 15 percent out (at most 300 ms), for a smooth end.'],
 ['trim','Trim silence','Cuts the silence (below -60 dB of the peak) at the start and the end.'],['dc','Remove DC offset','Removes a constant offset, which can cause clicks and wastes headroom.'],
 ['up3','Gain +3 dB','Makes the sound 3 dB louder.'],['dn3','Gain -3 dB','Makes the sound 3 dB quieter.']];
function smpEditZone(z,op){let d=z.d;const n=d.length;if(!n)return;const sd=z.sd&&z.sd.length===n?z.sd:null; // sd: the side of a stereo sample (left = d + sd, right = d - sd): every edit treats it the same way
  const pkOf=()=>{let pk=0;for(let i=0;i<n;i++)pk=Math.max(pk,sd?Math.max(Math.abs(d[i]+sd[i]),Math.abs(d[i]-sd[i])):Math.abs(d[i]));return pk;};
  if(op==='norm'){const pk=pkOf();if(pk>1e-6){const g=Math.fround(Math.pow(10,-.3/20)/pk);for(let i=0;i<n;i++){d[i]*=g;if(sd)sd[i]*=g;}}}
  else if(op==='rev'){d.reverse();if(sd)sd.reverse();if(z.le>z.ls){const ls=z.ls,le=z.le;z.ls=Math.max(0,n-le);z.le=Math.min(n,n-ls);}}
  else if(op==='fi'){const m=Math.min(n,Math.round(z.sr*.01));for(let i=0;i<m;i++){const g=Math.fround(i/m);d[i]*=g;if(sd)sd[i]*=g;}}
  else if(op==='fo'){const m=Math.min(n,Math.round(z.sr*.3),Math.max(1,Math.round(n*.15)));for(let i=0;i<m;i++){const g=Math.fround(i/m);d[n-1-i]*=g;if(sd)sd[n-1-i]*=g;}}
  else if(op==='trim'){let pk=0;for(let i=0;i<n;i++)pk=Math.max(pk,Math.abs(d[i]));if(pk<1e-6)return;const th=Math.fround(pk*.001);let a=0;while(a<n&&Math.abs(d[a])<th)a++;let b=n-1;while(b>a&&Math.abs(d[b])<th)b--;
    a=Math.max(0,a-Math.round(z.sr*.001));b=Math.min(n-1,b+Math.round(z.sr*.005));if(a===0&&b===n-1)return;z.d=d.slice(a,b+1);if(sd)z.sd=sd.slice(a,b+1);const m=z.d.length;
    if(z.le>z.ls){z.ls=clamp(z.ls-a,0,m);z.le=clamp(z.le-a,0,m);if(z.le<=z.ls){z.ls=0;z.le=0;}}}
  else if(op==='dc'){for(const x of sd?[d,sd]:[d]){let s=0;for(let i=0;i<n;i++)s+=x[i];const m=Math.fround(s/n);for(let i=0;i<n;i++)x[i]-=m;}}
  else if(op==='up3'||op==='dn3'){const g=Math.fround(Math.pow(10,(op==='up3'?3:-3)/20));for(let i=0;i<n;i++){d[i]*=g;if(sd)sd[i]*=g;}}}
function smpApplyEdits(zs,edits){const out=zs.map(z=>Object.assign({},z,{d:Float32Array.from(z.d)},z.sd?{sd:Float32Array.from(z.sd)}:{}));if(!edits)return out;for(const op of edits.split(','))if(SMPED.some(e=>e[0]===op))for(const z of out)smpEditZone(z,op);return out;}
function smpSetEdits(o,edits){const b=S.samples&&S.samples[o];if(!b)return;if(!b.raw)b.raw=b.z;b.edits=edits||'';b.z=smpApplyEdits(b.raw,b.edits);smpSend(o);smpEdRedraw();}
function smpOp(o,op){const b=S.samples&&S.samples[o];if(!b)return;const L=(b.edits||'').split(',').filter(Boolean);
  if(op==='undo'){if(!L.length)return;L.pop();}else if(op==='revert')L.length=0;else L.push(op);smpSetEdits(o,L.join(','));if(typeof histMark==='function')histMark('Sample edit');}
function smpMenu(o,x,y){const old=$('#kmenu');if(old)old.remove();const b=S.samples&&S.samples[o];const m=h('div',{id:'kmenu'});
  const close=()=>{m.remove();document.removeEventListener('pointerdown',off,true);};const off=ev=>{if(!m.contains(ev.target))close();};
  const item=(t,fn,tip,en)=>h('div',{class:'kmi'+(en===false?' dis':''),'data-tip':tip||'',style:en===false?'opacity:.45;pointer-events:none':'',onclick:()=>{fn();close();}},[h('span',{text:t})]);
  m.appendChild(h('div',{class:'kmh',text:b?'Sample: '+b.name:'No sample loaded'}));
  m.appendChild(item('Edit sample...',()=>smpEditor(o),'Opens the sample editor: a big view of the sound and every edit.',!!b));
  for(const e of SMPED)m.appendChild(item(e[1],()=>smpOp(o,e[0]),e[2],!!b));
  const has=!!(b&&b.edits);m.appendChild(item('Undo last edit',()=>smpOp(o,'undo'),'Takes back the last edit.',has));m.appendChild(item('Revert to the original',()=>smpOp(o,'revert'),'Removes every edit: back to the sound as it was loaded.',has));
  document.body.appendChild(m);const w=m.offsetWidth,hh=m.offsetHeight;m.style.left=Math.max(4,Math.min(innerWidth-w-4,x))+'px';m.style.top=Math.max(4,Math.min(innerHeight-hh-4,y))+'px';
  setTimeout(()=>document.addEventListener('pointerdown',off,true),30);}
let smpEdCv=null,smpEdO=0,smpEdInfo=null;
function smpEdRedraw(){if(!smpEdCv||!smpEdCv.isConnected)return;const c=smpEdCv,g=c.getContext('2d'),W=c.width,H=c.height,b=S.samples&&S.samples[smpEdO];g.fillStyle=cssv('--disp')||'#06080a';g.fillRect(0,0,W,H);
  const mid=H/2,hh=H*.46;g.strokeStyle='#2b2d34';g.lineWidth=1;g.beginPath();g.moveTo(0,mid);g.lineTo(W,mid);g.stroke();
  g.font='11px '+(cssv('--mono')||'monospace');g.fillStyle='#a9adb8';g.textAlign='right';
  for(const db of [0,-6,-12]){const a=Math.pow(10,db/20)*hh;g.globalAlpha=.5;g.beginPath();g.moveTo(0,mid-a);g.lineTo(W,mid-a);g.moveTo(0,mid+a);g.lineTo(W,mid+a);g.stroke();g.globalAlpha=1;g.fillText(db+' dB',W-6,mid-a-3);}
  if(!b){g.textAlign='center';g.fillText('No sample loaded. Pick one in the sample menu of this oscillator.',W/2,mid);if(smpEdInfo)smpEdInfo.textContent='';return;}
  const Z=smpShownZone(b),d=Z.d,n=d.length;let pk=0;for(let i=0;i<n;i++)pk=Math.max(pk,Math.abs(d[i]));
  g.strokeStyle=cssv('--acc')||'#02EBBA';g.globalAlpha=.85;g.beginPath();for(let x=0;x<W;x++){const a=Math.floor(x*n/W),e=Math.max(a+1,Math.floor((x+1)*n/W));let lo=0,hi=0;for(let i=a;i<e&&i<n;i++){if(d[i]<lo)lo=d[i];if(d[i]>hi)hi=d[i];}g.moveTo(x+.5,mid-hi*hh);g.lineTo(x+.5,mid-lo*hh+1);}g.stroke();g.globalAlpha=1;
  if(Z.le>Z.ls){g.strokeStyle='#f5c84a';for(const m of [Z.ls,Z.le]){const x=m/n*W;g.beginPath();g.moveTo(x,0);g.lineTo(x,H);g.stroke();}}
  g.textAlign='left';g.fillStyle='#a9adb8';g.fillText((n/Z.sr).toFixed(2)+' s   peak '+(pk>1e-6?(20*Math.log10(pk)).toFixed(1)+' dB':'silent'),8,14);
  if(smpEdInfo){const L=(b.edits||'').split(',').filter(Boolean).map(c=>(SMPED.find(e=>e[0]===c)||[c,c])[1]);smpEdInfo.textContent=L.length?'Edits, in order: '+L.join(', '):'No edits: the original sound.';}}
function smpEditor(o){smpEdO=o;const b=S.samples&&S.samples[o];smpEdCv=h('canvas',{width:800,height:300,style:'width:100%;height:300px;border:1px solid #2b2d34;border-radius:5px;display:block'});
  smpEdInfo=h('div',{class:'dim',style:'font-size:11px;margin-top:6px'});
  const btn=(t,op,tip)=>h('button',{class:'btn sm','data-tip':tip,text:t,onclick:()=>smpOp(o,op)});
  const row=h('div',{class:'row',style:'gap:4px;flex-wrap:wrap;margin-top:8px'},SMPED.map(e=>btn(e[1],e[0],e[2])).concat([btn('Undo','undo','Takes back the last edit.'),btn('Revert','revert','Removes every edit: back to the sound as it was loaded.')]));
  dialog('Sample editor, OSC '+'ABCDEF'[o]+(b?'   '+b.name:''),h('div',{style:'width:820px'},[smpEdCv,row,smpEdInfo]));smpEdRedraw();}
