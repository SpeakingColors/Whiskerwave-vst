/* ---- VA Algo oscillators (engine 9): 40 virtual analog algorithms, each with two knobs, A and B, whose job changes per algorithm.
   Written from scratch from the published idea of "one algorithm, two controls" (sync, ring mod, chaos, folding, reversing, windowing): own maths, no code or data from any product.
   Everything runs at 4x the sample rate. Jumps in the wave are found by comparing neighbours, located by bisection and smoothed (polyBLEP), then two half-band filters bring it back to 1x: no harsh aliasing.
   Same maths as VaAlgo.h in the plugin. */
const VA_NAMES=['VA Sweep','VA Crunch','Spread Saw','Spread Square','Spread Triangle','PWM','PWM Dual','PWM Tri/Square','PWM Saw Nibbler','PWM Tri Squeeze','Sync Saw','Sync Square','Sync Triangle',
  'Ring Saw','Ring Square','Ring Triangle','Ring Tri x Square','Ring Saw x Square','Ring Saw x Tri','Feral Saw','Feral Square','Feral Triangle','Fold Triangle','Filtered Noise','FM Saw','FM Square','FM Triangle',
  'Noise AM Saw','Noise AM Square','Noise AM Tri','Nested Sync Saw','Nested Sync Square','Nested Sync Triangle','Backtrack Saw','Backtrack Square','Backtrack Triangle','Window Sync','Tin Can Saw','Tin Can Square','Tin Can Triangle'];
const VA_AB=[['shape','spread'],['shape','crush'],['blend','spread'],['blend','spread'],['blend','spread'],['width','spread'],['width','spread'],['tri width','asym'],['erase','pulse width'],['pinch','asym'],['sync','sub'],['sync','sub'],['sync','sub'],
  ['ratio','fine'],['ratio','fine'],['ratio','fine'],['ratio','fine'],['ratio','fine'],['ratio','fine'],['ratio','random'],['ratio','random'],['ratio','random'],['fold','offset'],['cutoff','LP BP HP'],['depth','ratio'],['depth','ratio'],['depth','ratio'],
  ['depth','cutoff'],['depth','cutoff'],['depth','cutoff'],['ratio','asym'],['ratio','asym'],['ratio','asym'],['rate','turn'],['rate','turn'],['rate','turn'],['ratio','window'],['ratio','blend'],['ratio','blend'],['ratio','blend']];
const VA_INT=[[0,12,0,12],[0,7,0,7],[0,7,12,0],[0,5,0,12],[0,-12,0,12],[0,4,7,12],[0,3,7,12],[0,12,19,24]],VA_DET=[0,-1,1,.45,-.62,.7,-.3];
const VA_RR=[.5,1,1.5,2,2.5,3,4,5,6,7,8,10,12];
const VA_WK=[0,0,0,1,2,1,1,2,0,2,0,1,2,0,1,2,2,0,0,0,1,2,2,0,0,1,2,0,1,2,0,1,2,0,1,2,0,0,1,2]; // base wave per algorithm: 0 saw, 1 square, 2 triangle
const VA_GAIN=[0.97,0.8,1.1,0.67,1.16,0.71,0.72,0.62,0.78,1.18,0.9,0.62,0.89,1.5,0.66,1.5,1.06,1.16,1.5,1.5,0.51,1.5,0.87,1.0,0.87,0.5,0.87,1.17,0.67,1.16,0.92,0.52,0.88,0.88,0.51,0.89,1.19,1.3,0.71,1.38]; // level match
/* ---- Retro Chip (engine 10): algorithms 40 and up. Old game console and home computer sound chips, rebuilt from how the chips are documented to work (steps, duty cycles, shift registers, FM operators). Own code, no ROM data and no samples from any game. */
const CH_NAMES=['2A03 Pulse','2A03 Triangle','2A03 Noise','2A03 Delta','VRC6 Saw','DMG Wave','DMG Noise','SN76489 Squares','SN76489 Noise','HuC6280 Wave','SID Pulse','SID Combined','SID Ring','SID Sync','YM2612 Two Op','YM2612 Brass','YM2612 Bell','YM2612 Bass','OPL2 Two Op','SPC700 Sample','Paula Sample','AY Buzzer'],CH_CON=['NES','NES','NES','NES sample channel','NES cartridge','Game Boy','Game Boy','Master System, Genesis','Master System, Genesis','PC Engine','C64','C64','C64','C64','Genesis','Genesis','Genesis','Genesis','AdLib','SNES','Amiga','Atari ST'],
  CH_AB=[['duty','2nd pulse'],['grit','pulse'],['long, short','speed'],['sine, saw','rate'],['drive','pulse'],['wave','coarse'],['long, short','speed'],['detune','interval'],['buzz, white','speed'],['wave','FM'],['width','sweep'],['mix','gate'],['ratio','ring'],['sync','saw, pulse'],['depth','ratio'],['depth','feedback'],['depth','ratio'],['depth','feedback'],['depth','wave, ratio'],['wave','dull'],['wave','crunch'],['ratio','buzz']],CH_BASE=40,CH_NQ=[2,0,0,0,0,0,0,3,0,2,0,0,2,0,2,2,4,0,2,0,0,2];
const CH_ARP=[[0],[0,12],[0,7],[0,4,7],[0,3,7],[0,5,7],[0,4,7,11],[0,3,7,10],[0,3,6],[0,7,12]],CH_IV=[0,12,7,19,5,4,3,-12],CH_MULT=[.5,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15];
for(let i=0;i<CH_NAMES.length;i++){VA_NAMES.push(CH_NAMES[i]);VA_AB.push(CH_AB[i]);VA_GAIN.push([0.52,0.70,0.73,1.36,0.96,0.64,0.60,0.46,0.71,0.82,0.59,0.82,0.88,0.64,0.64,0.85,0.84,0.62,1.07,0.83,0.78,0.59][i]);}
const CH_W=(function(){const T=[],f=[x=>Math.sin(TAU*x),x=>x<.25?4*x:x<.75?2-4*x:4*x-4,x=>1-2*x,x=>x<.25?1:-.7,x=>Math.sin(TAU*x)+.5*Math.sin(TAU*2*x)+.4*Math.sin(TAU*4*x),x=>Math.sin(TAU*x)+.6*Math.sin(TAU*5*x)+.3*Math.sin(TAU*9*x),x=>.5*Math.sin(TAU*x)+.9*Math.sin(TAU*3*x)+.7*Math.sin(TAU*4*x)+.25*Math.sin(TAU*7*x),x=>Math.sin(TAU*x)+.7*Math.sin(TAU*6*x+1)+.6*Math.sin(TAU*11*x+2)];
  for(const g of f){const t=new Float64Array(128);let m=0;for(let i=0;i<128;i++){t[i]=g((i+.5)/128);m=Math.max(m,Math.abs(t[i]));}for(let i=0;i<128;i++)t[i]/=m;T.push(t);}T.push(T[7]);return T;})(); // 8 loop waves: sine, triangle, saw, pulse, organ, bell, vocal, metal
function chW(a,i){const m=a*7,k=Math.min(6,Math.floor(m)),z=m-k;return CH_W[k][i]+(CH_W[k+1][i]-CH_W[k][i])*z;}
function chQ(v,L){return Math.floor((v*.5+.5)*L+.5+1e-9)/L*2-1;}
const VA_H1=[],VA_H2=[];
(function(){const i0=x=>{let s=1,t=1;for(let k=1;k<30;k++){t*=(x/(2*k))*(x/(2*k));s+=t;}return s;};
  const mk=(H,K,beta)=>{const M=2*K;let sum=.5;for(let k=0;k<K;k++){const n=2*k+1,w=i0(beta*Math.sqrt(1-(n/M)*(n/M)))/i0(beta);H[k]=Math.sin(PI*n/2)/(PI*n)*w;sum+=2*H[k];}for(let k=0;k<K;k++)H[k]*=.5/(sum-.5);};
  mk(VA_H1,4,7);mk(VA_H2,16,7);})();
function vaW(k,f){return k===0?1-2*f:k===1?(f<.5?1:-1):(f<.25?4*f:f<.75?2-4*f:4*f-4);}
function vaFr(x){return x-Math.floor(x);}
function vaSweep(f,a){const s=a*4;if(s<1){const x=Math.sin(TAU*f);return x+(vaW(2,f)-x)*s;}if(s<2){const x=vaW(2,f);return x+(vaW(0,f)-x)*(s-1);}if(s<3){const x=vaW(0,f);return x+(vaW(1,f)-x)*(s-2);}const w=.5+.45*(s-3);return (f<w?1:-1)-(2*w-1);}
function vaPw(f,w){return (f<w?1:-1)-(2*w-1);}
/* the wave at fraction t of a 4x step, one small function per algorithm. S: state; b: first ratio phase of this voice; x: base phase in cycles (two-cycle period) with modulation o already added */
const VA_F=(function(){const V=[],spr=k=>(S,b,t,x,o)=>{let s=0;for(let i=1;i<7;i++)s+=vaW(k,vaFr(S.Q[b+i]+t*S.dq[i]+o));return vaW(k,vaFr(x))*S.d[0]+s*S.d[1];};
  V[0]=(S,b,t,x,o)=>{const a=S.d[0];let s=vaSweep(vaFr(x),a);for(let k=1;k<4;k++)s+=vaSweep(vaFr(S.Q[b+k]+t*S.dq[k]+o),a);return s*S.d[2];};
  V[1]=(S,b,t,x)=>{const f=vaFr(x),s=S.d[0]*2;let v;if(s<1){v=Math.sin(TAU*f);v+=(vaW(2,f)-v)*s;}else{v=vaW(2,f);v+=(vaW(0,f)-v)*(s-1);}const L=S.cr;return v+(Math.floor(v*L+.5)/L-v)*S.cm;};
  V[2]=spr(0);V[3]=spr(1);V[4]=spr(2);
  V[5]=(S,b,t,x,o)=>{const w=.5+S.d[0];let s=vaPw(vaFr(x),w);for(let k=1;k<4;k++)s+=vaPw(vaFr(S.Q[b+k]+t*S.dq[k]+o),w);return s*S.d[2];};
  V[6]=(S,b,t,x,o)=>{const w=S.d[0];let c=Math.floor(x),s=vaPw(x-c,c&1?.5-w:.5+w);for(let k=1;k<4;k++){const y=S.Q[b+k]+t*S.dq[k]+o;c=Math.floor(y);s+=vaPw(y-c,c&1?.5-w:.5+w);}return s*S.d[2];};
  V[7]=(S,b,t,x)=>{const c=Math.floor(x),f=x-c,w=c&1?S.d[1]:S.d[0];return f<w?vaW(2,f/w):vaW(1,(f-w)/(1-w));};
  V[8]=(S,b,t,x)=>{const f=vaFr(x),r=S.d[0];return f<r?1-2*f:((f-r)/(1-r)<S.d[1]?1:-1);};
  V[9]=(S,b,t,x)=>{const c=Math.floor(x),f=x-c,w=c&1?S.d[1]:S.d[0];return f<w?vaW(2,f/w):0;};
  for(let k=0;k<3;k++){
    V[10+k]=(S,b,t,x)=>vaW(k,vaFr(vaFr(x)*S.d[0]))*(1-.5*S.d[1])+vaW(1,vaFr(x*.5))*S.d[1]*.6;
    V[19+k]=(S,b,t,x)=>vaW(k,vaFr(x))*vaW(k,vaFr(S.Q[b+1]+t*S.dq[1]));
    V[24+k]=(S,b,t,x)=>{const g=vaFr(S.Q[b+1]+t*S.dq[1]);return vaW(k,vaFr(x+S.d[0]*((g<.5?g:1-g)-.25)));};
    V[27+k]=(S,b,t,x)=>vaW(k,vaFr(x))*(1-S.d[0]+S.d[0]*(S.na+t*S.nd));
    V[30+k]=(S,b,t,x)=>{const c=Math.floor(x),r=c&1?S.d[1]:S.d[0];return vaW(k,vaFr(vaFr((x-c)*r)*(1+(r-1)*.5)));};
    V[33+k]=(S,b,t,x)=>{const f=vaFr(x),s=S.d[1];return vaW(k,vaFr((f<s?f:2*s-f)*S.d[0]+16));};
    V[37+k]=(S,b,t,x)=>{const f=vaFr(x),y=vaFr(S.Q[b+1]+t*S.dq[1])/S.d[0],v=vaW(k,f);return v+(vaW(k,vaFr(Math.min(f,y)*S.d[0]))*(.4+.6*v)-v)*S.d[1];};}
  const ring=(k,m)=>(S,b,t,x)=>vaW(k,vaFr(x))*(vaW(m,vaFr(S.Q[b+1]+t*S.dq[1]))*(1-S.d[1])+vaW(m,vaFr(S.Q[b+2]+t*S.dq[2]))*S.d[1]);
  V[13]=ring(0,0);V[14]=ring(1,1);V[15]=ring(2,2);V[16]=ring(2,1);V[17]=ring(0,1);V[18]=ring(0,2);
  V[22]=(S,b,t,x)=>vaW(2,vaFr((vaW(2,vaFr(x))*S.d[0]+S.d[1])*.25));
  V[23]=()=>0;
  V[36]=(S,b,t,x)=>{const f=vaFr(x),z=S.d[1]*3,w0=1-f,w1=1-Math.abs(2*f-1),w2=.5-.5*Math.cos(TAU*f),w3=Math.min(1,8*f,8*(1-f)),w=z<1?w0+(w1-w0)*z:z<2?w1+(w2-w1)*(z-1):w2+(w3-w2)*(z-2);return Math.sin(TAU*vaFr(f*S.d[0]))*w;};
  const sq=f=>f<.5?1:-1,sn=x=>Math.sin(TAU*x),dac=v=>{v=chQ(v,510);return v>.002?v+.012:v<-.002?v-.012:v;}; // dac: 9 bit steps and the small gap at zero of the console's converter
  V[40]=(S,b,t,x,o)=>(vaPw(vaFr(x),S.d[0])+vaPw(vaFr(S.Q[b+1]+t*S.dq[1]+o),S.d[0])*S.d[1])*S.d[2];
  V[41]=(S,b,t,x)=>{const f=vaFr(x),L=S.K[0],i=Math.floor(f*2*(L+1)),v=(i<=L?i:2*L+1-i)/L*2-1;return v+vaPw(f,.25)*S.d[1]*.6;};
  V[42]=V[43]=V[46]=V[48]=()=>0;
  V[44]=(S,b,t,x)=>{const f=vaFr(x),v=(((S.K[0]*Math.floor(f*7))&255)>>3)/15.5-1;return v+vaPw(f,.25)*S.d[1]*.7;};
  V[45]=(S,b,t,x)=>chQ(chW(S.d[0],Math.floor(vaFr(x)*32)*4),S.K[0]);
  V[47]=(S,b,t,x,o)=>(sq(vaFr(x))+sq(vaFr(S.Q[b+1]+t*S.dq[1]+o))+sq(vaFr(S.Q[b+2]+t*S.dq[2]+o)))*.5;
  V[49]=(S,b,t,x)=>chQ(chW(S.d[0],Math.floor(vaFr(x+S.d[1]*sn(S.Q[b+1]+t*S.dq[1]))*32)*4),31);
  V[50]=(S,b,t,x)=>vaPw(vaFr(x),S.sw);
  V[51]=(S,b,t,x)=>{const f=vaFr(x),y=vaW(2,f),v=(Math.floor((y*.5+.5)*63)&Math.floor((1-f)*63))/31.5-1,m=y+(v-y)*S.d[0];return f>S.d[1]?-1:m;};
  V[52]=(S,b,t,x)=>vaW(2,vaFr(x))*(1-S.d[1]+S.d[1]*sq(vaFr(S.Q[b+1]+t*S.dq[1])));
  V[53]=(S,b,t,x)=>{const f=vaFr(vaFr(x)*S.d[0]);return vaW(0,f)*(1-S.d[1])+sq(f)*S.d[1];};
  V[54]=(S,b,t,x)=>dac(sn(x+S.d[0]*sn(S.Q[b+1]+t*S.dq[1])));
  V[55]=(S,b,t,x,o)=>{const y=S.Q[b+1]+t*S.dq[1]+o;return dac((sn(x+S.d[0]*sn(x+S.fb))+sn(y+S.d[0]*sn(y+S.fb)))*.5);};
  V[56]=(S,b,t,x,o)=>dac(sn(x+S.d[0]*sn(S.Q[b+1]+t*S.dq[1]))*.6+sn(S.Q[b+2]+t*S.dq[2]+o+S.d[0]*.6*sn(S.Q[b+3]+t*S.dq[3]))*.4);
  V[57]=(S,b,t,x)=>dac(sn(x+S.d[0]*sn(x+S.d[0]*.6*sn(x*.5+S.fb))));
  V[58]=(S,b,t,x)=>{const p=vaFr(x+S.d[0]*sn(S.Q[b+1]+t*S.dq[1])),v=sn(p),w=S.K[0];return w===0?v:w===1?Math.max(0,v):w===2?Math.abs(v):(p*4&1)?0:Math.abs(v);};
  V[59]=(S,b,t,x)=>{const N=S.K[0],h=128/N,p=vaFr(x)*N,i=Math.floor(p),r=p-i,a=S.d[0],g0=Math.exp(-1.27*(1+r)*(1+r)),g1=Math.exp(-1.27*r*r),g2=Math.exp(-1.27*(1-r)*(1-r)),g3=Math.exp(-1.27*(2-r)*(2-r));
    return (chW(a,((i+N-1)%N)*h)*g0+chW(a,(i%N)*h)*g1+chW(a,((i+1)%N)*h)*g2+chW(a,((i+2)%N)*h)*g3)/(g0+g1+g2+g3);}; // the console's soft four point sample interpolation
  V[60]=(S,b,t,x)=>{const N=S.K[0];return chQ(chW(S.d[0],Math.floor(vaFr(x)*N)*(128/N)),255);};
  V[61]=(S,b,t,x)=>{const n=vaFr(x)<.5?1:0,l=Math.floor(vaFr(S.Q[b+1]+t*S.dq[1])*16),v=l>=15?0:Math.pow(2,-l*.5);return (n*(1-S.d[1])+v*(n*.5+.5)*S.d[1])*2-1;};
  return V;})();
class VaState{
  constructor(){this.D=new Float64Array(4);this.DP=new Float64Array(4);this.d=new Float64Array(4);this.R=new Float64Array(8);this.Q=new Float64Array(16*7);this.par=new Uint8Array(16);this.y1=new Float64Array(16);
    this.n0=new Float64Array(16);this.n1=new Float64Array(16);this.s1=new Float64Array(16);this.s2=new Float64Array(16);this.jr=new Float64Array(16);this.a=[new Float64Array(16),new Float64Array(16)];this.b=[new Float64Array(64),new Float64Array(64)];
    this.dx1=[0,0];this.dy1=[0,0];this.sl=new Float64Array(4);this.sr4=new Float64Array(4);this.dq=new Float64Array(7);this.K=[1,1];this.lf=new Int32Array(16);this.np=new Float64Array(16);this.nv=new Float64Array(16);this.fbv=new Float64Array(16);this.fresh=1;this.alg=-1;this.start(60,0);}
  start(note,o){this.fresh=1;this.alg=-1;this.par.fill(0);this.y1.fill(0);this.n0.fill(0);this.n1.fill(0);this.s1.fill(0);this.s2.fill(0);this.jr.fill(1);for(let c=0;c<2;c++){this.a[c].fill(0);this.b[c].fill(0);this.dx1[c]=0;this.dy1[c]=0;}
    this.ai=0;this.bi=0;this.offP=0;this.rs=(54321+note*977+o*131)>>>0;this.nk=1;this.ng=1;this.fg=.1;this.na=0;this.nd=0;this.x0=0;this.o0=0;this.cr=1;this.cm=0;this.L=0;this.R0=0;this.K[0]=this.K[1]=1;this.nm=1;this.fb=0;this.sw=.5;this.tm=0;this.am=1;this.arp=0;this.arpS=50;this.at=0;this.fbv.fill(0);this.np.fill(0);this.nv.fill(0);for(let u=0;u<16;u++)this.lf[u]=1+u*1171;}
  noise(){this.rs=(Math.imul(this.rs,1664525)+1013904223)>>>0;return this.rs/4294967296*2-1;}
  spread(b,n){if(b<=.5){const c=(b*2)*(b*2)*60;for(let k=0;k<n;k++)this.R[k]=Math.pow(2,VA_DET[k]*c/1200);}
    else{const I=VA_INT[Math.min(7,Math.floor((b-.5)*16))];for(let k=0;k<n;k++)this.R[k]=Math.pow(2,I[k&3]/12+VA_DET[k]*5/1200);}}
  /* block rate: inc = cycles per sample of the fastest unison voice */
  ctl(alg,a,b,inc,sr){const D=this.D;for(let i=0;i<4;i++)this.DP[i]=D[i];const rmax=Math.max(1,.4/Math.max(1e-9,inc)),rt=x=>Math.min(rmax,x),wm=Math.min(.45,4*inc),wl=x=>clamp(x,wm,1-wm),fx=Math.max(1,(Math.sqrt(1+8*rmax)-1)*.5); // rmax, wl, fx: high notes get gentler ratios and widths, so nothing folds back
    if(alg<=1){D[0]=a;D[1]=b;if(alg===0){this.spread(b,4);D[2]=.25+.17*Math.min(1,b*20);}}
    else if(alg<=4){this.spread(b,7);D[0]=1-.8*a;D[1]=.36*a+.04;}
    else if(alg===5||alg===6){this.spread(b,4);D[0]=.47*a;D[2]=.25+.17*Math.min(1,b*20);}
    else if(alg===7){const w=.05+.9*a;D[0]=wl(w+(.95-w)*.5*b);D[1]=wl(w-(w-.05)*.9*b);}
    else if(alg===8){D[0]=1-.95*a;D[1]=.05+.9*b;}
    else if(alg===9){const w=1-.93*a;D[0]=Math.max(wm,w+(1-w)*.5*b);D[1]=Math.max(wm,w-(w-.07)*.9*b);}
    else if(alg<=12){D[0]=rt(Math.pow(2,4*a));D[1]=b;}
    else if(alg<=18){const i=Math.min(11,Math.round(a*11));this.R[1]=rt(VA_RR[i]);this.R[2]=rt(VA_RR[i+1]);D[1]=b;}
    else if(alg<=21){this.R[1]=rt(.5*Math.pow(2,4*a));D[1]=b;}
    else if(alg===22){D[0]=1+7*a;D[1]=b;}
    else if(alg===23){this.fg=Math.tan(PI*Math.min(.45*sr,20*Math.pow(900,a))/sr);D[1]=b;}
    else if(alg<=26){const r=rt(.25*Math.pow(2,5*b));this.R[1]=r;D[0]=Math.min(8*a*a,rmax)/r;}
    else if(alg<=29){this.nk=1-Math.exp(-TAU*Math.min(.45*sr,20*Math.pow(600,b))/sr);this.ng=Math.min(14,1/Math.sqrt(this.nk/(2-this.nk)));D[0]=a;}
    else if(alg<=32){D[0]=Math.min(fx,Math.pow(2,2.5*a));D[1]=Math.min(fx,D[0]*Math.pow(2,1.5*b));}
    else if(alg<=35){D[0]=rt(1.5*Math.pow(2,2.4*a));D[1]=.05+.9*b;}
    else if(alg===36){D[0]=rt(Math.pow(2,4*a));D[1]=b;}
    else if(alg<40){const r=rt(Math.pow(2,3*a));D[0]=r;this.R[1]=r;D[1]=b;}
    else this.chip(alg-40,a,b,rmax,rt,wm);
    if(alg!==this.alg||this.fresh)for(let i=0;i<4;i++)this.DP[i]=D[i];this.alg=alg;}
  chip(g,a,b,rmax,rt,wm){const D=this.D,K=this.K,R=this.R,st=n=>Math.min(n-1,Math.floor(a*n)),sb=n=>Math.min(n-1,Math.floor(b*n)),dm=r=>Math.min(2*a*a,Math.max(0,(1.5*rmax/r-1)/TAU)); // dm: FM depth, gentler on high notes
    if(g===0){D[0]=Math.max(wm,[.125,.25,.5,.75][st(4)]);R[1]=Math.pow(2,b*20/1200);D[1]=Math.min(1,b*10)*.85;D[2]=1/(1+.4*D[1]);}
    else if(g===1){K[0]=Math.max(2,Math.floor(15*Math.pow(2,-2.9*a)+.5));D[1]=b;}
    else if(g===2||g===6||g===8){const m=a>=.5?1:0,o=(b-.5)*8,tuned=g===8?!m:m;if(g===8&&this.K[1]!==2+m){for(let u=0;u<16;u++)this.lf[u]=32768;}K[1]=2+m;this.nm=(g===2?93:g===6?127:16)*Math.pow(2,tuned?Math.floor(o+.5):o)*(g===8&&m?4:1);}
    else if(g===3){D[0]=a;this.nm=4181.71*Math.pow(2,b*3);}
    else if(g===4){K[0]=20+Math.floor(43*a);D[1]=b;}
    else if(g===5){D[0]=a;K[0]=[15,7,3,1][sb(4)];}
    else if(g===7){R[1]=Math.pow(2,a*25/1200);R[2]=rt(Math.pow(2,CH_IV[sb(8)]/12-a*14/1200));}
    else if(g===9){D[0]=a;D[1]=b*b*.5;R[1]=1;}
    else if(g===10){D[0]=a;D[1]=b;}
    else if(g===11){D[0]=a;D[1]=1-.9*b;}
    else if(g===12){R[1]=rt(.5*Math.pow(16,a));D[1]=b;}
    else if(g===13){D[0]=rt(Math.pow(2,3.5*a));D[1]=b;}
    else if(g===14){R[1]=rt(CH_MULT[Math.floor(b*15+.5)]);D[0]=dm(R[1]);}
    else if(g===15){R[1]=1.0018;D[0]=dm(1)*.6;D[1]=b*.3;}
    else if(g===16){R[1]=rt([3,5,7,9,11,13,14,15][sb(8)]);R[2]=rt(2);R[3]=rt(7);D[0]=Math.min(dm(R[1]),dm(R[3]))*.6;}
    else if(g===17){D[0]=dm(1)*.55;D[1]=b*.3;}
    else if(g===18){const i=sb(12);K[0]=i&3;R[1]=rt(1+(i>>2));D[0]=dm(R[1]);}
    else if(g===19){D[0]=a;K[0]=128>>sb(4);}
    else if(g===20){D[0]=a;K[0]=64>>sb(4);}
    else{R[1]=rt(.25*Math.pow(16,a));D[1]=b;}}
  /* one clock of a noise or delta channel */
  clk(g,u,f){let l=this.lf[u];if(g===3){const w=(Math.sin(TAU*f)+(1-2*f-Math.sin(TAU*f))*this.d[0])*56+63,c=this.nv[u]*63+63;this.nv[u]=clamp(Math.floor(c+.5)+(w>c?6:-6),0,126)/63-1;return;}
    const m=this.K[1]===3;let k;if(g===2){k=(l^(l>>(m?6:1)))&1;l=(l>>1)|(k<<14);}else if(g===6){k=(l^(l>>1))&1;l=(l>>1)|(k<<14);if(m)l=(l&~64)|(k<<6);}else{k=(m?l^(l>>3):l)&1;l=(l>>1)|(k<<15);}
    this.lf[u]=l;this.nv[u]=(l&1)?1:-1;}
  /* one output sample: ph (advanced here), inc per sample, nU voices with gains, t = place in the block, off = phase modulation in cycles; result in this.L, this.R0 */
  run(ph,inc,nU,gL,gR,t,off,sr){const alg=this.alg,d=this.d,Q=this.Q,dq=this.dq,sl=this.sl,sr4=this.sr4;
    if(this.fresh){this.fresh=0;const sc=(alg>=2&&alg<=4)||(alg>=13&&alg<40)?1:0;for(let u=0;u<16;u++)for(let k=0;k<7;k++)Q[u*7+k]=vaFr(ph[u]+(sc?k*.61803398875:0));this.offP=off;this.offW=off;}
    {let w=off-this.offW;w-=Math.floor(w+.5);this.offW=off;off=this.offP+w;} // follow the modulation without a jump when it wraps round
    for(let i=0;i<4;i++){d[i]=this.DP[i]+(this.D[i]-this.DP[i])*t;sl[i]=0;sr4[i]=0;}
    const od=(off-this.offP)*.25,nq=alg>=40?CH_NQ[alg-40]:alg===0||alg===5||alg===6?4:alg>=2&&alg<=4?7:alg>=13&&alg<=18?3:alg>=19&&alg<=21||alg>=24&&alg<=26||alg>=37?2:0;let nl=0,nr=0;const F=VA_F[alg];if(alg===1){this.cr=Math.pow(2,3.6*(1-d[1]));this.cm=Math.min(1,d[1]*20);}
    const cg=alg-40,sm=cg>=14&&cg<=17;let am=1;
    if(cg>=0){if(this.arp){const A=CH_ARP[this.arp],k=Math.floor(this.at*this.arpS/sr);this.at++;am=Math.pow(2,A[k%A.length]/12);}
      if(cg===10){this.tm+=.7/sr;if(this.tm>=1)this.tm-=1;this.sw=clamp(.5-.46*clamp(d[0]+d[1]*.45*vaW(2,this.tm),0,1),.04,.5);}}
    for(let u=0;u<nU;u++){const b=u*7,xd=inc[u]*.25*am;
      if(cg===2||cg===3||cg===6||cg===8){const ck=Math.min(8,cg===3?this.nm/(4*sr):xd*this.nm);let f=ph[u];
        for(let j=0;j<4;j++){let rem=1,acc=0;for(;;){const need=1-this.np[u];if(ck*rem<need){acc+=this.nv[u]*rem;this.np[u]+=ck*rem;break;}const dt=need/ck;acc+=this.nv[u]*dt;rem-=dt;this.np[u]=0;this.clk(cg,u,vaFr(f+off));}sl[j]+=acc*gL[u];sr4[j]+=acc*gR[u];f=vaFr(f+xd);}
        ph[u]=f;continue;}
      this.fb=this.fbv[u];
      if(alg===23){const n=this.noise(),g=this.fg,k=.7,hp=(n-(k+g)*this.s1[u]-this.s2[u])/(1+k*g+g*g),bp=g*hp+this.s1[u],lp=g*bp+this.s2[u];this.s1[u]=g*hp+bp;this.s2[u]=g*bp+lp;const m=d[1]*2,v=m<1?lp+(bp-lp)*m:bp+(hp-bp)*(m-1);nl+=v*gL[u];nr+=v*gR[u];ph[u]=vaFr(ph[u]+inc[u]);continue;}
      if(alg>=27&&alg<=29){this.n0[u]=this.n1[u];this.s1[u]+=(this.noise()-this.s1[u])*this.nk;this.n1[u]=clamp(this.s1[u]*this.ng*1.4,-2,2);this.nd=(this.n1[u]-this.n0[u])*.25;}
      for(let k=1;k<nq;k++)dq[k]=xd*this.R[k];if(alg>=19&&alg<=21)dq[1]=xd*this.R[1]*this.jr[u];
      this.x0=ph[u]+this.par[u];this.o0=this.offP;this.na=this.n0[u];
      let y0=F(this,b,0,this.x0+this.o0,this.o0),pv=this.y1[u];
      for(let j=0;j<4;j++){const y=F(this,b,1,this.x0+xd+this.o0+od,this.o0+od);let cur=y;
        if(!sm&&Math.abs(y-y0)>.04){let lo=0,hi=1,ya=y0,yb=y;for(let q=0;q<7;q++){const m=(lo+hi)*.5,mo=this.o0+m*od,ym=F(this,b,m,this.x0+m*xd+mo,mo);const da=Math.abs(ym-ya),db=Math.abs(yb-ym);if(q===0&&Math.min(da,db)>.3*Math.max(da,db)){lo=0;hi=1;ya=yb;break;}if(da>db){hi=m;yb=ym;}else{lo=m;ya=ym;}}
          const J=yb-ya;if(Math.abs(J)>.02){const e=1-(lo+hi)*.5;cur-=J*(1-e)*(1-e)*.5;pv+=J*e*e*.5;}}
        sl[j]+=pv*gL[u];sr4[j]+=pv*gR[u];pv=cur;y0=y;
        this.x0+=xd;this.o0+=od;if(cg===15)this.fb=(this.fb+d[1]*Math.sin(TAU*(this.x0+this.o0+this.fb)))*.5;else if(cg===17)this.fb=(this.fb+d[1]*Math.sin(TAU*((this.x0+this.o0)*.5+this.fb)))*.5;this.na+=this.nd;
        for(let k=1;k<nq;k++){let q=Q[b+k]+dq[k];if(q>=(alg===6?2:1)){q-=alg===6?2:1;if(q>=1&&alg!==6)q=vaFr(q);if(alg>=19&&alg<=21){this.jr[u]=Math.pow(2,d[1]*Math.sqrt(d[1])*2.5*(this.noise()*.7+.5));dq[1]=Math.min(.4,xd*this.R[1]*this.jr[u]);}}Q[b+k]=q;}}
      this.y1[u]=pv;this.fbv[u]=this.fb;let p=ph[u]+inc[u]*am;while(p>=1){p-=1;this.par[u]^=1;}while(p<0){p+=1;this.par[u]^=1;}ph[u]=p;}
    this.offP=off>=2?off-2:off<=-2?off+2:off;const G=VA_GAIN[alg];
    if(alg===23){this.L=nl*G;this.R0=nr*G;return;}
    const ai=this.ai,bi=this.bi;let oL=0,oR=0;
    for(let c=0;c<2;c++){const A=this.a[c],B=this.b[c],X=c?sr4:sl;let i=ai,z=bi;
      for(let h=0;h<2;h++){A[i&15]=X[h*2];A[(i+1)&15]=X[h*2+1];i+=2;let s=.5*A[(i-8)&15];for(let k=0;k<4;k++)s+=VA_H1[k]*(A[(i-8-(2*k+1))&15]+A[(i-8+(2*k+1))&15]);B[z&63]=s;z++;}
      let s=.5*B[(z-32)&63];for(let k=0;k<16;k++)s+=VA_H2[k]*(B[(z-32-(2*k+1))&63]+B[(z-32+(2*k+1))&63]);
      const y=s-this.dx1[c]+(1-30/sr)*this.dy1[c];this.dx1[c]=s;this.dy1[c]=y;if(c)oR=y;else oL=y;} // DC blocker, about 5 Hz
    this.ai=(ai+4)&15;this.bi=(bi+2)&63;this.L=oL*G;this.R0=oR*G;}
}
G.CH_NAMES=CH_NAMES;G.CH_CON=CH_CON;G.CH_ARP=CH_ARP;G.VA_NAMES=VA_NAMES;G.VA_AB=VA_AB;G.VaState=VaState;
