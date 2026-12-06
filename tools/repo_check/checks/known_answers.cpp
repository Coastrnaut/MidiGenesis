// known-answers (MG-866, port of the former tests/r6/hardening/derive_known_answers.py, MG-658 R6-251): independent
// derivation of the known answers of the expressive (MG-268) and groove (MG-264) descriptor families for the fixtures
// under tests/fixtures/r6/hardening/.
//
// The expected values are computed here from the documented formulas (the registry formula strings quoted in the
// comments below), never from the product metric code (src/analysis), for the fixture subset used: one meter (4/4
// unless stated), straight time (swing 0.5), a stepwise tempo map in whole microseconds per quarter note (MIDI tempo).
// The C++ tests core.r6_metric_expressive_known_answers and core.r6_metric_groove_known_answers compare the product's
// values with the `expect` objects written by this subcommand (tolerance 1e-9).
//
//   mg_repo_check known-answers --check FIXTURE.json   recompute and compare; prints "known answers: OK family=F cases=N"
//   mg_repo_check known-answers --write FIXTURE.json   rewrite the expect objects (after an intended change)
//
// Python semantics kept: float sums use Python 3.12 sum() (Neumaier compensation), round() is round-half-even, //
// and % floor, and the DIFF lines and the written file use json.dumps. Qt-free, offline, no process start.
#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "helpers/py_json.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using std::string;
using std::vector;
using py::Value;

struct Usage : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Python 3.12 sum() over floats (Neumaier compensated summation, start 0).
double pySum(const vector<double>& xs) {
    double f = 0.0, c = 0.0;
    for (double x : xs) {
        const double t = f + x;
        if (std::fabs(f) >= std::fabs(x)) c += (f - t) + x;
        else c += (x - t) + f;
        f = t;
    }
    if (c != 0.0 && std::isfinite(c)) f += c;
    return f;
}

long long sumInt(const vector<long long>& xs) {
    long long s = 0;
    for (auto x : xs) s += x;
    return s;
}

long long floorDiv(long long a, long long b) {
    long long q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
    return q;
}
long long floorMod(long long a, long long b) { return a - floorDiv(a, b) * b; }

struct Note {
    long long start = 0, dur = 0, pitch = 0, vel = 0;
};
struct Track {
    string name, role;
    long long channel = 0;
    vector<Note> notes;
};

const std::set<string> kDrumRoles = {"drums", "percussion"};

class Song {
public:
    explicit Song(const Value& c) {
        ppq = c.get("ppq", Value::integer(480)).integer();
        // a tempo map stores MIDI tempo: whole microseconds per quarter note, round(60e6 / BPM); BPM = 60e6 / that
        vector<std::pair<long long, double>> raw;
        const Value tv = c.get("tempos", Value());
        if (tv.isNull() && !c.contains("tempos")) {
            raw.emplace_back(0, 120.0);
        } else {
            for (const auto& t : tv.items()) raw.emplace_back(t.at(0).integer(), t.at(1).real());
        }
        std::sort(raw.begin(), raw.end());
        if (raw.at(0).first != 0) raw.insert(raw.begin(), {0, 120.0});
        for (const auto& [t, b] : raw) tempos.emplace_back(t, 60e6 / std::nearbyint(60e6 / b));
        const Value mv = c.contains("meters") ? c["meters"] : Value::array({Value::array({Value::integer(0), Value::integer(4), Value::integer(4)})});
        if (mv.items().size() != 1 || mv.at(0).at(0).integer() != 0)
            throw std::runtime_error(c["name"].str() + ": the derivation supports one meter from bar 0");
        num = mv.at(0).at(1).integer();
        den = mv.at(0).at(2).integer();
        barTicks = floorDiv(ppq * 4 * num, den);
        for (const auto& t : c["tracks"].items()) {
            Track tr;
            tr.name = t["name"].str();
            tr.role = t["role"].str();
            tr.channel = t.get("channel", Value::integer(0)).integer();
            for (const auto& n : t["notes"].items())
                tr.notes.push_back({n.at(0).integer(), n.at(1).integer(), n.at(2).integer(), n.at(3).integer()});
            tracks.push_back(std::move(tr));
        }
    }

    // tempo map: BPM in effect at a tick, seconds of a tick (stepwise tempo)
    double bpmAt(double tick) const {
        double bpm = tempos[0].second;
        for (const auto& [t, b] : tempos)
            if (static_cast<double>(t) <= tick) bpm = b;
        return bpm;
    }
    double seconds(long long tick) const {
        double s = 0.0;
        long long prevT = 0;
        double prevB = tempos[0].second;
        for (std::size_t i = 1; i < tempos.size(); ++i) {
            const auto [t, b] = tempos[i];
            if (t >= tick) break;
            s += static_cast<double>(t - prevT) / static_cast<double>(ppq) * 60.0 / prevB;
            prevT = t;
            prevB = b;
        }
        return s + static_cast<double>(tick - prevT) / static_cast<double>(ppq) * 60.0 / prevB;
    }
    static bool pitched(const Track& t) { return !kDrumRoles.count(t.role); }
    static bool drum(const Track& t) { return kDrumRoles.count(t.role) || t.channel == 9; }
    // sixteenth grid (straight): global slot = floor(tick / unit + 0.5); position in bar = slot mod slots per bar
    long long slot(long long tick) const {
        return static_cast<long long>(std::floor(static_cast<double>(tick) / (static_cast<double>(ppq) / 4.0) + 0.5));
    }
    long long slotsPerBar() const { return floorDiv(num * 16, den); }
    // Lead-role tracks (the fixtures always have one); top note per onset, onset order.
    vector<Note> melodyLine() const {
        std::map<long long, Note> top;
        for (const auto& t : tracks) {
            if (t.role != "lead") continue;
            for (const auto& n : t.notes) {
                auto it = top.find(n.start);
                if (it == top.end()) top.emplace(n.start, n);
                else if (n.pitch > it->second.pitch) it->second = n;
            }
        }
        vector<Note> out;
        for (const auto& [k, n] : top) out.push_back(n);
        return out;
    }

    long long ppq = 480, num = 4, den = 4, barTicks = 1920;
    vector<std::pair<long long, double>> tempos;
    vector<Track> tracks;
};

Value known(double raw) {
    Value v = Value::object();
    v.set("raw", Value::real(raw));
    return v;
}
Value unknown(const string& reason) {
    Value v = Value::object();
    v.set("unknown", Value::string(reason));
    return v;
}

struct Pearson {
    double sxy, sxx, syy;
};
Pearson pearson(const vector<double>& xs, const vector<double>& ys) {
    const double mx = pySum(xs) / static_cast<double>(xs.size());
    const double my = pySum(ys) / static_cast<double>(ys.size());
    vector<double> a, b, c;
    for (std::size_t i = 0; i < xs.size() && i < ys.size(); ++i) a.push_back((xs[i] - mx) * (ys[i] - my));
    for (double x : xs) b.push_back((x - mx) * (x - mx));
    for (double y : ys) c.push_back((y - my) * (y - my));
    return {pySum(a), pySum(b), pySum(c)};
}
// pearson() over int lists: Python sums ints exactly before dividing.
Pearson pearsonInt(const vector<long long>& xs, const vector<long long>& ys) {
    const double mx = static_cast<double>(sumInt(xs)) / static_cast<double>(xs.size());
    const double my = static_cast<double>(sumInt(ys)) / static_cast<double>(ys.size());
    vector<double> a, b, c;
    for (std::size_t i = 0; i < xs.size() && i < ys.size(); ++i)
        a.push_back((static_cast<double>(xs[i]) - mx) * (static_cast<double>(ys[i]) - my));
    for (auto x : xs) b.push_back((static_cast<double>(x) - mx) * (static_cast<double>(x) - mx));
    for (auto y : ys) c.push_back((static_cast<double>(y) - my) * (static_cast<double>(y) - my));
    return {pySum(a), pySum(b), pySum(c)};
}

double meanInt(const vector<long long>& v) { return static_cast<double>(sumInt(v)) / static_cast<double>(v.size()); }

// Insertion-ordered int-keyed buckets (a Python dict of lists).
template <typename T>
struct Buckets {
    vector<long long> keys;
    std::map<long long, vector<T>> vals;
    void add(long long k, T v) {
        auto it = vals.find(k);
        if (it == vals.end()) {
            keys.push_back(k);
            vals[k].push_back(v);
        } else {
            it->second.push_back(v);
        }
    }
};

Value expressive(const Song& s) {
    Value out = Value::object();
    const string cnst = "constant velocity";
    // velocity_contour_correlation: Pearson(pitch, velocity) over the melody-line notes
    vector<Note> line;
    for (const auto& n : s.melodyLine())
        if (n.dur > 0) line.push_back(n);
    {
        std::set<long long> vs, ps;
        vector<long long> pitches, vels;
        for (const auto& n : line) {
            vs.insert(n.vel);
            ps.insert(n.pitch);
            pitches.push_back(n.pitch);
            vels.push_back(n.vel);
        }
        const string key = "expressive.velocity_contour_correlation";
        if (line.size() < 3) out.set(key, unknown("fewer than 3 melody notes"));
        else if (vs.size() == 1) out.set(key, unknown(cnst));
        else if (ps.size() == 1) out.set(key, unknown("constant pitch"));
        else {
            const auto p = pearsonInt(pitches, vels);
            out.set(key, known(p.sxy / std::sqrt(p.sxx * p.syy)));
        }
    }
    // dynamic_range: per bar of the onset, mean velocity of pitched notes; raw = max - min over bars
    {
        Buckets<long long> bars;
        std::set<long long> vels;
        for (const auto& t : s.tracks) {
            if (!Song::pitched(t)) continue;
            for (const auto& n : t.notes) {
                if (n.dur <= 0) continue;
                bars.add(floorDiv(std::max<long long>(0, n.start), s.barTicks), n.vel);
                vels.insert(n.vel);
            }
        }
        const string key = "expressive.dynamic_range";
        if (bars.keys.size() < 2) out.set(key, unknown("fewer than 2 bars with pitched notes"));
        else if (vels.size() == 1) out.set(key, unknown(cnst));
        else {
            vector<double> means;
            for (auto k : bars.keys) means.push_back(meanInt(bars.vals[k]));
            out.set(key, known(*std::max_element(means.begin(), means.end()) - *std::min_element(means.begin(), means.end())));
        }
    }
    // articulation_ratio: per pitched track, notes with a later distinct onset: min(1, duration / (next onset - start))
    {
        vector<double> ratios;
        for (const auto& t : s.tracks) {
            if (!Song::pitched(t)) continue;
            std::set<long long> onsets;
            for (const auto& n : t.notes)
                if (n.dur > 0) onsets.insert(n.start);
            for (const auto& n : t.notes) {
                if (n.dur <= 0) continue;
                const auto later = onsets.upper_bound(n.start);
                if (later != onsets.end()) {
                    const double r = static_cast<double>(n.dur) / static_cast<double>(*later - n.start);
                    ratios.push_back(r < 1.0 ? r : 1.0);
                }
            }
        }
        out.set("expressive.articulation_ratio", !ratios.empty() ? known(pySum(ratios) / static_cast<double>(ratios.size()))
                                                                 : unknown("no pitched note with a later onset"));
    }
    // tempo_deviation: tick-weighted mean |BPM - mean| / mean over [0, E)
    {
        vector<long long> ends;
        for (const auto& t : s.tracks)
            for (const auto& n : t.notes)
                if (n.dur > 0) ends.push_back(n.start + n.dur);
        if (ends.empty() || *std::max_element(ends.begin(), ends.end()) <= 0) {
            out.set("expressive.tempo_deviation", unknown("no note"));
        } else {
            const long long e = *std::max_element(ends.begin(), ends.end());
            std::set<long long> cutSet = {0, e};
            for (const auto& [t, b] : s.tempos)
                if (0 < t && t < e) cutSet.insert(t);
            const vector<long long> cuts(cutSet.begin(), cutSet.end());
            vector<std::pair<long long, double>> seg;
            for (std::size_t i = 0; i + 1 < cuts.size(); ++i) seg.emplace_back(cuts[i + 1] - cuts[i], s.bpmAt(static_cast<double>(cuts[i])));
            vector<double> w;
            for (const auto& [len, bpm] : seg) w.push_back(static_cast<double>(len) * bpm);
            const double mean = pySum(w) / static_cast<double>(e);
            vector<double> d;
            for (const auto& [len, bpm] : seg) d.push_back(static_cast<double>(len) * std::fabs(bpm - mean));
            out.set("expressive.tempo_deviation", known(pySum(d) / static_cast<double>(e) / mean));
        }
    }
    // phrase_end_lengthening: melody phrases split by rests of at least one beat; phrases with >= 3 notes:
    // last duration / mean duration of the other notes; raw = mean
    {
        vector<vector<Note>> phrases;
        long long maxEnd = 0;
        const long long beat = floorDiv(s.ppq * 4, s.den);
        for (const auto& n : line) {
            if (!phrases.empty() && n.start - maxEnd >= beat) phrases.emplace_back();
            if (phrases.empty()) phrases.emplace_back();
            maxEnd = phrases.back().empty() ? n.start + n.dur : std::max(maxEnd, n.start + n.dur);
            phrases.back().push_back(n);
        }
        vector<double> vals;
        for (const auto& ph : phrases) {
            if (ph.size() >= 3) {
                long long others = 0;
                for (std::size_t i = 0; i + 1 < ph.size(); ++i) others += ph[i].dur;
                const double o = static_cast<double>(others) / static_cast<double>(ph.size() - 1);
                vals.push_back(static_cast<double>(ph.back().dur) / o);
            }
        }
        out.set("expressive.phrase_end_lengthening", !vals.empty() ? known(pySum(vals) / static_cast<double>(vals.size()))
                                                                   : unknown("no melody phrase with at least 3 notes"));
    }
    // accent_consistency: positions (num, den, slot in bar) with >= 2 notes (all tracks); 1 - SS_within / SS_total
    {
        Buckets<long long> pos;
        for (const auto& t : s.tracks)
            for (const auto& n : t.notes)
                if (n.dur > 0) pos.add(floorMod(s.slot(n.start), s.slotsPerBar()), n.vel);
        vector<vector<long long>> groups;
        for (auto k : pos.keys)
            if (pos.vals[k].size() >= 2) groups.push_back(pos.vals[k]);
        vector<long long> allv;
        for (const auto& g : groups) allv.insert(allv.end(), g.begin(), g.end());
        const std::set<long long> distinct(allv.begin(), allv.end());
        const string key = "expressive.accent_consistency";
        if (allv.empty()) out.set(key, unknown("no bar position with 2 or more notes"));
        else if (distinct.size() == 1) out.set(key, unknown(cnst));
        else {
            vector<double> per;
            for (const auto& g : groups) {
                const double gm = meanInt(g);
                vector<double> sq;
                for (auto x : g) sq.push_back((static_cast<double>(x) - gm) * (static_cast<double>(x) - gm));
                per.push_back(pySum(sq));
            }
            const double within = pySum(per);
            const double m = meanInt(allv);
            vector<double> sq;
            for (auto x : allv) sq.push_back((static_cast<double>(x) - m) * (static_cast<double>(x) - m));
            const double total = pySum(sq);
            out.set(key, known(1.0 - within / total));
        }
    }
    return out;
}

Value groove(const Song& s) {
    Value out = Value::object();
    const long long tol = floorDiv(s.ppq, 8);  // a thirty-second note, inclusive
    vector<const Track*> parts;
    for (const auto& t : s.tracks)
        if (std::any_of(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.dur > 0; })) parts.push_back(&t);
    // kick_bass_alignment
    {
        std::set<long long> k, b;
        for (const auto* t : parts)
            if (Song::drum(*t))
                for (const auto& n : t->notes)
                    if (n.dur > 0 && (n.pitch == 35 || n.pitch == 36)) k.insert(n.start);
        for (const auto* t : parts)
            if (t->role == "bass")
                for (const auto& n : t->notes)
                    if (n.dur > 0) b.insert(n.start);
        const string key = "groove.kick_bass_alignment";
        if (k.empty()) out.set(key, unknown("no kick"));
        else if (b.empty()) out.set(key, unknown("no Bass-role track onset"));
        else {
            const auto near = [&](long long x, const std::set<long long>& other) {
                return std::any_of(other.begin(), other.end(), [&](long long y) { return std::llabs(x - y) <= tol; });
            };
            long long mk = 0, mb = 0;
            for (auto x : k) mk += near(x, b) ? 1 : 0;
            for (auto x : b) mb += near(x, k) ? 1 : 0;
            out.set(key, known(static_cast<double>(mk + mb) / static_cast<double>(k.size() + b.size())));
        }
    }
    const vector<string> rest = {"groove.complementary_coverage", "groove.accent_agreement", "groove.onset_collision_density",
                                 "groove.timing_deviation"};
    if (parts.size() < 2) {
        for (const auto& m : rest) out.set(m, unknown("fewer than two parts"));
        return out;
    }
    const long long spb = s.slotsPerBar();
    vector<std::set<long long>> slots;
    for (const auto* t : parts) {
        std::set<long long> st;
        for (const auto& n : t->notes)
            if (n.dur > 0) st.insert(s.slot(n.start));
        slots.push_back(st);
    }
    std::map<long long, long long> count;
    for (const auto& st : slots)
        for (auto x : st) ++count[x];
    std::size_t busiest = 0;
    for (const auto& st : slots) busiest = std::max(busiest, st.size());
    // complementary_coverage: (|union| - max |S_p|) / (U - max |S_p|), U = slots of bars 0..last onset bar
    long long lastBar = 0;
    bool firstBar = true;
    for (const auto& [x, c] : count) {
        const long long bar = floorDiv(x, spb);
        if (firstBar || bar > lastBar) lastBar = bar;
        firstBar = false;
    }
    const long long universe = (lastBar + 1) * spb;
    const long long denom = universe - static_cast<long long>(busiest);
    out.set("groove.complementary_coverage",
            denom > 0 ? known(static_cast<double>(static_cast<long long>(count.size()) - static_cast<long long>(busiest)) / static_cast<double>(denom))
                      : unknown("the busiest part occupies every grid slot"));
    // accent_agreement: per part, per position in bar: mean over grid onsets of the loudest velocity there;
    // mean Pearson over part pairs sharing >= 3 positions with variance on both sides
    vector<std::map<long long, double>> profiles;
    for (const auto* t : parts) {
        vector<long long> order;
        std::map<long long, long long> loud;
        for (const auto& n : t->notes) {
            if (n.dur <= 0) continue;
            const long long g = s.slot(n.start);
            auto it = loud.find(g);
            if (it == loud.end()) {
                order.push_back(g);
                loud[g] = std::max<long long>(0, n.vel);
            } else {
                it->second = std::max(it->second, n.vel);
            }
        }
        Buckets<long long> acc;
        for (auto g : order) acc.add(floorMod(g, spb), loud[g]);
        std::map<long long, double> prof;
        for (auto p : acc.keys) prof[p] = meanInt(acc.vals[p]);
        profiles.push_back(prof);
    }
    vector<double> rs;
    for (std::size_t i = 0; i < profiles.size(); ++i) {
        for (std::size_t j = i + 1; j < profiles.size(); ++j) {
            vector<long long> keys;
            for (const auto& [q, v] : profiles[i])
                if (profiles[j].count(q)) keys.push_back(q);
            if (keys.size() < 3) continue;
            vector<double> xs, ys;
            for (auto q : keys) {
                xs.push_back(profiles[i][q]);
                ys.push_back(profiles[j][q]);
            }
            const auto p = pearson(xs, ys);
            if (p.sxx <= 1e-12 || p.syy <= 1e-12) continue;
            rs.push_back(p.sxy / std::sqrt(p.sxx * p.syy));
        }
    }
    out.set("groove.accent_agreement", !rs.empty() ? known(pySum(rs) / static_cast<double>(rs.size())) : unknown("no pair of parts"));
    // onset_collision_density: slots with onsets of >= 2 parts / slots with any onset
    long long coll = 0;
    for (const auto& [x, c] : count) coll += c >= 2 ? 1 : 0;
    out.set("groove.onset_collision_density", known(static_cast<double>(coll) / static_cast<double>(count.size())));
    // timing_deviation: part pairs i < j, each distinct onset of i paired with the nearest onset of j within tol
    // (earlier on ties); mean |time(a) - time(b)| in milliseconds from the tempo map
    vector<vector<long long>> ons;
    for (const auto* t : parts) {
        std::set<long long> st;
        for (const auto& n : t->notes)
            if (n.dur > 0) st.insert(n.start);
        ons.emplace_back(st.begin(), st.end());
    }
    double total = 0.0;
    long long matches = 0;
    for (std::size_t i = 0; i < ons.size(); ++i) {
        for (std::size_t j = i + 1; j < ons.size(); ++j) {
            for (auto a : ons[i]) {
                bool found = false;
                long long best = 0;
                for (auto x : ons[j]) {
                    if (std::llabs(x - a) > tol) continue;
                    if (!found || std::llabs(x - a) < std::llabs(best - a) || (std::llabs(x - a) == std::llabs(best - a) && x < best)) {
                        best = x;
                        found = true;
                    }
                }
                if (!found) continue;
                total += std::fabs(s.seconds(a) - s.seconds(best)) * 1000.0;
                ++matches;
            }
        }
    }
    out.set("groove.timing_deviation",
            matches ? known(total / static_cast<double>(matches)) : unknown("no pair of near-coincident onsets"));
    return out;
}

// derive(doc): case name -> derived expect object (fixture case order).
vector<std::pair<string, Value>> derive(const Value& doc) {
    const string family = doc["family"].str();
    if (family != "expressive" && family != "groove") throw py::Error(py::ErrorKind::Key, "'" + family + "'");
    vector<std::pair<string, Value>> out;
    for (const auto& c : doc["cases"].items()) {
        const Song s(c);
        out.emplace_back(c["name"].str(), family == "expressive" ? expressive(s) : groove(s));
    }
    return out;
}

const Value& lookup(const vector<std::pair<string, Value>>& got, const string& name) {
    const Value* last = nullptr;  // a Python dict keeps the last case of a duplicated name
    for (const auto& [n, v] : got)
        if (n == name) last = &v;
    if (!last) throw py::Error(py::ErrorKind::Key, "'" + name + "'");
    return *last;
}

bool same(const Value& a, const Value& b) {
    std::set<string> ka(a.keys().begin(), a.keys().end()), kb(b.keys().begin(), b.keys().end());
    if (ka != kb) return false;
    for (const auto& k : a.keys()) {
        const Value& x = a[k];
        const Value& y = b[k];
        if (x.contains("raw") || y.contains("raw")) {
            if (!x.contains("raw") || !y.contains("raw") || std::fabs(x["raw"].real() - y["raw"].real()) > 1e-12) return false;
        } else if (!py::eq(x.get("unknown"), y.get("unknown"))) {
            return false;
        }
    }
    return true;
}

void usage() {
    std::cout << "usage:\n"
                 "  mg_repo_check known-answers --check FIXTURE.json   recompute and compare; prints \"known answers: OK\"\n"
                 "  mg_repo_check known-answers --write FIXTURE.json   rewrite the expect objects (after an intended change)\n";
}

int run(const Context& ctx) {
    if (ctx.args.size() != 2 || (ctx.args[0] != "--check" && ctx.args[0] != "--write")) {
        usage();
        return kExitError;
    }
    const fs::path path = pathFromUtf8(ctx.args[1]);
    try {
        const auto text = py::readText(path);
        if (!text) {
            std::cout << "known answers: cannot read " << ctx.args[1] << "\n";
            return kExitDefects;
        }
        string err;
        auto doc = py::loads(*text, &err);
        if (!doc) {
            std::cout << "known answers: " << ctx.args[1] << " is not JSON: " << err << "\n";
            return kExitDefects;
        }
        const auto got = derive(*doc);
        if (ctx.args[0] == "--write") {
            for (auto& c : (*doc)["cases"].items()) c.set("expect", lookup(got, c["name"].str()));
            py::writeText(path, py::dumps(*doc, 2) + "\n");
            std::cout << "known answers: wrote " << (*doc)["cases"].items().size() << " cases\n";
            return kExitOk;
        }
        vector<string> bad;
        for (const auto& c : (*doc)["cases"].items())
            if (!same(c["expect"], lookup(got, c["name"].str()))) bad.push_back(c["name"].str());
        for (const auto& name : bad) {
            const Value* first = nullptr;
            for (const auto& c : (*doc)["cases"].items())
                if (c["name"].str() == name) {
                    first = &c;
                    break;
                }
            std::cout << "DIFF " << name << ": fixture " << py::dumps((*first)["expect"]) << " derived "
                      << py::dumps(lookup(got, name)) << "\n";
        }
        if (!bad.empty()) return kExitDefects;
        std::cout << "known answers: OK family=" << (*doc)["family"].str() << " cases=" << (*doc)["cases"].items().size() << "\n";
        return kExitOk;
    } catch (const std::exception& e) {
        std::cout << "known answers: " << e.what() << "\n";
        return kExitDefects;
    }
}

// Self-test: --check on the two committed fixtures passes; a planted wrong expect value and a planted wrong unknown
// reason in scratch copies give DIFF lines and exit 1; --write on a copy restores the committed values.
void selfTest(Cases& c, const Context& ctx) {
    const fs::path dir = ctx.root / "tests" / "fixtures" / "r6" / "hardening";
    for (const char* fam : {"expressive", "groove"}) {
        const fs::path fx = dir / (string(fam) + "_known_answers.json");
        Context k{ctx.root, std::nullopt, {"--check", utf8(fx)}};
        const auto o = runCaptured(run, k);
        c.expect(string(fam) + "/committed", o.exit == 0 && o.contains(string("known answers: OK family=") + fam),
                 "--check on the committed fixture did not pass");
        const auto text = py::readText(fx);
        if (!text) continue;
        auto doc = py::loads(*text);
        if (!doc) continue;
        // planted: the first raw value moved by 1e-6, the first unknown reason renamed
        bool movedRaw = false, renamed = false;
        for (auto& cs : (*doc)["cases"].items()) {
            for (auto& v : cs["expect"].values()) {
                if (!movedRaw && v.contains("raw")) {
                    v.set("raw", Value::real(v["raw"].real() + 1e-6));
                    movedRaw = true;
                } else if (!renamed && v.contains("unknown")) {
                    v.set("unknown", Value::string("planted reason"));
                    renamed = true;
                }
            }
        }
        TempTree t(string("known_answers_") + fam);
        t.write("planted.json", py::dumps(*doc, 2) + "\n");
        Context p{ctx.root, std::nullopt, {"--check", utf8(t.root() / "planted.json")}};
        const auto bad = runCaptured(run, p);
        int diffs = 0;
        for (const auto& l : bad.lines) diffs += l.rfind("DIFF ", 0) == 0 ? 1 : 0;
        c.expect(string(fam) + "/planted-wrong-expect", bad.exit == 1 && diffs >= 1, "a wrong expect value was not reported");
        Context w{ctx.root, std::nullopt, {"--write", utf8(t.root() / "planted.json")}};
        const auto wrote = runCaptured(run, w);
        const auto again = runCaptured(run, p);
        c.expect(string(fam) + "/write-restores", wrote.exit == 0 && again.exit == 0, "--write did not restore the derived values");
    }
}

}  // namespace

MG_REPO_CHECK(known_answers, "known-answers",
              "MG-658: independent known answers of the expressive and groove metric fixtures (--check|--write FIXTURE)", run,
              selfTest);

}  // namespace mg::repo_check
