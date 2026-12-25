/* Whiskerwave DSP core, part 1: utils, FFT, parameter registry, wavetables.
   Pure JS. Wrapped in WWMAKE(G) so the same source runs in the page, the AudioWorklet and node tests.
   Mockup engine: preview quality. The C++ plugin oversamples and uses ADAA on nonlinear stages. */
function WWMAKE(G){
'use strict';
const TAU=Math.PI*2, PI=Math.PI;
const clamp=(x,a,b)=>x<a?a:x>b?b:x;
const db2lin=d=>Math.pow(10,d/20), lin2db=x=>20*Math.log10(Math.max(x,1e-9));
const mtof=n=>440*Math.pow(2,(n-69)/12);
const lerp=(a,b,t)=>a+(b-a)*t;
G.util={clamp,db2lin,lin2db,mtof,lerp};

/* ---------- FFT (radix 2, in place, forward) ---------- */
function fft(re,im){
  const n=re.length;
  for(let i=1,j=0;i<n;i++){let bit=n>>1;for(;j&bit;bit>>=1)j^=bit;j^=bit;if(i<j){let t=re[i];re[i]=re[j];re[j]=t;t=im[i];im[i]=im[j];im[j]=t;}}
  for(let len=2;len<=n;len<<=1){
    const ang=-TAU/len,wr=Math.cos(ang),wi=Math.sin(ang),h=len>>1;
    for(let i=0;i<n;i+=len){let cr=1,ci=0;for(let k=0;k<h;k++){
      const a=i+k,b=a+h,xr=re[b]*cr-im[b]*ci,xi=re[b]*ci+im[b]*cr;
      re[b]=re[a]-xr;im[b]=im[a]-xi;re[a]+=xr;im[a]+=xi;
      const t=cr*wr-ci*wi;ci=cr*wi+ci*wr;cr=t;}}
  }
}
function ifft(re,im){const n=re.length;fft(im,re);for(let i=0;i<n;i++){re[i]/=n;im[i]/=n;}}
G.fft=fft;G.ifft=ifft;

/* ---------- parameter registry ---------- */
const PR={};
function def(key,label,min,max,d,o){PR[key]=Object.assign({key,l:label,min,max,d,k:'lin',u:'',vo:false,tip:''},o||{});return PR[key];}
const toN=(key,v)=>{const p=PR[key];if(!p)return 0;
  if(p.k==='exp')return Math.log(Math.max(v,p.min)/p.min)/Math.log(p.max/p.min);
  return (v-p.min)/((p.max-p.min)||1);};
const fromN=(key,n)=>{const p=PR[key];n=clamp(n,0,1);
  if(p.k==='exp')return p.min*Math.pow(p.max/p.min,n);
  const v=p.min+n*(p.max-p.min);
  return (p.k==='int'||p.k==='list')?Math.round(v):v;};
G.PR=PR;G.toN=toN;G.fromN=fromN;G.def=def;

const LISTS={
 fsat:['Off','Light','Soft','Medium','Hard','Digital','Shaper','Rectify','Bit Reduce','Rate Reduce','Low Pass','High Pass'],
 eng:['Wavetable','Sample','Granular','Algorithm','Classic','Grain Table','Formant Table','WT PWM','HyperSaw','VA Algo','Retro Chip'],chp:['2A03 Pulse','2A03 Triangle','2A03 Noise','2A03 Delta','VRC6 Saw','DMG Wave','DMG Noise','SN76489 Squares','SN76489 Noise','HuC6280 Wave','SID Pulse','SID Combined','SID Ring','SID Sync','YM2612 Two Op','YM2612 Brass','YM2612 Bell','YM2612 Bass','OPL2 Two Op','SPC700 Sample','Paula Sample','AY Buzzer'],chr:['Off','Octave','Fifth','Major','Minor','Sus 4','Major 7','Minor 7','Dim','Fifth Oct'],gtm:['Simple','Complex'],
 vat:['VA Sweep','VA Crunch','Spread Saw','Spread Square','Spread Triangle','PWM','PWM Dual','PWM Tri/Square','PWM Saw Nibbler','PWM Tri Squeeze','Sync Saw','Sync Square','Sync Triangle','Ring Saw','Ring Square','Ring Triangle','Ring Tri x Square','Ring Saw x Square','Ring Saw x Tri','Feral Saw','Feral Square','Feral Triangle','Fold Triangle','Filtered Noise','FM Saw','FM Square','FM Triangle','Noise AM Saw','Noise AM Square','Noise AM Tri','Nested Sync Saw','Nested Sync Square','Nested Sync Triangle','Backtrack Saw','Backtrack Square','Backtrack Triangle','Window Sync','Tin Can Saw','Tin Can Square','Tin Can Triangle'],
 alg:['FM 2-op','FM 4-op','FM 6-op','String','Modal','Vowel','Additive','Speech'],
 spm:['Whole text','Word per key','Syllable per key'],
 spr:['Never','After a pause'],
 warp:['Off','Sync','Bend +','Bend -','Bend +/-','PWM','Mirror','Asym','Quantize','Fold','Clip','Crush','Flip','Shape','Sine Fold','Rectify','Ring','Cubic','Phase Dist','Formant'],
 ustyle:['Classic','Supersaw','JP Super','Octaves','Power','Minor','HyperSaw'],
 rt:['Dry','F1','F2','F1+F2','F3','F1+F3','F2+F3','F1+F2+F3'],
 msrc:['Osc A','Osc B','Osc C','Sub','Osc D','Osc E','Osc F','Noise','Triangle','Pos Triangle','Input'],
 mmode:['Mod off','FM','AM','Ring mod','Lin FM'],
 clicks:['Off', 'Click soft', 'Click hard', 'Click tok', 'Kick punch', 'Kick hard', 'Sub thump', 'Snare crack', 'Snare tight', 'Clap', 'Rim', 'Hat closed', 'Hat open', 'Pluck soft', 'Pluck hard', 'Pluck pizz', 'Pluck glass', 'Chime', 'Zap', 'Air puff', 'Piano hammer', 'Piano tick', 'Kick click', 'Kick beater', 'Kick knock', 'Bow bite', 'Bow chiff', 'Breath chiff', 'Pick attack', 'Mallet tok', 'Key thock', 'Brass blat', 'Vinyl pop', 'Tine ping', 'Piano thump', 'Piano body', 'Piano felt', 'Pizz knock', 'Click fat', 'Hammer thud'],
 ftype:['Off','LP 12','LP 24 Ladder','LP 18 Acid','HP 12','HP 24','BP','Notch','Peak','Comb +','Comb -','Formant','Phaser'],
 frt:['Serial','Parallel'],
 lshape:['Sine','Triangle','Saw Up','Saw Down','Square','S&H','Smooth Rnd','Custom','Rnd Steps 4','Rnd Steps 8','Rnd Slew','Rnd Walk','Rnd Noise','Rnd Gate','Rnd Ramp','Chaos Lorenz','Chaos Rossler','Chaos Logistic'],
 travel:['Off','Loop','Once','Ping-pong','Env Once','Env Loop'],
 flm:['Together','Opposite','Half'],
 frn:['Retrig','Free'],
 insrc:['Audio in','Test beat'],sloop:['Off','Loop','Ping-pong'],sch:['Mono','Stereo'],vin:['Off','8-bit','Stepped','Lo-fi','PPG','12-bit','Raw','Lo-fi 64'],
 lmode:['Retrigger','Free (global)','Envelope (once)'],
 sync:['Hz','1/1','1/2','1/4','1/8','1/16','1/32','1/4T','1/8T','1/16T','1/4.','1/8.','1/16.'],
 vmode:['Poly','Mono','Legato'],cinv:['Off','Oct 1:1','Oct 1:2','Oct 1:3','Oct 1:4','Oct 1:5','Oct 1:6','Oct 1:7','Oct 2:1','Oct 2:2','Oct 2:3','Oct 2:4','Oct 2:5','Oct 2:6','Oct 2:7','Even 1:1','Even 1:2','Even 1:3','Even 1:4','Odd 1:1','Odd 1:2','Odd 1:3','Odd 1:4','Shuffle 1','Shuffle 2','Shuffle 3','Shuffle 4'],stki:['Unison','Octave up','Fifth','Octave and fifth','Octave down','Octaves up (1, 2, 3)','Fifths and octaves','Octave down and up','Power (fifth, sub)','Fourths and octaves','Wide octaves'],
 subw:['Sine','Triangle','Square','Saw','Pulse','Half Sine','Soft Square','Organ','Parabola'],
 nzt:['White','Pink','Brown','Crackle','Blue','Violet','Dust','Sample and Hold','Vinyl','Wind','Chaos','Geiger','Digital','8-bit','Static','Rain','Fire','Hum','Storm','Snowstorm','Stream','Ocean','Tape Hiss','VHS'],
 arpm:['Up','Down','Up/Down','Random','As Played','Chord','Up/Down (repeat ends)','Converge','Diverge','Velocity','Thumb','Pinky'],arpy:['Straight','Every 2nd','Offbeat','Every 3rd','Dotted 8ths','Tresillo','Clave 3-2','Clave 2-3','Gallop','Reverse gallop','Skip one','Trance 1','Trance 2','Bounce','Push','Stutter','Halftime','Syncopated','Hard offbeat','Euclid 5','Euclid 7','Euclid 9','Euclid 11','Euclid 13'],
 arpr:['1/4','1/8','1/16','1/32','1/8T','1/16T'],
 arpt:['Arp','Sequencer','Both'],
 dest:['Master','Aux 1','Aux 2'],
 tdest:['Master','FX 1','FX 2','OSC B','OSC C','Sub','OSC D','OSC E','OSC F','Noise'],fxdest:['Master','Direct out'],xdest:['FX Out','Into FX 2','Main'],x2dest:['FX Out','Main'],
};
G.LISTS=LISTS;
const SYNCDIV=[0,4,2,1,.5,.25,.125,4/3,2/3,1/3,6,3,1.5]; // beats per cycle for sync list (index 1 = 4 beats)
SYNCDIV[1]=4;SYNCDIV[2]=2;SYNCDIV[3]=1;SYNCDIV[4]=.5;SYNCDIV[5]=.25;SYNCDIV[6]=.125;SYNCDIV[7]=2/3;SYNCDIV[8]=1/3;SYNCDIV[9]=1/6;SYNCDIV[10]=1.5;SYNCDIV[11]=.75;SYNCDIV[12]=.375;
G.SYNCDIV=SYNCDIV;

// global
def('master','Master',-60,18,-6,{u:' dB',tip:'Master output level before the limiter, up to +18 dB. The limiter keeps the peaks under the ceiling, so you can push it loud.'});
def('poly','Voices',1,256,32,{k:'int',tip:'Maximum number of notes playing at once, up to 256. Releasing notes are stolen first. More voices use more CPU only while they are playing, and memory only once you set the limit that high.'});
def('vmode','Voice mode',0,2,0,{k:'list',list:'vmode',tip:'Poly plays chords. Mono plays one note with retrigger. Legato glides without retriggering envelopes.'});
def('glide','Glide',0,2000,0,{u:' ms',tip:'Portamento time between notes.',vo:true});
def('surr','Surround',0,1,0,{tip:'Moves the sound from the main output to the Rear output (enable the plugin\'s second output pair in your DAW, for 4.0 or 5.1 mixes). 0% is all front. Without a Rear output the main output simply gets quieter.'});
def('inf.src','Input',0,1,0,{k:'list',list:'insrc',tip:'What feeds the Input follower and the Input modulation source: the audio of the track the plugin sits on (enable the plugin input in your DAW), or a built-in test beat (kick and hat at the song tempo) to try it out.'});
def('inf.att','In attack',1,500,10,{k:'exp',u:' ms',tip:'Input follower: how fast it rises when the input gets louder.'});
def('inf.rel','In release',10,3000,200,{k:'exp',u:' ms',tip:'Input follower: how fast it falls when the input gets quieter.'});
def('inf.gain','In gain',-24,24,0,{u:' dB',tip:'Level of the audio input, for the Input follower and for oscillators that use Input as their modulation source (ring mod, AM or FM with your track).'});
def('stk','Stack',1,16,1,{k:'int',tip:'Plays every note with this many whole voices at once (all oscillators, filters and envelopes), detuned, spread and drifting: a much thicker sound. Polyphony still counts notes, so stacking never cuts it.'});
def('stkd','Stack detune',0,100,20,{u:' ct',tip:'How far the stacked voices are detuned from each other, in cents.'});
def('stkw','Stack width',0,1,.6,{tip:'How far the stacked voices are spread across the stereo field.'});
def('stki','Stack notes',0,10,0,{k:'list',list:'stki',tip:'Which note each stacked voice plays. Unison: all on the same note. The others spread the stacked voices over octaves, fifths and fourths for a huge chord-like sound from one key.'});
def('stkdr','Stack drift',0,1,.4,{tip:'Each stacked voice slowly wanders around its pitch on its own, like the oscillators of an analog poly: the stack moves and breathes instead of standing still.'});
def('stkv','Stack vintage',0,1,.3,{tip:'Gives every stacked voice its own small differences in pitch, level and position, new for every note, like the voices of an old analog poly. 0 is perfectly even.'});
def('bendr','Bend range',0,24,2,{k:'int',u:' st',tip:'Pitch wheel range in semitones.'});
def('bpm','Tempo',40,220,140,{k:'int',u:' BPM',tip:'Tempo for synced LFOs, arp and delays. In the plugin it follows the host.'});
def('vel','Velocity',0,1,.6,{tip:'How much key velocity changes the volume.'});
def('lim','Limiter',0,1,1,{k:'int',tip:'Safety limiter on the output (on or off).'});
def('ceil','Ceiling',-12,0,-0.3,{u:' dB',tip:'Output limiter ceiling.'});
// oscillators A B C
for(const o of ['a','b','c','d','e','f']){
  const nm=o.toUpperCase();
  def(o+'.on','OSC '+nm,0,1,o==='a'?1:0,{k:'int',tip:'Turn this oscillator on or off.'});
  def(o+'.eng','Engine',0,10,0,{k:'list',list:'eng',tip:'Retro Chip plays old game console and home computer sound chips (NES, Game Boy, Master System, Genesis, SNES, C64, Amiga and more), with a fast chord arp. VA Algo is a virtual analog oscillator with 40 algorithms (sync, ring mod, wild ring mod, folding, back and forth waves and more), each with two knobs, A and B. HyperSaw plays bright saws spread like HyperSaw unison (set the number with Voices and the width with Detune), each with its own sync oscillator (Sync) and a saw one octave down (Sub). WT PWM (Wavetable PWM) plays the wavetable twice, the second copy moved by Pulse width, and subtracts them: a saw becomes a pulse you can sweep, and other waves get new hollow tones. Classic is a virtual analog oscillator: Shape morphs from a spectral wave (Wave picks one of 64) through saw to pulse (Pulse width). Grain Table plays the wavetable as pitch-synced grains, so Formant shift moves its tone up or down without changing the note. Formant Table does the same but keeps the formants fixed across the keyboard, like a voice. Wavetable plays a morphing wavetable. Sample plays a loaded sound across the keys. Granular plays grains from the loaded sound. Algorithm plays one of the sound algorithms (FM, String, Modal, Vowel, Additive); pick them in the wavetable browser under Algorithms.'});
  def(o+'.alg','Algorithm',0,7,0,{k:'list',list:'alg',tip:'Sound algorithm (engine Algorithm). FM 2-op, 4-op and 6-op: Shape sets the operator ratios, Mod the FM depth. String: a plucked string, Shape brightness, Mod sustain. Modal: struck modes from harmonic to bell or bar, Shape inharmonic, Mod decay. Vowel: a voice through three formants, Shape A E I O U, Mod breath. Additive: 24 harmonics, Shape brightness, Mod takes out the even harmonics (hollow, square-like). Speech: says the words you type at the pitch of the key, Shape speed, Mod voice size.'});
  def(o+'.spm','Plays',0,2,0,{k:'list',list:'spm',tip:'Speech: what each key says. Whole text: every key says all of it. Word per key: each new key says the next word. Syllable per key: each new key sings the next syllable, so you can play lyrics one note at a time (best in Mono). While the key is held the vowel is held.'});
  def(o+'.spr','Restart',0,1,1,{k:'list',list:'spr',tip:'Speech, Word or Syllable per key: After a pause starts the text again from the first word when no key was held for 2 seconds. Never keeps going round.'});
  def(o+'.chp','Chip',0,21,0,{k:'list',list:'chp',tip:'The Retro Chip engine: which old sound chip plays. 2A03 and VRC6: NES. DMG: Game Boy. SN76489: Master System and Genesis. HuC6280: PC Engine. SID: C64. YM2612: Genesis FM. OPL2: AdLib cards. SPC700: SNES. Paula: Amiga. AY: Atari ST. A and B change job with it, and the display names both.'});
  def(o+'.cha','Chip A',0,1,.3,{vo:true,tip:'Retro Chip knob A: the main control of the chip (duty cycle, wave, FM depth, sync...). The display names its job.'});
  def(o+'.chb','Chip B',0,1,0,{vo:true,tip:'Retro Chip knob B: the second control of the chip (second pulse, speed, FM ratio, feedback...). The display names its job.'});
  def(o+'.chr','Chip arp',0,9,0,{k:'list',list:'chr',tip:'Plays a chord as one very fast arpeggio from a single key, the trick old game music used because the chips had so few voices. Off plays the note.'});
  def(o+'.chs','Arp speed',4,120,50,{k:'exp',u:' Hz',tip:'How many notes per second the chip arp plays. 50 and 60 Hz are the speeds of the old consoles.'});
  def(o+'.vat','VA Algorithm',0,39,0,{k:'list',list:'vat',tip:'The VA Algo engine: what the oscillator does. A and B change job with it, and the display names both. Spread: one wave plus detuned copies. PWM: moving pulse widths. Sync: a second oscillator restarts the wave. Ring: two waves multiplied. Feral: ring mod with a random pitch per cycle. Fold, FM, Noise AM, Nested Sync (sync inside sync), Backtrack (the wave runs back and forth), Window Sync and Tin Can (clangy).'});
  def(o+'.vaa','VA A',0,1,.5,{vo:true,tip:'VA Algo knob A: the main control of the algorithm (shape, width, sync ratio, fold, depth...). The display names its job. Made to be swept: put an envelope, LFO or the mod wheel on it.'});
  def(o+'.vab','VA B',0,1,.3,{vo:true,tip:'VA Algo knob B: the second control of the algorithm. Where it is Spread: 0% is in tune, up to 50% detunes the copies, above 50% steps through intervals (octaves, fifths, fourth, major, minor, wide).'});
  def(o+'.ash','Shape',0,1,.5,{vo:true,tip:'Algorithm Shape: its job changes per algorithm (see the Algorithm menu tip). Modulate it like any knob.'});
  def(o+'.amd','Mod',0,1,.3,{vo:true,tip:'Algorithm Mod: its job changes per algorithm (see the Algorithm menu tip). Modulate it like any knob.'});
  def(o+'.hsy','Sync',0,1,0,{vo:true,tip:'HyperSaw: each saw restarts with its own hidden oscillator, up to 8 times faster: sweep it for the classic sync scream. 0% is off.'});
  def(o+'.hsb','Sub',0,1,0,{vo:true,tip:'HyperSaw: a saw one octave below each saw, following its detune. More weight under a big lead.'});
  def(o+'.csh','Shape',0,1,.5,{vo:true,tip:'Classic: morphs the wave. 0%: the wave picked with Wave, which holds most of the way to about 35%, then turns into a sawtooth at 50%. 50% to 100%: sawtooth to pulse, with the width from Pulse width. Switching an oscillator to Classic starts Shape at 0% so you hear the wave right away.'});
  def(o+'.cwv','Wave',1,64,1,{k:'int',tip:'Classic: the spectral wave on the left half of Shape. 1 is a sine, 2 a triangle, 3 to 64 are our own spectra from soft to bright, hollow, vocal and bell-like.'});
  def(o+'.cpw','Pulse width',50,98,50,{u:'%',vo:true,tip:'Classic and Wavetable PWM. Wavetable PWM: how far the second copy of the wave is moved (50% is the widest pulse, higher is thinner). Classic: pulse width on the right half of Shape. 50% is a square; higher is thinner and nasal. Modulate it for PWM.'});
  def(o+'.gtm','Grain mode',0,1,0,{k:'list',list:'gtm',tip:'Grain and Formant Table: Simple plays one grain stream. Complex adds a second stream an octave up and the Spread and Local detune knobs, for a richer, moving tone.'});
  def(o+'.gfs','Formant shift',-48,48,0,{u:' st',vo:true,tip:'Grain and Formant Table: moves the tone colour (the formants) up or down by up to 4 octaves while the note stays the same.'});
  def(o+'.gsp','Formant spread',0,1,0,{vo:true,tip:'Complex only: pulls the formants of the two streams apart, one up and one down, up to an octave each.'});
  def(o+'.gld','Local detune',0,1,0,{vo:true,tip:'Complex only: detunes the octave stream against the main one for a slow, chorus-like beat. Works best with little Spread.'});
  def(o+'.gip','Interpolation',0,1,0,{tip:'Grain and Formant Table: 0 glides smoothly between the wavetable frames, 100% steps from frame to frame like old digital synths.'});
  def(o+'.pos','Wave Position',0,1,0,{vo:true,tip:'Scans through the frames of the wavetable. Modulate it for movement.'});
  def(o+'.w1','Warp 1',0,19,0,{k:'list',list:'warp',tip:'First warp mode. Reshapes the wave in time.'});
  def(o+'.w1a','Warp 1 amt',0,1,0,{vo:true,tip:'Amount of warp 1.'});
  def(o+'.w2','Warp 2',0,19,0,{k:'list',list:'warp',tip:'Second warp mode, applied after warp 1.'});
  def(o+'.w2a','Warp 2 amt',0,1,0,{vo:true,tip:'Amount of warp 2.'});
  def(o+'.sw','Spectral',-1,1,0,{tip:'Spectral warp of the whole table: negative stretches harmonics, positive shifts them. Static knob in this mockup.'});
  def(o+'.sk','Smear',0,1,0,{tip:'Spectral smear: blurs the harmonics together for a vocal, metallic or washed sound. Static knob in this mockup.'});
  def(o+'.oct','Octave',-4,4,0,{k:'int',tip:'Octave shift.'});
  def(o+'.semi','Semi',-48,48,0,{k:'int',tip:'Pitch shift in semitones, 0 in the centre, up to 4 octaves up or down. The < and > buttons next to it move by a whole octave; Ctrl, Cmd or Alt while dragging or scrolling the knob does the same.'});
  def(o+'.fine','Fine',-100,100,0,{u:' ct',vo:true,tip:'Fine tune in cents.'});
  def(o+'.lvl','Level',0,1,o==='a'?.75:.6,{vo:true,tip:'Oscillator level.'});
  def(o+'.pan','Pan',-1,1,0,{vo:true,tip:'Oscillator pan.'});
  def(o+'.ph','Phase',0,1,0,{tip:'Start phase.'});
  def(o+'.rnd','Rand',0,1,1,{tip:'Random start phase. 0 gives the same attack every note.'});
  def(o+'.uv','Unison',1,16,1,{k:'int',tip:'Number of stacked voices per note, up to 16. More voices are thicker and cost more CPU.'});
  def(o+'.ud','Detune',0,1,.25,{vo:true,tip:'Unison detune. The curve is slow at first and steep at the end.'});
  def(o+'.us','Style',0,6,0,{k:'list',list:'ustyle',tip:'Classic spreads evenly. Supersaw uses a centre voice plus detuned sides. Octaves, Power and Minor stack intervals. JP Super follows the measured JP-8000 curves: narrow detune until near the top, Blend trades the centre against the sides, and a high-pass at the note removes low rumble. Best with 7 voices.'});
  def(o+'.ub','Blend',0,1,.5,{vo:true,tip:'Centre voice against side voices.'});
  def(o+'.usp','Spread',0,1,.7,{vo:true,tip:'Stereo spread of the unison voices.'});
  def(o+'.anl','Analog',0,1,0,{tip:'Analog life for this oscillator. Each voice and unison voice gets a tiny fixed pitch offset plus a slow drift, like a real analog poly; filter cutoff and envelope times of the voice get a small spread too (the highest Analog of the playing oscillators sets that part). Chords and unison breathe and sound wider and warmer. At 100%: about 5 cents fixed, 3 cents drift, 3% cutoff, 5% envelope times. 0% is exact and digital.'});
  def(o+'.mm','Mod type',0,4,0,{k:'list',list:'mmode',tip:'How another sound source modulates this oscillator. FM bends its pitch at audio rate (bells, growls, metal). AM changes its level (tremolo to buzz). Ring mod multiplies the two (clangy, robotic). Lin FM moves the frequency itself (like old analog FM: the pitch drifts with deep amounts). Pick who does it in the menu on the right (Triangle and Pos Triangle are a triangle at the own pitch of this oscillator, for classic VA FM), and how much with Mod amt.'});
  def(o+'.ms','Mod from',0,10,o==='a'?1:0,{k:'list',list:'msrc',tip:'Which source does the modulating: any of the six oscillators, the sub or the noise. The source does not need to be heard: it still modulates when it is switched off or its Level is down.'});
  def(o+'.vin','Vintage',0,7,0,{k:'list',list:'vin',tip:'Old wavetable synth modes. 8-bit rounds the wave to 8 bits and steps from frame to frame (no smooth morph). Stepped only steps the frames. Lo-fi adds a coarse 128 point wave for extra grit, Lo-fi 64 a coarser 64 point one. PPG: 8 bits, stepped frames, no smoothing between samples and no band limiting, so high notes alias and buzz like the early digital wavetable synths. 12-bit: a 12-bit sampler grain with the smooth morph. Raw: the clean morph but no band limiting (bright, aliasing). Off is the clean modern sound.'});
  def(o+'.frn','Phase mode',0,1,0,{k:'list',list:'frn',tip:'Retrig: every note starts the wave at the Phase knob (plus Rand), so the attack is the same each time. Free: the oscillator keeps running between notes and a new note starts wherever it is, like an analog synth.'});
  def(o+'.tr','Travel',0,5,0,{k:'list',list:'travel',tip:'Wave travel: the wavetable position moves by itself with each note. Loop wraps around the table, Once runs from Wave Pos to the end and stays there, Ping-pong goes to the end and back. Env Once and Env Loop follow your own 6 point wave envelope (Env button). Off: the position only moves with the knob and modulation.'});
  def(o+'.trr','Travel rate',.01,20,.5,{k:'exp',u:' Hz',tip:'Speed of the wave travel (when Travel sync is Hz): 0.5 Hz crosses the table in 2 seconds.'});
  def(o+'.trs','Travel sync',0,12,0,{k:'list',list:'sync',tip:'Locks the wave travel to the tempo: one trip per note value. Hz uses the Travel rate knob.'});
  for(let n=1;n<=6;n++)def(o+'.we'+n,'Wave env '+n,0,1,(n-1)/5,{tip:'Wave envelope point '+n+' of 6 (Travel set to Env Once or Env Loop): the wave position at this step. The six points are spread evenly over one trip (Travel rate or sync); Env Loop runs back from point 6 to point 1 and repeats while the note plays.'});
  def(o+'.ck','Attack sound',0,39,0,{k:'list',list:'clicks',tip:'A short built-in sound played at the start of every note of this oscillator: clicks, plucks, hammers and thumps that give the note a clear front. It follows the level, envelope, filter route and effects of this oscillator. Plucks and chimes follow the key.'});
  def(o+'.ckl','Attack level',0,1.5,.7,{tip:'Level of the attack sound.'});
  def(o+'.ckt','Attack high cut',300,16000,5000,{k:'exp',u:' Hz',tip:'Low-pass of the attack sound: lower is rounder and less clicky.'});
  def(o+'.ckh','Attack low cut',20,4000,20,{k:'exp',u:' Hz',tip:'High-pass of the attack sound: raise it to keep only the click and take out its thump. 20 Hz is off.'});
  def(o+'.ma','Mod amt',0,1,0,{vo:true,tip:'Amount of FM, AM or ring modulation, 0 to 100%. This knob alone is enough: Feedback is a separate effect. For FM the top of the range goes wild. The source oscillator can be switched off: it still modulates.'});
  def(o+'.dv','Dive',-24,24,0,{u:' st',tip:'Pitch dive at note start. The note starts this far off and falls into tune. Used for hoover sounds.'});
  def(o+'.dt','Dive time',5,2000,120,{k:'exp',u:' ms',tip:'How long the dive takes.'});
  def(o+'.fb','Feedback',0,1,0,{vo:true,tip:'Feeds the oscillator output back into its own phase. Adds screech and growl.'});
  def(o+'.rt','Route',0,7,o==='a'?1:1,{k:'list',list:'rt',tip:'Which filters this oscillator goes through, or none (Dry). Every mix is here: F1, F2, F1+F2 (serial or parallel, as set in the filter section), F3, F1+F3, F2+F3 and F1+F2+F3. Filter 3 always comes last.'});
  def(o+'.sroot','Root',24,96,60,{k:'int',tip:'Root key of the loaded sample.'});
  def(o+'.sloop','Loop',0,2,1,{k:'list',list:'sloop',tip:'Off plays the sample once (from Start to End). Loop repeats the loop part while the key is held. Ping-pong plays the loop part forwards and backwards.'});
  def(o+'.sst','Start',0,1,0,{tip:'Where the sample starts playing (0 is the beginning).'});
  def(o+'.sen','End',0,1,1,{tip:'Where the sample stops (1 is the end).'});
  def(o+'.sls','Loop start',0,1,0,{tip:'Start of the loop part, inside Start to End. Left at 0 and 1, a sample that has its own loop points uses them.'});
  def(o+'.sle','Loop end',0,1,1,{tip:'End of the loop part, inside Start to End.'});
  def(o+'.sch','Channels',0,1,1,{k:'list',list:'sch',tip:'Stereo plays a stereo sample, SoundFont or SFZ with its left and right sides. Mono plays both sides mixed to the middle (tighter, and the same in every speaker). Mono files sound the same either way.'});
  def(o+'.sxf','Crossfade',0,1,.1,{tip:'Fades the end of the loop into its start so the loop point does not click.'});
  def(o+'.skt','Key track',0,1,1,{k:'int',tip:'On: the sample follows the keys. Off: every key plays it at its own pitch (drum hits, one shots).'});
  def(o+'.gp','Grain pos',0,1,0,{vo:true,tip:'Where in the sample the grains are read.'});
  def(o+'.gs','Grain size',5,500,80,{k:'exp',u:' ms',tip:'Length of each grain.'});
  def(o+'.gd','Density',1,60,16,{k:'exp',u:' /s',tip:'Grains per second.'});
  def(o+'.gj','Jitter',0,1,.2,{tip:'Random position spread of grains.'});
}
// sub and noise
def('s.sub','Sub',0,1,0,{k:'int',tip:'Turn the sub oscillator on or off.'});
def('s.sw','Sub wave',0,8,0,{k:'list',list:'subw',tip:'Sub oscillator waveform.'});
def('s.so','Sub oct',-4,4,-1,{k:'int',tip:'Octave of the sub against the key, from 4 below to 4 above.'});
def('s.sl','Sub level',0,1,.5,{vo:true,tip:'Sub oscillator level.'});
def('s.nz','Noise',0,1,0,{k:'int',tip:'Turn the noise generator on or off.'});
def('s.nt','Noise type',0,23,0,{k:'list',list:'nzt',tip:'Twenty-four noise colours and textures: white, pink, brown, crackle, blue, violet, dust, sample and hold, vinyl, wind, chaos (a chaotic map at audio rate), Geiger (nuclear counter ticks), digital (a stepped shift register), 8-bit (coarse random steps), static (radio bursts), rain, fire (rumble and pops), hum (mains buzz), storm, snowstorm, stream, ocean waves, tape hiss and VHS. The weather and tape noises move by themselves over time. Density and S&H rate shape most of them.'});
def('s.nl','Noise level',0,1,.3,{vo:true,tip:'Noise level.'});
def('s.pk','Punch',0,1,0,{tip:'Short click at the start of each note.'});
def('s.rt','Route',0,7,0,{k:'list',list:'rt',tip:'Which filters the noise goes through, or none (Dry). Every mix is here: F1, F2, F1+F2 (serial or parallel, as set in the filter section), F3, F1+F3, F2+F3 and F1+F2+F3. Filter 3 always comes last.'});

def('s.sfn','Sub fine',-100,100,0,{u:' ct',vo:true,tip:'Fine tune of the sub in cents.'});
def('s.spn','Sub pan',-1,1,0,{vo:true,tip:'Sub position left or right.'});
def('s.sph','Sub phase',0,1,0,{vo:true,tip:'Start phase offset of the sub wave.'});
def('s.spw','Sub PW',.05,.95,.5,{vo:true,tip:'Pulse width, used by the Pulse wave.'});
def('s.sth','Sub thick',0,1,0,{vo:true,tip:'Adds two slightly detuned copies of the sub, one left and one right, for a wide fat low end. Keep it low for a clean mono sub.'});
def('s.sfm','Sub FM A',0,1,0,{vo:true,tip:'Oscillator A frequency-modulates the sub for growl and metallic lows.'});
def('s.sdr','Sub drive',0,1,0,{vo:true,tip:'Soft saturation adds harmonics so the sub is heard on small speakers.'});
def('s.skt','Key track',0,1,1,{k:'int',tip:'On: the sub follows the keyboard. Off: the sub stays at the fixed frequency.'});
def('s.sfh','Fixed Hz',20,200,55,{k:'exp',u:' Hz',vo:true,tip:'Sub frequency when key track is off.'});
def('s.srs','Retrig',0,1,0,{k:'int',tip:'On: the sub wave restarts at every note so every hit has the same punch.'});
def('s.srt','Sub route',0,7,0,{k:'list',list:'rt',tip:'Which filters the sub goes through, or none (Dry). Every mix is here: F1, F2, F1+F2 (serial or parallel, as set in the filter section), F3, F1+F3, F2+F3 and F1+F2+F3. Filter 3 always comes last.'});
def('s.npn','Noise pan',-1,1,0,{vo:true,tip:'Noise position left or right.'});
def('s.nw','Noise width',0,1,0,{vo:true,tip:'0 is mono noise. Higher values use different noise in each ear for a wide wash.'});
def('s.nhp','Noise HP',20,20000,20,{k:'exp',u:' Hz',vo:true,tip:'High-pass: removes low rumble from the noise.'});
def('s.nlp','Noise LP',20,20000,20000,{k:'exp',u:' Hz',vo:true,tip:'Low-pass: darkens the noise.'});
def('s.ntn','Noise tone',0,1,0,{vo:true,tip:'Turns the noise into a pitched whistle that follows the key, like breath or wind over a bottle.'});
def('s.nd','Density',0,1,.25,{vo:true,tip:'How many crackles, dust specks or pops per second.'});
def('s.nr','S&H rate',50,20000,4000,{k:'exp',u:' Hz',vo:true,tip:'Step rate of the Sample and Hold noise.'});
// filters
for(const f of ['f1','f2','f3']){
  const n=+f[1];
  def(f+'.type','Filter '+n,0,12,f==='f1'?2:0,{k:'list',list:'ftype',tip:'Filter '+n+' type.'});
  def(f+'.cut','Cutoff',20,20000,f==='f1'?9000:12000,{k:'exp',u:' Hz',vo:true,tip:'Cutoff frequency (or comb pitch, formant vowel position).'});
  def(f+'.res','Reso',0,1,.2,{vo:true,tip:'Resonance. Ladder and acid types can self oscillate near the top.'});
  def(f+'.drv','Drive',0,1,0,{vo:true,tip:'Filter drive. Level is compensated so louder does not fool you.'});
  def(f+'.kt','Key track',-1,1,.25,{tip:'How much the cutoff follows the key. 100% follows exactly. Higher opens the filter more on high notes.'});
  def(f+'.env','Env amt',-1,1,0,{vo:true,tip:'How far the chosen envelope opens the cutoff, up to 5 octaves.'});
  def(f+'.es','Envelope',0,16,2,{k:'list',list:'fenvsel',tip:'Which envelope moves this filter. None means no envelope on this filter. Pick Env 1 to 16 to attach one; edit it in the envelope bank.'});
  def(f+'.mix','Mix',0,1,1,{vo:true,tip:'Dry and filtered mix.'});
}
def('frt','Routing',0,1,0,{k:'list',list:'frt',tip:'Serial runs filter 1 into filter 2. Parallel runs both and adds them.'});
def('punch','Punch',0,1,0,{vo:true,tip:'Adds snap to every new note: a short level jump in the first few milliseconds, like a punchy analog amp envelope. Keeps plucks, basses and stabs upfront.'});
def('fbal','Balance',-1,1,0,{vo:true,tip:'Filter balance for sources sent to F1+F2. Parallel: left is filter 1 only, right is filter 2 only, the middle is both. Serial: the middle and right play the whole chain, left lets more of filter 1 alone through.'});
def('fsat','Saturation',0,11,0,{k:'list',list:'fsat',tip:'Saturation stage right after filter 1 (before filter 2 in Serial). Light, Soft, Medium, Hard and Digital are clip curves; Shaper folds the wave; Rectify adds even harmonics; Bit and Rate Reduce are lo-fi; Low Pass and High Pass add a gentle extra 6 dB filter. Level is compensated so louder does not fool you.'});
def('fsd','Sat drive',0,1,.5,{vo:true,tip:'How hard the saturation stage works (for Bit, Rate, Low and High Pass: how far it goes).'});
// envelopes
for(let i=1;i<=16;i++){
  const d=[[2,0,400,.7,180],[2,0,550,.35,200],[5,0,300,0,300],[2,0,120,0,100],[3,0,350,.5,300],[3,0,250,0,250],[40,0,600,.6,500],[1,0,80,0,80]][i-1]||[5,0,300,0,300];
  def('e'+i+'.a','Attack',0.5,10000,d[0],{k:'exp',u:' ms',tip:'Envelope '+i+' attack time.'});
  def('e'+i+'.h','Hold',0,2000,d[1],{u:' ms',tip:'Hold time at the peak.'});
  def('e'+i+'.d','Decay',1,10000,d[2],{k:'exp',u:' ms',tip:'Decay time.'});
  def('e'+i+'.s','Sustain',0,1,d[3],{tip:'Sustain level.'});
  def('e'+i+'.r','Release',1,15000,d[4],{k:'exp',u:' ms',tip:'Release time.'});
  def('e'+i+'.c','Curve',-1,1,-0.4,{tip:'Bends decay and release: negative is exponential, positive is bowed out.'});
}
// LFOs
for(let i=1;i<=4;i++){
  def('l'+i+'.shape','Shape',0,17,0,{k:'list',list:'lshape',tip:'LFO '+i+' shape. The Rnd shapes are random: steps hold a new random value, Slew glides between random values, Walk drifts, Noise is fast random, Gate jumps between high and low, Ramp picks a random slope each cycle.'});
  def('l'+i+'.rate','Rate',0.02,40,[4,1,.3,6][i-1],{k:'exp',u:' Hz',tip:'LFO '+i+' rate in Hz.'});
  def('l'+i+'.sync','Sync',0,12,0,{k:'list',list:'sync',tip:'Tempo sync. Hz means free rate.'});
  def('l'+i+'.ph','Phase',0,1,0,{tip:'Start phase.'});
  def('l'+i+'.fade','Fade in',0,3000,0,{u:' ms',tip:'Time for the LFO to fade in after a note starts.'});
  def('l'+i+'.mode','Mode',0,2,0,{k:'list',list:'lmode',tip:'Retrigger restarts per note. Free is one global LFO, which can also move FX. Envelope runs one cycle per note and then holds its last value, like an envelope you draw with the LFO shape.'});
  def('l'+i+'.dly','Delay',0,3000,0,{u:' ms',tip:'Wait this long after the note starts before the LFO begins (then Fade in brings it up). 0 starts at once.'});
  def('l'+i+'.sm','Smooth',0,1,0,{tip:'Smooths the LFO output.'});
}
def('flm','Link mode',0,2,0,{k:'list',list:'flm',tip:'How ALL moves the other filters when you turn a knob: Together moves them the same way (cutoffs by the same ratio), Opposite moves them the other way (one opens while the others close), Half moves them half as far. Only the editor uses it; the sound engine just plays the knob values.'});
for(let i=1;i<=8;i++)def('m'+i,'Macro '+i,0,1,0,{vo:true,tip:'Macro '+i+': a fast control. Drag its circle onto any knobs, then turn this one knob to move them all.'});
// arp
def('arp.on','Arp',0,1,0,{k:'int',tip:'Turn the arpeggiator on or off.'});
def('arp.mode','Mode',0,11,0,{k:'list',list:'arpm',tip:'Arp note order. Converge: outside notes inwards. Diverge: middle notes outwards. Velocity: loudest key first. Thumb: the lowest note between every other note. Pinky: the highest note between every other note.'});
def('arp.rate','Rate',0,5,2,{k:'list',list:'arpr',tip:'Arp step length.'});
def('arp.oct','Octaves',1,4,1,{k:'int',tip:'Octave range.'});
def('arp.gate','Gate',0.05,1,.6,{tip:'Note length inside the step.'});
def('arp.swing','Swing',0,.5,0,{tip:'Delays every second step.'});
def('arp.hold','Hold',0,1,0,{k:'int',tip:'Keep playing after keys are released.'});
def('arp.type','Plays',0,2,2,{k:'list',list:'arpt',tip:'Arp: steps through the held keys (Mode, Octaves), the step grid is ignored. Sequencer: plays the step grid from the lowest held key (each step: on, velocity, semitones, ratchet), like a mono step sequencer you transpose with the keys. Both: the arp steps through the keys and the grid shapes every step.'});
def('arp.rhy','Rhythm',0,23,0,{k:'list',list:'arpy',tip:'Rhythm pattern over 16 arp steps: steps with a rest are skipped. Straight plays every step. Euclid n spreads n hits as evenly as possible over 16 steps.'});
def('cinv','Chord invert',0,26,0,{k:'list',list:'cinv',tip:'Chord invert (Poly only): moves notes of the chord you play up by octaves, by their place from the lowest note. Oct 1:n raises the lowest n notes one octave (classic inversions). Oct 2:n raises the lowest n notes two octaves and the others one. Even 1:n and Odd 1:n raise the lowest n even or odd notes (2nd, 4th... or 1st, 3rd...). Shuffle 1 to 4 spread the notes over up to three octaves in different orders. Notes played within 30 ms count as one chord; notes you already hold keep their pitch.'});
// mixer buses
for(const b of ['t0','t1','t2','t3','t4','t5','t6','t7','x1','x2','fx','mst']){ // one channel per oscillator, sub and noise (t3 is the sub, t7 the noise), the two FX buses, FX out and master
  const nm={t0:'OSC A',t1:'OSC B',t2:'OSC C',t3:'Sub',t4:'OSC D',t5:'OSC E',t6:'OSC F',t7:'Noise',x1:'FX 1',x2:'FX 2',fx:'FX Out',mst:'Master'}[b];
  def('bus.'+b+'.wid',nm+' width',0,2,1,{tip:'Stereo width of '+nm+': 0 is mono, 100% is as it is, 200% is extra wide.'});
  def('bus.'+b+'.vol',nm+' vol',-60,6,0,{u:' dB',tip:'Level of '+nm+'.'});
  def('bus.'+b+'.pan',nm+' pan',-1,1,0,{tip:'Pan of '+nm+'.'});
  if(b[0]==='t'){
    def('bus.'+b+'.s1','To FX 1',0,1,0,{tip:'How much of this track is also sent to the FX 1 bus (for example a shared reverb).'});
    def('bus.'+b+'.s2','To FX 2',0,1,0,{tip:'How much of this track is also sent to the FX 2 bus (for example a shared delay).'});
    def('bus.'+b+'.dest','Output',0,9,0,{k:'list',list:'tdest',tip:'Where this channel goes: master, an FX bus, or into a later channel (channels run A, B, C, Sub, D, E, F, Noise).'});
  }
  if(b==='x1')def('bus.x1.dest','Output',0,2,0,{k:'list',list:'xdest',tip:'Where FX 1 goes: FX Out (the shared return fader, then Main), into FX 2 so FX 2 can process FX 1, or straight to Main, past the FX Out fader.'});
  if(b==='fx')def('bus.fx.dest','Output',0,1,0,{k:'list',list:'fxdest',tip:'Master: the FX return goes through the master effects and fader. Direct out: it skips them and goes straight to the output (the limiter still protects it).'});
  if(b==='x2')def('bus.x2.dest','Output',0,1,0,{k:'list',list:'x2dest',tip:'Where FX 2 goes: FX Out (the shared return fader, then Main), or straight to Main, past the FX Out fader.'});
}
G.SYNCDIV=SYNCDIV;

/* ---------- wavetable ---------- */
const N=2048;
class WT{
  constructor(name,cat,frames){this.name=name;this.cat=cat;this.src=frames;this.nf=frames.length;this.lv=null;this.sw=0;this.sk=0;}
  spectra(){ // forward FFT of every frame, cached
    if(this._sp)return this._sp;
    const sp=[];for(const fr of this.src){const re=new Float64Array(N),im=new Float64Array(N);for(let i=0;i<N;i++)re[i]=fr[i];fft(re,im);sp.push([re,im]);}
    return this._sp=sp;}
  build(sw,sk){
    sw=sw||0;sk=sk||0;this.sw=sw;this.sk=sk;
    const sp=this.spectra(),H=N/2,lv=[];
    // spectral warp: stretch (<0) or shift (>0) harmonics; smear blurs magnitudes
    const warped=sp.map(([re,im])=>{
      if(!sw&&!sk)return [re,im];
      const r2=new Float64Array(N),i2=new Float64Array(N);
      for(let k=1;k<H;k++){
        let src;
        if(sw<0)src=k*(1+sw*0.9); else src=k-sw*24;
        if(src<1||src>=H-1)continue;
        const a=Math.floor(src),f=src-a;
        r2[k]=re[a]*(1-f)+re[a+1]*f;i2[k]=im[a]*(1-f)+im[a+1]*f;}
      if(sk>0){const w=Math.max(1,Math.round(sk*5));
        for(let k=1;k<H;k++){let sr=0,si=0,c=0;for(let j=-w;j<=w;j++){const q=k+j;if(q<1||q>=H)continue;sr+=r2[q];si+=i2[q];c++;}
          r2[k]=r2[k]*(1-sk)+sk*sr/c;i2[k]=i2[k]*(1-sk)+sk*si/c;}}
      for(let k=1;k<H;k++){r2[N-k]=r2[k];i2[N-k]=-i2[k];}
      return [r2,i2];});
    for(let m=0;m<11;m++){
      const maxH=Math.max(1,H>>m),fr=[],taper=this.cat==='FM'||this.cat==='Bell',t0=Math.floor(maxH*.7);
      for(let f=0;f<this.nf;f++){
        const [re,im]=warped[f],r=new Float64Array(N),i=new Float64Array(N);
        for(let k=1;k<=maxH&&k<H;k++){const g=taper&&m>0&&k>t0?.5+.5*Math.cos(Math.PI*(k-t0)/(maxH+1-t0)):1;r[k]=re[k]*g;i[k]=im[k]*g;r[N-k]=re[N-k]*g;i[N-k]=im[N-k]*g;}
        ifft(r,i);const o=new Float32Array(N+1);for(let j=0;j<N;j++)o[j]=r[j];o[N]=o[0];fr.push(o);}
      lv.push(fr);}
    this.lv=lv;return this;}
}
G.WT=WT;

/* ---------- table recipes (our own formulas) ---------- */
const NF=32;
function norm(fr){let m=0;for(let i=0;i<N;i++){const a=Math.abs(fr[i]);if(a>m)m=a;}if(m>0)for(let i=0;i<N;i++)fr[i]/=m;return fr;}
function dcrm(fr){let s=0;for(let i=0;i<N;i++)s+=fr[i];s/=N;for(let i=0;i<N;i++)fr[i]-=s;return fr;}
function add(fn,H){ // additive frame: amplitude of harmonic k via fn(k)
  const fr=new Float64Array(N);const hh=H||256;
  for(let k=1;k<=hh;k++){const a=fn(k);if(!a)continue;const w=TAU*k/N;for(let i=0;i<N;i++)fr[i]+=a*Math.sin(w*i);}
  return fr;}
function td(fn){const fr=new Float64Array(N);for(let i=0;i<N;i++)fr[i]=fn(i/N);return fr;}
const saw=x=>{let s=0;for(let k=1;k<=60;k++)s+=Math.sin(TAU*k*x)/k;return s*.62;};
const FORM={a:[800,1150,2900],e:[400,1600,2700],i:[270,2140,2950],o:[450,830,2830],u:[325,700,2530]};
function vowelFrame(f1,f2,f3,f0){ // harmonic amplitudes shaped by 3 formants for a fundamental of f0 Hz
  return add(k=>{const f=k*f0;let a=0;for(const [fc,g] of [[f1,1],[f2,.6],[f3,.35]]){a+=g/(1+Math.pow((f-fc)/(fc*.12+60),2));}return a/k*.9;},120);}
function specWave(w){ // wave 0: sine, 1: triangle, 2..63: our own spectra, from soft to buzzy, odd, hollow, formant and bell-like
  if(w===0)return norm(add(k=>k===1?1:0));if(w===1)return norm(add(k=>k%2?((k-1)/2%2?-1:1)/(k*k):0));
  const g=w-2,fam=g%6,lvl=Math.floor(g/6)/10; // 6 families, 11 steps each from dull (0) to bright (1)
  if(fam===0)return norm(add(k=>Math.pow(k,-2.2+1.4*lvl)));
  if(fam===1)return norm(add(k=>k%2?Math.pow(k,-2+1.3*lvl):0));
  if(fam===2)return norm(add(k=>(1/k)*Math.exp(-Math.pow((k-(2+lvl*30))/(2+lvl*4),2))+(k===1?.5:0)));
  if(fam===3)return norm(add(k=>(1/k)*(.2+.8*Math.pow(Math.sin(PI*k*(.15+lvl*.3)),2))));
  if(fam===4)return norm(add(k=>[1,2,3,5,8,13,21,34].indexOf(k)>=0?Math.pow(k,-.6-.8*(1-lvl)):0));
  return norm(add(k=>(k===1?1:0)+(k>1&&k<=2+lvl*20?.6/Math.sqrt(k)*(k%3?1:.4):0)));}
const RECIPES=[
 ['Sine to Saw','Basic',t=>{const c=Math.pow(1024,t)-1;return norm(add(k=>k===1?1:c<=0?0:(1/k)/Math.sqrt(1+Math.pow((k-1)/c,4))));}], // frame 1 pure sine, harmonics fade in from the bottom, last frame a saw
 ['Soft to Buzz','Basic',t=>norm(add(k=>Math.pow(1/k,2-1.9*t)))], // the old Sine to Saw (before v1.7.7), kept so older saves sound the same
 ['Saw to Square','Basic',t=>norm(add(k=>(k%2?1/k:(1-t)/k)))],
 ['Pulse Sweep','Basic',t=>{const w=.5-t*.45;return norm(dcrm(td(x=>(x<w?1:-1))));}],
 ['Triangle to Saw','Basic',t=>norm(add(k=>(k%2?1/(k*k):0)*(1-t)+t/k))],
 ['Harmonic Stack','Additive',t=>norm(add(k=>k<=1+Math.round(t*30)?1/Math.sqrt(k):0))],
 ['Odd Grow','Additive',t=>norm(add(k=>k%2&&k<=1+Math.round(t*40)?1/k:0))],
 ['Even Only','Additive',t=>norm(add(k=>k===1?1-t*.7:(k%2===0?t*.9/k:0)))],
 ['Organ Drawbars','Additive',t=>norm(add(k=>[1,2,3,4,6,8].indexOf(k)>=0?(.4+.6*Math.sin(PI*(t+[1,2,3,4,6,8].indexOf(k)*.17)))**2:0))],
 ['Spectral Tilt','Additive',t=>norm(add(k=>k<=2+t*70?1/k:Math.exp(-(k-2-t*70)/3)/k))],
 ['Comb Sweep','Additive',t=>norm(add(k=>{const p=2+t*14;return (1/k)*(.2+.8*Math.pow(Math.sin(PI*k/p),2));}))],
 ['Vowel Choir','Vocal',t=>{const v=['a','e','i','o','u'],p=t*4,i0=Math.floor(Math.min(p,3.999)),f=p-i0,A=FORM[v[i0]],B=FORM[v[i0+1]];
   return norm(vowelFrame(lerp(A[0],B[0],f),lerp(A[1],B[1],f),lerp(A[2],B[2],f),110));}],
 ['Formant Sweep','Vocal',t=>norm(vowelFrame(300+t*600,900+t*1700,2500+t*500,110))],
 ['Throat','Vocal',t=>norm(vowelFrame(500,1000+t*800,2400,90))],
 ['FM Bell 1:3','FM',t=>norm(td(x=>Math.sin(TAU*x+t*7*Math.sin(TAU*3*x))))],
 ['FM Growl 1:2','FM',t=>norm(td(x=>Math.sin(TAU*x+t*9*Math.sin(TAU*2*x)+t*3*Math.sin(TAU*x))))],
 ['FM EP 1:1','FM',t=>norm(td(x=>Math.sin(TAU*x+t*4*Math.sin(TAU*x))))],
 ['FM Metal 1:7','FM',t=>norm(td(x=>Math.sin(TAU*x+t*5*Math.sin(TAU*7*x))))],
 ['FM Ratio Walk','FM',t=>norm(td(x=>Math.sin(TAU*x+4*Math.sin(TAU*(1+Math.round(t*7))*x))))],
 ['Fold Soft','Distort',t=>norm(td(x=>Math.sin((1+t*5)*Math.sin(TAU*x))))],
 ['Fold Hard','Distort',t=>norm(td(x=>{let y=Math.sin(TAU*x)*(1+t*8);while(Math.abs(y)>1)y=y>1?2-y:-2-y;return y;}))],
 ['Drive Stack','Distort',t=>norm(td(x=>Math.tanh((1+t*14)*saw(x)*1.6)))],
 ['Rectify','Distort',t=>norm(dcrm(td(x=>{const s=Math.sin(TAU*x);return lerp(s,Math.abs(s)*2-1,t);})))],
 ['Bit Crunch','Digital',t=>{const q=2+Math.round((1-t)*30);return norm(td(x=>Math.round(saw(x)*q)/q));}],
 ['Digital Steps','Digital',t=>{const st=Math.max(2,Math.round(64-t*58));return norm(td(x=>Math.sin(TAU*Math.floor(x*st)/st)));}],
 ['Sync Sweep','Sync',t=>{const r=1+t*7;return norm(dcrm(td(x=>saw((x*r)%1))));}],
 ['Screech','Sync',t=>{const r=1.5+t*5;return norm(dcrm(td(x=>Math.tanh(2.2*saw((x*r)%1)+Math.sin(TAU*x)*.6))));}],
 ['Hardstyle Screech','Hard Dance',t=>{const r=2+t*4;return norm(dcrm(td(x=>{const s=saw((x*r)%1);return Math.sin(TAU*x*(1+t))*.5+Math.tanh(3*s)*.8;})));}],
 ['Hoover PWM','Hard Dance',t=>norm(dcrm(td(x=>saw(x)-saw((x+.1+t*.75)%1))))],
 ['Reese Base','Hard Dance',t=>norm(td(x=>saw(x)+saw((x*(1+.012+t*.02))%1)+saw((x*(1-.012-t*.02)+1)%1)))],
 ['Trance Pluck','Hard Dance',t=>norm(add(k=>Math.exp(-k*(.5-t*.45))/k))],
 ['Brass Swell','Analog',t=>norm(add(k=>Math.pow(1/k,1.1)*Math.exp(-Math.pow(k/(3+t*22),2))))],
 ['Reed','Analog',t=>norm(add(k=>(k%2?1:.3+t*.5)/k))],
 ['Glass Bell','Bell',t=>norm(add(k=>[1,3,5,7,9,11,13].indexOf(k)>=0?Math.exp(-k*(.18-.15*t)):0))],
 ['Wide Saw Stack','Hard Dance',t=>norm(td(x=>{let s=0;for(let j=-3;j<=3;j++)s+=saw((x*(1+j*(.003+t*.01))+j*.13)%1);return s;}))],
 ['Ring Pair','Digital',t=>norm(td(x=>Math.sin(TAU*x)*Math.sin(TAU*x*(1+Math.round(t*9))*1.0)))],
 ['Noise Bands','Digital',t=>{let seed=7;const r=()=>{seed=(seed*16807)%2147483647;return seed/2147483647-.5;};const ph=[];for(let k=0;k<256;k++)ph.push(r()*TAU);const w=1+t*40;return norm(add(k=>Math.exp(-k/w)*(.6+.4*Math.sin(k*1.7)),256).map((_,i)=>0)&&td(x=>{let s=0;for(let k=1;k<200;k++)s+=Math.exp(-k/w)*Math.sin(TAU*k*x+ph[k]);return s;}));}],
 ['Wobble Harmonics','Movement',t=>norm(add(k=>(1/k)*(.4+.6*Math.pow(Math.sin(PI*(k*.11+t*2)),2))))],
 ['Sub Heavy','Bass',t=>norm(add(k=>k===1?1:k===2?t*.7:k===3?t*.4:0))],
 ['Growl Bass','Bass',t=>norm(td(x=>Math.tanh((1+t*7)*(Math.sin(TAU*x)+.6*Math.sin(TAU*2*x+t*3)))))],
 ['Basic Shapes Morph','Basic',t=>{const sq=td(x=>x<.5?1:-1),tr=td(x=>1-4*Math.abs(x-.5)),sw=td(x=>2*x-1),sn=td(x=>Math.sin(TAU*x));const A=[sn,tr,sq,sw],p=t*3,i=Math.min(2,Math.floor(p)),f=p-i;return norm(td(()=>0).map((_,j)=>lerp(A[i][j],A[i+1][j],f)));}],
 /* Spectral bank (v0.8): our own smooth additive tables in the spirit of the big VA wavetables: every frame is a set of harmonic levels, frames blend smoothly */
 ['Peak Sweep','Spectral',t=>{const c=2+t*60;return norm(add(k=>(1/k)*(1+5/(1+Math.pow((k-c)/(1+c*.08),2)))));}],
 ['Twin Peaks','Spectral',t=>{const a=3+t*40,b=45-t*40;return norm(add(k=>(1/Math.sqrt(k))*(.08+1/(1+Math.pow((k-a)/1.5,2))+1/(1+Math.pow((k-b)/1.5,2)))));}],
 ['Hollow Rise','Spectral',t=>norm(add(k=>k%2?1/k:t*t/k))],
 ['Bright Rasp','Spectral',t=>norm(add(k=>Math.pow(k,-1.6+1.3*t)))],
 ['Whistle Glide','Spectral',t=>{const c=4+t*28;return norm(add(k=>k===1?.5:Math.exp(-Math.pow(k-c,2)/2)))}],
 ['Prime Bells','Spectral',t=>{const P=[1,2,3,5,7,11,13,17,19,23,29,31,37,41,43,47];return norm(add(k=>{const i=P.indexOf(k);return i<0?0:Math.exp(-i*(.8-.7*t))*(i%2?1:.7);}));}],
 ['Spectral PWM','Spectral',t=>{const w=.5-t*.46;return norm(add(k=>Math.sin(PI*k*w)/k))}],
 ['Comb Dance','Spectral',t=>{const p=2.5+t*9.5;return norm(add(k=>(1/k)*Math.pow(Math.abs(Math.cos(PI*k/p)),1.5)))}],
 ['Sync Spectra','Spectral',t=>{const r=1+t*6;return norm(add(k=>{const x=k/r;return Math.abs(Math.sin(PI*x))/(PI*Math.abs(x-Math.round(x))+.15)/k;},160));}],
 ['Organ Swell','Spectral',t=>norm(add(k=>[1,2,4,8,16].indexOf(k)>=0?1:([3,6,12].indexOf(k)>=0?t*.7:0)))],
 ['Band Buzz','Spectral',t=>{const lo=1+t*40,hi=lo+8+t*20;return norm(add(k=>k===1?.6:(k>=lo&&k<=hi?1/Math.sqrt(k):0)))}],
 ['Fifth Ladder','Spectral',t=>norm(add(k=>k===1?1:(k%3===0?(1-t*.3)/Math.sqrt(k):t*.6/k)))],
 ['Octave Glass','Spectral',t=>norm(add(k=>{const l=Math.log2(k);return Math.abs(l-Math.round(l))<1e-9?Math.pow(.75+.2*t,l):(t*.25/k);}))],
 ['Soft Pad Spectrum','Spectral',t=>{const c=1+t*24,w=3+t*10;return norm(add(k=>Math.exp(-Math.pow((k-c)/w,2))/Math.sqrt(k)))}],
 ['Resonant Square','Spectral',t=>{const c=3+t*50;return norm(add(k=>(k%2?1/k:0)*(1+4/(1+Math.pow((k-c)/2,2)))))}],
 ['Vocal Ooh Aah','Spectral',t=>{const A=FORM.u,B=FORM.a;return norm(vowelFrame(lerp(A[0],B[0],t),lerp(A[1],B[1],t),lerp(A[2],B[2],t),130));}],
 ['Air Shimmer','Spectral',t=>norm(add(k=>k===1?1:(k>8?(.04+.5*t)*(1+.5*Math.sin(k*2.3))/Math.sqrt(k):.2/k)))],
 ['Rip Saw','Spectral',t=>norm(add(k=>(1/k)*(1+t*3*((k*7)%5)/4)*(k>3?1:1-t*.5)))],
 ['Growl Formant','Spectral',t=>norm(vowelFrame(350+t*450,700+t*500,2300,70))],
 ['Digital Glint','Spectral',t=>norm(add(k=>((k*k*13)%17)/17*(1/k)*(.3+.7*t)+(k===1?1:0)))],
 ['Thin to Fat','Spectral',t=>norm(add(k=>k===1?1:(k%2?1/k:0)*(t)+(k%2?0:1/k)*(1-t)*.8))],
 ['Bell Morph','Spectral',t=>norm(add(k=>[1,3,4,7,10,13].indexOf(k)>=0?Math.exp(-k*(.3-.25*t)):0))],
 /* Vapor bank (v0.8): soft, warm and glassy tables for vaporwave, chillwave and lo-fi */
 ['Tine Piano','Vapor',t=>norm(add(k=>k===1?1:k===2?.35*(1-t*.5):k===3?.08:(k>=6&&k<=9?(.3*(1-t))*Math.exp(-(k-7)*(k-7)/2):(.02/k))))],
 ['Mellow Brass','Vapor',t=>norm(add(k=>Math.pow(k,-1.2)*Math.exp(-k/(2+t*10))))],
 ['Glass Marimba','Vapor',t=>norm(add(k=>k===1?1:k===4?.5*(1-t*.6):k===10?.25*(1-t):k===3?.06*t:0))],
 ['Dreamy Pad','Vapor',t=>norm(add(k=>(1/k)*Math.exp(-Math.pow((k-1)/(2+t*14),2))*(k%2?1:.6)))],
 ['Chorus Organ','Vapor',t=>norm(add(k=>[1,2,3,4,6,8].indexOf(k)>=0?[1,.7,.45*(.5+t),.4,.2*t,.25*(1-t)][[1,2,3,4,6,8].indexOf(k)]:0))],
 ['Warm Triangle','Vapor',t=>norm(add(k=>k%2?Math.pow(k,-2+.8*t):(t*.15/k)))],
 ['Soft Square','Vapor',t=>norm(add(k=>k%2?(1/k)*Math.exp(-k/(3+t*12)):0))],
 /* Spectral Waves 1 and 2: the 64 waves of the Classic oscillator (wave 1 sine, wave 2 triangle, waves 3 to 64 our own spectra), 32 frames each */
 ['Spectral Waves 1','Spectral',t=>specWave(Math.round(t*31))],
 ['Spectral Waves 2','Spectral',t=>specWave(32+Math.round(t*31))],
];
G.RECIPES=RECIPES;
G.recipeNames=()=>RECIPES.map(r=>({name:r[0],cat:r[1]}));
G.makeTable=function(name,nf){
  const r=RECIPES.find(x=>x[0]===name);if(!r)return null;
  const frames=[];nf=nf||NF;for(let f=0;f<nf;f++)frames.push(r[2](f/(nf-1)));
  return new WT(name,r[1],frames);};
G.WTfromFrames=function(name,cat,frames2048){return new WT(name,cat,frames2048);};
/* frame splitting for imports: Float32Array samples -> frames of length fl, resampled to 2048 */
G.splitFrames=function(data,fl){
  if(data.length<fl)fl=data.length; // a file shorter than one frame is one cycle (no reading past the end)
  const nf=Math.max(1,Math.min(256,Math.floor(data.length/fl))),frames=[];
  for(let f=0;f<nf;f++){const fr=new Float64Array(N);for(let i=0;i<N;i++){const p=i/N*fl,a=Math.floor(p),b=(a+1)%fl,fq=p-a;fr[i]=data[f*fl+a]*(1-fq)+data[f*fl+b]*fq;}frames.push(dcrm(norm(fr)));}
  return frames;};
/* text to wave: each letter becomes a frame from vowel formants or a noise band (offline, our own) */
G.textFrames=function(text){
  const frames=[];const s=(text||'meow').toLowerCase().replace(/[^a-z]/g,'');
  for(const ch of (s||'meow')){
    let fr;
    if(FORM[ch]){const F=FORM[ch];fr=vowelFrame(F[0],F[1],F[2],110);}
    else{const c=ch.charCodeAt(0)-97,fc=500+c*180,bw=200+(c%5)*120;let seed=c*977+13;const r=()=>{seed=(seed*16807)%2147483647;return seed/2147483647;};
      const ph=[];for(let k=0;k<200;k++)ph.push(r()*TAU);
      fr=td(x=>{let a=0;for(let k=1;k<150;k++){const f=k*110;a+=Math.sin(TAU*k*x+ph[k])*Math.exp(-Math.pow((f-fc)/bw,2))/Math.sqrt(k);}return a;});}
    frames.push(dcrm(norm(fr)));}
  while(frames.length<4){frames.push(frames[frames.length-1]);}
  return frames;};
/* image to wave: columns are frames, rows are harmonics (brightness = amplitude) */
G.imageFrames=function(px,w,h){ // px: Uint8ClampedArray RGBA
  const nf=Math.min(w,64),frames=[];
  for(let f=0;f<nf;f++){const cx=Math.floor(f/(nf-1||1)*(w-1));
    const fr=add(k=>{const y=Math.floor((1-Math.min(k,128)/128)*(h-1));const o=(y*w+cx)*4;const v=(px[o]+px[o+1]+px[o+2])/765;return v*v/Math.sqrt(k);},128);
    frames.push(dcrm(norm(fr)));}
  return frames;};
/* morph two tables: linear spectral magnitude interpolation per frame position */
G.morphFrames=function(A,B,nf){
  const sa=A.spectra(),sb=B.spectra(),out=[];nf=nf||32;
  for(let f=0;f<nf;f++){const t=f/(nf-1),ia=Math.round(t*(A.nf-1)),ib=Math.round(t*(B.nf-1));
    const re=new Float64Array(N),im=new Float64Array(N);
    for(let k=1;k<N/2;k++){
      const ma=Math.hypot(sa[ia][0][k],sa[ia][1][k]),mb=Math.hypot(sb[ib][0][k],sb[ib][1][k]);
      const pa=Math.atan2(sa[ia][1][k],sa[ia][0][k]),pb=Math.atan2(sb[ib][1][k],sb[ib][0][k]);
      const m=ma*(1-t)+mb*t,p=t<.5?pa:pb;
      re[k]=m*Math.cos(p);im[k]=m*Math.sin(p);re[N-k]=re[k];im[N-k]=-im[k];}
    ifft(re,im);out.push(dcrm(norm(re)));}
  return out;};
G.N=N;G.norm=norm;G.dcrm=dcrm;
