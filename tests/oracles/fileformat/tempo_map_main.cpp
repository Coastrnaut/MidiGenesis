// mg_oracle_tempo_map: independent tempo/meter oracle (MG-861, R6-286; C++ port of the MG-513 oracle).
// Recomputes every expected value of the tempo reference fixture with exact fractions (segment sums over the stepwise
// tempo map, floor inversion, bar-segment walking over the meter map) without any MidiGenesis code.
//   mg_oracle_tempo_map FIXTURE [--self-test]
// Exit 0 and "tempo_map_oracle: OK cases=N probes=M inverse=K" when every value matches; 1 with one ERROR line per
// mismatch; 2 usage. Independence rule: standard library only (governance.oracle_independence).
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include "../metric_family/json.h"

using namespace oracle;
using I = std::int64_t;

namespace {

I floorDiv(I a, I b) {
    I q = a / b, r = a % b;
    if (r != 0 && ((r < 0) != (b < 0))) --q;
    return q;
}

struct Frac {
    I n = 0, d = 1;
    static Frac make(I n, I d) {
        if (d < 0) { n = -n; d = -d; }
        I g = std::gcd(n < 0 ? -n : n, d);
        if (g > 1) { n /= g; d /= g; }
        return {n, d};
    }
    std::string str() const { return d == 1 ? std::to_string(n) : std::to_string(n) + "/" + std::to_string(d); }
};
Frac operator+(Frac a, Frac b) { return Frac::make(a.n * b.d + b.n * a.d, a.d * b.d); }
Frac operator-(Frac a, Frac b) { return Frac::make(a.n * b.d - b.n * a.d, a.d * b.d); }
bool operator<=(Frac a, Frac b) { return a.n * b.d <= b.n * a.d; }
bool operator>(Frac a, Frac b) { return a.n * b.d > b.n * a.d; }

struct Case {
    std::string name;
    I ppq = 0;
    std::vector<std::pair<I, I>> tempos;          // tick, micros (sorted)
    std::vector<std::tuple<I, I, I>> meters;      // bar, num, den (sorted)
    struct Probe { I tick, usNum, usDen; std::string pos; };
    std::vector<Probe> probes;
    std::vector<std::pair<I, I>> inverse;          // us, tick
};

Frac micros(const Case& c, I tick) {
    Frac total;
    for (std::size_t i = 0; i < c.tempos.size(); ++i) {
        auto [start, m] = c.tempos[i];
        if (start >= tick) break;
        I end = i + 1 < c.tempos.size() ? c.tempos[i + 1].first : tick;
        total = total + Frac::make((std::min(end, tick) - start) * m, c.ppq);
    }
    return total;
}

I tickOf(const Case& c, Frac us) {
    if (us <= Frac{0, 1}) return 0;
    Frac acc;
    for (std::size_t i = 0; i < c.tempos.size(); ++i) {
        auto [start, m] = c.tempos[i];
        bool last = i + 1 >= c.tempos.size();
        Frac segUs = last ? Frac{} : Frac::make((c.tempos[i + 1].first - start) * m, c.ppq);
        if (last || acc + segUs > us) {
            Frac rem = us - acc;  // floor(rem * ppq / m)
            return start + floorDiv(rem.n * c.ppq, rem.d * m);
        }
        acc = acc + segUs;
    }
    throw std::runtime_error("unreachable");
}

std::string position(const Case& c, I tick) {
    I startTick = 0;
    for (std::size_t i = 0; i < c.meters.size(); ++i) {
        auto [bar, num, den] = c.meters[i];
        I beat = floorDiv(c.ppq * 4, den);
        I barLen = beat * num;
        bool last = i + 1 >= c.meters.size();
        I seg = last ? 0 : (std::get<0>(c.meters[i + 1]) - bar) * barLen;
        if (last || tick < startTick + seg) {
            I off = tick - startTick;
            I b = floorDiv(off, barLen), rest = off - b * barLen;
            return std::to_string(bar + b + 1) + "." + std::to_string(floorDiv(rest, beat) + 1) + "." +
                   std::to_string(rest - floorDiv(rest, beat) * beat);
        }
        startTick += seg;
    }
    throw std::runtime_error("unreachable");
}

std::vector<Case> loadCases(const JValue& data) {
    std::vector<Case> cases;
    for (const JValue& jc : data["cases"].arr) {
        Case c;
        c.name = jc["name"].s();
        c.ppq = jc["ppq"].i();
        for (const JValue& t : jc["tempos"].arr) c.tempos.emplace_back(t["tick"].i(), t["micros"].i());
        std::sort(c.tempos.begin(), c.tempos.end());
        for (const JValue& m : jc["meters"].arr) c.meters.emplace_back(m["bar"].i(), m["num"].i(), m["den"].i());
        std::sort(c.meters.begin(), c.meters.end());
        for (const JValue& p : jc["probes"].arr) c.probes.push_back({p["tick"].i(), p["us_num"].i(), p["us_den"].i(), p["pos"].s()});
        for (const JValue& q : jc["inverse"].arr) c.inverse.emplace_back(q["us"].i(), q["tick"].i());
        cases.push_back(std::move(c));
    }
    return cases;
}

std::vector<std::string> check(const JValue& data, const std::vector<Case>& cases, int& probes, int& inverse) {
    std::vector<std::string> errs;
    probes = inverse = 0;
    bool schemaOk = data.has("schema") && data["schema"].kind == JValue::Kind::String &&
                    data["schema"].str == "midigenesis.tempo_fixture" && data.has("version") &&
                    data["version"].kind == JValue::Kind::Number && data["version"].num == 1;
    if (!schemaOk) errs.push_back("fixture: unexpected schema/version");
    for (const Case& c : cases) {
        for (const auto& p : c.probes) {
            ++probes;
            Frac us = micros(c, p.tick);
            if (us.n != p.usNum || us.d != p.usDen)
                errs.push_back(c.name + " tick " + std::to_string(p.tick) + ": us " + us.str() + " != " +
                               std::to_string(p.usNum) + "/" + std::to_string(p.usDen));
            std::string pos = position(c, p.tick);
            if (pos != p.pos) errs.push_back(c.name + " tick " + std::to_string(p.tick) + ": pos " + pos + " != " + p.pos);
            I rt = tickOf(c, us);
            if (rt != p.tick)
                errs.push_back(c.name + " tick " + std::to_string(p.tick) + ": exact round trip gives " + std::to_string(rt));
        }
        for (const auto& [us, tick] : c.inverse) {
            ++inverse;
            I t = tickOf(c, Frac{us, 1});
            if (t != tick)
                errs.push_back(c.name + " us " + std::to_string(us) + ": tick " + std::to_string(t) + " != " + std::to_string(tick));
        }
    }
    return errs;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.empty() || args.size() > 2 || (args.size() == 2 && args[1] != "--self-test")) {
        std::cout << "usage: mg_oracle_tempo_map FIXTURE [--self-test]\n";
        return 2;
    }
    try {
        JValue data = readJsonFile(args[0]);
        std::vector<Case> cases = loadCases(data);
        int probes = 0, inverse = 0;
        std::vector<std::string> errs = check(data, cases, probes, inverse);
        if (args.size() == 2) {
            std::vector<Case> bad = cases;
            if (bad.empty() || bad.front().probes.empty() || bad.back().inverse.empty())
                throw std::runtime_error("list index out of range");
            bad.front().probes.back().usNum += 1;
            bad.back().inverse.front().second += 1;
            int bp = 0, bi = 0;
            auto badErrs = check(data, bad, bp, bi);
            if (badErrs.size() != 2)
                errs.push_back("self-test: expected 2 mismatches from the mutated fixture, got " + std::to_string(badErrs.size()));
        }
        for (const auto& e : errs) std::cout << "ERROR " << e << "\n";
        if (!errs.empty()) return 1;
        std::cout << "tempo_map_oracle: OK cases=" << cases.size() << " probes=" << probes << " inverse=" << inverse << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::cout << "tempo_map_oracle FAILED: " << e.what() << "\n";
        return 1;
    }
}
