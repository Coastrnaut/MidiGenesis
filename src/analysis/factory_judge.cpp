// MG-3657: the song factory judge, fingerprints and likeness (include/midigenesis/analysis/factory_judge.h). A port of
// the funk and industrial factory judges (numbers only; thresholds in specs/3657-mg-3657-factory-post/research.md R3).
// Positions are in the song's ticks; the old judge's tick constants (PPQ 480) are scaled to the song's PPQ.
#include "midigenesis/analysis/factory_judge.h"

#include "midigenesis/analysis/lane_ranges.h"
#include "midigenesis/analysis/song_silence.h"
#include "midigenesis/core/project.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <tuple>

namespace mg::analysis::factory {

namespace {

bool in(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

// Python's round(): halves to even (the default floating-point rounding mode).
long long pyRound(double x) { return static_cast<long long>(std::nearbyint(x)); }
long long floorDiv(long long a, long long b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

int pct(std::vector<int> v, double q) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    const auto i = std::min(v.size() - 1, static_cast<std::size_t>(q * static_cast<double>(v.size())));
    return v[i];
}
double pctD(std::vector<double> v, double q) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    const auto i = std::min(v.size() - 1, static_cast<std::size_t>(q * static_cast<double>(v.size())));
    return v[i];
}

std::string fmt(const char* f, double a = 0, double b = 0, double c = 0, double d = 0) {
    char buf[256];
    std::snprintf(buf, sizeof buf, f, a, b, c, d);
    return buf;
}

std::string clockText(double sec) {
    char buf[32];
    const int s = static_cast<int>(sec);
    std::snprintf(buf, sizeof buf, "%d:%02d", s / 60, s % 60);
    return buf;
}

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// A section name of a chorus: chorus, refrain or hymn, but not a pre-chorus (pre chorus, pre-chorus, prechorus).
bool isChorus(const std::string& name) {
    const std::string n = lower(name);
    if (n.find("chorus") == std::string::npos && n.find("refrain") == std::string::npos && n.find("hymn") == std::string::npos)
        return false;
    for (std::size_t at = n.find("pre"); at != std::string::npos; at = n.find("pre", at + 1)) {
        std::size_t k = at + 3;
        if (k < n.size() && n[k] != 'c') ++k;  // one character between, as pre.?chorus
        if (n.compare(k, 6, "chorus") == 0 || n.compare(at + 3, 6, "chorus") == 0) return false;
    }
    return true;
}

struct Cell {
    long long step;
    int pitch;
    double len;
    int vel;
};
struct Bar {
    long long a = 0, b = 0;
    std::map<std::string, std::vector<Cell>> lanes;
};

// The old judge's Look: bars, sections and the per-bar grid of every lane.
struct Look {
    const SongView& s;
    long long six, last = 0;
    std::vector<long long> bars;
    std::vector<Bar> grid;
    explicit Look(const SongView& song) : s(song), six(song.ppq / 4) {
        for (const auto& [c, ns] : s.lanes)
            for (const auto& n : ns) last = std::max(last, n.start + n.dur);
        long long t = 0;
        std::size_t k = 0;
        while (t < last - six / 2) {
            while (k + 1 < s.metres.size() && s.metres[k + 1].tick <= t) ++k;
            bars.push_back(t);
            t += static_cast<long long>(s.metres[k].num) * 4 * s.ppq / s.metres[k].den;
        }
        bars.push_back(t);
        for (std::size_t i = 0; i + 1 < bars.size(); ++i) grid.push_back(Bar{bars[i], bars[i + 1], {}});
        for (const auto& [c, ns] : s.lanes) {
            std::size_t i = 0;
            for (const auto& n : ns) {
                if (grid.empty()) break;
                while (i + 1 < grid.size() && n.start + tick(12) >= grid[i].b) ++i;
                grid[i].lanes[c].push_back({pyRound(static_cast<double>(n.start - grid[i].a) / static_cast<double>(six)), n.pitch,
                                            static_cast<double>(n.dur) / static_cast<double>(six), n.vel});
            }
        }
    }
    long long tick(long long at480) const { return at480 * s.ppq / 480; }
    const std::vector<JNote>& by(const std::string& c) const {
        static const std::vector<JNote> none;
        auto it = s.lanes.find(c);
        return it == s.lanes.end() ? none : it->second;
    }
    std::string at(long long t) const { return clockText(s.seconds(t)); }
    std::vector<std::vector<std::size_t>> chorusBars() const {
        std::vector<std::vector<std::size_t>> out;
        for (const auto& sec : s.sections) {
            if (!isChorus(sec.name)) continue;
            std::vector<std::size_t> v;
            for (std::size_t i = 0; i < grid.size(); ++i)
                if (sec.start <= grid[i].a && grid[i].a < sec.end) v.push_back(i);
            out.push_back(v);
        }
        return out;
    }
    // MG-4577: the bar of the song, from 1, that a note at `t` was sorted into; 0 without bars.
    int barOf(long long t) const {
        std::size_t i = 0;
        while (i + 1 < grid.size() && t + tick(12) >= grid[i].b) ++i;
        return grid.empty() ? 0 : static_cast<int>(i) + 1;
    }
    std::vector<std::string> inTrackOrder(const std::set<std::string>& lanes) const {
        std::vector<std::string> out;
        for (const auto& c : s.laneCodes)
            if (lanes.count(c)) out.push_back(c);
        return out;
    }
    FindingSpot spot(int first, int lastBar, const std::vector<std::string>& lanes) const {
        FindingSpot x;
        x.lanes = lanes;
        x.songBar = first;
        x.lastSongBar = lastBar;
        const long long a = grid[static_cast<std::size_t>(first) - 1].a;
        for (const auto& sec : s.sections) {
            if (a < sec.start || a >= sec.end) continue;
            x.section = sec.name;
            for (int i = 0; i < first; ++i) x.sectionBar += grid[static_cast<std::size_t>(i)].a >= sec.start;
            break;
        }
        return x;
    }
    // The copied bars and the longest run of them: bars that each equal the bar `distance` earlier, at most `distance` long, so that
    // the run and its model do not overlap. Of equally long runs the first in the song.
    struct Copies {
        int count = 0;
        std::size_t from = 0, length = 0, distance = 0;  // `from` counts from 0
        double share = 0;
    };
    Copies copies() const {
        std::map<std::vector<std::tuple<std::string, long long, int>>, int> seen;
        std::vector<int> same;  // equal bars have the same number; 0: an empty bar, equal to nothing
        Copies out;
        for (const auto& g : grid) {
            std::vector<std::tuple<std::string, long long, int>> key;
            for (const auto& [l, ns] : g.lanes)
                for (const auto& x : ns) key.emplace_back(l, x.step, x.pitch);
            std::sort(key.begin(), key.end());
            const auto [it, first] = seen.emplace(key, static_cast<int>(seen.size()) + 1);
            if (!key.empty() && !first) ++out.count;
            same.push_back(key.empty() ? 0 : it->second);
        }
        for (std::size_t d = 1; d < same.size(); ++d) {
            std::size_t length = 0;
            for (std::size_t i = d; i < same.size(); ++i) {
                const bool copy = same[i] && same[i] == same[i - d];
                length = !copy ? 0 : length < d ? length + 1 : 1;
                const std::size_t from = i + 1 - length;
                if (length > out.length || (length && length == out.length && from < out.from)) {
                    out.from = from;
                    out.length = length;
                    out.distance = d;
                }
            }
        }
        out.share = static_cast<double>(out.count) / static_cast<double>(std::max<std::size_t>(1, grid.size()));
        return out;
    }
    struct Run {
        int bars = 0;
        std::size_t last = 0;  // the last bar, from 0
    };
    Run run(const std::vector<std::size_t>& block, const std::vector<std::string>& lanes) const {
        Run best;
        int k = 0;
        std::optional<std::vector<std::vector<long long>>> old;
        for (auto i : block) {
            std::vector<std::vector<long long>> now;
            bool any = false;
            for (const auto& c : lanes) {
                std::set<long long> steps;
                auto it = grid[i].lanes.find(c);
                if (it != grid[i].lanes.end())
                    for (const auto& x : it->second) steps.insert(x.step);
                any = any || !steps.empty();
                now.emplace_back(steps.begin(), steps.end());
            }
            k = (old && now == *old && any) ? k + 1 : 1;
            old = now;
            if (k > best.bars) best = {k, i};
        }
        return best;
    }
    Run longestEqualChorus(const std::vector<std::string>& lanes) const {
        Run best;
        std::vector<std::size_t> joined;
        for (const auto& block : chorusBars()) {
            if (!joined.empty() && !block.empty() && block.front() == joined.back() + 1)
                joined.insert(joined.end(), block.begin(), block.end());
            else
                joined = block;
            if (const Run r = run(joined, lanes); r.bars > best.bars) best = r;
        }
        return best;
    }
    struct Clash {
        long long t;
        std::string a, b;
    };
    std::vector<Clash> clashes(const std::vector<std::string>& lanes) const {
        struct W {
            long long start, dur;
            int pitch, vel;
            std::string lane;
        };
        std::vector<W> who;
        for (const auto& c : lanes)
            for (const auto& n : by(c)) who.push_back({n.start, n.dur, n.pitch, n.vel, c});
        std::sort(who.begin(), who.end(), [](const W& x, const W& y) {
            return std::tie(x.start, x.dur, x.pitch, x.vel, x.lane) < std::tie(y.start, y.dur, y.pitch, y.vel, y.lane);
        });
        std::vector<W> live;
        std::vector<Clash> out;
        const double held = 7.6 * static_cast<double>(six);
        for (const auto& n : who) {
            std::erase_if(live, [&](const W& m) { return m.start + m.dur <= n.start; });
            for (const auto& m : live) {
                const int iv = ((m.pitch - n.pitch) % 12 + 12) % 12;
                if ((iv == 1 || iv == 11) && static_cast<double>(std::min(m.start + m.dur, n.start + n.dur) - n.start) >= held && m.lane != n.lane)
                    out.push_back({n.start, m.lane, n.lane});
            }
            live.push_back(n);
        }
        return out;
    }
    std::vector<std::pair<long long, std::string>> machineOff() const {
        std::vector<JNote> chord;
        for (const char* c : {"GTW", "PAD", "CHOIR", "STRINGS", "GTL", "GTR", "BASS", "SUB"})
            for (const auto& n : by(c))
                if (static_cast<double>(n.dur) >= 3.5 * static_cast<double>(six)) chord.push_back(n);
        std::vector<std::pair<long long, std::string>> bad;
        for (std::size_t j = 0; j + 1 < bars.size(); ++j) {
            const long long a = bars[j], b = bars[j + 1], mid = (a + b) / 2;
            for (auto [x, y] : {std::pair{a, mid}, std::pair{mid, b}}) {
                std::set<int> pcs;
                for (const auto& n : chord)
                    if (n.start < y - six && n.start + n.dur > x + six) pcs.insert(n.pitch % 12);
                if (pcs.size() < 2) continue;
                for (const char* c : {"SEQ", "ARP"}) {
                    std::vector<int> ns;
                    for (const auto& n : by(c))
                        if (x - tick(12) <= n.start && n.start < y - tick(12)) ns.push_back(n.pitch % 12);
                    std::size_t off = 0;
                    for (int p : ns)
                        if (!pcs.count(p) && (pcs.count((p + 1) % 12) || pcs.count((p + 11) % 12))) ++off;
                    if (ns.size() >= 3 && static_cast<double>(off) > 0.6 * static_cast<double>(ns.size())) bad.emplace_back(x, c);
                }
            }
        }
        return bad;
    }
    std::map<std::string, std::string> roles(const JudgeProfile& p) const {
        std::map<std::string, std::vector<std::pair<long long, std::vector<int>>>> at;  // onset step -> pitches, first-seen order
        for (const auto& c : s.laneCodes) {
            auto& v = at[c];
            for (const auto& n : by(c)) {
                const long long t = pyRound(static_cast<double>(n.start) / static_cast<double>(six));
                auto it = std::find_if(v.begin(), v.end(), [&](const auto& e) { return e.first == t; });
                if (it == v.end()) v.push_back({t, {n.pitch}});
                else it->second.push_back(n.pitch);
            }
        }
        auto find = [&](const std::string& c, long long t) -> const std::vector<int>* {
            for (const auto& e : at[c])
                if (e.first == t) return &e.second;
            return nullptr;
        };
        std::vector<std::string> order = p.roleFirst;
        for (const auto& c : s.laneCodes)
            if (!in(order, c)) order.push_back(c);
        std::map<std::string, std::string> out;
        for (const auto& c : order) {
            if (at[c].empty()) { out[c] = "empty"; continue; }
            if (in(p.drumLanes, c)) { out[c] = "split of the drum kit"; continue; }
            out[c] = "own part";
            for (const auto& d : order) {
                if (d == c || in(p.roleSkip, c) || in(p.roleSkip, d)) continue;
                auto od = out.find(d);
                if (od == out.end() || od->second != "own part") continue;
                std::vector<long long> both;
                for (const auto& e : at[c])
                    if (find(d, e.first)) both.push_back(e.first);
                const double nc = static_cast<double>(at[c].size());
                if (nc < 8 || static_cast<double>(both.size()) < 0.85 * nc) continue;
                std::set<long long> barsOf;
                for (const auto& e : at[c]) barsOf.insert(floorDiv(e.first, 16));
                std::size_t inBars = 0;
                for (const auto& e : at[d]) inBars += barsOf.count(floorDiv(e.first, 16));
                if (static_cast<double>(both.size()) < 0.5 * static_cast<double>(inBars)) continue;
                std::vector<std::pair<int, int>> moves;  // move, count in first-seen order
                for (auto t : both) {
                    const auto& pc = *find(c, t);
                    const auto& pd = *find(d, t);
                    const int m = *std::max_element(pc.begin(), pc.end()) - *std::max_element(pd.begin(), pd.end());
                    auto it = std::find_if(moves.begin(), moves.end(), [&](const auto& e) { return e.first == m; });
                    if (it == moves.end()) moves.push_back({m, 1});
                    else ++it->second;
                }
                int top = moves.front().first, topCount = moves.front().second;
                for (const auto& [m, k] : moves)
                    if (k > topCount) { top = m; topCount = k; }
                int nearCount = 0;
                for (const auto& [m, k] : moves)
                    if (std::abs(m - top) <= 1) nearCount += k;
                if (static_cast<double>(nearCount) >= 0.8 * static_cast<double>(both.size())) {
                    out[c] = "deliberate double of " + d;
                    break;
                }
            }
        }
        return out;
    }
};

// ---------------- places (MG-4577) ----------------

std::string laneWords(const std::vector<std::string>& lanes) {
    std::string out;
    for (std::size_t i = 0; i < lanes.size(); ++i) out += (i == 0 ? "" : i + 1 == lanes.size() ? " and " : ", ") + lanes[i];
    return out;
}
std::string barNumbers(int first, int last) { return std::to_string(first) + (first == last ? "" : " to " + std::to_string(last)); }
std::string barWords(int first, int last) { return (first == last ? "bar " : "bars ") + barNumbers(first, last); }

FindingPlace wholeSong(const std::vector<std::string>& lanes = {}) {
    return {"whole_song", {}, 0, "whole song" + (lanes.empty() ? "" : ", " + laneWords(lanes))};
}

// The lines of the chart, each once; "whole song" when no text has a line.
FindingPlace chartLines(const std::vector<int>& lines, std::size_t texts) {
    std::set<int> found(lines.begin(), lines.end());
    const bool without = found.erase(0) > 0 || lines.size() < texts;
    if (found.empty()) return wholeSong();
    FindingPlace p{"chart_lines", {}, static_cast<int>(found.size()), found.size() == 1 ? "chart line " : "chart lines "};
    for (int line : found) {
        if (p.at.size() == kPlacesListed) break;
        p.where += (p.at.empty() ? "" : ", ") + std::to_string(line);
        p.at.emplace_back().line = line;
    }
    if (found.size() > kPlacesListed) p.where += ", and " + std::to_string(found.size() - kPlacesListed) + " more";
    if (without) p.where += ", and the whole song";
    return p;
}

// The bars that a check finds, each once with its lanes, in song order.
class BarsFound {
public:
    explicit BarsFound(const Look& k) : k_(k) {}
    void add(long long tick, const std::set<std::string>& lanes) {
        const int bar = k_.barOf(tick);
        found_.emplace(bar, bar, k_.inTrackOrder(lanes));
    }
    void addBars(int first, int last, const std::vector<std::string>& lanes) { found_.emplace(first, last, lanes); }
    FindingPlace place() const {
        if (found_.empty() || k_.grid.empty()) return wholeSong();
        FindingPlace p{"bars", {}, static_cast<int>(found_.size()), {}};
        bool named = false, plural = found_.size() > 1;
        for (const auto& [first, last, lanes] : found_) {
            if (p.at.size() == kPlacesListed) break;
            p.at.push_back(k_.spot(first, last, lanes));
            named = named || (!lanes.empty() && lanes.front() != "ALL");
            plural = plural || first != last;
        }
        if (!named) p.where = plural ? "bars " : "bar ";
        for (std::size_t i = 0; i < p.at.size(); ++i) {
            const auto& x = p.at[i];
            p.where += (i ? ", " : "") + (named ? barWords(x.songBar, x.lastSongBar) + " " + laneWords(x.lanes) : barNumbers(x.songBar, x.lastSongBar));
        }
        if (found_.size() > p.at.size()) p.where += ", and " + std::to_string(found_.size() - p.at.size()) + " more";
        return p;
    }

private:
    const Look& k_;
    std::set<std::tuple<int, int, std::vector<std::string>>> found_;
};

// One place for each bar, with all lanes that its moments (tick -> lanes) name.
FindingPlace barsWithLanes(const Look& k, const std::map<long long, std::set<std::string>>& moments) {
    std::map<int, std::set<std::string>> bars;
    for (const auto& [tick, lanes] : moments) bars[k.barOf(tick)].insert(lanes.begin(), lanes.end());
    BarsFound found(k);
    for (const auto& [bar, lanes] : bars) found.addBars(bar, bar, k.inTrackOrder(lanes));
    return found.place();
}

FindingPlace copiedPlace(const Look& k, const Look::Copies& c) {
    if (!c.length) return wholeSong();
    const int first = static_cast<int>(c.from) + 1, last = first + static_cast<int>(c.length) - 1, back = static_cast<int>(c.distance);
    FindingPlace p{"bars", {k.spot(first, last, {})}, c.count, {}};
    p.at.front().equalsSongBar = first - back;
    p.where = barWords(first, last) + (first == last ? " equals " : " equal ") + barWords(first - back, last - back) + "; " + std::to_string(c.count) +
              (c.count == 1 ? " copied bar in all" : " copied bars in all");
    return p;
}

void guard(Judgement& j, const std::string& code, const std::string& verdict, double value, const std::string& message, const FindingPlace& place) {
    j.guards.push_back({code, verdict, value, message, verdict == "hold" || verdict == "remark" ? place : FindingPlace{}});
}

void readback(Judgement& j, const Look& k, const JudgeProfile& p) {
    const SongView& s = k.s;
    const long long six = k.six;
    struct Pos {
        std::size_t bar;
        long long inBar, size;
        bool compound;
    };
    auto pos = [&](const JNote& n) {
        std::size_t i = k.bars.size() >= 2 ? k.bars.size() - 2 : 0;
        for (std::size_t q = 0; q + 1 < k.bars.size(); ++q)
            if (k.bars[q] <= n.start + k.tick(30) && n.start + k.tick(30) < k.bars[q + 1]) { i = q; break; }
        JMetre m{0, 4, 4};
        for (const auto& x : s.metres)
            if (x.tick <= k.bars[i]) m = x;
        const long long size = i + 1 < k.bars.size() ? k.bars[i + 1] - k.bars[i] : 0;
        return Pos{i, n.start - k.bars[i], size, m.den == 8 && m.num % 3 == 0};
    };
    auto rb = [&](const char* code, bool measured, bool ok, const std::string& msg, const FindingPlace& place = {}) {
        j.readback.push_back({code, !measured ? "not_measured" : ok ? "pass" : "inspect", msg, measured && !ok ? place : FindingPlace{}});
    };
    auto median = [](const std::vector<int>& v) { return pct(v, 0.5); };
    if (k.bars.size() < 2) {
        for (const char* c : {"readback.ghost_gap", "readback.hat_spread", "readback.chop_lengths", "readback.horn_stabs", "readback.swing",
                              "readback.kick_bass_lock", "readback.stuck_notes", "readback.keyswitches"})
            rb(c, false, false, "no notes");
        return;
    }
    // ghost gap
    std::vector<int> ghosts, back;
    for (const auto& n : k.by("SNARE")) {
        if (n.vel <= 55) ghosts.push_back(n.vel);
        if (n.vel >= 80) {
            const auto ps = pos(n);
            const long long st = pyRound(static_cast<double>(ps.inBar) / static_cast<double>(six));
            if (ps.compound ? (st == 6 || st == 18) : (st == 4 || st == 12)) back.push_back(n.vel);
        }
    }
    if (ghosts.size() >= 8 && back.size() >= 8) {
        const int g = median(back) - median(ghosts);
        rb("readback.ghost_gap", true, g >= 32,
           fmt("median backbeat %.0f minus median ghost %.0f = %.0f (want >= 32)", median(back), median(ghosts), g), wholeSong({"SNARE"}));
    } else {
        rb("readback.ghost_gap", false, false, fmt("too few to measure: %.0f snare ghosts (<= 55), %.0f firm backbeats on beats 2 and 4",
                                                   static_cast<double>(ghosts.size()), static_cast<double>(back.size())));
    }
    // hat spread
    std::vector<int> h;
    for (const auto& n : k.by("HATS")) h.push_back(n.vel);
    if (h.size() >= 16) {
        const int sp = pct(h, 0.9) - pct(h, 0.1);
        rb("readback.hat_spread", true, sp >= 18, fmt("P90-P10 = %.0f over %.0f hits (want >= 18)", sp, static_cast<double>(h.size())),
           wholeSong({"HATS"}));
    } else {
        rb("readback.hat_spread", false, false, fmt("%.0f hat hits, too few", static_cast<double>(h.size())));
    }
    // chop lengths
    std::vector<double> shortNotes;
    std::set<std::string> measured;  // MG-4577: the lanes that a value is taken from
    for (const char* c : {"GTL", "GTR", "CLAV"})
        for (const auto& n : k.by(c))
            if (static_cast<double>(n.dur) <= static_cast<double>(six) * 1.05) {
                shortNotes.push_back(static_cast<double>(n.dur) / static_cast<double>(six));
                measured.insert(c);
            }
    if (shortNotes.size() >= 16) {
        const double ok = static_cast<double>(std::count_if(shortNotes.begin(), shortNotes.end(), [](double d) { return 0.25 <= d && d <= 0.65; })) /
                          static_cast<double>(shortNotes.size());
        rb("readback.chop_lengths", true, ok >= 0.75,
           fmt("%.0f%% of %.0f short scratch/chop/clav notes last 0.25-0.65 sixteenths (want >= 75%%)", std::floor(100 * ok), static_cast<double>(shortNotes.size())),
           wholeSong(k.inTrackOrder(measured)));
    } else {
        rb("readback.chop_lengths", false, false, fmt("%.0f short scratch/chop/clav notes, too few", static_cast<double>(shortNotes.size())));
    }
    // horn stabs
    std::vector<double> stabs;
    measured.clear();
    for (const char* c : {"TPT", "SAX", "BONE"})
        for (const auto& n : k.by(c))
            if (static_cast<double>(n.dur) <= static_cast<double>(six) * 2.05) {
                stabs.push_back(static_cast<double>(n.dur) / static_cast<double>(six));
                measured.insert(c);
            }
    if (stabs.size() >= 8) {
        const double ok = static_cast<double>(std::count_if(stabs.begin(), stabs.end(), [](double d) { return 0.5 <= d && d <= 1.5; })) /
                          static_cast<double>(stabs.size());
        rb("readback.horn_stabs", true, ok >= 0.75,
           fmt("%.0f%% of %.0f horn notes up to 2 sixteenths last 0.5-1.5 (want >= 75%%)", std::floor(100 * ok), static_cast<double>(stabs.size())),
           wholeSong(k.inTrackOrder(measured)));
    } else {
        rb("readback.horn_stabs", false, false, fmt("%.0f short horn notes, too few", static_cast<double>(stabs.size())));
    }
    // swing
    std::vector<double> offs;
    measured.clear();
    for (const char* c : {"HATS", "SNARE", "GTL", "BASS", "PERC", "CONGA", "CLAV", "GTR"})
        for (const auto& n : k.by(c)) {
            const auto ps = pos(n);
            if (ps.compound) continue;
            const long long f = floorDiv(ps.inBar, 2 * six) == 0 ? ps.inBar : ps.inBar - floorDiv(ps.inBar, 2 * six) * 2 * six;
            if (k.tick(96) <= f && f <= k.tick(168)) {
                offs.push_back(100.0 * static_cast<double>(f) / static_cast<double>(2 * six));
                measured.insert(c);
            }
        }
    if (offs.size() >= 8) {
        const double m = pctD(offs, 0.5);
        const double nearShare = static_cast<double>(std::count_if(offs.begin(), offs.end(), [&](double x) { return std::abs(x - s.swing) <= 5; })) /
                                 static_cast<double>(offs.size());
        rb("readback.swing", true, std::abs(m - s.swing) <= 3 && nearShare >= 0.8,
           fmt("target %g; median of %.0f offbeat sixteenths %.1f, %.0f%% within 5 points (want median within 3, >= 80%%)", s.swing,
               static_cast<double>(offs.size()), m, std::floor(100 * nearShare)),
           wholeSong(k.inTrackOrder(measured)));
    } else {
        rb("readback.swing", false, false, fmt("target %g; %.0f offbeat sixteenths, too few (or a compound metre)", s.swing, static_cast<double>(offs.size())));
    }
    // kick/bass lock
    std::vector<long long> bass;
    for (const char* c : {"BASS", "SYNB", "SUB"})
        for (const auto& n : k.by(c)) bass.push_back(n.start);
    std::sort(bass.begin(), bass.end());
    std::vector<double> pairs;
    std::map<long long, std::set<std::string>> apart;  // MG-4577: kick -> the lanes of a pair more than 15 ms apart
    for (const auto& kick : k.by("KICK")) {
        if (bass.empty()) break;
        long long best = bass.front();
        for (auto b : bass)
            if (std::llabs(b - kick.start) < std::llabs(best - kick.start)) best = b;
        if (std::llabs(best - kick.start) > k.tick(30)) continue;
        pairs.push_back(std::abs(s.seconds(best) - s.seconds(kick.start)) * 1000.0);
        if (pairs.back() <= 15) continue;
        auto& lanes = apart[kick.start];
        lanes.insert("KICK");
        for (const char* c : {"BASS", "SYNB", "SUB"})
            for (const auto& n : k.by(c))
                if (n.start == best) lanes.insert(c);
    }
    if (pairs.size() >= 8) {
        const double ok = static_cast<double>(std::count_if(pairs.begin(), pairs.end(), [](double x) { return x <= 15; })) / static_cast<double>(pairs.size());
        rb("readback.kick_bass_lock", true, ok >= 0.9,
           fmt("%.0f%% of %.0f written unisons within 15 ms (want >= 90%%)", std::floor(100 * ok), static_cast<double>(pairs.size())), barsWithLanes(k, apart));
    } else {
        rb("readback.kick_bass_lock", false, false, fmt("%.0f kick/bass unisons, too few", static_cast<double>(pairs.size())));
    }
    // stuck notes (over 4 bars of sixteenths)
    std::size_t stuck = 0;
    BarsFound stuckAt(k), lowAt(k);
    for (const auto& [c, ns] : s.lanes) {
        if (in(p.pads, c) || in(p.drumLanes, c)) continue;
        for (const auto& n : ns)
            if (n.dur > 64 * six) {
                ++stuck;
                stuckAt.add(n.start, {c});
            }
    }
    rb("readback.stuck_notes", true, stuck == 0, stuck == 0 ? std::string("none") : fmt("%.0f notes over 4 bars", static_cast<double>(stuck)),
       stuckAt.place());
    // keyswitches: notes an octave or more under a lane's range
    if (p.ranges.empty()) {
        rb("readback.keyswitches", false, false, "no playable ranges for this profile");
    } else {
        std::size_t low = 0;
        for (const auto& [c, r] : p.ranges)
            for (const auto& n : k.by(c))
                if (n.pitch < r.first - 12) {
                    ++low;
                    lowAt.add(n.start, {c});
                }
        rb("readback.keyswitches", true, low == 0, fmt("none written (the format has none); %.0f notes an octave or more under a lane's range", static_cast<double>(low)),
           lowAt.place());
    }
}

JudgeProfile makeFunk() {
    JudgeProfile p;
    p.name = "funk";
    p.clashLanes = {"BASS", "SYNB", "GTR", "GTS", "CLAV", "EP", "ORGAN", "PIANO", "TPT", "SAX", "BONE", "SOLO", "STRINGS", "LEAD", "SYNPAD", "VOX", "TALK", "VIBES"};
    p.roleFirst = {"BASS", "CLAV", "GTL", "TPT"};
    p.roleSkip = {"FX"};
    p.flatHold = {"SNARE", "HATS", "BASS", "GTL", "GTR"};
    p.flatRemark = {"KICK"};
    p.ranges = ranges::laneRanges(chart::Dialect::Funk);  // MG-4576: one list for the judge and the check before rendering
    p.stuckGuard = true;
    p.pads = {"SYNPAD", "STRINGS", "ORGAN", "VOX", "EP", "FX", "VIBES", "PIANO"};
    p.drumLanes = chart::dialectInfo(chart::Dialect::Funk).drumLanes;
    p.riffLanes = {"BASS", "SYNB"};
    p.hookLanes = {"TALK", "LEAD", "TPT", "SOLO", "VOX", "GTS", "CLAV"};
    return p;
}

JudgeProfile makeIndustrial() {
    JudgeProfile p;
    p.name = "industrial";
    p.minLanes = 18;
    p.maxSeconds = 270;
    p.copiedHold = 0.35;
    p.copiedRemark = 0.15;
    p.chorusHold = 8;
    p.chorusRemark = 4;
    p.chorusLanes = {"GTL", "BASS", "KICK"};
    p.clashHold = 40;
    p.clashRemark = 8;
    p.clashLanes = {"BASS", "SUB", "GTL", "GTR", "GTW", "GTS", "CLEAN", "LEAD", "LEAD2", "PAD", "CHOIR", "STRINGS", "PIANO"};
    p.machineOff = true;
    p.ownParts = true;
    p.roleFirst = {"LEAD", "BASS", "SEQ", "GTL"};
    p.roleSkip = {"METAL", "IMPACT", "RISE"};
    p.pads = {"PAD", "CHOIR", "STRINGS", "DRONE", "RISE", "PIANO"};
    p.drumLanes = chart::dialectInfo(chart::Dialect::Industrial).drumLanes;
    p.riffLanes = {"GTL"};
    p.hookLanes = {"LEAD", "CHOIR", "GTS", "LEAD2"};
    return p;
}

}  // namespace

double SongView::seconds(long long tick) const {
    double sec = 0;
    for (std::size_t i = 0; i < tempos.size(); ++i) {
        const long long from = tempos[i].first;
        if (from >= tick) break;
        const long long to = i + 1 < tempos.size() ? std::min(tempos[i + 1].first, tick) : tick;
        sec += static_cast<double>(to - from) / static_cast<double>(ppq) * 60.0 / tempos[i].second;
    }
    return sec;
}

const JudgeProfile& profileFor(chart::Dialect d) {
    static const JudgeProfile funk = makeFunk(), industrial = makeIndustrial();
    return d == chart::Dialect::Funk ? funk : industrial;
}

Json profileConstantsJson(const JudgeProfile& p) {
    auto list = [](const std::vector<std::string>& v) {
        Json a = Json::array();
        for (const auto& x : v) a.push(x);
        return a;
    };
    Json o = Json::object();
    o["rules"] = kJudgeRules;
    o["profile"] = p.name;
    o["min_lanes"] = p.minLanes;
    o["seconds"] = Json(JsonArray{Json(p.minSeconds), Json(p.maxSeconds)});
    o["copied"] = Json(JsonArray{Json(p.copiedHold), Json(p.copiedRemark)});
    o["equal_chorus"] = Json(JsonArray{Json(p.chorusHold), Json(p.chorusRemark)});
    o["equal_chorus_lanes"] = list(p.chorusLanes);
    o["clash_hold"] = p.clashHold ? Json(*p.clashHold) : Json();
    o["clash_remark"] = p.clashRemark;
    o["clash_lanes"] = list(p.clashLanes);
    o["machine_off"] = p.machineOff;
    o["own_parts"] = p.ownParts;
    o["role_first"] = list(p.roleFirst);
    o["role_skip"] = list(p.roleSkip);
    o["flat_hold"] = list(p.flatHold);
    o["flat_remark"] = list(p.flatRemark);
    Json r = Json::object();
    for (const auto& [c, lh] : p.ranges) r[c] = Json(JsonArray{Json(lh.first), Json(lh.second)});
    o["ranges"] = r;
    o["stuck_guard"] = p.stuckGuard;
    o["pads"] = list(p.pads);
    o["drum_lanes"] = list(p.drumLanes);
    o["riff_lanes"] = list(p.riffLanes);
    o["hook_lanes"] = list(p.hookLanes);
    o["riff_hold"] = kRiffHold;
    o["hook_hold"] = kHookHold;
    return o;
}

std::vector<const GuardResult*> Judgement::holds() const {
    std::vector<const GuardResult*> out;
    for (const auto& g : guards)
        if (g.verdict == "hold") out.push_back(&g);
    return out;
}

const char* ruleSetName(RuleSet r) { return r == RuleSet::Judge400 ? "judge-400" : "judge-strict"; }

std::optional<RuleSet> ruleSetFromName(const std::string& name) {
    if (name == "judge-400") return RuleSet::Judge400;
    if (name == "judge-strict") return RuleSet::Strict;
    return std::nullopt;
}

std::string judgeConstantsSha256(const JudgeProfile& p, RuleSet r) {
    Json c = profileConstantsJson(p);
    c["rule_set"] = ruleSetName(r);
    c["unreadable_hold_over"] = r == RuleSet::Judge400 ? 4 : 0;
    return sha256Hex(c.dump());
}

std::string tuningOf(int low) {
    static const std::map<int, std::string> t = {{40, "standard E"}, {39, "E flat"}, {38, "drop D"}, {37, "drop C sharp"},
                                                  {36, "drop C"}, {35, "drop B"}, {34, "drop B flat"}, {33, "drop A"}};
    auto it = t.find(low);
    return it == t.end() ? std::string() : it->second;
}

Judgement judgeSong(const SongView& s, const JudgeProfile& p, RuleSet rules, const ChartFindings& findings) {
    Judgement j;
    j.profile = p.name;
    j.ruleSet = rules;
    j.constantsSha256 = judgeConstantsSha256(p, rules);
    {
        const double n = static_cast<double>(findings.errors.size());
        const bool hold = rules == RuleSet::Strict ? n > 0 : n > 4;
        std::string list;
        for (std::size_t i = 0; i < findings.errors.size() && i < 4; ++i) list += (i ? "; " : ": ") + findings.errors[i];
        guard(j, "factory.judge.unreadable", hold ? "hold" : n > 0 ? "remark" : "pass", n, fmt("%.0f unreadable or uneven lines", n) + list,
              chartLines(findings.errorLines, findings.errors.size()));
        const double w = static_cast<double>(findings.warnings.size());
        std::string wl;
        for (std::size_t i = 0; i < findings.warnings.size() && i < 4; ++i) wl += (i ? "; " : ": ") + findings.warnings[i];
        guard(j, "factory.judge.warnings", w > 0 ? "remark" : "pass", w, fmt("%.0f checker warnings (fed back to the writer)", w) + wl,
              chartLines(findings.warningLines, findings.warnings.size()));
    }
    const Look k(s);
    j.bars = static_cast<int>(k.grid.size());
    j.seconds = s.seconds(k.last);
    for (const auto& c : s.laneCodes)
        if (!k.by(c).empty()) ++j.lanesUsed;
    const double total = static_cast<double>(s.laneCodes.size());

    guard(j, "factory.judge.no_end", s.finished ? "pass" : "hold", s.finished ? 1 : 0, s.finished ? "END OF SONG written" : "no END OF SONG",
          wholeSong());
    const bool layout = s.trackNames == s.expectedNames;
    guard(j, "factory.judge.track_layout", layout ? "pass" : "hold", layout ? 1 : 0,
          layout ? fmt("%.0f named tracks in order", total) : fmt("track names or order wrong (%.0f lanes expected)", total), wholeSong());
    guard(j, "factory.judge.few_lanes", j.lanesUsed < p.minLanes ? "hold" : "pass", j.lanesUsed,
          fmt("%.0f of %.0f tracks used (want at least %.0f)", j.lanesUsed, total, p.minLanes), wholeSong());
    const bool lengthOk = p.minSeconds <= j.seconds && j.seconds <= p.maxSeconds;
    guard(j, "factory.judge.length", lengthOk ? "pass" : "hold", j.seconds,
          "length " + clockText(j.seconds) + fmt(" (want %.0f-%.0f seconds)", p.minSeconds, p.maxSeconds), wholeSong());

    // silences over 2 seconds
    {
        std::vector<SoundSpan> all;
        for (const auto& [c, ns] : s.lanes)
            for (const auto& n : ns) all.push_back({n.start, n.start + n.dur});
        int held = 0, planned = 0;
        std::string first;
        double longest = 0;
        BarsFound heldAt(k), plannedAt(k);
        std::vector<double> starts;
        for (const auto& b : k.grid) starts.push_back(static_cast<double>(b.a));
        for (const auto& hole : longSilences(std::move(all), [&s](long long tick) { return s.seconds(tick); }, s.comments)) {  // MG-4575
            auto touched = chart::touchedBars(starts, static_cast<double>(k.bars.back()), 12.0 * s.ppq / 480, static_cast<double>(hole.from),
                                              static_cast<double>(hole.to));
            if (!touched.first) touched = {k.barOf(hole.from), k.barOf(hole.from)};
            (hole.planned ? plannedAt : heldAt).addBars(touched.first, touched.second, {"ALL"});
            if (hole.planned) {
                ++planned;
                continue;
            }
            if (held++ == 0) first = fmt("silence of %.0f seconds at ", hole.seconds) + k.at(hole.from) + " not written as a stop";
            longest = std::max(longest, hole.seconds);
        }
        if (held) guard(j, "factory.judge.silence", "hold", longest, first + (held > 1 ? fmt(" (%.0f such silences)", held) : ""), heldAt.place());
        else if (planned) guard(j, "factory.judge.silence", "remark", 0, fmt("%.0f holes in the music on purpose (the chart's plan names them)", planned), plannedAt.place());
        else guard(j, "factory.judge.silence", "pass", 0, "no silence over 2 seconds", {});
    }
    // copied bars
    {
        const auto copied = k.copies();
        const double c = copied.share;
        const std::string v = c > p.copiedHold ? "hold" : c > p.copiedRemark ? "remark" : "pass";
        guard(j, "factory.judge.copied_bars", v, c, fmt("%.0f%% copied bars (hold over %.0f%%, remark over %.0f%%)", std::floor(100 * c), 100 * p.copiedHold, 100 * p.copiedRemark),
              copiedPlace(k, copied));
    }
    // equal chorus bars
    {
        const auto run = k.longestEqualChorus(p.chorusLanes);
        const int e = run.bars, last = static_cast<int>(run.last) + 1;
        BarsFound at(k);
        if (e) at.addBars(last - e + 1, last, {});
        const std::string v = e > p.chorusHold ? "hold" : e > p.chorusRemark ? "remark" : "pass";
        guard(j, "factory.judge.equal_chorus", v, e, fmt("%.0f equal chorus bars in a row (hold over %.0f, remark over %.0f)", e, p.chorusHold, p.chorusRemark),
              at.place());
    }
    // held half-step clashes
    {
        const auto x = k.clashes(p.clashLanes);
        const double n = static_cast<double>(x.size());
        std::string where;
        std::set<std::string> said;
        BarsFound at(k);
        for (const auto& c : x) {
            at.add(c.t, {c.a, c.b});
            const std::string w = k.at(c.t) + " " + c.a + "+" + c.b;
            if (said.size() < 6 && said.insert(w).second) where += (where.empty() ? "" : ", ") + w;
        }
        const std::string v = p.clashHold && n > *p.clashHold ? "hold" : n > p.clashRemark ? "remark" : "pass";
        guard(j, "factory.judge.clashes", v, n, fmt("%.0f held half-step clashes", n) + (where.empty() ? "" : " (" + where + ")"), at.place());
    }
    // sequencer or arpeggio off the chord (industrial)
    if (p.machineOff) {
        const auto m = k.machineOff();
        BarsFound at(k);
        for (const auto& [tick, lane] : m) at.add(tick, {lane});
        const double n = static_cast<double>(m.size());
        const std::string v = n > 0.12 * 2 * static_cast<double>(k.grid.size()) ? "hold" : n > 3 ? "remark" : "pass";
        guard(j, "factory.judge.machine_off", v, n, fmt("sequencer or arpeggio off the chord in %.0f half bars", n) + (m.empty() ? "" : " (from " + k.at(m.front().first) + ")"),
              at.place());
    } else {
        guard(j, "factory.judge.machine_off", "not_applicable", 0, "not a rule of this profile", {});
    }
    // own parts and doubles
    j.roles = k.roles(p);
    for (const auto& [c, r] : j.roles) {
        if (r == "own part") ++j.own;
        if (r.rfind("deliberate", 0) == 0) ++j.doubles;
    }
    if (p.ownParts) {
        std::string v = "pass", msg = fmt("%.0f own parts, %.0f doubles", j.own, j.doubles);
        if (j.own < 12) { v = "hold"; msg = fmt("only %.0f own parts besides the drum kit", j.own); }
        else if (j.lanesUsed - j.doubles < p.minLanes && p.minLanes <= j.lanesUsed && j.doubles > 4) {
            v = "hold";
            msg = fmt("reaches %.0f tracks mainly by %.0f doubles", j.lanesUsed, j.doubles);
        }
        guard(j, "factory.judge.own_parts", v, j.own, msg, wholeSong());
    } else {
        guard(j, "factory.judge.own_parts", "not_applicable", j.own, fmt("%.0f own parts, %.0f doubles (reported only)", j.own, j.doubles), {});
    }
    // flat loudness
    if (p.flatHold.empty() && p.flatRemark.empty()) {
        guard(j, "factory.judge.flat_loudness", "not_applicable", 0, "not a rule of this profile", {});
    } else {
        std::vector<std::string> lanes = p.flatHold;
        lanes.insert(lanes.end(), p.flatRemark.begin(), p.flatRemark.end());
        std::string verdict = "pass", msg;
        std::set<std::string> flat;
        double worst = 0;
        for (const auto& c : lanes) {
            std::vector<int> v;
            for (const auto& n : k.by(c)) v.push_back(n.vel);
            if (v.size() < 16) continue;
            const int sp = pct(v, 0.9) - pct(v, 0.1);
            if (sp >= 10) continue;
            flat.insert(c);
            msg += (msg.empty() ? "" : "; ") + std::string("flat loudness on ") + c + " (P90-P10 = " + std::to_string(sp) + ")";
            if (in(p.flatHold, c)) { verdict = "hold"; worst = sp; }
            else if (verdict == "pass") { verdict = "remark"; worst = sp; }
        }
        if (msg.empty()) msg = "loudness varies on every measured lane (P90-P10 >= 10)";
        guard(j, "factory.judge.flat_loudness", verdict, worst, msg, wholeSong(k.inTrackOrder(flat)));
    }
    // playable ranges
    if (p.ranges.empty()) {
        guard(j, "factory.judge.range", "not_applicable", 0, "no playable ranges for this profile", {});
    } else {
        std::string verdict = "pass", msg;
        double outside = 0;
        BarsFound at(k);
        for (const auto& c : s.laneCodes) {
            auto r = p.ranges.find(c);
            if (r == p.ranges.end()) continue;
            const auto& ns = k.by(c);
            std::size_t out = 0;
            long long firstAt = -1;
            for (const auto& n : ns)
                if (n.pitch < r->second.first || n.pitch > r->second.second) {
                    if (firstAt < 0) firstAt = n.start;
                    ++out;
                    at.add(n.start, {c});
                }
            if (!out) continue;
            outside += static_cast<double>(out);
            const bool hold = out > 8 && static_cast<double>(out) > 0.1 * static_cast<double>(ns.size());
            msg += (msg.empty() ? "" : "; ") + std::to_string(out) + " notes outside the range of " + c + " (from " + k.at(firstAt) + ")";
            if (hold) verdict = "hold";
            else if (verdict == "pass") verdict = "remark";
        }
        guard(j, "factory.judge.range", verdict, outside, msg.empty() ? "every note in its lane's playable range" : msg, at.place());
    }
    // stuck note over 8 bars
    if (p.stuckGuard) {
        long long longest = 0;
        std::string where;
        BarsFound at(k);
        for (const auto& [c, ns] : s.lanes) {
            if (in(p.pads, c) || in(p.drumLanes, c)) continue;
            for (const auto& n : ns)
                if (n.dur > longest) { longest = n.dur; where = c + " " + k.at(n.start); }
            for (const auto& n : ns)
                if (n.dur > 128 * k.six) at.add(n.start, {c});
        }
        const bool stuck = longest > 128 * k.six;
        guard(j, "factory.judge.stuck_note", stuck ? "hold" : "pass", static_cast<double>(longest) / static_cast<double>(16 * k.six),
              stuck ? "stuck note over 8 bars (" + where + ")" : "no non-pad note over 8 bars", at.place());
    } else {
        guard(j, "factory.judge.stuck_note", "not_applicable", 0, "not a rule of this profile", {});
    }
    // drum moments that need three hands (remark)
    {
        struct Moment {
            int hits = 0;
            long long tick = 0;
            std::set<std::string> lanes;
        };
        std::map<long long, Moment> hit;
        for (const char* c : {"SNARE", "HATS", "CYM", "TOMS"})
            for (const auto& n : k.by(c)) {
                if (n.pitch == 44) continue;
                auto& m = hit[pyRound(static_cast<double>(n.start) / static_cast<double>(k.tick(30)))];
                m.tick = m.hits++ ? std::min(m.tick, n.start) : n.start;
                m.lanes.insert(c);
            }
        int three = 0;
        std::map<long long, std::set<std::string>> moments;
        for (const auto& [t, m] : hit) {
            if (m.hits <= 2) continue;
            ++three;
            moments[m.tick] = m.lanes;
        }
        guard(j, "factory.judge.three_hands", three > 4 ? "remark" : "pass", three, fmt("%.0f drum moments need three hands", three),
              barsWithLanes(k, moments));
    }
    if (p.name == "industrial") {
        int low = 1000;
        for (const char* c : {"GTL", "GTR", "GTW", "GTS", "CLEAN"})
            for (const auto& n : k.by(c)) low = std::min(low, n.pitch);
        if (low < 1000) j.tuning = tuningOf(low);
    }
    readback(j, k, p);
    return j;
}

namespace {

// MG-4577: the place beside today's fields; nothing for a pass or a value that was not measured.
void putPlace(Json& e, const FindingPlace& p) {
    if (p.kind.empty()) return;
    e["kind"] = p.kind;
    e["where"] = p.where;
    if (p.at.empty()) return;
    Json at = Json::array();
    for (const auto& x : p.at) {
        Json one = Json::object();
        if (x.line) {
            one["line"] = x.line;
        } else {
            if (!x.lanes.empty()) one["lane"] = x.lanes.front();
            if (x.lanes.size() > 1) {
                Json lanes = Json::array();
                for (const auto& c : x.lanes) lanes.push(c);
                one["lanes"] = lanes;
            }
            if (x.sectionBar) {
                one["section"] = x.section;
                one["section_bar"] = x.sectionBar;
            }
            one["song_bar"] = x.songBar;
            one["last_song_bar"] = x.lastSongBar;
            if (x.equalsSongBar) one["equals_song_bar"] = x.equalsSongBar;
        }
        at.push(one);
    }
    e["at"] = at;
    e["places"] = p.places;
}

}  // namespace

Json judgementJson(const Judgement& j, bool places) {
    Json o = Json::object();
    if (places) o["places_rules"] = kPlacesRules;
    o["rules"] = kJudgeRules;
    o["profile"] = j.profile;
    o["rule_set"] = ruleSetName(j.ruleSet);
    o["constants_sha256"] = j.constantsSha256;
    Json g = Json::array();
    for (const auto& x : j.guards) {
        Json e = Json::object();
        e["code"] = x.code;
        e["rule"] = std::string(ruleSetName(j.ruleSet)) + "/" + x.code;
        e["verdict"] = x.verdict;
        e["value"] = std::round(x.value * 1000.0) / 1000.0;
        e["message"] = x.message;
        if (places) putPlace(e, x.place);
        g.push(e);
    }
    o["guards"] = g;
    Json r = Json::array();
    for (const auto& x : j.readback) {
        Json e = Json::object();
        e["code"] = x.code;
        e["verdict"] = x.verdict;
        e["message"] = x.message;
        if (places) putPlace(e, x.place);
        r.push(e);
    }
    o["readback"] = r;
    Json f = Json::object();
    f["bars"] = j.bars;
    f["seconds"] = std::round(j.seconds * 10.0) / 10.0;
    f["lanes"] = j.lanesUsed;
    f["own"] = j.own;
    f["doubles"] = j.doubles;
    Json roles = Json::object();
    for (const auto& [lane, role] : j.roles) roles[lane] = role;
    f["roles"] = roles;
    if (!j.tuning.empty()) f["tuning"] = j.tuning;
    o["facts"] = f;
    return o;
}

SongView songViewFromChart(const chart::BuiltSong& song, const chart::ChartDocument& doc) {
    const Composition c = chart::toComposition(song, doc);
    const auto& info = chart::dialectInfo(doc.dialect);
    SongView v;
    v.ppq = c.timeMap.ppq();
    for (const auto& l : info.lanes) {
        v.laneCodes.push_back(l.code);
        v.expectedNames.push_back(l.trackName);
    }
    for (const auto& t : c.tracks) {
        v.trackNames.push_back(t.name);
        std::string code;
        for (const auto& l : info.lanes)
            if (l.trackName == t.name) code = l.code;
        if (code.empty()) continue;
        auto& ns = v.lanes[code];
        for (const auto& n : t.notes) ns.push_back({n.start, n.duration, n.pitch, n.velocity});
        std::sort(ns.begin(), ns.end(), [](const JNote& a, const JNote& b) { return std::tie(a.start, a.pitch, a.dur, a.vel) < std::tie(b.start, b.pitch, b.dur, b.vel); });
    }
    v.metres.clear();
    for (const auto& m : c.timeMap.meters()) v.metres.push_back({c.timeMap.barToTick(m.bar), m.numerator, m.denominator});
    if (v.metres.empty()) v.metres.push_back({0, 4, 4});
    v.tempos.clear();
    for (const auto& t : c.timeMap.tempos()) v.tempos.emplace_back(t.tick, t.bpm());
    if (v.tempos.empty()) v.tempos.emplace_back(0, 120.0);
    for (const auto& sec : c.sections)
        v.sections.push_back({sec.label, c.timeMap.barToTick(sec.startBar), c.timeMap.barToTick(sec.startBar + sec.bars)});
    v.swing = doc.swing;
    v.swings.insert(doc.swing);
    for (const auto& sec : doc.sections)
        if (sec.swing) v.swings.insert(*sec.swing);
    for (const auto& pat : doc.patterns)
        if (pat.swing) v.swings.insert(*pat.swing);
    v.finished = doc.finished;
    for (const auto& line : doc.lines) {
        const auto at = line.find_first_not_of(" \t");
        if (at != std::string::npos && line[at] == '#') v.comments.push_back(line);
    }
    return v;
}

// ---------------- likeness ----------------

Fingerprint fingerprintOf(const SongView& s, const JudgeProfile& p) {
    const Look k(s);
    Fingerprint f;
    std::string lane;
    for (const auto& c : p.riffLanes)
        if (!k.by(c).empty()) { lane = c; break; }
    if (lane.empty() && !p.riffLanes.empty()) lane = p.riffLanes.back();
    std::vector<std::pair<Riff, int>> riffs;  // first-seen order, as a Counter
    for (std::size_t i = 0; i + 1 < k.grid.size(); ++i) {
        auto a = k.grid[i].lanes.find(lane);
        auto b = k.grid[i + 1].lanes.find(lane);
        if (a == k.grid[i].lanes.end() || b == k.grid[i + 1].lanes.end() || a->second.empty() || b->second.empty()) continue;
        const int size = static_cast<int>(pyRound(static_cast<double>(k.grid[i].b - k.grid[i].a) / static_cast<double>(k.six)));
        std::map<long long, int> low;
        int part = 0;
        for (const auto* ns : {&a->second, &b->second}) {
            for (const auto& x : *ns) {
                const long long st = x.step + part * size;
                auto it = low.find(st);
                low[st] = it == low.end() ? x.pitch : std::min(it->second, x.pitch);
            }
            ++part;
        }
        if (low.size() < 6) continue;
        const int first = low.begin()->second;
        Riff r;
        r.size = size;
        for (const auto& [st, pt] : low) r.points.emplace_back(static_cast<int>(st), pt - first);
        auto it = std::find_if(riffs.begin(), riffs.end(), [&](const auto& e) { return e.first.size == r.size && e.first.points == r.points; });
        if (it == riffs.end()) riffs.push_back({r, 1});
        else ++it->second;
    }
    std::stable_sort(riffs.begin(), riffs.end(), [](const auto& x, const auto& y) { return x.second > y.second; });
    for (std::size_t i = 0; i < riffs.size() && i < 3; ++i) f.riffs.push_back(riffs[i].first);

    auto blocks = k.chorusBars();
    if (blocks.size() > 1) blocks.resize(1);
    if (blocks.empty()) {
        std::vector<std::size_t> all;
        for (std::size_t i = 0; i < k.grid.size(); ++i) all.push_back(i);
        blocks.push_back(all);
    }
    for (const auto& block : blocks) {
        for (const auto& l : p.hookLanes) {
            std::map<long long, int> top;
            for (auto i : block) {
                auto it = k.grid[i].lanes.find(l);
                if (it == k.grid[i].lanes.end()) continue;
                for (const auto& x : it->second) {
                    const long long t = k.grid[i].a / k.six + x.step;
                    top[t] = std::max(x.pitch, top.count(t) ? top[t] : 0);
                }
            }
            if (top.size() >= 6) {
                long long pt = 0;
                int pp = 0;
                bool firstOne = true;
                for (const auto& [t, pitch] : top) {
                    if (!firstOne) f.hook.emplace_back(pitch - pp, static_cast<int>(t - pt));
                    firstOne = false;
                    pt = t;
                    pp = pitch;
                }
                if (f.hook.size() > 40) f.hook.resize(40);
                break;
            }
        }
        if (!f.hook.empty()) break;
    }
    return f;
}

Json fingerprintJson(const Fingerprint& f) {
    Json o = Json::object();
    Json riffs = Json::array();
    for (const auto& r : f.riffs) {
        Json pts = Json::array();
        for (const auto& [s, p] : r.points) pts.push(Json(JsonArray{Json(s), Json(p)}));
        riffs.push(Json(JsonArray{Json(r.size), pts}));
    }
    o["riffs"] = riffs;
    Json hook = Json::array();
    for (const auto& [a, b] : f.hook) hook.push(Json(JsonArray{Json(a), Json(b)}));
    o["hook"] = hook;
    return o;
}

Result<Fingerprint> fingerprintFromJson(const Json& j) {
    auto bad = [](const std::string& m) { return Result<Fingerprint>::fail("factory.catalogue.bad", m); };
    if (!j.isObject() || !j["riffs"].isArray() || !j["hook"].isArray()) return bad("a fingerprint needs riffs and hook arrays");
    Fingerprint f;
    for (const auto& r : j["riffs"].asArray()) {
        if (!r.isArray() || r.size() != 2 || !r.asArray()[0].isNumber() || !r.asArray()[1].isArray()) return bad("a riff is [size, [[step, pitch], ...]]");
        Riff x;
        x.size = static_cast<int>(r.asArray()[0].asInt());
        for (const auto& pt : r.asArray()[1].asArray()) {
            if (!pt.isArray() || pt.size() != 2) return bad("a riff point is [step, pitch]");
            x.points.emplace_back(static_cast<int>(pt.asArray()[0].asInt()), static_cast<int>(pt.asArray()[1].asInt()));
        }
        f.riffs.push_back(x);
    }
    for (const auto& h : j["hook"].asArray()) {
        if (!h.isArray() || h.size() != 2) return bad("a hook step is [pitch step, time step]");
        f.hook.emplace_back(static_cast<int>(h.asArray()[0].asInt()), static_cast<int>(h.asArray()[1].asInt()));
    }
    return f;
}

double riffLikeness(const Riff& a, const Riff& b) {
    if (a.size != b.size || a.size <= 0) return 0;
    const int size = 2 * a.size;
    std::map<int, int> A(a.points.begin(), a.points.end());
    double best = 0;
    for (int shift = 0; shift < size; ++shift) {
        std::map<int, int> B;
        for (const auto& [s, p] : b.points) B[((s + shift) % size + size) % size] = p;
        std::vector<int> both;
        std::set<int> any;
        for (const auto& [s, p] : A) {
            any.insert(s);
            if (B.count(s)) both.push_back(s);
        }
        for (const auto& [s, p] : B) any.insert(s);
        if (both.empty()) continue;
        const double rhythm = static_cast<double>(both.size()) / static_cast<double>(any.size());
        if (rhythm < 0.8) continue;
        std::map<int, int> move;
        for (int s : both) ++move[A[s] - B[s]];
        int top = 0;
        for (const auto& [m, n] : move) top = std::max(top, n);
        best = std::max(best, rhythm * static_cast<double>(top) / static_cast<double>(both.size()));
    }
    return best;
}

int hookLikeness(const std::vector<std::pair<int, int>>& a, const std::vector<std::pair<int, int>>& b) {
    int best = 0;
    std::vector<int> row(b.size() + 1, 0);
    for (const auto& x : a) {
        std::vector<int> now(b.size() + 1, 0);
        for (std::size_t j = 0; j < b.size(); ++j) {
            if (x == b[j]) now[j + 1] = row[j] + 1;
            best = std::max(best, now[j + 1]);
        }
        row = now;
    }
    return best;
}

std::vector<LikenessMatch> compareCatalogue(const Fingerprint& me, const std::vector<std::pair<std::string, Fingerprint>>& catalogue,
                                            const std::string& self) {
    std::vector<LikenessMatch> out;
    for (const auto& [nr, f] : catalogue) {
        if (nr == self) continue;
        double r = 0;
        for (std::size_t x = 0; x < me.riffs.size() && x < 2; ++x)
            for (std::size_t y = 0; y < f.riffs.size() && y < 2; ++y) r = std::max(r, riffLikeness(me.riffs[x], f.riffs[y]));
        const int h = hookLikeness(me.hook, f.hook);
        if (r >= kRiffHold) out.push_back({"riff", nr, std::round(r * 100.0) / 100.0});
        if (h >= kHookHold) out.push_back({"hook", nr, static_cast<double>(h)});
    }
    return out;
}

}  // namespace mg::analysis::factory
