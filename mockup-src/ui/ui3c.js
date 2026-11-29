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
