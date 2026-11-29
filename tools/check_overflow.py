#!/usr/bin/env python3
# Overflow check of the mockup: every page (with its variants) and every effect module (every mode of every list parameter).
# A control "overflows" when it sticks out of the panel or module that holds it, or when a panel clips its content.
# Usage: python3 tools/check_overflow.py /abs/path/whiskerwave.html [report.json]
import asyncio, json, sys
from playwright.async_api import async_playwright
JS = r"""
(rootSel)=>{const root=document.querySelector(rootSel);if(!root)return ['no root'];const out=[];const vis=e=>{const r=e.getBoundingClientRect();if(r.width<=0||r.height<=0)return false;const cs=getComputedStyle(e);return cs.visibility!=='hidden'&&cs.display!=='none'&&+cs.opacity>0;};
 const holder=e=>{for(let a=e.parentElement;a&&a!==document.body;a=a.parentElement){const cs=getComputedStyle(a);if(cs.overflow!=='visible'||cs.overflowX!=='visible'||/\b(pn|node|fxg|fxmod|pbox)\b/.test(a.className))return a;}return null;};
 const lab=e=>(e.tagName.toLowerCase()+(e.className&&typeof e.className==='string'?'.'+e.className.split(' ').join('.'):'')+(e.dataset&&e.dataset.p?'['+e.dataset.p+']':'')+' "'+(e.textContent||'').trim().slice(0,24)+'"');
 for(const e of root.querySelectorAll('*')){if(!vis(e)||e.closest('[data-native]')||e.closest('#dlg'))continue;const a=holder(e);if(!a||a===root)continue;const r=e.getBoundingClientRect(),q=a.getBoundingClientRect();if(e.tagName==='OPTION'||e.tagName==='path'||e.tagName==='svg')continue;
  if(r.right>q.right+1.5||r.bottom>q.bottom+1.5||r.left<q.left-1.5||r.top<q.top-1.5)out.push('sticks out: '+lab(e)+' in '+lab(a)+' by '+[Math.round(r.right-q.right),Math.round(r.bottom-q.bottom),Math.round(q.left-r.left),Math.round(q.top-r.top)].join(','));}
 for(const a of root.querySelectorAll('.pn,.node,.fxg,.fxmod')){if(!vis(a)||a.closest('[data-native]'))continue;if(a.scrollWidth>a.clientWidth+1.5||a.scrollHeight>a.clientHeight+1.5)out.push('clipped: '+lab(a)+' content '+a.scrollWidth+'x'+a.scrollHeight+' box '+a.clientWidth+'x'+a.clientHeight);}
 return out.slice(0,25);}
"""
async def main():
    path = sys.argv[1]; rep = {}
    async with async_playwright() as p:
        b = await p.chromium.launch(); pg = await b.new_page(viewport={'width': 1700, 'height': 1100}); errs = []
        pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto('file://' + path); await pg.wait_for_timeout(1200)
        await pg.evaluate("()=>{VIEW.zoom=950/900;fit();setV('b.on',1);setV('c.on',1);}"); await pg.wait_for_timeout(200)
        tabs = await pg.evaluate("()=>[...document.querySelectorAll('#tabs [data-page]')].map(e=>e.dataset.page)")
        for t in tabs:
            await pg.evaluate("(t)=>document.querySelector('#tabs [data-page=\"'+t+'\"]').click()", t); await pg.wait_for_timeout(350)
            rep['page ' + t] = await pg.evaluate(JS, '#pages')
        await pg.evaluate("(t)=>document.querySelector('#tabs [data-page=\"sound\"]').click()"); await pg.wait_for_timeout(300)
        for name, js in [('sample mode', "()=>{setV('a.eng',1);setV('b.eng',1);setV('c.eng',1);}"), ('algorithm mode', "()=>{setV('a.eng',3);setV('b.eng',3);setV('c.eng',3);}"), ('speech algorithm', "()=>{for(const k of 'abc')setV(k+'.alg',7);}"), ('back', "()=>{for(const k of 'abc')setV(k+'.alg',0);setV('a.eng',0);setV('b.eng',0);setV('c.eng',0);}")] + [('modulator mode %d' % m, "()=>setV('e1.mode',%d)" % m) for m in (1, 2, 3, 4, 5, 0)]:
            await pg.evaluate(js); await pg.wait_for_timeout(250)
            if name != 'back': rep['sound, ' + name] = await pg.evaluate(JS, '#pages')
        await pg.evaluate("(t)=>document.querySelector('#tabs [data-page=\"fx\"]').click()"); await pg.wait_for_timeout(300)
        specs = await pg.evaluate("()=>Object.values(FXDEF).map(f=>({type:f.type,lists:f.order.filter(p=>p.list).map(p=>({key:p.key,n:p.list.length}))}))")
        n = 0
        for sp in specs:
            variants = [None] + [(l['key'], i) for l in sp['lists'] for i in range(l['n'])]
            for v in variants[:14]:
                await pg.evaluate("(a)=>{const [ty,v]=a;S.chains.mst.length=0;addFx(S.chains.mst,ty);const n=S.chains.mst[0];if(v)n.p[v[0]]=v[1];chainChanged();}", [sp['type'], v]); await pg.wait_for_timeout(180)
                r = await pg.evaluate(JS, '#pages [data-page=fx]'); n += 1
                if r: rep['fx %s%s' % (sp['type'], '' if not v else ' %s=%d' % (v[0], v[1]))] = r
        rep['_checked'] = {'pages': len(tabs), 'fx variants': n, 'js errors': errs[:5]}
        await b.close()
    json.dump(rep, open(sys.argv[2] if len(sys.argv) > 2 else '/tmp/overflow.json', 'w'), indent=1)
    bad = {k: v for k, v in rep.items() if not k.startswith('_') and v}
    print(rep['_checked']); print(len(bad), 'places with problems')
    for k, v in list(bad.items())[:60]: print('-', k, '|', v[0][:170], '(+%d)' % (len(v) - 1) if len(v) > 1 else '')
asyncio.run(main())
