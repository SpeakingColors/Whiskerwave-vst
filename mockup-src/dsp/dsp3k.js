/* ================= Character and Retro Deck (v0.8) =================
   Character: one-knob tone shapers (our own curves): warm boost, three vintage colours, pad opener, lead and bass enhancers, widener, speaker cab.
   Retro Deck: cassette, VHS or vinyl: drift, wow, flutter, dropouts, age (darker, narrower, thinner), hiss, hum, crackle. Its random numbers come
   from its own xorshift so the mockup and the plugin play the very same crackles. */
const CHT=[ // per type: bands [type, freq, q, gain dB at amount 1], drive at amount 1, side gain at amount 1
  {b:[['ls',100,.7,6],['hs',9000,.7,-1.5]],d:.6,w:0},          // Warm Boost
  {b:[['ls',120,.7,3],['hs',6000,.7,-6]],d:.5,w:0},             // Vintage 1
  {b:[['peak',300,.8,3],['lp',9000,.7,0]],d:.8,w:0,lp:1},       // Vintage 2: the low pass closes with amount
  {b:[['hp',80,.7,0],['peak',1000,.9,4],['lp',7000,.7,0]],d:1.2,w:0,lp:1}, // Vintage 3
  {b:[['hs',8000,.7,8],['peak',300,.9,-3]],d:0,w:.5},           // Pad Opener
  {b:[['peak',2500,.8,6],['peak',250,.9,-3]],d:.4,w:0},          // Lead Enhancer
  {b:[['ls',60,.7,6],['peak',180,1,3]],d:.5,w:0},               // Bass Enhancer
  {b:[],d:0,w:1.5,hpS:1},                                       // Stereo Widener: lows stay mono
  {b:[['hp',90,.7,0],['peak',600,.9,-2],['peak',2000,1,3],['lp',5000,.7,0]],d:.5,w:-.6,lp:1}  // Speaker Cab
];
class FxChar{constructor(E){this.E=E;this.bq=[new BiS(),new BiS(),new BiS(),new BiS()];this.sh=new BiS();}
  proc(L,R,n,P){const sr=this.E.sr,T=CHT[P('type')|0]||CHT[0],a=P('amount'),tn=Math.pow(2,P('tune')),og=dbv(P('out'));
    for(let j=0;j<T.b.length;j++){const b=T.b[j];let f=b[1]*tn;if(T.lp&&b[0]==='lp')f=b[1]*Math.pow(2,-a*1.3)*tn;this.bq[j].set(b[0],f,b[2],b[3]*a,sr);}
    if(T.hpS)this.sh.set('hp',200*tn,.7,0,sr);
    const dr=1+T.d*a*3,dc=1/Math.tanh(dr*.25)*.25,sw=1+T.w*a,nb=T.b.length;
    for(let i=0;i<n;i++){let l=L[i],r=R[i];
      for(let j=0;j<nb;j++){l=this.bq[j].p(0,l);r=this.bq[j].p(1,r);}
      if(T.d>0&&a>0){l=Math.tanh(l*dr)*dc;r=Math.tanh(r*dr)*dc;}
      if(T.w!==0){const m=(l+r)*.5;let s=(l-r)*.5;if(T.hpS)s=this.sh.p(0,s);s*=sw;l=m+s;r=m-s;}
      L[i]=l*og;R[i]=r*og;}}}
fx('charfx','Character','Tone','Character: one knob tone shapers. Pick a type and turn Amount: warm low end, vintage colour, open airy pads, forward leads, bigger bass, a wider image or a speaker cabinet.',[
 ['type','Type',0,0,0,{list:['Warm Boost','Vintage 1','Vintage 2','Vintage 3','Pad Opener','Lead Enhancer','Bass Enhancer','Stereo Widener','Speaker Cab'],tip:'Warm Boost: fuller lows, softly driven. Vintage 1 to 3: older and darker step by step. Pad Opener: air and width. Lead Enhancer: presence. Bass Enhancer: weight. Stereo Widener: wider, lows stay mono. Speaker Cab: a small speaker box.'}],
 ['amount','Amount',0,1,.5,{tip:'How strong the character is.'}],
 ['tune','Tune',-1,1,0,{tip:'Moves all the tone points up or down by up to an octave.'}],
 ['out','Output',-12,12,0,{u:' dB',tip:'Output level.'}]
],FxChar,1);

function xs32(s){let x=s[0];x^=x<<13;x>>>=0;x^=x>>>17;x^=x<<5;x>>>=0;s[0]=x;return x/4294967296;} // 0..1, identical in the C++ twin
class FxDeck{constructor(E){this.E=E;const m=Math.floor(E.sr*.05)+16;this.d=[new Delay(m),new Delay(m)];this.ad=[new Delay(m),new Delay(m)];this.lp=[new BiS(),new BiS()];this.hp=[new BiS(),new BiS()];
    this.rs=new Uint32Array([2463534242]);this.t=0;this.dw=0;this.dz=0;this.dg=1;this.dt=1;this.dl=0;this.ck=[0,0];this.hs=[0,0];this.rb=[0,0];this.base=64;}
  proc(L,R,n,P){const sr=this.E.sr,md=P('mode')|0,age=P('age'),drift=P('drift'),wow=P('wow'),fl=P('flutter'),drop=P('drop'),nz=P('noise'),cr=P('crackle');
    for(let c=0;c<2;c++){this.lp[c].set('lp',18000*Math.pow(2,-age*2.3),.6,0,sr);this.hp[c].set('hp',20*Math.pow(2,age*2.6),.6,0,sr);}
    const base=Math.round(sr*.01);this.base=base;const dd=drift*sr*.0025,wd=wow*sr*.0016,fd=fl*sr*.00016,nw=1-.7*age,rs=this.rs,dg=md===1?1.6:md===0?1.25:1,dgc=1/Math.tanh(dg*.3)*.3;
    const crp=cr*cr*(md===2?.0016:.0004),drp=drop*.6/sr,hiss=nz*(md===2?.004:.012),hum=md===1?nz*.004:0,rum=md===2?nz*.03:0;
    for(let i=0;i<n;i++){const r1=xs32(rs),r2=xs32(rs),r3=xs32(rs),r4=xs32(rs),r5=xs32(rs);
      this.dw=(this.dw+(r1*2-1)*.02)*.9995;this.dz+=.0004*(this.dw-this.dz);
      const tt=this.t/sr;const mod=dd*this.dz*4+wd*Math.sin(TAU*.55*tt)+fd*(Math.sin(TAU*6.7*tt)+.4*Math.sin(TAU*13.1*tt+1));this.t++;if(this.t>=sr*1000)this.t=0;
      if(this.dl>0){this.dl--;if(this.dl===0)this.dt=1;}else if(r2<drp){this.dt=.3+.3*r3;this.dl=Math.round(sr*(.04+.08*r3));}
      this.dg+=.004*(this.dt-this.dg);
      let ck=0;if(r3<crp)ck=(r4*2-1)*.35*cr;
      const ph=TAU*59.94*tt,hm=hum*(Math.sin(ph)+.5*Math.sin(3*ph));
      for(let c=0;c<2;c++){const X=c?R:L;let y=X[i];
        y=Math.tanh(y*dg)*dgc;
        y=this.hp[c].p(c,this.lp[c].p(c,y));
        const w=c?r5:r4;const hn=(w*2-1);this.hs[c]+=.5*(hn-this.hs[c]);y+=(hn-this.hs[c])*hiss*2+hm;
        if(rum>0){this.rb[c]+=.002*(hn-this.rb[c]);y+=this.rb[c]*rum;}
        this.ck[c]+=.6*(ck-this.ck[c]);y+=this.ck[c];
        this.d[c].write(y*this.dg);}
      let l=this.d[0].read(base+mod-1),r=this.d[1].read(base+mod*1.01-1);const m=(l+r)*.5,s=(l-r)*.5*nw;L[i]=m+s;R[i]=m-s;}}
  alignDry(L,R,n){const b=this.base;for(let i=0;i<n;i++){this.ad[0].write(L[i]);this.ad[1].write(R[i]);L[i]=this.ad[0].read(b-1);R[i]=this.ad[1].read(b-1);}}}
fx('deck','Retro Deck','Tone','Retro Deck: a worn cassette, VHS tape or vinyl record. Slow pitch drift, wow and flutter, dropouts, age (darker, narrower, thinner), plus hiss, hum or crackle. The vaporwave and lo-fi box.',[
 ['mode','Machine',0,0,0,{list:['Cassette','VHS','Vinyl'],tip:'Cassette: warm, hissy. VHS: softer highs, more drive, a little hum. Vinyl: crackle and rumble instead of hiss.'}],
 ['age','Age',0,1,.4,{tip:'Older is darker, thinner and narrower in stereo.'}],
 ['drift','Drift',0,1,.3,{tip:'Slow random pitch drift, like a stretched tape.'}],
 ['wow','Wow',0,1,.2,{tip:'Slow regular pitch wobble, like an off-centre record or an uneven reel.'}],
 ['flutter','Flutter',0,1,.15,{tip:'Fast pitch shake of a worn tape path.'}],
 ['drop','Dropouts',0,1,0,{tip:'Short level dips now and then, like worn spots on the tape.'}],
 ['noise','Noise',0,1,.2,{tip:'Tape hiss (Cassette), hiss and hum (VHS) or surface rumble (Vinyl).'}],
 ['crackle','Crackle',0,1,.2,{tip:'Clicks and pops. Strongest in Vinyl mode.'}]
],FxDeck,1);
