/* part 3i: Purrr Voice Channel module (tube preamp, EQ, compressor of our Purrr Voice Channel plugin) */
const VC_TUBES=['Kit Cat 12AU7','Tabby Tom 12AU7 aged','Tuxedo 12AT7','Old Tux 12AT7 aged','Gold Cat 12AX7','Meowlard 12AX7','Bengal 12AX7','Black Cat 12AX7','Snowy 12AX7','Alley Cat 12AX7 aged'],VC_IDS=['au7','au7a','at7','at7a','ax7','mw','tsol','jj','sov','ax7a'];
const VC_BASE={gpos:20,pad:false,imp:1200,ph:false,lc:false,tvolt:'normal',tcol:50,tvoice:100,tvar:30,tnoise:false,tube:'ax7',eqpos:'pre',eqbyp:false,
  lg:0,lf:150,lq:.7,m1g:0,m1f:400,m1q:.9,m2g:0,m2f:3500,m2q:.9,hg:0,hf:15000,hq:.7,thr:-20,ratio:1,att:10,rel:400,arel:false,itrim:0,makeup:0,amk:false,knee:6,schp:80,mix:100,link:100,lim:false,
  ds:0,dsf:6000,dsthr:-32,dsw:false,dsl:false,eon:false,emode:'exp',ethr:-80,erat:1.5,erange:60,eatt:1,ehold:0,erel:40,ehys:4,elook:false,ekhp:80,eklp:20000,out:0,byp:false,match:false,delta:false,mono:false,
  hpon:false,hpf:80,hps:1,lpon:false,lpf:12000,lps:1};
class FxPurrVC{constructor(E){this.E=E;this.d=G.VoiceDSP(E.sr);VC_IDS.forEach(id=>this.d.xfer(id,1,0)); /* build every tube table first, like the C++ engine */ this.ei=0;this.eo=0;this.ag=1;this.key='';this.oL=new Float32Array(4096);this.oR=new Float32Array(4096);}
  proc(L,R,n,P){const t=Object.assign({},VC_BASE,{tube:VC_IDS[P('tube')|0],gpos:P('gain'),tcol:P('colour'),tvoice:P('voicing'),tvar:P('variation'),tvolt:P('volt')?'high':'normal',
      lg:P('low'),m1g:P('lmid'),m2g:P('hmid'),hg:P('high'),thr:P('thr'),ratio:P('ratio'),out:P('out')-(P('match')?0:0.6*P('gain'))}),k=JSON.stringify(t);
    if(k!==this.key){this.key=k;this.d.set(t);}
    if(this.oL.length<n){this.oL=new Float32Array(n);this.oR=new Float32Array(n);}
    const oL=this.oL.subarray(0,n),oR=this.oR.subarray(0,n);this.d.process(L,R,oL,oR,n);
    if(P('match')){if(!this.st){this.st=1;this.ag=Math.pow(10,-.03*P('gain'));}const k=1-Math.exp(-1/(this.E.sr*.3));let ei=this.ei,eo=this.eo,ag=this.ag; // level match: the output follows the input loudness (slow RMS), so Gain adds tube and not level
      for(let i=0;i<n;i++){ei+=k*((L[i]*L[i]+R[i]*R[i])*.5-ei);eo+=k*((oL[i]*oL[i]+oR[i]*oR[i])*.5-eo);const tg=eo>1e-9?Math.min(4,Math.max(.25,Math.sqrt((ei+1e-9)/eo))):1;ag+=(tg-ag)*.0005;L[i]=oL[i]*ag;R[i]=oR[i]*ag;}
      this.ei=ei;this.eo=eo;this.ag=ag;}
    else{L.set(oL);R.set(oR);}}}
fx('purrvc','Purrr Voice Channel','Tone','The tube channel of our Purrr Voice Channel plugin: ten tubes, Gain drives the tube harder, Colour and Voicing shape it, a four band EQ and a compressor. The output follows the gain down so cranking it adds tube, not level.',[
 ['tube','Tube',0,0,4,{list:VC_TUBES,tip:'Which tube: 12AU7 is clean and soft, 12AT7 in between, 12AX7 has the most gain and grit. Aged ones are darker and looser.'}],
 ['gain','Gain',0,100,20,{tip:'Drive into the tube (0 to +60 dB, the output is turned down to match). More is warmer, then saturated, then distorted.'}],
 ['colour','Colour',0,100,50,{u:' %',tip:'Extra tube colour, from angelic to nasty.'}],['voicing','Voicing',0,300,100,{u:' %',tip:'Strength of the tube voicing: above 100 % adds presence, bite, body, air and width.'}],
 ['variation','Variation',0,100,30,{u:' %',tip:'How different the tubes are from each other: higher makes every tube more itself.'}],['volt','Voltage',0,0,0,{list:['Normal','High'],tip:'High voltage: cleaner and more headroom.'}],
 ['low','Low',-15,15,0,{u:' dB',tip:'Low shelf at 150 Hz.'}],['lmid','Low mid',-15,15,0,{u:' dB',tip:'Bell at 400 Hz.'}],['hmid','High mid',-15,15,0,{u:' dB',tip:'Bell at 3.5 kHz.'}],['high','High',-15,15,0,{u:' dB',tip:'High shelf at 15 kHz.'}],
 ['thr','Comp threshold',-60,0,-20,{u:' dB',tip:'Level where the compressor starts.'}],['ratio','Comp ratio',1,20,1,{k:'exp',tip:'1 is off. 2 to 4 glues, higher squashes.'}],
 ['match','Level match',0,0,1,{list:['Off','On'],tip:'On: the output keeps the loudness of the input, so Gain, Colour and Voicing change the tone, not the level (Output still sets the final level). Off: the output is only turned down by the gain.'}],
 ['out','Output',-24,12,0,{u:' dB',tip:'Output level.'}]
],FxPurrVC,1);
