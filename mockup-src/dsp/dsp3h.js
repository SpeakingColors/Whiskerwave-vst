/* ================= Step Delay: a delay whose echoes run through two effect slots, each driven by its own eight steps =================
   Our own design. Each slot is one effect (gain, pan, filters, ring mod, crusher, drive, flanger); its eight steps set how strong it is, one
   step after the other in time with the song. A slot sits after the delay (every echo is treated once) or inside the loop (every repeat is
   treated again). Stack several Step Delays in the rack, or put them in a Band Split, for layers. */
const SDT=['Off','Gain','Pan','Low pass','High pass','Band pass','Ring mod','Crush','Drive','Flanger'],SDM=['Forward','Reverse','Ping-pong','Random'];
class FxStepDelay{constructor(E){this.E=E;const sr=E.sr,m=Math.floor(sr*4)+16;this.dl=[new Delay(m),new Delay(m)];this.t=0;this.init=false;this.hp=[new BiS(),new BiS()];this.lp=[new BiS(),new BiS()];this.vb=[0,0,0,0];
    this.sl=[0,1].map(()=>({cur:0,f:new BiS(),ph:0,cn:0,hl:0,hr:0,st:[{v:0,F:0},{v:0,F:0}],fl:[new Delay(Math.floor(sr*.02)+16),new Delay(Math.floor(sr*.02)+16)],fd:0,idx:0,ty:-1,stp:new Float64Array(8)}));}
  slot(s,ty,u,amt,l,r,i,sr,o){ // one sample of one slot: u is the smoothed step value (0 to 1), amt the depth
    if(ty===1){const g=1-amt+amt*u;o[0]=l*g;o[1]=r*g;return;}
    if(ty===2){const p=(u*2-1)*amt,a=(p*.5+.5)*PI/2;o[0]=l*Math.cos(a)*1.414;o[1]=r*Math.sin(a)*1.414;return;}
    if(ty>=3&&ty<=5){if((i&15)===0){if(ty===3)s.f.set('lp',Math.exp(5.2983+(1-amt+amt*u)*4.4998),1.2,0,sr);else if(ty===4)s.f.set('hp',Math.exp(3.6889+amt*u*5.0106),1.2,0,sr);else s.f.set('bp',Math.exp(5.2983+u*3.4012),2,0,sr);}
      const a=s.f.p(0,l),b=s.f.p(1,r);if(ty===5){o[0]=l+(a-l)*amt;o[1]=r+(b-r)*amt;}else{o[0]=a;o[1]=b;}return;}
    if(ty===6){s.ph+=30*Math.pow(2,u*7)/sr;if(s.ph>=1)s.ph-=1;const m=1-amt+amt*Math.sin(TAU*s.ph);o[0]=l*m;o[1]=r*m;return;}
    if(ty===7){const N=1+u*amt*40;s.cn+=1;if(s.cn>=N){s.cn-=N;s.hl=l;s.hr=r;}o[0]=s.hl;o[1]=s.hr;return;}
    if(ty===8){const g=1+u*amt*20,c=Math.pow(g,-.5),T=tanhTab();o[0]=T.p(s.st[0],l*g)*c;o[1]=T.p(s.st[1],r*g)*c;return;}
    if(ty===9){const tg=(.3+u*6)*.001*sr;s.fd+=(tg-s.fd)*.002;s.fl[0].write(l);s.fl[1].write(r);const k=1/(1+amt*.5);o[0]=(l+amt*s.fl[0].read(s.fd))*k;o[1]=(r+amt*s.fl[1].read(s.fd))*k;return;}
    o[0]=l;o[1]=r;}
  proc(L,R,n,P){const E=this.E,sr=E.sr,beat=60000/E.pv.bpm,tg=clamp(beat*SD(P('time'))*sr*.001,8,sr*3.9),fb=Math.min(.95,P('fb')),pp=P('pp');if(!this.init){this.t=tg;this.init=true;}
    for(let c=0;c<2;c++){this.hp[c].set('hp',P('lc'),.7071,0,sr);this.lp[c].set('lp',P('hc'),.7071,0,sr);}
    const S=this.sl,K=['a','b'],ty=[0,0],amt=[0,0],pre=[0,0],kg=[0,0],adv=[0,0],pos=[0,0],md=[0,0],o=[0,0];
    for(let k=0;k<2;k++){const s=S[k],q=K[k];ty[k]=P(q+'t');amt[k]=P(q+'amt');pre[k]=P(q+'pre');md[k]=P(q+'md');const sp=SD(P(q+'sp'));adv[k]=E.pv.bpm/60/sr/sp;pos[k]=E.beat/sp;kg[k]=1-Math.exp(-1/(sr*Math.max(.0005,P(q+'gl')*.25)));
      for(let j=0;j<8;j++)s.stp[j]=P(q+(j+1));if(ty[k]!==s.ty){s.ty=ty[k];s.f.s.fill(0);s.cn=0;s.st[0].v=s.st[0].F=s.st[1].v=s.st[1].F=0;}}
    for(let i=0;i<n;i++){this.t+=(tg-this.t)*.0012;
      for(let k=0;k<2;k++){const s=S[k],nn=Math.floor(pos[k]);let ix;if(md[k]===0)ix=((nn%8)+8)%8;else if(md[k]===1)ix=7-((nn%8)+8)%8;else if(md[k]===2){const m=((nn%14)+14)%14;ix=m<8?m:14-m;}else ix=((Math.imul(nn|0,-1640531535)>>>0)>>>13)%8;
        s.idx=ix;s.cur+=(s.stp[ix]-s.cur)*kg[k];pos[k]+=adv[k];}
      let yl=this.dl[0].read(this.t-1),yr=this.dl[1].read(this.t-1);
      for(let k=0;k<2;k++)if(ty[k]>0&&pre[k]===1){this.slot(S[k],ty[k],S[k].cur,amt[k],yl,yr,i,sr,o);yl=o[0];yr=o[1];}
      const fl=this.lp[0].p(0,this.hp[0].p(0,yl)),fr=this.lp[1].p(0,this.hp[1].p(0,yr)),il=L[i]*(1-pp)+(L[i]+R[i])*.5*pp,ir=R[i]*(1-pp);
      this.dl[0].write(clamp(il+fb*(fl*(1-pp)+fr*pp),-4,4));this.dl[1].write(clamp(ir+fb*(fr*(1-pp)+fl*pp),-4,4));
      for(let k=0;k<2;k++)if(ty[k]>0&&pre[k]===0){this.slot(S[k],ty[k],S[k].cur,amt[k],yl,yr,i,sr,o);yl=o[0];yr=o[1];}
      L[i]=yl;R[i]=yr;}
    this.vb[0]=S[0].idx;this.vb[1]=S[1].idx;this.vb[2]=S[0].cur;this.vb[3]=S[1].cur;}}
{const ps=[['time','Time',0,0,3,{list:SYNCN,tip:'Delay time in note values.'}],['fb','Feedback',0,.95,.45,{tip:'How much of each echo goes round again.'}],['pp','Ping-pong',0,1,1,{tip:'0: left stays left and right stays right. 1: the echoes bounce from side to side.'}],
  ['lc','Low cut',20,2000,150,{k:'exp',u:' Hz',tip:'Removes lows from the repeats, every time round.'}],['hc','High cut',500,20000,8000,{k:'exp',u:' Hz',tip:'Removes highs from the repeats, every time round.'}]];
 const DEF={a:[5,[0,.14,.28,.42,.57,.71,.85,1]],b:[0,[1,.5,1,.5,1,.5,1,.5]]};
 for(const k of ['a','b']){const nm='Slot '+k.toUpperCase();
  ps.push([k+'t',nm+' effect',0,0,DEF[k][0],{list:SDT,tip:nm+': what the steps drive. Gain: level of the echoes. Pan: left to right. Low, high and band pass: the cutoff. Ring mod: its pitch. Crush: sample rate. Drive: how hard. Flanger: its delay.'}],
   [k+'amt',nm+' depth',0,1,1,{tip:nm+': how far the steps move the effect.'}],[k+'sp',nm+' step',0,0,3,{list:SYNCN,tip:nm+': length of one step. Set it to the delay time and every echo gets its own step.'}],
   [k+'md',nm+' order',0,0,0,{list:SDM,tip:nm+': the order the eight steps are played in.'}],[k+'gl',nm+' glide',0,1,.2,{tip:nm+': 0 jumps from step to step, higher slides between them.'}],
   [k+'pre',nm+' place',0,0,0,{list:['After the delay','Inside the loop'],tip:nm+': after the delay every echo is treated once. Inside the loop every repeat is treated again, so the effect builds up.'}]);
  for(let j=1;j<=8;j++)ps.push([k+j,nm+' step '+j,0,1,DEF[k][1][j-1],{tip:nm+', step '+j+'. Drag the bars in the display.'}]);}
 fx('sdelay','Step Delay','Space','A delay whose echoes run through two effect slots. Each slot has eight steps that move its effect in time with the song: filtered, panned, gated, crushed or ring modulated echoes that change from repeat to repeat.',ps,FxStepDelay,.35);}

/* ================= Thickener: an opto leveller with weight, density and silk =================
   Our own design, from the SupurrSaw opto leveller (soft knee about 3:1, a fast and a slow release so long notes are let go slowly).
   Around it: Weight (a little tube or transformer saturation, ADAA so it stays clean), Density (parallel compression that lifts the quiet
   part of each note), Body (a broad low-mid lift) and Silk (softens the very top). The sound stays itself, only fuller and more solid. */
class FxThick{constructor(E){this.E=E;this.env=0;this.of=0;this.os=0;this.pe=0;this.pg=1;this.st=[{v:0,F:0},{v:0,F:0}];this.dc=[0,0];this.body=[new BiS(),new BiS()];this.silk=[new BiS(),new BiS()];this.vb=[0,0];this.key='';}
  proc(L,R,n,P){const sr=this.E.sr,amt=P('amount'),rel=P('rel'),ch=P('char'),wt=P('weight'),den=P('density'),bd=P('body'),sk=P('silk'),og=dbv(P('out')),T=tanhTab();
    const key=bd.toFixed(3)+'|'+sk.toFixed(3)+'|'+sr;if(key!==this.key){this.key=key;for(let c=0;c<2;c++){this.body[c].set('peak',220,.6,bd,sr);this.silk[c].set('lp',22000-sk*13000,.6,0,sr);}}
    const c=(t)=>1-Math.exp(-1/(sr*t)),ca=c(.010),cr=c(.040),cfa=c(.010),cfr=c(.060*rel),csa=c(.300),csr=c(1.5*rel),cpa=c(.005),cpr=c(.12),cdc=c(2);
    const Th=-4-26*amt,kn=12,mk=.45*(-Th)*(2/3),bias=ch===1?.25:0,drv=1+wt*(ch===2?2.4:1.8),dn=1/Math.sqrt(drv),T0=bias?Math.tanh(bias):0;let grs=0;
    for(let i=0;i<n;i++){let l=L[i],r=R[i];
      if(amt>0){const pk=Math.max(Math.abs(l),Math.abs(r));this.env+=(pk>this.env?ca:cr)*(pk-this.env);const db=20*Math.log10(Math.max(this.env,1e-9)),ov=db-Th;let gr;
        if(ov<=-kn/2)gr=0;else if(ov>=kn/2)gr=ov*(2/3);else{const x=ov+kn/2;gr=(2/3)*x*x/(2*kn);}
        this.of+=(gr>this.of?cfa:cfr)*(gr-this.of);this.os+=(gr>this.os?csa:csr)*(gr-this.os);const g=dbv(-Math.max(this.of,.8*this.os)+mk);l*=g;r*=g;grs=Math.max(grs,Math.max(this.of,.8*this.os));}
      if(den>0){const pk=Math.max(Math.abs(l),Math.abs(r));this.pe+=(pk>this.pe?cpa:cpr)*(pk-this.pe);const lv=20*Math.log10(Math.max(this.pe,1e-9)),tg=Math.min(12,Math.max(0,(-18-lv)*.6)),pg=dbv(tg);this.pg+=(pg-this.pg)*.002;const k=den*.5;l=l*(1-k)+l*this.pg*k;r=r*(1-k)+r*this.pg*k;}
      if(wt>0&&ch>0){let yl=(T.p(this.st[0],l*drv+bias)-T0)*dn,yr=(T.p(this.st[1],r*drv+bias)-T0)*dn;this.dc[0]+=cdc*(yl-this.dc[0]);this.dc[1]+=cdc*(yr-this.dc[1]);yl-=this.dc[0];yr-=this.dc[1];const m=Math.min(1,wt*1.2);l+=(yl-l)*m;r+=(yr-r)*m;}
      if(bd!==0){l=this.body[0].p(0,l);r=this.body[1].p(0,r);}
      if(sk>0){l=this.silk[0].p(0,l);r=this.silk[1].p(0,r);}
      L[i]=l*og;R[i]=r*og;}
    this.gr=-grs;this.vb[0]=grs;this.vb[1]=20*Math.log10(Math.max(this.pg,1e-9));}}
fx('thick','Thickener','Dynamics','Makes a sound fuller and more solid while it stays itself: an opto style leveller with a slow, smooth release, plus weight, density, body and silk. Turn it off for the open, transparent sound.',[
 ['amount','Level',0,1,.45,{tip:'How hard the opto leveller works. It evens out each note with a soft knee, so the sound gets steadier and heavier. Make-up gain is automatic.'}],
 ['rel','Release',.3,3,1.2,{tip:'How slowly it lets go. Higher is slower: smoother and thicker. Lower is snappier.'}],
 ['char','Character',0,0,1,{list:['Clean','Tube','Transformer'],tip:'Colour of the weight. Clean: no saturation. Tube: soft even harmonics, warm. Transformer: soft odd harmonics, firmer and darker.'}],
 ['weight','Weight',0,1,.35,{tip:'How much of the character saturation is added. Small amounts give mass without sounding distorted.'}],
 ['density','Density',0,1,.3,{tip:'Lifts the quiet part of every note (parallel compression), so the sound is less see-through.'}],
 ['body','Body',-3,6,1.5,{u:' dB',tip:'A broad lift around 220 Hz for more chest. Keep it low on bass sounds.'}],
 ['silk','Silk',0,1,.2,{tip:'Softens the very top so the extra density never gets harsh.'}],
 ['out','Output',-12,12,0,{u:' dB',tip:'Output level.'}]
],FxThick,1);
