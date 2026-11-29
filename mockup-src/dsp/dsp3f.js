/* ================= Widener: six ways to make a sound wider ================= */
class FxWider{constructor(E){this.E=E;const sr=E.sr,k=Math.max(1,sr/44100);this.dm=new Delay(Math.floor(sr*.07));this.dr=new Delay(Math.floor(sr*.07));
    this.ap=[0,1,2,3,4,5].map(()=>new AP1(Math.floor(1024*k)));this.al=[0,1,2,3].map(()=>new AP1(Math.floor(512*k)));this.ar=[0,1,2,3].map(()=>new AP1(Math.floor(512*k)));
    this.hp=new BiS();this.sh=new BiS();this.ph=0;this.vb=[1];this.cm=0;this.cx=0;}
  proc(L,R,n,P){const sr=this.E.sr,mode=P('mode'),w=P('width'),a=P('amt'),t=Math.max(2,P('size')*.001*sr),bm=P('bass'),k=sr/44100;
    if(bm>25)this.hp.set('hp',bm,.7071,0,sr);this.sh.set('hp',180,.7071,0,sr);
    const AD=[113,167,229,307,401,521],DL=[23,37,53,71],DR=[29,43,61,83],inc=.35/sr,g5=.6*a;
    for(let i=0;i<n;i++){let l=L[i],r=R[i],m=(l+r)*.5,s=(l-r)*.5;
      if(mode===1){this.dm.write(m);s+=a*this.sh.p(0,this.dm.read(t));}
      else if(mode===2){this.dr.write(r);const y=this.dr.read(t);r+=(y-r)*a;m=(l+r)*.5;s=(l-r)*.5;}
      else if(mode===3){this.ph+=inc;if(this.ph>=1)this.ph-=1;const lf=Math.sin(TAU*this.ph);this.dm.write(m);const d1=this.dm.read(t*(1+.18*lf)),d2=this.dm.read(t*1.31*(1-.18*lf));m+=a*.35*(d1+d2);s+=a*.6*(d1-d2);}
      else if(mode===4){let y=m;for(let q=0;q<6;q++)y=this.ap[q].p(y,Math.floor(AD[q]*k),.55);s+=a*this.sh.p(0,y);}
      else if(mode===5&&a>0){for(let q=0;q<4;q++){l=this.al[q].p(l,Math.floor(DL[q]*k),g5);r=this.ar[q].p(r,Math.floor(DR[q]*k),-g5);}m=(l+r)*.5;s=(l-r)*.5;}
      if(bm>25)s=this.hp.p(1,s);s*=w;l=m+s;r=m-s;this.cm+=(l*l+r*r-this.cm)*.0005;this.cx+=(l*r-this.cx)*.0005;L[i]=l;R[i]=r;}
    this.vb[0]=this.cm>1e-9?Math.max(-1,Math.min(1,2*this.cx/this.cm)):1;}}
fx('wider','Widener','Space','Six ways to widen a sound: plain width, a mono safe widener, Haas delay, a doubler, stereoize and disperse. The display shows how well it folds to mono.',[
 ['mode','Mode',0,0,1,{list:['Simple','Mono safe','Haas','Doubler','Stereoize','Disperse'],tip:'Simple only scales the stereo part that is already there. Mono safe adds new sides that cancel completely in mono. Haas delays one side (wide, but check mono). Doubler adds two moving copies. Stereoize smears the centre into the sides, mono safe. Disperse smears left and right differently.'}],
 ['width','Width',0,2,1,{tip:'Level of the sides after the mode did its work. 0 is mono, 1 is as is, 2 is extra wide.'}],
 ['amt','Amount',0,1,.5,{tip:'How much new width the mode adds. It does nothing in Simple mode.'}],
 ['size','Size',1,40,12,{k:'exp',u:' ms',tip:'Delay used by Mono safe, Haas and Doubler. Short is tight and phasey, long is wide and loose.'}],
 ['bass','Bass mono',20,500,120,{k:'exp',u:' Hz',tip:'Keeps everything below this in the centre so the low end stays solid. 20 Hz is off.'}]
],FxWider,1);

/* ================= Multiband Widener: width per band, stereoize and mid/side drive ================= */
class FxMbw{constructor(E){this.E=E;const k=Math.max(1,E.sr/44100);this.x=new XSplit(3);this.xd=new XSplit(3);this.bb=mbBufs(3);this.bd=mbBufs(3);this.f=[150,2500];
    this.ap=[0,1].map(()=>[0,1,2,3,4,5].map(()=>new AP1(Math.floor(1024*k))));this.os=new OS4();this.od=new OS4();this.vb=[0,0,0];this.em=[0,0,0];this.es=[0,0,0];}
  proc(L,R,n,P){const sr=this.E.sr,k=sr/44100;this.f=[P('x1'),P('x2')];this.x.set(this.f,sr);this.x.split(L,R,n,this.bb);
    const W=[P('wl'),P('wm'),P('wh')],st=P('st'),sd=P('sd'),md=P('md'),og=dbv(P('out')),AD=[[113,167,229,307,401,521],[97,149,211,283,379,499]],sg=1+sd*5,mg=1+md*5,sc=Math.pow(sg,-.6),mc=Math.pow(mg,-.6);
    const fm=(x,d)=>d>0?Math.tanh(x*mg)*mc:x,fs=(x,d)=>d>0?Math.tanh(x*sg)*sc:x;this.os.prep(sr);
    for(let i=0;i<n;i++){let M=0,S=0;
      for(let b=0;b<3;b++){const l=this.bb[b].l[i],r=this.bb[b].r[i],m=(l+r)*.5;let s=(l-r)*.5;
        if(b>0&&st>0){let y=m;const A=this.ap[b-1],D=AD[b-1];for(let q=0;q<6;q++)y=A[q].p(y,Math.floor(D[q]*k),.55);s+=st*(b===1?.6:1)*y;}
        s*=W[b];this.em[b]+=(m*m-this.em[b])*.0005;this.es[b]+=(s*s-this.es[b])*.0005;M+=m;S+=s;}
      M=this.os.p(0,M,fm,md,0);S=this.os.p(1,S,fs,sd,0);L[i]=(M+S)*og;R[i]=(M-S)*og;}
    for(let b=0;b<3;b++)this.vb[b]=this.em[b]>1e-10?Math.min(2,Math.sqrt(this.es[b]/this.em[b])):0;}
  alignDry(L,R,n){this.xd.set(this.f,this.E.sr);this.xd.split(L,R,n,this.bd);this.od.prep(this.E.sr);const id=x=>x;
    for(let i=0;i<n;i++){L[i]=this.od.p(0,this.bd[0].l[i]+this.bd[1].l[i]+this.bd[2].l[i],id,0,0);R[i]=this.od.p(1,this.bd[0].r[i]+this.bd[1].r[i]+this.bd[2].r[i],id,0,0);}}}
fx('mbw','Multiband Widener','Space','Stereo width per band: keep the lows mono, leave the mids, open the highs. Stereoize makes width where there is none, and stays mono safe. Mid and side drive add density.',[
 ['x1','Low split',40,1000,150,{k:'exp',u:' Hz',tip:'Border between the low and mid band. Below it the Low width applies: 0 makes the bass mono.'}],
 ['x2','High split',500,12000,2500,{k:'exp',u:' Hz',tip:'Border between the mid and high band.'}],
 ['wl','Low width',0,2,0,{tip:'Stereo width of the low band. 0 is mono (the safe choice for bass), 1 is as is.'}],
 ['wm','Mid width',0,2,1,{tip:'Stereo width of the mid band. 1 is as is.'}],
 ['wh','High width',0,2,1.3,{tip:'Stereo width of the high band. Above 1 opens the top.'}],
 ['st','Stereoize',0,1,0,{tip:'Makes new sides from the centre of the mid and high bands, for sounds that are mono to begin with. It cancels in mono, so nothing is lost there.'}],
 ['md','Mid drive',0,1,0,{tip:'Soft saturation on the centre: denser and more forward. Oversampled.'}],
 ['sd','Side drive',0,1,0,{tip:'Soft saturation on the sides: the width gets thicker and louder. Oversampled.'}],
 ['out','Output',-24,12,0,{u:' dB',tip:'Output level.'}]
],FxMbw,1);
