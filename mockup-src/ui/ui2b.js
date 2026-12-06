/* ===== MATRIX page (was Mod + Matrix): every route editable right in the page, no pop-ups. The global LFO strip and the source
   panel are gone; the modulators on the Sound page do LFO, ADSR, drawn and random shapes. Global LFO routes in old presets still work. ===== */
const MSRC=()=>D.SRCS.filter(id=>(!/^l\d$/.test(id)||S.slots.some(s=>s.s===id))&&srcShown(id));
/* a Path Y source (y1..y16) is listed only when its modulator is in Path mode or a route already uses it */
function srcShown(id){if(S.slots.some(s=>s.s===id))return true;if(/^q\d$/.test(id)){const l=S.seq.lane&&S.seq.lane[+id[1]-1];return !!(l&&l.some(v=>v));}if(/^r\d$/.test(id))return typeof rollLaneHas==='function'&&rollLaneHas(+id[1]-1);if(id[0]!=='y')return true;return (S.p['e'+id.slice(1)+'.mode']|0)===5||S.slots.some(s=>s.s===id);}
const MSRCGRP=()=>{const g=[['Modulators',[]],['Macros',[]],['Playing',[]],['Old global LFOs',[]]];for(const id of MSRC()){const k=/^e\d/.test(id)?0:/^m\d/.test(id)?1:/^l\d/.test(id)?3:2;g[k][1].push(id);}return g.filter(x=>x[1].length);};
function srcSelect(cur,onch){const s=h('select',{class:'sel msrcsel'});for(const [gn,ids] of MSRCGRP()){const og=h('optgroup',{label:gn});for(const id of ids)og.appendChild(h('option',{value:id,text:SRCNAME[id]}));s.appendChild(og);}
  s.value=cur;s.style.borderLeft='4px solid '+srcColor(cur);s.onchange=()=>{s.style.borderLeft='4px solid '+srcColor(s.value);onch(s.value);};return s;}
function dstSelect(cur,onch,only){const s=h('select',{class:'sel mdstsel'});for(const [gn,list] of destOptions()){if(only&&gn!==only&&!list.some(o=>groupOf(o[0])===only))continue;const og=h('optgroup',{label:gn});for(const o of list)if(!only||groupOf(o[0])===only)og.appendChild(h('option',{value:o[0],text:gn+': '+o[1].replace(/ \([^)]*\)$/,'')}));if(og.children.length)s.appendChild(og);}
  if(![...s.options].some(o=>o.value===cur))s.appendChild(h('option',{value:cur,text:nameOf(cur)}));s.value=cur;s.onchange=()=>onch(s.value);return s;}
/* details of one route: curve, smoothing, and the settings of its source (type, loop or once, rate) without a pop-up */
const MOPEN=new WeakSet(); // routes with their details open (not saved)
const MCURVES=['Linear','Exponential','Logarithmic','S-curve'];
function curvePic(c){const k=h('canvas',{class:'mcurve'});k.width=44;k.height=28;const g=k.getContext('2d');g.scale(2,2);g.strokeStyle=cssv('--grid');g.strokeRect(.5,.5,21,13);g.beginPath();for(let i=0;i<=20;i++){const x=i/20,y=D.mcurve?D.mcurve(c,x):x;i?g.lineTo(1+x*20,13-y*12):g.moveTo(1,13);}g.strokeStyle=cssv('--acc');g.lineWidth=1.2;g.stroke();return k;}
function routeDetails(sl,chg){const box=h('div',{class:'mdet'});
  const cs=h('select',{class:'sel','data-tip':'How the source value is bent before it moves the target. Linear: as is. Exponential: slow start, fast end. Logarithmic: fast start, slow end. S-curve: soft at both ends.'},MCURVES.map((t,i)=>h('option',{value:i,text:t})));cs.value=sl.c|0;
  let pic=curvePic(sl.c|0);cs.onchange=()=>{sl.c=+cs.value;const np=curvePic(sl.c);pic.replaceWith(np);pic=np;chg();};
  const smv=h('span',{class:'mono mval',text:(sl.sm|0)+' ms'});const sm=h('input',{type:'range',class:'rg',min:0,max:1000,step:5,value:sl.sm|0,style:'width:90px','data-tip':'Smoothing: the modulation glides to each new value over this time. 0 is instant. Good against steppy random or fast envelopes.'});
  sm.oninput=()=>{sl.sm=+sm.value;smv.textContent=sl.sm+' ms';chg();};sm.ondblclick=()=>{sl.sm=0;sm.value=0;smv.textContent='0 ms';chg();};
  const vs=h('select',{class:'sel','data-tip':'Via: a second source that scales this route. With the Mod Wheel here, the wheel sets how much the main source moves the target (wheel down: nothing, wheel up: the full amount). None: the amount is fixed.'},[h('option',{value:'',text:'Via: none'})].concat(D.SRCS.filter(x=>x!==sl.s&&(srcShown(x)||x===sl.v)).map(x=>h('option',{value:x,text:'Via '+(SRCNAME[x]||x)}))));vs.value=sl.v||'';vs.style.width='118px';
  vs.onchange=()=>{sl.v=vs.value||undefined;if(!sl.v)delete sl.v;chg();};
  box.append(h('span',{class:'cap',text:'Curve'}),cs,pic,h('span',{class:'cap',text:'Smooth'}),sm,smv,vs);
  const m=/^e(\d+)$/.exec(sl.s);
  if(m){const k='e'+m[1]+'.';const src=h('div',{class:'row msrcset',style:'gap:4px;align-items:center'});
    const fill=()=>{src.innerHTML='';const md=getV(k+'mode')|0;src.append(h('span',{class:'cap',style:'color:'+srcColor(sl.s),text:SRCNAME[sl.s]}),sel(k+'mode'));
      if(md===0)src.append(knob(k+'a',{sm:1}),knob(k+'d',{sm:1}),knob(k+'s',{sm:1}),knob(k+'r',{sm:1}),h('span',{class:'cap',text:'once per note'}));
      else if(md===1)src.append(sel(k+'loop'),knob(k+'len',{sm:1}),sel(k+'sync'));
      else src.append(md===2?sel(k+'lsh'):sel(k+'rsh'),sel(k+'lsy'),knob(k+'lr',{sm:1}),h('span',{class:'cap',text:'loops'}));};
    fill();bind(k+'mode',()=>{if(alive(src))fill();});box.append(src);}
  else if(/^m\d$/.test(sl.s))box.append(h('span',{class:'cap',text:SRCNAME[sl.s]+': the macro knob on the Sound page'}),knob(sl.s,{sm:1}));
  return box;}
function routeRow(sl,opts){opts=opts||{};const row=h('div',{class:'mrow'+(sl.b?' byp':'')});const chg=()=>{sendSlots();refreshAll();};
  const on=h('i',{class:'led'+(sl.b?'':' on'),'data-tip':'Route on or off (bypass) without losing its settings.',onclick:()=>{sl.b=sl.b?0:1;on.classList.toggle('on',!sl.b);row.classList.toggle('byp',!!sl.b);chg();if(opts.re)opts.re();}});
  const ss=opts.noSrc?null:srcSelect(sl.s,v=>{sl.s=v;chg();if(opts.re)opts.re();});
  const ds=dstSelect(sl.d,v=>{sl.d=v;chg();if(opts.re)opts.re();},opts.only);
  const val=h('span',{class:'mono mval',text:(sl.a>0?'+':'')+Math.round(sl.a*100)+'%'});const rg=h('input',{type:'range',class:'rg mamt',min:-100,max:100,value:Math.round(sl.a*100),'data-tip':'Amount and direction. Double click for 0. Scroll for fine steps.'});
  const setA=a=>{sl.a=Math.round(clamp(a,-1,1)*100)/100;rg.value=Math.round(sl.a*100);val.textContent=(sl.a>0?'+':'')+Math.round(sl.a*100)+'%';chg();if(opts.re)opts.re();};
  rg.oninput=()=>setA(rg.value/100);rg.ondblclick=()=>setA(0);rg.addEventListener('wheel',e=>{e.preventDefault();setA(sl.a-(e.shiftKey?.01:.02)*Math.sign(e.deltaY));},{passive:false});
  const dir=h('select',{class:'sel mdir','data-tip':'Which way the source moves the target. Both ways: around its value, up and down. Up only: from its value upwards. Down only: from its value downwards.'},[['Both ways',0],['Up only',1],['Down only',2]].map(([t,v])=>h('option',{value:v,text:t})));
  dir.value=sl.u|0;dir.onchange=()=>{sl.u=+dir.value;chg();};
  const more=h('button',{class:'btn sm mmore'+(MOPEN.has(sl)?' on':''),text:MOPEN.has(sl)?'Less':'More','data-tip':'Show the curve, the smoothing and the settings of the source right here.',onclick:()=>{MOPEN.has(sl)?MOPEN.delete(sl):MOPEN.add(sl);more.textContent=MOPEN.has(sl)?'Less':'More';more.classList.toggle('on',MOPEN.has(sl));det.style.display=MOPEN.has(sl)?'':'none';}});
  const det=routeDetails(sl,chg);det.style.display=MOPEN.has(sl)?'':'none';
  const x=h('button',{class:'btn sm',text:'x','data-tip':'Remove this route.',onclick:()=>{S.slots.splice(S.slots.indexOf(sl),1);chg();buildMatrix();if(opts.re)opts.re();}});
  row.append(on,...(ss?[ss,h('span',{class:'cap',text:'>'})]:[]),ds,rg,val,dir,more,x);const wrap=h('div',{class:'mroute'},[row,det]);return wrap;}
let cellSel=null,cellEl=null;
function cellDialog(src,grp){cellSel={src,grp};drawCellEd();}
function drawCellEd(){if(!cellEl)return;cellEl.innerHTML='';if(!cellSel){cellEl.appendChild(h('span',{class:'cap',style:'text-transform:none',text:'Click a cell to edit its routes here. Scroll a coloured cell to change its amount.'}));return;}
  const {src,grp}=cellSel,mine=S.slots.filter(x=>x.s===src&&groupOf(x.d)===grp);
  const addHere=()=>{if(S.slots.length>=64){toast('Matrix is full');return;}const opts=[];for(const g of destOptions())for(const o of g[1])if(groupOf(o[0])===grp)opts.push(o);const used=new Set(mine.map(x=>x.d)),d=opts.find(o=>!used.has(o[0]))||opts[0];if(!d)return;S.slots.push({s:src,d:d[0],a:.5,u:0});sendSlots();refreshAll();buildMatrix();};
  cellEl.appendChild(h('div',{class:'row',style:'align-items:center;gap:8px'},[h('b',{text:SRCNAME[src]+'  >  '+grp,style:'color:'+srcColor(src)}),h('span',{class:'sp'}),
    h('button',{class:'btn sm on',text:'+ Add route here',onclick:()=>addHere()})]));
  for(const sl of mine)cellEl.appendChild(routeRow(sl,{noSrc:true,only:grp,re:()=>{buildGrid();drawCellEd();}}));if(!mine.length)cellEl.appendChild(h('div',{class:'row',style:'align-items:center;gap:8px'},[h('button',{class:'btn sm on mplus',text:'+','data-tip':'Add a route from this source to this group.',onclick:()=>addHere()}),h('span',{class:'cap',style:'text-transform:none',text:'No route yet: press + or Add route here.'})]));}
function buildMatrix(){if(!matrixEl)return;matrixEl.innerHTML='';const cols=[h('div',{class:'col',style:'flex:1;gap:3px;min-width:0'}),h('div',{class:'col',style:'flex:1;gap:3px;min-width:0'})];
  const plus=h('button',{class:'btn sm on mplus',text:'+','data-tip':'Add a route: Env 2 to Filter 1 cutoff. Change both in its row.',onclick:()=>{if(S.slots.length>=64){toast('Matrix is full');return;}S.slots.push({s:'e2',d:'f1.cut',a:.5,u:0});sendSlots();refreshAll();buildMatrix();}});
  let lastCol=0;S.slots.forEach((s,i)=>{lastCol=i<Math.max(8,Math.ceil(S.slots.length/2))?0:1;cols[lastCol].appendChild(routeRow(s));});
  cols[lastCol].appendChild(h('div',{class:'row',style:'align-items:center;gap:8px'},[plus].concat(S.slots.length?[]:[h('span',{class:'cap',style:'text-transform:none',text:'No routes yet. Press +, or drag a modulator circle onto any knob.'})]))); // + sits under the last route
  matrixEl.append(...cols);const cnt=$('#slotcount');if(cnt)cnt.textContent=S.slots.length+' / 64';buildGrid();drawCellEd();}
setRebuildMatrix(buildMatrix);
function matrixPanel(){matrixEl=h('div',{class:'row mlist',style:'gap:12px;align-items:flex-start'});gridEl=h('div',{class:'mgrid'});cellEl=h('div',{class:'col mcell'});
  const gridWrap=h('div',{class:'col',style:'gap:8px'},[gridEl,cellEl]);const body=h('div',{class:'col',style:'gap:6px;width:100%'},[matrixEl,gridWrap]);const mat=panel('MATRIX',[body],'flex:1');
  const setMode=m=>{matrixMode=m;gridWrap.style.display=m==='grid'?'':'none';matrixEl.style.display=m==='list'?'':'none';$$('b',seg0).forEach((b,i)=>b.classList.toggle('on',['list','grid'][i]===m));};
  const seg0=h('div',{class:'seg','data-tip':'Routes: every route as a row you can edit. Grid: a source on top, a target group on the left; click a cell to edit it below.'},[h('b',{text:'Routes',onclick:()=>setMode('list')}),h('b',{text:'Grid',onclick:()=>setMode('grid')})]);
  mat.firstChild.append(h('span',{class:'sp'}),seg0,h('span',{id:'slotcount',class:'mono cap',text:'0 / 64'}),
    h('button',{class:'btn sm on',text:'+ Add route','data-tip':'Add a route: Env 2 to Filter 1 cutoff. Change both in its row.',onclick:()=>{if(S.slots.length>=64){toast('Matrix is full');return;}S.slots.push({s:'e2',d:'f1.cut',a:.5,u:0});sendSlots();refreshAll();buildMatrix();setMode('list');}}),
    h('button',{class:'btn sm',text:'Clear all','data-tip':'Remove every modulation route.',onclick:()=>{S.slots=[];sendSlots();refreshAll();buildMatrix();}}));
  buildMatrix();setMode('list');return mat;}
function modPage(){const pg=h('div',{class:'page','data-page':'mod',style:'flex-direction:column'});pg.append(matrixPanel());return pg;}
PAGES.mod=modPage;
