#!/bin/sh
# Speech: the text compiler must give the same sounds in the plugin and the mockup (tests/speech_texts.txt)
set -e; D=${1:-/home/claude/ww-src/ww-dsp.js}
g++ -O2 -std=c++17 tests/speech_compile.cpp -o /tmp/spc
/tmp/spc < tests/speech_texts.txt > /tmp/spc.txt
node tools/speech_compile_js.js "$D" < tests/speech_texts.txt | head -n "$(wc -l < tests/speech_texts.txt)" > /tmp/spj.txt
if diff -q /tmp/spc.txt /tmp/spj.txt >/dev/null; then echo "speech compile: ALL OK ($(wc -l < tests/speech_texts.txt) lines)"; else echo "speech compile: DIFF"; diff /tmp/spc.txt /tmp/spj.txt | head; exit 1; fi
