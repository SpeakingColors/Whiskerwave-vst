/* Built-in attack sounds (clicks, plucks, thumps) made from maths: no recorded audio. Same generator as src/Clicks.h in the plugin. */
const clickKeyed=i=>(i>=13&&i<=17)||i===21||i===26||i===28||i===33||i===34||i===37;
function makeClicks(sr){const bank=[new Float32Array(2)];let seed=987654321;
  const rnd=()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return (seed>>>8)/16777216*2-1;};
  const TP=6.283185307179586,PI_=3.141592653589793,N=sec=>Math.floor(sec*sr),sgn=x=>x>0?1:(x<0?-1:0),B=n=>new Float32Array(n),E=Math.exp,S=Math.sin;
  const fin=(id,a)=>{let pk=1e-9;for(let i=0;i<a.length;i++)pk=Math.max(pk,Math.abs(a[i]));const g=.9/pk,n=Math.min(64,a.length>>2);for(let i=0;i<n;i++){const j=a.length-1-i;a[j]=a[j]*(i/n);}for(let i=0;i<a.length;i++)a[i]=a[i]*g;bank[id]=a;};
  const lpn=(a,c)=>{let y=0;for(let i=0;i<a.length;i++){y+=c*(a[i]-y);a[i]=y;}return a;};
  const hpn=(a,c)=>{let y=0;for(let i=0;i<a.length;i++){y+=c*(a[i]-y);a[i]=a[i]-y;}return a;};
  const bpn=(a,f0,f1)=>{lpn(a,1-E(-TP*f1/sr));return hpn(a,1-E(-TP*f0/sr));};
  const sweep=(len,f0,f1,tau,dec,sat)=>{const a=B(N(len));let ph=0;for(let i=0;i<a.length;i++){const t=i/sr,f=f1+(f0-f1)*E(-t/tau);ph+=f/sr;const v=S(TP*ph)*E(-t/dec);a[i]=sat!==0?Math.tanh(v*sat):v;}return a;};
  const ks=(len,f,damp,bright)=>{const D=Math.max(2,Math.floor(sr/f+.5)),buf=B(D),a=B(N(len));let lp=0;
    for(let i=0;i<D;i++){lp+=bright*(rnd()-lp);const r2=rnd();buf[i]=lp*1.5+r2*.3*bright;}
    let p=0,prev=0;for(let i=0;i<a.length;i++){const x=buf[p],y=(x+prev)*.5*(1-damp)+x*damp;prev=x;buf[p]=y*.9995;a[i]=x;if(++p>=D)p=0;}return a;};
  const each=(a,fn)=>{for(let i=0;i<a.length;i++)a[i]=fn(i/sr,i);return a;};
  fin(1,lpn(each(B(N(.012)),(t,i)=>rnd()*E(-i/sr/.0012)),.25));
  {const a=each(B(N(.01)),(t,i)=>rnd()*E(-i/sr/.0007));a[0]=1;fin(2,hpn(a,.06));}
  fin(3,each(B(N(.02)),t=>{const r=rnd();return (S(TP*1900*t)*.8+r*.4)*E(-t/.0022);}));
  {const a=sweep(.4,240,48,.035,.12,0),m=N(.004);for(let i=0;i<m;i++){const r=rnd();a[i]=a[i]+r*.3*(1-i/m);}fin(4,a);}
  fin(5,sweep(.45,520,52,.022,.16,3.2));
  fin(6,sweep(.6,70,38,.06,.22,0));
  {const a=B(N(.35)),t1=sweep(.2,260,185,.02,.05,0),nz=each(B(a.length),(t,i)=>rnd()*E(-i/sr/.07));bpn(nz,900,9000);for(let i=0;i<a.length;i++)a[i]=nz[i]*1.1+(i<t1.length?t1[i]*.7:0);fin(7,a);}
  {const a=B(N(.2)),t1=sweep(.1,300,210,.012,.03,0),nz=each(B(a.length),(t,i)=>rnd()*E(-i/sr/.035));bpn(nz,1200,8000);for(let i=0;i<a.length;i++)a[i]=nz[i]*1.2+(i<t1.length?t1[i]*.5:0);fin(8,a);}
  fin(9,bpn(each(B(N(.32)),t=>{let e=0;for(let k=0;k<4;k++){const tk=t-k*.011;if(tk>=0)e+=(k<3?E(-tk/.003):E(-tk/.09));}return rnd()*e;}),800,3500));
  fin(10,each(B(N(.08)),t=>{const r=rnd();return (S(TP*1750*t)*.7+S(TP*480*t)*.6+r*.3)*E(-t/.012);}));
  {const a=each(B(N(.12)),(t,i)=>rnd()*E(-i/sr/.016));hpn(a,.55);fin(11,hpn(a,.5));}
  {const r6=[1,1.4471,1.6170,1.9265,2.5028,2.6637],a=each(B(N(.6)),t=>{let v=0;for(const q of r6)v+=sgn(S(TP*330*q*t));const r=rnd();return (v/6*.7+r*.5)*E(-t/.11);});hpn(a,.5);fin(12,hpn(a,.45));}
  fin(13,ks(1.4,261.63,.55,.35));
  fin(14,ks(1.6,261.63,.12,1));
  {const a=ks(.5,261.63,.7,.8);for(let i=0;i<a.length;i++)a[i]=a[i]*E(-i/sr/.14);fin(15,a);}
  {const f=261.63;fin(16,each(B(N(1.8)),t=>{const m=S(TP*f*3.5*t)*2.6*E(-t/.18);return S(TP*f*t+m)*E(-t/.5);}));}
  {const f=523.25,pr=[1,2.76,5.4,8.93,11.34],am=[1,.55,.3,.18,.1],dc=[1.4,.7,.4,.25,.15];fin(17,each(B(N(2.4)),t=>{let v=0;for(let k=0;k<5;k++)v+=am[k]*S(TP*f*pr[k]*t)*E(-t/dc[k]);return v;}));}
  {let ph=0;fin(18,each(B(N(.22)),t=>{const f=160+4200*E(-t/.03);ph+=f/sr;return sgn(S(TP*ph))*.6*E(-t/.07)+S(TP*ph)*.4*E(-t/.07);}));}
  fin(19,bpn(each(B(N(.5)),t=>rnd()*Math.pow(S(PI_*Math.min(1,t/.5)),1.5)*E(-t/.3)),500,6500));
  const saw=(f,t)=>2*((f*t)%1)-1;
  fin(20,lpn(each(B(N(.05)),t=>{const r=rnd();return r*.5*E(-t/.004)+S(TP*180*t)*E(-t/.012);}),.35));
  {const a=ks(.15,523.25,.3,1);for(let i=0;i<a.length;i++)a[i]=a[i]*E(-i/sr/.03);fin(21,a);}
  fin(22,hpn(each(B(N(.006)),t=>{const r=rnd();return (r*.5+S(TP*3200*t))*E(-t/.0005);}),.2));
  fin(23,sweep(.03,1800,300,.006,.012,1.5));
  fin(24,sweep(.08,900,120,.012,.04,2));
  fin(25,bpn(each(B(N(.09)),t=>{const env=(1-E(-t/.004))*E(-t/.035),r=rnd();return (saw(440,t)*.6+r*.7)*env;}),1500,7000));
  fin(26,each(B(N(.14)),t=>{const env=(1-E(-t/.01))*E(-t/.06),r=rnd();return (S(TP*261.63*t)*.5+S(TP*523.25*t)*.35+S(TP*785*t)*.25+r*.5)*env;}));
  fin(27,bpn(each(B(N(.15)),t=>{const env=(1-E(-t/.006))*E(-t/.05),r=rnd();return r*env;}),2500,7000));
  {const a=ks(.06,261.63,.4,1);for(let i=0;i<a.length;i++)a[i]=a[i]*E(-i/sr/.02);fin(28,a);}
  fin(29,each(B(N(.04)),t=>{const r=rnd();return (S(TP*900*t)*.8+S(TP*2400*t)*.5+r*.15)*E(-t/.006);}));
  {const a=each(B(N(.06)),(t,i)=>rnd()*E(-i/sr/.006));lpn(a,.12);for(let i=0;i<a.length;i++){const t=i/sr;a[i]=a[i]+S(TP*110*t)*E(-t/.02)*.8;}fin(30,a);}
  fin(31,bpn(each(B(N(.12)),t=>{const env=(1-E(-t/.01))*E(-t/.04),r=rnd();return (saw(233,t)*.5+r*.6)*env;}),500,5000));
  fin(32,lpn(each(B(N(.03)),(t,i)=>rnd()*E(-i/sr/.002)),.4));
  {const f=1046.5;fin(33,each(B(N(.2)),t=>S(TP*f*t)*E(-t/.03)+.5*S(TP*f*5.4*t)*E(-t/.008)));}
  {const a=ks(.3,261.63,.45,.6);for(let i=0;i<a.length;i++)a[i]=a[i]*E(-i/sr/.07);fin(34,lpn(a,.5));}
  {const a=ks(.14,196,.5,.5);for(let i=0;i<a.length;i++){const t=i/sr;a[i]=a[i]*E(-t/.03)*.8+S(TP*130*t)*E(-t/.022)*.6;}fin(35,a);} // short and snappy: the body knocks, it does not ring
  fin(36,lpn(each(B(N(.14)),t=>{const r=rnd();return (r*.8+S(TP*220*t)*.9)*E(-t/.03)*Math.min(1,t/.001);}),.15));
  {const a=ks(.25,329.63,.5,.45);for(let i=0;i<a.length;i++){const t=i/sr;a[i]=a[i]*E(-t/.07)+.7*S(TP*(180*t+3*(1-E(-t/.02))))*E(-t/.05);}fin(37,a);}
  fin(38,lpn(each(B(N(.08)),t=>{const r=rnd();return r*E(-t/.012)+.8*S(TP*150*t)*E(-t/.03);}),.3));
  fin(39,lpn(each(B(N(.15)),t=>{const r=rnd();return S(TP*(55*t+.875*(1-E(-t/.025))))*E(-t/.05)+.3*r*E(-t/.004);}),.35));
  return bank;}
G.makeClicks=makeClicks;
