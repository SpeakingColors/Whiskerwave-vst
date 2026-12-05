// Seed sounds and the section randomizer: the same rules (SeedRules.h, exported from the mockup) and the same random numbers
// (mulberry32) as ui_seed.js, so a seed builds the same sound in the plugin and the mockup. tests: WW_SEEDTEST vs the mockup.
#pragma once
#include <juce_core/juce_core.h>
#include <algorithm>
#include <map>
#include "ParamTable.h"
#include "FxTable.h"
#include "SeedRules.h"

namespace seedgen {
using namespace whisker;
struct Rng { uint32_t a; explicit Rng(uint32_t s) : a(s) {} double operator()() { a += 0x6D2B79F5u; uint32_t t = a; t = (t ^ (t >> 15)) * (t | 1u); t ^= t + (t ^ (t >> 7)) * (t | 61u); return (double) (t ^ (t >> 14)) / 4294967296.0; } };
inline int pickI(double v, int n) { return std::min(n - 1, (int) std::floor(v * n)); }
inline int paramIndex(const juce::String& k) { for (int i = 0; i < kNumParams; ++i) if (k == kParams[i].key) return i; return -1; }
inline int fxIndex(const juce::String& t) { for (int i = 0; i < kNumFxTypes; ++i) if (t == kFx[i].type) return i; return -1; }
struct Node { juce::String type; std::vector<std::pair<std::string, double>> p; };
struct Slot { juce::String s, d; double a; };
struct Gen
{
    std::map<std::string, double> p; std::map<std::string, int> sec; std::map<std::string, juce::String> tabs, smpb; std::map<std::string, std::vector<Node>> chains; std::vector<Slot> slots; juce::String cat;
};
inline const juce::var& rules() { static const juce::var v = juce::JSON::parse(juce::String(kSeedRules)); return v; }

inline Gen build(uint32_t seed, const juce::String& forceCat = {})
{
    Rng r(seed); Gen g; const auto& R = rules(); const auto* cats = R["cats"].getArray(); if (cats == nullptr || cats->isEmpty()) return g;
    double tot = 0; for (auto& c : *cats) tot += (double) c["w"]; double x = r() * tot; int ci = 0; for (; ci < cats->size() - 1; ++ci) { x -= (double) (*cats)[ci]["w"]; if (x < 0) break; }
    if (forceCat.isNotEmpty()) for (int j = 0; j < cats->size(); ++j) if ((*cats)[j]["name"].toString() == forceCat) ci = j;
    g.cat = (*cats)[ci]["name"].toString();
    auto set = [&](int s, const juce::String& k, double v) { g.p[k.toStdString()] = v; g.sec[k.toStdString()] = s; };
    std::function<void(const juce::var&)> run = [&](const juce::var& ops)
    {
        if (auto* a = ops.getArray()) for (auto& op : *a)
        {
            const int s = (int) op[0]; const juce::String t = op[1].toString();
            if (t == "set") set(s, op[2].toString(), (double) op[3]);
            else if (t == "u") { const double v = r(); set(s, op[2].toString(), (double) op[3] + ((double) op[4] - (double) op[3]) * v); }
            else if (t == "e") { const double v = r(); set(s, op[2].toString(), (double) op[3] * std::pow((double) op[4] / (double) op[3], v)); }
            else if (t == "i") { const double v = r(); const int lo = (int) op[3], hi = (int) op[4]; set(s, op[2].toString(), std::min(hi, lo + (int) std::floor(v * (hi - lo + 1)))); }
            else if (t == "c") { const double v = r(); const auto* L = op[3].getArray(); set(s, op[2].toString(), (double) (*L)[pickI(v, L->size())]); }
            else if (t == "p") { const double v = r(); if (v < (double) op[2]) run(op[3]); }
            else if (t == "tab") { const double v = r(); const auto* L = op[3].getArray(); g.tabs[op[2].toString().toStdString()] = (*L)[pickI(v, L->size())].toString(); }
            else if (t == "smp") { const double v = r(); const auto* L = op[3].getArray(); g.smpb[op[2].toString().toStdString()] = (*L)[pickI(v, L->size())].toString(); }
            else if (t == "fx")
            {
                const int lo = (int) op[2], hi = (int) op[3]; const auto* L = op[4].getArray(); const std::string bus = op[5].toString().toStdString(); const int n = lo + pickI(r(), hi - lo + 1);
                auto& ch = g.chains[bus]; std::vector<int> used;
                for (int i = 0; i < n && i < L->size(); ++i)
                {
                    int j = pickI(r(), L->size()); while (std::find(used.begin(), used.end(), j) != used.end()) j = (j + 1) % L->size(); used.push_back(j);
                    const auto& d = (*L)[j]; Node nd; nd.type = d[0].toString(); std::vector<std::string> keys;
                    if (auto* o = d[1].getDynamicObject()) for (auto& kv : o->getProperties()) keys.push_back(kv.name.toString().toStdString());
                    std::sort(keys.begin(), keys.end()); const int fi = fxIndex(nd.type);
                    for (auto& k : keys)
                    {
                        const auto& v = d[1][juce::Identifier(k)]; double val;
                        if (auto* rg = v.getArray()) val = (double) (*rg)[0] + ((double) (*rg)[1] - (double) (*rg)[0]) * r(); else val = (double) v;
                        if (fi >= 0) for (int q = 0; q < kFx[fi].np; ++q) if (k == kFx[fi].ps[q].key && kFx[fi].ps[q].kind == PK::List) val = std::floor(val + .5);
                        nd.p.push_back({ k, val });
                    }
                    ch.push_back(nd);
                }
            }
            else if (t == "mod")
            {
                const int lo = (int) op[2], hi = (int) op[3]; const int n = lo + pickI(r(), hi - lo + 1); const auto* S = op[4].getArray(); const auto* D = op[5].getArray();
                for (int i = 0; i < n; ++i)
                {
                    const juce::String sr = (*S)[pickI(r(), S->size())].toString(), ds = (*D)[pickI(r(), D->size())].toString(); const double a = (double) op[6] + ((double) op[7] - (double) op[6]) * r(), sg = r() < .5 ? -1 : 1;
                    bool has = false; for (auto& q : g.slots) if (q.s == sr && q.d == ds) has = true; if (!has) g.slots.push_back({ sr, ds, sg * a });
                }
            }
        }
    };
    run(R["common"]); run((*cats)[ci]["ops"]);
    for (auto& kv : g.p) { const int i = paramIndex(kv.first); if (i >= 0 && (kParams[i].kind == PK::Int || kParams[i].kind == PK::List)) kv.second = std::floor(kv.second + .5); }
    return g;
}
inline juce::var nodeVar(const Node& n) { auto* o = new juce::DynamicObject(); o->setProperty("type", n.type); o->setProperty("on", 1); auto* p = new juce::DynamicObject(); for (auto& kv : n.p) p->setProperty(juce::Identifier(kv.first), kv.second); o->setProperty("p", juce::var(p)); return juce::var(o); }
inline juce::var slotsVar(const Gen& g) { juce::Array<juce::var> a; for (auto& s : g.slots) { auto* o = new juce::DynamicObject(); o->setProperty("s", s.s); o->setProperty("d", s.d); o->setProperty("a", s.a); o->setProperty("u", 0); a.add(juce::var(o)); } return a; }
// the target on a patch (capturePatch form): the chosen sections, Amount blends smooth values, switches change from 50 percent. Same as seedMerge in the mockup
inline juce::var merge(const juce::var& cur, const Gen& g, int mask, double amt)
{
    juce::var st = juce::JSON::parse(juce::JSON::toString(cur)); auto* so = st.getDynamicObject(); if (so == nullptr) { so = new juce::DynamicObject(); st = juce::var(so); }
    if (!st["p"].isObject()) so->setProperty("p", juce::var(new juce::DynamicObject())); auto* po = st["p"].getDynamicObject();
    for (auto& kv : g.p)
    {
        const int s = g.sec.at(kv.first); const int i = paramIndex(kv.first); if (!(mask & (1 << s)) || i < 0) continue; const auto& sp = kParams[i];
        const double c = po->hasProperty(juce::Identifier(kv.first)) ? (double) po->getProperty(juce::Identifier(kv.first)) : (double) sp.def, t = kv.second;
        po->setProperty(juce::Identifier(kv.first), (sp.kind == PK::Int || sp.kind == PK::List) ? (amt >= .5 ? t : c) : c + (t - c) * amt);
    }
    if ((mask & 1) && amt >= .5)
    {
        auto* tb = st["tabs"].getDynamicObject(); if (tb == nullptr) { tb = new juce::DynamicObject(); so->setProperty("tabs", juce::var(tb)); }
        for (auto& kv : g.tabs) tb->setProperty(juce::Identifier(kv.first), kv.second);
        auto* sb = new juce::DynamicObject(); for (auto& kv : g.smpb) sb->setProperty(juce::Identifier(kv.first), kv.second); so->setProperty("smpb", juce::var(sb));
    }
    if (mask & (1 << 8)) so->setProperty("slots", slotsVar(g));
    if (mask & (1 << 9))
    {
        auto* ch = st["chains"].getDynamicObject(); if (ch == nullptr) { ch = new juce::DynamicObject(); so->setProperty("chains", juce::var(ch)); }
        for (auto& kv : g.chains) { juce::Array<juce::var> l; for (auto& n : kv.second) l.add(nodeVar(n)); ch->setProperty(juce::Identifier(kv.first), l); }
    }
    return st;
}
// one line per value, for comparing with the mockup (seedDump in tests)
inline juce::String dump(const Gen& g)
{
    juce::String o; o << "cat " << g.cat << "\n";
    for (auto& kv : g.p) o << "p " << kv.first << " " << juce::String(kv.second, 6) << " s" << g.sec.at(kv.first) << "\n";
    for (auto& kv : g.tabs) o << "tab " << kv.first << " " << kv.second << "\n"; for (auto& kv : g.smpb) o << "smp " << kv.first << " " << kv.second << "\n";
    for (auto& kv : g.chains) for (auto& n : kv.second) { o << "fx " << kv.first << " " << n.type; for (auto& q : n.p) o << " " << q.first << "=" << juce::String(q.second, 6); o << "\n"; }
    for (auto& s : g.slots) o << "mod " << s.s << " " << s.d << " " << juce::String(s.a, 6) << "\n";
    return o;
}
} // namespace seedgen
