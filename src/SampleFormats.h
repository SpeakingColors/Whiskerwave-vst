// SoundFont (.sf2, .sf3) and SFZ loaders for the sampler, and the loop a WAV file carries.
// Same rules as mockup-src/ui/ui_sfont.js (sf2Zones, sf2Load, sfzParse, sfzLoad); tests/fixtures checks both give the same zones.
#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <map>
#include "Voice.h"

namespace sfmt {
using whisker::SZone;

// mono floats of a reader (2 or more channels: the first two averaged, as the mockup does); at most maxLen frames
inline std::vector<float> readMono(juce::AudioFormatReader& rd, juce::int64 maxLen, std::vector<float>* side = nullptr) // side: half of left minus right, for stereo playback (left = mid + side)
{
    const int n = (int) std::min<juce::int64>(rd.lengthInSamples, maxLen); std::vector<float> d((size_t) std::max(0, n)); if (n <= 0) return d;
    juce::AudioBuffer<float> b((int) juce::jmax<unsigned>(1, rd.numChannels), n); rd.read(&b, 0, n, 0, true, true);
    for (int i = 0; i < n; ++i) d[(size_t) i] = b.getNumChannels() > 1 ? (b.getSample(0, i) + b.getSample(1, i)) * .5f : b.getSample(0, i);
    if (side != nullptr) { side->clear(); if (b.getNumChannels() > 1) { side->resize((size_t) n); for (int i = 0; i < n; ++i) (*side)[(size_t) i] = (b.getSample(0, i) - b.getSample(1, i)) * .5f; } }
    return d;
}
// the loop a WAV file carries (smpl chunk), as [start, end) in frames; false when it has none
inline bool wavLoop(const juce::AudioFormatReader& rd, double& ls, double& le)
{
    const auto& m = rd.metadataValues; if (!rd.getFormatName().containsIgnoreCase("wav") || m.getValue("NumSampleLoops", "0").getIntValue() < 1) return false;
    const double a = m.getValue("Loop0Start", "0").getLargeIntValue(), b = m.getValue("Loop0End", "0").getLargeIntValue(); if (b <= a) return false; ls = a; le = b + 1; return true;
}

// ---------------------------------------------------------------- SoundFont 2 and 3
struct Preset { int i = 0, bank = 0, prog = 0; juce::String name; };
struct Gen { int op; int amt; int lo, hi; };
struct SF2
{
    juce::MemoryBlock mb; const juce::uint8* u = nullptr; size_t size = 0;
    struct Ck { size_t o = 0, n = 0; bool ok = false; }; std::map<std::string, Ck> ck;
    struct Ph { juce::String name; int prog, bank, bag; }; std::vector<Ph> phdr; std::vector<int> pbag, ibag; std::vector<Gen> pgen, igen;
    struct In { int bag; }; std::vector<In> inst;
    struct Sh { juce::uint32 start, end, sl, el, sr; int pitch, corr, link, type; }; std::vector<Sh> shdr; std::vector<Preset> presets;
    int u16(size_t o) const { return o + 2 <= size ? (int) (u[o] | (u[o + 1] << 8)) : 0; }
    int s16(size_t o) const { return (int) (juce::int16) u16(o); }
    juce::uint32 u32(size_t o) const { return o + 4 <= size ? (juce::uint32) u[o] | ((juce::uint32) u[o + 1] << 8) | ((juce::uint32) u[o + 2] << 16) | ((juce::uint32) u[o + 3] << 24) : 0; }
    std::string four(size_t o) const { return o + 4 <= size ? std::string((const char*) u + o, 4) : std::string(); }
    juce::String str(size_t o, int n) const { std::string s; for (int i = 0; i < n && o + (size_t) i < size; ++i) { const char c = (char) u[o + (size_t) i]; if (!c) break; s += c; } return juce::String(s).trim(); }
    void walk(size_t a, size_t b) { size_t p = a; while (p + 8 <= b) { const auto id = four(p); const size_t n = u32(p + 4); if (id == "LIST") walk(p + 12, std::min(b, p + 8 + n)); else ck[id] = { p + 8, n, true }; p += 8 + n + (n & 1); } }
    bool load(const juce::File& f)
    {
        if (!f.loadFileAsData(mb)) return false; u = (const juce::uint8*) mb.getData(); size = mb.getSize();
        if (four(0) != "RIFF" || four(8) != "sfbk") return false; walk(12, size);
        for (auto k : { "phdr", "pbag", "pgen", "inst", "ibag", "igen", "shdr", "smpl" }) if (!ck[k].ok) return false;
        for (size_t i = 0; i < ck["phdr"].n / 38; ++i) { const size_t o = ck["phdr"].o + i * 38; phdr.push_back({ str(o, 20), u16(o + 20), u16(o + 22), u16(o + 24) }); }
        auto bags = [&](const char* c, std::vector<int>& v) { for (size_t i = 0; i < ck[c].n / 4; ++i) v.push_back(u16(ck[c].o + i * 4)); }; bags("pbag", pbag); bags("ibag", ibag);
        auto gens = [&](const char* c, std::vector<Gen>& v) { for (size_t i = 0; i < ck[c].n / 4; ++i) { const size_t o = ck[c].o + i * 4; v.push_back({ u16(o), s16(o + 2), (int) u[o + 2], (int) u[o + 3] }); } }; gens("pgen", pgen); gens("igen", igen);
        for (size_t i = 0; i < ck["inst"].n / 22; ++i) inst.push_back({ u16(ck["inst"].o + i * 22 + 20) });
        for (size_t i = 0; i < ck["shdr"].n / 46; ++i) { const size_t o = ck["shdr"].o + i * 46; shdr.push_back({ u32(o + 20), u32(o + 24), u32(o + 28), u32(o + 32), u32(o + 36), (int) u[o + 40], (int) (juce::int8) u[o + 41], u16(o + 42), u16(o + 44) }); }
        for (int i = 0; i + 1 < (int) phdr.size(); ++i) presets.push_back({ i, phdr[(size_t) i].bank, phdr[(size_t) i].prog, phdr[(size_t) i].name });
        std::stable_sort(presets.begin(), presets.end(), [](const Preset& a, const Preset& b) { return a.bank != b.bank ? a.bank < b.bank : a.prog < b.prog; });
        return true;
    }
    using Z = std::map<int, Gen>;
    Z zone(const std::vector<Gen>& G, int a, int b) const { Z z; for (int i = a; i < b && i < (int) G.size(); ++i) z[G[(size_t) i].op] = G[(size_t) i]; return z; }
    struct Zs { int si, lo, hi, vlo, vhi, root; double tune, g; bool nl; int os, oe, ols, ole; };
    std::vector<Zs> zones(int pi) const // the zones of one preset (index into phdr), before the sample data is read
    {
        std::vector<Zs> out; if (pi < 0 || pi + 1 >= (int) phdr.size()) return out;
        auto rng = [](const Z& z, int k, int& lo, int& hi) { auto it = z.find(k); if (it != z.end()) { lo = it->second.lo; hi = it->second.hi; } else { lo = 0; hi = 127; } };
        auto val = [](const Z& z, int k, int d) { auto it = z.find(k); return it != z.end() ? it->second.amt : d; };
        const int pb0 = phdr[(size_t) pi].bag, pb1 = phdr[(size_t) pi + 1].bag; Z pglob;
        for (int b = pb0; b < pb1 && b + 1 < (int) pbag.size(); ++b)
        {
            Z own = zone(pgen, pbag[(size_t) b], pbag[(size_t) b + 1]); Z pz = pglob; for (auto& kv : own) pz[kv.first] = kv.second;
            if (!pz.count(41)) { if (b == pb0) pglob = own; continue; }
            const int ii = pz[41].amt & 0xffff; if (ii + 1 >= (int) inst.size()) continue; const int i0 = inst[(size_t) ii].bag, i1 = inst[(size_t) ii + 1].bag; Z iglob;
            for (int c = i0; c < i1 && c + 1 < (int) ibag.size(); ++c)
            {
                Z iown = zone(igen, ibag[(size_t) c], ibag[(size_t) c + 1]); Z iz = iglob; for (auto& kv : iown) iz[kv.first] = kv.second;
                if (!iz.count(53)) { if (c == i0) iglob = iown; continue; }
                int klo, khi, plo, phi, vlo, vhi, qlo, qhi; rng(iz, 43, klo, khi); rng(pz, 43, plo, phi); rng(iz, 44, vlo, vhi); rng(pz, 44, qlo, qhi);
                const int lo = std::max(klo, plo), hi = std::min(khi, phi), vl = std::max(vlo, qlo), vh = std::min(vhi, qhi); if (lo > hi || vl > vh) continue;
                const int si = iz[53].amt & 0xffff; if (si >= (int) shdr.size()) continue; const auto& S = shdr[(size_t) si]; if (S.type & 0x8000) continue;
                if ((S.type & 7) == 2 && S.link < (int) shdr.size() && (shdr[(size_t) S.link].type & 7) == 4) continue; // the right half of a stereo pair: mixed into its left half
                const int ov = val(iz, 58, -1), root = ov >= 0 ? ov : (S.pitch <= 127 ? S.pitch : 60);
                const double tune = -((val(iz, 51, 0) + val(pz, 51, 0)) * 100.0 + val(iz, 52, 0) + val(pz, 52, 0) + S.corr), att = std::max(0, val(iz, 48, 0) + val(pz, 48, 0)); const int lm = val(iz, 54, 0) & 3;
                auto off = [&](int k, int kc) { return val(iz, k, 0) + 32768 * val(iz, kc, 0); };
                out.push_back({ si, lo, hi, vl, vh, root, tune, std::pow(10.0, -att / 200.0), !(lm == 1 || lm == 3), off(0, 4), off(1, 12), off(2, 45), off(3, 50) });
            }
        }
        return out;
    }
    struct Smp { std::vector<float> d, sd; double sr = 44100; bool rel = false; };
    Smp one(const Sh& s) const // one sample: 16 bit (plus sm24), or Ogg Vorbis in .sf3
    {
        Smp r; const size_t o = ck.at("smpl").o;
        if (s.type & 0x10)
        {
            if (o + s.end > size || s.end <= s.start) return r; juce::OggVorbisAudioFormat ogg;
            std::unique_ptr<juce::AudioFormatReader> rd(ogg.createReaderFor(new juce::MemoryInputStream(u + o + s.start, s.end - s.start, false), true)); if (rd == nullptr) return r;
            r.d = readMono(*rd, (juce::int64) 1 << 26, &r.sd); r.sr = rd->sampleRate; r.rel = true; return r;
        }
        const size_t n = s.end > s.start ? s.end - s.start : 0; r.d.assign(n, 0.f); r.sr = s.sr; auto it = ck.find("sm24"); const bool sm = it != ck.end() && it->second.ok;
        for (size_t i = 0; i < n; ++i) { const size_t k = s.start + i; if (o + k * 2 + 1 >= size) break; int y = s16(o + k * 2) * 256; if (sm && it->second.o + k < size) y += u[it->second.o + k]; r.d[i] = (float) (y / 8388608.0); }
        return r;
    }
    std::vector<SZone> load(int pi) const
    {
        std::vector<SZone> out; std::map<int, Smp> cache;
        for (const auto& z : zones(pi))
        {
            const auto& S = shdr[(size_t) z.si];
            if (!cache.count(z.si))
            {
                Smp a = one(S);
                if ((S.type & 7) == 4 && S.link < (int) shdr.size() && (shdr[(size_t) S.link].type & 7) == 2) { Smp b = one(shdr[(size_t) S.link]); const size_t n = std::min(a.d.size(), b.d.size()); a.d.resize(n); a.sd.assign(n, 0.f); for (size_t i = 0; i < n; ++i) { a.sd[i] = (a.d[i] - b.d[i]) * .5f; a.d[i] = (a.d[i] + b.d[i]) * .5f; } } /* a linked left and right pair becomes one stereo zone */
                cache[z.si] = std::move(a);
            }
            const Smp& A = cache[z.si]; const int n = (int) A.d.size(); if (n < 2) continue;
            // in .sf2 the loop points count from the start of the whole sample data; in .sf3 (compressed) from the start of this sample
            const double ls0 = A.rel ? (double) S.sl : (double) S.sl - S.start, le0 = A.rel ? (double) S.el : (double) S.el - S.start;
            const int a = juce::jlimit(0, n - 1, z.os), b = juce::jlimit(a + 1, n, n + z.oe);
            SZone Z; Z.d.assign(A.d.begin() + a, A.d.begin() + b); if (A.sd.size() == A.d.size()) Z.sd.assign(A.sd.begin() + a, A.sd.begin() + b); Z.sr = A.sr; Z.root = z.root; Z.tune = z.tune; Z.lo = z.lo; Z.hi = z.hi; Z.vlo = z.vlo; Z.vhi = z.vhi; Z.g = z.g;
            const double ls = juce::jlimit(0.0, (double) Z.d.size(), ls0 + z.ols - a), le = juce::jlimit(0.0, (double) Z.d.size(), le0 + z.ole - a);
            Z.nl = z.nl || le - ls < 16; Z.ls = Z.nl ? 0 : ls; Z.le = Z.nl ? 0 : le; out.push_back(std::move(Z));
        }
        return out;
    }
};

// ---------------------------------------------------------------- SFZ
inline double sfzNote(juce::String s)
{
    s = s.trim().toLowerCase(); if (s.isEmpty()) return NAN; if (s.containsOnly("-0123456789")) return s.getIntValue();
    static const int pc[7] = { 9, 11, 0, 2, 4, 5, 7 }; const juce::juce_wchar c = s[0]; if (c < 'a' || c > 'g') return NAN; int i = 1, acc = 0;
    if (s[i] == '#') { acc = 1; ++i; } else if (s[i] == 'b' && s.length() > 2) { acc = -1; ++i; }
    const auto oct = s.substring(i); if (oct.isEmpty() || !oct.containsOnly("-0123456789")) return NAN; return (oct.getIntValue() + 1) * 12 + pc[c - 'a'] + acc;
}
using Region = std::map<std::string, juce::String>;
inline std::vector<Region> sfzParse(juce::String text)
{
    { // comments
        juce::String o; int i = 0; const int n = text.length();
        while (i < n) { if (text[i] == '/' && i + 1 < n && text[i + 1] == '*') { const int e = text.indexOf(i + 2, "*/"); i = e < 0 ? n : e + 2; o << " "; } else if (text[i] == '/' && i + 1 < n && text[i + 1] == '/') { while (i < n && text[i] != '\n') ++i; o << " "; } else o << juce::String::charToString(text[i++]); }
        text = o;
    }
    { // #define $NAME value, then replace, longest names first
        std::vector<std::pair<juce::String, juce::String>> defs; juce::StringArray lines = juce::StringArray::fromLines(text); juce::String o;
        for (auto& l : lines) { const auto t = l.trimStart(); if (t.startsWith("#define")) { auto r = t.substring(7).trim(); const int sp = r.indexOfAnyOf(" \t"); if (r.startsWithChar('$') && sp > 0) defs.push_back({ r.substring(0, sp), r.substring(sp).trim() }); o << " \n"; } else o << l << "\n"; }
        std::sort(defs.begin(), defs.end(), [](auto& a, auto& b) { return a.first.length() > b.first.length(); }); for (auto& d : defs) o = o.replace(d.first, d.second); text = o;
    }
    struct Tok { bool head; std::string k; int at, end; }; std::vector<Tok> toks; const int n = text.length();
    auto word = [](juce::juce_wchar c) { return juce::CharacterFunctions::isLetterOrDigit(c) || c == '_'; };
    for (int i = 0; i < n; ++i)
    {
        if (text[i] == '<') { int j = i + 1; while (j < n && word(text[j])) ++j; if (j < n && text[j] == '>' && j > i + 1) { if (!toks.empty()) toks.back().end = i; toks.push_back({ true, text.substring(i + 1, j).toLowerCase().toStdString(), j + 1, n }); i = j; } continue; }
        if (word(text[i]) && (i == 0 || !word(text[i - 1]))) { int j = i; while (j < n && word(text[j])) ++j; if (j < n && text[j] == '=') { if (!toks.empty()) toks.back().end = i; toks.push_back({ false, text.substring(i, j).toLowerCase().toStdString(), j + 1, n }); i = j; } }
    }
    std::map<std::string, Region> L { { "control", {} }, { "global", {} }, { "master", {} }, { "group", {} } }; std::vector<Region> out; int cur = -1; std::string head;
    for (auto& t : toks)
    {
        if (t.head) { head = t.k; cur = -1;
            if (head == "region") { Region r; for (auto lv : { "control", "global", "master", "group" }) for (auto& kv : L[lv]) r[kv.first] = kv.second; out.push_back(r); cur = (int) out.size() - 1; }
            else if (head == "global") { L["global"].clear(); L["master"].clear(); L["group"].clear(); } else if (head == "master") { L["master"].clear(); L["group"].clear(); } else if (head == "group") L["group"].clear(); else if (head == "control") L["control"].clear();
            continue; }
        juce::String v = text.substring(t.at, t.end);
        if (t.k == "sample") { const int nl = v.indexOfAnyOf("\r\n"); if (nl >= 0) v = v.substring(0, nl); v = v.trim(); } else { v = v.trim(); const int sp = v.indexOfAnyOf(" \t\r\n"); if (sp >= 0) v = v.substring(0, sp); }
        if (head == "region" && cur >= 0) out[(size_t) cur][t.k] = v; else if (L.count(head)) L[head][t.k] = v;
    }
    return out;
}
inline std::vector<SZone> sfzLoad(const juce::File& sfz, juce::AudioFormatManager& fm)
{
    std::vector<SZone> out; const auto regs = sfzParse(sfz.loadFileAsString()); struct C { std::vector<float> d, sd; double sr = 0, ls = -1, le = -1; bool ok = false; }; std::map<juce::String, C> cache;
    for (auto r : regs)
    {
        auto has = [&](const char* k) { return r.count(k) > 0; }; auto num = [&](const char* k, double d) { if (!has(k)) return d; const auto s = r[k].trim(); return s.containsAnyOf("0123456789") ? s.getDoubleValue() : d; };
        auto note = [&](const char* k, double d) { if (!has(k)) return d; const double x = sfzNote(r[k]); return std::isfinite(x) ? x : d; };
        if (!has("sample") || r["sample"].startsWithChar('*')) continue;
        const juce::String path = (has("default_path") ? r["default_path"] : juce::String()) + r["sample"]; const auto f = sfz.getParentDirectory().getChildFile(path.replaceCharacter('\\', '/'));
        if (!cache.count(path)) { C c; std::unique_ptr<juce::AudioFormatReader> rd(fm.createReaderFor(f)); if (rd != nullptr) { c.d = readMono(*rd, (juce::int64) 1 << 26, &c.sd); c.sr = rd->sampleRate; double a, b; if (wavLoop(*rd, a, b)) { c.ls = a; c.le = b; } c.ok = !c.d.empty(); } cache[path] = std::move(c); }
        const C& A = cache[path]; if (!A.ok) continue;
        double lo = note("lokey", 0), hi = note("hikey", 127), pc = note("pitch_keycenter", 60);
        if (has("key")) { const double k = sfzNote(r["key"]); if (std::isfinite(k)) { lo = hi = pc = k; if (has("pitch_keycenter")) pc = note("pitch_keycenter", k); } }
        const int n = (int) A.d.size(), a = juce::jlimit(0, n - 1, (int) std::lround(num("offset", 0))), b = juce::jlimit(a + 1, n, has("end") ? (int) std::lround(num("end", n - 1)) + 1 : n);
        const juce::String lm = (has("loop_mode") ? r["loop_mode"] : has("loopmode") ? r["loopmode"] : juce::String()).toLowerCase(); double ls = -1, le = -1;
        if (has("loop_start") || has("loopstart")) { ls = num("loop_start", num("loopstart", 0)); le = num("loop_end", num("loopend", n - 1)) + 1; } else if (A.ls >= 0) { ls = A.ls; le = A.le; }
        const bool loops = lm == "loop_continuous" || lm == "loop_sustain" || (lm.isEmpty() && ls >= 0); ls -= a; le -= a;
        SZone Z; Z.d.assign(A.d.begin() + a, A.d.begin() + b); if (A.sd.size() == A.d.size()) Z.sd.assign(A.sd.begin() + a, A.sd.begin() + b); Z.sr = A.sr; const bool ok = loops && ls >= 0 && le - ls >= 16 && le <= (double) Z.d.size();
        Z.root = juce::jlimit(0, 127, (int) pc); Z.tune = -(num("tune", 0) + num("transpose", 0) * 100); Z.lo = juce::jlimit(0, 127, (int) lo); Z.hi = juce::jlimit(0, 127, (int) hi);
        Z.vlo = juce::jlimit(0, 127, (int) num("lovel", 0)); Z.vhi = juce::jlimit(0, 127, (int) num("hivel", 127)); Z.ls = ok ? ls : 0; Z.le = ok ? le : 0; Z.nl = !ok; Z.g = std::pow(10.0, num("volume", 0) / 20); out.push_back(std::move(Z));
    }
    return out;
}
inline juce::String zoneSummary(const std::vector<SZone>& zs)
{
    juce::String o; for (auto& z : zs) { double a = 0; for (float x : z.d) a += std::abs(x); o << juce::String(a, 2) << " " << z.root << " " << z.lo << " " << z.hi << " " << z.vlo << " " << z.vhi << " " << (int) z.d.size() << " " << (int) std::lround(z.ls) << " " << (int) std::lround(z.le) << " " << (z.nl ? 1 : 0) << " " << (int) std::lround(z.tune) << " " << juce::String(z.g, 3); if (z.sd.size() == z.d.size() && !z.sd.empty()) { double b = 0; for (float x : z.sd) b += std::abs(x); o << " st " << juce::String(b, 2); } o << "\n"; }
    return o;
}
} // namespace sfmt
