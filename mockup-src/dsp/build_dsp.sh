#!/bin/sh
cd /home/claude/ww-src
cat dsp1.js dsp_clicks.js dsp_filt.js dsp_alg.js dsp_speech.js dsp_va.js dsp_rave.js dsp2.js dsp3a.js dsp3b.js dsp3c.js dsp3e.js dsp3f.js dsp3g.js dsp3h.js dsp_vc.js dsp3i.js dsp3j.js dsp3k.js dsp3d.js > ww-dsp.js
node --check ww-dsp.js && echo syntax-ok
