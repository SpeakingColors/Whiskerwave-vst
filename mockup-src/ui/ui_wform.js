/* ===== Wave Lab helpers: formula tables, spectral filter sweep, formant shift, harmonic map. Same maths in the plugin (src/EditorWave.inc). =====
   Formula: x is the place in the cycle (0 to 1), w the frame (0 first, 1 last). Numbers, + - * / % ^, brackets, pi, e and the functions below. */
const WF_FUN={sin:[1,Math.sin],cos:[1,Math.cos],tan:[1,Math.tan],asin:[1,v=>Math.asin(clamp(v,-1,1))],acos:[1,v=>Math.acos(clamp(v,-1,1))],atan:[1,Math.atan],tanh:[1,Math.tanh],abs:[1,Math.abs],sqrt:[1,v=>Math.sqrt(Math.max(0,v))],
  exp:[1,v=>Math.exp(Math.min(50,v))],log:[1,v=>Math.log(Math.max(1e-12,v))],floor:[1,Math.floor],ceil:[1,Math.ceil],frac:[1,v=>v-Math.floor(v)],sign:[1,v=>v>0?1:v<0?-1:0],
  tri:[1,v=>{const f=v-.25-Math.floor(v-.25);return 4*Math.abs(f-.5)-1;}],saw:[1,v=>{const f=v+.5-Math.floor(v+.5);return 2*f-1;}],sqr:[1,v=>(v-Math.floor(v))<.5?1:-1],
  pow:[2,(a,b)=>{const r=Math.pow(a,b);return isFinite(r)?r:0;}],min:[2,Math.min],max:[2,Math.max],clamp:[3,(v,a,b)=>Math.min(Math.max(v,a),b)]};
const WF_PRESETS=[['Sine to saw','sin(2*pi*x)*(1-w) + saw(x)*w'],['Pulse width','sign(0.5 - 0.45*w - x)'],['Sync sweep','sin(2*pi*x*(1 + 7*w))'],['FM growl','sin(2*pi*x + 4*w*sin(2*pi*x*3))'],
  ['Wave fold','sin(pi*(1 + 6*w)*sin(2*pi*x))'],['Harmonic stack','sin(2*pi*x) + w*sin(4*pi*x)/2 + w*w*sin(6*pi*x)/3 + w^3*sin(8*pi*x)/4'],['Formant sweep','sin(2*pi*x*(2 + 10*w))*(1 - x)'],
  ['Bit steps','floor(sin(2*pi*x)*(2 + 14*(1 - w)))'],['Chebyshev','cos((1 + 6*w)*acos(sin(2*pi*x)))'],['Triangle to square','tanh(tri(x)*(1 + 20*w))'],['Hollow organ','sin(2*pi*x) + sin(6*pi*x)*w/2 + sin(10*pi*x)*w/3']];
/* parser: returns a function (x,w) or throws {pos,msg} */
function wfParse(src){let i=0;const s=String(src).toLowerCase();const err=m=>{throw {pos:i,msg:m};};const ws=()=>{while(i<s.length&&' \t'.includes(s[i]))i++;};
  const num=()=>{const m=/^(\d+\.?\d*|\.\d+)(e[+-]?\d+)?/.exec(s.slice(i));if(!m)return null;i+=m[0].length;const v=parseFloat(m[0]);return ()=>v;};
  const atom=()=>{ws();if(s[i]==='('){i++;const e=expr();ws();if(s[i]!==')')err('missing )');i++;return e;}const n=num();if(n)return n;
    const m=/^[a-z][a-z0-9]*/.exec(s.slice(i));if(!m)err(i>=s.length?'the formula ends too early':'unexpected "'+s[i]+'"');i+=m[0].length;const nm=m[0];
    if(nm==='x')return (x,w)=>x;if(nm==='w')return (x,w)=>w;if(nm==='pi')return ()=>Math.PI;if(nm==='e')return ()=>Math.E;
    const f=WF_FUN[nm];if(!f)err('unknown name "'+nm+'"');ws();if(s[i]!=='(')err(nm+' needs brackets');i++;const a=[];for(;;){a.push(expr());ws();if(s[i]===','){i++;continue;}if(s[i]===')'){i++;break;}err('missing ) after '+nm);}
    if(a.length!==f[0])err(nm+' takes '+f[0]+(f[0]>1?' values':' value'));const fn=f[1];
    return a.length===1?(x,w)=>fn(a[0](x,w)):a.length===2?(x,w)=>fn(a[0](x,w),a[1](x,w)):(x,w)=>fn(a[0](x,w),a[1](x,w),a[2](x,w));};
  const power=()=>{const b=atom();ws();if(s[i]==='^'){i++;const e=unary();return (x,w)=>{const r=Math.pow(b(x,w),e(x,w));return isFinite(r)?r:0;};}return b;};
  const unary=()=>{ws();if(s[i]==='-'){i++;const u=unary();return (x,w)=>-u(x,w);}if(s[i]==='+'){i++;return unary();}return power();};
  const term=()=>{let a=unary();for(;;){ws();const o=s[i];if(o!=='*'&&o!=='/'&&o!=='%')return a;i++;const b=unary(),l=a;
    a=o==='*'?(x,w)=>l(x,w)*b(x,w):o==='/'?(x,w)=>{const d=b(x,w);return d===0?0:l(x,w)/d;}:(x,w)=>{const d=b(x,w);return d===0?0:l(x,w)-d*Math.floor(l(x,w)/d);};}};
  const expr=()=>{let a=term();for(;;){ws();const o=s[i];if(o!=='+'&&o!=='-')return a;i++;const b=term(),l=a;a=o==='+'?(x,w)=>l(x,w)+b(x,w):(x,w)=>l(x,w)-b(x,w);}};
  const e=expr();ws();if(i<s.length)err('unexpected "'+s[i]+'"');return e;}
/* frames from a formula: DC removed and normalized per frame (a flat frame stays silent) */
function wfFrames(src,n){const f=wfParse(src),out=[];for(let q=0;q<n;q++){const w=n>1?q/(n-1):0,o=new Float64Array(2048);for(let j=0;j<2048;j++){const v=f(j/2048,w);o[j]=isFinite(v)?v:0;}
  let m=0;for(const v of o)m+=v;m/=2048;for(let j=0;j<2048;j++)o[j]-=m;normFrame(o);out.push(o);}return out;}
/* spectral filter sweep over the table: type 0 low pass, 1 high pass, 2 band pass, 3 comb; from and to are 0..1 (first and last frame) */
function wfFilterGain(type,pos,hh){const c=Math.pow(2,pos*9);const r=hh/c;
  if(type===0)return 1/Math.sqrt(1+r*r*r*r);if(type===1)return r*r/Math.sqrt(1+r*r*r*r);if(type===2){const l=Math.log2(r);return Math.exp(-l*l/.5);}
  const sp=2+pos*14;return .5+.5*Math.cos(2*Math.PI*hh/sp);}
/* formant shift of one frame: the spectrum envelope moves by the ratio, the pitch stays */
function wfShift(ratio){return (re,im)=>{const M=[],P=[];for(let hh=0;hh<1024;hh++){M.push(Math.hypot(re[hh],im[hh]));P.push(Math.atan2(im[hh],re[hh]));}
  for(let hh=1;hh<1024;hh++){const src=hh/ratio,a=Math.floor(src),t=src-a;const m=a<1||a>=1023?0:M[a]*(1-t)+M[a+1]*t;re[hh]=m*Math.cos(P[hh]);im[hh]=m*Math.sin(P[hh]);re[2048-hh]=re[hh];im[2048-hh]=-im[hh];}re[0]=im[0]=0;re[1024]=im[1024]=0;};}
/* Saving a file: a plain download link in a normal browser; inside the Claude artifact viewer the page may only offer some file types,
   so a .mid or .wav goes out inside a .zip there (open the zip to get the file). */
function wwZip(name,u8){const crcT=wwZip.t||(wwZip.t=Array.from({length:256},(_,n)=>{let c=n;for(let k=0;k<8;k++)c=c&1?0xEDB88320^(c>>>1):c>>>1;return c>>>0;}));let crc=0xFFFFFFFF;for(const b of u8)crc=crcT[(crc^b)&255]^(crc>>>8);crc=(crc^0xFFFFFFFF)>>>0;
  const nm=new TextEncoder().encode(name),L=30+nm.length,C=46+nm.length,out=new Uint8Array(L+u8.length+C+22),dv=new DataView(out.buffer);
  dv.setUint32(0,0x04034b50,true);dv.setUint16(4,20,true);dv.setUint32(14,crc,true);dv.setUint32(18,u8.length,true);dv.setUint32(22,u8.length,true);dv.setUint16(26,nm.length,true);out.set(nm,30);out.set(u8,L);
  const c=L+u8.length;dv.setUint32(c,0x02014b50,true);dv.setUint16(c+4,20,true);dv.setUint16(c+6,20,true);dv.setUint32(c+16,crc,true);dv.setUint32(c+20,u8.length,true);dv.setUint32(c+24,u8.length,true);dv.setUint16(c+28,nm.length,true);out.set(nm,c+46);
  const e=c+C;dv.setUint32(e,0x06054b50,true);dv.setUint16(e+8,1,true);dv.setUint16(e+10,1,true);dv.setUint32(e+12,C,true);dv.setUint32(e+16,c,true);return out;}
let wwDl=null;if(window.claude&&window.claude.use)window.claude.use('downloads').then(d=>{wwDl=d;}).catch(()=>{});
function wwSave(name,u8){if(wwDl){wwDl.save({filename:name.replace(/\.[^.]+$/,'')+'.zip',data:wwZip(name,u8)}).then(()=>toast('Saved '+name+' inside a zip')).catch(e=>{if(e&&e.code!=='declined')toast('This viewer cannot save files here: open the page in a browser');});return;}
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([u8]));a.download=name;document.body.appendChild(a);a.click();setTimeout(()=>{URL.revokeObjectURL(a.href);a.remove();},500);}
