/* ---------- FX displays, part 2 (v0.6): every effect type has its own display; it follows the mode and the knobs ----------
   Drawn from the knob values and the time (no DSP state), so the native editor draws the same pictures (src/EditorFx.inc). When no sound is
   playing, effects that react to level show a looping demo hit and say so in the footer. */
const fxDemoEnv=(t,per)=>{const p=(t%per)/per;return p<.03?p/.03:Math.exp(-(p-.03)*4.5);};
function fxLevel(){const t=performance.now()/1000,sc=S.V&&S.V.scope;if(sc){let s=0,n=0;for(let i=0;i<sc.length;i+=4){s+=sc[i]*sc[i];n++;}const r=Math.sqrt(s/n);if(r>=.004)return {v:Math.min(1,r*2.2),demo:false};}return {v:fxDemoEnv(t,1.4),demo:true};}
const fxH=(i,k)=>{let s=(Math.imul(i+1,374761393)+Math.imul(k+7,668265263))>>>0;s=Math.imul(s^(s>>>13),1274126177)>>>0;s=(s^(s>>>16))>>>0;return s/4294967296;};
const FX_NOTE=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'];
const FX_BEATS=[4,2,1,.5,.25,.125,2/3,1/3,1/6,1.5,.75,.375];
function fxTx(x,s,X,Y,col,al,right){const g=x.g;g.fillStyle=cssv(col||'--dim');g.globalAlpha=al==null?1:al;g.fillText(s,right?X-g.measureText(s).width:X,Y);g.globalAlpha=1;}
function fxLn(x,x1,y1,x2,y2,col,w,al){const g=x.g;g.strokeStyle=cssv(col);g.lineWidth=w||1;g.globalAlpha=al==null?1:al;g.beginPath();g.moveTo(x1,y1);g.lineTo(x2,y2);g.stroke();g.globalAlpha=1;}
function fxRc(x,X,Y,w,h,col,al){const g=x.g;g.fillStyle=cssv(col);g.globalAlpha=al==null?1:al;g.fillRect(X,Y,w,h);g.globalAlpha=1;}
function fxPl(x,pts,col,w,al,fill){const g=x.g;g.beginPath();pts.forEach((p,i)=>i?g.lineTo(p[0],p[1]):g.moveTo(p[0],p[1]));g.globalAlpha=al==null?1:al;if(fill){g.fillStyle=cssv(col);g.fill();}else{g.strokeStyle=cssv(col);g.lineWidth=w||1.5;g.stroke();}g.globalAlpha=1;}
const fxRes=(ty,f,fc,q)=>{const r=f/fc,a=1-r*r,b=r/q,d=Math.sqrt(a*a+b*b)+1e-9,m=ty===0?1/d:ty===1?b/d:ty===2?r*r/d:Math.abs(a)/d;return 20*Math.log10(m+1e-6);};
/* partial comb on the log frequency axis: bars at f0*n */
function fxComb(x,f0,map,col,al,top,bot,hf,n){for(let k=1;k<=(n||60);k++){const f=map(f0*k);if(f===null)continue;const X=x.fx(f);if(X<30||X>x.W-6)continue;const h=(bot-top)*(hf?hf(k):.9/Math.pow(k,.6));fxRc(x,X-1,bot-h,2,h,col,al);}}

/* ---- Envelope Filter: the filter shape now, the sweep range, and the dot that follows the level ---- */
FXDISP.envf=x=>{const {g,W,H,c}=x;c.dataset.tip='The filter shape for the chosen type. The grey curve is where it rests, the band shows how far the sound can push it, and the bright curve and dot follow the level of the sound (a looping demo hit when nothing plays).';
  let env=0,last=performance.now();
  c.draw=()=>{x.clear();x.fgrid();const now=performance.now(),dt=Math.min(.1,(now-last)/1000);last=now;const ty=Math.round(x.P('type')),f0=x.P('freq'),rg=x.P('range'),q=.5+x.P('res')*11,top=14,bot=H-14,gy=db=>bot-(clamp(db,-36,18)+36)/54*(bot-top);
    const lv=fxLevel(),tgt=clamp(lv.v*Math.pow(10,x.P('sens')/20)*1.4,0,1),tc=(tgt>env?x.P('att'):x.P('rel'))/1000;env+=(tgt-env)*(1-Math.exp(-dt/Math.max(.002,tc)));
    const fc=clamp(f0*Math.pow(2,rg*env),20,20000),fa=clamp(f0,20,20000),fb=clamp(f0*Math.pow(2,rg),20,20000);
    fxRc(x,Math.min(x.fx(fa),x.fx(fb)),top,Math.abs(x.fx(fb)-x.fx(fa)),bot-top,'--acc4',.1);
    for(const db of [12,0,-12,-24]){const y=gy(db);fxLn(x,30,y,W-6,y,'--grid',1);fxTx(x,(db>0?'+':'')+db,4,y+3,'--dim');}
    const curve=fcc=>{const p=[];for(let X=30;X<=W-6;X+=2){const f=x.xf(X);p.push([X,gy(fxRes(ty,f,fcc,q))]);}return p;};
    fxPl(x,curve(fa),'--dim',1,.7);const pc=curve(fc);fxPl(x,pc.concat([[W-6,bot],[30,bot]]),'--acc',0,.18,true);fxPl(x,pc,'--acc',2);
    const X=x.fx(fc);fxLn(x,X,top,X,bot,'--acc4',1,.6);g.fillStyle=cssv('--text');g.beginPath();g.arc(X,gy(fxRes(ty,fc,fc,q)),3,0,7);g.fill();
    x.cap(FXDEF.envf.ps.type.list[ty]+', '+fmtHz(fc)+(rg<0?' (moves down)':''));fxTx(x,'envelope '+Math.round(env*100)+'%'+(lv.demo?' (demo hit)':''),W-8,11,'--dim',1,true);};};

/* ---- Freeze: the last seconds, the held moment, the loop it plays ---- */
FXDISP.freeze=x=>{const {g,W,H,c}=x;c.dataset.tip='The last three seconds of sound (right edge is now). The bracket is the moment that is held; its ramps are the Fade. When Freeze is on, the held moment loops (second lane) at the pitch you set.';
  c.draw=()=>{x.clear();const on=x.P('on')>.5,size=x.P('size'),fade=x.P('fade'),pitch=x.P('pitch'),thru=x.P('thru'),lvl=x.P('level'),L=10,R=W-8,span=3000,t=performance.now()/1000,top=16,mid=top+34,u=ms=>ms/span*(R-L);
    const amp=age=>.2+.5*Math.abs(Math.sin(age/260+Math.sin(age/900)*2))*(.6+.4*Math.sin(age/1100));
    for(let X=L;X<=R;X+=2){const age=(R-X)/(R-L)*span+(on?0:t*400%1000*0),a=amp(age+(on?0:0))*34;fxLn(x,X,mid-a,X,mid+a,'--acc3',1.4,.75);}
    const hx=R-u(size),fw=Math.min(u(fade),u(size)/2);fxRc(x,hx,top-4,R-hx,mid*2-top-24,on?'--acc':'--acc4',on?.14:.08);
    fxPl(x,[[hx,mid+36],[hx+fw,top-4],[R-fw,top-4],[R,mid+36]],on?'--acc':'--acc4',1.4,.9);fxLn(x,hx,top-6,hx,mid+38,on?'--acc':'--acc4',1.4);fxLn(x,R,top-6,R,mid+38,on?'--acc':'--acc4',1.4);
    fxTx(x,'last 3 s',L,H-3,'--dim');fxTx(x,'now',R,H-3,'--dim',1,true);
    const ly=mid+54,seg=Math.max(14,u(size));fxRc(x,L,ly-12,R-L,24,'--panel',1);
    if(on){const ph=(t*1000*Math.pow(2,pitch/12)/size)%1;let X=L;let n=0;while(X<R&&n<40){const w=Math.min(seg,R-X);for(let q=0;q<w;q+=2){const age=(R-(R-u(size)+q/w*u(size)))/(R-L)*span;const a=amp(age)*9;fxLn(x,X+q,ly-a,X+q,ly+a,'--acc',1.4,.9);}
        if(X>L)fxLn(x,X,ly-11,X,ly+11,'--acc4',1,.7);X+=seg;n++;}fxLn(x,L+ph*Math.min(seg,R-L),ly-12,L+ph*Math.min(seg,R-L),ly+12,'--text',1.2,.8);}else fxTx(x,'Freeze is off: the sound passes',L+6,ly+3,'--dim');
    x.cap('hold '+Math.round(size)+' ms, '+(pitch>0?'+':'')+pitch.toFixed(0)+' st');fxTx(x,'fade '+Math.round(fade)+' ms, over '+Math.round(thru*100)+'%, '+(lvl>0?'+':'')+lvl.toFixed(0)+' dB',W-8,11,'--dim',1,true);};};

/* ---- Freq Shifter: every partial moves by the same number of Hz ---- */
FXDISP.fshift=x=>{const {g,W,H,c}=x;c.dataset.tip='A sound with harmonics (grey bars, every 110 Hz) and what the shifter makes of it. Every partial moves by the same number of Hz, so the neat harmonic spacing is lost: bells, metal and slow phasing. Blue is the left channel, pink the right; feedback adds the fainter repeats.';
  c.draw=()=>{x.clear();x.fgrid();const sh=x.P('shift'),fb=x.P('fb'),sp=x.P('spread'),f0=110,top=14,bot=H-14;
    fxComb(x,f0,f=>f,'--dim',.55,top,bot);
    for(let k=0;k<4;k++){const a=Math.pow(fb,k);if(a<.03)continue;for(const [side,col,m] of [[0,'--m1',1+sp*2],[1,'--acc2',1-sp*2]]){const s=sh*(k+1)*m;fxComb(x,f0,f=>{const o=Math.abs(f+s);return o<20?null:o;},col,.9*(k?a:1),top,bot,n=>.8/Math.pow(n,.6)*(k?.8:1));}}
    x.cap(sh===0?'Shift 0: unchanged':(sh>0?'+':'')+sh.toFixed(0)+' Hz: partials move by the same number of Hz');fxTx(x,'left blue, right pink'+(fb>.02?', feedback':''),W-8,11,'--dim',1,true);};};

/* ---- Noise Gate: transfer curve and timing ---- */
FXDISP.gate=x=>{const {g,W,H,c}=x;c.dataset.tip='Left: level in (across) against level out (up). Below the threshold the sound is turned down by Range; the dashed line is where it closes again (Hysteresis). The dot is the sound now. Right: what the gate does over time after a hit: Attack, Hold, Release.';
  c.draw=()=>{x.clear();const thr=x.P('thr'),rg=x.P('range'),hy=x.P('hyst'),att=x.P('att'),hold=x.P('hold'),rel=x.P('rel'),L=34,R=172,top=14,bot=H-16,gx=db=>L+(clamp(db,-80,0)+80)/80*(R-L),gy=db=>bot-(clamp(db,-80,0)+80)/80*(bot-top);
    for(const db of [0,-20,-40,-60,-80]){fxLn(x,L,gy(db),R,gy(db),'--grid',1);fxTx(x,String(db),4,gy(db)+3,'--dim');fxLn(x,gx(db),top,gx(db),bot,'--grid',1);}
    fxLn(x,gx(-80),gy(-80),gx(0),gy(0),'--dim',1,.5);const pts=[];for(let db=-80;db<=0;db+=1){const o=db<thr?Math.max(db+rg,-80):db;pts.push([gx(db),gy(o)]);}fxPl(x,pts,'--acc',2);
    for(let y=top;y<bot;y+=6)fxLn(x,gx(thr-hy),y,gx(thr-hy),y+3,'--acc4',1,.8);fxLn(x,gx(thr),top,gx(thr),bot,'--acc4',1,.6);
    const lv=fxLevel(),inDb=clamp(20*Math.log10(Math.max(lv.v*.5,1e-4)),-80,0),open=inDb>=thr-hy*(inDb<thr?1:0),outDb=inDb<thr?Math.max(inDb+rg,-80):inDb;g.fillStyle=cssv(inDb<thr?'--acc2':'--acc');g.beginPath();g.arc(gx(inDb),gy(outDb),3.2,0,7);g.fill();
    const tx0=186,tx1=W-8,tw=tx1-tx0-12,sa=Math.sqrt(att),sh=Math.sqrt(hold+4),sr=Math.sqrt(rel),tot=sa+sh+sr,p1=sa/tot*tw,p2=sh/tot*tw,p3=sr/tot*tw,yo=top+8,yc2=top+8+(bot-top-14)*clamp(-rg/80,.08,1),xs=tx0+6;
    fxPl(x,[[tx0,yc2],[xs,yc2],[xs+p1,yo],[xs+p1+p2,yo],[xs+p1+p2+p3,yc2],[tx1,yc2]],'--acc',2);
    fxTx(x,'A '+att.toFixed(1),tx0,H-4,'--dim');fxTx(x,'H '+Math.round(hold),tx0+40,H-4,'--dim');fxTx(x,'R '+Math.round(rel),tx0+78,H-4,'--dim');fxTx(x,'open',tx0,top+6,'--dim');fxTx(x,(rg<=-79?'silent':Math.round(rg)+' dB'),tx0,bot-2-0,'--dim');
    x.cap('threshold '+thr.toFixed(0)+' dB'+(lv.demo?'':'  gate '+(inDb>=thr?'open':'closed')));};};

/* ---- Granular: a cloud of grains ---- */
FXDISP.gran=x=>{const {g,W,H,c}=x;c.dataset.tip='A cloud of grains, scrolling left. Across is time, up is pitch (the middle line is the original). Wide grains are a long Grain size, more grains is Density, scattered height is Pitch random, pink grains play backwards. The bar below shows how far back in time the grains are picked from (Spray).';
  c.draw=()=>{x.clear();const sz=x.P('size'),den=x.P('density'),spr=x.P('spray'),pt=x.P('pitch'),pr=x.P('prand'),rv=x.P('rev'),sp=x.P('spread'),t=performance.now()/1000,top=16,bot=H-26,mid=(top+bot)/2,py=st=>mid-clamp(st,-24,24)/24*(bot-top)/2;
    for(const st of [-24,-12,0,12,24]){fxLn(x,10,py(st),W-8,py(st),'--grid',1);fxTx(x,(st>0?'+':'')+st,W-26,py(st)-2,'--dim');}fxLn(x,10,py(pt),W-34,py(pt),'--acc4',1,.7);
    const win=1.5,N=Math.min(150,Math.round(den*win)),gw=Math.max(3,Math.min(60,sz/500*70));
    for(let i=0;i<N;i++){const ph=((t/win*.55+i/N)%1),X=W-8-ph*(W-44),age=ph,fade=Math.sin(Math.PI*clamp(1-age,0,1)),pc=pt+(fxH(i,1)-.5)*2*pr,y=py(pc)+((fxH(i,3)-.5)*2*sp)*9,back=fxH(i,2)<rv,pan=(fxH(i,3)-.5)*2*sp;
      fxRc(x,X-gw/2,y-2,gw,4,back?'--acc2':(pan<0?'--m1':'--acc'),.15+.75*fade*(1-Math.abs(pan)*.3));}
    const by=H-12;fxRc(x,10,by,W-20,6,'--panel',1);const sw=clamp(spr/2,0,1)*(W-20);fxRc(x,W-10-sw,by,Math.max(3,sw),6,'--acc4',.8);fxTx(x,'back in time: '+spr.toFixed(2)+' s',12,by-3,'--dim');
    x.cap(Math.round(sz)+' ms grains, '+den.toFixed(0)+' per second'+(rv>.02?', '+Math.round(rv*100)+'% backwards':''));};};

/* ---- Wide (Haas): the two ears in time, and what a mono fold does ---- */
FXDISP.haas=x=>{const {g,W,H,c}=x;c.dataset.tip='Top: the same sound on the left and right, one side delayed (Haas time). Decorrelate smears the copy. Bottom: how the result folds to mono: the dips are the comb filter you get when left and right are added. Short times push the first dip high, which is safe.';
  c.draw=()=>{x.clear();const tm=x.P('time'),sd=Math.round(x.P('side')),dc=x.P('decor'),mx=x.P('mix'),L=40,R=W-10,top=14,lane=22,sx=ms=>L+ms/30*(R-L);
    fxTx(x,'L',12,top+lane*.5+4,'--m1');fxTx(x,'R',12,top+lane*1.5+8,'--acc2');
    for(let ms=0;ms<=30;ms+=10){fxLn(x,sx(ms),top,sx(ms),top+lane*2+8,'--grid',1);fxTx(x,ms+' ms',sx(ms)-8,top+lane*2+18,'--dim');}
    for(const [ch,col] of [[0,'--m1'],[1,'--acc2']]){const y=top+ch*(lane+6),dly=(ch===sd?tm:0);fxRc(x,L,y+lane-1,R-L,1,'--grid',1);fxRc(x,sx(0)-1,y+2,2,lane-4,col,.45);
      fxRc(x,sx(dly)-1,y+2,2,lane-4,col,1);if(dly>0&&dc>0)for(let k=1;k<=6;k++){const o=dly+k*dc*1.6*(.5+fxH(k,ch));fxRc(x,sx(Math.min(30,o))-1,y+lane*.35,1.5,lane*.55*(1-k/7),col,.5*dc);}}
    const by=H-24,bt=top+lane*2+26;for(const db of [0,-12,-24]){const y=bt+(-db)/30*(by-bt);fxLn(x,L,y,R,y,'--grid',1);fxTx(x,String(db),12,y+3,'--dim');}
    const pts=[];const gMix=mx;for(let X=L;X<=R;X+=2){const f=20*Math.pow(1000,(X-L)/(R-L)),re=1+gMix*Math.cos(2*Math.PI*f*tm/1000),im=gMix*Math.sin(2*Math.PI*f*tm/1000),m=Math.hypot(re,im)/(1+gMix);pts.push([X,bt+clamp(-20*Math.log10(m+1e-4),0,30)/30*(by-bt)]);}fxPl(x,pts,'--acc',1.8);
    for(const f of [100,1000,10000]){const X=L+Math.log(f/20)/Math.log(1000)*(R-L);fxTx(x,fmtHz(f),X-8,H-4,'--dim');}
    x.cap(tm<.1?'no delay: unchanged':'delay '+tm.toFixed(1)+' ms on the '+['left','right'][sd]+', first mono dip at '+fmtHz(500/Math.max(tm,.01)));};};

/* ---- Pitch Shift: partials move by a ratio ---- */
FXDISP.pitch=x=>{const {g,W,H,c}=x;c.dataset.tip='A sound with harmonics (grey) and the shifted sound (green): every partial is multiplied by the same ratio, so the sound keeps its character. Feedback adds the fainter repeats that climb or fall. Below: two overlapping windows, the Window setting.';
  c.draw=()=>{x.clear();x.fgrid();const semi=x.P('semi')+x.P('fine')/100,fb=x.P('fb'),win=x.P('win'),r=Math.pow(2,semi/12),f0=110,top=14,bot=H-34;
    fxComb(x,f0,f=>f,'--dim',.55,top,bot);for(let k=1;k<=4;k++){const a=k===1?1:Math.pow(fb,k-1);if(a<.04)continue;fxComb(x,f0,f=>{const o=f*Math.pow(r,k);return o>20&&o<20000?o:null;},k===1?'--acc':'--acc3',.9*a,top,bot,n=>.8/Math.pow(n,.6));}
    const X1=x.fx(f0),X2=x.fx(clamp(f0*r,20,20000));fxLn(x,X1,top+4,X2,top+4,'--acc4',1.5,.9);fxRc(x,X2-2,top+2,4,4,'--acc4',1);
    const wy=H-12,ww=clamp(win/120,.1,1)*(W-60)/1.6;for(const o of [0,.5]){const p=[];for(let q=0;q<=ww;q+=2)p.push([30+o*ww+q,wy-Math.pow(Math.sin(Math.PI*q/ww),2)*14]);fxPl(x,p,o?'--acc2':'--m1',1.4,.9);}fxTx(x,Math.round(win)+' ms windows',W-8,11,'--dim',1,true);
    x.cap((semi>0?'+':'')+semi.toFixed(2)+' st, x'+r.toFixed(3));};};

/* ---- Purrr Voice Channel: the tube stage and the harmonics it adds ---- */
FXDISP.purrvc=x=>{const {g,W,H,c}=x;c.dataset.tip='Left: how the chosen tube bends the sound (level in across, out up). 12AU7 is soft and clean, 12AT7 is in between, 12AX7 has the most gain and grit; aged tubes are looser. Right: the harmonics that bend adds to a pure tone: even ones (pink) are warm, odd ones (green) are edgy. A sketch from the Tube, Gain, Colour and Voltage settings.';
  c.draw=()=>{x.clear();const tb=Math.round(x.P('tube')),ga=x.P('gain'),co=x.P('colour'),vo=Math.round(x.P('volt')),vc=x.P('voicing'),
      GM=[.7,.7,1,1,1.5,1.55,1.6,1.7,1.4,1.45],AS=[.08,.12,.15,.2,.28,.32,.3,.36,.26,.4],AG=[0,1,0,1,0,0,0,0,0,1],
      dg=Math.pow(10,ga*.6/20)*(vo?.55:1)*GM[tb],as=(AS[tb]*(.5+co/100)),soft=AG[tb]?.75:1,fn=v=>{const y=Math.tanh(soft*(dg*v*.9+as))-Math.tanh(soft*as);return y;};
    let mx=1e-6;for(let i=0;i<=40;i++)mx=Math.max(mx,Math.abs(fn(i/20-1)));const f=v=>fn(v)/mx;
    const cx=84,cy=H/2+2,sx=62,sy=H/2-22;fxLn(x,cx,16,cx,H-12,'--grid',1);fxLn(x,12,cy,cx*2-12,cy,'--grid',1);fxLn(x,cx-sx,cy+sy,cx+sx,cy-sy,'--dim',1,.5);
    const p=[];for(let i=0;i<=120;i++){const v=i/60-1;p.push([cx+v*sx,cy-clamp(f(v),-1.2,1.2)*sy]);}fxPl(x,p,'--acc',2);
    const lv=fxLevel(),vi=lv.v*.9,xx=cx+vi*sx;g.fillStyle=cssv('--text');g.beginPath();g.arc(xx,cy-f(vi)*sy,3,0,7);g.fill();
    const N=256,re=[],im=[];for(let k=1;k<=8;k++){let a=0,b=0;for(let n=0;n<N;n++){const v=f(.85*Math.sin(2*Math.PI*n/N))*Math.sin(2*Math.PI*k*n/N),w=f(.85*Math.sin(2*Math.PI*n/N))*Math.cos(2*Math.PI*k*n/N);a+=v;b+=w;}re.push(Math.hypot(a,b)*2/N);}
    const bx=W/2+22,bw=(W-bx-12)/8,bt=24,bb=H-22;for(let db of [0,-20,-40,-60]){const y=bt+(-db)/60*(bb-bt);fxLn(x,bx-2,y,W-8,y,'--grid',1);fxTx(x,String(db),bx-24,y+3,'--dim');}
    for(let k=0;k<8;k++){const m=re[k]/Math.max(re[0],1e-6),db=k===0?0:clamp(20*Math.log10(m+1e-4),-60,0),y=bt+(-db)/60*(bb-bt);fxRc(x,bx+k*bw+2,y,bw-4,bb-y,k===0?'--text':(k%2?'--acc2':'--acc'),.85);fxTx(x,'H'+(k+1),bx+k*bw+3,H-10,'--dim');}
    x.cap(FXDEF.purrvc.ps.tube.list[tb]);fxTx(x,'voicing '+Math.round(vc)+'%'+(vo?', high voltage':''),W-8,11,'--dim',1,true);};};

/* ---- Ring Mod: sum and difference tones ---- */
FXDISP.ring=x=>{const {g,W,H,c}=x;c.dataset.tip='A sound with harmonics (grey bars, every 220 Hz) and what ring modulation makes of it. Every partial is replaced by two: its sum and its difference with the modulator, so a pitched sound turns into bells and metal. A Sine modulator gives the cleanest pairs; Triangle, Square and Saw add more.';
  c.draw=()=>{x.clear();x.fgrid();const fm=x.P('freq'),wv=Math.round(x.P('wave')),mx=x.P('mix'),f0=220,top=14,bot=H-14,MH=[[1],[1,0,1/9,0,1/25],[1,0,1/3,0,1/5],[1,1/2,1/3,1/4,1/5]][wv];
    fxComb(x,f0,f=>f,'--dim',.6*(1-mx*.7),top,bot,k=>.9/Math.pow(k,.6),12);
    for(let k=1;k<=12;k++)for(let m=0;m<MH.length;m++){if(!MH[m])continue;for(const sgn of [1,-1]){const o=Math.abs(f0*k+sgn*fm*(m+1));if(o<20||o>20000)continue;const X=x.fx(o),h=(bot-top)*.8/Math.pow(k,.6)*MH[m]*mx;if(h>1)fxRc(x,X-1,bot-h,2,h,sgn>0?'--acc':'--acc2',.9);}}
    const X0=x.fx(clamp(fm,20,20000));fxLn(x,X0,top,X0,bot,'--acc4',1,.7);fxTx(x,'mod '+fmtHz(fm),Math.min(X0+4,W-120),top+22,'--acc4');
    const ix=W-70,iy=top+22;fxRc(x,ix,iy-16,60,32,'--panel',.9);const wp=[];for(let q=0;q<=56;q++){const p=q/56*2%1,v=wv===0?Math.sin(2*Math.PI*p):wv===1?1-4*Math.abs(p-.5):wv===2?(p<.5?1:-1):1-2*p;wp.push([ix+2+q,iy-v*12]);}fxPl(x,wp,'--acc4',1.4);
    x.cap(FXDEF.ring.ps.wave.list[wv]+': sum green, difference pink');};};

/* ---- Rotary: the horn and the drum turning, and the two microphones ---- */
FXDISP.rotary=x=>{const {g,W,H,c}=x;c.dataset.tip='Seen from above: the horn (right, highs) and the drum (left, lows) turning. Switching Slow/Fast makes them speed up or slow down over the Ramp time, the horn first. The two dots are the microphones (Mic width); the bars show how loud each hears the horn right now. Drive is the glow of the amp.';
  const st={h:0,d:0,sh:.83,sd:.66,last:performance.now()};
  c.draw=()=>{x.clear();const now=performance.now(),dt=Math.min(.1,(now-st.last)/1000);st.last=now;const fast=x.P('speed')>.5,ac=x.P('accel'),hr=fast?6.8:.83,dr=fast?5.7:.66;
    st.sh+=(hr-st.sh)*(1-Math.exp(-dt/Math.max(.05,ac*.45)));st.sd+=(dr-st.sd)*(1-Math.exp(-dt/Math.max(.05,ac*.8)));st.h=(st.h+st.sh*dt)%1;st.d=(st.d+st.sd*dt)%1;
    const cx=W*.34,cy=H*.5-4,hx=W*.34+46,dx=W*.34-46,hy=cy-8,mix=x.P('horn'),dv=x.P('drive'),wd=x.P('width');
    g.strokeStyle=cssv('--acc4');g.globalAlpha=.15+dv*.5;g.lineWidth=2+dv*4;g.beginPath();g.arc(cx,cy,66,0,7);g.stroke();g.globalAlpha=1;
    const rot=(X,Y,r,ph,col,al,ln)=>{g.strokeStyle=cssv('--grid');g.lineWidth=1;g.beginPath();g.arc(X,Y,r,0,7);g.stroke();for(let k=0;k<2;k++){const a=(ph+k/2)*Math.PI*2;fxLn(x,X,Y,X+Math.cos(a)*r,Y+Math.sin(a)*r,col,ln,al);g.fillStyle=cssv(col);g.globalAlpha=al;g.beginPath();g.arc(X+Math.cos(a)*r,Y+Math.sin(a)*r,3.4,0,7);g.fill();g.globalAlpha=1;}};
    rot(dx,cy,28,st.d,'--m1',.35+(1-mix)*.65,3);rot(hx,hy,20,st.h,'--acc',.35+mix*.65,2.4);
    const my=cy+54,mic=[cx-wd*70,cx+wd*70],ha=st.h*Math.PI*2,da=st.d*Math.PI*2;
    fxTx(x,'horn',hx-9,hy+34,'--dim');fxTx(x,'drum',dx-10,cy+42,'--dim');
    mic.forEach((mxp,i)=>{g.fillStyle=cssv(i?'--acc2':'--m1');g.beginPath();g.arc(mxp,my+6,4,0,7);g.fill();});
    const lev=(mxp,X,Y,ph)=>{const a=ph*Math.PI*2,dxv=mxp-X,dyv=my+6-Y,ang=Math.atan2(dyv,dxv);return .5+.5*Math.cos(a-ang);};
    const bx=W-62;for(let i=0;i<2;i++){const lh=lev(mic[i],hx,hy,st.h),ld=lev(mic[i],dx,cy,st.d);const v=clamp(mix*lh+(1-mix)*ld,0,1);fxRc(x,bx+i*22,24,14,H-48,'--panel',1);fxRc(x,bx+i*22,24+(H-48)*(1-v),14,(H-48)*v,i?'--acc2':'--m1',.9);fxTx(x,i?'R':'L',bx+i*22+3,H-18,'--dim');}
    x.cap(fast?'Fast: horn '+st.sh.toFixed(1)+' Hz':'Slow: horn '+st.sh.toFixed(1)+' Hz');fxTx(x,'drum '+st.sd.toFixed(1)+' Hz',8,H-4,'--dim');};};

/* ---- Stutter: one bar, the triggers and the slices they repeat ---- */
FXDISP.stutter=x=>{const {g,W,H,c}=x;c.dataset.tip='One bar (four beats). The ticks are the triggers (Trigger); on each one there is a Chance that a slice of the length you set (Slice) is repeated until the next trigger. Filled blocks are repeats, the grey line is the sound passing through. The pattern changes every bar, like the real thing. The line is the playhead.';
  let bar=0,lastP=0;
  c.draw=()=>{x.clear();const bt=60/(S.p&&S.p.bpm||120),dv=FX_BEATS[Math.round(x.P('div'))],ln=FX_BEATS[Math.round(x.P('len'))],pr=x.P('prob'),L=10,R=W-10,top=22,bot=H-22,bw=(R-L)/4,t=performance.now()/1000,beat=(t/bt)%4;
    if(beat<lastP)bar++;lastP=beat;
    for(let b=0;b<=4;b++){fxLn(x,L+b*bw,top-6,L+b*bw,bot+4,'--grid',1);if(b<4)fxTx(x,String(b+1),L+b*bw+3,bot+14,'--dim');}
    fxLn(x,L,(top+bot)/2,R,(top+bot)/2,'--grid',1);const n=Math.ceil(4/dv-1e-6);let hits=0;
    for(let j=0;j<n;j++){const b0=j*dv,b1=Math.min(4,b0+dv),hit=fxH(j,bar)<pr;fxLn(x,L+b0*bw,top-8,L+b0*bw,top,'--acc4',1.4);
      if(hit){hits++;let q=b0,k=0;while(q<b1-1e-6&&k<64){const w=Math.min(ln,b1-q);fxRc(x,L+q*bw+1,top+6,Math.max(1.5,w*bw-2),bot-top-12,'--acc',k%2?.55:.85);q+=ln;k++;}}else fxRc(x,L+b0*bw+1,(top+bot)/2-2,Math.max(1,(b1-b0)*bw-2),4,'--dim',.5);}
    const X=L+beat*bw;fxLn(x,X,top-10,X,bot+4,'--text',1.4,.9);
    x.cap('every '+FXDEF.stutter.ps.div.list[Math.round(x.P('div'))]+', '+FXDEF.stutter.ps.len.list[Math.round(x.P('len'))]+' slice, '+Math.round(pr*100)+'%: '+hits+' of '+n+' hit');};};

/* ---- Bass Weight: the weight added under the note ---- */
FXDISP.subx=x=>{const {g,W,H,c}=x;c.dataset.tip='The bass range on a log axis. The grey bar is your note (Frequency). Green is the weight added one octave below (Amount), pink the harmonics added above it (Harmonics) so the bass still speaks on small speakers. The wave below is the note with the weight added.';
  c.draw=()=>{x.clear();const f=x.P('freq'),am=x.P('amount'),hm=x.P('harm'),lv=x.P('level'),L=30,R=W-10,top=16,bot=H-48,mx=f2=>L+Math.log(f2/20)/Math.log(500/20)*(R-L);
    for(const hz of [20,30,50,100,200,500]){fxLn(x,mx(hz),top,mx(hz),bot,'--grid',1);fxTx(x,fmtHz(hz),mx(hz)-7,bot+10,'--dim');}
    const bar=(fq,h,col,al)=>{if(fq>500||fq<20)return;fxRc(x,mx(fq)-2,bot-(bot-top)*h,4,(bot-top)*h,col,al);};
    bar(f,.7,'--dim',.9);bar(f/2,am*.9+.04,'--acc',.95);bar(f*2,hm*.45,'--acc2',.9);bar(f*3,hm*.3,'--acc2',.8);bar(f*4,hm*.18,'--acc2',.7);
    const wy=H-17,pts=[],ph=performance.now()/1000;for(let X=L;X<=R;X+=2){const u=(X-L)/(R-L)*3*Math.PI*2+ph,v=Math.sin(u)+am*Math.sin(u/2)*.9+hm*.3*Math.sin(2*u);pts.push([X,wy-v/2.2*13]);}fxPl(x,pts,'--acc',1.6);
    x.cap(Math.round(f)+' Hz note, weight at '+Math.round(f/2)+' Hz');fxTx(x,'level '+(lv>0?'+':'')+lv.toFixed(1)+' dB',W-8,11,'--dim',1,true);};};

/* ---- Talk Box: the vowel chart and where the mouth is now ---- */
const FX_VOW=[[800,1200],[400,2000],[300,2500],[500,900],[325,700]];
FXDISP.talk=x=>{const {g,W,H,c}=x;c.dataset.tip='The vowel chart (open mouth at the bottom, front of the mouth on the left). The dot is the mouth now: LFO glides round the vowels, Steps jumps through the vowels you set, Envelope opens with the level of the sound, Manual follows Position. The curve below is the filter it makes: two peaks, the vowel formants.';
  let ff=null,last=performance.now();
  c.draw=()=>{x.clear();const now=performance.now(),dt=Math.min(.1,(now-last)/1000);last=now;const t=now/1000,md=Math.round(x.P('mode')),rt=x.P('rate'),ns=Math.round(x.P('steps')),gl=x.P('glide'),shf=x.P('shift'),rs=x.P('res'),L=34,R=W-10,top=16,bot=H-48,
      px=f2=>R-(clamp(f2,500,2800)-500)/2300*(R-L),py=f1=>top+(clamp(f1,200,900)-200)/700*(bot-top),V=['A','E','I','O','U'],sq=[];for(let i=1;i<=8;i++)sq.push(Math.round(x.P('s'+i)));
    const fm=Math.pow(2,shf*.5);
    for(let v=0;v<5;v++){const X=px(FX_VOW[v][1]*fm),Y=py(FX_VOW[v][0]*fm);g.strokeStyle=cssv('--grid');g.lineWidth=1;g.beginPath();g.arc(X,Y,9,0,7);g.stroke();fxTx(x,V[v],X-3,Y+3,'--acc4');}
    let tf1=0,tf2=0,lab='';const pos=(u)=>{const k=clamp(u,0,1)*(ns-1),i0=Math.floor(k),i1=Math.min(ns-1,i0+1),fr=k-i0,a=FX_VOW[sq[i0]],b=FX_VOW[sq[i1]];return [a[0]+(b[0]-a[0])*fr,a[1]+(b[1]-a[1])*fr];};
    const pts=[];for(let i=0;i<ns;i++){const v=FX_VOW[sq[i]];pts.push([px(v[1]*fm),py(v[0]*fm)]);}if(md<2)fxPl(x,pts,'--acc3',1,.6);
    let target;if(md===0){const u=(t*rt)%1,tri=u<.5?u*2:2-u*2;target=pos(tri);lab='LFO '+rt.toFixed(2)+' Hz';}
    else if(md===1){const i=Math.floor(t*rt)%ns,v=FX_VOW[sq[i]];target=[v[0],v[1]];lab='step '+(i+1)+' of '+ns;pts.forEach((p,k)=>{fxTx(x,String(k+1),p[0]+6,p[1]-5,'--acc3',.9);});}
    else if(md===2){const lv=fxLevel(),u=clamp(lv.v*Math.pow(10,x.P('sens')/20)*1.2,0,1);target=pos(u);lab='envelope '+Math.round(u*100)+'%'+(lv.demo?' (demo)':'');}
    else{target=pos(x.P('pos'));lab='manual '+Math.round(x.P('pos')*100)+'%';}
    const k=1-Math.exp(-dt/Math.max(.004,(1-gl)*.25+.004));ff=ff||[target[0],target[1]];ff[0]+=(target[0]-ff[0])*k;ff[1]+=(target[1]-ff[1])*k;tf1=ff[0]*fm;tf2=ff[1]*fm;
    const X=px(tf2),Y=py(tf1);g.fillStyle=cssv('--acc');g.beginPath();g.arc(X,Y,5,0,7);g.fill();fxTx(x,'F2',R-14,bot+9,'--dim');fxTx(x,'F1',4,top+8,'--dim');
    const cy0=bot+8,ch=H-cy0-6,q=1.5+rs*10,pp=[];for(let u=0;u<=W-40;u+=2){const f=40*Math.pow(2800/40*1.4,u/(W-40));const a=1/Math.sqrt(1+Math.pow(q*(f/tf1-tf1/f),2)),b=1/Math.sqrt(1+Math.pow(q*(f/tf2-tf2/f),2));pp.push([30+u,cy0+ch-clamp(Math.max(a,b*.8),0,1)*ch]);}fxPl(x,pp,'--acc',1.6);
    x.cap(['LFO','Steps','Envelope','Manual'][md]+': '+lab);fxTx(x,'F1 '+Math.round(tf1)+'  F2 '+Math.round(tf2)+' Hz',W-8,11,'--dim',1,true);};};

/* ---- Transient: the hit before and after ---- */
FXDISP.trans=x=>{const {g,W,H,c}=x;c.dataset.tip='A drum hit as it comes in (grey) and as it leaves (green). Attack changes the first punch, Sustain changes the tail after it. Up makes it stronger, down softens it. The line sweeps the hit again and again.';
  c.draw=()=>{x.clear();const at=x.P('attack'),su=x.P('sustain'),L=10,R=W-10,top=16,bot=H-20,t=performance.now()/1000,env=u=>(u<.03?u/.03:1)*Math.exp(-(u-.03)*5.2)*(.7+.3*Math.cos(u*60)*Math.exp(-u*8)),
      gn=u=>{const s=1/(1+Math.exp(-(u-.11)*60));return (1+at*.95*(1-s))*(1+su*.95*s)};
    for(const db of [0,-12,-24]){const y=bot-(1+db/30)*(bot-top)*.9;fxLn(x,L,y,R,y,'--grid',1);}
    const a=[],b=[];for(let X=L;X<=R;X+=2){const u=(X-L)/(R-L),e=env(u),y0=bot-e*(bot-top)*.78,y1=bot-clamp(e*gn(u),0,1.3)*(bot-top)*.78;a.push([X,y0]);b.push([X,y1]);}
    fxPl(x,b.concat([[R,bot],[L,bot]]),'--acc',0,.22,true);fxPl(x,a,'--dim',1.2,.9);fxPl(x,b,'--acc',2);
    const ph=(t%1.5)/1.5,X=L+ph*(R-L);fxLn(x,X,top,X,bot,'--text',1,.6);
    const dbA=20*Math.log10(1+at*.95),dbS=20*Math.log10(1+su*.95);fxTx(x,'punch',L+4,top+8,'--acc4');fxTx(x,(dbA>=0?'+':'')+dbA.toFixed(1)+' dB',L+38,top+8,'--text');fxTx(x,'tail',L+(R-L)*.45,top+8,'--acc4');fxTx(x,(dbS>=0?'+':'')+dbS.toFixed(1)+' dB',L+(R-L)*.45+26,top+8,'--text');
    x.cap('Attack '+Math.round(at*100)+'%, Sustain '+Math.round(su*100)+'%');};};

/* ---- Autotune: the scale grid, the wobbly voice and the corrected line ---- */
const FX_SCALES=[[0,1,2,3,4,5,6,7,8,9,10,11],[0,2,4,5,7,9,11],[0,2,3,5,7,8,10],[0,2,3,5,7,8,11],[0,2,4,7,9],[0,3,5,7,10],[0,3,5,6,7,10],[0,2,3,5,7,9,10],[0,2,4,5,7,9,10],[0,1,3,5,7,8,10],[0,2,4,6,8,10],[0,7],[0]];
FXDISP.tune=x=>{const {g,W,H,c}=x;c.dataset.tip='One octave of notes. Bright rows are the notes of the chosen Key and Scale. The blue line is a wobbly voice, the green line is what Autotune makes of it: Retune speed 0 snaps it at once (the robot effect), higher values glide. Amount blends between the two, Shift moves the result.';
  const hist=[],NH=240;let last=performance.now(),vy=0;
  c.draw=()=>{x.clear();const now=performance.now(),t=now/1000,key=Math.round(x.P('key')),sc=FX_SCALES[Math.round(x.P('scale'))],spd=x.P('speed'),am=x.P('amount'),sf=x.P('shift')+x.P('fine')/100,L=34,R=W-8,top=12,bot=H-10,rows=13,rh=(bot-top)/rows,ry=s=>bot-(s+.5)*rh;
    const dt=Math.min(.1,(now-last)/1000);last=now;const pin=6+3.6*Math.sin(t*1.1)+1.3*Math.sin(t*3.3+1)+.5*Math.sin(t*7.1),inSc=(s)=>sc.includes(((Math.round(s)-key)%12+12)%12);
    let best=Math.round(pin),bd=99;for(let d=-6;d<=6;d++){const s=Math.round(pin)+d;if(inSc(s)&&Math.abs(s-pin)<bd){bd=Math.abs(s-pin);best=s;}}
    const tgt=pin+(best-pin)*am;vy+=(tgt-vy)*(spd<=0?1:1-Math.exp(-dt/(spd/1000)));hist.push([pin,vy]);if(hist.length>NH)hist.shift();
    for(let s=0;s<rows;s++){const nm=FX_NOTE[((s+key)%12+12)%12],ins=inSc(s+key)||0,on=sc.includes(((s)%12+12)%12);fxRc(x,L,top+(rows-1-s)*rh,R-L,rh-1,on?'--acc3':'--panel',on?.22:.35);fxTx(x,nm,6,ry(s)+3,on?'--text':'--dim');}
    const mk=i=>[L+i/(NH-1)*(R-L),ry(hist[i][0]-key+0)];const p1=[],p2=[];for(let i=0;i<hist.length;i++){const X=L+(i+(NH-hist.length))/(NH-1)*(R-L);p1.push([X,ry(hist[i][0]-key)]);p2.push([X,ry(hist[i][1]+sf-key)]);}
    fxPl(x,p1,'--m1',1.4,.9);fxPl(x,p2,'--acc',2);
    x.cap(FX_NOTE[key]+' '+FXDEF.tune.ps.scale.list[Math.round(x.P('scale'))]+', '+(spd<=0?'snap at once':'glide '+Math.round(spd)+' ms'));fxTx(x,(sf>0?'+':'')+sf.toFixed(1)+' st  amount '+Math.round(am*100)+'%',W-8,11,'--dim',1,true);};};

/* ---- Unisoniser: the voices spread by pitch and by pan ---- */
FXDISP.unison=x=>{const {g,W,H,c}=x;c.dataset.tip='Each bar is one copy of your sound. Across is how far it is detuned (cents); the colour is where it sits left (blue) to right (pink) with Width. The wave below is the beating you hear when the copies play together.';
  c.draw=()=>{x.clear();const n=Math.round(x.P('voices')),dt=x.P('detune'),sp=x.P('spread'),win=x.P('win'),L=24,R=W-12,top=24,bot=H-52,cx=(L+R)/2,sx=c=>cx+c/50*(R-L)/2,t=performance.now()/1000;
    for(const ct of [-50,-25,0,25,50]){fxLn(x,sx(ct),top-8,sx(ct),bot+4,'--grid',1);fxTx(x,(ct>0?'+':'')+ct+' ct',sx(ct)-12,bot+14,'--dim');}
    const cs=[];for(let i=0;i<n;i++){const u=n>1?i/(n-1)*2-1:0,ct=u*dt,pan=(i%2?1:-1)*sp*Math.abs(u<0?u:u)*(i%2?1:1),col=n<2?'--acc':(pan<-.0?'--m1':'--acc2');cs.push(ct);const h=(bot-top)*(.55+.4*(1-Math.abs(u)));g.fillStyle=cssv(col);g.globalAlpha=.55+.4*(1-Math.abs(u));g.fillRect(sx(ct)-3,bot-h,6,h);g.globalAlpha=1;fxRc(x,sx(ct)-3,bot-h-3,6,3,'--text',.8);}
    const wy=H-20,pts=[];for(let X=L;X<=R;X+=2){const u=(X-L)/(R-L)*2;let v=0;for(const ct of cs)v+=Math.sin(2*Math.PI*(u*8)*(1+ct*.0035*3)+t*0);pts.push([X,wy-v/Math.max(1,n)*13]);}fxPl(x,pts,'--acc',1.4,.95);
    x.cap(n+' voices, '+(n>1?'±'+dt.toFixed(0)+' ct':'one voice')+', width '+Math.round(sp*100)+'%');fxTx(x,'grain '+Math.round(win)+' ms',W-8,11,'--dim',1,true);};};

/* ---- Utility: the stereo picture after gain, pan, mono, invert and swap ---- */
FXDISP.util=x=>{const {g,W,H,c}=x;c.dataset.tip='A stereo test tone drawn as left against right (a vectorscope). A line standing up is mono, a wide cloud is wide, a line leaning is more on one side. Mono collapses it, Invert flips a channel, Swap mirrors it, Pan leans it. The bars show the gain each side gets in dB.';
  c.draw=()=>{x.clear();const ga=x.P('gain'),pan=x.P('pan'),mono=x.P('mono')>.5,inv=Math.round(x.P('invert')),sw=x.P('swap')>.5,dc=x.P('dc')>.5,cx=84,cy=H/2+2,rr=H/2-24,t=performance.now()/1000;
    g.strokeStyle=cssv('--grid');g.lineWidth=1;g.beginPath();g.arc(cx,cy,rr,0,7);g.stroke();fxLn(x,cx-rr,cy,cx+rr,cy,'--grid',1);fxLn(x,cx,cy-rr,cx,cy+rr,'--grid',1);fxLn(x,cx-rr*.7,cy+rr*.7,cx+rr*.7,cy-rr*.7,'--grid',1,.6);fxLn(x,cx-rr*.7,cy-rr*.7,cx+rr*.7,cy+rr*.7,'--grid',1,.6);
    const gl=Math.cos((pan+1)*Math.PI/4)*Math.SQRT2,gr=Math.sin((pan+1)*Math.PI/4)*Math.SQRT2,lin=Math.pow(10,ga/20);const pts=[];
    for(let i=0;i<260;i++){const u=i/260*Math.PI*2*3+t*.3;let l=Math.sin(u)+.45*Math.sin(u*2.6+1),r=Math.sin(u+.55)+.4*Math.sin(u*3.3);l*=.55;r*=.55;if(mono){const m=(l+r)/2;l=m;r=m;}if(inv===1||inv===3)l=-l;if(inv===2||inv===3)r=-r;if(sw){const q=l;l=r;r=q;}l*=gl*lin;r*=gr*lin;
      const X=cx+(r-l)*.7071*rr*.9,Y=cy-(l+r)*.7071*rr*.9;g.fillStyle=cssv('--acc');g.globalAlpha=.25+.6*(i/260);g.fillRect(X-1,Y-1,2,2);}g.globalAlpha=1;
    fxTx(x,'L',cx-rr-10,cy-rr+4,'--m1');fxTx(x,'R',cx+rr+3,cy-rr+4,'--acc2');fxTx(x,'mono',cx-9,cy-rr-3,'--dim');
    const bx=W/2+40,bt=22,bb=H-22,sy=db=>bb-(clamp(db,-24,24)+24)/48*(bb-bt),dl=ga+20*Math.log10(Math.max(gl,1e-3)),dr=ga+20*Math.log10(Math.max(gr,1e-3));
    for(const db of [24,12,0,-12,-24]){fxLn(x,bx-6,sy(db),bx+100,sy(db),'--grid',1);fxTx(x,(db>0?'+':'')+db,bx-30,sy(db)+3,'--dim');}
    for(let i=0;i<2;i++){const d=i?dr:dl,y0=sy(0),y1=sy(d);fxRc(x,bx+10+i*40,Math.min(y0,y1),26,Math.max(1.5,Math.abs(y1-y0)),i?'--acc2':'--m1',.9);fxTx(x,(i?'R ':'L ')+(d>0?'+':'')+d.toFixed(1),bx+6+i*40,H-8,'--text');}
    x.cap((mono?'Mono, ':'')+(inv?['','invert L, ','invert R, ','invert both, '][inv]:'')+(sw?'swapped, ':'')+(ga>0?'+':'')+ga.toFixed(1)+' dB');if(dc)fxTx(x,'DC filter on',W-8,11,'--acc4',1,true);};};

/* ---- Vocal FX: the voice spectrum for the chosen voice ---- */
FXDISP.vocal=x=>{const {g,W,H,c}=x;c.dataset.tip='The spectrum of the voice you pick. The bars are the harmonics of the voice, the line is the vowel shape (formants) that shapes them: Chipmunk lifts everything, Monster lowers it, Opera adds vibrato and a bright ring near 3 kHz, Choir stacks detuned copies, Robot is one flat pitch, Whisper is noise with no pitch. The strip below is the vibrato.';
  c.draw=()=>{x.clear();x.fgrid();const md=Math.round(x.P('mode')),am=x.P('amount'),vw=x.P('vowel'),vb=x.P('vib'),vr=x.P('rate'),br=x.P('bright'),t=performance.now()/1000,top=14,bot=H-36,
      F0=[300,75,220,170,110,0][md],FS=[1.4,.72,1,1,1,1][md],A=FX_VOW[0],U=FX_VOW[4],f1=(A[0]+(U[0]-A[0])*vw)*FS,f2=(A[1]+(U[1]-A[1])*vw)*FS,f3=2500*FS,vib=Math.sin(t*2*Math.PI*vr)*vb*(md===2?.035:.012);
    const env=f=>{const q=md===4?3:5;return Math.max(.12*Math.pow(f/200,br*.4)*.4,Math.max(1/(1+Math.pow(q*(f/f1-f1/f),2)),.8/(1+Math.pow(q*(f/f2-f2/f),2)),.55/(1+Math.pow(q*(f/f3-f3/f),2)),md===2?.9/(1+Math.pow(8*(f/3000-3000/f),2)):0))};
    const pe=[];for(let X=30;X<=W-6;X+=2){const f=x.xf(X);pe.push([X,bot-clamp(md===5?.5*env(f):env(f),0,1)*(bot-top)]);}fxPl(x,pe,'--acc4',1.5,.9);
    if(md===5){for(let X=32;X<W-6;X+=4){const f=x.xf(X),h=(bot-top)*env(f)*(.25+.75*fxH(Math.round(X),Math.floor(t*14)))*am;fxRc(x,X,bot-h,2,h,'--dim',.7);}}
    else{const nv=md===3?4:1;for(let v=0;v<nv;v++){const dt0=md===3?(v-1.5)*.012:0,f0=F0*(1+dt0+vib);for(let k=1;k<=60;k++){const f=f0*k;if(f>19000)break;const X=x.fx(f);if(X<30)continue;const h=(bot-top)*env(f)*(md===4?.9:.9/Math.pow(k,.35))*am;fxRc(x,X-1,bot-h,2,h,v%2?'--acc2':'--acc',md===3?.6:.9);}}}
    const sy=H-17;fxLn(x,30,sy,W-8,sy,'--grid',1);const vp=[];for(let X=30;X<=W-8;X+=2){const u=(X-30)/(W-38);vp.push([X,sy-Math.sin(2*Math.PI*(u*vr*.9+t*vr*.15))*vb*12*(md===2?1.6:1)]);}fxPl(x,vp,'--acc3',1.3);fxTx(x,'vibrato '+vr.toFixed(1)+' Hz '+Math.round(vb*100)+'%',W-8,11,'--dim',1,true);
    x.cap(FXDEF.vocal.ps.mode.list[md]+(md===5?': noise, no pitch':', pitch '+Math.round(F0)+' Hz'));};};

/* ---- X-over Delay: the taps of both sides, the cross feed and the filter in the loop ---- */
FXDISP.xdelay=x=>{const {g,W,H,c}=x;c.dataset.tip='The echoes in time. Blue is the left side, pink the right (its time is Time times the ratio). Cross sends each echo to the other side, so they ping-pong; Feedback sets how fast they fade. The curve below is the filter every repeat passes through (Low cut and High cut), so the repeats get thinner.';
  c.draw=()=>{x.clear();const sy=Math.round(x.P('sync')),tm=sy>0?60000/(S.p&&S.p.bpm||120)*FX_BEATS_SYNC(sy):x.P('time'),ra=x.P('ratio'),fb=x.P('fb'),cr=x.P('cross'),lc=x.P('lc'),hc=x.P('hc'),L=12,R=W-10,top=14,lane=24,tl=tm,tr=tm*ra,span=Math.max(tl,tr)*5.2;
    const sx=ms=>L+ms/span*(R-L);for(const [ch,col] of [[0,'--m1'],[1,'--acc2']]){const y=top+ch*(lane+4);fxRc(x,L,y+lane,R-L,1,'--grid',1);fxRc(x,L,y+2,2,lane-2,col,.5);}
    for(let s0=0;s0<2;s0++){let a=1,ms=0,side=s0,k=0;while(k<10&&a>.03){ms+=(side===0?tl:tr);if(ms>span)break;const y=top+side*(lane+4);fxRc(x,sx(ms)-1,y+lane-(lane-4)*a,3,(lane-4)*a,side?'--acc2':'--m1',.95);
        if(cr>.04){const y2=top+(1-side)*(lane+4);fxRc(x,sx(ms)-1,y2+lane-(lane-4)*a*cr,3,(lane-4)*a*cr,side?'--m1':'--acc2',.55);fxLn(x,sx(ms),y+lane,sx(ms),y2+lane,'--dim',1,.35);}
        if(cr>.5)side=1-side;a*=fb;k++;}}
    const fy0=top+2*(lane+4)+12,fy1=H-14;fxTx(x,'0',L,fy0-3,'--dim');fxTx(x,Math.round(span)+' ms',R,fy0-3,'--dim',1,true);
    for(const db of [0,-12,-24]){const y=fy0+(-db)/30*(fy1-fy0);fxLn(x,L,y,R,y,'--grid',1);}
    const pp=[];for(let X=L;X<=R;X+=2){const f=20*Math.pow(1000,(X-L)/(R-L)),a=1/Math.sqrt(1+Math.pow(lc/f,4)),b=1/Math.sqrt(1+Math.pow(f/hc,4));pp.push([X,fy0+clamp(-20*Math.log10(a*b+1e-4),0,30)/30*(fy1-fy0)]);}fxPl(x,pp,'--acc',1.8);
    for(const f of [100,1000,10000])fxTx(x,fmtHz(f),L+Math.log(f/20)/Math.log(1000)*(R-L)-8,H-3,'--dim');
    x.cap('left '+Math.round(tl)+' ms, right '+Math.round(tr)+' ms, cross '+Math.round(cr*100)+'%');};};
const FX_BEATS_SYNC=i=>[0,4,2,1,.5,.25,.125,2/3,1/3,1/6,1.5,.75,.375][i];
