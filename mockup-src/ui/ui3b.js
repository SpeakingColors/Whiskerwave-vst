/* ---------- FX rack v2 (v1.9.16): every effect of the chain is a rack strip, stacked and scrollable; controls sit in named groups; each effect has its own display ---------- */
const FXDISP={};
const fxMapT=[2,4,0,8,6,3,1,9];
function fxDisplay(n){const f=FXDISP[n.type];if(!f)return fxDisplay0(n);const c=cv(320,150);c.dataset.fx=n.id;c.dataset.tip='Live display of this effect.';
  const t=n.type,g=c.g,W=c.W,H=c.H,x={n,c,g,W,H,P:k=>n.p[k]===undefined?FXDEF[t].ps[k].d:n.p[k],set:(k,v)=>setV('fx:'+n.id+':'+k,v),
    col:k=>cssv(k),clear:()=>{g.clearRect(0,0,W,H);g.fillStyle=cssv('--disp');g.fillRect(0,0,W,H);g.strokeStyle=cssv('--grid');g.lineWidth=1;g.fillStyle=cssv('--dim');g.font='9px JetBrains Mono,monospace';g.globalAlpha=1;g.setLineDash([]);},
    fx:f=>(c._fh||freqHover(c,px=>20*Math.pow(1000,(px-30)/(W-36))),30+Math.log(f/20)/Math.log(1000)*(W-36)),xf:px=>20*Math.pow(1000,clamp((px-30)/(W-36),0,1)),
    fgrid:()=>{freqHover(c,px=>20*Math.pow(1000,(px-30)/(W-36)));for(const f of [50,100,200,500,1000,2000,5000,10000]){const X=x.fx(f);g.strokeStyle=cssv('--grid');g.beginPath();g.moveTo(X,0);g.lineTo(X,H-11);g.stroke();g.fillStyle=cssv('--dim');g.fillText(fmtHz(f),X-8,H-2);}},
    vis:()=>S.V&&S.V.fxv&&S.V.fxv[n.id]||null,gr:()=>S.V&&S.V.nodes?S.V.nodes[n.id]||0:0,cap:(s,col)=>{g.fillStyle=cssv(col||'--acc4');g.fillText(s,34,11);}};
  f(x);return c;}
/* biquad magnitude in dB (RBJ peak and shelves) */
function bqMag(type,fc,gdb,q,f){const sr=44100,A=Math.pow(10,gdb/40),w0=2*Math.PI*fc/sr,cs=Math.cos(w0),sn=Math.sin(w0),al=sn/(2*q);let b0,b1,b2,a0,a1,a2;
  if(type==='peak'){b0=1+al*A;b1=-2*cs;b2=1-al*A;a0=1+al/A;a1=-2*cs;a2=1-al/A;}
  else{const sa=2*Math.sqrt(A)*al;if(type==='ls'){b0=A*((A+1)-(A-1)*cs+sa);b1=2*A*((A-1)-(A+1)*cs);b2=A*((A+1)-(A-1)*cs-sa);a0=(A+1)+(A-1)*cs+sa;a1=-2*((A-1)+(A+1)*cs);a2=(A+1)+(A-1)*cs-sa;}
    else{b0=A*((A+1)+(A-1)*cs+sa);b1=-2*A*((A-1)+(A+1)*cs);b2=A*((A+1)+(A-1)*cs-sa);a0=(A+1)-(A-1)*cs+sa;a1=2*((A-1)-(A+1)*cs);a2=(A+1)-(A-1)*cs-sa;}}
  const w=2*Math.PI*f/sr,c1=Math.cos(w),s1=Math.sin(w),c2=Math.cos(2*w),s2=Math.sin(2*w),nr=b0+b1*c1+b2*c2,ni=-(b1*s1+b2*s2),dr=a0+a1*c1+a2*c2,di=-(a1*s1+a2*s2);return 10*Math.log10((nr*nr+ni*ni)/(dr*dr+di*di));}
/* spectrum of the master output, shared by the EQ graphs */
let fxSpecT=0,fxSpec=null;
function fxSpectrum(){const now=performance.now();if(fxSpec&&now-fxSpecT<45)return fxSpec;fxSpecT=now;const sc=S.V&&S.V.scope;if(!sc)return fxSpec=null;const N=2048,re=new Float64Array(N),im=new Float64Array(N);
  for(let i=0;i<N;i++)re[i]=sc[i]*(.5-.5*Math.cos(2*Math.PI*i/N));D.fft(re,im);const o=new Float32Array(N/2);for(let k=1;k<N/2;k++)o[k]=10*Math.log10((re[k]*re[k]+im[k]*im[k])/(N*N/16)+1e-12);
  if(fxSpec&&fxSpec.length===o.length)for(let k=0;k<o.length;k++)o[k]=Math.max(o[k],fxSpec[k]-1.5);return fxSpec=o;}
function fxDrawSpec(x,top){const sp=fxSpectrum(),g=x.g;if(!sp)return;g.beginPath();g.moveTo(30,x.H-11);for(let X=30;X<x.W-4;X+=2){const f=x.xf(X),k=clamp(Math.round(f/44100*2048),1,1023),y=clamp((x.H-11)-(sp[k]+78)/78*(x.H-11-top),top,x.H-11);g.lineTo(X,y);}
  g.lineTo(x.W-4,x.H-11);g.closePath();g.fillStyle=cssv('--dim');g.globalAlpha=.18;g.fill();g.globalAlpha=1;}
/* ---- graphic EQ and dynamic EQ: curve, coloured band shapes, dots you can drag, a readout for the band under the mouse ---- */
function fxEqGraph(x,dyn,mode){mode=mode||0;const {g,W,H,P,c,n}=x,R=18,toY=db=>(H-11)/2-db/R*((H-11)/2-6),toDb=y=>-(y-(H-11)/2)/((H-11)/2-6)*R,COL=['--m1','--acc2','--m3','--acc4','--m2','--acc'];
  const bands=dyn?[1,2,3].map(k=>({k,t:'peak',f:'f'+k,gk:'g'+k,q:'q'+k,r:'r'+k,th:'t'+k,name:'Band '+k})):
    [{t:'hp',f:'hp',name:'High-pass'},{t:mode===3?'peak':'ls',f:'lf',gk:'lg',name:mode===3?'Low bell':'Low shelf'},{t:'peak',f:'m1f',gk:'m1g',q:'m1q',name:'Mid 1'},{t:'peak',f:'m2f',gk:'m2g',q:'m2q',name:'Mid 2'},{t:mode===3?'peak':'hs',f:'hf',gk:'hg',name:mode===3?'High bell':'High shelf'},{t:'lp',f:'lp',name:'Low-pass'}];
  let hot=-1,drag=null;
  const bdb=(b,f,extra)=>{if(b.t==='hp'||b.t==='lp'){const r=b.t==='hp'?f/P(b.f):P(b.f)/f; // Analog: one 12 dB section (Q .6), Digital: Butterworth 24 dB, others as before
      if(mode===1)return 10*Math.log10(Math.pow(r,4)/(Math.pow(1-r*r,2)+Math.pow(r/.6,2)));if(mode===2)return 10*Math.log10(Math.pow(r,8)/(1+Math.pow(r,8)));return 10*Math.log10(Math.pow(r,4)/(1+Math.pow(r,4)));}
    const gd=(b.gk?P(b.gk):0)+(extra||0);if(Math.abs(gd)<.01)return 0;let q=b.q?P(b.q):(mode===3?1:mode===1?1:.7);if(mode===1&&b.q)q*=.4+.6*Math.min(1,Math.abs(gd)/12);return bqMag(b.t,P(b.f),gd,q,f);};
  const dotY=b=>b.gk?toY(P(b.gk)):toY(0);
  c.draw=()=>{x.clear();x.fgrid();for(const db of [-12,-6,0,6,12]){const y=toY(db);g.strokeStyle=cssv('--grid');g.globalAlpha=db?1:.9;g.beginPath();g.moveTo(30,y);g.lineTo(W-4,y);g.stroke();g.fillStyle=cssv(db?'--dim':'--acc4');g.fillText((db>0?'+':'')+db,4,y+3);}g.globalAlpha=1;
    fxDrawSpec(x,4);const live=dyn?x.vis():null;
    bands.forEach((b,i)=>{const col=cssv(COL[i%COL.length]);if(b.t==='hp'||b.t==='lp'){if((b.t==='hp'&&P(b.f)<=21)||(b.t==='lp'&&P(b.f)>=19900))return;}
      g.beginPath();g.moveTo(30,toY(0));for(let X=30;X<W-4;X+=2)g.lineTo(X,clamp(toY(bdb(b,x.xf(X))),2,H-12));g.lineTo(W-4,toY(0));g.closePath();g.fillStyle=col;g.globalAlpha=hot===i?.3:.16;g.fill();g.globalAlpha=1;
      if(dyn&&Math.abs(P(b.r))>.05){g.beginPath();for(let X=30;X<W-4;X+=2){const y=clamp(toY(bdb(b,x.xf(X),P(b.r))),2,H-12);X===30?g.moveTo(X,y):g.lineTo(X,y);}g.strokeStyle=col;g.setLineDash([3,3]);g.lineWidth=1;g.stroke();g.setLineDash([]);}});
    g.beginPath();for(let X=30;X<W-4;X++){const f=x.xf(X);let db=0;bands.forEach((b,i)=>{db+=bdb(b,f,live?live[i]||0:0);});const y=clamp(toY(db),2,H-12);X===30?g.moveTo(X,y):g.lineTo(X,y);}g.strokeStyle=cssv('--acc');g.lineWidth=2;g.stroke();
    bands.forEach((b,i)=>{const X=x.fx(P(b.f)),Y=clamp(dotY(b),5,H-15),col=cssv(COL[i%COL.length]);
      if(dyn&&Math.abs(P(b.r))>.05){const Y2=clamp(toY(P(b.gk)+P(b.r)),5,H-15);g.strokeStyle=col;g.lineWidth=1;g.beginPath();g.moveTo(X,Y);g.lineTo(X,Y2);g.stroke();g.fillStyle=col;g.beginPath();g.moveTo(X-4,Y2);g.lineTo(X+4,Y2);g.lineTo(X,Y2+(P(b.r)<0?5:-5));g.closePath();g.fill();
        if(live&&live[i]){const Y3=clamp(toY(P(b.gk)+live[i]),5,H-15);g.fillStyle=cssv('--text');g.beginPath();g.arc(X,Y3,2.2,0,7);g.fill();}}
      g.fillStyle=col;g.beginPath();g.arc(X,Y,hot===i?6.5:5,0,7);g.fill();g.strokeStyle=cssv('--text');g.lineWidth=hot===i?2:1;g.stroke();g.fillStyle='#0b0c1c';g.font='bold 7px JetBrains Mono,monospace';g.fillText(String(i+1),X-2,Y+2.5);g.font='9px JetBrains Mono,monospace';});
    if(hot>=0){const b=bands[hot],X=x.fx(P(b.f)),Y=clamp(dotY(b),5,H-15),l1=b.name+'  '+fmtHz(P(b.f))+' Hz',l2=(b.gk?(P(b.gk)>=0?'+':'')+P(b.gk).toFixed(1)+' dB':'12 dB/oct')+(b.q?'  Q '+P(b.q).toFixed(2):''),l3=dyn?'dyn '+(P(b.r)>=0?'+':'')+P(b.r).toFixed(1)+' dB above '+P(b.th).toFixed(0)+' dB':'';
      const bw=Math.max(g.measureText(l1).width,g.measureText(l2).width,g.measureText(l3).width)+12,bh=l3?40:29,bx=clamp(X+10,32,W-bw-6),by=clamp(Y-bh-8,3,H-bh-14);
      g.fillStyle='#0b0c1c';g.globalAlpha=.94;g.fillRect(bx,by,bw,bh);g.globalAlpha=1;g.strokeStyle=cssv(COL[hot%COL.length]);g.lineWidth=1;g.strokeRect(bx+.5,by+.5,bw-1,bh-1);g.fillStyle=cssv('--text');g.fillText(l1,bx+6,by+11);g.fillStyle=cssv('--acc4');g.fillText(l2,bx+6,by+22);if(l3){g.fillStyle=cssv('--acc2');g.fillText(l3,bx+6,by+33);}}
    else x.cap(dyn?'drag dots. Shift drag: dynamic range':'drag dots: frequency and gain');};
  const at=e=>{const r=c.getBoundingClientRect(),mx=(e.clientX-r.left)/r.width*W,my=(e.clientY-r.top)/r.height*H;let best=-1,bd=14;bands.forEach((b,i)=>{const d=Math.hypot(mx-x.fx(P(b.f)),my-clamp(dotY(b),5,H-15));if(d<bd){bd=d;best=i;}});return {mx,my,best};};
  c.style.cursor='crosshair';c.style.touchAction='none';
  c.addEventListener('pointermove',e=>{const a=at(e);if(drag!==null){const b=bands[drag];x.set(b.f,x.xf(a.mx));if(b.gk){if(dyn&&e.shiftKey)x.set(b.r,toDb(a.my)-P(b.gk));else x.set(b.gk,toDb(a.my));}hot=drag;}else hot=a.best;});
  c.addEventListener('pointerdown',e=>{const a=at(e);if(a.best>=0){drag=a.best;c.setPointerCapture(e.pointerId);e.preventDefault();}});
  c.addEventListener('pointerup',()=>{drag=null;});c.addEventListener('pointerleave',()=>{if(drag===null)hot=-1;});
  c.addEventListener('dblclick',e=>{const a=at(e);if(a.best>=0){const b=bands[a.best];if(b.gk)x.set(b.gk,0);if(dyn)x.set(b.r,0);}});
  c.addEventListener('wheel',e=>{const a=at(e);if(a.best>=0&&bands[a.best].q){e.preventDefault();const b=bands[a.best];x.set(b.q,P(b.q)*(e.deltaY<0?1.12:1/1.12));}},{passive:false});
  c.dataset.tip=dyn?'Dynamic EQ graph. Each dot is a band: drag it for frequency and fixed gain, hold Shift and drag for the dynamic range (the dashed curve and the arrow), scroll for Q, double click to reset. The white dot shows what the band does right now.':'EQ graph. Each dot is a band: drag it for frequency and gain, scroll for Q, double click to reset the gain. The grey shape is the sound being played.';}
FXDISP.eq=x=>fxEqGraph(x,false);FXDISP.deq=x=>fxEqGraph(x,true);FXDISP.eqa=x=>fxEqGraph(x,false,1);FXDISP.eqd=x=>fxEqGraph(x,false,2);FXDISP.eqp=x=>fxEqGraph(x,false,3);
/* ---- transfer curves: what goes in (left to right) against what comes out (bottom to top) ---- */
function fxCurves(x,list,note){const {g,W,H,c}=x;c.draw=()=>{x.clear();const cx=W/2,cy=H/2,sx=W/2-10,sy=H/2-12;g.beginPath();g.moveTo(cx,6);g.lineTo(cx,H-6);g.moveTo(8,cy);g.lineTo(W-8,cy);g.stroke();
    g.strokeStyle=cssv('--grid');g.setLineDash([2,4]);g.beginPath();g.moveTo(cx-sx,cy+sy);g.lineTo(cx+sx,cy-sy);g.stroke();g.setLineDash([]);
    const L=list();for(const it of L){g.beginPath();for(let i=0;i<=240;i++){const v=i/120-1,y=clamp(it.fn(v),-1.25,1.25),X=cx+v*sx,Y=cy-y*sy/1.25;i?g.lineTo(X,Y):g.moveTo(X,Y);}g.strokeStyle=cssv(it.col||'--acc');g.lineWidth=it.w||2;if(it.dash)g.setLineDash(it.dash);g.stroke();g.setLineDash([]);}
    let ly=11;for(const it of L){if(!it.name)continue;g.fillStyle=cssv(it.col||'--acc');g.fillText(it.name,12,ly);ly+=10;}g.fillStyle=cssv('--dim');g.fillText(note||'in > out',W-58,H-4);};}
const fxNormFn=(fn,ref)=>{let m=1e-6;for(let i=0;i<=40;i++)m=Math.max(m,Math.abs(fn((i/20-1)*(ref||1))));return v=>fn(v)/m;};
FXDISP.dist=x=>fxCurves(x,()=>{const t=Math.round(x.P('type')),dg=Math.pow(10,x.P('drive')/20),b=x.P('bias')*.5;return [{fn:fxNormFn(v=>D.shp(t,v*dg+b)-D.shp(t,b)),name:FXDEF.dist.ps.type.list[t]+'  +'+x.P('drive').toFixed(0)+' dB'}];});
FXDISP.fat=x=>fxCurves(x,()=>{const m=Math.round(x.P('mode')),t=fxMapT[m],dg=Math.pow(10,x.P('drive')/20),b=x.P('bias')*.4,fat=x.P('fat');
  return [{fn:fxNormFn(v=>D.shp(t,v*dg+b)-D.shp(t,b)+fat*.8*(Math.tanh(v*dg*1.6)-v*Math.min(1,dg*.2))),col:'--acc2',name:'lows (Fat '+Math.round(fat*100)+'%)',w:1.5,dash:[5,3]},{fn:fxNormFn(v=>D.shp(t,v*dg+b)-D.shp(t,b)),name:FXDEF.fat.ps.mode.list[m]}];},'in > out, lows get the dashed curve');
FXDISP.folder=x=>fxCurves(x,()=>{const dg=Math.pow(10,x.P('drive')/20),st=Math.round(x.P('stages')),b=x.P('sym')*.5;return [{fn:v=>{let y=v*dg+b;for(let k=0;k<st;k++)y=D.tri(y*1.15);return y;},col:'--m3',name:st+(st>1?' folds':' fold')+'  +'+x.P('drive').toFixed(0)+' dB'}];});
FXDISP.fatcat=x=>fxCurves(x,()=>{const pur=x.P('char')===1,fn=D.fatcatCurve(x.P('drive')*.01,x.P('xs')*.01,x.P('grit')*.01,pur),L=[{fn:fxNormFn(fn),col:'--m2',name:(pur?'PurrOne stack':'Fat Cat')+'  drive '+x.P('drive').toFixed(0)+'%'}];
  if(x.P('fuzz')>0){const fz=4+24*x.P('fuzz')*.01;L.unshift({fn:v=>Math.tanh(v*fz)*x.P('fuzz')*.005,col:'--acc4',name:'fuzz on the highs',w:1.2,dash:[2,3]});}return L;},'level stays, the curve is the tone');
FXDISP.tape=x=>fxCurves(x,()=>{const d=Math.pow(10,x.P('drive')/20),b=x.P('bias')*.35;return [{fn:fxNormFn(v=>(Math.tanh(v*d+b)-Math.tanh(b))/Math.sqrt(d)),col:'--acc4',name:'tape  +'+x.P('drive').toFixed(0)+' dB  top '+fmtHz(x.P('hf'))+' Hz'}];});
FXDISP.mbdist=x=>fxCurves(x,()=>['l','m','h'].map((k,i)=>{const t=Math.round(x.P(k+'t'))-1,dg=Math.pow(10,x.P(k+'d')/20),lv=Math.pow(10,x.P(k+'g')/20);
  return {fn:t<0?(v=>v*lv):(f=>v=>f(v)*Math.min(1.2,lv))(fxNormFn(v=>D.shp(t,v*dg)-D.shp(t,0))),col:['--m1','--acc','--m3'][i],name:['Low','Mid','High'][i]+': '+FXDEF.mbdist.ps[k+'t'].list[t+1]+(t<0?'':'  +'+x.P(k+'d').toFixed(0)+' dB'),w:i===1?2:1.5};}),'per band');
FXDISP.dbdist=x=>fxCurves(x,()=>['l','h'].map((k,i)=>{const t=Math.round(x.P(k+'t'))-1,dg=Math.pow(10,x.P(k+'d')/20),lv=Math.pow(10,x.P(k+'g')/20);
  return {fn:t<0?(v=>v*lv):(f=>v=>f(v)*Math.min(1.2,lv))(fxNormFn(v=>D.shp(t,v*dg)-D.shp(t,0))),col:['--m1','--m3'][i],name:['Low','High'][i]+': '+FXDEF.dbdist.ps[k+'t'].list[t+1]+(t<0?'':'  +'+x.P(k+'d').toFixed(0)+' dB'),w:1.8};}),'per band');
FXDISP.dcol=x=>fxCurves(x,()=>{const t=Math.round(x.P('t')),g=Math.pow(10,x.P('amt')/20);return [{fn:v=>v,col:'--dim',name:'quiet: clean',w:1},{fn:fxNormFn(v=>D.shp(t,v*g)/g),col:'--acc',name:'loud: '+FXDEF.dcol.ps.t.list[t]+' +'+x.P('amt').toFixed(0)+' dB in the band',w:2}];},'quiet vs loud');
/* ---- band meters: one column per band, gain change from the middle line, split frequencies under it ---- */
function fxBands(x,o){const {g,W,H,c}=x;c.draw=()=>{x.clear();const nb=o.names.length,v=x.vis()||[],bw=(W-50)/nb,top=14,bot=H-16,mid=o.down?top:(top+bot)/2,R=o.range||18,sc=(o.down?(bot-top):(bot-top)/2)/R;
    for(const db of (o.down?[0,-6,-12,-18]:[12,6,0,-6,-12])){const y=mid-db*sc;g.strokeStyle=cssv('--grid');g.beginPath();g.moveTo(34,y);g.lineTo(W-6,y);g.stroke();g.fillStyle=cssv(db?'--dim':'--acc4');g.fillText((db>0?'+':'')+db,6,y+3);}
    const spl=o.splits();for(let b=0;b<nb;b++){const X=38+b*bw,gv=clamp(v[b]||0,-R,R),col=cssv(['--m1','--acc','--m3','--acc4'][b%4]);g.fillStyle=cssv('--panel2');g.fillRect(X,top,bw-8,bot-top);
      const y=mid-gv*sc;g.fillStyle=gv<0?cssv('--acc2'):col;g.globalAlpha=.85;g.fillRect(X,Math.min(mid,y),bw-8,Math.max(1.5,Math.abs(y-mid)));g.globalAlpha=1;
      if(o.thr){const ty=bot-(clamp(o.thr(b),-60,0)+60)/60*(bot-top);g.strokeStyle=cssv('--acc4');g.setLineDash([3,2]);g.beginPath();g.moveTo(X,ty);g.lineTo(X+bw-8,ty);g.stroke();g.setLineDash([]);}
      g.fillStyle=col;g.fillText(o.names[b],X+3,top+9);g.fillStyle=cssv('--text');g.fillText((gv>0?'+':'')+gv.toFixed(1),X+3,bot-3);
      if(b<nb-1){g.fillStyle=cssv('--dim');g.fillText(fmtHz(spl[b])+'Hz',X+bw-22,H-3);}}
    if(o.lev)for(let b=0;b<nb;b++){const X=38+b*bw,lv=x.P(o.lev[b]),y=clamp(mid-lv*sc,top,bot);g.strokeStyle=cssv('--text');g.lineWidth=2;g.beginPath();g.moveTo(X+4,y);g.lineTo(X+bw-12,y);g.stroke();g.lineWidth=1;g.fillStyle=cssv('--text');g.beginPath();g.arc(X+(bw-8)/2,y,3.5,0,7);g.fill();}
    if(o.spl)for(let b=0;b<nb-1;b++){const X=38+(b+1)*bw-4;g.strokeStyle=cssv('--acc4');g.setLineDash([2,3]);g.beginPath();g.moveTo(X,top);g.lineTo(X,bot);g.stroke();g.setLineDash([]);}
    g.fillStyle=cssv('--dim');g.fillText(o.note,W-g.measureText(o.note).width-6,10);};
  /* drag: up and down inside a band sets that band's level, left and right on a dotted border moves that split */
  if(o.lev||o.spl){const nb=o.names.length;let dr=null;c.dataset.tip=(o.tip||'')+' Drag a band up or down to set its level; drag a dotted border left or right to move that split; double click a band to reset its level.';
    const pos=e=>{const r=c.getBoundingClientRect();return [(e.clientX-r.left)*W/r.width,(e.clientY-r.top)*H/r.height];};
    const hit=(px)=>{const bw=(W-50)/nb;if(o.spl)for(let b=0;b<nb-1;b++){if(Math.abs(px-(38+(b+1)*bw-4))<6)return {t:'s',b};}const b=clamp(Math.floor((px-38)/bw),0,nb-1);return o.lev?{t:'l',b}:null;};
    c.addEventListener('pointerdown',e=>{const [px,py]=pos(e),hh=hit(px);if(!hh)return;dr=Object.assign(hh,{x0:px,y0:py,v0:x.P(hh.t==='s'?o.spl[hh.b]:o.lev[hh.b])});c.setPointerCapture(e.pointerId);e.preventDefault();});
    c.addEventListener('pointermove',e=>{const [px,py]=pos(e);if(!dr){const hh=hit(px);c.style.cursor=hh?(hh.t==='s'?'ew-resize':'ns-resize'):'';return;}
      if(dr.t==='s'){const k=o.spl[dr.b],sp=FXDEF[x.n.type].ps[k];x.set(k,clamp(dr.v0*Math.pow(2,(px-dr.x0)/40),sp.min,sp.max));}
      else{const k=o.lev[dr.b],sp=FXDEF[x.n.type].ps[k];x.set(k,clamp(Math.round((dr.v0-(py-dr.y0)/4)*2)/2,sp.min,sp.max));}c.draw();});
    const up=()=>{dr=null;};c.addEventListener('pointerup',up);c.addEventListener('pointercancel',up);
    c.addEventListener('dblclick',e=>{const hh=hit(pos(e)[0]);if(hh&&hh.t==='l'){x.set(o.lev[hh.b],FXDEF[x.n.type].ps[o.lev[hh.b]].d);c.draw();}});}}
FXDISP.squeeze=x=>fxBands(x,{names:['LOW','MID','HIGH'],splits:()=>[x.P('xlo'),x.P('xhi')],range:18,lev:['lowg','midg','highg'],spl:['xlo','xhi'],tip:'Bars: what the squeeze does per band now. White line: the level of each band.',note:'bars: squeeze (dB), line: band level'});
FXDISP.dmaster=x=>fxBands(x,{names:['LOW','MID','HIGH'],splits:()=>[x.P('xlo'),x.P('xhi')],range:18,down:true,note:'gain reduction per band (dB)'});
FXDISP.mbc=x=>fxBands(x,{names:['LOW','LOW MID','HIGH MID','HIGH'],splits:()=>[x.P('x1'),x.P('x2'),x.P('x3')],range:18,down:true,thr:b=>x.P('t'+(b+1)),note:'gain reduction per band (dB), dashed: threshold'});
/* ---- motion: what the modulation does over time ---- */
const fxRate=(x,rk,sk)=>{const sy=sk?Math.round(x.P(sk)):0;return sy>0?(S.p&&S.p.bpm||120)/60/[1,4,2,1,.5,.25,.125,2/3,1/3,1/6,1.5,.75,.375][sy]:x.P(rk);};
function fxMotion(x,o){const {g,W,H,c}=x;c.draw=()=>{x.clear();const t=performance.now()/1000,L=o(x,t),top=14,bot=H-14;for(let i=1;i<4;i++){const y=top+(bot-top)*i/4;g.strokeStyle=cssv('--grid');g.beginPath();g.moveTo(8,y);g.lineTo(W-8,y);g.stroke();}
    for(const it of L.lines){g.beginPath();for(let X=8;X<W-8;X+=2){const u=(X-8)/(W-16),y=bot-clamp(it.fn(u),0,1)*(bot-top);X===8?g.moveTo(X,y):g.lineTo(X,y);}g.strokeStyle=cssv(it.col);g.lineWidth=it.w||1.6;g.globalAlpha=it.a||1;if(it.dash)g.setLineDash(it.dash);g.stroke();g.setLineDash([]);g.globalAlpha=1;
      if(it.dot!==undefined){const y=bot-clamp(it.fn(it.dot),0,1)*(bot-top);g.fillStyle=cssv('--text');g.beginPath();g.arc(8+it.dot*(W-16),y,2.5,0,7);g.fill();}}
    g.fillStyle=cssv('--acc4');g.fillText(L.cap,10,10);g.fillStyle=cssv('--dim');g.fillText(L.foot||'',10,H-3);};}
FXDISP.chorus=x=>fxMotion(x,(x,t)=>{const r=fxRate(x,'rate','sync'),dp=x.P('depth'),dl=x.P('delay'),sp=x.P('spread'),m=Math.round(x.P('mode')),nv=[2,3,4,1][m],lines=[],ph=(t*r)%1;
  for(let v=0;v<nv;v++)for(let s=0;s<2;s++){const off=v/nv+s*sp*.25;lines.push({fn:u=>clamp((dl+dl*.5*dp*Math.sin(2*Math.PI*(u*2+off)))/30,0,1),col:s?'--acc2':'--m1',a:s?.75:1,dot:v===0?(ph/2)%1:undefined});}
  return {lines,cap:FXDEF.chorus.ps.mode.list[m]+': '+nv+(nv>1?' voices':' voice')+', left blue, right pink',foot:'delay of each voice, two cycles (0 to 30 ms)  '+r.toFixed(2)+' Hz'};});
FXDISP.flanger=x=>fxMotion(x,(x,t)=>{const r=fxRate(x,'rate','sync'),dp=x.P('depth'),dl=x.P('delay'),sp=x.P('spread'),ph=(t*r)%1;
  return {lines:[{fn:u=>clamp(dl*(1+dp*.95*Math.sin(2*Math.PI*u*2))/20,0,1),col:'--m1',dot:(ph/2)%1},{fn:u=>clamp(dl*(1+dp*.95*Math.sin(2*Math.PI*(u*2+sp*.5)))/20,0,1),col:'--acc2',a:.8}],cap:'comb delay, feedback '+Math.round(x.P('fb')*100)+'%',foot:'delay over two cycles (0 to 20 ms)  '+r.toFixed(2)+' Hz'};});
FXDISP.trem=x=>fxMotion(x,(x,t)=>{const r=fxRate(x,'rate','sync'),dp=x.P('depth'),sh=Math.round(x.P('shape')),st=x.P('stereo'),pan=x.P('mode')===1,ph=(t*r)%1,w=p=>{p=((p%1)+1)%1;return sh===0?.5+.5*Math.sin(2*Math.PI*p):sh===1?(p<.5?2*p:2-2*p):sh===2?(p<.5?1:0):1-p;};
  return {lines:[{fn:u=>1-dp*w(u*2),col:'--m1',dot:(ph/2)%1},{fn:u=>1-dp*w(u*2+(pan?.5:st*.5)),col:'--acc2',a:.8}],cap:(pan?'Autopan':'Tremolo')+': level of left (blue) and right (pink)',foot:'two cycles  '+r.toFixed(2)+' Hz'};});
/* ---- phaser: the notches it cuts, moving ---- */
FXDISP.phaser=x=>{const {g,W,H,c}=x;c.draw=()=>{x.clear();x.fgrid();const t=performance.now()/1000,r=fxRate(x,'rate','sync'),N=[4,6,8,12][Math.round(x.P('stages'))],fb=x.P('fb'),dp=x.P('depth'),sp=x.P('spread'),mix=x.P('mix');
    const toY=db=>(H-11)*.3-db/30*(H-11)*.62;for(const db of [0,-12,-24]){const y=toY(db);g.strokeStyle=cssv('--grid');g.beginPath();g.moveTo(30,y);g.lineTo(W-4,y);g.stroke();g.fillStyle=cssv('--dim');g.fillText(String(db),8,y+3);}
    for(let s=1;s>=0;s--){const fc=x.P('freq')*Math.pow(2,dp*2.2*Math.sin(2*Math.PI*(t*r+s*sp*.5)));g.beginPath();
      for(let X=30;X<W-4;X++){const f=x.xf(X),ph=-2*Math.atan(f/fc)*N,ar=Math.cos(ph),ai=Math.sin(ph),dr=1-fb*ar,di=-fb*ai,dd=dr*dr+di*di,wr=(ar*dr+ai*di)/dd,wi=(ai*dr-ar*di)/dd,orr=1-mix+mix*.5*(1+wr)*2*.5+mix*.5*0,oi=mix*.5*wi;
        const re=(1-mix)+mix*.5*(1+wr),im=mix*.5*wi,y=clamp(toY(10*Math.log10(re*re+im*im+1e-9)),2,H-12);X===30?g.moveTo(X,y):g.lineTo(X,y);}
      g.strokeStyle=cssv(s?'--acc2':'--m1');g.lineWidth=s?1.2:2;g.globalAlpha=s?.7:1;g.stroke();g.globalAlpha=1;}
    x.cap(N+' stages: '+(N/2)+' notches sweeping, left blue, right pink');};};
/* ---- time: where the echoes land ---- */
const fxDivMs=(x,sk,tk)=>{const sy=Math.round(x.P(sk));return sy>0?60000/(S.p&&S.p.bpm||120)*[1,4,2,1,.5,.25,.125,2/3,1/3,1/6,1.5,.75,.375][sy]:x.P(tk);};
FXDISP.delay=x=>{const {g,W,H,c}=x;c.draw=()=>{x.clear();const tl=fxDivMs(x,'syncl','timel'),tr=x.P('mode')===0||x.P('mode')===2?tl:fxDivMs(x,'syncr','timer'),fb=x.P('fb'),ping=x.P('mode')===1,span=Math.max(600,Math.max(tl,tr)*6.2),cy=(H-12)/2+4,X0=14,sx=(W-24)/span;
    g.strokeStyle=cssv('--grid');g.beginPath();g.moveTo(X0,cy);g.lineTo(W-8,cy);g.stroke();for(let ms=0;ms<=span;ms+=span>2400?1000:span>1200?500:250){const X=X0+ms*sx;g.beginPath();g.moveTo(X,cy-3);g.lineTo(X,cy+3);g.stroke();g.fillStyle=cssv('--dim');g.fillText(ms+'ms',X-8,H-2);}
    g.fillStyle=cssv('--text');g.fillRect(X0-1,cy-46,3,92);let a=1;for(let k=1;k<=12&&a>.02;k++){const up=ping?k%2===1:true,dn=ping?k%2===0:true,h1=a*44;
      if(up){g.fillStyle=cssv('--m1');g.fillRect(X0+k*tl*sx-2,cy-h1,4,h1);}if(dn){g.fillStyle=cssv('--acc2');g.fillRect(X0+k*(ping?tl:tr)*sx-2,cy,4,h1);}a*=Math.max(fb,.0001);if(fb<=0)break;}
    x.cap(FXDEF.delay.ps.mode.list[Math.round(x.P('mode'))]+': left up (blue) '+Math.round(tl)+' ms, right down (pink) '+Math.round(tr)+' ms');};};
FXDISP.taps=x=>{const {g,W,H,c}=x;c.draw=()=>{x.clear();const beat=60000/(S.p&&S.p.bpm||120),DV=[4,2,1,.5,.25,.125,2/3,1/3,1/6,1.5,.75,.375],ts=[1,2,3,4].map(k=>beat*DV[Math.round(x.P('d'+k))]*x.P('x'+k)),span=Math.max(...ts)*1.25,cy=(H-12)/2+4,X0=14,sx=(W-24)/span;
    g.strokeStyle=cssv('--grid');g.beginPath();g.moveTo(X0,cy);g.lineTo(W-8,cy);g.stroke();g.fillStyle=cssv('--text');g.fillRect(X0-1,cy-46,3,92);
    ts.forEach((tm,i)=>{const lv=x.P('l'+(i+1)),pn=x.P('p'+(i+1)),X=X0+tm*sx,col=cssv(['--m1','--acc','--m3','--acc4'][i]);g.fillStyle=col;g.fillRect(X-2,cy-lv*44*(1-Math.max(0,pn)),4,lv*44*(1-Math.max(0,pn)));g.fillRect(X-2,cy,4,lv*44*(1+Math.min(0,pn)));g.fillText(String(i+1),X-2,cy-lv*44*(1-Math.max(0,pn))-3);g.fillStyle=cssv('--dim');g.fillText(Math.round(tm)+'',X-8,H-2);});
    x.cap('four taps: up is left, down is right, height is level (ms below)');};};
FXDISP.verb=x=>{const {g,W,H,c}=x;c.draw=()=>{x.clear();const dec=x.P('decay'),pre=x.P('pre')/1000,span=Math.max(1.5,dec*1.15+pre),X0=30,sx=(W-38)/span,top=14,bot=H-13,toY=db=>top+(-db)/60*(bot-top);
    for(const db of [0,-20,-40,-60]){const y=toY(db);g.strokeStyle=cssv('--grid');g.beginPath();g.moveTo(X0,y);g.lineTo(W-6,y);g.stroke();g.fillStyle=cssv('--dim');g.fillText(String(db),6,y+3);}
    for(let s=0;s<=span;s+=span>12?4:span>5?2:span>2.5?1:.5){const X=X0+s*sx;g.fillStyle=cssv('--dim');g.fillText(s+'s',X-4,H-2);}
    const er=x.P('early');g.fillStyle=cssv('--acc4');for(let k=0;k<7;k++){const tt=pre+.008+k*k*.004*(0.5+x.P('size')),lv=-4-k*3-(1-er)*14;g.fillRect(X0+tt*sx,toY(lv),1.5,bot-toY(lv));}
    g.beginPath();g.moveTo(X0+(pre+.03)*sx,bot);for(let X=X0+(pre+.03)*sx;X<W-6;X+=2){const tt=(X-X0)/sx-pre-.03,db=-6-60*tt/dec-(1-x.P('diff'))*3*Math.sin(tt*40);g.lineTo(X,clamp(toY(db),top,bot));}g.lineTo(W-6,bot);g.closePath();g.fillStyle=cssv('--m2');g.globalAlpha=.35;g.fill();g.globalAlpha=1;g.strokeStyle=cssv('--m2');g.lineWidth=1.5;g.stroke();
    g.fillStyle=cssv('--text');g.fillRect(X0,top,2,bot-top);x.cap(FXDEF.verb.ps.type.list[Math.round(x.P('type'))]+': '+dec.toFixed(1)+' s tail, '+Math.round(x.P('pre'))+' ms pre-delay, yellow: early reflections');};};
/* ---- rack strip with grouped controls ---- */
function fxCtl(n,sp,grp){const key='fx:'+n.id+':'+sp.key;let lab=sp.l;if(grp&&lab.toLowerCase().indexOf(grp.toLowerCase()+' ')===0)lab=lab.slice(grp.length+1);lab=lab.replace(/^threshold$/i,'Thresh');
  return sp.k==='list'?h('div',{class:'col',style:'gap:2px;width:84px'},[h('span',{class:'cap',text:lab}),(()=>{const s=listSel(key);s.style.width='84px';return s;})()]):knob(key,{sm:true,label:lab});}
/* Type menu of a module: every type of its family (Drive, EQ, Width...), with < and >. Switching keeps the slot, its place and its on or off state; the new type starts from its defaults. */
function famTypes(t){const f=(D.FXFAM||[]).find(x=>x[1].includes(t));const l=f?f[1].filter(x=>FXDEF[x]&&(x===t||!(D.FXHIDE||[]).includes(x))):[t];return l;}
function switchFxType(n,t){if(t===n.type)return;const loc=findList(n.id);if(!loc)return;const nn=D.newNode(t);{const a=FXDEF[n.type],b=FXDEF[t];if(a&&b)for(const s of b.order){const o=a.ps[s.key];if(o&&o.min===s.min&&o.max===s.max&&n.p[s.key]!==undefined)nn.p[s.key]=n.p[s.key];}} // a knob with the same name and range keeps its setting (EQ modes share every knob)
  nn.on=n.on;const i=loc.indexOf(n);if(i<0)return;loc[i]=nn;if(S.sel.node===n.id)S.sel.node=nn.id;chainChanged();renderFx();}
function fxTypeSel(n){const l=famTypes(n.type),s=h('select',{class:'sel fxtype','data-tip':'Type of this module. Every type of the '+FXDEF[n.type].cat+' family is here: switch to get another flavour in the same slot.'},l.map(t=>h('option',{value:t,text:FXDEF[t].name,selected:t===n.type})));
  s.onchange=()=>switchFxType(n,s.value);const st=d=>{const i=l.indexOf(n.type);switchFxType(n,l[(i+d+l.length)%l.length]);};
  return h('div',{class:'row',style:'gap:1px;align-items:center'},[h('button',{class:'btn sm stp',text:'<','data-tip':'Previous type in this family.',onclick:()=>st(-1)}),s,h('button',{class:'btn sm stp',text:'>','data-tip':'Next type in this family.',onclick:()=>st(1)})]);}
/* Talk Box "Say": type a word, it becomes up to eight vowel shapes in Steps mode (vowels as they are, consonants as the nearest mouth shape). A talking filter, not real speech. */
function sayCodes(t){const M={a:0,e:1,i:2,y:2,o:3,u:4,w:4,m:4,b:4,p:4,q:4,n:3.4,l:3.2,r:3.6,s:1.6,z:1.6,c:1.6,t:1.6,d:1.6,k:1.6,g:1.6,j:1.6,x:1.6,h:.4,f:2.4,v:2.4};const out=[];
  for(const ch of String(t||'').toLowerCase()){const v=M[ch];if(v===undefined)continue;if(out.length&&out[out.length-1]===v)continue;out.push(v);if(out.length>=8)break;}return out;}
function sayBox(n){const inp=h('input',{class:'inp',type:'text',placeholder:'Say...',value:n.say||'',style:'width:104px','data-tip':'Type a word and press Enter: the Talk Box steps through its sounds (up to eight). Vowels are vowels, consonants become the closest mouth shape. Set the speed with Rate or Sync.'});
  inp.onchange=()=>{const c=sayCodes(inp.value);if(c.length<2)return;n.say=inp.value;c.forEach((v,k)=>setV('fx:'+n.id+':s'+(k+1),v));setV('fx:'+n.id+':steps',c.length);setV('fx:'+n.id+':mode',1);renderFx();};return inp;}
function fxMenu(n,x,y){const old=$('#kmenu');if(old)old.remove();const d=FXDEF[n.type];const m=h('div',{id:'kmenu'}); // right-click on an effect
  const close=()=>{m.remove();document.removeEventListener('pointerdown',off,true);};const off=ev=>{if(!m.contains(ev.target))close();};
  const item=(t,fn)=>h('div',{class:'kmi',onclick:()=>{close();fn();}},[h('span',{text:t})]);
  m.append(h('div',{class:'kmh',text:d.name}),item(n.on?'Turn off (bypass)':'Turn on',()=>{n.on=n.on?0:1;chainChanged();}),item('Presets...',()=>fxModBrowser(n)),
    item('Reset to default values',()=>{for(const k in d.ps)n.p[k]=d.ps[k].d;chainChanged();}),item('Move up',()=>moveFx(n.id,-1)),item('Move down',()=>moveFx(n.id,1)),item('Remove',()=>removeFx(n.id)));
  document.body.appendChild(m);const w=m.offsetWidth,hh=m.offsetHeight;m.style.left=Math.max(4,Math.min(innerWidth-w-4,x))+'px';m.style.top=Math.max(4,Math.min(innerHeight-hh-4,y))+'px';
  setTimeout(()=>document.addEventListener('pointerdown',off,true),30);}
function fxStrip(n){const d=FXDEF[n.type];const el=h('div',{class:'fxstrip'+(n.on?'':' off')+(S.sel.node===n.id?' sel':''),'data-node':n.id});
  el.addEventListener('contextmenu',e=>{if(e.target.closest('.knob'))return;e.preventDefault();fxMenu(n,e.clientX,e.clientY);});
  el.addEventListener('pointerdown',()=>{if(S.sel.node!==n.id){S.sel.node=n.id;$$('.fxstrip',fxPanelEl).forEach(e=>e.classList.toggle('sel',e.dataset.node===n.id));$$('.fxrow',fxChainEl).forEach(e=>e.classList.toggle('sel',e.dataset.node===n.id));}},true);
  const nm=h('div',{class:'fxname'},[h('div',{class:'row',style:'align-items:center;gap:6px'},[h('i',{class:'led'+(n.on?' on':''),'data-tip':n.on?'On. Click to bypass.':'Bypassed. Click to turn on.',onclick:()=>{n.on=n.on?0:1;chainChanged();}}),h('h3',{text:d.cat,style:'margin:0;font-size:15px'})]),fxTypeSel(n),
    h('div',{class:'row',style:'gap:4px'},[h('button',{class:'btn sm'+(n.on?' on':''),text:n.on?'On':'Bypassed','data-tip':'Turn this effect on or bypass it.',onclick:()=>{n.on=n.on?0:1;chainChanged();}}),h('button',{class:'btn sm','data-tip':'Presets for this effect: load one, or save your own.',text:'Presets',onclick:()=>fxModBrowser(n)})]),n.type==='talk'?sayBox(n):null,
    h('div',{class:'row',style:'gap:3px'},[h('button',{class:'mini',text:'↑','data-tip':'Move this effect earlier in the chain.',onclick:()=>moveFx(n.id,-1)}),h('button',{class:'mini',text:'↓','data-tip':'Move this effect later in the chain.',onclick:()=>moveFx(n.id,1)}),h('button',{class:'mini',text:'x','data-tip':'Remove this effect.',onclick:()=>removeFx(n.id)})])]);
  const disp=fxDisplay(n);disp.style.flex='none';
  const groups=h('div',{class:'fxgroups'});const used=new Set();
  for(const [lab,ks] of (FXG[n.type]||[])){const box=h('div',{class:'fxg'},[h('span',{class:'cap',text:lab})]);const row=h('div',{class:'row',style:'gap:4px 2px;align-items:flex-end'});for(const k of ks.split(' ')){const sp=d.ps[k];if(!sp)continue;used.add(k);row.appendChild(fxCtl(n,sp,lab));}box.appendChild(row);groups.appendChild(box);}
  const rest=d.order.filter(sp=>sp.key!=='mix'&&sp.key!=='wmid'&&sp.key!=='wside'&&!used.has(sp.key));if(rest.length){const box=h('div',{class:'fxg'},[h('span',{class:'cap',text:'More'})]);const row=h('div',{class:'row',style:'gap:4px 2px'});rest.forEach(sp=>row.appendChild(fxCtl(n,sp)));box.appendChild(row);groups.appendChild(box);}
  el.append(nm,disp,groups);if(d.order.some(s=>s.key==='mix'))el.append(h('div',{class:'fxmix'},[knob('fx:'+n.id+':mix',{label:'MIX'}),d.ps.wmid?h('div',{class:'row',style:'gap:0'},[knob('fx:'+n.id+':wmid',{sm:true,label:'MID'}),knob('fx:'+n.id+':wside',{sm:true,label:'SIDE'})]):null]));return el;}
function fxListRow(n,list,i){const d=FXDEF[n.type];const row=h('div',{class:'fxrow'+(S.sel.node===n.id||(topOf([n],S.sel.node))?' sel':'')+(n.on?'':' off'),'data-node':n.id,'data-tip':d.tip+' Click to jump to it in the rack.',onclick:e=>{if(e.target.closest('button,i'))return;S.sel.node=n.id;renderFx();const s=$('.fxstrip[data-node="'+n.id+'"],.node.split',fxPanelEl);if(s)s.scrollIntoView({block:'nearest'});}});
  const gr=h('div',{class:'grbar'});nodeEls[n.id]=gr;
  row.append(h('i',{class:'led'+(n.on?' on':''),'data-tip':n.on?'On. Click to bypass.':'Bypassed. Click to turn on.',onclick:e=>{e.stopPropagation();n.on=n.on?0:1;chainChanged();}}),h('b',{text:(i+1)+'. '+d.name}),h('span',{class:'sp'}),
    h('button',{class:'mini',text:'↑','data-tip':'Move earlier in the chain.',onclick:()=>moveFx(n.id,-1)}),h('button',{class:'mini',text:'↓','data-tip':'Move later in the chain.',onclick:()=>moveFx(n.id,1)}),h('button',{class:'mini',text:'x','data-tip':'Remove this effect.',onclick:()=>removeFx(n.id)}),gr);return row;}
let fxRackScroll=0;
function renderFx(){if(!fxChainEl)return;for(const k in nodeEls)delete nodeEls[k];const list=S.chains[S.sel.bus];const old=$('.fxrack',fxPanelEl);if(old)fxRackScroll=old.scrollTop;
  if(S.sel.node&&(!S.idx[S.sel.node]||!findList(S.sel.node,list)))S.sel.node=null;if(!S.sel.node&&list.length)S.sel.node=list[0].id;
  $$('b',fxTabsEl).forEach((b,i)=>b.classList.toggle('on',BUSTABS[i][0]===S.sel.bus));
  fxChainEl.innerHTML='';fxChainEl.append(h('span',{class:'cap',style:'text-transform:none;white-space:normal;line-height:12px',text:FXHINT[S.sel.bus]}));
  list.forEach((n,i)=>fxChainEl.appendChild(fxListRow(n,list,i)));
  if(!list.length)fxChainEl.appendChild(h('span',{class:'cap',style:'text-transform:none;white-space:normal',text:'No effects here yet.'}));
  fxChainEl.appendChild(h('button',{class:'btn sm add','data-tip':'Add an effect to the end of this chain.',text:'+ Add effect',onclick:()=>pickFx(list)}));
  fxPanelEl.innerHTML='';
  if(!list.length){fxPanelEl.appendChild(h('div',{class:'cap',style:'text-transform:none;white-space:normal;padding:20px',text:'The rack is empty. Add an effect with the + Add effect button: every effect you add is stacked here, top to bottom, in the order the sound passes through them. Every effect knob can be modulated: drag an envelope, LFO or macro onto it.'}));return;}
  const rack=h('div',{class:'fxrack','data-tip':'The effect rack: the sound goes through the strips from top to bottom. Scroll to see them all.'});
  for(const n of list){if(n.type==='split'){rack.appendChild(laneBlock(n));const inner=S.sel.node&&S.sel.node!==n.id&&topOf([n],S.sel.node)?S.idx[S.sel.node]:null;rack.appendChild(fxStrip(inner&&inner.type!=='split'?inner:n));}else rack.appendChild(fxStrip(n));}
  rack.appendChild(h('button',{class:'btn sm add',style:'align-self:flex-start','data-tip':'Add an effect to the end of this chain.',text:'+ Add effect',onclick:()=>pickFx(list)}));
  fxPanelEl.appendChild(rack);rack.scrollTop=fxRackScroll;}
function fxPage(){const pg=h('div',{class:'page','data-page':'fx'});
  fxTabsEl=h('div',{class:'seg'},BUSTABS.map(b=>h('b',{text:b[1],'data-tip':FXHINT[b[0]],onclick:()=>{S.sel.bus=b[0];S.sel.node=null;fxRackScroll=0;renderFx();}})));
  const pre=h('button',{class:'btn on','data-tip':'Open the FX preset browser: whole effect setups for leads, basses, chords, plucks, master and creative sounds, plus your own saved chains.',text:'FX presets',onclick:fxBrowser});
  const bar=h('div',{class:'row',style:'align-items:center;gap:10px;width:100%'},[h('span',{class:'cap',text:'Apply effects to'}),fxTabsEl,h('span',{class:'sp'}),pre]);
  fxChainEl=h('div',{class:'col',style:'gap:4px'});fxPanelEl=h('div',{class:'col',style:'gap:8px;flex:1;min-width:0'});
  const left=panel('EFFECTS',[fxChainEl],'width:210px');const mid=panel('RACK',[fxPanelEl],'flex:1;min-width:0');
  pg.append(h('div',{class:'col',style:'width:100%;gap:8px'},[panel(null,[bar],'width:100%'),h('div',{class:'row',style:'gap:8px;align-items:flex-start;width:100%'},[left,mid])]));renderFx();
  animators.push({draw:()=>{if(S.page!=='fx')return;const rk=$('.fxrack',pg);if(rk){const rr=rk.getBoundingClientRect();for(const c of $$('canvas[data-fx]',rk)){if(!c.draw)continue;const r=c.getBoundingClientRect();if(r.bottom>rr.top&&r.top<rr.bottom)c.draw();}}
    if(S.V){for(const id in nodeEls){const gr=S.V.nodes&&S.V.nodes[id]||0;nodeEls[id].style.width=clamp(Math.abs(gr)/18,0,1)*100+'%';}
      if(S.V.bands)for(const id in S.V.bands){const b=S.V.bands[id];for(let j=0;j<b.length;j++){const e=document.getElementById('bm_'+id+'_'+j);if(e)e.style.width=clamp((toDb(b[j])+60)/60,0,1)*100+'%';}}}}});
  return pg;}
