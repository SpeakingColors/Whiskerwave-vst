// Same output as tests/speech_compile.cpp, from the mockup engine
const fs=require('fs');eval(fs.readFileSync(process.argv[2],'utf8'));const G={};WWMAKE(G);
for(const line of fs.readFileSync(0,'utf8').split('\n')){if(line===''&&false)continue;const P=G.spCompile(line);let o=P.ids.map(i=>G.SP_NAMES[i]).join(' ')+(P.ids.length?' ':'')+'|';
 for(const s of P.segS)o+=' '+s.a+'-'+s.b+':'+s.s;o+=' |';for(let k=0;k<P.row.length;k+=13)o+=' '+P.row[k]+','+P.row[k+1];console.log(o);}
