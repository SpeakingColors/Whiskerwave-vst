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
