/* ===== more effect presets (starting points written from the recipe notes, level-checked only, not heard) and groups for the new effects ===== */
(function(){const add=(t,l)=>{FXMOD[t]=FXMOD[t]||[];for(const e of l)if(!FXMOD[t].some(x=>x[0]===e[0]))FXMOD[t].push(e);};
add('wider',[['Mono safe 50%',{mode:1,amt:.5,size:12,bass:120},'New width that disappears completely in mono.'],['Mono safe wide',{mode:1,amt:.9,size:18,width:1.2,bass:150},'A lot of mono safe width for leads and pads.'],
 ['Stereoize pad',{mode:4,amt:.7,bass:140},'Turns a centred pad into a wide one, mono safe.'],['Doubler lead',{mode:3,amt:.55,size:16,bass:180},'Two moving copies left and right: a doubled lead.'],['Haas 12 ms',{mode:2,amt:1,size:12,bass:160},'Classic Haas width. Check it in mono.'],
 ['Disperse soft',{mode:5,amt:.5,bass:120},'Soft smear, different left and right.'],['Just wider 130%',{mode:0,width:1.3,bass:120},'Only lifts the sides that are already there.'],['Narrow for bass',{mode:0,width:.4,bass:200},'Pulls a wide bass towards the centre.']]);
add('mbw',[['Mono bass, open top',{wl:0,wm:1,wh:1.3},'The safe default: mono lows, wider highs.'],['Lead wide top',{x1:200,x2:3000,wl:0,wm:1.1,wh:1.6,st:.2},'Leads that open up above 3 kHz.'],['Pad full wide',{x1:120,wl:.3,wm:1.5,wh:1.8,st:.4},'Big pad that stays solid below 120 Hz.'],
 ['Supersaw spread',{x1:180,x2:2200,wl:0,wm:1.3,wh:1.7,sd:.15},'Extra spread on a supersaw, a little side drive for density.'],['Mono below 200',{x1:200,wl:0,wm:1,wh:1},'Only makes the bass mono.'],['Stereoize mono source',{x1:160,wl:0,wm:1,wh:1,st:.8},'Width for a sound that has none, mono safe.'],
 ['Thick sides',{wl:0,wm:1.2,wh:1.4,sd:.5,md:.15,out:-1.5},'Driven sides: louder, denser width.'],['Tight centre',{wl:0,wm:.7,wh:1.1,md:.3},'Narrower mids with a driven centre: forward and punchy.']]);
add('voc',[['Narrow robot',{carrier:0,bands:1,bw:.45,att:2,rel:40},'Narrow ringing bands: hard, classic robot.'],['Dark old robot',{carrier:1,bands:0,bw:.7,hi:4500,rel:90},'Eight bands, pulse carrier, no top: 70s machine.'],['Telephone bot',{carrier:0,bands:1,lo:300,hi:3500,bw:.8},'Only the telephone range.'],
 ['Hollow mids',{carrier:0,bands:2,g3:-18,g4:-18,g5:-12},'The middle zones pulled out: hollow and nasal.'],['Sizzle top',{carrier:0,bands:3,g7:6,g8:9,unvoiced:.4},'Bright zones pushed, breath added.'],['Alien shift up',{carrier:0,bands:2,shift:7,bw:.6,spread:.8},'Shape moved up a fifth: small and strange.'],
 ['Monster shift down',{carrier:0,bands:2,shift:-9,tune:-12,bw:1.6,gain:2},'Shape moved down, carrier an octave lower: huge.'],['Whistling comb',{carrier:0,bands:3,bw:.3,rel:120},'24 very narrow bands that whistle.'],['Noise ghost',{carrier:2,bands:3,bw:1.4,rel:200,g1:-12},'Noise carrier with long release: a ghost of the sound.'],['Choir machine',{carrier:3,bands:3,bw:1.3,rel:160,spread:1},'Chord carrier, wide bands: synthetic choir.']]);
add('tune',[['Robot one note',{key:0,scale:12,speed:0,amount:1},'Every note snaps to C in any octave: flat robot speech.'],['Cyborg fifths',{key:0,scale:11,speed:0,amount:1},'Snaps to root and fifth only.'],['Alien up a fifth',{scale:0,speed:0,shift:7,mix:.5},'A hard tuned copy a fifth above.'],
 ['Monster octave down',{scale:0,speed:0,shift:-12,win:80},'One octave down with a long window: big and rough.'],['Demon detune',{scale:0,speed:0,shift:-7,fine:-35,win:70,mix:.6},'A low, sour copy under the sound.'],['Tiny creature',{scale:0,speed:0,shift:12,win:30},'One octave up with a short window.'],
 ['Drunk whole tone',{key:0,scale:10,speed:120,amount:1},'Slides slowly onto a whole tone scale.'],['Soft correct',{scale:1,speed:90,amount:.6},'Gentle pull towards the major scale.']]);
add('talk',[['Robot steps',{mode:1,sync:5,steps:4,s1:0,s2:2,s3:3,s4:1,glide:0,res:.85,drive:10},'Four hard vowel steps in sixteenths.'],['Alien babble',{mode:1,sync:6,steps:8,s1:2,s2:4,s3:1,s4:3,s5:0,s6:2,s7:4,s8:1,glide:.15,shift:.6,res:.9},'Eight fast steps, formants shifted up.'],
 ['Monster growl',{mode:0,rate:.6,steps:2,s1:3,s2:4,shift:-.8,res:.8,drive:20},'Slow O to U with formants far down and heavy drive.'],['Giant',{mode:3,pos:.3,shift:-1,res:.7,drive:14},'Fixed vowel, lowest formants: a giant throat.'],['Tiny creature',{mode:0,rate:6,steps:2,s1:2,s2:1,shift:1,res:.8},'Fast I to E with formants all the way up.'],
 ['Envelope talk',{mode:2,sens:24,res:.75,drive:8},'The vowel follows how hard you play.'],['Slow choir ah-oh',{mode:0,rate:.25,steps:2,s1:0,s2:3,glide:1,res:.5},'Slow, soft vowel morph.']]);
add('split',[['Sub / rest at 120',{x1:120},'Two bands: split the sub from everything else.'],['Three way 150 / 2.5k',{x1:150,x2:2500},'Low, mid and high.'],['Four way 120 / 800 / 5k',{x1:120,x2:800,x3:5000},'Sub, low mid, high mid and air.'],['Vocal range 300 / 3k',{x1:300,x2:3000},'Isolates the middle where the voice of a lead sits.'],['Air band 8k',{x1:150,x2:8000},'A top band for air only.']]);
Object.assign(FXG,{purrvc:[['Tube','tube volt'],['Drive','gain colour voicing variation'],['EQ','low lmid hmid high'],['Comp','thr ratio'],['Out','match out']],wider:[['Mode','mode'],['Width','width amt size'],['Low end','bass']],mbw:[['Splits','x1 x2'],['Width','wl wm wh'],['Make width','st'],['Drive','md sd'],['Out','out']],
 voc:[['Carrier','carrier tune'],['Bands','bands bw shift'],['Range','lo hi'],['Time','att rel hold'],['Out','unvoiced spread gain'],['Zones low to high','g1 g2 g3 g4 g5 g6 g7 g8']]});
const S3=(p,b)=>['split',p,{n:b.length,b}];
FXCHAINS['Band Split']={
 'Mono sub, driven mids, wide air':{d:'Three bands on the main output: the sub stays clean and mono, the mids get soft drive, the top gets gloss and mono safe width.',mst:[S3({x1:150,x2:2500},[[FXM('image','Mono')],[['fat',{}]],[FXM('exciter','Radio gloss'),['wider',{mode:1,amt:.5}]]])]},
 'Reverb on the highs only':{d:'Two bands: a plate on everything above 800 Hz, the low end stays dry and tight.',mst:[S3({x1:800},[[],[['verb',{type:1,decay:2.2,mix:.35}]]])]},
 'Phaser in the mids':{d:'Only the middle band goes through the phaser: movement without a wobbling bass.',mst:[S3({x1:200,x2:3000},[[],[['phaser',{}]],[]])]},
 'Delay throws on top':{d:'Ping-pong echoes above 1.5 kHz only.',mst:[S3({x1:1500},[[],[['delay',{mode:1,mix:.3}]]])]},
 'Chorus top, tight low':{d:'Chorus above 300 Hz, compressor below.',mst:[S3({x1:300},[[['comp',{}]],[FXM('chorus','Wide classic')]])]},
 'Four band tone stack':{d:'Four bands, each with its own level trim and an effect: weight, body drive, presence, air.',mst:[S3({x1:120,x2:800,x3:5000,g1:1,g4:1.5},[[['subx',{}]],[['fat',{}]],[],[FXM('exciter','Radio gloss')]])]}};
FXCHAINS['Mix ready']={
 'Lead: sits in the mix':{d:'Low cut, tamed highs, mono lows with an open top, a little hall and delay on the sends.',t0:[['eq',{hp:140,m1f:280,m1g:-2,m1q:1.2}],FXM('mbc','Lead tame highs'),['mbw',{x1:200,x2:3000,wl:0,wm:1.1,wh:1.5}]],x1:[['verb',{type:2,decay:3.2,pre:35,lc:350,mix:1}]],x2:[['delay',{mode:1,syncl:11,syncr:11,fb:.35,lc:450,hc:4500,mix:1}]],p:SEND('t0',.2,.15)},
 'Bass: solid and mono':{d:'Sub rumble cut, mono below 150 Hz, gentle compression, a touch of drive for small speakers.',t0:[['eq',{hp:30}],['mbw',{x1:150,wl:0,wm:.6,wh:1}],['comp',{}],['fat',{mix:.3}]]},
 'Pad: wide and out of the way':{d:'Low cut at 180 Hz, mids dipped for the lead, stereoize and a long hall.',t0:[['eq',{hp:180,m1f:1800,m1g:-2.5,m1q:.9}],['mbw',{x1:180,wl:0,wm:1.4,wh:1.8,st:.4}]],x1:[['verb',{type:2,decay:5,pre:25,lc:300,mix:1}]],p:SEND('t0',.3,0)},
 'Pluck: tight with space':{d:'Low cut, light squeeze, mono safe width, dotted echoes and a plate on the sends.',t0:[['eq',{hp:160}],FXM('squeeze','Lead glue 25%'),['wider',{mode:1,amt:.4,bass:180}]],x1:[['verb',{type:1,decay:1.8,pre:20,lc:400,mix:1}]],x2:[['delay',{mode:1,syncl:11,syncr:11,fb:.3,lc:500,hc:5000,mix:1}]],p:SEND('t0',.18,.2)},
 'Master: clean and loud':{d:'On the main output: gentle multiband control, MB Comp Limiter glue, then the Maximizer.',mst:[['mbc',{mix:.5}],['dmaster',{}],['maxi',{}]]},
 'Master: wide and safe':{d:'On the main output: mono lows, open top, then the Maximizer.',mst:[['mbw',{}],['maxi',{}]]}};
FXCHAINS['Robot, alien, monster']={
 'Robot':{d:'One note autotune into a narrow vocoder, then a light crusher: flat machine speech.',t0:[FXM('tune','Robot one note'),FXM('voc','Narrow robot'),['crush',{bits:10,rate:3,mix:.35}]]},
 'Alien':{d:'Fast vowel babble with shifted formants, a frequency shifter and mono safe width.',t0:[FXM('talk','Alien babble'),['fshift',{shift:140,fb:.3,spread:.2,mix:.5}],['wider',{mode:1,amt:.6}]]},
 'Monster':{d:'An octave down, a growling low vowel and heavy drive.',t0:[FXM('tune','Monster octave down'),FXM('talk','Monster growl'),['fat',{}]]},
 'Cyborg choir':{d:'Fifths only autotune into the chord vocoder with a hall on the send.',t0:[FXM('tune','Cyborg fifths'),FXM('voc','Choir machine')],x1:[['verb',{type:3,decay:5,mix:1}]],p:SEND('t0',.3,0)},
 'Tiny creature':{d:'An octave up with fast high vowels.',t0:[FXM('tune','Tiny creature'),FXM('talk','Tiny creature')]},
 'Demon':{d:'A sour low copy, ring modulation and a dark vocoder.',t0:[FXM('tune','Demon detune'),['ring',{freq:55,wave:0,mix:.35}],FXM('voc','Monster shift down')]}};
})();
(function(){const add=(t,l)=>{FXMOD[t]=FXMOD[t]||[];for(const e of l)if(!FXMOD[t].some(x=>x[0]===e[0]))FXMOD[t].push(e);};
add('purr',[['Big synth hall',{type:1,decay:.7,size:1.2,pre:25,damp:6500,mod:.5,lc:150},'A large smooth hall for leads and pads.'],['Velvet lead',{type:2,decay:.65,size:1,pre:30,color:.2,mod:.6,lc:200},'The lush two hall reverb, a little bright.'],
 ['Bright plate',{type:0,decay:.5,pre:10,damp:9000,lc:180},'Dense plate for plucks and stabs.'],['Shimmer pad bloom',{type:1,decay:.85,size:1.3,shim:.45,spit:12,shim2:.2,spit2:7,mod:.6,lc:200,hc:9000},'Octave and fifth shimmer rising out of a long hall.'],
 ['Octave shimmer plate',{type:0,decay:.7,shim:.5,spit:12,lc:250},'Classic octave up shimmer on a plate.'],['Dark sub shimmer',{type:1,decay:.8,shim:.4,spit:-12,damp:3000,lc:60},'An octave down swell under the sound.'],
 ['Lexicat hall',{lex:1,lmode:0,decay:.65,size:1,bass:1.2,shape:.4,diff:.75,spin:.5,pre:20,lc:120},'Lexicat alone: a classic studio hall with a longer low end.'],['Lexicat random hall',{lex:1,lmode:1,decay:.7,spin:.7,shape:.5,lc:150},'The random hall: wandering, never metallic.'],
 ['Hall plus Lexicat',{type:1,lex:.5,lmode:0,decay:.65,pre:25,lc:150},'Both engines side by side: very dense.'],['Small room',{type:3,decay:.4,size:.8,pre:5,damp:7000,lc:150},'A short room that just adds space.'],['Chamber keys',{type:4,decay:.5,pre:12,damp:6000,lc:140},'A warm chamber for keys and plucks.'],
 ['Arena lead',{type:5,decay:.6,pre:60,lc:250,hc:8000},'A huge dark arena behind a lead.'],['Spring boing',{type:6,decay:.5,special:.8,lc:200,hc:6000},'Spring tank with a lot of boing.'],['Gated 80s',{type:7,decay:.7,special:.35,lc:150},'Big tail cut off shortly after the sound stops.'],
 ['Reverse swell',{type:8,decay:.6,special:.6,lc:200},'The tail plays backwards and swells into the next note.'],['Trance breakdown',{type:2,decay:.9,size:1.4,pre:40,shim:.25,spit:12,mod:.7,lc:250,hc:8000},'Very long and wide for breakdowns.']]);
Object.assign(FXG,{purr:[['Space','type decay size pre'],['Tone','damp mod color special'],['Shimmer','shim spit shim2 spit2'],['Lexicat','lex lmode bass shape diff spin'],['Wet filters','lc hc']]});
FXCHAINS['Mix ready']['Send reverb: Purrrverb hall']={d:'Purrrverb on FX 1 as a shared hall, fully wet, low cut so it stays out of the bass. Turn up To FX 1 on the tracks.',x1:[['purr',{type:1,decay:.7,size:1.2,pre:30,lc:250,hc:9000,mix:1}]],p:SEND('t0',.25)};
FXCHAINS['Mix ready']['Send reverb: shimmer']={d:'Purrrverb shimmer on FX 1, fully wet.',x1:[['purr',{type:1,decay:.85,shim:.45,spit:12,shim2:.2,spit2:7,lc:300,hc:9000,mix:1}]],p:SEND('t0',.3)};
})();
(function(){const add=(t,l)=>{FXMOD[t]=FXMOD[t]||[];for(const e of l)if(!FXMOD[t].some(x=>x[0]===e[0]))FXMOD[t].push(e);};const st=(k,a)=>{const o={};a.forEach((v,i)=>o[k+(i+1)]=v);return o;};
add('sdelay',[['Filter climb',Object.assign({time:3,fb:.55,at:5,asp:3,amd:0,agl:.2,bt:0},st('a',[0,.14,.28,.42,.57,.71,.85,1])),'Each echo sits higher in the band pass than the one before.'],
 ['Dub darkening',Object.assign({time:2,fb:.65,at:3,apre:1,aamt:.8,asp:2,agl:.5,bt:0},st('a',[.9,.8,.7,.6,.5,.4,.3,.2])),'Low pass inside the loop: every repeat gets darker.'],
 ['Gated echoes',Object.assign({time:4,fb:.6,at:1,asp:4,agl:0,bt:0},st('a',[1,0,1,1,0,1,0,1])),'The steps switch the echoes on and off as a rhythm.'],
 ['Ping-pong pan dance',Object.assign({time:3,fb:.5,pp:0,at:2,asp:3,amd:2,agl:.3,bt:0},st('a',[0,.3,.6,1,.8,.5,.2,.1])),'The steps throw the echoes around the stereo field.'],
 ['Crushed tail',Object.assign({time:3,fb:.6,at:7,apre:1,aamt:.6,asp:3,bt:4,bamt:.5,bsp:2},st('a',[0,.1,.2,.4,.6,.8,.9,1]),st('b',[0,.2,.4,.6,.8,1,.6,.3])),'Crusher inside the loop: the repeats fall apart. High pass steps thin them out.'],
 ['Robot ring echoes',Object.assign({time:4,fb:.5,at:6,aamt:.8,asp:4,amd:3,agl:0,bt:1,bsp:4},st('a',[.2,.5,.3,.8,.4,.9,.1,.6]),st('b',[1,.6,1,.4,1,.7,1,.3])),'Ring mod pitch jumps at random from echo to echo.'],
 ['Flanged throws',Object.assign({time:2,fb:.55,at:9,aamt:.8,asp:1,agl:.8,bt:0},st('a',[0,.2,.5,.8,1,.7,.4,.1])),'A slow flanger sweep over the echoes.'],
 ['Drive swell',Object.assign({time:3,fb:.5,at:8,aamt:.7,asp:2,agl:.6,bt:3,bsp:2,bgl:.6},st('a',[0,.2,.4,.6,.8,1,.5,.2]),st('b',[.3,.5,.7,.9,1,.8,.6,.4])),'Drive and a low pass rise and fall together.'],
 ['Sixteenth chopper',Object.assign({time:4,fb:.35,at:1,asp:4,agl:0,amd:2,bt:5,bsp:4,bmd:1},st('a',[1,.2,.8,0,1,.4,.7,0]),st('b',[.1,.3,.5,.7,.9,.7,.5,.3])),'Fast gate plus a band pass moving the other way.'],
 ['Plain eighth ping-pong',{time:3,fb:.45,pp:1,at:0,bt:0},'Both slots off: a normal ping-pong delay.']]);
Object.assign(FXG,{sdelay:[['Delay','time fb pp'],['Tone','lc hc'],['Slot A','at aamt asp amd agl apre'],['Slot B','bt bamt bsp bmd bgl bpre']]});
FXCHAINS['Creative']=FXCHAINS['Creative']||{};
FXCHAINS['Creative']['Step Delay layers']={d:'Two Step Delays one after the other: filtered eighths into gated sixteenths. Stack more for more layers.',t0:[FXM('sdelay','Filter climb'),FXM('sdelay','Gated echoes')]};
FXCHAINS['Creative']['Step Delay per band']={d:'Band Split with a different Step Delay in the mids and in the highs, the lows stay dry.',mst:[['split',{x1:250,x2:3000},{n:3,b:[[],[FXM('sdelay','Dub darkening')],[FXM('sdelay','Ping-pong pan dance')]]}]]};
})();
/* Mid / Side starting points, written from the M/S notes in the shared repo (mixing/mid-side-and-stereo-processing.md). AI-written ideas, level checked only, not heard. */
(function(){const add=(t,l)=>{FXMOD[t]=FXMOD[t]||[];for(const e of l)if(!FXMOD[t].some(x=>x[0]===e[0]))FXMOD[t].push(e);};
add('split',[['Mid / Side',{mode:1},'Part 1 is the centre, part 2 the stereo edges. Each gets its own chain.'],['Mid / Side, sides down 3 dB',{mode:1,g2:-3},'Narrower: the sides 3 dB quieter.'],['Mid / Side, sides up 3 dB',{mode:1,g2:3},'Wider: the sides 3 dB louder.']]);
add('chorus',[['Sides only',{wmid:0,wside:1,mix:.7},'Chorus on the stereo edges only: wide, the centre pitch stays solid.']]);
add('phaser',[['Sides only, slow',{rate:.25,wmid:0,wside:1,mix:.7},'Slow sweep on the edges only, the centre never thins out.']]);
add('verb',[['Sides only hall',{type:2,decay:3.8,lc:300,wmid:.15,wside:1,mix:.55},'The hall washes out to the edges, the lead stays in front.']]);
add('purr',[['Sides only shimmer',{type:1,decay:.8,shim:.4,spit:12,lc:300,wmid:.1,wside:1,mix:.6},'A shimmer hall on the edges, almost none in the centre.']]);
add('delay',[['Sides only dotted',{mode:1,syncl:11,syncr:11,fb:.35,lc:450,wmid:0,wside:1,mix:.4},'Echoes bounce on the edges only: fast melodies stay clear in the centre.']]);
add('crush',[['Side sparkle',{bits:12,rate:3,wmid:0,wside:1,mix:.45},'Crunch only on the edges; the centre stays clean.']]);
add('fat',[['Centre punch',{wmid:1,wside:0},'Saturation on the centre only.']]);
const M=(b)=>['split',{mode:1},{n:2,b}];
FXCHAINS['Mid / Side']={
 'Wide chorus, solid centre':{d:'Chorus and a hall only on the sides; the centre stays dry and in front.',t0:[M([[],[FXM('chorus','Wide classic'),['verb',{type:2,decay:3.5,lc:300,mix:.5}]]])]},
 'Stadium supersaw':{d:'Mid: warm drive. Side: harder drive, OTT style squeeze and dotted echoes.',t0:[M([[['fat',{mix:.4}]],[['dist',{drive:14,mix:.6}],FXM('squeeze','Lead glue 25%'),['delay',{mode:1,syncl:11,syncr:11,fb:.35,lc:500,mix:.35}]]])]},
 'Dream stage':{d:'Mid: a short room. Side: chorus, a long shimmer hall and air.',t0:[M([[['verb',{type:0,decay:.8,mix:.1}]],[FXM('chorus','Wide classic'),['purr',{type:1,decay:.8,shim:.35,spit:12,lc:300,mix:.55}],['eq',{hg:2.5}]]])]},
 'Boss bass edges':{d:'Below the split the bass stays mono; the sides get a talking vowel, phaser and crunch.',t0:[['mbw',{x1:130,wl:0,wm:1,wh:1}],M([[],[['vowel',{}],['phaser',{mix:.6}],['crush',{bits:10,rate:3,mix:.45}]]])]},
 'Clean centre, sparkly edges':{d:'Mid untouched. Side: high shelf and crunch for console sparkle.',t0:[M([[],[['eq',{hg:3}],['crush',{bits:12,rate:3,mix:.4}]]])]},
 'Narrow for the mix':{d:'Sides 3 dB down and a low cut on the sides only.',t0:[['split',{mode:1,g2:-3},{n:2,b:[[],[['eq',{hp:300}]]]}]]}};
})();
(function(){const add=(t,l)=>{FXMOD[t]=FXMOD[t]||[];for(const e of l)if(!FXMOD[t].some(x=>x[0]===e[0]))FXMOD[t].push(e);};
add('thick',[['Transparent',{amount:.3,rel:1.4,char:0,weight:0,density:.2,body:0,silk:.1,out:0},'Only the opto leveller and a little density: steadier and fuller, no colour.'],
 ['Thick lead',{amount:.5,rel:1.2,char:1,weight:.35,density:.35,body:1.5,silk:.25,out:0},'Warm tube weight and density for leads and supersaws that must sit in front.'],
 ['Silky pad',{amount:.4,rel:2.4,char:1,weight:.2,density:.45,body:1,silk:.45,out:0},'Slow release and silk: pads get dense and smooth, the top stays soft.'],
 ['Solid bass',{amount:.45,rel:.8,char:2,weight:.3,density:.25,body:0,silk:.1,out:0},'Transformer weight with no body lift, so the low end gets firm, not boomy.'],
 ['Vocal glue',{amount:.55,rel:1.6,char:1,weight:.15,density:.3,body:.8,silk:.3,out:0},'Evens out vocoder, talkbox and tune voices so every word sits at the same level.'],
 ['Heavy and dark',{amount:.7,rel:2,char:2,weight:.6,density:.5,body:2.5,silk:.5,out:-1},'A lot of everything: heavy, dense and dark. Use the Mix knob to blend it in.']]);
Object.assign(FXG,{thick:[['Leveller','amount rel'],['Colour','char weight'],['Fill','density body silk'],['Out','out']]});
add('lapcat',[['Default',{peak:35,gain:20,mode:0,emph:0,link:1,quality:0,mix:1},'The LapCat starting point: gentle levelling with about 8 dB of make-up.'],
 ['Thicken Lead Gentle',{peak:42,gain:13,mode:0,mix:1},'Supersaw leads that are held: steadier and fuller without losing the attack.'],
 ['Thicken Lead Heavy',{peak:58,gain:22,mode:1,mix:1},'The thick hard dance super lead: Limit mode holds every note at the same weight.'],
 ['Thicken Pad Glue',{peak:55,gain:14,emph:15,mode:0,mix:1},'Supersaw pads glued into one solid sheet.'],
 ['Thicken Parallel Punch',{peak:70,gain:37,mode:1,mix:.4},'Heavy levelling blended under the dry sound: stabs keep their punch and gain body.'],
 ['Start Here',{peak:50,gain:14,mode:0,mix:1},'An even, all round setting to start from.'],
 ['Hoover Leveler',{peak:52,gain:20,mode:1,emph:25,mix:1},'Hoovers and wide leads in hard dance: holds the level, listens more to the top.'],
 ['Chord Stab Leveler',{peak:62,gain:7,mode:1,mix:1},'Chord stabs at one clear level, so every hit speaks.'],
 ['Bass Glue',{peak:38,gain:9,mode:0,mix:1},'Bass lines get even without losing the low end.'],
 ['Bass Hold',{peak:55,gain:25,mode:1,mix:1},'Long bass notes hold their level to the end.'],
 ['Kick Leveler',{peak:50,gain:21,mode:1,mix:.7},'Synth kicks at one level, partly blended with the dry hit.'],
 ['Piano Sustain',{peak:48,gain:7,mode:0,mix:1},'Keys and pianos ring out longer and smoother.'],
 ['Vocal Leveler',{peak:45,gain:13,mode:0,mix:1},'Speech, vocoder and choir voices sit at one level.'],
 ['Bright Vocal',{peak:40,gain:9,emph:35,mode:0,mix:1},'Levels the bright part more, so voices stay open but never sharp.'],
 ['Parallel Squeeze',{peak:75,gain:46,mode:1,mix:.35},'Very heavy levelling blended in low: density without squashing.']]);
add('charfx',[['Default','type:0,amount:.5','Warm Boost at half: fuller and softly driven.'],['Analog Glow','type:0,amount:.8','A thick warm low end, like an old analog synth output.'],['Old Tape Colour','type:2,amount:.7','Darker and rounder, like a sound printed to old gear.'],['Dusty Vintage','type:3,amount:.8','Narrow band, mid forward and dusty: older still.'],['Open Pad','type:4,amount:.7','Air and width for pads.'],['Lead Forward','type:5,amount:.6','A lead that sits in front of the mix.'],['Bass Weight','type:6,amount:.6','More body under a bass.'],['Wide Keys','type:7,amount:.6','Wider keys and pads, lows stay mono.'],['Little Speaker','type:8,amount:.8','A small speaker box, like a radio or a TV.']]);
add('deck',[['Default','mode:0,age:.4,drift:.3,wow:.2,flutter:.15,drop:0,noise:.2,crackle:.2,mix:1','A gently worn cassette.'],['Vapor Tape','mode:0,age:.6,drift:.6,wow:.5,flutter:.25,drop:.15,noise:.35,crackle:.1,mix:1','The classic vaporwave warble: drifting, soft and hissy.'],['VHS Memories','mode:1,age:.7,drift:.45,wow:.3,flutter:.2,drop:.3,noise:.4,crackle:0,mix:1','A tired VHS tape: soft highs, a little hum, dropouts.'],['Dusty Vinyl','mode:2,age:.5,drift:.1,wow:.35,flutter:.05,drop:0,noise:.5,crackle:.6,mix:1','A well loved record: crackle, rumble and a slow wobble.'],['Lo-Fi Keys','mode:0,age:.5,drift:.35,wow:.25,flutter:.3,drop:.05,noise:.25,crackle:.15,mix:1','For chill keys and lo-fi beats.'],['Subtle Wear','mode:0,age:.25,drift:.15,wow:.1,flutter:.08,drop:0,noise:.08,crackle:.05,mix:1','Just a touch of age.']]);
Object.assign(FXG,{charfx:[['Character','type amount'],['Tone','tune out']],deck:[['Machine','mode age'],['Motion','drift wow flutter drop'],['Noise','noise crackle']]});
Object.assign(FXG,{lapcat:[['Leveller','peak mode emph'],['Out','gain'],['Setup','link quality']]});
FXCHAINS['Mix ready']['Thick super lead (LapCat)']={d:'The LapCat 2A opto holding a supersaw lead: thick and steady, the LA-2A way.',t0:[FXM('lapcat','Thicken Lead Heavy')]};

FXCHAINS['Mix ready']['Thick and silky lead']={d:'The Thickener on the lead: full and solid, the silk keeps the top soft.',t0:[FXM('thick','Thick lead')]};})();
