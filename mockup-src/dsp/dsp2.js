function nzSlow(clk,sr){const T=clk/sr,P2=2*Math.PI;return{g1:.5+.5*Math.sin(P2*T*.083)*Math.sin(P2*T*.029+1.3),sw:Math.pow(.5-.5*Math.cos(P2*T/8.5+.8*Math.sin(P2*T/21)),1.5),rp:.5+.5*Math.sin(P2*T*.6)*Math.sin(P2*T*.23)};} // slow movement of the texture noises, from the engine clock
function frameRd(T,m,f,p){const A=T.lv[m][f],ix=p*2048,i0=ix|0,fq=ix-i0;return A[i0]+(A[i0+1]-A[i0])*fq;} // one frame of a band-limited table, no frame morph (Classic)
const JPOFF=[-0.11002313,-0.06288439,-0.01952356,0.01991221,0.06216538,0.10745242];
const JPC=[10028.7312891634,-50818.8652045924,111363.4808729368,-138150.6761080548,106649.6679158292,-53046.9642751875,17019.9518580080,-3425.0836591318,404.2703938388,-24.1878824391,0.6717417634,0.0030115596];
function jpCurve(x){let y=0;for(const c of JPC)y=y*x+c;return Math.max(0,y);}
function jpCen(m){return -0.55366*m+0.99785;}function jpSide(m){return -0.73764*m*m+1.2841*m+0.044372;}
const SQ2=Math.SQRT2;
/* part 2: modulation sources, filters, voice */
const BLK=32;
G.BLK=BLK;
// extra params: pitch mod, attack curve, per-source envelopes, draw envelopes
const fmDepth=x=>x+2*x*x*x; // FM and Lin FM depth: gentle at the bottom, 3 times deeper at 100% (v0.8.2)
const OSK='abcdef',SLOT=[0,1,2,5,6,7],MSL=[0,1,2,3,5,6,7,4],TKOF=[0,1,2,3,7,4,5,6]; // mixer channel of each source slot: A B C Sub Noise D E F
for(const o of OSK)def(o+'.pit','Pitch',-48,48,0,{u:' st',vo:true,tip:'Pitch offset in semitones. Modulate it with an envelope for pitch drops and bends.'});
for(const x of ['a','b','c','sub','nz','d','e','f']){
  const nm={a:'OSC A',b:'OSC B',c:'OSC C',sub:'Sub',nz:'Noise',d:'OSC D',e:'OSC E',f:'OSC F'}[x];
  def(x+'.ea','Attack',0.5,10000,0.5,{k:'exp',u:' ms',vo:true,tip:nm+' own envelope attack.'});
  def(x+'.ed','Decay',1,10000,10000,{k:'exp',u:' ms',vo:true,tip:nm+' own envelope decay.'});
  def(x+'.es','Sustain',0,1,1,{vo:true,tip:nm+' own envelope sustain.'});
  def(x+'.er','Release',1,15000,15000,{k:'exp',u:' ms',vo:true,tip:nm+' own envelope release.'});
  def(x+'.env','Envelope',0,15,0,{k:'list',list:'envsel',tip:'Which envelope shapes the volume of '+nm+'. Env 1 is the main amp envelope. Pick another to give this source its own attack and tail, then edit it in the envelope bank.'});
  def(x+'.eo','Own env',0,1,0,{k:'int',tip:'On: this source ignores envelope 1 and uses its own envelope, so it can have a different attack and tail than the rest.'});
}
for(let i=1;i<=16;i++)def('e'+i+'.ca','Atk curve',-1,1,0,{vo:true,tip:'Attack curve: positive is fast at the start, negative is slow at the start.'});
for(let i=1;i<=16;i++){
  def('e'+i+'.elp','Loop',0,2,0,{k:'list',list:'elp',tip:'Off: a normal envelope. AD loop: while the key is held the attack and decay repeat (from the sustain level), for pulsing sounds. ADSR loop: attack, decay and release repeat while the key is held. When you let go, the release plays as usual.'});
  def('e'+i+'.em','Character',0,2,0,{k:'list',list:'eem',tip:'Digital: exact segments shaped by the curve knobs (Serum style). Analog: capacitor style, the attack bends like an RC charge and decay and release fall exponentially, like hardware envelopes. PPG: straight lines, the more linear feel of the old wavetable synths. The curve knobs only work in Digital.'});
  def('e'+i+'.dly','Delay',0,2000,0,{u:' ms',tip:'Wait this long after the note starts before the attack begins (a DADSR envelope).'});
  def('e'+i+'.tb','Time',0,1,0,{k:'list',list:'etb',tip:'ms: attack, hold, decay and release are free times. BPM: each time snaps to the nearest 1/64 note at the song tempo, so the envelope locks to the beat.'});
  def('e'+i+'.ka','Steps A',2,32,8,{k:'int',tip:'Komplex: number of steps in curve A.'});
  def('e'+i+'.kb','Steps B',2,32,5,{k:'int',tip:'Komplex: number of steps in curve B. A different count than A makes a pattern that takes long to repeat.'});
  def('e'+i+'.ksa','Pattern A',0,99,1,{k:'int',tip:'Komplex: which pattern curve A plays (each number is a different set of step values).'});
  def('e'+i+'.ksb','Pattern B',0,99,2,{k:'int',tip:'Komplex: which pattern curve B plays.'});
  def('e'+i+'.kc','Curve',0,4,0,{k:'list',list:'kcurve',tip:'How the curves move from step to step: Step holds, Linear ramps, Smooth eases, Saw restarts every step, Curve bends.'});
  def('e'+i+'.kbl','Blend',0,1,.5,{tip:'Komplex: 0 is curve A only, 1 is curve B only, in between both mixed.'});
  def('e'+i+'.ken','Entropy',0,1,0,{tip:'Komplex: each new cycle changes the step values a little (more is wilder). 0 repeats exactly.'});
  def('e'+i+'.pth','Path',0,7,0,{k:'list',list:'pth',tip:'Path: the shape the point travels on. X is this modulator, Y is its second output (Mod n Y). Manual XY: no travel, you place the point with the pad or the X and Y knobs (a joystick for two targets).'});
  def('e'+i+'.px','X',0,1,.5,{vo:true,tip:'Path Manual XY: the X position (this modulator output). Modulate it to move the point.'});
  def('e'+i+'.py','Y',0,1,.5,{vo:true,tip:'Path Manual XY: the Y position (the Mod n Y output).'});
  def('e'+i+'.mode','Type',0,5,0,{k:'list',list:'emode',tip:'What this modulator slot is: ADSR envelope, a drawn shape, an LFO, a random source, Komplex step curves, or a Path with two outputs (X and Y). All of them run per voice and start with each note.'});
  def('e'+i+'.lr','Rate',0.02,40,2,{k:'exp',u:' Hz',tip:'Speed of the LFO or random source in Hz (when Sync is Hz).'});
  def('e'+i+'.lsy','Sync',0,12,0,{k:'list',list:'sync',tip:'Tempo sync for the LFO or random source. Hz uses the Rate knob.'});
  def('e'+i+'.lsh','Shape',0,17,0,{k:'list',list:'lshape',tip:'LFO shape. The Chaos shapes never repeat: Lorenz swirls, Rossler spirals, Logistic jumps in steps.'});
  def('e'+i+'.lmd','Trigger',0,1,0,{k:'list',list:'ltrig',tip:'Retrig: the LFO restarts and repeats with each note. Env: it runs one cycle per note and then holds, like an envelope with the LFO shape.'});
  def('e'+i+'.ldl','Delay',0,3000,0,{u:' ms',tip:'Wait this long after the note starts before the LFO begins (then Fade in brings it up).'});
  def('e'+i+'.rsh','Random',0,8,1,{k:'list',list:'rshape',tip:'Random type: S&H holds steps, Smooth glides, Steps 4 and 8 repeat a pattern, Slew and Walk drift, Noise is fast, Gate jumps on and off, Ramp picks random slopes.'});
  def('e'+i+'.lph','Phase',0,1,0,{tip:'Start phase of the LFO at each note.'});
  def('e'+i+'.lsm','Smooth',0,1,0,{tip:'Smooths the LFO or random output.'});
  def('e'+i+'.lfd','Fade in',0,3000,0,{u:' ms',tip:'Time for the LFO or random source to fade in after the note starts.'});
  def('e'+i+'.len','Length',20,16000,1000,{k:'exp',u:' ms',tip:'Length of the drawn shape when Sync is off.'});
  def('e'+i+'.sync','Sync',0,8,5,{k:'list',list:'esync',tip:'Length of the drawn shape in bars and beats, locked to the tempo (default 1 bar). Off uses the Length knob in milliseconds.'});
  def('e'+i+'.loop','Loop',0,3,0,{k:'list',list:'eloop',tip:'Once: plays one time per note like an envelope (for example a pitch drop for a kick) and stays at the end. Loop: repeat the whole shape while the key is held. Hold: stop at the end marker while the key is held, then play the rest on release. Markers: repeat between the two markers while held, then play the rest on release.'});
  def('e'+i+'.ls','Loop start',0,1,0,{tip:'Start marker (snaps to a point).'});
  def('e'+i+'.le','Loop end',0,1,1,{tip:'End marker (snaps to a point).'});
  def('e'+i+'.slew','Smooth',0.05,100,2,{k:'exp',u:' ms',tip:'Rounds off hard jumps in the drawn shape so they do not click. 0.5 to 2 ms keeps edges sharp but clean; more makes the shape softer.'});
}
LISTS.emode=['ADSR','Draw','LFO','Random','Komplex','Path'];LISTS.pth=['Circle','Figure 8','Lissajous','Square','Triangle','Star','Spiral','Manual XY'];LISTS.kcurve=['Step','Linear','Smooth','Saw','Curve'];LISTS.etb=['ms','BPM'];LISTS.ltrig=['Retrig','Env'];LISTS.eem=['Digital','Analog','PPG'];LISTS.elp=['Off','AD loop','ADSR loop'];LISTS.rshape=['S&H','Smooth','Steps 4','Steps 8','Slew','Walk','Noise','Gate','Ramp'];G.RSHAPE=[5,6,8,9,10,11,12,13,14];LISTS.esync=['Off','1/16','1/8','1/4','1/2','1 bar','2 bars','4 bars','8 bars'];LISTS.eloop=['Once (envelope)','Loop','Hold at marker','Loop markers'];G.ESYNCB=[0,.25,.5,1,2,4,8,16,32];LISTS.envsel=[];for(let i=1;i<=16;i++)LISTS.envsel.push('Env '+i);LISTS.fenvsel=['None'].concat(LISTS.envsel);
for(const k in PR){if(/^(e(1[0-6]|[1-9])|l[1-4])\.(a|h|d|s|r|c|ca|rate|ph|fade|sm|len|lr|lph|lsm|lfd)$/.test(k))PR[k].vo=true;}
for(const k of ['glide'])PR[k].vo=false;
const SRCS=['e1','e2','e3','e4','e5','e6','e7','e8','e9','e10','e11','e12','e13','e14','e15','e16','l1','l2','l3','l4','m1','m2','m3','m4','m5','m6','m7','m8','vel','key','wheel','bend','at','rnd','out','y1','y2','y3','y4','y5','y6','y7','y8','y9','y10','y11','y12','y13','y14','y15','y16','q1','q2','q3','q4','r1','r2','ap','av','in'];
const SRCNAME={e9:'Env 9',e10:'Env 10',e11:'Env 11',e12:'Env 12',e13:'Env 13',e14:'Env 14',e15:'Env 15',e16:'Env 16',e1:'Env 1',e2:'Env 2',e3:'Env 3',e4:'Env 4',e5:'Env 5',e6:'Env 6',e7:'Env 7',e8:'Env 8',l1:'LFO 1',l2:'LFO 2',l3:'LFO 3',l4:'LFO 4',m1:'Macro 1',m2:'Macro 2',m3:'Macro 3',m4:'Macro 4',m5:'Macro 5',m6:'Macro 6',m7:'Macro 7',m8:'Macro 8',vel:'Velocity',key:'Key',wheel:'Mod Wheel',bend:'Pitch Bend',at:'Aftertouch',rnd:'Random',out:'Audio Out'};for(let i=1;i<=16;i++)SRCNAME['y'+i]='Mod '+i+' Y';for(let i=1;i<=4;i++)SRCNAME['q'+i]='Seq lane '+i;SRCNAME.r1='Roll lane A';SRCNAME.r2='Roll lane B';SRCNAME.ap='Arp step';SRCNAME.av='Arp accent';SRCNAME.in='Input follower';
const SRCGLOBAL={in:1,ap:1,av:1,q1:1,q2:1,q3:1,q4:1,r1:1,r2:1,l1:1,l2:1,l3:1,l4:1,m1:1,m2:1,m3:1,m4:1,m5:1,m6:1,m7:1,m8:1,vel:1,key:1,wheel:1,bend:1,at:1,out:1};
G.SRCS=SRCS;G.SRCNAME=SRCNAME;G.SRCGLOBAL=SRCGLOBAL;

const g_=(x,k)=>Math.abs(k)<1e-3?x:(1-Math.exp(-k*x))/(1-Math.exp(-k));

/* envelope: delay-less DAHDSR with curves, or drawn shape */
function pblep(t,dt){if(t<dt){t/=dt;return t+t-t*t-1;}if(t>1-dt){t=(t-1)/dt;return t*t+t+t+1;}return 0;}
function subWave(w,p,dt,pw){dt=Math.min(.45,Math.max(1e-6,dt));
  switch(w){
    case 0:return Math.sin(TAU*p);
    case 1:return p<.5?4*p-1:3-4*p;
    case 2:case 4:return ((p<pw?1:-1)+pblep(p,dt)-pblep((p-pw+1)%1,dt))*.7;
    case 3:return ((2*p-1)-pblep(p,dt))*.7;
    case 5:{const s=Math.sin(TAU*p);return (s>0?s:0)*1.6-.5;}
    case 6:return Math.tanh(Math.sin(TAU*p)*3)*.9;
    case 7:return (Math.sin(TAU*p)+.5*Math.sin(TAU*2*p)+.25*Math.sin(TAU*3*p))*.62;
    default:return p<.5?1-16*(p-.25)*(p-.25):-(1-16*(p-.75)*(p-.75));}}
/* BPM time mode: snap a time in ms to the nearest 1/64 note (zero stays zero) */
function bsnap(ms,bpm){if(!(ms>0))return ms;const q=60000/Math.max(20,bpm||120)/16;return Math.max(q,Math.round(ms/q)*q);}
G.bsnap=bsnap;
/* Komplex modulator: two step curves (2 to 32 steps) from pattern numbers, blended; entropy varies the steps from cycle to cycle. ph counts cycles of curve A (curve B runs at the same step speed). Output 0..1. */
function khash(a,b,c){const x=Math.sin(a*12.9898+b*78.233+c*37.719)*43758.5453;return x-Math.floor(x);}
function kcurve(t,n,seed,cv,en){const st=t*n,i=Math.floor(st),f=st-i,cy=Math.floor(i/n),j=((i%n)+n)%n,j2=(j+1)%n,cy2=j2===0?cy+1:cy;
  const val=(jj,cc)=>{const b=khash(seed,jj,0);return en>0?Math.min(1,Math.max(0,b+(khash(seed,jj,cc+1)-.5)*en)):b;};const a=val(j,cy),b=val(j2,cy2);
  switch(cv){case 1:return a+(b-a)*f;case 2:{const u=f*f*(3-2*f);return a+(b-a)*u;}case 3:return a*f;case 4:{const u=f*f;return a+(b-a)*u;}default:return a;}}
function komplex(ph,na,nb,sa,sb,cv,bl,en){const A=kcurve(ph,Math.max(2,na),sa,cv,en),B=kcurve(ph*Math.max(2,nb)/Math.max(2,na),Math.max(2,nb),sb+100,cv,en);return A*(1-bl)+B*bl;}
G.komplex=komplex;
class Env{
  constructor(){this.st=0;this.v=0;this.x=0;this.v0=0;this.t=0;this.a0=0;this.y=0;}
  on(){this.a0=this.st===0?0:this.v;this.st=1;this.x=0;this.t=0;this.dlt=0;} // retrigger starts the attack from the current level (no drop to zero, no click)
  off(){if(this.st!==0&&this.st!==5){this.st=5;this.x=0;this.v0=this.v;}}
  tick(dt,a,h,d,s,r,ca,c){ // dt seconds, times in ms
    if(this.dly>0&&this.st===1&&(this.dlt||0)<this.dly){this.dlt=(this.dlt||0)+dt*1000;this.v=this.a0;return this.v;} // Delay stage (DADSR)
    if(this.an===2)return this.tickP(dt,a,h,d,s,r);
    if(this.an)return this.tickA(dt,a,h,d,s,r);
    switch(this.st){
      case 1:this.x+=dt*1000/a;if(this.x>=1){this.x=0;this.v=1;this.st=h>0?2:3;}else this.v=this.a0+(1-this.a0)*g_(this.x,ca*5);break;
      case 2:this.x+=dt*1000/h;this.v=1;if(this.x>=1){this.x=0;this.st=3;}break;
      case 3:this.x+=dt*1000/d;if(this.x>=1){this.x=1;this.st=4;this.v=s;if(this.lp===1){this.st=1;this.x=0;this.a0=s;}else if(this.lp===2){this.st=6;this.x=0;this.v0=s;}}else this.v=s+(1-s)*(1-g_(this.x,-c*5));break;
      case 6:this.x+=dt*1000/r;if(this.x>=1){this.v=0;this.st=1;this.x=0;this.a0=0;}else this.v=this.v0*(1-g_(this.x,-c*5));break; // ADSR loop: the release runs, then the attack starts again (while the key is held)
      case 4:this.v=s;break;
      case 5:this.x+=dt*1000/r;if(this.x>=1){this.v=0;this.st=0;}else this.v=this.v0*(1-g_(this.x,-c*5));break;
      default:this.v=0;}
    return this.v;}
  tickP(dt,a,h,d,s,r){ // PPG character: straight segments
    switch(this.st){
      case 1:this.x+=dt*1000/a;if(this.x>=1){this.x=0;this.v=1;this.st=h>0?2:3;}else this.v=this.a0+(1-this.a0)*this.x;break;
      case 2:this.x+=dt*1000/h;this.v=1;if(this.x>=1){this.x=0;this.st=3;}break;
      case 3:this.x+=dt*1000/d;if(this.x>=1){this.x=1;this.st=4;this.v=s;if(this.lp===1){this.st=1;this.x=0;this.a0=s;}else if(this.lp===2){this.st=6;this.x=0;this.v0=s;}}else this.v=1-(1-s)*this.x;break;
      case 4:this.v=s;break;
      case 5:this.x+=dt*1000/r;if(this.x>=1){this.v=0;this.st=0;}else this.v=this.v0*(1-this.x);break;
      case 6:this.x+=dt*1000/r;if(this.x>=1){this.v=0;this.st=1;this.x=0;this.a0=0;}else this.v=this.v0*(1-this.x);break;
      default:this.v=0;}
    return this.v;}
  tickA(dt,a,h,d,s,r){ // analog character: RC charge attack, exponential decay and release, each still ends exactly at its set time
    const KA=1.2,KD=5,ra=1/(1-Math.exp(-KA)),rd=1/(1-Math.exp(-KD)),ed=Math.exp(-KD);
    switch(this.st){
      case 1:this.x+=dt*1000/a;if(this.x>=1){this.x=0;this.v=1;this.st=h>0?2:3;}else this.v=this.a0+(1-this.a0)*(1-Math.exp(-KA*this.x))*ra;break;
      case 2:this.x+=dt*1000/h;this.v=1;if(this.x>=1){this.x=0;this.st=3;}break;
      case 3:this.x+=dt*1000/d;if(this.x>=1){this.x=1;this.st=4;this.v=s;if(this.lp===1){this.st=1;this.x=0;this.a0=s;}else if(this.lp===2){this.st=6;this.x=0;this.v0=s;}}else this.v=s+(1-s)*(Math.exp(-KD*this.x)-ed)*rd;break;
      case 6:this.x+=dt*1000/r;if(this.x>=1){this.v=0;this.st=1;this.x=0;this.a0=0;}else this.v=this.v0*(Math.exp(-KD*this.x)-ed)*rd;break;
      case 4:this.v=s;break;
      case 5:this.x+=dt*1000/r;if(this.x>=1){this.v=0;this.st=0;}else this.v=this.v0*(Math.exp(-KD*this.x)-ed)*rd;break;
      default:this.v=0;}
    return this.v;}
  drawTick(dt,len,lm,ls,le,pts,rel,slew){ // drawn shape; lm 0 off, 1 loop all, 2 hold at end marker, 3 loop markers
    const n=pts.length,at=u=>{const p=clamp(u,0,1)*(n-1),i=Math.min(n-2,Math.floor(p)),f=p-i;return pts[i]*(1-f)+pts[i+1]*f;};
    if(le<ls+.001){const q=ls;ls=le;le=q;}
    let y;
    if(this.st>=1&&this.st<=4){this.t+=dt*1000;let u=this.t/len;
      if(lm===1){if(u>=1){this.t%=len;u=this.t/len;}}
      else if(lm===2){if(u>=le){u=le;this.t=le*len;}}
      else if(lm===3&&le-ls>.002){if(u>=le){u=ls+((u-ls)%(le-ls));this.t=u*len;}}
      else if(u>=1){u=1;this.st=4;}
      this.u=u;y=at(u);this.y=y;}
    else if(this.st===5){
      if((lm===2||lm===3)&&this.u<1&&!this.rf){this.t+=dt*1000;this.u=this.t/len;if(this.u>=1){this.u=1;this.rf=1;this.x=0;this.v0=this.v;}y=at(this.u);}
      else{if(!this.rf){this.rf=1;this.x=0;this.v0=this.v;}this.x+=dt*1000/Math.max(1,rel);if(this.x>=1){this.st=0;this.v=0;this.rf=0;return 0;}y=this.v0*(1-this.x);}
    }else{this.v=0;this.rf=0;return 0;}
    if(this.st===1&&this.x===0&&this.t<=dt*1000+1e-9&&this.a0===0)this.v=y; // fresh voice: no slew from zero, start exactly on the shape
    const k=1-Math.exp(-dt*1000/Math.max(.05,slew));this.v+=(y-this.v)*k;
    if(this.st!==5)this.rf=0;
    return this.v;}
}
G.Env=Env;

/* LFO value: shape at phase, with S&H memory */
class Lfo{
  constructor(){this.ph=0;this.sh=0;this.sh2=0;this.sm=0;this.fade=0;this.rt=0;this.si=-1;this.sv=0;this.sa=0;this.wk=0;this.dir=1;this.amp=1;this.os=false;this.dl=0;this.el=0;this.done=false;this.cx=1;this.cy=1;this.cz=20;this.lg=.4;}
  start(ph,rnd){this.el=0;this.done=false;this.cx=1;this.cy=1;this.cz=20;this.lg=.4;this.ph=ph;this.si=-1;this.wk=0;this.dir=1;this.amp=1;this.fade=0;this.sh2=Math.random()*2-1;this.sh=Math.random()*2-1;this.sm=0;}
  tick(dt,rate,shape,smooth,fadeMs,custom){
    if(this.dl>0){this.el+=dt*1000;if(this.el<this.dl)return 0;} // Delay: nothing until the delay has passed
    if(this.os){if(this.done)return this.sm;if(this.ph+rate*dt>=1){this.ph=.999999;this.done=true;}} // Envelope mode: one cycle, then hold
    this.ph+=rate*dt;let wrapped=false;if(this.ph>=1){this.ph-=Math.floor(this.ph);wrapped=true;}
    if(wrapped){this.sh=this.sh2;this.sh2=Math.random()*2-1;this.dir=Math.random()<.5?1:-1;this.amp=.4+Math.random()*.6;}
    const p=this.ph;let v=0;
    switch(shape){
      case 0:v=Math.sin(TAU*p);break;
      case 1:v=p<.5?4*p-1:3-4*p;break;
      case 2:v=2*p-1;break;
      case 3:v=1-2*p;break;
      case 4:v=p<.5?1:-1;break;
      case 5:v=this.sh;break;
      case 6:{const t=(1-Math.cos(PI*p))*.5;v=this.sh*(1-t)+this.sh2*t;break;}
      case 7:{const q=p*custom.length,i=Math.floor(q)%custom.length,f=q-Math.floor(q);v=custom[i]*(1-f)+custom[(i+1)%custom.length]*f;break;}
      case 8:case 9:case 13:{const n=shape===8?4:8,idx=Math.floor(p*n);if(idx!==this.si){this.si=idx;this.sv=shape===13?(Math.random()<.5?1:-1):Math.random()*2-1;}v=this.sv;break;}
      case 10:{const q=p*4,idx=Math.floor(q);if(idx!==this.si){this.si=idx;this.sa=this.sv;this.sv=Math.random()*2-1;}const f=q-idx;v=this.sa*(1-f)+this.sv*f;break;}
      case 11:{this.wk+=(Math.random()*2-1)*Math.sqrt(Math.max(rate,.05)*dt)*1.6;if(this.wk>1)this.wk=2-this.wk;if(this.wk<-1)this.wk=-2-this.wk;this.wk=clamp(this.wk,-1,1);v=this.wk;break;}
      case 12:v=Math.random()*2-1;break;
      case 14:v=(this.dir>0?2*p-1:1-2*p)*this.amp;break;
      case 15:case 16:{const h=rate*dt*(shape===15?1.5:6),ns=Math.max(1,Math.ceil(h/.005)),st=h/ns;let x=this.cx,y=this.cy,z=this.cz; // chaos: Lorenz or Rossler attractor, speed from the rate
        for(let k=0;k<ns;k++){let dx,dy,dz;if(shape===15){dx=10*(y-x);dy=x*(28-z)-y;dz=x*y-8/3*z;}else{dx=-y-z;dy=x+.2*y;dz=.2+z*(x-5.7);}x+=dx*st;y+=dy*st;z+=dz*st;}
        if(!isFinite(x+y+z)){x=1;y=1;z=20;}this.cx=x;this.cy=y;this.cz=z;v=clamp(shape===15?x/20:x/11,-1,1);break;}
      case 17:{const idx=Math.floor(p*8);if(idx!==this.si){this.si=idx;this.lg=3.9*this.lg*(1-this.lg);if(!(this.lg>0&&this.lg<1))this.lg=.4;}v=this.lg*2-1;break;}
    }
    if(smooth>0){const a=1-Math.exp(-dt/(0.0005+smooth*0.2));this.sm+=(v-this.sm)*a;v=this.sm;}
    if(fadeMs>0){this.fade=Math.min(1,this.fade+dt*1000/fadeMs);v*=this.fade;}
    if(this.os)this.sm=v;
    return v;}
}
G.Lfo=Lfo;
const hs=i=>{const x=Math.sin(i*12.9898+1.7)*43758.5453;return (x-Math.floor(x))*2-1;};
G.lfoShape=function(shape,p,custom){const l=new Lfo();l.ph=p;l.sh=0.3;l.sh2=-0.5;
  switch(shape){case 0:return Math.sin(TAU*p);case 1:return p<.5?4*p-1:3-4*p;case 2:return 2*p-1;case 3:return 1-2*p;case 4:return p<.5?1:-1;
  case 8:return hs(Math.floor(p*4));case 9:return hs(Math.floor(p*8)+10);case 10:{const q=p*4,i=Math.floor(q),f=q-i;return hs(i+20)*(1-f)+hs(i+21)*f;}
  case 11:return Math.sin(TAU*p*2+.4)*.5+Math.sin(TAU*p*5+2)*.3+Math.sin(TAU*p*9+1)*.2;case 12:return hs(Math.floor(p*64)*7+3);case 13:return hs(Math.floor(p*8)+30)>0?1:-1;case 14:return (1-2*p)*.6;
  case 5:return (Math.floor(p*8)%2?0.6:-0.7)*(1-(Math.floor(p*8)%3)*.3);case 6:return Math.sin(TAU*p)*.7+Math.sin(TAU*p*3+1)*.3;
  case 7:{const q=p*custom.length,i=Math.floor(q)%custom.length,f=q-Math.floor(q);return custom[i]*(1-f)+custom[(i+1)%custom.length]*f;}}return 0;};

/* ---------- Voice ---------- */
const UCIDX=[0,1,2,3,4,5,6,7];
const FIR4=(()=>{const k=new Float64Array(31);let sm=0;for(let j=0;j<31;j++){const x=j-15,sinc=x===0?.25*2:Math.sin(Math.PI*x*.25*2*.5*2)/(Math.PI*x);
  const w=.42-.5*Math.cos(2*Math.PI*j/30)+.08*Math.cos(4*Math.PI*j/30);k[j]=(x===0?.25:Math.sin(Math.PI*x*.25)/(Math.PI*x))*w;sm+=k[j];}
  for(let j=0;j<31;j++)k[j]/=sm;return k;})();
/* sampler: the playing part of a zone (Start to End) and its loop part; a zone with its own loop points uses them while Loop start and Loop end are left at 0 and 1 */
function smpRegion(Z,c){const bl=Z.d.length,st=clamp(c.sst,0,1)*(bl-1),en=Math.max(st+16,clamp(c.sen,0,1)*(bl-1));let ls,le;
  if(Z.le>Z.ls+16&&c.sls<=0&&c.sle>=1){ls=Math.max(st,Z.ls);le=Math.min(en,Z.le);}else{ls=st+clamp(c.sls,0,1)*(en-st);le=st+clamp(c.sle,0,1)*(en-st);}
  return {st,en:Math.min(bl-1,en),ls,le,lp:!Z.nl&&le-ls>=16};} /* nl: a SoundFont or SFZ zone that is set not to loop */
function smpRead(d,p){const n=d.length;if(!n||!(p>=0))return n?d[0]:0;if(p>=n-1)return d[n-1];const i0=p|0,fq=p-i0;return d[i0]*(1-fq)+d[i0+1]*fq;} // never reads past the buffer, same as Voice.h
/* which zone plays a note: the one whose key and velocity ranges hold it, else the nearest root */
function smpZone(b,note,vel){if(!b||!b.z||b.z.length<2)return 0;const v=Math.round(vel*127);let best=0,bd=1e9;
  for(let i=0;i<b.z.length;i++){const z=b.z[i];if(note>=z.lo&&note<=z.hi&&v>=z.vlo&&v<=z.vhi)return i;const dd=Math.abs(note-z.root)*4+(v<z.vlo?z.vlo-v:v>z.vhi?v-z.vhi:0)/32;if(dd<bd){bd=dd;best=i;}}return best;}
/* AM and ring mod multipliers, with the average level kept the same as the amount goes up (measured with a saw and a sine as the modulator) */
function amK(a,m){const u=1-.5*a;return (1-a+a*(m*.5+.5))/Math.sqrt(u*u+.075*a*a);}
function rmK(a,m){const u=1-a;return (u+a*m)/Math.sqrt(u*u+.3*a*a);}
class Voice{
  constructor(E,idx){
    this.E=E;this.idx=idx;this.lfa=new Float64Array(6);this.s1=new Float64Array(8);this.s2=new Float64Array(8);this.ks=1-Math.exp(-1/(E.sr*.00035));this.active=false;this.gate=false;this.note=60;this.noteCur=60;this.stkOff=0;this.sc=1;this.pgL=1;this.pgR=1;this.vel=1;this.age=0;this.serial=0;
    this.env=[];this.elfo=[];for(let i=0;i<16;i++){this.env.push(new Env());this.elfo.push(new Lfo());}this.lfo=[new Lfo(),new Lfo(),new Lfo(),new Lfo()];
    this.sen=[0,1,2,3,4,5,6,7].map(()=>new Env());this.senV=new Float64Array(8);this.senP=new Float64Array(8);
    this.sv={};for(const s of SRCS)this.sv[s]=0;
    this.acc={};this.msm=[];
    const S6=[0,1,2,3,4,5];this.ph=S6.map(()=>new Float64Array(16));this.inc=S6.map(()=>new Float64Array(16));
    this.gl=S6.map(()=>new Float64Array(16));this.gr=S6.map(()=>new Float64Array(16));
    this.nU=[1,1,1,1,1,1];this.last=new Float64Array(8);this.mpv=new Float64Array(6);this.wst={x:new Float64Array(6*16*2),h:new Uint8Array(6*16*2)};this.fbs=new Float64Array(6);this.oh=[];this.ow=[];this.olp=[];for(let o=0;o<6;o++){this.olp.push(new Float64Array(16));this.oh.push(new Float64Array(16*32));this.ow.push(new Int32Array(16));}
    this.diveT=[0,0,0,0,0,0];this.dive=[0,0,0,0,0,0];
    this.spos=S6.map(()=>new Float64Array(16));this.sdir=S6.map(()=>new Float64Array(16).fill(1));this.sz=new Int32Array(6);this.ckp=new Float64Array(6).fill(-1);this.ckr=new Float64Array(6).fill(1);this.ckz=new Float64Array(6);this.ckb=[null,null,null,null,null,null];
    this.grains=S6.map(()=>[]);this.gacc=[0,0,0,0,0,0];
    this.subph=0;this.subph2=.31;this.subph3=.67;this.nzs=[0,0,0];this.nzp=0;this.punch=0;this.nzS=[{a:0,b:0,c:0,pw:0,pd:0,sh:0,cnt:0,gp:0,lp1:0,lp2:0,hp1:0,hp2:0,v1:0,v2:0,lg:.4,en:0,lf:1,sg:1,th:0,bf:0,bp:0,be:0},{a:0,b:0,c:0,pw:0,pd:0,sh:0,cnt:0,gp:0,lp1:0,lp2:0,hp1:0,hp2:0,v1:0,v2:0,lg:.4,en:0,lf:1,sg:1,th:0,bf:0,bp:0,be:0}];
    this.flt=[0,1,2,3,4,5,6,7].map(()=>[new VFilt(),new VFilt(),new VFilt()]);
    this.ev=0;this.evP=0;this.fo=[0,0];this.tmp=[0,0];
    this.pc=null; // resolved params for this block
    this.rnd=0;this.fade=1;
  }
  start(note,vel,retrig){
    const E=this.E;this.active=true;this.gate=true;this.note=note;this.vel=vel;this.age=0;if(retrig)this.pke=1;this.serial=++E.serial;if(retrig)this.msm.length=0;
    if(retrig){
      this.noteCur=E.glideFrom!==null&&E.pv.glide>0?E.glideFrom:note;
      if(this.env[0].st===0){this.s1.fill(0);this.s2.fill(0);}
      for(const e of this.env)e.on();for(const e of this.sen)e.on();
      for(let i=0;i<4;i++)this.lfo[i].start(E.pv['l'+(i+1)+'.ph'],0);
      for(let i=0;i<16;i++)this.elfo[i].start(E.pv['e'+(i+1)+'.lph']||0,0);
      {const kp=this.kph||(this.kph=new Float64Array(16));for(let i=0;i<16;i++)kp[i]=E.pv['e'+(i+1)+'.lph']||0;}
      {const A=this.an||(this.an={p:new Float64Array(48),c:[0,0],e:0,dr:new Float64Array(6),dt:new Float64Array(6)});for(let j=0;j<48;j++)A.p[j]=Math.random()*2-1;A.c[0]=Math.random()*2-1;A.c[1]=Math.random()*2-1;A.e=Math.random()*2-1;for(let j=0;j<6;j++){A.dt[j]=Math.random()*2-1;A.dr[j]=A.dt[j];}} // analog: fixed per-voice offsets, new on each note
      this.rnd=Math.random()*2-1;this.punch=1;if(E.pv['s.srs']){this.subph=0;this.subph2=.31;this.subph3=.67;}
      for(let o=0;o<6;o++){const k=OSK[o];const rnd=E.pv[k+'.rnd'],ph=E.pv[k+'.ph'];
        const fr=E.pv[k+'.frn']===1&&E.fph;{const b=E.smp[o],zi=smpZone(b,note,vel);this.sz[o]=zi;const Z=b&&b.z?b.z[zi]:null,p0=Z?clamp(E.pv[k+'.sst']||0,0,1)*(Z.d.length-1):0;for(let u=0;u<16;u++){this.ph[o][u]=fr?E.fph[o*16+u]:(ph+Math.random()*rnd)%1;this.spos[o][u]=p0;this.sdir[o][u]=1;}}
        if(this.hss)for(let u=0;u<16;u++){this.hss[o*16+u]=0;this.hsy1[o*16+u]=0;}
        this.diveT[o]=0;this.grains[o].length=0;(this.gnew||(this.gnew=new Uint8Array(6)))[o]=1;(this.alg||(this.alg=[]))[o]=algInit(this.alg[o],this.note,o);if(E.pv[k+'.eng']>=9){const V=this.va||(this.va=[]);if(V[o])V[o].start(this.note,o);else{V[o]=new VaState();V[o].start(this.note,o);}}
        if(E.pv[k+'.eng']===3&&(E.pv[k+'.alg']|0)===7){if(!E.spProg)for(let q=0;q<6;q++)E.setSay(q,'hello world');const P=E.spProg[o],md=E.pv[k+'.spm']|0;let seg=null; // Speech: pick what this key says
          if(P){if(md===0)seg=P.segA[0];else{const L=md===1?P.segW:P.segS;if(L.length){if(E.pv[k+'.spr']===1&&E.spIdle>2*E.sr)E.spCnt[o]=0;seg=L[E.spCnt[o]%L.length];E.spCnt[o]++;}}}
          (this.sp||(this.sp=[]))[o]=this.sp[o]||spNew();spStart(this.sp[o],P,seg,this.note,o);}
        {(this.trp||(this.trp=new Float64Array(6)))[o]=0;const ck=E.pv[k+'.ck']|0;this.ckz[o]=0;if(this.ckh)this.ckh[o]=0;if(ck>0&&E.pv[k+'.on']&&this.sc>0){if(!E.clicks)E.clicks=makeClicks(E.sr);this.ckp[o]=0;this.ckb[o]=E.clicks[ck];this.ckr[o]=clickKeyed(ck)?Math.pow(2,(this.note-60)/12):1;}else this.ckp[o]=-1;}}
    }else{for(const e of this.env){if(e.st===5)e.on();}}
    this.fade=0;this.pfresh=true;this.kf=1;this.kfd=0;}
  sg(q,x){const a=this.s1,b=this.s2,k=this.ks;a[q]+=(x-a[q])*k;b[q]+=(a[q]-b[q])*k;return b[q];} // two one-pole stages at about 0.35 ms: the envelopes run at block rate, so this rounds the corners of very short attacks (click)
  fadeKill(ms){if(!this.active)return;this.kfd=1/Math.max(1,this.E.sr*(ms||6)/1000);if(!this.kf)this.kf=1;}
  release(){this.gate=false;for(const e of this.env)e.off();for(const e of this.sen)e.off();}
  kill(){if(this.jps)this.jps.fill(0);this.active=false;this.gate=false;this.kfd=0;this.kf=1;for(const e of this.env){e.st=0;e.v=0;e.rf=0;}for(const e of this.sen){e.st=0;e.v=0;}
    for(const f of this.flt){f[0].reset();f[1].reset();f[2].reset();}this.last.fill(0);this.mpv.fill(0);this.lfa.fill(0);this.wst.h.fill(0);}
  /* one oscillator sample at phase p including FM, feedback, warp and AM/ring (used by the 2x path) */
  oscS(o,c,p,msrc,u){let q=p;const ad=u!==undefined&&u>=0; /* u: the unison voice, for the anti-aliased folds */
    if(c.mm===1)q+=c.mai*msrc*.8;else if(c.mm===4)q+=this.lfa[o];
    if(c.fb>0)q+=c.fbi*this.fbs[o]*.5;
    q-=Math.floor(q);const q0=q;
    if(wIsPh(c.w1))q=wph(c.w1,c.a1i,q);
    if(wIsPh(c.w2))q=wph(c.w2,c.a2i,q);
    let s=this.tableRead(o,q);
    if(wIsAmp(c.w1))s=ad&&wAdaa(c.w1)?wampAdaa(c.w1,c.a1i,s,this.wst,(o*16+u)*2):wamp(c.w1,c.a1i,s,q);
    if(wIsAmp(c.w2))s=ad&&wAdaa(c.w2)?wampAdaa(c.w2,c.a2i,s,this.wst,(o*16+u)*2+1):wamp(c.w2,c.a2i,s,q);
    if(c.w1===19||c.w2===19)s*=wwin(c.w1,c.a1i,q0)*wwin(c.w2,c.a2i,q0);
    if(c.mm===2)s*=amK(c.mai,msrc);else if(c.mm===3)s*=rmK(c.mai,msrc);
    return s;}
  /* block control: modulation accumulation then params, sources */
  control(n){
    const E=this.E,pv=E.pv,bn=E.bn,dt=n/E.sr,acc=this.acc;
    for(let o=0;o<6;o++)if(pv[OSK[o]+'.frn']===1){const f=E.fph||(E.fph=new Float64Array(96));for(let u=0;u<16;u++)f[o*16+u]=this.ph[o][u];} // Free phase: remember where this oscillator is, the next note carries on from here
    for(const k in acc)delete acc[k];
    const sl=E.slots;
    for(let i=0;i<sl.length;i++){const s=sl[i];if(!s.d||s.d.charCodeAt(0)===102&&s.d.charCodeAt(1)===120&&s.d.charCodeAt(2)===58)continue;if(!PR[s.d])continue;
      let v=SRCGLOBAL[s.s]&&s.s[0]==='l'&&pv[s.s+'.mode']===1?E.gl[+s.s[1]-1]:SRCGLOBAL[s.s]&&s.s[0]!=='l'?E.gsrc(s.s,this):this.sv[s.s];
      v=mshape(s,v,this.msm,i,dt);
      let va=1;if(s.v){const w=s.v;va=SRCGLOBAL[w]&&w[0]==='l'&&pv[w+'.mode']===1?E.gl[+w[1]-1]:SRCGLOBAL[w]&&w[0]!=='l'?E.gsrc(w,this):this.sv[w];if(va===undefined)va=0;} // Via: a second source scales the amount
      acc[s.d]=(acc[s.d]||0)+v*s.a*va;}
    const R=k=>{const a=acc[k];return a===undefined?pv[k]:fromN(k,bn[k]+a);};
    this.R=R;
    // glide
    const gl=pv.glide;if(gl>0){this.noteCur+=(this.note-this.noteCur)*(1-Math.exp(-dt*1000/gl));}else this.noteCur=this.note;
    // analog life: slow per-voice pitch drift (new target now and then, glides there)
    let anl=0;const AN=this.an;for(let j=0;j<6;j++){const kk=OSK[j];if(pv[kk+'.on']&&pv[kk+'.anl']>anl)anl=pv[kk+'.anl'];}const aef=AN&&anl>0?1+anl*.05*AN.e:1;
    if(AN&&anl>0){const k1=Math.min(1,dt/.7),pn=Math.min(1,dt/1.1);for(let j=0;j<6;j++){if(Math.random()<pn)AN.dt[j]=Math.random()*2-1;AN.dr[j]+=(AN.dt[j]-AN.dr[j])*k1;}}
    // envelopes
    for(let i=0;i<16;i++){const e=this.env[i],k='e'+(i+1)+'.',md=pv[k+'mode']|0;
      if(md===4&&i>0){const sy=pv[k+'lsy']|0,rate=sy>0?pv.bpm/60/SYNCDIV[sy]:R(k+'lr'),kp=this.kph||(this.kph=new Float64Array(16));kp[i]+=rate*dt;
        this.sv['y'+(i+1)]=0;this.sv['e'+(i+1)]=komplex(kp[i],pv[k+'ka']|0,pv[k+'kb']|0,pv[k+'ksa']|0,pv[k+'ksb']|0,pv[k+'kc']|0,R(k+'kbl'),R(k+'ken'));continue;} // Komplex: two step curves blended, with entropy
      if(md===5&&i>0){const sy=pv[k+'lsy']|0,rate=sy>0?pv.bpm/60/SYNCDIV[sy]:R(k+'lr'),kp=this.kph||(this.kph=new Float64Array(16));kp[i]+=rate*dt;
        const xy=pathXY(pv[k+'pth']|0,kp[i],R(k+'px'),R(k+'py'));this.sv['e'+(i+1)]=xy[0];this.sv['y'+(i+1)]=xy[1];continue;} // Path: a point travels on a shape, X here and Y as the second output
      this.sv['y'+(i+1)]=0;
      if(md>=2&&i>0){const sy=pv[k+'lsy']|0;const rate=sy>0?pv.bpm/60/SYNCDIV[sy]:R(k+'lr');const sh=md===2?pv[k+'lsh']|0:G.RSHAPE[pv[k+'rsh']|0];
        this.elfo[i].os=pv[k+'lmd']===1;this.elfo[i].dl=R(k+'ldl');this.sv['e'+(i+1)]=(this.elfo[i].tick(dt,rate,sh,R(k+'lsm'),R(k+'lfd'),E.custom[3+i+1]||E.custom[0])+1)*.5;continue;} // LFO or random in a modulator slot: 0..1, restarts with the note
      this.sv['e'+(i+1)]=(md===1&&E.draw[i]&&E.draw[i].length>1)?e.drawTick(dt,pv[k+'sync']?60000/Math.max(20,pv.bpm||120)*G.ESYNCB[pv[k+'sync']|0]:R(k+'len'),pv[k+'loop']|0,R(k+'ls'),R(k+'le'),E.draw[i],R(k+'r'),R(k+'slew')):(e.an=pv[k+'em']|0,e.lp=pv[k+'elp']|0,e.dly=R(k+'dly'),pv[k+'tb']?e.tick(dt,bsnap(R(k+'a')*aef,pv.bpm),bsnap(R(k+'h'),pv.bpm),bsnap(R(k+'d')*aef,pv.bpm),R(k+'s'),bsnap(R(k+'r')*aef,pv.bpm),R(k+'ca'),R(k+'c')):e.tick(dt,R(k+'a')*aef,R(k+'h'),R(k+'d')*aef,R(k+'s'),R(k+'r')*aef,R(k+'ca'),R(k+'c')));}
    // per-source envelopes
    const SK=['a','b','c','sub','nz','d','e','f'];
    for(let i=0;i<8;i++){const x=SK[i],e=this.sen[i];this.senP[i]=this.senV[i];
      this.senV[i]=e.tick(dt,R(x+'.ea'),0,R(x+'.ed'),R(x+'.es'),R(x+'.er'),0,-.4);}
    // lfos
    for(let i=0;i<4;i++){const k='l'+(i+1)+'.',sync=R(k+'sync');
      let rate=R(k+'rate');if(sync>0)rate=pv.bpm/60/SYNCDIV[sync];
      if(pv[k+'mode']===1){this.sv['l'+(i+1)]=E.gl[i];}
      else{const lf=this.lfo[i];lf.os=pv[k+'mode']===2;lf.dl=R(k+'dly');this.sv['l'+(i+1)]=lf.tick(dt,rate,R(k+'shape'),R(k+'sm'),R(k+'fade'),E.custom[i]);}}
    for(let i=1;i<=8;i++)this.sv['m'+i]=R('m'+i);
    this.sv.vel=this.vel;this.sv.key=clamp((this.note-36)/60,0,1);this.sv.wheel=E.wheel;this.sv.bend=E.bend;this.sv.at=E.at;this.sv.rnd=this.rnd;this.sv.out=E.outLev||0;this.sv.q1=E.qv[0];this.sv.q2=E.qv[1];this.sv.q3=E.qv[2];this.sv.q4=E.qv[3];this.sv.r1=E.rv[0];this.sv.r2=E.rv[1];this.sv.ap=E.ap||0;this.sv.av=E.av||0;this.sv.in=E.inf||0;
    this.evP=this.ev;this.ev=this.env[0].v;
    if(!this.envV){this.envV=new Float64Array(16);this.envP=new Float64Array(16);}
    for(let i=0;i<16;i++){this.envP[i]=this.envV[i];this.envV[i]=this.sv['e'+(i+1)];}
    // liveness
    let alive=false;
    const e1on=this.env[0].st!==0;
    for(let i=0;i<8;i++){const x=SK[i];
      const on=(i<3||i>4)?pv[x+'.on']:(i===3?pv['s.sub']:pv['s.nz']);if(!on)continue;
      if(pv[x+'.eo']){if(this.sen[i].st!==0)alive=true;}else if(this.env[pv[x+'.env']|0].st!==0)alive=true;}
    if(!alive){this.kill();return false;}
    // oscillator control
    this.stkT=(this.stkT||0)+dt;const bend=E.bend*pv.bendr+this.stkOff+(this.drA?this.drA*Math.sin(TAU*(this.drP+this.drR*this.stkT)):0); // stacked voices sit a little off the note and drift on their own
    const need=this.need||(this.need=new Uint8Array(6)),sil=this.sil||(this.sil=new Uint8Array(6)); // an oscillator that is off still runs, silent, when another one uses it for FM, AM or ring mod
    for(let o=0;o<6;o++)need[o]=pv[OSK[o]+'.on']?1:0;
    if(pv['s.sub']&&pv['s.sfm']>0)need[0]=1;
    for(let it=0;it<6;it++){let ch=false;for(let o=0;o<6;o++){if(!need[o])continue;const k=OSK[o],mm=pv[k+'.mm']|0,ms=pv[k+'.ms']|0;if(mm>0){const so=ms<3?ms:ms>=4&&ms<=6?ms-1:-1;if(so>=0&&!need[so]){need[so]=1;ch=true;}}}if(!ch)break;}
    for(let o=0;o<6;o++){const k=OSK[o];sil[o]=need[o]&&!pv[k+'.on']?1:0;if(!need[o]){this.nU[o]=0;continue;}
      const dv=R(k+'.dv'),dtm=R(k+'.dt');this.diveT[o]+=dt*1000;
      const diveSt=dv*Math.exp(-this.diveT[o]/dtm*3);
      const eng0=pv[k+'.eng'],eng=eng0===7?0:eng0; // 7 Wavetable PWM: the wavetable engine reading two copies of the wave
      const base=this.noteCur+R(k+'.oct')*12+R(k+'.semi')+R(k+'.fine')/100+R(k+'.pit')+bend+diveSt;
      let nU=(eng>=2&&eng!==4&&eng!==8&&eng!==9&&eng!==10)?1:pv[k+'.uv'];nU=Math.max(1,nU);this.nU[o]=nU;
      const ud=R(k+'.ud'),us=pv[k+'.us'],ub=R(k+'.ub'),usp=R(k+'.usp');
      const maxc=Math.pow(ud,1.6)*120;
      let gsum=0;const g=this.gl[o],gr=this.gr[o],gg=new Float64Array(16);
      for(let u=0;u<nU;u++){
        const x=nU>1?(u/(nU-1))*2-1:0;let cents=0,semi=0,gain=1;
        if(us===0)cents=x*maxc;
        else if(us===1){cents=Math.sign(x)*Math.pow(Math.abs(x),1.35)*maxc;const side=Math.abs(x)>.01;gain=side?.15+.85*ub:1;}
        else if(us===3){semi=[0,-12,12,0,12,-12,0,12][u&7];cents=(u%2?-1:1)*maxc*.12;}
        else if(us===4){semi=[0,7,12,0,7,12,0,7][u&7];cents=(u%2?-1:1)*maxc*.12;}
        else if(us===6){cents=x*maxc*1.15;if(u%3===2){semi=-12;gain=.2+.4*ub;}else gain=Math.abs(x)>.01?.25+.75*ub:1;} // HyperSaw: a wide even fan plus sub saws an octave down (every third voice), Blend sets the side and sub level
        else if(us===2){ // JP-8000 curves (Szabo 2010 thesis): voice 0 is the centre, the rest use the measured side offsets
          if(u>0&&nU>1){const sx=nU>2?(u-1)/(nU-2)*5:2.5,i=Math.min(4,sx|0),f=sx-i,off=JPOFF[i]+(JPOFF[i+1]-JPOFF[i])*f;
            cents=1200*Math.log2(Math.max(.5,1+jpCurve(ud)*off));gain=jpSide(ub)/jpCen(ub);}
          }
        else if(us===5){semi=[0,3,7,12,0,3,7,12][u&7];cents=(u%2?-1:1)*maxc*.12;}
        {const oa=pv[OSK[o]+'.anl'];if(oa>0&&AN)cents+=oa*(5*AN.p[o*8+(u&7)]+3*AN.dr[o]);}
        this.inc[o][u]=mtof(base+semi+cents/100)/E.sr;
        gg[u]=gain;gsum+=gain*gain;
        const xp=us===2?(u===0||nU<2?0:(nU>2?((u-1)/(nU-2))*2-1:0)):x;
        const pan=clamp(xp*usp,-1,1)*.5+.5+0; // 0..1
        const pp=clamp(R(k+'.pan')*.5+.5+(pan-.5)*0.999,0,1);
        g[u]=Math.cos(pp*PI/2);gr[u]=Math.sin(pp*PI/2);}
      const nrm=1/Math.sqrt(gsum||1);
      for(let u=0;u<nU;u++){g[u]*=gg[u]*nrm;gr[u]*=gg[u]*nrm;}
      const pc=this.pcache||(this.pcache=[{},{},{},{},{},{}]);const c=pc[o];
      c.posP=c.pos;c.w1aP=c.w1a;c.w2aP=c.w2a;c.maP=c.ma;c.fbP=c.fb;c.lvlP=c.lvl;c.cshP=c.csh;c.cpwP=c.cpw;
      c.vin=pv[k+'.vin']|0;c.pos=R(k+'.pos');{const tr=pv[k+'.tr']|0;if(tr>0){const tp=this.trp||(this.trp=new Float64Array(6)),ts=pv[k+'.trs']|0,rate=ts>0?pv.bpm/60/SYNCDIV[ts]:R(k+'.trr');tp[o]+=rate*dt; // wave travel: the position moves by itself
        const q=tp[o],u=tr>=4?wenv(pv,k,q,tr===5):tr===1?q-Math.floor(q):tr===2?Math.min(1,q):(q%2<1?q%2:2-q%2);c.pos=tr===1?(c.pos+u)%1:c.pos+u*(1-c.pos);}}c.w1=pv[k+'.w1'];c.w1a=R(k+'.w1a');c.w2=pv[k+'.w2'];c.w2a=R(k+'.w2a');c.lvl=R(k+'.lvl');
      c.wpm=eng0===7;c.ckl=pv[k+'.ckl'];c.ckk=1-Math.exp(-TAU*pv[k+'.ckt']/E.sr);c.ckhk=1-Math.exp(-TAU*(pv[k+'.ckh']||20)/E.sr);c.mm=pv[k+'.mm'];c.ms=pv[k+'.ms'];c.ma=R(k+'.ma');if(c.mm===1||c.mm===4)c.ma=fmDepth(c.ma);c.fb=R(k+'.fb');c.eng=eng;c.os=eng===0&&((c.w1>0&&c.w1a>0)||(c.w2>0&&c.w2a>0)||(c.mm>0&&c.ma>0)||c.fb>0);c.fmax=this.inc[o][0]*E.sr;if(eng===3){c.alg=pv[k+'.alg']|0;c.ash=R(k+'.ash');c.amd=R(k+'.amd');if(this.alg&&this.alg[o])algCtl(this.alg[o],c.alg,c.ash,c.amd,c.fmax,E.sr);}
      c.hsy=R(k+'.hsy');c.hsb=R(k+'.hsb');c.csh=R(k+'.csh');c.cpw=R(k+'.cpw')/100;c.cwv=Math.max(0,Math.min(63,(pv[k+'.cwv']|0)-1));
      if(c.posP===undefined||c.cshP===undefined||this.pfresh){c.posP=c.pos;c.w1aP=c.w1a;c.w2aP=c.w2a;c.maP=c.ma;c.fbP=c.fb;c.lvlP=c.lvl;c.cshP=c.csh;c.cpwP=c.cpw;}
      let fm=0;for(let u=0;u<nU;u++)fm=Math.max(fm,this.inc[o][u]*E.sr);c.fmax=fm;if(eng>=9){const V=this.va||(this.va=[]);if(!V[o]){V[o]=new VaState();V[o].start(this.note,o);}if(eng===9)V[o].ctl(pv[k+'.vat']|0,R(k+'.vaa'),R(k+'.vab'),fm/E.sr,E.sr);else{const a_=pv[k+'.chr']|0;V[o].arp=a_;V[o].arpS=pv[k+'.chs'];V[o].ctl(40+(pv[k+'.chp']|0),R(k+'.cha'),R(k+'.chb'),fm/E.sr*Math.pow(2,CH_ARP[a_][CH_ARP[a_].length-1]/12),E.sr);}}if(eng===8)c.fmax*=1+c.hsy*7;if(eng===0){const f0=Math.max(c.fmax,1e-9);const sy=(w,a,b)=>w===1||w===19?1+Math.max(a,b)*7:1;c.fmax*=sy(c.w1,c.w1a,c.w1aP)*sy(c.w2,c.w2a,c.w2aP);if(c.mm===1){const so=c.ms<3?c.ms:c.ms>=4&&c.ms<=6?c.ms-1:c.ms>=8?o:-1,fmod=so>=0?this.inc[so][0]*E.sr:f0;c.fmax*=1+2*Math.PI*.8*Math.max(c.ma,c.maP)*fmod/f0;}} /* Sync and Formant read the wave up to 8 times faster: band-limit for that speed */
      if(c.mm===4)c.fmax*=1+4*Math.max(c.ma,c.maP); // Lin FM: band-limit for the widest swing
      if(eng===4&&c.mm===1){const f0=Math.max(c.fmax,1e-9),so=c.ms<3?c.ms:c.ms>=4&&c.ms<=6?c.ms-1:c.ms>=8?o:-1,fmod=so>=0?this.inc[so][0]*E.sr:f0;c.fmax*=1+2*Math.PI*.8*Math.max(c.ma,c.maP)*fmod/f0;} // Classic FM: band-limit for the fastest read
      if(eng===5||eng===6){ // Grain and Formant Table: up to two pitch-synced grain streams (see grainTick)
        const cx=(pv[k+'.gtm']|0)===1,f0=this.inc[o][0]*E.sr,fsr=Math.pow(2,R(k+'.gfs')/12),sp=cx?R(k+'.gsp'):0,ld=cx?R(k+'.gld'):0;
        c.gns=cx?2:1;c.gip=R(k+'.gip');c.gmul1=2*(1+.03*ld);
        for(let s2=0;s2<c.gns;s2++){const fS=f0*(s2?c.gmul1:1),base_=eng===6?261.6256*fsr/Math.max(fS,1e-9):fsr,r=base_*Math.pow(2,(s2?-1:1)*sp);
          if(s2)c.grt1=r;else c.grt0=r;const fr=Math.max(fS,r*fS),mh=Math.max(1,Math.floor(E.sr*.5/fr)),m=mh<1024?Math.min(10,Math.ceil(Math.log2(1024/mh))):0;if(s2)c.gm1=m;else c.gm0=m;}}
      c.jp=eng===0&&us===2&&nU>1;if(c.jp){const fh=Math.min(.45*E.sr,mtof(base));c.jg=Math.tan(PI*fh/E.sr);}
      c.gp=R(k+'.gp');c.gs=R(k+'.gs');c.gd=R(k+'.gd');c.gj=pv[k+'.gj'];c.root=pv[k+'.sroot'];c.loop=pv[k+'.sloop']|0;c.sch=pv[k+'.sch']===undefined?1:pv[k+'.sch']|0;c.sst=pv[k+'.sst']||0;c.sen=pv[k+'.sen']===undefined?1:pv[k+'.sen'];c.sls=pv[k+'.sls']||0;c.sle=pv[k+'.sle']===undefined?1:pv[k+'.sle'];c.sxf=pv[k+'.sxf']||0;c.skt=pv[k+'.skt']===undefined?1:pv[k+'.skt'];c.pr=Math.pow(2,(base-c.root)/12);
    }
    this.fbv=R('fbal');this.fsdv=R('fsd');this.pchA=R('punch')*1.8;this.pkd=Math.exp(-1/(.012*E.sr));if(this.pke===undefined)this.pke=0;
    // filters
    const keyOct=(this.note-60)/12;
    for(let f=0;f<3;f++){const k='f'+(f+1)+'.';const es=pv[k+'es']|0,envv=es?this.sv['e'+es]:0;
      const type=pv[k+'type'];
      let fc=Math.min(20000,R(k+'cut')*Math.pow(2,keyOct*pv[k+'kt']+5*R(k+'env')*envv)*(anl>0&&AN?1+anl*.03*AN.c[f&1]:1));
      const hpf=R(k+'hpf'),hps=pv[k+'hps']|0,lpf=R(k+'lpf'),lps=pv[k+'lps']|0;
      for(let s=0;s<8;s++){this.flt[s][f].set(type,fc,R(k+'res'),R(k+'drv'),R(k+'mix'),E.sr,R(k+'sh'),pv[k+'dm'],n);this.flt[s][f].cuts(hpf,hps,lpf,lps,E.sr);this.flt[s][f].rcg=pv[k+'rc']?1+R(k+'res')*1.2:1;}}
    // sub / noise
    {const kt=pv['s.skt'],th=R('s.sth');const f0=kt?mtof(this.noteCur+pv['s.so']*12+bend+R('s.sfn')/100):R('s.sfh')*Math.pow(2,R('s.sfn')/1200);
      const nlp=R('s.nlp'),nhp=R('s.nhp'),sr_=E.sr,nf=Math.min(.45,mtof(this.noteCur+bend)/sr_);
      this.pcs={sl:R('s.sl'),nl:R('s.nl'),sf:f0/sr_,sf2:f0*Math.pow(2,th*25/1200)/sr_,sf3:f0*Math.pow(2,-th*25/1200)/sr_,th,
        spn:R('s.spn'),sph:R('s.sph'),spw:R('s.spw'),sfm:R('s.sfm'),sdr:R('s.sdr'),
        npn:R('s.npn'),nw:R('s.nw'),lpc:nlp>=19000?0:1-Math.exp(-TAU*nlp/sr_),hpc:nhp<=25?0:1-Math.exp(-TAU*nhp/sr_),
        ntn:R('s.ntn'),ng:2*Math.sin(Math.PI*nf),...nzSlow(E.clk||0,sr_),tc:.25/Math.sqrt(Math.max(1e-5,2*Math.sin(Math.PI*nf)*.04)),nd:R('s.nd'),nrp:sr_/R('s.nr')};}
    return true;
  }
  nzGen(S,nt,pcs,sr){const w=Math.random()*2-1;let x=0;
    switch(nt){
      case 0:x=w;break;
      case 1:S.a=.97*S.a+.03*w;S.b=.9*S.b+.1*S.a;x=(S.a+S.b)*3;break;
      case 2:S.c=(S.c+.02*w)/1.02;x=S.c*14;break;
      case 3:x=Math.random()<.002+.04*pcs.nd?w*2:0;break;
      case 4:x=(w-S.pw)*.7;S.pw=w;break;
      case 5:{const d=w-S.pw;x=(d-S.pd)*.5;S.pd=d;S.pw=w;break;}
      case 6:x=Math.random()<.001+.03*pcs.nd?(Math.random()<.5?-1:1)*(1+Math.random())*1.5:0;break;
      case 7:if(--S.cnt<=0){S.sh=w;S.cnt=Math.max(1,pcs.nrp);}x=S.sh;break;
      case 8:S.a=.97*S.a+.03*w;x=S.a*1.2+(Math.random()<.0008+.02*pcs.nd?w*3:0);break;
      case 10:{let g=S.lg;if(!(g>0&&g<1))g=.4;g=(3.6+.39*pcs.nd)*g*(1-g);S.lg=g;x=(g-.5)*2;break;}
      case 11:if(Math.random()<.0005+.02*pcs.nd)S.en=1;x=w*S.en*1.5;S.en*=.9;break;
      case 12:if(--S.cnt<=0){S.cnt=Math.max(1,pcs.nrp);let l=S.lf|0;if(!l)l=1;const b=((l>>0)^(l>>1))&1;l=(l>>1)|(b<<14);S.lf=l;S.sh=(l&1)?1:-1;}x=S.sh*.8;break;
      case 13:if(--S.cnt<=0){S.cnt=Math.max(1,pcs.nrp);S.sh=Math.round(w*8)/8;}x=S.sh;break;
      case 14:if(Math.random()<.0003)S.sg=S.sg>.5?.2:1;if(!S.sg)S.sg=1;x=w*S.sg*(Math.random()<.3?1:.35);break;
      case 15:if(Math.random()<.003+.05*pcs.nd)S.en=.4+Math.random()*.6;x=(w-S.pw)*S.en*1.4;S.pw=w;S.en*=.97;break;
      case 16:S.c=(S.c+.02*w)/1.02;x=S.c*9+(Math.random()<.001+.02*pcs.nd?(Math.random()<.5?-1:1)*(1+Math.random()):0);break;
      case 18:{S.a=.97*S.a+.03*w;S.b=.9*S.b+.1*S.a;S.c=(S.c+.02*w)/1.02;const r1=Math.random(),r2=Math.random();if(r1<.00002+.0002*pcs.nd)S.th=1; // Storm: gusty wind, rain ticks, now and then a long thunder rumble
        const rt=r2<.004+.04*pcs.nd?(w-S.pw)*1.2:0;x=((S.a+S.b)*3*(.25+.9*pcs.g1)+S.c*10*S.th+rt)*.5;S.th*=.99996;S.pw=w;break;}
      case 19:{const d=w-S.pw;S.pw=w;S.a=.97*S.a+.03*w;x=d*.35*(.25+pcs.g1)+S.a*1.5*pcs.g1;break;} // Snowstorm: fine hiss in slow gusts
      case 20:{const r1=Math.random();if(r1<.003+.03*pcs.nd){S.bf=(300+1500*((r1*1e6)%1))/sr;S.be=1;}S.bp+=S.bf;if(S.bp>1)S.bp-=1;S.bf*=1.00015;S.be*=.9985;S.a=.97*S.a+.03*w;S.b=.9*S.b+.1*S.a; // Stream: rising bubbles over a soft bed
        x=Math.sin(TAU*S.bp)*S.be*S.be*.5+(S.a+S.b)*1.2*(.6+.4*pcs.rp);break;}
      case 21:S.a=.97*S.a+.03*w;S.b=.9*S.b+.1*S.a;S.c=(S.c+.02*w)/1.02;x=(((S.a+S.b)*2.1+S.c*6)*(.08+.92*pcs.sw)+w*.12*pcs.sw*pcs.sw)*.6;break; // Ocean: slow swells, brighter at the crest
      case 22:{const d=w-S.pw;S.pw=w;S.a=.97*S.a+.03*w;S.b=.9*S.b+.1*S.a;x=d*.25+(S.a+S.b)*1.2;break;} // Tape Hiss
      case 23:{const d=w-S.pw;S.pw=w;S.a=.97*S.a+.03*w;S.b=.9*S.b+.1*S.a;S.gp+=TAU*59.94/sr;if(S.gp>TAU)S.gp-=TAU; // VHS: hiss, a little hum and the head switch buzz once per frame
        x=(d*.25+(S.a+S.b)*1.2)*.8+.06*Math.sin(S.gp)+.03*Math.sin(3*S.gp);S.cnt=(S.cnt+1)%Math.max(1,Math.round(sr/29.97));if(S.cnt<sr*.00012)x+=w*.9;break;}
      case 17:S.gp+=TAU*50/sr;if(S.gp>TAU)S.gp-=TAU;x=(Math.sin(S.gp)+.5*Math.sin(2*S.gp)+.3*Math.sin(3*S.gp)+.15*Math.sin(5*S.gp))*.55+.08*w;break;
      default:S.a=.97*S.a+.03*w;S.b=.9*S.b+.1*S.a;S.gp+=TAU*.31/sr;if(S.gp>TAU)S.gp-=TAU;x=(S.a+S.b)*3*(.45+.55*Math.sin(S.gp)*Math.sin(S.gp*.37+1));}
    if(pcs.lpc>0){S.lp1+=pcs.lpc*(x-S.lp1);S.lp2+=pcs.lpc*(S.lp1-S.lp2);x=S.lp2;}
    if(pcs.hpc>0){S.hp1+=pcs.hpc*(x-S.hp1);S.hp2+=pcs.hpc*(x-S.hp1-S.hp2);x=x-S.hp1-S.hp2;}
    if(pcs.ntn>0.001){const g=pcs.ng,q=.04;S.v1+=g*S.v2;const hi=x-S.v1-q*S.v2;S.v2+=g*hi;if(!isFinite(S.v2)){S.v1=0;S.v2=0;}x=x*(1-pcs.ntn)+S.v2*pcs.tc*pcs.ntn;}
    return x;}
  tableRead(o,p){const c=this.pcache[o];if(c.wpm){let p2=p+c.cpw;p2-=Math.floor(p2);return (this.tableRead1(o,p)-this.tableRead1(o,p2))*.6;}return this.tableRead1(o,p);} // Wavetable PWM: the wave minus a copy moved by Pulse width (a saw turns into a pulse)
  tableRead1(o,p){const c=this.pcache[o],T=this.E.tab[o];if(!T)return 0;
    const lv=T.lv;if(!lv)return 0;
    const vn=c.vin|0;const maxH=Math.max(1,Math.floor(this.E.sr*.5/c.fmax));let m=0;if(maxH<1024&&vn!==4&&vn!==6)m=Math.min(10,Math.ceil(Math.log2(1024/maxH))); // PPG and Raw read the full table: it aliases like the old machines
    const fr=lv[m],fi=(c.pi!==undefined?c.pi:c.pos)*(T.nf-1),f0=Math.min(T.nf-1,fi|0),f1=Math.min(T.nf-1,f0+1),ff=fi-f0;
    const idx=p*2048;let i0=idx|0,fq=idx-i0;
    if(vn===3){i0=(i0>>4)<<4;fq=0;} // Lo-fi: a coarse 128 point wave, no smoothing between points
    else if(vn===7){i0=(i0>>5)<<5;fq=0;}else if(vn===4||vn===5)fq=0; // Lo-fi 64; PPG and 12-bit: no smoothing between samples
    const A=fr[f0],B=fr[f1];
    const a=A[i0]+(A[i0+1]-A[i0])*fq,b=B[i0]+(B[i0+1]-B[i0])*fq;let y=(vn&&vn!==5&&vn!==6)?a:a+(b-a)*ff; // Vintage modes step from frame to frame like the old wavetable synths (12-bit and Raw keep the smooth morph)
    if(vn===1||vn===3||vn===4||vn===7)y=Math.round(y*127)/127;else if(vn===5)y=Math.round(y*2047)/2047;return y;}
  render(n){this.pfresh=false;if(this.kfd&&this.kf<=0){this.kill();return;}
    const E=this.E,pv=E.pv,sr=E.sr,pcs=this.pcs,R=this.R;
    const velg=(1-pv.vel)+pv.vel*this.vel;
    const rt=[pv['a.rt'],pv['b.rt'],pv['c.rt'],pv['s.srt'],pv['s.rt'],pv['d.rt'],pv['e.rt'],pv['f.rt']];
    const eo=[pv['a.eo'],pv['b.eo'],pv['c.eo'],pv['sub.eo'],pv['nz.eo'],pv['d.eo'],pv['e.eo'],pv['f.eo']];
    const serial=pv.frt===0,out=this.tmp,o2=[0,0],f3on=pv['f3.type']!==0;
    const st_=pv.fsat|0,SA=this.sat||(this.sat=new Float64Array(64)),bal=this.fbv||0,bg1=Math.cos((bal+1)*PI/4),bg2=Math.sin((bal+1)*PI/4),bs=bal<0?-bal:0; // saturation stage after filter 1; balance
    const sd=this.fsdv===undefined?.5:this.fsdv,sg_=1+sd*15,sf=x=>st_===1?.5*x+.5*Math.tanh(x):st_===2?Math.tanh(x):st_===3?x/(1+Math.abs(x)):st_===4?Math.max(-1,Math.min(1,x)):st_===5?(Math.abs(x)<1.5?x-x*x*x*4/27:(x>0?1:-1)):Math.sin(x),
      scomp=st_===6?Math.pow(sg_,-.9):st_>=1&&st_<=5?.25/sf(.25*sg_):1,sq=Math.pow(2,15-14*sd),sN=1+Math.round(sd*31),sa=1-Math.exp(-TAU*Math.min(.45*sr,20000*Math.pow(2,-sd*9.3))/sr),sh_=1-Math.exp(-TAU*20*Math.pow(2,sd*9.3)/sr),sdc=1-Math.exp(-TAU*5/sr);
    const sat=(x,b)=>{switch(st_){case 0:return x;case 7:SA[b]+=sdc*(Math.abs(x)-SA[b]);return x*(1-sd)+(Math.abs(x)-SA[b])*sd;
      case 8:return Math.round(x*sq)/sq;case 9:if(++SA[b+1]>=sN){SA[b+1]=0;SA[b]=x;}return SA[b];case 10:SA[b]+=sa*(x-SA[b]);return SA[b];case 11:SA[b]+=sh_*(x-SA[b]);return x-SA[b];
      default:return sf(x*sg_)*scomp;}};
    const e1a=this.evP,e1b=this.ev,sA=this.senP,sB=this.senV;
    const sl=this.fo;
    const eIdx=[pv['a.env'],pv['b.env'],pv['c.env'],pv['sub.env'],pv['nz.env'],pv['d.env'],pv['e.env'],pv['f.env']].map(x=>x|0),evS=[0,0,0,0,0,0,0,0],envP=this.envP,envV=this.envV;
    for(let i=0;i<n;i++){
      const t=i/n;
      const evi=(e1a+(e1b-e1a)*t)*velg;
      for(let q=0;q<8;q++){const ix=eIdx[q];evS[q]=(envP[ix]+(envV[ix]-envP[ix])*t)*velg;}
      const outL=[0,0,0,0,0,0,0,0],outR=[0,0,0,0,0,0,0,0];
      // oscillators
      for(let o=0;o<6;o++){
        const nU=this.nU[o];if(nU===0)continue;const sl_=SLOT[o];const c=this.pcache[o];
        c.pi=c.posP+(c.pos-c.posP)*t;c.a1i=c.w1aP+(c.w1a-c.w1aP)*t;c.a2i=c.w2aP+(c.w2a-c.w2aP)*t;c.mai=c.maP+(c.ma-c.maP)*t;c.fbi=c.fbP+(c.fb-c.fbP)*t;c.lvi=c.lvlP+(c.lvl-c.lvlP)*t;
        let sumL=0,sumR=0;const ph=this.ph[o],inc=this.inc[o],gL=this.gl[o],gR=this.gr[o];
        const msrc=c.mm>0?(c.ms===10?(E.inM?E.inM[i]:0):c.ms>=8?(c.ms===8?1-4*Math.abs(ph[0]-.5):1-2*Math.abs(ph[0]-.5)):this.last[MSL[c.ms]]):0, // 8 Triangle, 9 Pos Triangle: a triangle at this oscillator's own pitch
          mprev=this.mpv[o];this.mpv[o]=msrc; /* the modulator moves smoothly across the 4 sub-samples */
        if(c.mm===4){let la=this.lfa[o]+c.mai*msrc*inc[0]*4;la-=Math.floor(la);this.lfa[o]=la;} // Lin FM: the modulator moves the frequency (its integral moves the phase)
        if(c.eng===0&&c.os){
          // warp, FM, AM, ring or feedback make harmonics above Nyquist: render at 4x and decimate with a 31-tap windowed-sinc low-pass
          const H=this.oh[o],W=this.ow[o],LP=this.olp[o],sy=c.w1===1||c.w2===1;
          for(let u=0;u<nU;u++){
            let p=ph[u]+inc[u];if(p>=1)p-=1;ph[u]=p;
            const b=u*32;let w=W[u],lp=LP[u];
            for(let k=3;k>=0;k--){let pk=p-inc[u]*k*.25;if(pk<0)pk+=1;const mk=mprev+(msrc-mprev)*(1-k*.25);let s=this.oscS(o,c,pk,mk,u);
              if(sy&&pk<lp&&inc[u]>0){const t=pk/(inc[u]*.25);if(t<1){const J=this.oscS(o,c,0,mk)-this.oscS(o,c,.999999999,mk);s-=J*(1-t)*(1-t)*.5;H[b+((w-1)&31)]+=J*t*t*.5;}} // Sync: the wave restarts when the main cycle does; smooth that jump over two samples (polyBLEP) so it does not alias
              H[b+w]=s;w=(w+1)&31;lp=pk;}
            LP[u]=lp;W[u]=w;let sm=0;for(let j=0;j<31;j++)sm+=FIR4[j]*H[b+((w-2-j)&31)]; // one sub-sample behind, so the correction of the previous sub-sample is always in time
            sumL+=sm*gL[u];sumR+=sm*gR[u];}
          this.fbs[o]=(sumL+sumR)*.5;
        }else if(c.eng===0){
          for(let u=0;u<nU;u++){
            let p=ph[u]+inc[u];if(p>=1)p-=1;ph[u]=p;
            let q=p;
            if(c.mm===1)q+=c.mai*msrc*.8;else if(c.mm===4)q+=this.lfa[o];
            if(c.fb>0)q+=c.fbi*this.fbs[o]*.5;
            q-=Math.floor(q);const q0=q;
            if(wIsPh(c.w1))q=wph(c.w1,c.a1i,q);
            if(wIsPh(c.w2))q=wph(c.w2,c.a2i,q);
            let s=this.tableRead(o,q);
            if(wIsAmp(c.w1))s=wamp(c.w1,c.a1i,s,q);
            if(wIsAmp(c.w2))s=wamp(c.w2,c.a2i,s,q);
            if(c.w1===19||c.w2===19)s*=wwin(c.w1,c.a1i,q0)*wwin(c.w2,c.a2i,q0);
            if(c.mm===2)s*=amK(c.mai,msrc);else if(c.mm===3)s*=rmK(c.mai,msrc);
            sumL+=s*gL[u];sumR+=s*gR[u];}
          this.fbs[o]=(sumL+sumR)*.5;
        }else if(c.eng===8){ // HyperSaw: band-limited saws spread like HyperSaw unison, each with its own sync oscillator (Sync) and a saw one octave down (Sub)
          const CL=E.classicTabs(),mh=Math.max(1,Math.floor(sr*.5/c.fmax)),m=mh<1024?Math.min(10,Math.ceil(Math.log2(1024/mh))):0,r=1+c.hsy*7,sub=c.hsb,gN=1/(1+.5*sub),SS=this.hss||(this.hss=new Float64Array(96)),Y1=this.hsy1||(this.hsy1=new Float64Array(96));
          for(let u=0;u<nU;u++){
            let p=ph[u]+inc[u];const wr=p>=1;if(wr)p-=1;ph[u]=p;let q=p;
            if(c.mm===1)q+=c.mai*msrc*.8;else if(c.mm===4)q+=this.lfa[o];
            if(c.fb>0)q+=c.fbi*this.fbs[o]*.5;
            q-=Math.floor(q);const b=o*16+u;let s=frameRd(CL.saw,m,31,(q*r)%1);
            if(r>1.0001&&wr&&inc[u]>0){const f=p/inc[u];if(f<1){const J=frameRd(CL.saw,m,31,0)-frameRd(CL.saw,m,31,(r*(1-1e-9))%1);s-=J*(1-f)*(1-f)*.5;Y1[b]+=J*f*f*.5;}} // the sync reset, smoothed over two samples (polyBLEP) so it does not alias
            SS[b]+=inc[u]*.5;if(SS[b]>=1)SS[b]-=1;if(sub>0)s+=sub*frameRd(CL.saw,m,31,SS[b]);s*=gN;
            if(c.mm===2)s*=amK(c.mai,msrc);else if(c.mm===3)s*=rmK(c.mai,msrc);
            const out=Y1[b];Y1[b]=s;sumL+=out*gL[u];sumR+=out*gR[u];}
          this.fbs[o]=(sumL+sumR)*.5;
        }else if(c.eng>=9){ // VA Algo and Retro Chip: 40 virtual analog algorithms, see dsp_va.js
          const V=this.va[o];V.run(ph,inc,nU,gL,gR,t,(c.mm===1?c.mai*msrc*.8:c.mm===4?this.lfa[o]:0)+(c.fb>0?c.fbi*this.fbs[o]*.5:0),sr);const k_=c.mm===2?amK(c.mai,msrc):c.mm===3?rmK(c.mai,msrc):1;
          sumL+=V.L*k_;sumR+=V.R0*k_;this.fbs[o]=(sumL+sumR)*.5;
        }else if(c.eng===4){ // Classic: spectral wave to saw to pulse, all read from band-limited tables
          const CL=E.classicTabs(),mh=Math.max(1,Math.floor(sr*.5/c.fmax)),m=mh<1024?Math.min(10,Math.ceil(Math.log2(1024/mh))):0,sh=c.cshP+(c.csh-c.cshP)*t,pw=c.cpwP+(c.cpw-c.cpwP)*t,wv=c.cwv,TS=wv<32?CL.s1:CL.s2;
          for(let u=0;u<nU;u++){
            let p=ph[u]+inc[u];if(p>=1)p-=1;ph[u]=p;let q=p;
            if(c.mm===1)q+=c.mai*msrc*.8;else if(c.mm===4)q+=this.lfa[o];
            if(c.fb>0)q+=c.fbi*this.fbs[o]*.5;
            q-=Math.floor(q);
            const sw=frameRd(CL.saw,m,31,q);let s;
            if(sh<=.5){const spv=frameRd(TS,m,wv&31,q),x=sh*2;s=spv+(sw-spv)*x*x*x;} // the wave holds most of the left half, then turns into the saw
            else{let q2=q+pw;q2-=Math.floor(q2);const pl=(sw-frameRd(CL.saw,m,31,q2))*.5;s=sw+(pl-sw)*(sh-.5)*2;}
            if(c.mm===2)s*=amK(c.mai,msrc);else if(c.mm===3)s*=rmK(c.mai,msrc);
            sumL+=s*gL[u];sumR+=s*gR[u];}
          this.fbs[o]=(sumL+sumR)*.5;
        }else if(c.eng===5||c.eng===6){ // Grain and Formant Table
          const T=E.tab[o];if(T&&T.lv){const G=this.gst||(this.gst=[]);if(!G[o])G[o]=new Float64Array(8).fill(2);const g=G[o];
            if(this.gnew&&this.gnew[o]){this.gnew[o]=0;g[0]=ph[0];g[1]=ph[0];g[2]=2;g[3]=0;g[4]=0;g[5]=0;g[6]=2;g[7]=0;}
            let fi=c.pi*(T.nf-1),fa=Math.min(T.nf-1,fi|0),ff=fi-fa;if(c.gip>0)ff=c.gip>=1?0:Math.min(1,Math.max(0,(ff-c.gip*.5)/(1-c.gip)));const fb_=Math.min(T.nf-1,fa+1);
            const fo=c.mm===1?c.mai*msrc*.8:c.mm===4?this.lfa[o]:0;let s=0;for(let s2=0;s2<c.gns;s2++){const b=s2*4,iS=inc[0]*(s2?c.gmul1:1),r=s2?c.grt1:c.grt0,m=s2?c.gm1:c.gm0,A=T.lv[m][fa],B=T.lv[m][fb_];
              let mp=g[b]+iS;if(mp>=1){mp-=1;g[b+3]=1-g[b+3];g[b+1+g[b+3]]=mp;}g[b]=mp;let y=0;
              for(let j=0;j<2;j++){const a=g[b+1+j];if(a<2){const w=Math.sin(PI*a*.5),pq=a*r+fo,pp=pq-Math.floor(pq),ix=pp*2048,i0=ix|0,fq=ix-i0,va=A[i0]+(A[i0+1]-A[i0])*fq,vb=B[i0]+(B[i0+1]-B[i0])*fq;y+=w*w*(va+(vb-va)*ff);g[b+1+j]=a+iS;}}
              s+=y*(c.gns>1?(s2?.45:.75):1);}
            if(c.mm===2)s*=amK(c.mai,msrc);else if(c.mm===3)s*=rmK(c.mai,msrc);
            sumL+=s*gL[0];sumR+=s*gR[0];this.fbs[o]=s;}
        }else if(c.eng===1){
          const buf=E.smp[o],Z=buf&&buf.z?buf.z[this.sz[o]|0]:null;
          if(Z){const d=Z.d,sdv=c.sch&&Z.sd&&Z.sd.length===Z.d.length?Z.sd:null,bl=d.length,L=smpRegion(Z,c),zg=Z.g===undefined?1:Z.g,rate=Z.sr/sr*Math.pow(2,-(Z.tune||0)/1200),root=Z.root+c.root-60,dir=this.sdir[o];
            for(let u=0;u<nU;u++){const step=(c.skt?inc[u]*sr/mtof(root):1)*rate;let pos=this.spos[o][u],s=0;const fo=c.mm===1?c.mai*msrc*.8*step/Math.max(inc[u],1e-9):0,rd=x=>smpRead(d,fo?clamp(x+fo,0,bl-1):x),rs=x=>sdv?smpRead(sdv,fo?clamp(x+fo,0,bl-1):x):0;let ss=0; // rs: the side (left minus right) of a stereo sample; FM: the read point moves by up to 0.8 cycles, as on a wavetable
              if(c.loop===2&&L.lp){pos+=step*dir[u];if(pos>=L.le){pos=L.le-(pos-L.le);dir[u]=-1;}if(pos<L.ls&&dir[u]<0){pos=L.ls+(L.ls-pos);dir[u]=1;}pos=clamp(pos,0,bl-1);s=rd(pos);ss=rs(pos);}
              else if(c.loop===1&&L.lp){pos+=step;if(pos>=L.le)pos=L.ls+((pos-L.ls)%(L.le-L.ls));s=rd(pos);ss=rs(pos);const xl=c.sxf*.5*(L.le-L.ls);if(xl>1&&pos>L.le-xl){const w=(pos-(L.le-xl))/xl;s=s*(1-w)+rd(pos-(L.le-L.ls))*w;ss=ss*(1-w)+rs(pos-(L.le-L.ls))*w;}}
              else{pos+=step;if(pos<L.en){s=rd(pos);ss=rs(pos);}else pos=L.en;}
              if(c.mm===2){const k_=amK(c.mai,msrc);s*=k_;ss*=k_;}else if(c.mm===3){const k_=rmK(c.mai,msrc);s*=k_;ss*=k_;} // AM and ring mod, as on a wavetable
              this.spos[o][u]=pos;s*=zg;ss*=zg;sumL+=(s+ss)*gL[u];sumR+=(s-ss)*gR[u];}}
        }else if(c.eng===3){
          if(c.alg===7){if(this.sp&&this.sp[o]&&E.spProg){const s=spTick(this.sp[o],E.spProg[o],c.ash,c.amd,inc[0],sr,this.gate);sumL+=s*gL[0];sumR+=s*gR[0];this.fbs[o]=s;}}
          else if(this.alg&&this.alg[o]){const s=algTick(this.alg[o],c.alg,c.ash,c.amd,inc[0],sr);sumL+=s*gL[0];sumR+=s*gR[0];this.fbs[o]=s;}
        }else{
          const buf0=E.smp[o],buf=buf0&&buf0.z?buf0.z[0]:null;
          if(buf){const bl=buf.d.length,G_=this.grains[o];
            const gsd=c.sch&&buf.sd&&buf.sd.length===buf.d.length?buf.sd:null; // stereo grains: left = mid + side, right = mid - side
            this.gacc[o]+=c.gd/sr;
            while(this.gacc[o]>=1&&G_.length<24){this.gacc[o]-=1;
              G_.push({pos:clamp(c.gp+(Math.random()*2-1)*c.gj*.5,0,1)*(bl-1),age:0,len:c.gs*.001*sr,pan:Math.random()*2-1,rate:c.pr*buf.sr/sr});}
            if(this.gacc[o]>=1)this.gacc[o]=0;
            for(let g=G_.length-1;g>=0;g--){const gr=G_[g];if(gr.age>=gr.len){G_.splice(g,1);continue;}
              const w=.5-.5*Math.cos(TAU*gr.age/gr.len);gr.pos+=gr.rate;if(gr.pos>=bl-1)gr.pos-=bl-1;
              const i0=gr.pos|0,fq=gr.pos-i0,s=(buf.d[i0]*(1-fq)+buf.d[i0+1]*fq)*w*.5,ss=gsd?(gsd[i0]*(1-fq)+gsd[i0+1]*fq)*w*.5:0;gr.age++;
              const pp=gr.pan*.5+.5;sumL+=(s+ss)*Math.cos(pp*PI/2)*1.4;sumR+=(s-ss)*Math.sin(pp*PI/2)*1.4;}}
        }
        if((c.eng===3||c.eng===2)&&c.mm>1&&c.mm<4){const k_=c.mm===2?amK(c.mai,msrc):rmK(c.mai,msrc);sumL*=k_;sumR*=k_;} // Algorithm and Granular: AM and ring mod
        if(c.jp){const S=this.jps||(this.jps=new Float64Array(24)),b=o*4,g=c.jg,dn=1/(1+SQ2*g+g*g);
          let hp=(sumL-(SQ2+g)*S[b]-S[b+1])*dn,bp=g*hp+S[b];S[b]=g*hp+bp;S[b+1]+=2*g*bp;sumL=hp; // 2-pole high-pass at the note (JP-8000 style)
          hp=(sumR-(SQ2+g)*S[b+2]-S[b+3])*dn;bp=g*hp+S[b+2];S[b+2]=g*hp+bp;S[b+3]+=2*g*bp;sumR=hp;}
        let ckv=0;if(this.ckp[o]>=0){const d=this.ckb[o],p=this.ckp[o],i0=p|0;if(i0<d.length-1){const fq=p-i0;this.ckz[o]+=c.ckk*((d[i0]*(1-fq)+d[i0+1]*fq)*c.ckl*this.sc-this.ckz[o]);this.ckp[o]=p+this.ckr[o];}else{this.ckz[o]*=1-c.ckk;if(Math.abs(this.ckz[o])<1e-6)this.ckp[o]=-1;}const ckh=this.ckh||(this.ckh=new Float64Array(6));ckh[o]+=c.ckhk*(this.ckz[o]-ckh[o]);ckv=this.ckz[o]-ckh[o];}
        const lv=c.lvi*.5;let amp=lv;
        const own=sA[sl_]+(sB[sl_]-sA[sl_])*t;
        amp*=this.sg(sl_,eo[sl_]?own:own*evS[sl_]);
        if(eo[sl_])amp*=velg;
        if(this.sil[o]){outL[sl_]=0;outR[sl_]=0;}else{outL[sl_]=sumL*amp+ckv*lv;outR[sl_]=sumR*amp+ckv*lv;} // the attack click starts with the note: level only, not shaped by the amp envelope's attack
        this.last[sl_]=(sumL+sumR)*.5;
      }
      // sub
      if(pv['s.sub']){const dt1=pcs.sf;this.subph+=dt1;if(this.subph>=1)this.subph-=1;
        const w=pv['s.sw'],th=pcs.th,fmv=pcs.sfm*this.last[0]*.3,pwv=w===2?.5:pcs.spw;
        let s1=subWave(w,(this.subph+pcs.sph+fmv+4)%1,dt1,pwv),sL=s1,sR=s1;
        if(th>0.001){this.subph2+=pcs.sf2;if(this.subph2>=1)this.subph2-=1;this.subph3+=pcs.sf3;if(this.subph3>=1)this.subph3-=1;
          const g=th*.7,nm=1/(1+g);sL=(s1+g*subWave(w,(this.subph2+pcs.sph+fmv+4)%1,pcs.sf2,pwv))*nm;sR=(s1+g*subWave(w,(this.subph3+pcs.sph+fmv+4)%1,pcs.sf3,pwv))*nm;}
        if(pcs.sdr>0.001){const k=1+pcs.sdr*6,nk=1/Math.tanh(k);sL=Math.tanh(sL*k)*nk;sR=Math.tanh(sR*k)*nk;}
        const own=sA[3]+(sB[3]-sA[3])*t;let amp=pcs.sl*this.sc*.7*(eo[3]?own*velg:this.sg(3,own*evS[3]));
        const pn=pcs.spn,gl=pn>0?1-pn:1,gr=pn<0?1+pn:1;
        outL[3]=sL*amp*gl;outR[3]=sR*amp*gr;this.last[3]=(sL+sR)*.5;}
      if(pv['s.nz']){const nt=pv['s.nt'];let xl=this.nzGen(this.nzS[0],nt,pcs,sr),xr=xl;
        if(pcs.nw>0.001){const x2=this.nzGen(this.nzS[1],nt,pcs,sr);xr=xl*(1-pcs.nw)+x2*pcs.nw;}
        if(this.punch>0){const pk=Math.sin(TAU*this.punch*40)*pv['s.pk']*this.punch*1.5;xl+=pk;xr+=pk;this.punch=Math.max(0,this.punch-1/(sr*.012));}
        const own=sA[4]+(sB[4]-sA[4])*t;let amp=pcs.nl*.5*(eo[4]?own*velg:this.sg(4,own*evS[4]));
        const pn=pcs.npn,gl=pn>0?1-pn:1,gr=pn<0?1+pn:1;
        outL[4]=xl*amp*gl;outR[4]=xr*amp*gr;this.last[4]=(xl+xr)*.5;}
      // filters and routing
      let tl=0,tr=0,kg=1;if(this.kfd){this.kf=Math.max(0,this.kf-this.kfd);kg=this.kf*this.kf;}
      if(this.pchA>0)kg*=1+this.pchA*this.pke;this.pke*=this.pkd; // Punch: a short level jump at the note start
      for(let s=0;s<8;s++){
        let l=outL[s],r=outR[s];
        if(l===0&&r===0&&s>=3)continue;
        const rr=rt[s];
        if(rr!==0&&this.flt[s][0]&&(l!==0||r!==0||true)){
          const f1=this.flt[s][0],f2=this.flt[s][1];
          const r12=rr<4?rr:rr-4; // route: 1 F1, 2 F2, 3 F1+F2, 4 F3, 5 F1+F3, 6 F2+F3, 7 F1+F2+F3
          if(r12===1){f1.proc(l,r,out);l=sat(out[0],s*8);r=sat(out[1],s*8+4);}
          else if(r12===2){f2.proc(l,r,out);l=out[0];r=out[1];}
          else if(r12===3&&serial){f1.proc(l,r,out);const a=sat(out[0],s*8),b=sat(out[1],s*8+4);f2.proc(a,b,o2);l=o2[0]+(a-o2[0])*bs;r=o2[1]+(b-o2[1])*bs;}
          else if(r12===3){f1.proc(l,r,out);const a=sat(out[0],s*8),b=sat(out[1],s*8+4);f2.proc(l,r,out);l=a*bg1+out[0]*bg2;r=b*bg1+out[1]*bg2;}
          if(rr>=4){this.flt[s][2].proc(l,r,out);l=out[0];r=out[1];} // filter 3 last
        }
        const T=E.tk[TKOF[s]];T.l[i]+=l*kg*this.pgL;T.r[i]+=r*kg*this.pgR;
      }
    }
  }
}
function wph(id,a,p){
  switch(id){
    case 1:{const r=1+a*7;return (p*r)%1;}
    case 2:return Math.pow(p,1+a*3);
    case 3:return 1-Math.pow(1-p,1+a*3);
    case 4:return p<.5?.5*Math.pow(2*p,1+a*3):1-.5*Math.pow(2*(1-p),1+a*3);
    case 5:{const w=.5-a*.45;return p<w?p*.5/w:.5+(p-w)*.5/(1-w);}
    case 6:return p*(1-a)+(p<.5?2*p:2-2*p)*a;
    case 7:return p+a*.25*Math.sin(TAU*p)/PI*2;
    case 8:{const st=Math.max(2,Math.round(66-a*64));return p+(Math.floor(p*st)/st-p)*Math.min(1,a*3);}
    case 17:{const d=p-.5;return p*(1-a)+(4*d*d*d+.5)*a;}
    case 18:return p*(1-a)+(.5-.5*Math.cos(PI*p))*a;
    case 19:{const r=1+a*7;return (p*r)%1;}
  }return p;}
/* Formant (19): reads the wave faster inside each cycle like Sync, but fades each cycle in and out with a smooth window, so the formants move and the pitch stays */
function wwin(id,a,p0){return id===19?(1-a)+a*(.5-.5*Math.cos(TAU*p0))*1.6:1;}
/* which warps move the read phase and which change the level of the wave (13 to 16 are level warps, 17 and 18 phase warps) */
function wIsPh(id){return (id>=1&&id<=8)||id===17||id===18||id===19;}
/* wave envelope (Travel Env Once / Env Loop): six points spread over one trip q (0..1); the loop adds a 6th segment from point 6 back to point 1 */
function wenv(pv,k,q,loop){let x;if(loop){x=(q-Math.floor(q))*6;}else{x=Math.min(1,q)*5;if(x>=5)return pv[k+'.we6'];}const i=Math.floor(x),f=x-i;const a=pv[k+'.we'+(i+1)],b=pv[k+'.we'+((i+1)%6+1)];return a+(b-a)*f;}
/* Path modulator: where the point is (x, y in 0..1) at phase q */
const PXY=[0,0];
function pathXY(sh,q,px,py){const f=q-Math.floor(q);let x=.5,y=.5;
  switch(sh){case 0:x=.5+.5*Math.cos(TAU*f);y=.5+.5*Math.sin(TAU*f);break;
    case 1:x=.5+.5*Math.sin(TAU*f);y=.5+.5*Math.sin(2*TAU*f);break;
    case 2:x=.5+.5*Math.sin(3*TAU*f);y=.5+.5*Math.sin(2*TAU*f+PI/4);break;
    case 3:case 4:{const C=sh===3?[[0,0],[1,0],[1,1],[0,1]]:[[.5,1],[1,0],[0,0]],n=C.length,t=f*n,i=Math.floor(t),u=t-i,a=C[i],b=C[(i+1)%n];x=a[0]+(b[0]-a[0])*u;y=a[1]+(b[1]-a[1])*u;break;}
    case 5:{const t=f*10,i=Math.floor(t),u=t-i,V=j=>{const an=-PI/2+(j%10)*PI/5,r=j%2?.38:1;return [.5+.5*r*Math.cos(an),.5-.5*r*Math.sin(an)];},a=V(i),b=V(i+1);x=a[0]+(b[0]-a[0])*u;y=a[1]+(b[1]-a[1])*u;break;}
    case 6:{const v=q/4-Math.floor(q/4),r=.5*(1-Math.abs(2*v-1));x=.5+r*Math.cos(TAU*f);y=.5+r*Math.sin(TAU*f);break;}
    case 7:x=px;y=py;break;}
  PXY[0]=x;PXY[1]=y;return PXY;}
G.pathXY=pathXY;
function wIsAmp(id){return id>=9&&id<=16;}
/* Fold and Clip with first-order antiderivative anti-aliasing (ADAA): the average of the shaper over the step from the previous input. Same as wampAdaa in the plugin */
function foldTri(x){let m=(x+1)%4;if(m<0)m+=4;return m<2?m-1:3-m;}
function foldInt(x){let m=(x+1)%4;if(m<0)m+=4;return m<2?m*m*.5-m:3*(m-2)-(m*m-4)*.5;}
function wAdaa(id){return id===9||id===10;}
function wampAdaa(id,a,s,st,i){const x=id===9?s*(1+a*6):s*(1+a*8),k=id===9?1:1-.3*a;const f=v=>id===9?foldTri(v):clamp(v,-1,1),F=v=>id===9?foldInt(v):(Math.abs(v)<=1?v*v*.5:Math.abs(v)-.5);
  if(!st.h[i]){st.h[i]=1;st.x[i]=x;return f(x)*k;}const xp=st.x[i],d=x-xp,y=Math.abs(d)>1e-5?(F(x)-F(xp))/d:f((x+xp)*.5);st.x[i]=x;return y*k;}
function wamp(id,a,s,p){
  switch(id){
    case 9:{let y=s*(1+a*6);let n=0;while((y>1||y<-1)&&n++<8)y=y>1?2-y:-2-y;return y;}
    case 10:{const g=1+a*8;return clamp(s*g,-1,1)*(1-.3*a);}
    case 11:{const q=Math.pow(2,1+(1-a)*10);return Math.round(s*q)/q;}
    case 12:return p<.5?s:s*(1-2*a);
    case 13:return s*(1-a)+(4*s*s*s-3*s)*a;
    case 14:return Math.sin(s*(1+a*5)*PI/2);
    case 15:return s*(1-a)+(2*Math.abs(s)-1)*a;
    case 16:return s*((1-a)+a*Math.cos(TAU*p*(1+Math.round(a*7))));
  }return s;}
/* one matrix route: direction (0 both ways, 1 up only, 2 down only), curve (0 linear, 1 exponential, 2 logarithmic, 3 S-curve), smoothing in ms (state per route in st) */
function mcurve(c,x){return c===1?x*x:c===2?1-(1-x)*(1-x):c===3?x*x*(3-2*x):x;}
function mshape(s,v,st,i,dt){const u=s.u|0,c=s.c|0;if(u)v=(v+1)*.5;if(c){const a=Math.min(1,Math.abs(v));v=Math.sign(v)*mcurve(c,a);}if(u===2)v=-v;
  const sm=s.sm||0;if(sm>0){const y=st[i]===undefined?v:st[i];st[i]=y+(v-y)*(1-Math.exp(-dt*1000/sm));return st[i];}st[i]=v;return v;}
G.Voice=Voice;G.subWave=subWave;G.wph=wph;G.wamp=wamp;G.wIsPh=wIsPh;G.wIsAmp=wIsAmp;G.wwin=wwin;G.mcurve=mcurve;G.mshape=mshape; // the warps, also used by the wave display
