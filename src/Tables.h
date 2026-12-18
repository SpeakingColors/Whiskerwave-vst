// Wavetables: band-limited levels, spectral warp and smear (WT.build in dsp1.js), warp functions.
#pragma once
#include <array>
#include <cassert>
#include <string>
#include <cmath>
#include <cstdint>
#include <memory>
#include <mutex>
#include <chrono>
#include <vector>
#include <map>
#include "Dsp.h"
#include "TableNames.h"
namespace whisker {
constexpr int kBlock = 32;           // control rate block, like the JS engine
constexpr int kMaxVoices = 256, kStartVoices = 32; // voices beyond the first 32 are made on the message thread when the Voices limit is raised
constexpr int kLevels = 11;          // band-limited copies of every frame
constexpr int kStride = kTableLen + 1;
// ---------------------------------------------------------------- wavetables
inline void fftInPlace(std::vector<double>& re, std::vector<double>& im, bool inverse)
{
    const int n = (int) re.size();
    for (int i = 1, j = 0; i < n; ++i)
    {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { std::swap(re[(size_t) i], re[(size_t) j]); std::swap(im[(size_t) i], im[(size_t) j]); }
    }
    for (int len = 2; len <= n; len <<= 1)
    {
        const double ang = (inverse ? 2.0 : -2.0) * kPi / len, wr = std::cos(ang), wi = std::sin(ang);
        const int h = len >> 1;
        for (int i = 0; i < n; i += len)
        {
            double cr = 1, ci = 0;
            for (int k = 0; k < h; ++k)
            {
                const size_t a = (size_t) (i + k), b = a + (size_t) h;
                const double xr = re[b] * cr - im[b] * ci, xi = re[b] * ci + im[b] * cr;
                re[b] = re[a] - xr; im[b] = im[a] - xi; re[a] += xr; im[a] += xi;
                const double t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t;
            }
        }
    }
    if (inverse) for (int i = 0; i < n; ++i) { re[(size_t) i] /= n; im[(size_t) i] /= n; }
}

struct Table
{
    std::vector<float> d; // [(level * frames + frame) * kStride + i]
    const float* frame(int level, int f) const { return &d[((size_t) level * kTableFrames + (size_t) f) * kStride]; }
};

// Builds the 11 band-limited levels exactly like WT.build(sw, sk) in the JS engine.
inline std::unique_ptr<Table> buildTable(const int16_t* src, bool taper, double sw = 0, double sk = 0)
{
    auto t = std::make_unique<Table>();
    t->d.assign((size_t) kLevels * kTableFrames * kStride, 0.f);
    const int N = kTableLen, H = N / 2;
    std::vector<double> re((size_t) N), im((size_t) N), r2((size_t) N), i2((size_t) N), r((size_t) N), i3((size_t) N);
    for (int f = 0; f < kTableFrames; ++f)
    {
        for (int i = 0; i < N; ++i) { re[(size_t) i] = src[(size_t) f * N + (size_t) i] / 32767.0; im[(size_t) i] = 0; }
        fftInPlace(re, im, false);
        if (sw != 0 || sk != 0)
        {
            std::fill(r2.begin(), r2.end(), 0.0); std::fill(i2.begin(), i2.end(), 0.0);
            for (int k = 1; k < H; ++k)
            {
                const double s = sw < 0 ? k * (1 + sw * 0.9) : k - sw * 24;
                if (s < 1 || s >= H - 1) continue;
                const int a = (int) std::floor(s); const double fr = s - a;
                r2[(size_t) k] = re[(size_t) a] * (1 - fr) + re[(size_t) a + 1] * fr; i2[(size_t) k] = im[(size_t) a] * (1 - fr) + im[(size_t) a + 1] * fr;
            }
            if (sk > 0)
            {
                const int w = std::max(1, (int) std::lround(sk * 5));
                for (int k = 1; k < H; ++k)
                {
                    double sr = 0, si = 0; int c = 0;
                    for (int j = -w; j <= w; ++j) { const int q = k + j; if (q < 1 || q >= H) continue; sr += r2[(size_t) q]; si += i2[(size_t) q]; ++c; }
                    r2[(size_t) k] = r2[(size_t) k] * (1 - sk) + sk * sr / c; i2[(size_t) k] = i2[(size_t) k] * (1 - sk) + sk * si / c;
                }
            }
            for (int k = 1; k < H; ++k) { r2[(size_t) (N - k)] = r2[(size_t) k]; i2[(size_t) (N - k)] = -i2[(size_t) k]; }
            re = r2; im = i2;
        }
        for (int m = 0; m < kLevels; ++m)
        {
            const int maxH = std::max(1, H >> m), t0 = (int) std::floor(maxH * 0.7);
            std::fill(r.begin(), r.end(), 0.0); std::fill(i3.begin(), i3.end(), 0.0);
            for (int k = 1; k <= maxH && k < H; ++k)
            {
                const double g = (taper && m > 0 && k > t0) ? 0.5 + 0.5 * std::cos(kPi * (k - t0) / (maxH + 1 - t0)) : 1.0;
                r[(size_t) k] = re[(size_t) k] * g; i3[(size_t) k] = im[(size_t) k] * g;
                r[(size_t) (N - k)] = re[(size_t) (N - k)] * g; i3[(size_t) (N - k)] = im[(size_t) (N - k)] * g;
            }
            fftInPlace(r, i3, true);
            float* o = &t->d[((size_t) m * kTableFrames + (size_t) f) * kStride];
            for (int i = 0; i < N; ++i) o[i] = (float) r[(size_t) i];
            o[N] = o[0];
        }
    }
    return t;
}

// Holds the tables in use (per table, warp and smear) so the audio thread can use plain pointers. The owner calls trim() to drop
// old ones: a dropped table is only freed after the audio thread has started a later block (see the block counter).
class TableCache
{
public:
    void setSource(const void* data, size_t bytes)
    { src = static_cast<const int16_t*>(data); assert(bytes >= (size_t) kNumTables * kTableFrames * kTableLen * 2); (void) bytes; }
    // The Classic oscillator's own tables: 0 Spectral Waves 1, 1 Spectral Waves 2, 2 the saw (last frame of Sine to Saw). Built once, never trimmed. Message thread only.
    const Table* classic(int which)
    {
        static const char* nm[3] = {"Spectral Waves 1", "Spectral Waves 2", "Sine to Saw"};
        which = std::max(0, std::min(2, which)); std::lock_guard<std::mutex> lk(m);
        if (!cls[which] && src) { int ix = 0; for (int i = 0; i < kNumTables; ++i) if (std::string(kTableNames[i]) == nm[which]) ix = i;
            cls[which] = buildTable(src + (size_t) ix * kTableFrames * kTableLen, false); }
        return cls[which].get();
    }
    const Table* get(int index, double sw = 0, double sk = 0) // message thread only (may build)
    {
        index = std::max(0, std::min(kNumTables - 1, index));
        sw = std::round(sw * 20) / 20; sk = std::round(sk * 20) / 20;
        const int64_t key = (int64_t) index * 1000000 + (int64_t) std::lround(sw * 20 + 20) * 1000 + (int64_t) std::lround(sk * 20);
        std::lock_guard<std::mutex> lk(m);
        auto it = tabs.find(key);
        if (it != tabs.end()) { it->second.used = ++clock; return it->second.t.get(); }
        if (!src) return nullptr;
        const std::string cat = kTableCats[index];
        auto t = buildTable(src + (size_t) index * kTableFrames * kTableLen, cat == "FM" || cat == "Bell", sw, sk);
        const Table* p = t.get(); tabs[key] = Entry{std::move(t), ++clock}; return p;
    }
    // A table the user made in the Wave Lab (32 frames of 2048 samples). version changes with every edit, so an edited table is built again.
    const Table* getUser(int osc, int version, const int16_t* data, double sw = 0, double sk = 0) // message thread only (may build)
    {
        sw = std::round(sw * 20) / 20; sk = std::round(sk * 20) / 20;
        const int64_t key = (int64_t) (1000 + osc * 100000 + (version % 100000)) * 1000000 + (int64_t) std::lround(sw * 20 + 20) * 1000 + (int64_t) std::lround(sk * 20);
        std::lock_guard<std::mutex> lk(m);
        auto it = tabs.find(key);
        if (it != tabs.end()) { it->second.used = ++clock; return it->second.t.get(); }
        auto t = buildTable(data, true, sw, sk); const Table* p = t.get(); tabs[key] = Entry{std::move(t), ++clock}; return p;
    }
    const int16_t* source(int index) const { return src ? src + (size_t) std::max(0, std::min(kNumTables - 1, index)) * kTableFrames * kTableLen : nullptr; }
    // message thread: keep at most maxKeep tables, never dropping one of the tables in inUse; free retired tables once blockCounter moved on
    void trim(const Table* const* inUse, int nInUse, size_t maxKeep, uint64_t blockCounter)
    {
        std::lock_guard<std::mutex> lk(m);
        const auto now = std::chrono::steady_clock::now(); // also free after 3 s: with audio stopped the counter stands still, and the engine reloads its pointers before the next block
        for (size_t i = 0; i < grave.size();) { if (blockCounter >= grave[i].at + 2 || blockCounter < grave[i].at || now - grave[i].when > std::chrono::seconds(3)) grave.erase(grave.begin() + (long) i); else ++i; }
        while (tabs.size() > maxKeep)
        {
            auto old = tabs.end();
            for (auto it = tabs.begin(); it != tabs.end(); ++it) { bool busy = false; for (int k = 0; k < nInUse; ++k) if (inUse[k] == it->second.t.get()) busy = true; if (!busy && (old == tabs.end() || it->second.used < old->second.used)) old = it; }
            if (old == tabs.end()) break;
            grave.push_back(Dead{std::move(old->second.t), blockCounter, now}); tabs.erase(old);
        }
    }
    size_t size() const { return tabs.size(); }
private:
    const int16_t* src = nullptr;
    std::unique_ptr<Table> cls[3];
    std::mutex m;
    struct Entry { std::unique_ptr<Table> t; uint64_t used = 0; };
    std::map<int64_t, Entry> tabs; uint64_t clock = 0; struct Dead { std::unique_ptr<Table> t; uint64_t at; std::chrono::steady_clock::time_point when; }; std::vector<Dead> grave;
};


// warp modes (wph / wamp in the JS engine)
inline double wph(int id, double a, double p)
{
    switch (id)
    {
        case 1: { const double r = 1 + a * 7; return std::fmod(p * r, 1.0); }
        case 2: return std::pow(p, 1 + a * 3);
        case 3: return 1 - std::pow(1 - p, 1 + a * 3);
        case 4: return p < .5 ? .5 * std::pow(2 * p, 1 + a * 3) : 1 - .5 * std::pow(2 * (1 - p), 1 + a * 3);
        case 5: { const double w = .5 - a * .45; return p < w ? p * .5 / w : .5 + (p - w) * .5 / (1 - w); }
        case 6: return p * (1 - a) + (p < .5 ? 2 * p : 2 - 2 * p) * a;
        case 7: return p + a * .25 * std::sin(kTau * p) / kPi * 2;
        case 8: { const double st = std::max(2.0, std::round(66 - a * 64)); return p + (std::floor(p * st) / st - p) * std::min(1.0, a * 3); }
        case 17: { const double d = p - .5; return p * (1 - a) + (4 * d * d * d + .5) * a; }
        case 18: return p * (1 - a) + (.5 - .5 * std::cos(kPi * p)) * a;
        case 19: { const double r = 1 + a * 7; return std::fmod(p * r, 1.0); }
        default: return p;
    }
}
// Fold and Clip with first-order antiderivative anti-aliasing (ADAA): the output is the average of the shaper over the step
// from the previous input to this one, which removes most of the aliasing a hard fold makes. Same as wampAdaa in the mockup.
inline double foldTri(double x) { double m = std::fmod(x + 1, 4.0); if (m < 0) m += 4; return m < 2 ? m - 1 : 3 - m; }
inline double foldInt(double x) { double m = std::fmod(x + 1, 4.0); if (m < 0) m += 4; return m < 2 ? m * m * .5 - m : 3 * (m - 2) - (m * m - 4) * .5; }
inline bool wAdaa(int id) { return id == 9 || id == 10; }
inline double wampAdaa(int id, double a, double s, double& xp, unsigned char& has)
{
    const double x = id == 9 ? s * (1 + a * 6) : s * (1 + a * 8), k = id == 9 ? 1.0 : 1 - .3 * a;
    auto f = [id](double v) { return id == 9 ? foldTri(v) : clampd(v, -1, 1); }; auto F = [id](double v) { return id == 9 ? foldInt(v) : (std::abs(v) <= 1 ? v * v * .5 : std::abs(v) - .5); };
    if (!has) { has = 1; xp = x; return f(x) * k; }
    const double d = x - xp, y = std::abs(d) > 1e-5 ? (F(x) - F(xp)) / d : f((x + xp) * .5); xp = x; return y * k;
}
inline double wamp(int id, double a, double s, double p)
{
    switch (id)
    {
        case 9: { double y = s * (1 + a * 6); int n = 0; while ((y > 1 || y < -1) && n++ < 8) y = y > 1 ? 2 - y : -2 - y; return y; }
        case 10: { const double g = 1 + a * 8; return clampd(s * g, -1, 1) * (1 - .3 * a); }
        case 11: { const double q = std::pow(2.0, 1 + (1 - a) * 10); return std::round(s * q) / q; }
        case 12: return p < .5 ? s : s * (1 - 2 * a);
        case 13: return s * (1 - a) + (4 * s * s * s - 3 * s) * a;
        case 14: return std::sin(s * (1 + a * 5) * kPi / 2);
        case 15: return s * (1 - a) + (2 * std::abs(s) - 1) * a;
        case 16: return s * ((1 - a) + a * std::cos(kTau * p * (1 + std::round(a * 7))));
        default: return s;
    }
}
// which warps move the read phase and which change the level (13 to 16 level, 17 and 18 phase); same as wIsPh / wIsAmp in the mockup
inline bool wIsPh(int id) { return (id >= 1 && id <= 8) || id == 17 || id == 18 || id == 19; }
// Formant (19): Sync style read plus a smooth window per cycle, so formants move and pitch stays (wwin in the mockup)
inline double wwin(int id, double a, double p0) { return id == 19 ? (1 - a) + a * (.5 - .5 * std::cos(kTau * p0)) * 1.6 : 1.0; }
inline bool wIsAmp(int id) { return id >= 9 && id <= 16; }

// ---------------------------------------------------------------- envelope (Env.tick in JS)
} // namespace whisker
