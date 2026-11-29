/* part 3j: Unisoniser, Rotary, X-over delay (ideas from the Cobalt8 effect list; our own maths) */
class FxUnison{constructor(E){this.E=E;this.ps=[];for(let i=0;i<8;i++){const p=new PS(E.sr);p.ph=i/8;this.ps.push(p);}}
  proc(L,R,n,P){const sr=this.E.sr,V=Math.max(2,Math.min(8,Math.round(P('voices')))),det=P('detune'),spr=P('spread'),w=P('win'),g=1/Math.sqrt(V),r=[],gl=[],gr=[];
    for(let v=0;v<V;v++){const u=V>1?2*v/(V-1)-1:0;r.push(Math.pow(2,det*u/1200));const a=(spr*u*.5+.5)*PI/2;gl.push(Math.cos(a)*Math.SQRT2*g);gr.push(Math.sin(a)*Math.SQRT2*g);this.ps[v].setW(sr,w);}
    for(let i=0;i<n;i++){const m=(L[i]+R[i])*.5;let ol=0,or=0;for(let v=0;v<V;v++){const y=this.ps[v].p(m,r[v]);ol+=y*gl[v];or+=y*gr[v];}L[i]=ol;R[i]=or;}}}
fx('unison','Unisoniser','Modulation','Turns any sound into a unison stack: two to eight pitch shifted copies, detuned and spread across the stereo field. Thickens leads, pads and even single voices.',[
 ['voices','Voices',2,8,4,{k:'int',tip:'How many copies.'}],['detune','Detune',0,50,15,{u:' ct',tip:'Spread of the detune between the outer copies, in cents.'}],
 ['spread','Width',0,1,.8,{tip:'How far the copies spread left and right.'}],['win','Grain',15,60,30,{u:' ms',tip:'Length of the pitch shifter grains: shorter is tighter on fast notes, longer is smoother on pads.'}]
],FxUnison,.5);

class FxRotary{constructor(E){this.E=E;const sr=E.sr;this.dh=new Delay(Math.floor(sr*.01)+16);this.dd=new Delay(Math.floor(sr*.01)+16);this.lp=0;this.hs=.83;this.ds=.67;this.hp=0;this.dp=0;}
  proc(L,R,n,P){const sr=this.E.sr,fast=Math.round(P('speed'))===1,acc=P('accel'),dr=P('drive'),hb=P('horn'),wd=P('width'),kH=1-Math.exp(-1/(sr*acc)),kD=1-Math.exp(-1/(sr*acc*1.6)),th=fast?6.75:.83,td=fast?5.9:.67,
      a=1-Math.exp(-TAU*800/sr),dk=1+dr*4,dn=1/dk,gh=hb*2,gd=(1-hb)*2;
    for(let i=0;i<n;i++){let m=(L[i]+R[i])*.5;if(dr>0)m=Math.tanh(m*dk)*dn;this.lp+=a*(m-this.lp);const lo=this.lp,hi=m-lo;this.dh.write(hi);this.dd.write(lo);
      this.hs+=(th-this.hs)*kH;this.ds+=(td-this.ds)*kD;this.hp+=this.hs/sr;if(this.hp>=1)this.hp-=1;this.dp+=this.ds/sr;if(this.dp>=1)this.dp-=1;
      let o=[0,0];for(let c=0;c<2;c++){const ah=Math.sin(TAU*(this.hp+c*.25)),ad=Math.sin(TAU*(this.dp+c*.25));
        const yh=this.dh.read((1+ah)*.0007*sr+2)*(1+.4*ah),yd=this.dd.read((1+ad)*.0002*sr+2)*(1+.25*ad);o[c]=yh*gh+yd*gd;}
      const mm=(o[0]+o[1])*.5,ss=(o[0]-o[1])*.5*wd;L[i]=mm+ss;R[i]=mm-ss;}}}
fx('rotary','Rotary','Modulation','Rotating speaker: a spinning horn for the highs and a slower drum for the lows, with the speed-up and slow-down of the real thing. Organs, keys, leads.',[
 ['speed','Speed',0,0,0,{list:['Slow','Fast'],tip:'Slow (chorale) or Fast (tremolo). Switching glides between them like the motor speeding up.'}],
 ['accel','Ramp time',.1,5,1.2,{k:'exp',u:' s',tip:'How long the horn takes to change speed; the drum takes a little longer.'}],
 ['drive','Drive',0,1,.2,{tip:'Warm overdrive of the amplifier before the rotors.'}],['horn','Horn / drum',0,1,.5,{tip:'Balance between the horn (highs) and the drum (lows).'}],
 ['width','Mic width',0,1,.8,{tip:'How far apart the two microphones are: 0 is mono.'}]
],FxRotary,1);

class FxXDelay{constructor(E){this.E=E;const m=Math.floor(E.sr*4)+16;this.dl=[new Delay(m),new Delay(m)];this.hp=[new BiS(),new BiS()];this.lp=[new BiS(),new BiS()];this.tl=0;this.tr=0;this.init=false;}
  proc(L,R,n,P){const E=this.E,sr=E.sr,beat=60000/E.pv.bpm,sl=P('sync'),ms=sl>0?beat*SYNCDIV[sl]:P('time'),fb=Math.min(.95,P('fb')),cr=P('cross'),rt=P('ratio');
    for(let c=0;c<2;c++){this.hp[c].set('hp',P('lc'),.7071,0,sr);this.lp[c].set('lp',P('hc'),.7071,0,sr);}
    const tgL=clamp(ms*sr*.001,8,sr*3.9),tgR=clamp(ms*rt*sr*.001,8,sr*3.9);if(!this.init){this.tl=tgL;this.tr=tgR;this.init=true;}
    for(let i=0;i<n;i++){this.tl+=(tgL-this.tl)*.0012;this.tr+=(tgR-this.tr)*.0012;const yl=this.dl[0].read(this.tl-1),yr=this.dl[1].read(this.tr-1);
      const fl=this.lp[0].p(0,this.hp[0].p(0,yl)),fr=this.lp[1].p(1,this.hp[1].p(1,yr));
      this.dl[0].write(L[i]+fb*((1-cr)*fl+cr*fr));this.dl[1].write(R[i]+fb*((1-cr)*fr+cr*fl));L[i]=yl;R[i]=yr;}}}
fx('xdelay','X-over Delay','Delay','Two delays whose repeats cross over: each echo feeds the other side, so the repeats weave left and right in two different times.',[
 ['sync','Time sync',0,12,6,{list:SYNCL,tip:'Hz means use the free time below. Anything else locks the left time to the tempo.'}],['time','Time',1,2000,300,{k:'exp',u:' ms',tip:'Free left time, used when Time sync is Hz.'}],
 ['ratio','Right time',.25,2,.75,{tip:'Right time as a part of the left time: 0.75 is three quarters, 1.5 is one and a half.'}],
 ['fb','Feedback',0,.95,.45,{tip:'How many repeats.'}],['cross','Cross',0,1,.7,{tip:'How much of each repeat goes to the other side. 0 is two separate delays, 1 is full ping-pong between the two times.'}],
 ['lc','Low cut',20,2000,120,{k:'exp',u:' Hz',tip:'Removes lows from the repeats.'}],['hc','High cut',500,20000,7000,{k:'exp',u:' Hz',tip:'Darkens each repeat.'}]
],FxXDelay,.3);

/* Vocal FX: turns the synth into a singing voice character: chipmunk, monster, opera, choir, robot or whisper. Pitch shifting plus a three formant vowel filter. */
const VFORM=[[800,1150,2900],[400,1600,2700],[270,2140,2950],[450,830,2830],[325,700,2530]];
class FxVocal{constructor(E){this.E=E;this.ps=[new PS(E.sr),new PS(E.sr),new PS(E.sr)];this.ps[1].ph=.33;this.ps[2].ph=.66;this.bp=[new BiS(),new BiS(),new BiS()];this.vp=0;this.t=0;this.env=0;}
  proc(L,R,n,P){const sr=this.E.sr,md=Math.round(P('mode')),am=P('amount'),vw=P('vowel'),vib=P('vib'),rate=P('rate'),br=P('bright');
    const st=md===0?7+5*am:md===1?-(7+5*am):0,r0=Math.pow(2,st/12),fs=(md===0?1.25+.35*am:md===1?.7-.15*am:1)*Math.pow(2,br*.5);
    const p=clamp(vw,0,1)*4,i=Math.min(3,Math.floor(p)),f=p-i;for(let j=0;j<3;j++)this.bp[j].set('bp',clamp((VFORM[i][j]*(1-f)+VFORM[i+1][j]*f)*fs,60,sr*.45),[6,9,11][j],0,sr);
    const vc=vib*(md===2?45:md===3?20:12),ch=md===3?6+10*am:0,cu=Math.pow(2,ch/1200),cd=1/cu,ea=1-Math.exp(-1/(sr*.005)),er=1-Math.exp(-1/(sr*.06)),fw=md>=2?am:.5*am;
    for(let k=0;k<n;k++){const m=(L[k]+R[k])*.5;this.vp+=rate/sr;if(this.vp>=1)this.vp-=1;const r=r0*Math.pow(2,vc*Math.sin(TAU*this.vp)/1200);
      let yl,yr;if(md===3){const a=this.ps[0].p(m,r*cu),b=this.ps[1].p(m,r*cd),c=this.ps[2].p(m,r);yl=(a+.6*c)*.62;yr=(b+.6*c)*.62;}else{yl=yr=this.ps[0].p(m,r);}
      if(md===4){this.t+=100/sr;if(this.t>=1)this.t-=1;const rg=Math.sin(TAU*this.t)*1.4;yl=yl*(1-am)+yl*rg*am;yr=yr*(1-am)+yr*rg*am;}
      if(md===5){const a=Math.abs(yl);this.env+=(a>this.env?ea:er)*(a-this.env);const nz=(Math.random()*2-1)*this.env*1.6*am;yl=yl*(1-am)+nz;yr=yr*(1-am)+nz;}
      const fm=(yl+yr)*.5,fo=(this.bp[0].p(0,fm)+.7*this.bp[1].p(0,fm)+.45*this.bp[2].p(0,fm))*2.2;
      L[k]=(fo*fw+yl*(1-fw*.7))*1.7;R[k]=(fo*fw+yr*(1-fw*.7))*1.7;}}}
fx('vocal','Vocal FX','Voice','Makes the synth sing in a character: Chipmunk and Monster shift the pitch and the formants up or down, Opera sings a wide vibrato on a vowel, Choir is three detuned singers, Robot rings like a vocoder robot, Whisper turns it into breath.',[
 ['mode','Voice',0,0,2,{list:['Chipmunk','Monster','Opera','Choir','Robot','Whisper'],tip:'The character.'}],
 ['amount','Amount',0,1,.7,{tip:'How strong the character is: for Chipmunk and Monster how far the pitch moves (7 to 12 semitones), for the others how much of the vowel and effect you hear.'}],
 ['vowel','Vowel',0,1,0,{tip:'Which vowel it sings: A, E, I, O, U from left to right. Modulate it to make it talk.'}],
 ['vib','Vibrato',0,1,.4,{tip:'Depth of the vibrato (opera gets the widest).'}],['rate','Vib rate',2,8,5.5,{u:' Hz',tip:'Speed of the vibrato.'}],
 ['bright','Brightness',-1,1,0,{tip:'Moves the vowel formants up (brighter, smaller singer) or down (darker, bigger singer).'}]
],FxVocal,.7);

/* ================= EQ modes: Analog, Digital, Paragraphic (same knobs as EQ, so switching the mode keeps your settings) =================
   Analog: bells get wider at small boosts (proportional Q), shelves have the small bump and dip of passive EQs, high-pass and low-pass are a gentle 12 dB.
   Digital: exact constant Q bells, Butterworth 24 dB high-pass and low-pass (flat right up to the corner).
   Paragraphic: all four bands are bells you can place anywhere (the low and high bands become bells, Q 1). */
class FxEqV{constructor(E,mode){this.E=E;this.mode=mode;this.b=[0,1,2,3].map(()=>new BiS());this.h=[new BiS(),new BiS()];this.l=[new BiS(),new BiS()];}
  proc(L,R,n,P){const sr=this.E.sr,b=this.b,m=this.mode,g=[P('lg'),P('m1g'),P('m2g'),P('hg')];
    const pq=(q,gd)=>m===1?q*(.4+.6*Math.min(1,Math.abs(gd)/12)):q;
    if(m===3){b[0].set('peak',P('lf'),1,g[0],sr);b[3].set('peak',P('hf'),1,g[3],sr);}
    else{const sq=m===1?1:.7071;b[0].set('ls',P('lf'),sq,g[0],sr);b[3].set('hs',P('hf'),sq,g[3],sr);}
    b[1].set('peak',P('m1f'),pq(P('m1q'),g[1]),g[1],sr);b[2].set('peak',P('m2f'),pq(P('m2q'),g[2]),g[2],sr);
    const hp=P('hp'),lp=P('lp'),uh=hp>22,ul=lp<19000,QB=m===2?[.5412,1.3066]:[.7071,.7071],two=m!==1;
    if(uh){this.h[0].set('hp',hp,m===1?.6:QB[0],0,sr);this.h[1].set('hp',hp,QB[1],0,sr);}
    if(ul){this.l[0].set('lp',lp,m===1?.6:QB[0],0,sr);this.l[1].set('lp',lp,QB[1],0,sr);}
    for(let i=0;i<n;i++){let l=L[i],r=R[i];
      if(uh){l=this.h[0].p(0,l);r=this.h[0].p(1,r);if(two){l=this.h[1].p(0,l);r=this.h[1].p(1,r);}}
      for(let k=0;k<4;k++)if(Math.abs(g[k])>.02){l=b[k].p(0,l);r=b[k].p(1,r);}
      if(ul){l=this.l[0].p(0,l);r=this.l[0].p(1,r);if(two){l=this.l[1].p(0,l);r=this.l[1].p(1,r);}}
      L[i]=l;R[i]=r;}}}
class FxEqA extends FxEqV{constructor(E){super(E,1);}}class FxEqD extends FxEqV{constructor(E){super(E,2);}}class FxEqP extends FxEqV{constructor(E){super(E,3);}}
{const ps=FXDEF.eq.order.map(s=>[s.key,s.l,s.min,s.max,s.d,{k:s.k,u:s.u,tip:s.tip}]);
 fx('eqa','Analog EQ','Tone','The EQ with an analog feel: bells widen at small boosts, shelves have the soft bump and dip of passive EQs, gentle 12 dB cuts. Musical broad strokes.',ps,FxEqA,-1);
 fx('eqd','Digital EQ','Tone','The EQ as an exact digital tool: constant Q bells and flat 24 dB Butterworth high-pass and low-pass. Surgical.',ps,FxEqD,-1);
 fx('eqp','Paragraphic EQ','Tone','Four bells you can place anywhere (no shelves): fix or shape four spots freely.',ps,FxEqP,-1);}

/* ================= Dual Band Drive: one split, each side its own curve (keep the lows clean, drive the top) ================= */
class FxDbDist{constructor(E){this.E=E;this.x=new XSplit(2);this.xd=new XSplit(2);this.bb=mbBufs(2);this.bd=mbBufs(2);this.os=[new OS4(),new OS4()];this.od=new OS4();this.f=[250];this.dc=[0,0];
    this.ad=[0,1].map(()=>[{x:0,F:0},{x:0,F:0}]);this.fn=this.ad.map(a=>[(x,t)=>t<0?x:shpAd(a[0],t,x),(x,t)=>t<0?x:shpAd(a[1],t,x)]);}
  proc(L,R,n,P){const sr=this.E.sr;this.f=[P('x1')];this.x.set(this.f,sr);this.x.split(L,R,n,this.bb);const K=['l','h'],og=dbv(P('out'));
    for(let i=0;i<n;i++){L[i]=0;R[i]=0;}
    for(let b=0;b<2;b++){const t=P(K[b]+'t')-1,dg=t<0?1:dbv(P(K[b]+'d')),lv=dbv(P(K[b]+'g'))*(t<0?1:Math.pow(dg,-.6))*og,o=this.os[b],f=this.fn[b],bl=this.bb[b].l,br=this.bb[b].r;o.prep(sr);
      for(let i=0;i<n;i++){L[i]+=o.p(0,bl[i]*dg,f[0],t,0)*lv;R[i]+=o.p(1,br[i]*dg,f[1],t,0)*lv;}}
    for(let i=0;i<n;i++){this.dc[0]+=DCB*(L[i]-this.dc[0]);L[i]-=this.dc[0];this.dc[1]+=DCB*(R[i]-this.dc[1]);R[i]-=this.dc[1];}}
  alignDry(L,R,n){this.xd.set(this.f,this.E.sr);this.xd.split(L,R,n,this.bd);this.od.prep(this.E.sr);const id=x=>x;
    for(let i=0;i<n;i++){L[i]=this.od.p(0,this.bd[0].l[i]+this.bd[1].l[i],id,0,0);R[i]=this.od.p(1,this.bd[0].r[i]+this.bd[1].r[i],id,0,0);}}}
{const TY=['Clean','Soft','Hard','Tube','Fold','Tape','Diode','Rectify','Sine','Fuzz','Asym'],B=[['l','Low',0,0],['h','High',3,12]],ps=[['x1','Split',40,4000,250,{k:'exp',u:' Hz',tip:'Border between the low and the high band.'}]];
 for(const b of B)ps.push([b[0]+'t',b[1]+' curve',0,0,b[2],{list:TY,tip:'Distortion curve of the '+b[1].toLowerCase()+' band. Clean leaves the band untouched.'}],[b[0]+'d',b[1]+' drive',0,36,b[3],{u:' dB',tip:'How hard the '+b[1].toLowerCase()+' band is driven. The level is evened out automatically.'}],[b[0]+'g',b[1]+' level',-24,12,0,{u:' dB',tip:'Level of the '+b[1].toLowerCase()+' band after the drive.'}]);
 ps.push(['out','Output',-24,12,0,{u:' dB',tip:'Output level.'}]);
 fx('dbdist','Dual Band Drive','Distort','Two bands with one split: the classic keep-the-low-end-clean drive. Each band has its own curve, drive and level. Oversampled and anti-aliased.',ps,FxDbDist,1);}

/* ================= Colour EQ (dynamic): harmonics only in one band and only when that band gets loud ================= */
class FxDcol{constructor(E){this.E=E;this.os=new OS4();this.od=new OS4();this.bp=[new BiS(),new BiS()];this.env=[0,0];this.st=[{t:0,g:1,ga:1,ka:0,kr:0},{t:0,g:1,ga:1,ka:0,kr:0}];
    this.fn=[0,1].map(ch=>(v)=>{const S=this.st[ch],b=this.bp[ch].p(0,v),a=Math.abs(b);this.env[ch]=a>this.env[ch]?this.env[ch]+(a-this.env[ch])*S.ka:this.env[ch]+(a-this.env[ch])*S.kr;
      const ed=20*Math.log10(this.env[ch]+1e-9),g=Math.pow(10,S.amt*clamp((ed-S.thr)/12,0,1)/20);return v+(shp(S.t,b*g)/g-b);});}
  proc(L,R,n,P){const sr=this.E.sr,s4=sr*4,og=dbv(P('out'));for(const S of this.st){S.t=P('t');S.amt=P('amt');S.thr=P('thr');S.ka=1-Math.exp(-1/(s4*P('att')*.001));S.kr=1-Math.exp(-1/(s4*P('rel')*.001));}
    for(const f of this.bp)f.set('bp',P('f'),P('q'),0,s4);this.os.prep(sr);
    for(let i=0;i<n;i++){L[i]=this.os.p(0,L[i],this.fn[0],0,0)*og;R[i]=this.os.p(1,R[i],this.fn[1],0,0)*og;}}
  alignDry(L,R,n){this.od.prep(this.E.sr);const id=x=>x;for(let i=0;i<n;i++){L[i]=this.od.p(0,L[i],id,0,0);R[i]=this.od.p(1,R[i],id,0,0);}}}
{const TY=['Soft','Hard','Tube','Fold','Tape','Diode','Rectify','Sine','Fuzz','Asym'];
 fx('dcol','Colour EQ','Distort','A dynamic colour EQ: adds harmonics only in one frequency band, and only when that band gets louder than the threshold. Brings out a snare crack or a lead bite without fizz everywhere. Oversampled.',[
  ['f','Freq',80,12000,2500,{k:'exp',u:' Hz',tip:'Centre of the band that gets colour.'}],['q','Width',.3,6,1,{k:'exp',tip:'Width of the band. Higher is narrower.'}],
  ['thr','Threshold',-60,0,-30,{u:' dB',tip:'The band starts to get colour above this level.'}],['amt','Amount',0,30,12,{u:' dB',tip:'How hard the band is driven when it is 12 dB above the threshold.'}],
  ['t','Curve',0,0,2,{list:TY,tip:'Distortion curve that makes the colour.'}],['att','Attack',.1,50,3,{k:'exp',u:' ms',tip:'How fast the colour comes in.'}],['rel','Release',10,800,120,{k:'exp',u:' ms',tip:'How fast it goes away.'}],
  ['out','Output',-24,12,0,{u:' dB',tip:'Output level.'}]
 ],FxDcol,1);}
