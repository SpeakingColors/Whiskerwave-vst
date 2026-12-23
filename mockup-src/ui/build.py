import re,sys
d='/home/claude/ww-ui/'
t=open(d+'template.html').read()
css=open(d+'style.css').read()+'\n'+open(d+'style2.css').read()
dsp=open('/home/claude/ww-src/ww-dsp.js').read().replace('</script','<\\/script')
ui='\n'.join(open(d+f).read().replace("'use strict';\n","",1) if f=='ui1.js' else open(d+f).read() for f in ['ui1.js','ui5.js','ui6.js','ui2.js','ui2b.js','ui3.js','ui7.js','ui7b.js','ui7c.js','ui3b.js','ui3c.js','ui3d.js','ui_rolllib.js','ui_jpgen.js','ui_roll.js','ui_wform.js','ui_smp.js','ui_smpedit.js','ui_sfont.js','ui_seed.js','ui8.js','ui9.js','ui4b.js','ui4.js']).replace('</script','<\\/script')
# Text size: every size below 16 px goes through a variable, so Settings > Text size can grow small text (n + (16 - n) * k)
def fsz(t):
    f=lambda m:m.group(1)+('var(--f'+m.group(2).replace('.','_')+')' if float(m.group(2))<16 else m.group(2)+'px')
    t=re.sub(r"(font-size:\s*)([0-9.]+)px",f,t)
    return re.sub(r"(font:(?:bold |[0-9]{3} )?)([0-9.]+)px(?=[ /])",f,t)
css=fsz(css)
ui=re.sub(r"font-size:[0-9.]+px",lambda m:fsz(m.group(0)),ui)
used=sorted({x for x in re.findall(r"--f([0-9_]+)\)",css+ui)},key=lambda x:float(x.replace('_','.')))
fv=lambda k:''.join('--f%s:%gpx;'%(n,round(float(n.replace('_','.'))+(16-float(n.replace('_','.')))*k,2)) for n in used)
css=':root{'+fv(.5)+'}\nhtml.ts-s{'+fv(0)+'}\nhtml.ts-x{'+fv(.66)+'}\n'+css
import base64
fd=d+'fonts/';ff=''
for fam,w,fn in [('Barlow Condensed',400,'barlow-condensed-latin-400-normal'),('Barlow Condensed',600,'barlow-condensed-latin-600-normal'),('Barlow Condensed',700,'barlow-condensed-latin-700-normal'),('JetBrains Mono',400,'jetbrains-mono-latin-400-normal'),('JetBrains Mono',600,'jetbrains-mono-latin-600-normal')]:
    ff+="@font-face{font-family:'%s';font-style:normal;font-weight:%d;font-display:swap;src:url(data:font/woff2;base64,%s) format('woff2');}\n"%(fam,w,base64.b64encode(open(fd+fn+'.woff2','rb').read()).decode())
ff='/* Fonts: Barlow Condensed and JetBrains Mono, SIL Open Font License 1.1, embedded so the page works offline */\n'+ff
out=t.replace('/*FONTS*/',ff).replace('/*CSS*/',css).replace('/*DSP*/',dsp).replace('/*UI*/',ui)
import os
sp=d+'ww-samples.bin'
if not os.path.exists(sp): sp=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../data/ww-samples.bin')  # in the repo the pack lives in data/
smp=base64.b64encode(open(sp,'rb').read()).decode()  # the few built-in sampled instruments (see tools/make_sample_pack.py in the repo)
out=out.replace('</body>','<script type="text/plain" id="wwsmp">'+smp+'</script>\n</body>',1)
open(d+'whiskerwave.html','w').write(out)
print(len(out)//1024,'KB')
