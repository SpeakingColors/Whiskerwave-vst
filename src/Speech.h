#pragma once
// Speech: the text to speech oscillator (Algorithm "Speech"), same as dsp_speech.js in the mockup.
// Our own formant synthesiser (cascade of five resonators plus a parallel noise branch) and our own letter to sound rules
// with a small word list (tables in SpeechData.h, generated from the mockup). Shape = speed, Mod = voice size.
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include "SpeechData.h"
namespace whisker {
struct SpSeg { int a = 0, b = 0, s = -1; };
struct SpProg { std::vector<int> ids; std::vector<SpSeg> segA, segW, segS; std::vector<double> row; };

inline bool spIsV(char c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'y'; }
inline bool spIsC(char c) { return c >= 'a' && c <= 'z' && ! spIsV(c); }
inline int spIndex(const std::string& n) { for (int i = 0; i < kSpN; ++i) if (n == kSpNames[i]) return i; return -1; }
inline const char* spExpOf(const std::string& s) { for (int i = 0; i < kSpExpN; ++i) if (s == kSpExp[i].sym) return kSpExp[i].to; return nullptr; }
inline bool spIsVowelSym(const std::string& s)
{
    static const char* const V[] = { "IY", "IH", "EH", "AE", "AA", "AH", "AO", "UH", "UW", "ER", "AX", "AY", "EY", "OW", "AW", "OY" };
    for (auto* v : V) if (s == v) return true; return false;
}
inline void spSplit(const std::string& s, std::vector<std::string>& out)
{
    std::string cur; for (char c : s) { if (c == ' ' || c == '\t' || c == '\n') { if (! cur.empty()) out.push_back(cur); cur.clear(); } else cur += c; } if (! cur.empty()) out.push_back(cur);
}
// does context pattern pat match the padded word w going right (dir 1) or left (dir -1) from position i?
inline bool spCtx(const char* pat, const std::string& w, int i, int dir)
{
    const int L = (int) std::char_traits<char>::length(pat); int p = dir > 0 ? 0 : L - 1; const int n = (int) w.size();
    auto in = [&](int k) { return k >= 0 && k < n; };
    while (dir > 0 ? p < L : p >= 0)
    {
        const char ch = pat[p]; p += dir;
        if (ch == '#') { if (! (in(i) && spIsV(w[(size_t) i]))) return false; while (in(i) && spIsV(w[(size_t) i])) i += dir; }
        else if (ch == ':') { while (in(i) && spIsC(w[(size_t) i])) i += dir; }
        else if (ch == '^') { if (! (in(i) && spIsC(w[(size_t) i]))) return false; i += dir; }
        else if (ch == '+') { if (! (in(i) && (w[(size_t) i] == 'e' || w[(size_t) i] == 'i' || w[(size_t) i] == 'y'))) return false; i += dir; }
        else if (ch == '.') { if (! (in(i) && std::string("bdvgjlmnrwz").find(w[(size_t) i]) != std::string::npos)) return false; i += dir; }
        else { if (! (in(i) && w[(size_t) i] == ch)) return false; i += dir; }
    }
    return true;
}
// one word (letters only) to ARPAbet symbols
inline std::vector<std::string> spWord(const std::string& word)
{
    std::vector<std::string> out; for (int i = 0; i < kSpDictN; ++i) if (word == kSpDict[i].w) { spSplit(kSpDict[i].p, out); return out; }
    const std::string w = " " + word + " "; int i = 1;
    while (i < (int) w.size() - 1)
    {
        const char c = w[(size_t) i]; bool done = false;
        for (int r = 0; r < kSpRulesN && ! done; ++r)
        {
            const SpRule& R = kSpRules[r]; if (R.c != c) continue; const std::string m(R.m);
            if (w.compare((size_t) i, m.size(), m) != 0) continue; if (! spCtx(R.r, w, i + (int) m.size(), 1)) continue; if (! spCtx(R.l, w, i - 1, -1)) continue;
            spSplit(R.p, out); i += (int) m.size(); done = true;
        }
        if (! done) i++;
    }
    return out;
}
// text to a program: flat sounds plus segments (whole, words, syllables)
inline SpProg spCompile(const std::string& textIn)
{
    SpProg P; std::string t; for (char c : textIn) { if ((int) t.size() >= 200) break; t += (char) std::tolower((unsigned char) c); }
    std::vector<std::vector<std::string>> words; const int n = (int) t.size();
    for (int i = 0; i < n;)
    {
        const char c = t[(size_t) i];
        if (c == '[') { const size_t j = t.find(']', (size_t) i); if (j == std::string::npos) { ++i; continue; }
            std::string in = t.substr((size_t) i + 1, j - (size_t) i - 1); for (auto& ch : in) ch = (char) std::toupper((unsigned char) ch); std::vector<std::string> s0, s; spSplit(in, s0);
            for (auto& x : s0) if (spIndex(x) >= 0 || spExpOf(x) || spIsVowelSym(x)) s.push_back(x); if (! s.empty()) words.push_back(s); i = (int) j + 1; }
        else if ((c >= 'a' && c <= 'z') || c == '\'') { int j = i; std::string wd; while (j < n && ((t[(size_t) j] >= 'a' && t[(size_t) j] <= 'z') || t[(size_t) j] == '\'')) { if (t[(size_t) j] != '\'') wd += t[(size_t) j]; ++j; }
            auto s = spWord(wd); if (! s.empty()) words.push_back(s); i = j; }
        else if (c >= '0' && c <= '9') { words.push_back(spWord(kSpDig[c - '0'])); ++i; }
        else if (c == ',' || c == '.' || c == '!' || c == '?' || c == ';') { words.push_back({ "PAU" }); ++i; }
        else ++i;
    }
    auto add = [&](const std::string& s) { const int st = (int) P.ids.size(); std::vector<std::string> ex; if (auto* e = spExpOf(s)) spSplit(e, ex); else ex.push_back(s); for (auto& e : ex) P.ids.push_back(spIndex(e)); return st; };
    int lastV = -1;
    for (auto& w : words)
    {
        if (w.size() == 1 && w[0] == "PAU") { add("PAU"); continue; }
        const int wa = (int) P.ids.size(); int wv = -1; std::vector<int> vpos; for (int j = 0; j < (int) w.size(); ++j) if (spIsVowelSym(w[(size_t) j])) vpos.push_back(j);
        std::vector<int> sb { 0 }; for (size_t q = 1; q < vpos.size(); ++q) { const int gap = vpos[q] - vpos[q - 1] - 1; sb.push_back(gap > 0 ? vpos[q] - 1 : vpos[q]); }
        std::vector<int> starts, sv;
        for (int j = 0; j < (int) w.size(); ++j) { if (std::find(sb.begin(), sb.end(), j) != sb.end()) starts.push_back((int) P.ids.size()); const int at = add(w[(size_t) j]); if (spIsVowelSym(w[(size_t) j])) { wv = at; lastV = at; sv.push_back(at); } }
        const int wb = (int) P.ids.size(); P.segW.push_back({ wa, wb, wv });
        for (size_t q = 0; q < starts.size(); ++q) { const int a = starts[q], b = q + 1 < starts.size() ? starts[q + 1] : wb; P.segS.push_back({ a, b, q < sv.size() ? sv[q] : -1 }); }
        if (starts.empty()) P.segS.push_back({ wa, wb, -1 });
    }
    P.segA.push_back({ 0, (int) P.ids.size(), lastV });
    const int N = (int) P.ids.size(); P.row.assign((size_t) N * 13, 0.0);
    auto flags = [&](int j) { return (int) kSpPh[P.ids[(size_t) j]][13]; };
    for (int j = 0; j < N; ++j)
    {
        const double* d = kSpPh[P.ids[(size_t) j]]; for (int k = 0; k < 13; ++k) P.row[(size_t) (j * 13 + k)] = d[k];
        if (flags(j) & 2) { int q = j + 1; while (q < N && (flags(q) & 2)) ++q; if (q < N) { const double* e = kSpPh[P.ids[(size_t) q]]; for (int k = 0; k < 6; ++k) P.row[(size_t) (j * 13 + k)] = e[k]; } }
    }
    return P;
}
// per voice state
struct SpVoice
{
    int a = 0, b = 0, s = -1, i = 0; double te = 0, p = 0, gp = 0; uint32_t rs = 1; int c = 0; double y1[5] = {}, y2[5] = {}, ca[5] = {}, cb[5] = {}, cc[5] = {};
    double f1 = 0, f2 = 0, fg = 0, fk = 1, AV = 0, AH = 0, AF = 0, xp = 0; bool on = false;
    void start(const SpProg* P, const SpSeg* seg, int note, int o)
    {
        on = P != nullptr && seg != nullptr && seg->b > seg->a; if (! on) return; a = seg->a; b = seg->b; s = seg->s; i = a; te = 0; p = 0; gp = 0; rs = (uint32_t) (777 + note * 131 + o * 17); c = 0;
        for (int j = 0; j < 5; ++j) { y1[j] = 0; y2[j] = 0; } f1 = 0; f2 = 0; xp = 0;
    }
    double val(const SpProg& P, int k, double dur, double tr) const
    {
        const double* R = P.row.data(); const double T = R[i * 13 + k]; const double tl = dur - te;
        if (te < tr && i > a) return R[(i - 1) * 13 + k] + (T - R[(i - 1) * 13 + k]) * (.5 + .5 * te / tr);
        if (tl < tr && i + 1 < b) return T + (R[(i + 1) * 13 + k] - T) * (.5 * (1 - tl / tr)); return T;
    }
    double tick(const SpProg* P, double sh, double md, double dt, double sr, bool gate)
    {
        constexpr double TAU = 6.283185307179586, PI = 3.141592653589793; static const double F45[2] = { 3500, 4500 }, B45[2] = { 250, 300 };
        if (! on || P == nullptr || i >= b) return 0; const double* R = P->row.data(); const double rate = std::pow(2.0, sh * 2 - 1);
        const double dur = R[i * 13 + 11] * .001 * sr / rate, tr = std::min(R[i * 13 + 12] * .001 * sr / rate, dur * .5);
        if ((c & 31) == 0)
        {
            const double kk = .8 + .4 * md;
            for (int j = 0; j < 5; ++j) { const double F = j < 3 ? val(*P, j, dur, tr) * kk : F45[j - 3] * kk, B = j < 3 ? val(*P, j + 3, dur, tr) : B45[j - 3], Fc = std::min(F, sr * .45);
                const double C = -std::exp(-2 * PI * B / sr), Bq = 2 * std::exp(-PI * B / sr) * std::cos(TAU * Fc / sr); cb[j] = Bq; cc[j] = C; ca[j] = 1 - Bq - C; }
            AV = val(*P, 6, dur, tr); AH = val(*P, 7, dur, tr); AF = val(*P, 8, dur, tr);
            const double FF = std::min(std::max(val(*P, 9, dur, tr), 100.0), sr * .45), FB = std::max(val(*P, 10, dur, tr), 50.0); fg = std::tan(PI * FF / sr); fk = FB / FF;
        }
        c++;
        p += dt; p -= std::floor(p); const double q = p, g = q < .4 ? .5 * (1 - std::cos(PI * q / .4)) : q < .56 ? std::cos(PI * (q - .4) / .32) : 0; const double vo = (g - gp) / std::max(dt, 1e-6) * .25; gp = g;
        rs = rs * 1664525u + 1013904223u; const double nz = rs / 4294967296.0 * 2 - 1;
        double x = vo * AV + nz * AH * .6 * (.5 + g);
        for (int j = 0; j < 5; ++j) { const double y = ca[j] * x + cb[j] * y1[j] + cc[j] * y2[j]; y2[j] = y1[j]; y1[j] = y; x = y; }
        const double hp = (nz - (fk + fg) * f1 - f2) / (1 + fk * fg + fg * fg), bp = fg * hp + f1; f1 = fg * hp + bp; const double lp = fg * bp + f2; f2 = fg * bp + lp;
        const double em = x - .5 * xp; xp = x; // a little lift of the highs (lips)
        const double out = em * .4 + fk * bp * AF * 1.6;
        if (! (gate && i == s && te >= dur * .5)) te += 1;
        if (te >= dur) { i++; te = 0; }
        return out;
    }
};
}
