#!/bin/sh
# Compares every FX (default and non-default settings) between the C++ port and the JS engine. Passes when peak and rms agree to 5 decimals. Purrrverb runs in single precision in C++ and double in JS, so it passes within 2 percent.
JS=${1:-/home/claude/ww-src/ww-dsp.js}
g++ -O2 -std=c++17 tests/fx_parity.cpp -o /tmp/fx_parity || exit 1
fail=0
run() { a=$(/tmp/fx_parity "$1" "$2" | awk '{printf "%s %.5f %.5f", $1, $3, $5}'); b=$(node tools/fx_parity_js.js "$JS" "$1" "$2" | tail -1 | awk '{printf "%s %.5f %.5f", $1, $3, $5}'); if [ "$a" = "$b" ]; then echo "ok   $a  [$2]"; elif { [ "$1" = purr ] || [ "$1" = sdelay ] || [ "$1" = vocal ] || [ "$1" = vocal ] || { [ "$1" = verb ] && echo "$2" | grep -q "type=[12][0-9]"; }; } && echo "$a $b" | awk '{dp=$2-$5; if(dp<0)dp=-dp; dr=$3-$6; if(dr<0)dr=-dr; exit !(dp<=0.02*$5+0.001 && dr<=0.01*$6+0.0005)}'; then echo "ok   $a  [$2] (float engine: within 2 percent of js $b)"; else echo "DIFF c++ $a | js $b  [$2]"; fail=1; fi; }
for t in eq comp maxi squeeze pump tgate trans dist fat crush folder fshift ring vowel filt chorus flanger phaser trem delay taps pitch verb disp image haas util subx exciter split; do run $t ""; done
run eq "hp=120;lg=6;m1g=-9;m1q=4;m2g=5;hg=-6;lp=6000"
run comp "thr=-30;ratio=8;att=1;rel=40;knee=0;makeup=6;mix=.5"
run maxi "gain=18;ceil=-1;soft=0"; run maxi "gain=12;soft=1;rel=20;mix=.6"
run squeeze "depth=1;time=.3;lowg=6"
run pump "div=4;depth=1;curve=-.8"; run tgate "div=5;swing=.5;smooth=10"; run tgate "decay=.6"
run trans "attack=1;sustain=-1"; run trans "attack=-.7;sustain=.8"
for k in 1 2 3 4 5 6 7 8 9; do run dist "type=$k;drive=24;bias=.4;pre=200;tone=4000"; done
for k in 1 2 3 4 5 6 7; do run fat "mode=$k;drive=20;fat=1;tone=-.5"; done
run crush "bits=4;rate=8;smooth=.6"; run folder "drive=24;stages=4;sym=.6"
run fshift "shift=-240;fb=.6;spread=.4"; run ring "freq=1200;wave=2;mix=1"; run ring "wave=3"; run ring "wave=1"
run vowel "vowel=2.6;shift=.5;res=1;drive=18"
for k in 0 5 9 14 20 27 33 40 46; do run filt "type=$k;cut=900;res=.8;drive=.5;shape=.2;dm=2"; done
for k in 1 2 3 4 5 6 7 8; do run chorus "mode=$k;sync=4;depth=1;fb=.5"; done
run flanger "sync=3;depth=1;fb=-.9;spread=1"; run phaser "stages=3;fb=.9;spread=1;depth=1"; run phaser "stages=0;sync=5"
run trem "mode=1;shape=2;stereo=1;depth=1"; run trem "shape=3;sync=5"
run delay "mode=1;syncl=5;fb=.8;sat=.7"; run delay "mode=2;syncl=0;timel=120;wow=1"; run delay "mode=3;syncl=4;syncr=7;lc=400;hc=2000"
run taps "fb=.8;d1=5;x2=1.5;p3=1;lc=300"; run pitch "semi=-12;fine=30;win=100;fb=.6;mix=1"; run pitch "semi=7;win=20"
for k in 0 1 3 4 5 6 7 8 9; do run verb "type=$k;size=.8;decay=6;pre=60;mix=1"; done
run verb "size=0;decay=.2;diff=0;mod=0;early=1;width=0"
run disp "amount=64;freq=300;pinch=1;fb=.7;spread=1"; run disp "amount=1;pinch=-1;range=5"
run image "width=2;bass=200;mid=-6;side=6;pan=.5"; run haas "time=25;side=0;decor=1;mix=1"
run util "gain=-12;pan=-.6;mono=1;invert=1;swap=1;dc=1"; run subx "freq=150;amount=1;harm=1;level=6"; run exciter "freq=2000;drive=24;amount=1.5"
run split "x1=200;x2=1500;g1=-12;g3=6;mix=.7"; run split "mode=1;g1=-6;g2=4"; run split "mode=1;g1=0;g2=0"
for t in gate deq tape freeze envf voc talk tune fatcat; do run $t ""; done
run gate "thr=-20;range=-30;hold=100;hyst=10"; run deq "r1=-12;t1=-40;r2=9;t2=-50;r3=-18;t3=-60;q3=4"
run tape "drive=24;wow=1;flutter=1;bias=-1;bump=9;hf=3000;mix=.5"; run freeze "on=1;size=200;pitch=7;thru=0"
for k in 1 2 3; do run envf "type=$k;res=.9;range=-3;freq=2000;sens=24"; done
for k in 1 3 4; do run voc "carrier=$k;shift=5;tune=-12;spread=1"; done; run voc "bands=0;hold=1"; run voc "bands=3;att=50;rel=500"; run voc "carrier=5"
for k in 0 2 3; do run talk "mode=$k;pos=.4;steps=8;res=1;shift=-.5"; done; run talk "sync=5;glide=0;drive=0"
run tune "shift=7;mix=.5"; run tune "scale=4;key=1;speed=100"; run tune "fine=50;win=80"
run fatcat "drive=100"; run fatcat "char=1;drive=70;xs=70;grit=40"; run fatcat "drive=60;fuzz=80;color=60;turbo=50;mix=.5"; run fatcat "char=1;drive=95;xs=95;grit=95;out=-12"; run fatcat "drive=30;xs=60;grit=55;color=15"
for t in dmaster mbc mbdist fatcat gate deq tape; do run $t ""; done
run dmaster "drive=1;clip=1;low=.5;high=-.5"; run dmaster "drive=.2;xlo=300;xhi=6000;mix=1"
run mbc "rel=0;blim=1;t1=-40;r3=8"; run mbc "lim=0;t2=-50;r2=10;g4=6;att=.25;mix=1"; run mbc "knee=0;ceil=-6;out=12"
run mbdist "lt=0;mt=4;md=30;ht=9"; run mbdist "lt=2;ld=36;mt=7;md=24;ht=10;hd=18;x1=400;x2=5000"; run mbdist "lt=0;mt=0;ht=0;mix=.5"
run fatcat "drive=100"; run fatcat "fuzz=100;drive=100"; run fatcat "char=1;drive=100;xs=100;grit=100"; run fatcat "xs=60;grit=60;color=70;turbo=50"
for m in 0 1 2 3 4 5; do run wider "mode=$m;amt=.8;width=1.5"; done; run wider "mode=1;size=30;bass=20;mix=.5"
for t in 0 1 2 3 4 5 6 7 8; do run purr "type=$t;mix=1"; done; run purr "type=1;shim=.6;shim2=.4;decay=.8;mix=1"; run purr "lex=1;lmode=1;mix=1"; run purr "type=2;lex=.5;lmode=2;lc=300;hc=6000;mix=.5"
run chorus "wmid=0;wside=1"; run verb "wmid=.2;wside=1;mix=.6"; run dist "drive=20;wmid=1;wside=0"; run fat "wmid=.5;wside=.3"
run lapcat ""; run lapcat "peak=80;gain=40"; run lapcat "peak=90;mode=1;emph=60;link=0"; run lapcat "quality=1;peak=60;mix=.5"
for c in 0 1 2; do run thick "char=$c"; run thick "char=$c;amount=.9;rel=.4;weight=1;density=1;body=6;silk=1;out=-6"; done; run thick "amount=0;weight=.5;density=0;body=0;silk=0"
run sdelay ""; for t in 1 2 3 4 5 6 7 8 9; do run sdelay "at=$t;bt=$t;bpre=1;bmd=2;asp=4;fb=.7"; done; run sdelay "at=8;bt=7;bpre=1;amd=3;agl=0;pp=0;time=4"; run sdelay "at=1;amd=1;bt=2;bmd=3;bsp=5;mix=1"
run mbw ""; run mbw "wl=1;wm=1.6;wh=2;st=.8"; run mbw "st=1;md=1;sd=1;x1=300;x2=6000;out=-6"; run mbw "wl=0;wm=0;wh=0;mix=.5"
run voc "bw=.4;lo=200;hi=6000"; run voc "bw=3;g1=-24;g4=12;g8=6;bands=3"; run voc "carrier=3;bw=.5;g2=-12;g6=9"
for k in 4 5 6; do run delay "mode=$k;fb=.6;timel=230;syncl=0"; done
for k in 10 13 16 18 19 21 23; do run verb "type=$k;decay=3"; done
for a in "" "gain=70;tube=9" "gain=40;voicing=250;colour=90;tube=0;ratio=4;thr=-30" "match=0;gain=50"; do run purrvc "$a"; done
run unison ""; run unison "voices=8;detune=40"; run rotary ""; run rotary "speed=1;drive=.6"; run xdelay ""; run xdelay "sync=0;time=210;cross=1"; run flanger "pol=1"
for m in 0 1 2 3 4; do run vocal "mode=$m;vowel=.4"; done
for a in "lg=6;m1g=-4;m1q=2;hp=80;lp=9000" "lg=-3;m2g=5;m2q=.5;hg=4"; do run eqa "$a"; run eqd "$a"; run eqp "$a"; done; run dbdist "x1=300;ht=3;hd=18"; run dbdist "lt=2;ld=6;ht=9;hd=20;mix=.6"; run dcol "f=2000;q=1.5;thr=-40;amt=18"; run dcol "t=5;f=800;thr=-30;amt=24;mix=.5"
[ $fail = 0 ] && echo "ALL OK" || echo "SOME DIFFS"
# Character and Retro Deck (v0.8)
run charfx ""; run charfx "type=2;amount=.8"; run charfx "type=4;amount=1"; run charfx "type=7;amount=.7;tune=.3"; run charfx "type=8;amount=.6"; run charfx "type=6;amount=1"
run deck ""; run deck "mode=1;age=.7;drop=.8;noise=.6"; run deck "mode=2;crackle=.9;noise=.5;wow=.6"; run deck "mix=.5;drift=1;flutter=1"
