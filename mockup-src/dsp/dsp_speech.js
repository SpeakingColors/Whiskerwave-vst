/* ---- Speech: a text to speech oscillator (Algorithm 'Speech'). Type words, every key says them at its own pitch.
   Our own formant synthesiser (Klatt style cascade of five resonators plus a parallel noise branch) and our own
   letter to sound rules (in the style of the classic public NRL rules, written fresh) with a small word list.
   Shape = speed (half to double), Mod = voice size (low and big to small and high).
   Plays: Whole text on every key, a Word per key, or a Syllable per key (sing lyrics one note at a time).
   While the key is held the last vowel of the part is held (so it sings), the rest comes on release. */
/* internal phonemes: F1 F2 F3 B1 B2 B3 AV AH AF FF FB dur(ms) tr(ms) flags (1 vowel, 2 take formants from the next sound) */
const SP_PH={
 PAU:[500,1500,2500,60,90,150,0,0,0,4000,2000,70,10,2],
 IY:[290,2250,3000,60,90,150,1,0,0,0,1,120,30,1],IH:[400,1920,2560,60,90,150,1,0,0,0,1,90,30,1],EH:[530,1840,2480,60,90,150,1,0,0,0,1,110,30,1],
 AE:[660,1720,2410,60,90,150,1,0,0,0,1,140,30,1],AA:[730,1090,2440,60,90,150,1,0,0,0,1,140,30,1],AH:[620,1220,2550,60,90,150,1,0,0,0,1,100,30,1],
 AO:[570,840,2410,60,90,150,1,0,0,0,1,130,30,1],UH:[450,1030,2380,60,90,150,1,0,0,0,1,90,30,1],UW:[300,870,2240,60,90,150,1,0,0,0,1,120,30,1],
 ER:[490,1350,1690,60,90,150,1,0,0,0,1,130,30,1],AX:[500,1500,2500,60,90,150,1,0,0,0,1,60,25,1],
 IX:[300,2200,2950,60,90,150,1,0,0,0,1,70,40,0],UX:[330,900,2300,60,90,150,1,0,0,0,1,70,40,0],
 M:[280,900,2200,100,120,150,.55,0,0,0,1,70,15,0],N:[280,1700,2600,100,120,150,.55,0,0,0,1,70,15,0],NG:[280,2300,2750,100,120,150,.55,0,0,0,1,80,15,0],
 L:[360,1300,2900,80,90,150,.8,0,0,0,1,70,25,0],R:[420,1300,1600,80,90,150,.8,0,0,0,1,70,30,0],W:[290,610,2150,80,90,150,.8,0,0,0,1,60,35,0],Y:[260,2070,3020,80,90,150,.8,0,0,0,1,60,35,0],
 HH:[500,1500,2500,60,90,150,0,.8,0,4000,2000,60,20,2],
 F:[340,1100,2080,60,90,150,0,0,.35,7000,3000,90,15,0],TH:[320,1290,2540,60,90,150,0,0,.3,6000,3500,90,15,0],S:[320,1390,2530,60,90,150,0,0,.7,5500,1500,100,15,0],SH:[300,1840,2750,60,90,150,0,0,.75,2800,1200,100,15,0],
 V:[220,1100,2080,60,90,150,.4,0,.25,7000,3000,60,15,0],DH:[270,1290,2540,60,90,150,.45,0,.2,6000,3500,50,15,0],Z:[240,1390,2530,60,90,150,.4,0,.5,5500,1500,75,15,0],ZH:[300,1840,2750,60,90,150,.4,0,.5,2800,1200,75,15,0],
 SHs:[300,1840,2750,60,90,150,0,0,.75,2800,1200,60,10,0],ZHs:[300,1840,2750,60,90,150,.4,0,.5,2800,1200,50,10,0],
 PC:[400,1100,2400,60,90,150,0,0,0,0,1,60,5,2],TC:[400,1600,2600,60,90,150,0,0,0,0,1,55,5,2],KC:[400,1800,2400,60,90,150,0,0,0,0,1,60,5,2],
 PB:[400,1100,2400,60,90,150,0,.3,.4,1200,2000,15,3,2],TB:[400,1600,2600,60,90,150,0,.3,.7,4500,2500,15,3,2],KB:[400,1800,2400,60,90,150,0,.3,.6,2500,1200,25,3,2],
 ASP:[500,1500,2500,60,90,150,0,.6,0,4000,2000,40,10,2],
 BC:[200,1100,2400,60,90,150,.15,0,0,0,1,50,5,2],DC:[200,1600,2600,60,90,150,.15,0,0,0,1,45,5,2],GC:[200,1800,2400,60,90,150,.15,0,0,0,1,50,5,2],
 BB:[300,1100,2400,60,90,150,.3,0,.25,1200,2000,10,3,2],DB:[300,1600,2600,60,90,150,.3,0,.4,4000,2500,10,3,2],GB:[300,1800,2400,60,90,150,.3,0,.35,2200,1200,15,3,2]
};
const SP_NAMES=Object.keys(SP_PH);
/* ARPAbet symbol -> internal sounds */
const SP_EXP={P:['PC','PB','ASP'],T:['TC','TB','ASP'],K:['KC','KB','ASP'],B:['BC','BB'],D:['DC','DB'],G:['GC','GB'],CH:['TC','TB','SHs'],JH:['DC','DB','ZHs'],
 AY:['AA','IX'],EY:['EH','IX'],OW:['AO','UX'],AW:['AA','UX'],OY:['AO','IX']};
const SP_VOW=new Set(['IY','IH','EH','AE','AA','AH','AO','UH','UW','ER','AX','AY','EY','OW','AW','OY']);
/* words the rules get wrong */
const SP_DICT={a:'AX',the:'DH AX',i:'AY',you:'Y UW',your:'Y AO R',to:'T UW',do:'D UW',two:'T UW',too:'T UW',of:'AX V',are:'AA R',was:'W AA Z',what:'W AH T',
 one:'W AH N',once:'W AH N S',love:'L AH V',come:'K AH M',some:'S AH M',done:'D AH N',have:'HH AE V',give:'G IH V',live:'L IH V',they:'DH EY',there:'DH EH R',
 where:'W EH R',here:'HH IY R',were:'W ER',said:'S EH D',says:'S EH Z',been:'B IH N',does:'D AH Z',oh:'OW',yeah:'Y EH AX',yes:'Y EH S',hey:'HH EY',okay:'OW K EY',
 ok:'OW K EY',baby:'B EY B IY',now:'N AW',how:'HH AW',wow:'W AW',know:'N OW',food:'F UW D',mood:'M UW D',eye:'AY',eyes:'AY Z',heart:'HH AA R T',our:'AW ER',
 hour:'AW ER',my:'M AY',by:'B AY',girl:'G ER L',get:'G EH T',music:'M Y UW Z IH K',people:'P IY P AX L',world:'W ER L D',word:'W ER D',work:'W ER K',
 only:'OW N L IY',any:'EH N IY',many:'M EH N IY',again:'AX G EH N',through:'TH R UW',though:'DH OW',thought:'TH AO T',head:'HH EH D',dead:'D EH D',
 ready:'R EH D IY',great:'G R EY T',break:'B R EY K',eight:'EY T',friend:'F R EH N D',sure:'SH UH R',put:'P UH T',push:'P UH SH',full:'F UH L',pull:'P UH L',
 would:'W UH D',could:'K UH D',should:'SH UH D',be:'B IY',me:'M IY',we:'W IY',he:'HH IY',she:'SH IY',go:'G OW',no:'N OW',so:'S OW',dance:'D AE N S',
 all:'AO L',call:'K AO L',fall:'F AO L',tonight:'T AX N AY T',forever:'F AO R EH V ER',together:'T AX G EH DH ER',feel:'F IY L',free:'F R IY',
 fire:'F AY ER',higher:'HH AY ER',alive:'AX L AY V',gonna:'G AA N AX',wanna:'W AA N AX',never:'N EH V ER',ever:'EH V ER',every:'EH V R IY',
 everybody:'EH V R IY B AA D IY',body:'B AA D IY',nobody:'N OW B AA D IY',cat:'K AE T',meow:'M IY AW',light:'L AY T',night:'N AY T',
 zero:'Z IY R OW',three:'TH R IY',four:'F AO R',five:'F AY V',six:'S IH K S',seven:'S EH V AX N',nine:'N AY N',ten:'T EH N',
 hello:'HH AX L OW',studio:'S T UW D IY OW',into:'IH N T UW',want:'W AA N T',water:'W AO T ER',other:'AH DH ER',mother:'M AH DH ER',brother:'B R AH DH ER',
 move:'M UW V',lose:'L UW Z',whole:'HH OW L',who:'HH UW',whose:'HH UW Z',from:'F R AH M',sound:'S AW N D',up:'AH P',us:'AH S',bass:'B EY S',drop:'D R AA P',over:'OW V ER',is:'IH Z',his:'HH IH Z',as:'AE Z',has:'HH AE Z',beautiful:'B Y UW T IH F AX L',dont:'D OW N T',cant:'K AE N T',
 wont:'W OW N T',im:'AY M',youre:'Y UH R',its:'IH T S',rhythm:'R IH DH AX M',lazy:'L EY Z IY',away:'AX W EY',around:'AX R AW N D',about:'AX B AW T',
 above:'AX B AH V',soul:'S OW L',everyone:'EH V R IY W AH N',anyone:'EH N IY W AH N',someone:'S AH M W AH N',heaven:'HH EH V AX N',angel:'EY N JH AX L',
 alone:'AX L OW N',gone:'G AO N',lyrics:'L IH R IH K S',voice:'V OY S',vocal:'V OW K AX L',synth:'S IH N TH',kiss:'K IH S',goodbye:'G UH D B AY',
 sunshine:'S AH N SH AY N',paradise:'P AE R AX D AY S',crazy:'K R EY Z IY',party:'P AA R T IY',rave:'R EY V',hardstyle:'HH AA R D S T AY L',hardcore:'HH AA R D K AO R'};
const SP_DIG=['zero','one','two','three','four','five','six','seven','eight','nine'];
/* letter to sound rules: [left, match, right, phonemes]. Context: ' ' word edge, '#' one or more vowels, ':' zero or more consonants,
   '^' one consonant, '+' e i or y, '.' a voiced consonant. First match wins. */
const SP_RULES={
 a:[[' ','a',' ','AX'],['','are','','EH R'],['','air','','EH R'],['','ai','','EY'],['','ay','','EY'],['','au','','AO'],['','aw','','AO'],['','all','','AO L'],['','alk','','AO K'],
    ['','ar','','AA R'],['','a','^e ','EY'],['','ance','','AE N S'],['','a','','AE']],
 b:[['','bb','','B'],['','b','','B']],
 c:[['','ch','','CH'],['','ck','','K'],['','c','+','S'],['','cc','','K'],['','c','','K']],
 d:[['','dd','','D'],['','d','','D']],
 e:[[' ^','e',' ','IY'],[' sh','e',' ','IY'],['','e',' ','',],['','eigh','','EY'],['','ee','','IY'],['','ea','','IY'],['','ei','','IY'],['','ey',' ','IY'],['','ey','','EY'],
    ['','er','','ER'],['','ew','','UW'],['','eau','','OW'],['t','ed',' ','IH D'],['d','ed',' ','IH D'],['','ed',' ','D'],['s','es',' ','IH Z'],['x','es',' ','IH Z'],
    ['ch','es',' ','IH Z'],['sh','es',' ','IH Z'],['#:','es',' ','Z'],['','e','^e ','IY'],['','e','','EH']],
 f:[['','ff','','F'],['','f','','F']],
 g:[['','gh',' ',''],['','gh','t',''],['','gg','','G'],['','ge',' ','JH'],['','g','y','JH'],['','g','','G']],
 h:[['','h','#','HH'],['','h','','']],
 i:[['','igh','','AY'],['','ie',' ','AY'],['','ie','','IY'],['','ir','','ER'],['','i','^e ','AY'],['','i','nd','AY'],['','i','ld','AY'],[' ','i',' ','AY'],['','i','','IH']],
 j:[['','j','','JH']],
 k:[[' ','k','n',''],['','k','','K']],
 l:[['','ll','','L'],['','l','','L']],
 m:[['','mm','','M'],['','m','','M']],
 n:[['','ng','','NG'],['','n','k','NG'],['','nn','','N'],['','n','','N']],
 o:[['','ood','','UH D'],['','oo','k','UH'],['','oo','','UW'],['','ough','t','AO'],['','ough','','OW'],['','ou','','AW'],['','ow',' ','OW'],['','ow','','AW'],['','oy','','OY'],
    ['','oi','','OY'],['','oa','','OW'],['','or','','AO R'],['','o','^e ','OW'],[' ^','o',' ','OW'],['','old','','OW L D'],['','o','','AA']],
 p:[['','ph','','F'],['','pp','','P'],['','p','','P']],
 q:[['','qu','','K W'],['','q','','K']],
 r:[['','rr','','R'],['','r','','R']],
 s:[['','sh','','SH'],['','sion','','ZH AX N'],['#','s','#','Z'],['','ss','','S'],['','s','','S']],
 t:[['','tion','','SH AX N'],['','tch','','CH'],['','th','','TH'],['','tt','','T'],['','t','','T']],
 u:[['','ur','','ER'],['','u','^e ','UW'],['','ue',' ','UW'],['','ui','','UW'],['','u','','AH']],
 v:[['','v','','V']],
 w:[['','wh','','W'],['','wr','','R'],['','w','','W']],
 x:[[' ','x','','Z'],['','x','','K S']],
 y:[[' ','y','#','Y'],[' :','y',' ','AY'],['','y',' ','IY'],['','y','','IH']],
 z:[['','zz','','Z'],['','z','','Z']]};
const SP_V='aeiouy',SP_VC='bdvgjlmnrwz';
function spIsV(c){return SP_V.indexOf(c)>=0;}
function spIsC(c){return c>='a'&&c<='z'&&!spIsV(c);}
/* does context pattern pat match the word w going right from position i (dir 1) or left from i (dir -1)? */
function spCtx(pat,w,i,dir){let p=dir>0?0:pat.length-1;
  while(dir>0?p<pat.length:p>=0){const ch=pat[p];p+=dir;
    if(ch==='#'){if(!(i>=0&&i<w.length&&spIsV(w[i])))return false;while(i>=0&&i<w.length&&spIsV(w[i]))i+=dir;}
    else if(ch===':'){while(i>=0&&i<w.length&&spIsC(w[i]))i+=dir;}
    else if(ch==='^'){if(!(i>=0&&i<w.length&&spIsC(w[i])))return false;i+=dir;}
    else if(ch==='+'){if(!(i>=0&&i<w.length&&'eiy'.indexOf(w[i])>=0))return false;i+=dir;}
    else if(ch==='.'){if(!(i>=0&&i<w.length&&SP_VC.indexOf(w[i])>=0))return false;i+=dir;}
    else {if(!(i>=0&&i<w.length&&w[i]===ch))return false;i+=dir;}}
  return true;}
/* one word (letters only) to ARPAbet symbols */
function spWord(word){if(SP_DICT[word])return SP_DICT[word].split(' ');const w=' '+word+' ',out=[];let i=1;
  while(i<w.length-1){const c=w[i],R=SP_RULES[c];let done=false;
    if(R)for(const r of R){const m=r[1];if(w.substr(i,m.length)!==m)continue;if(!spCtx(r[2],w,i+m.length,1))continue;if(!spCtx(r[0],w,i-1,-1))continue;
      if(r[3])for(const s of r[3].split(' '))out.push(s);i+=m.length;done=true;break;}
    if(!done)i++;}
  return out;}
/* text to a program: flat internal sounds plus segments (whole, words, syllables), each {a,b,s}: start, end, held sound */
function spCompile(text){const P={ids:[],segA:[],segW:[],segS:[]};const t=String(text||'').toLowerCase().slice(0,200);
  const toks=[];const re=/\[[^\]]*\]|[a-z']+|[0-9]|[,.!?;]/g;let m;while((m=re.exec(t))!==null)toks.push(m[0]);
  const words=[];for(const k of toks){if(k[0]==='['){const s=k.slice(1,-1).toUpperCase().split(/\s+/).filter(x=>SP_PH[x]||SP_EXP[x]||SP_VOW.has(x));if(s.length)words.push(s);}
    else if(k>='0'&&k<='9'&&k.length===1)words.push(spWord(SP_DIG[+k]));else if(/[,.!?;]/.test(k))words.push(['PAU']);else{const s=spWord(k.replace(/'/g,''));if(s.length)words.push(s);}}
  const add=s=>{const ex=SP_EXP[s]||[s];const st=P.ids.length;for(const e of ex)P.ids.push(SP_NAMES.indexOf(e));return st;};
  let lastV=-1;
  for(const w of words){if(w.length===1&&w[0]==='PAU'){add('PAU');continue;}
    const wa=P.ids.length;let wv=-1;const vpos=[];for(let j=0;j<w.length;j++)if(SP_VOW.has(w[j]))vpos.push(j);
    /* syllables: consonants between two vowels, the last one starts the next syllable */
    const sb=[0];for(let q=1;q<vpos.length;q++){const gap=vpos[q]-vpos[q-1]-1;sb.push(gap>0?vpos[q]-1:vpos[q]);}
    const starts=[];let sv=[];
    for(let j=0;j<w.length;j++){if(sb.indexOf(j)>=0)starts.push(P.ids.length);const at=add(w[j]);if(SP_VOW.has(w[j])){wv=at;lastV=at;sv.push(at);}}
    const wb=P.ids.length;P.segW.push({a:wa,b:wb,s:wv});
    for(let q=0;q<starts.length;q++){const a=starts[q],b=q+1<starts.length?starts[q+1]:wb;P.segS.push({a,b,s:sv[q]!==undefined?sv[q]:-1});}
    if(!starts.length)P.segS.push({a:wa,b:wb,s:-1});}
  P.segA.push({a:0,b:P.ids.length,s:lastV});
  /* a program row per sound: 11 targets, with formants taken from the next sound where the sound has none of its own */
  const n=P.ids.length;P.row=new Float64Array(n*13);
  for(let j=0;j<n;j++){const d=SP_PH[SP_NAMES[P.ids[j]]];for(let k=0;k<13;k++)P.row[j*13+k]=d[k];
    if(d[13]&2){let q=j+1;while(q<n&&(SP_PH[SP_NAMES[P.ids[q]]][13]&2))q++;if(q<n){const e=SP_PH[SP_NAMES[P.ids[q]]];for(let k=0;k<6;k++)P.row[j*13+k]=e[k];}}}
  return P;}
/* per voice state */
function spNew(){return {a:0,b:0,s:-1,i:0,te:0,p:0,gp:0,rs:1,c:0,y1:new Float64Array(5),y2:new Float64Array(5),ca:new Float64Array(5),cb:new Float64Array(5),cc:new Float64Array(5),
  f1:0,f2:0,fg:0,fk:1,AV:0,AH:0,AF:0,xp:0,on:false};}
function spStart(V,P,seg,note,o){V.on=!!(P&&seg&&seg.b>seg.a);if(!V.on)return;V.a=seg.a;V.b=seg.b;V.s=seg.s;V.i=seg.a;V.te=0;V.p=0;V.gp=0;V.rs=(777+note*131+o*17)>>>0;V.c=0;V.y1.fill(0);V.y2.fill(0);V.f1=0;V.f2=0;V.xp=0;}
/* the target of parameter k at the current place, with smooth changes between sounds */
function spVal(P,V,k,dur,tr){const R=P.row,i=V.i,T=R[i*13+k];const tl=dur-V.te;
  if(V.te<tr&&i>V.a)return R[(i-1)*13+k]+(T-R[(i-1)*13+k])*(.5+.5*V.te/tr);
  if(tl<tr&&i+1<V.b)return T+(R[(i+1)*13+k]-T)*(.5*(1-tl/tr));return T;}
const SP_F45=[3500,4500],SP_B45=[250,300];
function spTick(V,P,sh,md,dt,sr,gate){if(!V.on||V.i>=V.b)return 0;const R=P.row,rate=Math.pow(2,sh*2-1),i=V.i;
  const dur=R[i*13+11]*.001*sr/rate,tr=Math.min(R[i*13+12]*.001*sr/rate,dur*.5);
  if((V.c&31)===0){const kk=.8+.4*md;
    for(let j=0;j<5;j++){const F=j<3?spVal(P,V,j,dur,tr)*kk:SP_F45[j-3]*kk,B=j<3?spVal(P,V,j+3,dur,tr):SP_B45[j-3],Fc=Math.min(F,sr*.45);
      const C=-Math.exp(-2*PI*B/sr),Bq=2*Math.exp(-PI*B/sr)*Math.cos(TAU*Fc/sr);V.cb[j]=Bq;V.cc[j]=C;V.ca[j]=1-Bq-C;}
    V.AV=spVal(P,V,6,dur,tr);V.AH=spVal(P,V,7,dur,tr);V.AF=spVal(P,V,8,dur,tr);
    const FF=Math.min(Math.max(spVal(P,V,9,dur,tr),100),sr*.45),FB=Math.max(spVal(P,V,10,dur,tr),50);V.fg=Math.tan(PI*FF/sr);V.fk=FB/FF;}
  V.c++;
  V.p+=dt;V.p-=Math.floor(V.p);const q=V.p,g=q<.4?.5*(1-Math.cos(PI*q/.4)):q<.56?Math.cos(PI*(q-.4)/.32):0;const vo=(g-V.gp)/Math.max(dt,1e-6)*.25;V.gp=g;
  V.rs=(Math.imul(V.rs,1664525)+1013904223)>>>0;const nz=V.rs/4294967296*2-1;
  let x=vo*V.AV+nz*V.AH*.6*(.5+g);
  for(let j=0;j<5;j++){const y=V.ca[j]*x+V.cb[j]*V.y1[j]+V.cc[j]*V.y2[j];V.y2[j]=V.y1[j];V.y1[j]=y;x=y;}
  const fg=V.fg,fk=V.fk,hp=(nz-(fk+fg)*V.f1-V.f2)/(1+fk*fg+fg*fg),bp=fg*hp+V.f1;V.f1=fg*hp+bp;const lp=fg*bp+V.f2;V.f2=fg*bp+lp;
  const em=x-.5*V.xp;V.xp=x; // a little lift of the highs (lips), like real speech
  const out=em*.4+fk*bp*V.AF*1.6;
  if(!(gate&&i===V.s&&V.te>=dur*.5))V.te++;
  if(V.te>=dur){V.i++;V.te=0;}
  return out;}
G.spCompile=spCompile;G.spWord=spWord;G.spNew=spNew;G.spStart=spStart;G.spTick=spTick;G.SP_NAMES=SP_NAMES;G.SP_PH=SP_PH;G.SP_RULES=SP_RULES;G.SP_DICT=SP_DICT;G.SP_EXP=SP_EXP;G.SP_DIG=SP_DIG;
