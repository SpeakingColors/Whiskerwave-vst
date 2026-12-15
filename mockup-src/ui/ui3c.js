/* ===== FX rack, part 3: displays for the wideners and the vocoder, drag and drop of rack units ===== */
FXDISP.mbw=x=>{const {g,W,H,c}=x;c.dataset.tip='Stereo width over frequency. 0 is mono, 1 is as is, 2 is extra wide. The dots show what comes out of each band right now.';
  c.draw=()=>{x.clear();x.fgrid();const wy=w=>H-14-clamp(w,0,2)/2*(H-28);['mono','as is','2x'].forEach((t,k)=>{g.strokeStyle=cssv('--grid');g.beginPath();g.moveTo(30,wy(k));g.lineTo(W-4,wy(k));g.stroke();g.fillStyle=cssv(k===1?'--acc4':'--dim');g.fillText(t,2,wy(k)+3);});
    const x1=x.P('x1'),x2=Math.max(x1*1.05,x.P('x2')),w=[x.P('wl'),x.P('wm'),x.P('wh')];g.beginPath();for(let X=30;X<W-4;X+=2){const f=x.xf(X),a=1/(1+Math.pow(f/x1,6)),b=1/(1+Math.pow(x2/f,6)),v=w[0]*a+w[2]*b+w[1]*Math.max(0,1-a-b);X===30?g.moveTo(X,wy(v)):g.lineTo(X,wy(v));}
    g.strokeStyle=cssv('--acc');g.globalAlpha=.25;g.lineWidth=6;g.stroke();g.globalAlpha=1;g.lineWidth=2;g.stroke();g.lineWidth=1;
    const v=x.vis()||[0,0,0],fc=[Math.sqrt(30*x1),Math.sqrt(x1*x2),Math.sqrt(x2*16000)];for(let b=0;b<3;b++){const X=x.fx(fc[b]),Y=wy(v[b]||0);g.fillStyle=cssv('--text');g.beginPath();g.arc(X,Y,3.5,0,7);g.fill();g.strokeStyle=cssv(['--m1','--acc','--m3'][b]);g.beginPath();g.arc(X,Y,5,0,7);g.stroke();}
    x.cap('stereo width over frequency, dots: what comes out');};};
FXDISP.wider=x=>{const {g,W,H,c}=x;c.dataset.tip='A picture of the stereo field, and below it how well the result folds to mono: +1 is perfectly safe, 0 loses some level, below 0 cancels.';
  c.draw=()=>{x.clear();const md=Math.round(x.P('mode')),a=x.P('amt'),w=x.P('width'),v=x.vis(),corr=v?v[0]:1,cx=W/2,cy=H/2-6,rad=Math.min(W,H)*.3,open=clamp((md===0?.5:.5+a*.5)*w/2+.04,.04,1);
    g.strokeStyle=cssv('--grid');g.beginPath();g.arc(cx,cy,rad,0,7);g.moveTo(cx,cy-rad);g.lineTo(cx,cy+rad);g.stroke();
    for(let k=0;k<7;k++){const an=(k/6-.5)*open*Math.PI;g.strokeStyle=cssv(k===3?'--text':k<3?'--m1':'--acc2');g.globalAlpha=k===3?.9:.7;g.lineWidth=k===3?2:1.4;g.beginPath();g.moveTo(cx,cy+rad*.9);g.lineTo(cx+Math.sin(an)*rad*1.5,cy+rad*.9-Math.cos(an)*rad*1.7);g.stroke();}g.globalAlpha=1;g.lineWidth=1;
    g.fillStyle=cssv('--m1');g.fillText('L',cx-rad-12,cy+3);g.fillStyle=cssv('--acc2');g.fillText('R',cx+rad+6,cy+3);
    const mx=34,mw=W-68,my=H-22,gr=g.createLinearGradient(mx,0,mx+mw,0);gr.addColorStop(0,cssv('--acc2'));gr.addColorStop(.5,cssv('--acc4'));gr.addColorStop(1,cssv('--acc'));g.fillStyle=cssv('--panel');g.fillRect(mx,my,mw,7);g.fillStyle=gr;g.fillRect(mx,my+2,mw,3);
    g.fillStyle=cssv('--text');g.fillRect(mx+(corr+1)/2*mw-1.5,my-3,3,13);g.fillStyle=cssv('--dim');g.fillText('-1',mx-16,my+7);g.fillText('+1',mx+mw+3,my+7);
    x.cap(FXDEF.wider.ps.mode.list[md]+(md===1||md===4?'  (cancels in mono: safe)':md===2||md===3||md===5?'  (check it in mono)':''));
    const t=corr>.3?'mono: fine':corr>-.1?'mono: some loss':'mono: cancels';g.fillStyle=cssv(corr>.3?'--acc':corr>-.1?'--acc4':'--acc2');g.fillText(t,W/2-g.measureText(t).width/2,H-3);};};
/* Imager: a stereo field picture. Live field: measured width (side against mid), lean (balance) and mono safety. Settings: what the knobs ask for. */
FXDISP.image=x=>{const {g,W,H,c}=x;c.dataset.tip='Stereo field of the sound. The fan opens with the width and leans to the louder side; the bar below shows how it folds to mono (+1 safe, below 0 cancels). The Display menu switches between the live measurement and the settings.';
  c.draw=()=>{x.clear();const live=Math.round(x.P('view'))===0,v=x.vis(),sg=Math.pow(10,x.P('side')/20)/Math.pow(10,x.P('mid')/20);
    const wid=live?(v?v[1]:0):x.P('width')*sg,lean=live?(v?v[2]:0):x.P('pan'),corr=live?(v?v[0]:1):clamp(1-wid*wid,-1,1);
    const cx=W/2,cy=H/2-6,rad=Math.min(W,H)*.3,open=clamp(wid/2+.04,.04,1),tilt=lean*.6;
    g.strokeStyle=cssv('--grid');g.beginPath();g.arc(cx,cy,rad,0,7);g.moveTo(cx,cy-rad);g.lineTo(cx,cy+rad);g.stroke();
    for(let k=0;k<9;k++){const an=((k/8-.5)*open+tilt*.5)*Math.PI;g.strokeStyle=cssv(k===4?'--text':k<4?'--m1':'--acc2');g.globalAlpha=k===4?.9:.65;g.lineWidth=k===4?2:1.3;g.beginPath();g.moveTo(cx,cy+rad*.9);g.lineTo(cx+Math.sin(an)*rad*1.5,cy+rad*.9-Math.cos(an)*rad*1.7);g.stroke();}g.globalAlpha=1;g.lineWidth=1;
    g.fillStyle=cssv('--m1');g.fillText('L',cx-rad-12,cy+3);g.fillStyle=cssv('--acc2');g.fillText('R',cx+rad+6,cy+3);
    const mx=34,mw=W-68,my=H-22,gr=g.createLinearGradient(mx,0,mx+mw,0);gr.addColorStop(0,cssv('--acc2'));gr.addColorStop(.5,cssv('--acc4'));gr.addColorStop(1,cssv('--acc'));g.fillStyle=cssv('--panel');g.fillRect(mx,my,mw,7);g.fillStyle=gr;g.fillRect(mx,my+2,mw,3);
    g.fillStyle=cssv('--text');g.fillRect(mx+(corr+1)/2*mw-1.5,my-3,3,13);g.fillStyle=cssv('--dim');g.fillText('-1',mx-16,my+7);g.fillText('+1',mx+mw+3,my+7);
    x.cap((live?'live field':'settings')+'   width '+Math.round(wid*100)+'%'+(Math.abs(lean)>.05?'   leans '+(lean<0?'left':'right'):''));
    const t=corr>.3?'mono: fine':corr>-.1?'mono: some loss':'mono: cancels';g.fillStyle=cssv(corr>.3?'--acc':corr>-.1?'--acc4':'--acc2');g.fillText(t,W/2-g.measureText(t).width/2,H-3);};};
FXDISP.voc=x=>{const {g,W,H,c}=x;c.dataset.tip='The eight zones of the vocoder bands, low to high. Drag a bar to set the level of that zone, double click to reset them all. The glow shows the sound in each zone.';
  const x0=30,bw=(W-36)/8,top=16,bot=H-14,gy=db=>bot-(clamp(db,-24,12)+24)/36*(bot-top);
  c.draw=()=>{x.clear();for(const db of [12,0,-12,-24]){g.strokeStyle=cssv('--grid');g.beginPath();g.moveTo(x0,gy(db));g.lineTo(W-6,gy(db));g.stroke();g.fillStyle=cssv(db?'--dim':'--acc4');g.fillText((db>0?'+':'')+db,4,gy(db)+3);}
    const v=x.vis()||[],lo=x.P('lo'),hi=x.P('hi');for(let z=0;z<8;z++){const X=x0+z*bw,db=x.P('g'+(z+1)),y=gy(db),y0=gy(0),lv=v[z]||0;g.fillStyle=cssv('--panel');g.fillRect(X+2,top,bw-4,bot-top);g.fillStyle=cssv('--acc');g.globalAlpha=.3;g.fillRect(X+2,bot-lv*(bot-top),bw-4,lv*(bot-top));g.globalAlpha=1;
      g.fillStyle=cssv(z%2?'--m2':'--m1');g.fillRect(X+2,Math.min(y,y0),bw-4,Math.max(2,Math.abs(y-y0)));g.fillStyle=cssv('--text');g.fillRect(X+2,y-1,bw-4,2);g.fillStyle=cssv('--dim');const t=fmtHz(lo*Math.pow(hi/lo,z/7));g.fillText(t,X+bw/2-g.measureText(t).width/2,H-3);}
    x.cap(FXDEF.voc.ps.bands.list[Math.round(x.P('bands'))]+' bands in 8 zones: drag a bar');};
  const at=e=>{const r=c.getBoundingClientRect(),px=(e.clientX-r.left)*W/r.width,py=(e.clientY-r.top)*H/r.height,z=clamp(Math.floor((px-x0)/bw),0,7);let db=(bot-py)/(bot-top)*36-24;if(Math.abs(db)<1)db=0;x.set('g'+(z+1),clamp(db,-24,12));};
  c.addEventListener('pointerdown',e=>{c.setPointerCapture(e.pointerId);c._d=1;at(e);});c.addEventListener('pointermove',e=>{if(c._d)at(e);});c.addEventListener('pointerup',()=>{c._d=0;});c.addEventListener('dblclick',()=>{for(let z=1;z<=8;z++)x.set('g'+z,0);});};
/* ---- drag a rack unit (by its name area, or its row in the list) to reorder it, or onto a tab to move it to that chain ---- */
(function(){let st=null;const clear=()=>$$('.dropbefore,.dropafter,.dropbus').forEach(e=>e.classList.remove('dropbefore','dropafter','dropbus'));
  const target=e=>{const el=document.elementFromPoint(e.clientX,e.clientY);if(!el)return null;const tab=typeof fxTabsEl!=='undefined'&&fxTabsEl&&el.closest('.seg b');if(tab&&fxTabsEl.contains(tab))return {bus:BUSTABS[[...fxTabsEl.children].indexOf(tab)][0],el:tab};
    const row=el.closest('.fxstrip,.fxrow');if(row&&row.dataset.node&&row.dataset.node!==st.id){const r=row.getBoundingClientRect();return {id:row.dataset.node,after:e.clientY>r.top+r.height/2,el:row};}return null;};
  document.addEventListener('pointerdown',e=>{const hd=e.target.closest&&e.target.closest('.fxname,.fxrow');if(!hd||e.target.closest('button,i,select,canvas,.knob,input'))return;const host=hd.closest('[data-node]');if(!host)return;st={id:host.dataset.node,x:e.clientX,y:e.clientY,on:false,ghost:null};},true);
  document.addEventListener('pointermove',e=>{if(!st)return;if(!st.on){if(Math.hypot(e.clientX-st.x,e.clientY-st.y)<6)return;st.on=true;const l=findList(st.id),n=l&&l.find(q=>q.id===st.id);st.ghost=h('div',{class:'fxghost',text:(n?FXDEF[n.type].name:'Effect')+'  > drop to place, or on a tab to move it'});document.body.appendChild(st.ghost);}
    st.ghost.style.left=(e.clientX+12)+'px';st.ghost.style.top=(e.clientY-10)+'px';clear();const t=target(e);if(t)t.el.classList.add(t.bus?'dropbus':t.after?'dropafter':'dropbefore');});
  document.addEventListener('pointerup',e=>{if(!st)return;const s=st;if(!s.on){st=null;return;}const t=target(e);st=null;s.ghost.remove();clear();if(!t)return;const l=findList(s.id);if(!l)return;const i=l.findIndex(q=>q.id===s.id);
    if(t.bus){if(l!==S.chains[S.sel.bus]||t.bus===S.sel.bus)return;const n=l.splice(i,1)[0];S.chains[t.bus].push(n);S.sel.bus=t.bus;S.sel.node=n.id;chainChanged();renderFx();toast(FXDEF[n.type].name+' moved to '+BUSTABS.find(b=>b[0]===t.bus)[1]);return;}
    if(findList(t.id)!==l)return;const n=l.splice(i,1)[0];let j=l.findIndex(q=>q.id===t.id);if(t.after)j++;l.splice(j,0,n);S.sel.node=n.id;chainChanged();});
})();
/* Purrrverb: a sketch of the tail (pre-delay, decay, damping), the shimmer voices and the Lexicat blend. A picture of the settings, not a measurement. */
FXDISP.purr=x=>{const {g,W,H,c}=x;c.dataset.tip='A sketch of the reverb: the gap is the pre-delay, the slope is the decay, the fading colour is the damping. Yellow and pink lines are the two shimmer voices, the bar on the right is how much Lexicat is blended in.';
  c.draw=()=>{x.clear();const ty=Math.round(x.P('type')),dec=x.P('decay'),size=x.P('size'),pre=x.P('pre'),damp=x.P('damp'),sh=x.P('shim'),sh2=x.P('shim2'),lex=x.P('lex'),x0=10,x1=W-26,top=18,bot=H-14,px=x0+pre/250*(x1-x0)*.25,len=clamp((.12+.88*dec*dec)*(.6+.4*size/2),.05,1),ex=px+(x1-px)*len;
    g.strokeStyle=cssv('--grid');for(let i=1;i<4;i++){g.beginPath();g.moveTo(x0,top+(bot-top)*i/4);g.lineTo(x1,top+(bot-top)*i/4);g.stroke();}
    const gr=g.createLinearGradient(px,0,ex,0),dk=clamp(Math.log(damp/800)/Math.log(20),0,1);gr.addColorStop(0,cssv('--acc'));gr.addColorStop(1,cssv(dk>.6?'--m1':'--m3'));
    g.beginPath();g.moveTo(px,bot);g.lineTo(px,top+4);if(ty===8){g.lineTo(px,bot);g.quadraticCurveTo(px+(ex-px)*.7,bot,ex,top+4);g.lineTo(ex,bot);}else if(ty===7){g.lineTo(px+(ex-px)*.6,top+10);g.lineTo(px+(ex-px)*.62,bot);}else{g.quadraticCurveTo(px+(ex-px)*.25,bot-4,ex,bot);}g.closePath();g.globalAlpha=.3;g.fillStyle=gr;g.fill();g.globalAlpha=1;g.strokeStyle=gr;g.lineWidth=2;g.stroke();g.lineWidth=1;
    g.fillStyle=cssv('--text');g.fillRect(x0,top,2,bot-top);
    [[sh,x.P('spit'),'--acc4'],[sh2,x.P('spit2'),'--acc2']].forEach((v,k)=>{if(v[0]<=.001)return;const y=bot-(.35+.3*k+clamp(v[1],-12,24)/80)*(bot-top);g.strokeStyle=cssv(v[2]);g.globalAlpha=.4+.6*v[0];g.setLineDash([5,3]);g.beginPath();g.moveTo(px+8,y+10);g.lineTo(ex,y-10*v[0]);g.stroke();g.setLineDash([]);g.globalAlpha=1;g.fillStyle=cssv(v[2]);g.fillText((v[1]>0?'+':'')+Math.round(v[1])+' st',Math.min(ex+2,x1-30),y-10*v[0]+3);});
    g.fillStyle=cssv('--panel');g.fillRect(W-18,top,10,bot-top);g.fillStyle=cssv('--m2');g.fillRect(W-18,bot-lex*(bot-top),10,lex*(bot-top));g.fillStyle=cssv('--dim');g.fillText('LEX',W-22,H-3);
    x.cap(FXDEF.purr.ps.type.list[ty]+(sh>.001||sh2>.001?' + shimmer':'')+(lex>.001?' + Lexicat '+FXDEF.purr.ps.lmode.list[Math.round(x.P('lmode'))]:''));};};
/* Step Delay: the eight steps of slot A (top) and slot B (bottom). Drag a bar to set a step; the bright one is playing. */
FXDISP.sdelay=x=>{const {g,W,H,c}=x;c.dataset.tip='The eight steps of slot A (top row) and slot B (bottom row). Drag a bar to set how strong the slot effect is on that step. The bright bar is the step playing now.';
  const x0=22,bw=(W-28)/8,rows=[[16,H/2-4],[H/2+8,H-6]];
  c.draw=()=>{x.clear();const v=x.vis()||[];for(let k=0;k<2;k++){const q='ab'[k],ty=Math.round(x.P(q+'t')),top=rows[k][0],bot=rows[k][1],on=ty>0;g.fillStyle=cssv(k?'--acc2':'--acc');g.fillText('AB'[k],6,(top+bot)/2+3);
      for(let j=0;j<8;j++){const X=x0+j*bw,val=x.P(q+(j+1)),cur=on&&Math.round(v[k]||0)===j;g.fillStyle=cssv('--panel');g.fillRect(X+1.5,top,bw-3,bot-top);g.globalAlpha=on?(cur?1:.55):.2;g.fillStyle=cssv(k?'--acc2':'--acc');g.fillRect(X+1.5,bot-val*(bot-top),bw-3,Math.max(2,val*(bot-top)));g.globalAlpha=1;if(cur){g.strokeStyle=cssv('--text');g.strokeRect(X+1.5,top,bw-3,bot-top);}}}
    const L_=FXDEF.sdelay.ps.at.list;x.cap('A: '+L_[Math.round(x.P('at'))]+'    B: '+L_[Math.round(x.P('bt'))]);};
  const at=e=>{const r=c.getBoundingClientRect(),px=(e.clientX-r.left)*W/r.width,py=(e.clientY-r.top)*H/r.height,k=c._k,j=clamp(Math.floor((px-x0)/bw),0,7);x.set('ab'[k]+(j+1),clamp((rows[k][1]-py)/(rows[k][1]-rows[k][0]),0,1));};
  c.addEventListener('pointerdown',e=>{const r=c.getBoundingClientRect();c._k=(e.clientY-r.top)*H/r.height<H/2+2?0:1;c.setPointerCapture(e.pointerId);c._d=1;at(e);});c.addEventListener('pointermove',e=>{if(c._d)at(e);});c.addEventListener('pointerup',()=>{c._d=0;});};
FXDISP.thick=x=>{const {g,W,H,c}=x;c.dataset.tip='Level: how much the opto leveller pulls down right now. Lift: how much the quiet part of the note is raised. Both on a dB scale.';
  c.draw=()=>{x.clear();const v=x.vis()||[0,0],x0=60,w=W-76;const bar=(y,db,rng,col,name)=>{g.fillStyle=cssv('--panel');g.fillRect(x0,y,w,12);g.fillStyle=cssv(col);g.fillRect(x0,y,w*clamp(db/rng,0,1),12);g.fillStyle=cssv('--dim');g.font='9px sans-serif';g.textAlign='left';g.fillText(name,8,y+10);g.textAlign='right';g.fillText(db.toFixed(1)+' dB',W-4,y-2);};
    bar(30,v[0]||0,18,'--pink','LEVEL');bar(58,Math.max(0,v[1]||0),12,'--acc','LIFT');g.fillStyle=cssv('--dim');g.textAlign='center';for(let k=0;k<=6;k++){const X=x0+w*k/6;g.fillRect(X,74,1,5);g.fillText(String(-k*3),X,88);}g.textAlign='left';
    x.cap('Thickener: opto leveller plus weight, density, body and silk');};};
/* LapCat 2A Opto: steady state transfer curve (input level to output level, make-up included) and a live gain reduction meter, both in dB */
function lapTarget(peak,lim,Lin){if(peak<.5)return 0;const T=-.4*peak,cOf=(ov)=>{const o=Math.min(Math.max(ov,0)/20,1),o2=Math.min(Math.max(ov,0)/10,1),c=.8+1.4*o,l=6+54*o2;return c+(l-c)*lim;},
  drv=ov=>{const w=6+(3-6)*lim,sp=w*Math.log(1+Math.exp(Math.min(ov/w,40)));return Math.min(40,cOf(ov)*sp);};let lo=0,hi=45;for(let i=0;i<32;i++){const m=.5*(lo+hi);(m-drv(Lin-m-T)>0)?hi=m:lo=m;}return .5*(lo+hi);}
FXDISP.lapcat=x=>{const {g,W,H,c}=x;c.dataset.tip='Left: the levelling curve, input level across, output level up (make-up gain included); the dashed line is no change. Right: gain reduction right now, in dB.';
  c.draw=()=>{x.clear();const P=x.P,pk=P('peak'),lim=P('mode'),mk=P('gain')*.4,v=x.vis()||[0,0],gr=Math.max(0,v[0]||0);
    const x0=34,x1=Math.round(W*.66),y0=16,y1=H-16,dbx=d=>x0+(d+48)/48*(x1-x0),dby=d=>y1-(d+48)/(48+24)*(y1-y0);
    g.fillStyle=cssv('--grid');for(const d of [-48,-36,-24,-12,0]){g.fillRect(dbx(d),y0,1,y1-y0);}for(const d of [-48,-24,0,24]){g.fillRect(x0,dby(d),x1-x0,1);}
    g.fillStyle=cssv('--dim');g.font='9px sans-serif';g.textAlign='right';for(const d of [-48,-24,0,24])g.fillText(String(d),x0-3,dby(d)+3);g.textAlign='center';for(const d of [-48,-36,-24,-12,0])g.fillText(String(d),dbx(d),H-4);
    g.strokeStyle=cssv('--dim');g.setLineDash([3,3]);g.beginPath();g.moveTo(dbx(-48),dby(-48));g.lineTo(dbx(0),dby(0));g.stroke();g.setLineDash([]);
    const thr=-.4*pk;if(pk>=.5){g.fillStyle=cssv('--acc4');g.fillRect(dbx(Math.max(-48,thr)),y0,1,y1-y0);}
    g.strokeStyle=cssv('--acc');g.lineWidth=2;g.beginPath();for(let i=0;i<=96;i++){const Lin=-48+i/2,o=Math.min(24,Lin-lapTarget(pk,lim,Lin)+mk);const X=dbx(Lin),Y=Math.max(y0,dby(o));i?g.lineTo(X,Y):g.moveTo(X,Y);}g.stroke();g.lineWidth=1;
    const mx=x1+28,mw=W-mx-30,mt=y0,mb=y1;g.fillStyle=cssv('--panel');g.fillRect(mx,mt,mw,mb-mt);g.fillStyle=cssv('--pink');const fr=Math.min(1,gr/20);g.fillRect(mx,mt,mw,(mb-mt)*fr);
    g.fillStyle=cssv('--dim');g.textAlign='left';for(const d of [0,5,10,15,20]){const Y=mt+(mb-mt)*d/20;g.fillRect(mx+mw,Y,4,1);g.fillText('-'+d,mx+mw+6,Y+3);}
    g.textAlign='center';g.fillStyle=cssv('--text');g.fillText(gr.toFixed(1)+' dB',mx+mw/2,mb+12>H?H-2:mb+12);g.textAlign='left';
    x.cap('GR '+gr.toFixed(1)+' dB   make-up +'+mk.toFixed(1)+' dB   '+(lim>.5?'Limit':'Compress'));};};
