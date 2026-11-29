/* ---- Algorithm oscillators (engine 3): picked from the Algorithms bank of the wavetable browser. Each has two knobs, Shape and Mod, whose job changes per algorithm.
   FM 2-op, 4-op, 6-op: phase modulation (Kernel FM idea): Shape picks or bends the operator ratios, Mod is the FM index.
   String: plucked string (Karplus-Strong): Shape is brightness, Mod is sustain.  Modal: six struck modes, harmonic to bar-like: Shape is inharmonicity, Mod is decay.
   Vowel: a voice-like source through three formant filters: Shape morphs A E I O U, Mod adds breath.  Additive: 24 harmonics: Shape tilts the brightness, Mod removes the even harmonics. */
const ALG_NAMES=['FM 2-op','FM 4-op','FM 6-op','String','Modal','Vowel','Additive','Speech'];
const FM2R=[.5,1,1.5,2,3,4,5,7,8],BARR=[1,2.756,5.404,8.933,13.344,18.64];
const VOW=[[730,1090,2440],[530,1840,2480],[270,2290,3010],[570,840,2410],[300,870,2240]],VBW=[80,90,120],VGN=[1,.6,.35];
function algInit(A,note,o){if(!A)A={p:new Float64Array(6),buf:new Float32Array(4096),w:0,lp:0,ex:0,m1:new Float64Array(6),m2:new Float64Array(6),mc:new Float64Array(6),mr:new Float64Array(6),mg:new Float64Array(6),
  s1:new Float64Array(3),s2:new Float64Array(3),fg:new Float64Array(3),fk:new Float64Array(3),ha:new Float64Array(24),rs:0,t:0,L:100,d:.5,g:.99,nh:1,nk:1};
  A.p.fill(0);A.buf.fill(0);A.w=0;A.lp=0;A.ex=0;A.m1.fill(0);A.m2.fill(0);A.s1.fill(0);A.s2.fill(0);A.rs=(12345+note*977+o*131)>>>0;A.t=0;return A;}
function algNoise(A){A.rs=(Math.imul(A.rs,1664525)+1013904223)>>>0;return A.rs/4294967296*2-1;}
/* block rate: coefficients from the note frequency f */
function algCtl(A,alg,sh,md,f,sr){
  if(alg===3){A.d=.25+.75*sh;A.g=Math.exp(-6.9078/((.3+md*md*10)*Math.max(1,f)));A.L=Math.min(4090,Math.max(2,sr/Math.max(1,f)-(1-A.d)/A.d));}
  else if(alg===4){const T=.1+md*md*6;for(let k=0;k<6;k++){const fk=f*((k+1)*(1-sh)+BARR[k]*sh);if(fk>sr*.45){A.mg[k]=0;A.mc[k]=0;A.mr[k]=0;continue;}const w=TAU*fk/sr,r=Math.exp(-1/((T/(1+k*.5))*sr));A.mc[k]=2*r*Math.cos(w);A.mr[k]=r*r;A.mg[k]=Math.sin(w)/(k+1);}}
  else if(alg===5){const x=sh*4,i=Math.min(3,Math.floor(x)),fr=x-i;for(let j=0;j<3;j++){const F=Math.min(sr*.45,VOW[i][j]*(1-fr)+VOW[i+1][j]*fr);A.fg[j]=Math.tan(PI*F/sr);A.fk[j]=VBW[j]/F;}}
  else if(alg===6){let n=0,sa=0;for(let k=1;k<=24;k++){if(k*f>sr*.45)break;n=k;A.ha[k-1]=Math.pow(k,-(.5+sh*2))*(k%2===0?1-md:1);sa+=A.ha[k-1];}A.nh=n;A.nk=1/Math.max(1,sa*.6);}}
/* one sample; dt = cycles per sample */
function algTick(A,alg,sh,md,dt,sr){const p=A.p;let s=0;
  switch(alg){
    case 0:{const r=FM2R[Math.round(sh*8)],ix=md*6;s=Math.sin(TAU*p[0]+ix*Math.sin(TAU*p[1]));p[0]+=dt;p[1]+=dt*r;break;}
    case 1:{const ix=md*2.5;s=Math.sin(TAU*p[0]+ix*Math.sin(TAU*p[1]+ix*Math.sin(TAU*p[2]+ix*Math.sin(TAU*p[3]))));p[0]+=dt;p[1]+=dt*(1+sh);p[2]+=dt*(2+sh*2);p[3]+=dt*(3+sh*4);break;}
    case 2:{const ix=md*3,a=Math.sin(TAU*p[0]+ix*Math.sin(TAU*p[1]+ix*.6*Math.sin(TAU*p[2]))),b=Math.sin(TAU*p[3]+ix*.7*Math.sin(TAU*p[4]+ix*.5*Math.sin(TAU*p[5])));s=.65*a+.35*b;
      p[0]+=dt;p[1]+=dt*(1+sh*2);p[2]+=dt*(1+sh*5);const d2=dt*1.004;p[3]+=d2*2;p[4]+=d2*(2+sh*3);p[5]+=d2*(3+sh*6);break;}
    case 3:{const B=A.buf,rp=A.w-A.L,i0=Math.floor(rp),fr=rp-i0,y=B[i0&4095]*(1-fr)+B[(i0+1)&4095]*fr;A.lp+=(y-A.lp)*A.d;
      let x=0;if(A.t<A.L){A.ex+=(algNoise(A)-A.ex)*(.1+.9*sh);x=A.ex*.9;}const v=x+A.lp*A.g;B[A.w]=v;A.w=(A.w+1)&4095;s=v;break;}
    case 4:{const x=A.t===0?1:0;for(let k=0;k<6;k++){const y=A.mc[k]*A.m1[k]-A.mr[k]*A.m2[k]+x*A.mg[k];A.m2[k]=A.m1[k];A.m1[k]=y;s+=y;}s*=.45;break;}
    case 5:{p[0]+=dt;p[0]-=Math.floor(p[0]);const q=p[0],gl=q<.4?.5*(1-Math.cos(PI*q/.4)):q<.56?Math.cos(PI*(q-.4)/.32):0;
      const src=(gl-.302)*1.5+md*algNoise(A)*.5*(.3+gl);
      for(let j=0;j<3;j++){const g=A.fg[j],k=A.fk[j],hp=(src-(k+g)*A.s1[j]-A.s2[j])/(1+k*g+g*g),bp=g*hp+A.s1[j];A.s1[j]=g*hp+bp;const lp=g*bp+A.s2[j];A.s2[j]=g*bp+lp;s+=k*bp*VGN[j];}s*=2.5;break;}
    case 6:{const th=TAU*p[0],c2=2*Math.cos(th);let a=0,b=Math.sin(th);for(let k=1;k<=A.nh;k++){s+=b*A.ha[k-1];const nb=c2*b-a;a=b;b=nb;}s*=A.nk;p[0]+=dt;break;}
  }
  if(alg<=2||alg===6)for(let j=0;j<6;j++)p[j]-=Math.floor(p[j]);
  A.t++;return s;}
G.ALG_NAMES=ALG_NAMES;G.algInit=algInit;G.algCtl=algCtl;G.algTick=algTick;
