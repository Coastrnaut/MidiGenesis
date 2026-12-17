// MG-3671: intended unisons, call/answer phrases and the bend reset guard (include/midigenesis/analysis/factory_extra.h).
// Thresholds and rules as the harness's unisons.py, answers.py and bendcheck.py (read, not copied).
#include "midigenesis/analysis/factory_extra.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/midi/smf.h"

namespace mg::analysis::factory {

namespace {

constexpr int kPpq = 480;

// Seconds at a tick from the song's tempo metas (0x51, microseconds per quarter).
double secondsAt(const chart::BuiltSong& s, long long tick) {
    std::vector<std::pair<long long, double>> tempos;
    for (const auto& m : s.meta)
        if (m.kind == 0x51 && m.data.size() == 3) tempos.emplace_back(m.tick, static_cast<double>((m.data[0] << 16) | (m.data[1] << 8) | m.data[2]));
    std::stable_sort(tempos.begin(), tempos.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    double sec = 0, us = 500000;
    long long at = 0;
    for (const auto& [t, v] : tempos) {
        if (t >= tick) break;
        sec += static_cast<double>(t - at) * us / kPpq / 1e6;
        at = t;
        us = v;
    }
    return sec + static_cast<double>(tick - at) * us / kPpq / 1e6;
}

std::vector<long long> starts(const chart::BuiltSong& s, const std::string& code) {
    std::vector<long long> out;
    for (const auto& l : s.lanes)
        if (l.info.code == code)
            for (const auto& n : l.notes) out.push_back(n.start);
    return out;
}

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// The harness word rule: call|answer|ans(?![a-z])|repl|resp|question|echo|reply, case-insensitive.
bool marksAnswer(const std::string& name) {
    const std::string n = lower(name);
    for (const char* w : {"call", "answer", "repl", "resp", "question", "echo", "reply"})
        if (n.find(w) != std::string::npos) return true;
    for (std::size_t p = n.find("ans"); p != std::string::npos; p = n.find("ans", p + 1))
        if (p + 3 >= n.size() || !(n[p + 3] >= 'a' && n[p + 3] <= 'z')) return true;
    return false;
}

std::string strip(const std::string& s) {
    const auto a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    const auto b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

}  // namespace

Unisons unisonsOf(const chart::BuiltSong& delivered, const chart::BuiltSong& grid) {
    Unisons u;
    std::map<std::string, std::vector<long long>> real, written;
    for (const char* c : {"KICK", "BASS", "SYNB"}) {
        real[c] = starts(delivered, c);
        written[c] = starts(grid, c);
    }
    bool aligned = true;
    for (const auto& [c, v] : real) aligned = aligned && v.size() == written[c].size();
    u.pairedByNearest = !aligned;
    std::vector<std::pair<long long, std::string>> marks;
    for (const auto& m : delivered.meta)
        if (m.kind == 6) marks.emplace_back(m.tick, std::string(m.data.begin(), m.data.end()));
    std::stable_sort(marks.begin(), marks.end(), [](const auto& a, const auto& b) { return a < b; });
    std::vector<std::pair<long long, int>> metres;  // tick, bar size in ticks
    for (const auto& m : delivered.meta)
        if (m.kind == 0x58 && m.data.size() >= 2) metres.emplace_back(m.tick, m.data[0] * 1920 / (1 << m.data[1]));
    std::stable_sort(metres.begin(), metres.end());
    auto nearest = [](const std::vector<long long>& v, long long t) {
        long long best = v.front();
        for (auto x : v)
            if (std::llabs(x - t) < std::llabs(best - t)) best = x;
        return best;
    };
    for (std::size_t i = 0; i < marks.size(); ++i) {
        const long long start = marks[i].first, end = i + 1 < marks.size() ? marks[i + 1].first : (1LL << 60);
        std::vector<std::tuple<long long, std::string, std::size_t, std::size_t>> found;
        for (const char* lane : {"BASS", "SYNB"}) {
            const auto& wk = written["KICK"];
            const auto& wl = written[lane];
            for (std::size_t kj = 0; kj < wk.size(); ++kj) {
                if (!(start <= wk[kj] && wk[kj] < end)) continue;
                for (std::size_t bj = 0; bj < wl.size(); ++bj)
                    if (wl[bj] == wk[kj]) {
                        found.emplace_back(wk[kj], lane, kj, bj);
                        break;
                    }
            }
        }
        std::sort(found.begin(), found.end());
        std::set<long long> seen;
        for (const auto& [kt, lane, kj, bj] : found) {
            if (seen.size() == 2) break;
            if (seen.count(kt)) continue;
            seen.insert(kt);
            ++u.expected;
            long long a = 0, c = 0;
            if (aligned) {
                a = real["KICK"][kj];
                c = real[lane][bj];
            } else {
                if (real["KICK"].empty() || real[lane].empty()) continue;
                a = nearest(real["KICK"], kt);
                c = nearest(real[lane], kt);
            }
            UnisonRow r;
            r.section = marks[i].second;
            r.lane = lane;
            r.offsetMs = (secondsAt(delivered, c) - secondsAt(delivered, a)) * 1000.0;
            r.matched = std::fabs(r.offsetMs) <= kUnisonMatchMs;
            u.matched += r.matched;
            int size = 1920;
            for (const auto& [t, sz] : metres)
                if (t <= kt) size = sz;
            char buf[48];
            std::snprintf(buf, sizeof buf, "%lld:%g", (kt - start) / size + 1, static_cast<double>((kt - start) % size) / 120.0 + 1);
            r.at = buf;
            u.rows.push_back(r);
        }
    }
    return u;
}

Json unisonsJson(const Unisons& u) {
    Json o = Json::object();
    o["code"] = "factory.unisons";
    Json rows = Json::array();
    for (const auto& r : u.rows) {
        Json x = Json::object();
        x["section"] = r.section;
        x["at"] = r.at;
        x["lane"] = r.lane;
        x["offset_ms"] = std::round(r.offsetMs * 10.0) / 10.0;
        x["matched"] = r.matched;
        rows.push(x);
    }
    o["rows"] = rows;
    o["matched"] = u.matched;
    o["expected"] = u.expected;
    o["paired_by_nearest"] = u.pairedByNearest;
    o["summary"] = "matched " + std::to_string(u.matched) + " of " + std::to_string(u.expected) + " expected" +
                   (u.pairedByNearest ? " (notes paired by nearest tick: the two builds differ in note count)" : "");
    return o;
}

std::vector<AnswerRow> answersOf(const chart::ChartDocument& doc) {
    std::vector<AnswerRow> out;
    const auto& info = chart::dialectInfo(doc.dialect);
    int bar = 1;
    for (const auto& sec : doc.sections) {
        for (const auto& use : sec.uses) {
            const chart::Pattern* p = doc.pattern(use.pattern);
            if (!p || p->kind == "drums" || !marksAnswer(p->name)) continue;
            AnswerRow r;
            r.lane = p->part;
            for (const auto& l : info.lanes)
                if (l.code == p->part) r.lane = l.trackName;
            r.startBar = bar + use.a;
            r.endBar = bar + use.b;
            const std::string text = use.line >= 1 && static_cast<std::size_t>(use.line) <= doc.lines.size() ? strip(doc.lines[static_cast<std::size_t>(use.line - 1)]) : "";
            r.source = "line " + std::to_string(use.line) + ": " + text;
            out.push_back(r);
        }
        bar += sec.bars;
    }
    return out;
}

Json answersJson(const std::vector<AnswerRow>& rows) {
    Json o = Json::object();
    o["code"] = "factory.answers";
    Json a = Json::array();
    for (const auto& r : rows) {
        Json x = Json::object();
        x["lane"] = r.lane;
        x["start_bar"] = r.startBar;
        x["end_bar"] = r.endBar;
        x["source"] = r.source;
        a.push(x);
    }
    o["rows"] = a;
    return o;
}

Result<BendResult> bendResetOf(const std::vector<std::uint8_t>& bytes) {
    auto f = midi::readSmf(bytes);
    if (!f.ok()) return Result<BendResult>::fail("factory.midi.unreadable", f.error().code + ": " + f.error().message);
    BendResult r;
    for (const auto& tr : f.value().tracks) {
        std::string name;
        std::vector<std::pair<long long, int>> bends;
        for (const auto& e : tr.events) {
            if (e.isMeta() && e.metaType == 3) name.assign(e.data.begin(), e.data.end());
            if (!e.isMeta() && !e.isSysEx() && e.kind() == 0xE0 && e.data.size() == 2)
                bends.emplace_back(e.tick, (e.data[0] | (e.data[1] << 7)) - 8192);
        }
        int b = 0;
        long long bt = -(1LL << 40);
        for (const auto& e : tr.events) {
            if (e.isMeta() || e.isSysEx() || e.data.size() < 2) continue;
            if (e.kind() == 0xE0) {
                b = (e.data[0] | (e.data[1] << 7)) - 8192;
                bt = e.tick;
            } else if (e.kind() == 0x90 && e.data[1]) {
                ++r.notes;
                if (!b) continue;
                const long long t = e.tick;
                const std::pair<long long, int>* nx = nullptr;
                for (const auto& x : bends)
                    if (x.first > t || (x.first == t && x.second == 0)) {
                        nx = &x;
                        break;
                    }
                BendExample ex{name, t, b / 4096.0, t - bt, nx ? nx->first - t : -1, ""};
                if (nx && nx->second == 0 && 0 < nx->first - t && nx->first - t <= kBendLateTicks && t - bt > 0) {
                    ++r.lateReset;
                    ex.kind = "late_reset";
                } else if (!nx || (nx->first - t > kBendLateTicks && t - bt > kBendSetTicks)) {
                    ++r.leftBent;
                    ex.kind = "left_bent";
                } else {
                    ++r.onPurpose;
                }
                if (!ex.kind.empty() && r.examples.size() < 5) r.examples.push_back(ex);
            }
        }
        r.bends += static_cast<int>(bends.size());
    }
    return r;
}

Json bendJson(const BendResult& b) {
    Json o = Json::object();
    o["code"] = "factory.bend_reset";
    o["verdict"] = b.holds() ? "hold" : "pass";
    o["notes"] = b.notes;
    o["bends"] = b.bends;
    o["late_reset"] = b.lateReset;
    o["left_bent"] = b.leftBent;
    o["on_purpose"] = b.onPurpose;
    Json ex = Json::array();
    for (const auto& e : b.examples) {
        Json x = Json::object();
        x["track"] = e.track;
        x["tick"] = static_cast<std::int64_t>(e.tick);
        x["semitones"] = std::round(e.semitones * 100.0) / 100.0;
        x["set_before"] = static_cast<std::int64_t>(e.setBefore);
        x["reset_after"] = static_cast<std::int64_t>(e.resetAfter);
        x["kind"] = e.kind;
        ex.push(x);
    }
    o["examples"] = ex;
    return o;
}

}  // namespace mg::analysis::factory
