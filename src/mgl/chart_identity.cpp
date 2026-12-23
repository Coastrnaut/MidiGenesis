// MG-3607: the identity check of a manual chart edit (include/midigenesis/mgl/chart_identity.h,
// specs/3607-mg-3607-identity-check/spec.md). Plain steps: read both MIDI files into lanes of notes, pair the attacks
// slot by slot, judge each check, then write one JSON report and its text summary.
#include "midigenesis/mgl/chart_identity.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <deque>
#include <map>
#include <set>
#include <sstream>
#include <tuple>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf_canon.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/theory/opened_song.h"

namespace mg::chart {

const std::vector<std::string>& identityChecks() {
    static const std::vector<std::string> k = {"attacks", "denominators", "timing", "anchors", "outside", "controls", "conductor", "harmony"};
    return k;
}

// Owner decision 128: only event identity and the scored denominators block; the rest is reported per phrase.
bool identityCheckBlocks(const std::string& check) { return check == "attacks" || check == "denominators"; }

namespace {

// ---------------- reading ----------------

struct Note {
    int on = 0, off = 0, pitch = 0, vel = 0, ch = 0;
    auto key() const { return std::tie(on, off, pitch, vel, ch); }
    bool operator<(const Note& o) const { return key() < o.key(); }
    bool operator==(const Note& o) const { return key() == o.key(); }
};

struct Lane {
    std::string name;
    std::vector<Note> notes;            // sorted
    std::vector<std::string> controls;  // canonical lines, file order
};

struct Song {
    bool ok = false;
    std::string reason;
    std::vector<Lane> lanes;
    std::vector<std::string> conductor;  // header lines, then "<track>: <meta line>"
    int ppq = 480;
    std::vector<std::pair<int, double>> tempos;  // tick, microseconds per quarter note
    std::vector<int> markers;                     // section marker ticks
    const Lane* lane(const std::string& name) const {
        for (const auto& l : lanes)
            if (l.name == name) return &l;
        return nullptr;
    }
};

bool isControl(const std::string& kind) {
    return kind == "cc" || kind == "bend" || kind == "program" || kind == "pressure" || kind == "poly";
}

// The canonical listing quotes track names ("...", with \\, \" and \xHH escapes); lanes use the plain name.
std::string unquoted(const std::string& q) {
    if (q.size() < 2 || q.front() != '"' || q.back() != '"') return q;
    std::string out;
    for (std::size_t i = 1; i + 1 < q.size(); ++i) {
        if (q[i] != '\\' || i + 2 >= q.size()) {
            out += q[i];
        } else if (q[i + 1] == 'x' && i + 4 < q.size()) {
            out += static_cast<char>(std::stoi(q.substr(i + 2, 2), nullptr, 16));
            i += 3;
        } else {
            out += q[++i];
        }
    }
    return out;
}

Song readSong(const std::vector<std::uint8_t>& smf) {
    Song s;
    const auto c = midi::canon::decodeCanonical(smf);
    s.ok = c.ok;
    s.reason = c.reason;
    if (!c.ok) return s;
    s.conductor = c.header;
    for (const auto& h : c.header) {
        const auto at = h.find(" ppq ");
        if (at != std::string::npos) s.ppq = std::max(1, std::atoi(h.c_str() + at + 5));
    }
    std::map<std::string, int> seen;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const auto& t = c.tracks[ti];
        Lane lane;
        lane.name = t.name.empty() ? "track " + std::to_string(ti) : unquoted(t.name);
        if (const int n = ++seen[lane.name]; n > 1) lane.name += " #" + std::to_string(n);
        std::map<std::pair<int, int>, std::deque<std::pair<int, int>>> open;  // (channel, pitch) -> (onset, loudness)
        for (const auto& e : t.events) {
            std::istringstream in(e);
            long long tick = 0;
            std::string kind;
            in >> tick >> kind;
            if (kind == "on") {
                int ch = 0, p = 0, v = 0;
                in >> ch >> p >> v;
                open[{ch, p}].push_back({static_cast<int>(tick), v});
            } else if (kind == "off") {
                int ch = 0, p = 0;
                in >> ch >> p;
                auto& q = open[{ch, p}];
                if (q.empty()) {
                    lane.controls.push_back(e);  // a stray release is kept as an ordered event
                    continue;
                }
                lane.notes.push_back({q.front().first, static_cast<int>(tick), p, q.front().second, ch});
                q.pop_front();
            } else if (isControl(kind)) {
                lane.controls.push_back(e);
            } else {
                s.conductor.push_back(lane.name + ": " + e);
                if (kind == "tempo") {
                    double us = 0;
                    in >> us;
                    s.tempos.push_back({static_cast<int>(tick), us});
                } else if (kind == "marker") {
                    s.markers.push_back(static_cast<int>(tick));
                }
            }
        }
        for (const auto& [chp, q] : open)  // never released: release -1
            for (const auto& [on, v] : q) lane.notes.push_back({on, -1, chp.second, v, chp.first});
        std::sort(lane.notes.begin(), lane.notes.end());
        s.lanes.push_back(std::move(lane));
    }
    return s;
}

// ---------------- pairing (FR-2) ----------------

struct Pairing {
    std::vector<std::pair<Note, Note>> pairs;  // parent, candidate
    std::vector<Note> removed, added;           // parent attacks without a partner, candidate attacks without one
};

void pairSlot(const std::vector<Note>& p, const std::vector<Note>& c, Pairing& out) {
    std::vector<bool> up(p.size()), uc(c.size());
    auto pass = [&](auto same) {
        for (std::size_t i = 0; i < p.size(); ++i) {
            if (up[i]) continue;
            for (std::size_t j = 0; j < c.size(); ++j)
                if (!uc[j] && same(p[i], c[j])) {
                    up[i] = uc[j] = true;
                    out.pairs.push_back({p[i], c[j]});
                    break;
                }
        }
    };
    pass([](const Note& a, const Note& b) { return a == b; });
    pass([](const Note& a, const Note& b) { return a.pitch == b.pitch; });
    pass([](const Note&, const Note&) { return true; });  // the rest in rising pitch order
    for (std::size_t i = 0; i < p.size(); ++i)
        if (!up[i]) out.removed.push_back(p[i]);
    for (std::size_t j = 0; j < c.size(); ++j)
        if (!uc[j]) out.added.push_back(c[j]);
}

// nudgeWindow > 0 (decision 114): a parent attack left without a partner may pair with a candidate attack of the same
// pitch and channel whose onset is at most nudgeWindow ticks away (nearest first, then earliest). The pair is judged by
// the onset-nudge rules; it is the same attack, not an added and a removed one.
Pairing pairLane(const std::vector<Note>& p, const std::vector<Note>& c, int nudgeWindow = 0) {
    std::map<std::pair<int, int>, std::pair<std::vector<Note>, std::vector<Note>>> slots;
    for (const auto& n : p) slots[{n.on, n.off}].first.push_back(n);
    for (const auto& n : c) slots[{n.on, n.off}].second.push_back(n);
    Pairing out;
    for (const auto& [slot, two] : slots) pairSlot(two.first, two.second, out);
    std::sort(out.removed.begin(), out.removed.end());
    std::sort(out.added.begin(), out.added.end());
    if (nudgeWindow > 0 && !out.removed.empty() && !out.added.empty()) {
        std::vector<bool> used(out.added.size());
        std::vector<Note> left;
        for (const auto& r : out.removed) {
            int best = -1;
            for (std::size_t j = 0; j < out.added.size(); ++j) {
                const Note& a = out.added[j];
                if (used[j] || a.pitch != r.pitch || a.ch != r.ch || std::abs(a.on - r.on) > nudgeWindow) continue;
                if (best < 0 || std::abs(a.on - r.on) < std::abs(out.added[static_cast<std::size_t>(best)].on - r.on)) best = static_cast<int>(j);
            }
            if (best < 0) {
                left.push_back(r);
                continue;
            }
            used[static_cast<std::size_t>(best)] = true;
            out.pairs.push_back({r, out.added[static_cast<std::size_t>(best)]});
        }
        std::vector<Note> rest;
        for (std::size_t j = 0; j < out.added.size(); ++j)
            if (!used[j]) rest.push_back(out.added[j]);
        out.removed = std::move(left);
        out.added = std::move(rest);
    }
    // Owner decision 128: pitch, timing and length may change together. When the lane keeps its attack count, the
    // remaining attacks pair in onset order (event identity); the timing and pitch rules then only report them.
    const bool duplicates = std::any_of(out.added.begin(), out.added.end(), [&](const Note& a) {
        return std::any_of(out.pairs.begin(), out.pairs.end(), [&](const auto& pc) { return pc.second.on == a.on && pc.second.off == a.off; });
    });  // an added attack doubling a kept one is a substitution, not a moved event
    if (!out.removed.empty() && out.removed.size() == out.added.size() && !duplicates) {
        for (std::size_t k = 0; k < out.removed.size(); ++k) out.pairs.push_back({out.removed[k], out.added[k]});
        out.removed.clear();
        out.added.clear();
    }
    std::sort(out.pairs.begin(), out.pairs.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
    return out;
}

bool sameFields(const Note& a, const Note& b) { return a.pitch == b.pitch && a.vel == b.vel && a.ch == b.ch; }

// Milliseconds from tick a to tick b (signed) through the tempo map; 500000 us per quarter before the first tempo.
double msBetween(const std::vector<std::pair<int, double>>& tempos, int ppq, int a, int b) {
    const int sign = b >= a ? 1 : -1;
    const int lo = std::min(a, b), hi = std::max(a, b);
    double us = 0, tempo = 500000;
    int at = lo;
    for (const auto& [tick, t] : tempos) {
        if (tick <= lo) {
            tempo = t;
            continue;
        }
        if (tick >= hi) break;
        us += (tick - at) * tempo / ppq;
        at = tick;
        tempo = t;
    }
    us += (hi - at) * tempo / ppq;
    return sign * us / 1000.0;
}

// Decision 114: the beat slot of a tick is its nearest-beat bucket, a beat being one quarter note: floor((t + ppq/2) / ppq).
int beatSlot(int tick, int ppq) { return (tick + ppq / 2) / ppq; }

// ---------------- verdict records ----------------

int rank(const std::string& status) { return status == "fail" ? 2 : status == "unknown" ? 1 : 0; }
std::string worst(const std::string& a, const std::string& b) { return rank(a) >= rank(b) ? a : b; }

Json noteJson(const Note& n) {
    return JsonObject{{"on", n.on}, {"off", n.off}, {"pitch", n.pitch}, {"velocity", n.vel}, {"channel", n.ch}};
}
std::string noteText(const Json& n) {
    if (n.isString()) return n.asString();
    if (!n.isObject()) return "none";
    return "on " + std::to_string(n["on"].asInt()) + " off " + std::to_string(n["off"].asInt()) + " pitch " +
           std::to_string(n["pitch"].asInt()) + " vel " + std::to_string(n["velocity"].asInt()) + " ch " +
           std::to_string(n["channel"].asInt());
}

struct Failure {
    std::string check, lane, phrase, kind;
    int tick = 0;
    Json before, after;
    Json chord{};
    Json extra{};  // decision 112: occurrence, expected_interval, actual_interval
    Json json() const {
        Json j = JsonObject{{"check", check}, {"lane", lane}, {"tick", tick}, {"kind", kind}, {"before", before}, {"after", after}};
        if (!phrase.empty()) j["phrase"] = phrase;
        if (!chord.isNull()) j["chord"] = chord;
        if (extra.isObject())
            for (const auto& [k, v] : extra.asObject()) j[k] = v;
        return j;
    }
};
const Failure* earliest(const std::vector<Failure>& fs) {
    const Failure* best = nullptr;
    const auto& order = identityChecks();
    auto idx = [&](const std::string& c) { return std::find(order.begin(), order.end(), c) - order.begin(); };
    for (const auto& f : fs)
        if (!best || std::make_tuple(f.tick, idx(f.check), f.lane) < std::make_tuple(best->tick, idx(best->check), best->lane))
            best = &f;
    return best;
}

bool sameTimes(const Note& a, const Note& b) { return a.on == b.on && a.off == b.off && a.pitch == b.pitch; }

// FR-3: the first difference of a lane (or of a phrase span), from its unpaired attacks.
std::optional<Failure> classify(const Pairing& pr, const std::string& lane,
                                const std::map<std::string, Pairing>& all) {
    const auto& r = pr.removed;
    const auto& a = pr.added;
    if (r.empty() && a.empty()) return std::nullopt;
    auto elsewhere = [&](const Note& n, bool inAdded) {
        for (const auto& [name, other] : all) {
            if (name == lane) continue;
            for (const auto& m : inAdded ? other.added : other.removed)
                if (sameTimes(n, m)) return true;
        }
        return false;
    };
    Failure f;
    f.check = "attacks";
    f.lane = lane;
    if (a.empty()) {
        f.kind = elsewhere(r[0], true) ? "lane_reassigned" : "attack_deleted";
        f.tick = r[0].on;
        f.before = noteJson(r[0]);
        return f;
    }
    if (r.empty()) {
        f.kind = elsewhere(a[0], false) ? "lane_reassigned" : "attack_added";
        f.tick = a[0].on;
        f.after = noteJson(a[0]);
        return f;
    }
    for (const auto& x : r)  // one attack became two
        for (const auto& b1 : a)
            for (const auto& b2 : a)
                if (&b1 != &b2 && b1.on == x.on && b2.off == x.off && b1.off <= b2.on) {
                    f.kind = "attack_split";
                    f.tick = x.on;
                    f.before = noteJson(x);
                    f.after = noteJson(b1);
                    return f;
                }
    for (const auto& x : a)  // two attacks became one
        for (const auto& b1 : r)
            for (const auto& b2 : r)
                if (&b1 != &b2 && b1.on == x.on && b2.off == x.off && b1.off <= b2.on) {
                    f.kind = "attack_merged";
                    f.tick = x.on;
                    f.before = noteJson(b1);
                    f.after = noteJson(x);
                    return f;
                }
    const Note& x = r[0];
    const Note& y = a[0];
    f.tick = std::min(x.on, y.on);
    f.before = noteJson(x);
    f.after = noteJson(y);
    if (r.size() != a.size()) f.kind = a.size() > r.size() ? "attack_added" : "attack_deleted";
    else if (elsewhere(x, true)) f.kind = "lane_reassigned";
    else if (std::any_of(pr.pairs.begin(), pr.pairs.end(), [&](const auto& pc) { return pc.first.on == y.on && pc.first.off == y.off; }))
        f.kind = "substitution";  // the new attack doubles one that is still there: one removed, another duplicated
    else if (x.on == y.on) f.kind = "release_shift", f.check = "timing";
    else if (x.off == y.off || x.off - x.on == y.off - y.on) f.kind = "onset_shift", f.check = "timing";
    else f.kind = "substitution";
    return f;
}

Pairing restrict(const Pairing& pr, int start, int end) {
    Pairing out;
    auto in = [&](const Note& n) { return n.on >= start && n.on < end; };
    for (const auto& pc : pr.pairs)
        if (in(pc.first)) out.pairs.push_back(pc);
    for (const auto& n : pr.removed)
        if (in(n)) out.removed.push_back(n);
    for (const auto& n : pr.added)
        if (in(n)) out.added.push_back(n);
    return out;
}

std::string listingSha(const std::vector<Note>& notes) {
    std::string text;
    for (const auto& n : notes)
        text += std::to_string(n.on) + " " + std::to_string(n.off) + " " + std::to_string(n.pitch) + " " + std::to_string(n.vel) +
                " " + std::to_string(n.ch) + "\n";
    return sha256Hex(text);
}

int lineTick(const std::string& line) {
    std::istringstream in(line);
    long long t = 0;
    in >> t;
    return static_cast<int>(t);
}

// The first difference of two ordered lists of lines, or nothing.
std::optional<Failure> firstLineDiff(const std::vector<std::string>& p, const std::vector<std::string>& c, const std::string& check,
                                     const std::string& lane, bool conductor) {
    const std::size_t n = std::max(p.size(), c.size());
    for (std::size_t i = 0; i < n; ++i) {
        const bool hp = i < p.size(), hc = i < c.size();
        if (hp && hc && p[i] == c[i]) continue;
        Failure f;
        f.check = check;
        f.lane = lane;
        f.kind = conductor ? "conductor_changed" : "control_changed";
        const std::string& any = hp ? p[i] : c[i];
        const auto colon = any.find(": ");
        f.tick = conductor ? (colon == std::string::npos ? 0 : lineTick(any.substr(colon + 2))) : lineTick(any);
        f.before = hp ? Json(p[i]) : Json();
        f.after = hc ? Json(c[i]) : Json();
        return f;
    }
    return std::nullopt;
}

// ---------------- anchors ----------------

const std::set<std::string>& anchorKinds() {
    static const std::set<std::string> k = {"motif_head", "entry", "exit", "unison", "kick_bass", "handoff"};
    return k;
}
// Decision 114: the largest onset nudge outside hook and answer phrases.
constexpr double kNudgeMs = 15.0;

// Decision 112: notes of another lane count as a doubling of a hook note when they sound an octave or unison away and
// start within this many ticks of it (the builders' timing looseness is at most 3 ticks per lane).
constexpr int kDoublingWindow = 12;

bool twoEvents(const std::string& kind) { return kind == "unison" || kind == "kick_bass" || kind == "handoff"; }

Result<int> intField(const Json& o, const char* key, const std::string& where) {
    if (!o[key].isInt()) return Result<int>::fail("chart.identity.anchors", where + "." + key + " must be a whole number");
    const auto v = o[key].asInt();
    if (v < 0 || v > 2147483647) return Result<int>::fail("chart.identity.anchors", where + "." + key + " is out of range");
    return static_cast<int>(v);
}

Status onlyKeys(const Json& o, std::initializer_list<const char*> keys, const std::string& where) {
    for (const auto& [k, v] : o.asObject())
        if (std::none_of(keys.begin(), keys.end(), [&](const char* x) { return k == x; }))
            return Status::fail("chart.identity.anchors", where + " has an unknown key '" + k + "'");
    return okStatus();
}

}  // namespace

Result<IdentityAnchors> identityAnchorsFromJson(const Json& j) {
    using R = Result<IdentityAnchors>;
    auto bad = [](const std::string& m) { return R::fail("chart.identity.anchors", m); };
    if (!j.isObject()) return bad("the anchors file must be a JSON object");
    if (auto st = onlyKeys(j, {"schema", "dialect", "required", "phrases", "lead", "backing_repitch", "harmony", "onset_nudge", "riffs"}, "the anchors file"); !st.ok())
        return R(st.error());
    if (j["schema"].asString() != kIdentityAnchorsSchema) return bad(std::string("schema must be ") + kIdentityAnchorsSchema);
    IdentityAnchors a;
    a.raw = j;
    if (j.contains("dialect")) {
        a.dialect = dialectFromName(j["dialect"].asString());
        if (!a.dialect || !j["dialect"].isString()) return bad("dialect is funk or industrial");
    }
    if (j.contains("required")) {
        if (!j["required"].isArray()) return bad("required must be a list of check names");
        for (const auto& r : j["required"].asArray()) {
            if (!r.isString() || r.asString().empty()) return bad("required holds check names (text)");
            if (std::find(a.required.begin(), a.required.end(), r.asString()) == a.required.end()) a.required.push_back(r.asString());
        }
    }
    if (a.required.empty()) a.required = {"attacks", "denominators"};
    if (j.contains("lead")) {
        if (!j["lead"].isString() || j["lead"].asString().empty()) return bad("lead must be a lane name");
        a.lead = j["lead"].asString();
    }
    if (j.contains("backing_repitch")) {
        if (!j["backing_repitch"].isBool()) return bad("backing_repitch is true or false");
        a.backingRepitch = j["backing_repitch"].asBool();
    }
    if (j.contains("onset_nudge")) {
        if (!j["onset_nudge"].isBool()) return bad("onset_nudge is true or false");
        a.onsetNudge = j["onset_nudge"].asBool();
    }
    if (j.contains("riffs")) {
        if (!j["riffs"].isArray()) return bad("riffs must be a list");
        std::vector<IdentityRiff> riffs;
        std::set<std::string> riffIds;
        for (std::size_t i = 0; i < j["riffs"].size(); ++i) {
            const Json& r = j["riffs"].asArray()[i];
            const std::string where = "riffs[" + std::to_string(i) + "]";
            if (!r.isObject()) return bad(where + " must be an object");
            if (auto st = onlyKeys(r, {"id", "lane", "occurrences"}, where); !st.ok()) return R(st.error());
            IdentityRiff rf;
            rf.id = r["id"].asString();
            rf.lane = r["lane"].asString();
            if (!r["id"].isString() || rf.id.empty() || !riffIds.insert(rf.id).second) return bad(where + ".id must be unique non-empty text");
            if (!r["lane"].isString() || rf.lane.empty()) return bad(where + ".lane must be non-empty text");
            if (!r["occurrences"].isArray() || r["occurrences"].size() == 0) return bad(where + ".occurrences must be a non-empty list");
            for (std::size_t k = 0; k < r["occurrences"].size(); ++k) {
                const Json& o = r["occurrences"].asArray()[k];
                const std::string at = where + ".occurrences[" + std::to_string(k) + "]";
                if (!o.isObject()) return bad(at + " must be an object");
                if (auto st = onlyKeys(o, {"start", "end"}, at); !st.ok()) return R(st.error());
                auto s0 = intField(o, "start", at);
                auto e0 = intField(o, "end", at);
                if (!s0.ok()) return R(s0.error());
                if (!e0.ok()) return R(e0.error());
                if (e0.value() <= s0.value()) return bad(at + ".end must be after start");
                rf.occurrences.push_back({s0.value(), e0.value()});
            }
            riffs.push_back(std::move(rf));
        }
        a.riffs = std::move(riffs);
    }
    if (a.backingRepitch && a.lead.empty()) return bad("backing_repitch needs the lead lane (lead)");
    if (j.contains("harmony")) {
        const Json& h = j["harmony"];
        if (!h.isObject()) return bad("harmony must be an object");
        if (auto st = onlyKeys(h, {"scale", "chords"}, "harmony"); !st.ok()) return R(st.error());
        auto pcs = [](const Json& list, std::vector<int>& out) {
            if (!list.isArray() || list.size() == 0 || list.size() > 12) return false;
            for (const auto& x : list.asArray()) {
                if (!x.isInt() || x.asInt() < 0 || x.asInt() > 11) return false;
                out.push_back(static_cast<int>(x.asInt()));
            }
            return true;
        };
        IdentityHarmony hm;
        if (!pcs(h["scale"], hm.scale)) return bad("harmony.scale is a list of 1-12 pitch classes 0-11 (C = 0)");
        if (!h["chords"].isArray()) return bad("harmony.chords must be a list");
        for (std::size_t i = 0; i < h["chords"].size(); ++i) {
            const Json& c = h["chords"].asArray()[i];
            const std::string where = "harmony.chords[" + std::to_string(i) + "]";
            if (!c.isObject()) return bad(where + " must be an object");
            if (auto st = onlyKeys(c, {"name", "start", "end", "tones"}, where); !st.ok()) return R(st.error());
            IdentityChord ch;
            ch.name = c["name"].asString();
            auto s0 = intField(c, "start", where);
            auto e0 = intField(c, "end", where);
            if (!s0.ok()) return R(s0.error());
            if (!e0.ok()) return R(e0.error());
            ch.start = s0.value();
            ch.end = e0.value();
            if (ch.end <= ch.start) return bad(where + ".end must be after start");
            if (!pcs(c["tones"], ch.tones)) return bad(where + ".tones is a list of 1-12 pitch classes 0-11");
            hm.chords.push_back(std::move(ch));
        }
        a.harmony = std::move(hm);
    }
    if (!j["phrases"].isArray()) return bad("phrases must be a list");
    std::set<std::string> ids;
    for (std::size_t i = 0; i < j["phrases"].size(); ++i) {
        const Json& p = j["phrases"].asArray()[i];
        const std::string where = "phrases[" + std::to_string(i) + "]";
        if (!p.isObject()) return bad(where + " must be an object");
        if (auto st = onlyKeys(p, {"id", "lane", "start", "end", "fields", "link", "anchors", "role", "doubles"}, where); !st.ok()) return R(st.error());
        IdentityPhrase ph;
        ph.id = p["id"].asString();
        ph.lane = p["lane"].asString();
        if (!p["id"].isString() || ph.id.empty()) return bad(where + ".id must be non-empty text");
        if (!ids.insert(ph.id).second) return bad(where + ".id '" + ph.id + "' is used twice");
        if (!p["lane"].isString() || ph.lane.empty()) return bad(where + ".lane must be non-empty text");
        auto s = intField(p, "start", where);
        auto e = intField(p, "end", where);
        if (!s.ok()) return R(s.error());
        if (!e.ok()) return R(e.error());
        ph.start = s.value();
        ph.end = e.value();
        if (ph.end <= ph.start) return bad(where + ".end must be after start");
        if (p.contains("link")) {
            if (!p["link"].isString() || p["link"].asString().empty()) return bad(where + ".link must be non-empty text");
            ph.link = p["link"].asString();
        }
        if (p.contains("role")) {
            ph.role = p["role"].asString();
            if (!p["role"].isString() || (ph.role != "hook" && ph.role != "answer" && ph.role != "quote" && ph.role != "doubling"))
                return bad(where + ".role is hook, answer, quote or doubling");
        }
        if (p.contains("doubles")) {
            if (!p["doubles"].isString() || p["doubles"].asString().empty()) return bad(where + ".doubles must be non-empty text");
            ph.doubles = p["doubles"].asString();
        }
        if ((ph.role == "doubling") != !ph.doubles.empty()) return bad(where + ": role doubling needs doubles, and only it");
        if (p.contains("fields")) {
            if (!p["fields"].isArray()) return bad(where + ".fields must be a list");
            ph.pitch = false;
            for (const auto& f : p["fields"].asArray()) {
                if (f.asString() == "pitch" && f.isString()) ph.pitch = true;
                else if (f.asString() == "velocity" && f.isString()) ph.velocity = true;
                else return bad(where + ".fields holds pitch or velocity");
            }
        }
        if (p.contains("anchors") && !p["anchors"].isArray()) return bad(where + ".anchors must be a list");
        if (p.contains("anchors"))
            for (std::size_t k = 0; k < p["anchors"].size(); ++k) {
                const Json& x = p["anchors"].asArray()[k];
                const std::string at = where + ".anchors[" + std::to_string(k) + "]";
                if (!x.isObject()) return bad(at + " must be an object");
                if (auto st = onlyKeys(x, {"kind", "lane", "tick", "pitch", "with_lane", "with_tick", "with_pitch"}, at); !st.ok())
                    return R(st.error());
                IdentityAnchor an;
                if (!x["kind"].isString() || x["kind"].asString().empty()) return bad(at + ".kind must be non-empty text");
                an.kind = x["kind"].asString();  // an unknown kind is judged unknown, never refused here
                if (x.contains("lane") && (!x["lane"].isString() || x["lane"].asString().empty())) return bad(at + ".lane must be non-empty text");
                an.lane = x["lane"].asString();
                auto t = intField(x, "tick", at);
                if (!t.ok()) return R(t.error());
                an.tick = t.value();
                for (const char* key : {"pitch", "with_pitch"}) {
                    if (!x.contains(key)) continue;
                    if (!x[key].isInt() || x[key].asInt() < 0 || x[key].asInt() > 127) return bad(at + "." + key + " is a MIDI pitch 0-127");
                    (std::string(key) == "pitch" ? an.pitch : an.withPitch) = static_cast<int>(x[key].asInt());
                }
                if (x.contains("with_tick")) {
                    auto wt = intField(x, "with_tick", at);
                    if (!wt.ok()) return R(wt.error());
                    an.withTick = wt.value();
                }
                if (x.contains("with_lane") && (!x["with_lane"].isString() || x["with_lane"].asString().empty()))
                    return bad(at + ".with_lane must be non-empty text");
                an.withLane = x["with_lane"].asString();
                if (twoEvents(an.kind) && an.withLane.empty()) return bad(at + " (" + an.kind + ") needs with_lane");
                ph.anchors.push_back(std::move(an));
            }
        a.phrases.push_back(std::move(ph));
    }
    return a;
}

Result<std::vector<std::uint8_t>> identityMidiOfChart(std::string_view text, Dialect dialect, std::vector<std::string>* warnings) {
    using R = Result<std::vector<std::uint8_t>>;
    auto built = compileChart(text, dialect);
    if (!built.ok()) return R::fail("chart.identity.chart", built.error().message);
    for (const auto& problem : built.value().doc.problems)
        if (problem.severity == Severity::Error) return R::fail("chart.identity.chart", problem.text());
    if (warnings) *warnings = filledRowWarnings(built.value().doc);
    return std::move(built).take().smf;
}

int identityExitCode(const Json& report) {
    const auto s = report["status"].asString();
    return s == "pass" ? 0 : s == "fail" ? 5 : 7;
}

namespace {

struct AnchorEval {
    Json json;
    std::string status = "pass";
    std::optional<Failure> failure;
};

std::string textSummary(const Json& r) {
    std::ostringstream o;
    std::string up = r["status"].asString();
    std::transform(up.begin(), up.end(), up.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    o << "chart identity: " << up << "\n";
    if (r["first_failure"].isObject() && r["first_failure"].size() > 0) {
        const Json& f = r["first_failure"];
        o << "first failure: " << f["check"].asString() << ", lane \"" << f["lane"].asString() << "\"";
        if (f.contains("phrase")) o << ", phrase " << f["phrase"].asString();
        o << ", tick " << f["tick"].asInt() << ": " << f["kind"].asString() << " (before: " << noteText(f["before"])
          << "; after: " << noteText(f["after"]) << ")\n";
    }
    o << "checks:";
    for (const auto& c : r["checks"].asArray())
        o << " " << c["name"].asString() << " " << c["status"].asString() << (c["required"].asBool() ? "" : c["blocks"].asBool() ? " (not required)" : " (report only)") << ";";
    o << "\n";
    for (const auto& l : r["lanes"].asArray())
        o << "  lane \"" << l["lane"].asString() << "\": " << l["status"].asString() << ", attacks " << l["parent_attacks"].asInt() << "/"
          << l["candidate_attacks"].asInt() << ", pitch changes " << l["pitch_changes"].asInt() << ", velocity changes "
          << l["velocity_changes"].asInt() << "\n";
    for (const auto& p : r["phrases"].asArray()) {
        o << "  phrase " << p["id"].asString() << " (" << p["lane"].asString() << " " << p["start"].asInt() << "-" << p["end"].asInt()
          << "): " << p["status"].asString() << ", attacks " << p["parent_attacks"].asInt() << "/" << p["candidate_attacks"].asInt()
          << ", anchors " << p["anchors"].size() << ", pitch changes " << p["pitch_changes"].asInt() << "\n";
    }
    for (const auto& g : r["links"].asArray()) {
        o << "  link " << g["link"].asString() << ": " << g["status"].asString() << " (";
        bool first = true;
        for (const auto& m : g["members"].asArray()) {
            o << (first ? "" : ", ") << m["id"].asString() << " " << m["status"].asString();
            first = false;
        }
        o << ")\n";
    }
    for (const auto& u : r["unknown"].asArray()) o << "  unknown: " << u.asString() << "\n";
    return o.str();
}

}  // namespace

Json checkIdentity(const IdentityInput& parentIn, const IdentityInput& candidateIn, const IdentityAnchors& anchors,
                   std::optional<Dialect> dialect) {
    if (!dialect) dialect = anchors.dialect;
    const Song P = readSong(parentIn.smf);
    const Song C = readSong(candidateIn.smf);
    Json report = Json::object();
    report["schema"] = kIdentitySchema;
    report["rules"] = kIdentityRules;
    report["timing"] = kTimingRules;
    auto inputJson = [](const IdentityInput& in, const Song& s) {
        Json j = JsonObject{{"kind", in.kind}, {"source_sha256", in.sourceSha256}, {"midi_sha256", sha256Hex(in.smf)}, {"readable", s.ok}};
        if (!in.warnings.empty()) {
            Json list = Json::array();
            for (const auto& w : in.warnings) list.push(Json(w));
            j["warnings"] = std::move(list);
        }
        return j;
    };
    report["parent"] = inputJson(parentIn, P);
    report["candidate"] = inputJson(candidateIn, C);
    report["anchors_sha256"] = sha256Hex(anchors.raw.dump());
    Json unknownList = Json::array();
    std::map<std::string, std::string> checkStatus;
    for (const auto& c : identityChecks()) checkStatus[c] = "pass";
    std::vector<Failure> failures;

    if (!P.ok || !C.ok) {
        for (auto& [c, s] : checkStatus) s = "unknown";
        if (!P.ok) unknownList.push("parent.unreadable: " + P.reason);
        if (!C.ok) unknownList.push("candidate.unreadable: " + C.reason);
    }

    // Lane names: parent order, then candidate-only lanes; lanes with nothing on either side are left out.
    std::vector<std::string> names;
    for (const auto* s : {&P, &C})
        for (const auto& l : s->lanes)
            if ((!l.notes.empty() || !l.controls.empty()) && std::find(names.begin(), names.end(), l.name) == names.end())
                names.push_back(l.name);
    static const Lane kEmpty;
    auto laneOf = [&](const Song& s, const std::string& n) -> const Lane& {
        const Lane* l = s.lane(n);
        return l ? *l : kEmpty;
    };
    auto resolve = [&](const std::string& ref) -> std::string {
        for (const auto* s : {&P, &C})
            if (s->lane(ref)) return ref;
        if (dialect)
            if (const LaneInfo* info = dialectInfo(*dialect).lane(ref)) return info->trackName;
        return {};
    };

    std::map<std::string, Pairing> pairings;
    const int nudgeWindow = anchors.onsetNudge ? P.ppq : 0;  // a nudge pairs within one beat; the rules then judge it
    for (const auto& n : names) pairings[n] = pairLane(laneOf(P, n).notes, laneOf(C, n).notes, nudgeWindow);

    // Phrases with their resolved lanes.
    struct PhraseRef {
        const IdentityPhrase* ph;
        std::string lane;
    };
    std::vector<PhraseRef> phrases;
    for (const auto& ph : anchors.phrases) phrases.push_back({&ph, resolve(ph.lane)});

    // Anchors: resolve each one to its protected parent attacks (FR-5).
    struct Resolved {
        std::string lane1, lane2, problem;
        std::vector<Note> first, second;
    };
    auto resolveAnchor = [&](const PhraseRef& pr, const IdentityAnchor& an) {
        Resolved r;
        if (!anchorKinds().count(an.kind)) {
            r.problem = "anchor.kind_unknown";
            return r;
        }
        r.lane1 = an.lane.empty() ? pr.lane : resolve(an.lane);
        if (r.lane1.empty()) {
            r.problem = "anchor.lane_unresolved";
            return r;
        }
        auto at = [&](const std::string& lane, int tick, std::optional<int> pitch) {
            std::vector<Note> out;
            for (const auto& n : laneOf(P, lane).notes)
                if (n.on == tick && (!pitch || n.pitch == *pitch)) out.push_back(n);
            return out;
        };
        r.first = at(r.lane1, an.tick, an.pitch);
        if (r.first.empty()) {
            r.problem = "anchor.unresolved";
            return r;
        }
        if (twoEvents(an.kind)) {
            r.lane2 = resolve(an.withLane);
            if (r.lane2.empty()) {
                r.problem = "anchor.lane_unresolved";
                return r;
            }
            r.second = at(r.lane2, an.withTick.value_or(an.tick), an.withPitch);
            if (r.second.empty()) {
                r.problem = "anchor.unresolved";
                return r;
            }
        }
        if ((an.kind == "entry" || an.kind == "exit") && r.lane1 == pr.lane) {
            int lo = -1, hi = -1;
            for (const auto& n : laneOf(P, pr.lane).notes)
                if (n.on >= pr.ph->start && n.on < pr.ph->end) {
                    if (lo < 0) lo = n.on;
                    hi = n.on;
                }
            if (an.kind == "entry" && an.tick != lo) r.problem = "anchor.not_entry";
            if (an.kind == "exit" && an.tick != hi) r.problem = "anchor.not_exit";
        }
        return r;
    };
    // The candidate partner of a parent attack ("nothing" when it lost its slot).
    auto partner = [&](const std::string& lane, const Note& n) -> std::optional<Note> {
        const auto it = pairings.find(lane);
        if (it == pairings.end()) return std::nullopt;
        for (const auto& [p, c] : it->second.pairs)
            if (p == n) return c;
        return std::nullopt;
    };
    // Every protected parent attack (lane, note): the union over all phrases.
    std::set<std::pair<std::string, Note>> protectedNotes;
    std::vector<std::vector<Resolved>> resolved(phrases.size());
    for (std::size_t i = 0; i < phrases.size(); ++i)
        for (const auto& an : phrases[i].ph->anchors) {
            resolved[i].push_back(phrases[i].lane.empty() && an.lane.empty() ? Resolved{{}, {}, "anchor.lane_unresolved", {}, {}}
                                                                              : resolveAnchor(phrases[i], an));
            const auto& r = resolved[i].back();
            if (!r.problem.empty()) continue;
            for (const auto& n : r.first) protectedNotes.insert({r.lane1, n});
            for (const auto& n : r.second) protectedNotes.insert({r.lane2, n});
        }

    // Owner decision 111: backing re-pitches need the lead lane, the key and the chords; missing data is unknown.
    const std::string leadLane = anchors.lead.empty() ? std::string() : resolve(anchors.lead);
    if (anchors.backingRepitch && (!anchors.harmony || leadLane.empty())) {
        checkStatus["harmony"] = "unknown";
        unknownList.push(leadLane.empty() ? "harmony: the lead lane '" + anchors.lead + "' is not in either file"
                                          : std::string("harmony: backing_repitch needs harmony (scale and chords)"));
    }

    // ---- lanes ----
    Json lanesJson = Json::array();
    std::map<std::string, std::vector<Failure>> fieldFailures;  // lane -> outside/field failures with the pair's onset
    for (const auto& name : names) {
        const Lane& pl = laneOf(P, name);
        const Lane& cl = laneOf(C, name);
        const Pairing& pr = pairings[name];
        std::vector<const IdentityPhrase*> covering;
        for (const auto& ref : phrases)
            if (ref.lane == name) covering.push_back(ref.ph);
        auto inSpan = [&](int on) {
            return std::any_of(covering.begin(), covering.end(), [&](const IdentityPhrase* p) { return on >= p->start && on < p->end; });
        };
        std::string attacks = "pass", timing = "pass", outside = "pass", controls = "pass", harmony = "pass";
        int backingRepitches = 0;
        std::vector<Failure> laneFails;
        if (auto f = classify(pr, name, pairings)) {
            (f->check == "timing" ? timing : attacks) = "fail";
            if (pl.notes.size() != cl.notes.size()) attacks = "fail";
            laneFails.push_back(*f);
            if (attacks == "fail" && f->check == "timing") {
                Failure g = *f;
                g.check = "attacks";
                laneFails.push_back(g);
            }
        }
        int pitchChanges = 0, velChanges = 0;
        for (const auto& [p, c] : pr.pairs) {
            if (sameFields(p, c)) continue;  // timing of a nudged pair is judged below
            pitchChanges += p.pitch != c.pitch;
            velChanges += p.vel != c.vel;
            if (protectedNotes.count({name, p})) continue;  // judged by its anchor
            bool okP = true, okV = true, cov = false;
            for (const auto* ph : covering)
                if (p.on >= ph->start && p.on < ph->end) {
                    cov = true;
                    okP = okP && ph->pitch;
                    okV = okV && ph->velocity;
                }
            if (cov && p.ch == c.ch && (p.pitch == c.pitch || okP) && (p.vel == c.vel || okV)) continue;
            // Owner decision 111: a backing note may move a half step when the new pitch is in key and a chord tone.
            if (anchors.backingRepitch && name != leadLane && p.ch != 9 && p.ch == c.ch && p.vel == c.vel && p.pitch != c.pitch) {
                ++backingRepitches;
                if (!anchors.harmony || leadLane.empty()) {
                    harmony = worst(harmony, "unknown");
                    continue;
                }
                const IdentityChord* chord = nullptr;
                for (const auto& ch : anchors.harmony->chords)
                    if (p.on >= ch.start && p.on < ch.end) {
                        chord = &ch;
                        break;
                    }
                if (!chord) {
                    harmony = worst(harmony, "unknown");
                    unknownList.push("harmony: no chord covers lane '" + name + "' tick " + std::to_string(p.on));
                    continue;
                }
                if (anchors.riffs && std::abs(c.pitch - p.pitch) % 12 == 0 &&
                    std::any_of(anchors.riffs->begin(), anchors.riffs->end(), [&](const IdentityRiff& rf) {
                        return resolve(rf.lane) == name && std::any_of(rf.occurrences.begin(), rf.occurrences.end(),
                                                                         [&](const auto& o) { return p.on >= o.first && p.on < o.second; });
                    }))
                    continue;  // an octave move in a riff: the riff check fails it as riff_octave_changed
                const int pc = ((c.pitch % 12) + 12) % 12;
                auto has = [&](const std::vector<int>& v) { return std::find(v.begin(), v.end(), pc) != v.end(); };
                Failure h{"harmony", name, "", "", p.on, noteJson(p), noteJson(c)};
                if (std::abs(c.pitch - p.pitch) > 1) h.kind = "repitch_too_far";
                else if (!has(anchors.harmony->scale)) h.kind = "repitch_out_of_key";
                else if (!has(chord->tones)) h.kind = "repitch_against_chord";
                else continue;  // authorised
                Json tones = Json::array();
                for (int t : chord->tones) tones.push(t);
                h.chord = JsonObject{{"name", chord->name}, {"start", chord->start}, {"end", chord->end}, {"tones", tones}};
                harmony = "fail";
                laneFails.push_back(h);
                continue;
            }
            Failure f{"outside", name, "", "", p.on, noteJson(p), noteJson(c)};
            if (!cov) f.kind = "changed_outside_spans";
            else f.kind = "field_not_authorised";
            fieldFailures[name].push_back(f);
            laneFails.push_back(f);
            outside = "fail";
        }
        // Owner decision 114: an onset nudge outside the hook and answer phrases, at most 15.0 ms.
        int nudges = 0;
        {
            auto inRole = [&](int tick) {
                for (const auto& ref : phrases)
                    if (ref.lane == name && !ref.ph->role.empty() && tick >= ref.ph->start && tick < ref.ph->end) return true;
                return false;
            };
            std::vector<Note> locked;
            for (const auto& n : pl.notes)
                if (protectedNotes.count({name, n}) || inRole(n.on)) locked.push_back(n);
            auto overlaps = [](const Note& a, const Note& b) { return a.on < b.off && b.on < a.off; };
            const Note* prevC = nullptr;
            const Note* prevP = nullptr;
            for (const auto& [p, c] : pr.pairs) {
                const bool moved = p.on != c.on || p.off != c.off;
                std::string rule;
                const double ms = msBetween(P.tempos, P.ppq, p.on, c.on);
                if (moved) {
                    ++nudges;
                    if (protectedNotes.count({name, p})) rule = "";  // an anchor: its own check fails it
                    else if (inRole(p.on) || inRole(c.on)) rule = "onset_shift_in_hook";
                    else if (std::abs(ms) > kNudgeMs + 1e-9) rule = "onset_shift_too_far";
                    else if (c.off != p.off && c.off - c.on != p.off - p.on) rule = "release_shift";
                    else if (beatSlot(p.on, P.ppq) != beatSlot(c.on, P.ppq)) rule = "beat_slot_crossed";
                    else if (std::any_of(P.markers.begin(), P.markers.end(),
                                         [&](int m) { return m > std::min(p.on, c.on) && m <= std::max(p.on, c.on); }))
                        rule = "section_boundary_crossed";
                    else if (std::any_of(locked.begin(), locked.end(), [&](const Note& l) { return !(l == p) && overlaps(c, l) && !overlaps(p, l); }))
                        rule = "overlap_with_locked";
                }
                if (rule.empty() && prevC && prevP->on < p.on && !(prevC->on < c.on) && (moved || prevP->on != prevC->on))
                    rule = "order_changed";
                prevC = &c;
                prevP = &p;
                if (rule.empty()) continue;
                Failure f{"timing", name, "", rule, p.on, noteJson(p), noteJson(c)};
                f.extra = JsonObject{{"shift_ms", std::round(ms * 1000.0) / 1000.0}, {"rule", rule}};
                laneFails.push_back(f);
                timing = "fail";
            }
        }
        std::vector<Note> po, co;
        for (const auto& n : pl.notes)
            if (!inSpan(n.on)) po.push_back(n);
        for (const auto& n : cl.notes)
            if (!inSpan(n.on)) co.push_back(n);
        const std::string ps = listingSha(po), cs = listingSha(co);
        if (ps != cs && outside == "pass" && (!pr.removed.empty() || !pr.added.empty())) {
            outside = "fail";
            std::size_t i = 0;
            while (i < po.size() && i < co.size() && po[i] == co[i]) ++i;
            Failure f{"outside", name, "", "outside_bytes_differ", 0, Json(), Json()};
            if (i < po.size()) f.before = noteJson(po[i]), f.tick = po[i].on;
            if (i < co.size()) f.after = noteJson(co[i]), f.tick = i < po.size() ? std::min(po[i].on, co[i].on) : co[i].on;
            laneFails.push_back(f);
        }
        if (auto f = firstLineDiff(pl.controls, cl.controls, "controls", name, false)) {
            controls = "fail";
            laneFails.push_back(*f);
        }
        if (!P.ok || !C.ok) attacks = timing = outside = controls = "unknown";
        checkStatus["attacks"] = worst(checkStatus["attacks"], attacks);
        checkStatus["timing"] = worst(checkStatus["timing"], timing);
        checkStatus["outside"] = worst(checkStatus["outside"], outside);
        checkStatus["controls"] = worst(checkStatus["controls"], controls);
        checkStatus["harmony"] = worst(checkStatus["harmony"], harmony);
        Json lj = JsonObject{{"lane", name},
                             {"parent_attacks", static_cast<int>(pl.notes.size())},
                             {"candidate_attacks", static_cast<int>(cl.notes.size())},
                             {"paired", static_cast<int>(pr.pairs.size())},
                             {"pitch_changes", pitchChanges},
                             {"velocity_changes", velChanges},
                             {"attacks", attacks},
                             {"timing", timing},
                             {"controls", controls},
                             {"outside", JsonObject{{"status", outside}, {"parent_sha256", ps}, {"candidate_sha256", cs}}},
                             {"harmony", harmony},
                             {"onset_nudges", nudges},
                             {"backing_repitches", backingRepitches},
                             {"status", worst(worst(worst(attacks, timing), worst(outside, controls)), harmony)}};
        const Failure* first = earliest(laneFails);
        lj["first_failure"] = first ? first->json() : Json();
        lanesJson.push(lj);
        failures.insert(failures.end(), laneFails.begin(), laneFails.end());
    }
    // ---- backing riffs (owner decision 127) ----
    Json riffsJson = Json::array();
    if (anchors.backingRepitch && !anchors.riffs) {
        checkStatus["harmony"] = "unknown";
        unknownList.push("harmony: backing_repitch needs the riff and repeat locations (riffs)");
    }
    if (anchors.backingRepitch && anchors.riffs)
        for (const auto& rf : *anchors.riffs) {
            const std::string lane = resolve(rf.lane);
            std::string st = "pass";
            std::vector<Failure> rfails;
            auto riffFail = [&](const char* rule, int occurrence, const Note& p, const std::optional<Note>& c) {
                Failure f{"harmony", lane.empty() ? rf.lane : lane, "", rule, p.on, noteJson(p), c ? noteJson(*c) : Json()};
                f.extra = JsonObject{{"riff", rf.id}, {"occurrence", occurrence}, {"rule", rule}};
                rfails.push_back(f);
                st = "fail";
            };
            std::vector<std::vector<Note>> occ;
            std::vector<std::vector<std::optional<Note>>> part;
            if (lane.empty()) {
                st = "unknown";
                unknownList.push("riff " + rf.id + ": lane '" + rf.lane + "' is not in either file");
            } else {
                for (const auto& [a, b] : rf.occurrences) {
                    occ.emplace_back();
                    part.emplace_back();
                    for (const auto& n : laneOf(P, lane).notes)
                        if (n.on >= a && n.on < b) {
                            occ.back().push_back(n);
                            part.back().push_back(partner(lane, n));
                        }
                }
                for (std::size_t o = 0; o < occ.size(); ++o) {
                    const int index = static_cast<int>(o) + 1;
                    for (std::size_t k = 0; k < occ[o].size(); ++k) {
                        const auto& c = part[o][k];
                        if (!c) continue;  // an attack lost: the attacks check fails it
                        if (c->pitch != occ[o][k].pitch && std::abs(c->pitch - occ[o][k].pitch) % 12 == 0) {
                            riffFail("riff_octave_changed", index, occ[o][k], c);
                            break;
                        }
                        if (k == 0 || !part[o][k - 1]) continue;
                        auto sign = [](int x) { return (x > 0) - (x < 0); };
                        if (sign(occ[o][k].pitch - occ[o][k - 1].pitch) != sign(c->pitch - part[o][k - 1]->pitch)) {
                            riffFail("riff_contour_flipped", index, occ[o][k], c);
                            break;
                        }
                    }
                }
                // Every repeat carries the identical change: same position, same delta.
                auto deltas = [&](std::size_t o) {
                    std::vector<int> d;
                    for (std::size_t k = 0; k < occ[o].size(); ++k) d.push_back(part[o][k] ? part[o][k]->pitch - occ[o][k].pitch : 0);
                    return d;
                };
                for (std::size_t o = 1; o < occ.size(); ++o) {
                    if (occ[o].size() != occ[0].size()) {
                        st = worst(st, "unknown");
                        unknownList.push("riff " + rf.id + ": occurrence " + std::to_string(o + 1) + " has " + std::to_string(occ[o].size()) +
                                         " attacks, occurrence 1 has " + std::to_string(occ[0].size()));
                        continue;
                    }
                    const auto d0 = deltas(0), d = deltas(o);
                    for (std::size_t k = 0; k < d.size(); ++k)
                        if (d[k] != d0[k]) {
                            // name the repeat that carries the change (occurrence 1 when only it changed)
                            const std::size_t bad = d0[k] != 0 && d[k] == 0 ? 0 : o;
                            riffFail("riff_repeat_inconsistent", static_cast<int>(bad) + 1, occ[bad][k], part[bad][k]);
                            break;
                        }
                    if (st == "fail") break;
                }
            }
            checkStatus["harmony"] = worst(checkStatus["harmony"], st);
            const Failure* first = earliest(rfails);
            riffsJson.push(JsonObject{{"id", rf.id}, {"lane", lane.empty() ? rf.lane : lane},
                                      {"occurrences", static_cast<int>(rf.occurrences.size())}, {"status", st},
                                      {"first_failure", first ? first->json() : Json()}});
            failures.insert(failures.end(), rfails.begin(), rfails.end());
        }

    if (auto f = firstLineDiff(P.conductor, C.conductor, "conductor", "conductor", true)) {
        checkStatus["conductor"] = "fail";
        failures.push_back(*f);
    }

    // ---- phrases ----
    Json phrasesJson = Json::array();
    std::map<std::string, int> roleCount;  // decision 112: hook and answer occurrences, numbered from 1 in file order
    std::map<std::string, std::string> phraseStatus;
    std::map<std::string, std::vector<std::tuple<int, int, int>>> edits;  // id -> (offset, before pitch, after pitch)
    for (std::size_t i = 0; i < phrases.size(); ++i) {
        const auto& ref = phrases[i];
        const IdentityPhrase& ph = *ref.ph;
        Json pj = JsonObject{{"id", ph.id}, {"lane", ref.lane.empty() ? ph.lane : ref.lane}, {"start", ph.start}, {"end", ph.end}};
        Json fields = Json::array();
        if (ph.pitch) fields.push("pitch");
        if (ph.velocity) fields.push("velocity");
        pj["fields"] = fields;
        pj["link"] = ph.link.empty() ? Json() : Json(ph.link);
        Json overlaps = Json::array();
        for (const auto& other : phrases)
            if (other.ph != ref.ph && other.lane == ref.lane && !ref.lane.empty() && other.ph->start < ph.end && ph.start < other.ph->end)
                overlaps.push(other.ph->id);
        pj["overlaps"] = overlaps;
        std::vector<Failure> fails;
        std::string attacks = "pass", timing = "pass", anchorsStatus = "pass", fieldsStatus = "pass";
        int pa = 0, ca = 0, pitchChanges = 0, velChanges = 0;
        std::vector<Note> pn, cn;
        if (ref.lane.empty()) {
            attacks = timing = anchorsStatus = fieldsStatus = "unknown";
            unknownList.push("phrase " + ph.id + ": lane '" + ph.lane + "' is not in either file");
        } else {
            for (const auto& n : laneOf(P, ref.lane).notes)
                if (n.on >= ph.start && n.on < ph.end) pn.push_back(n);
            for (const auto& n : laneOf(C, ref.lane).notes)
                if (n.on >= ph.start && n.on < ph.end) cn.push_back(n);
            pa = static_cast<int>(pn.size());
            ca = static_cast<int>(cn.size());
            const Pairing span = restrict(pairings[ref.lane], ph.start, ph.end);
            if (auto f = classify(span, ref.lane, pairings)) {
                (f->check == "timing" ? timing : attacks) = "fail";
                if (pa != ca) attacks = "fail";
                f->phrase = ph.id;
                fails.push_back(*f);
            }
            for (const auto& [p, c] : span.pairs) {
                if (p == c) continue;
                pitchChanges += p.pitch != c.pitch;
                velChanges += p.vel != c.vel;
                if (p.pitch != c.pitch) edits[ph.id].push_back({p.on - ph.start, p.pitch, c.pitch});
            }
            for (const auto& f : fieldFailures[ref.lane])
                if (f.tick >= ph.start && f.tick < ph.end && f.kind == "field_not_authorised") {
                    fieldsStatus = "fail";
                    Failure g = f;
                    g.phrase = ph.id;
                    fails.push_back(g);
                }
            // Union of protections: an attack protected by any phrase's anchor may not change inside this span either.
            for (const auto& [p, c] : span.pairs)
                if (!(p == c) && protectedNotes.count({ref.lane, p})) {
                    fieldsStatus = "fail";
                    fails.push_back({"anchors", ref.lane, ph.id, "anchor.changed", p.on, noteJson(p), noteJson(c)});
                }
        }
        Json anchorsJson = Json::array();
        for (std::size_t k = 0; k < ph.anchors.size(); ++k) {
            const auto& an = ph.anchors[k];
            const Resolved& r = resolved[i][k];
            Json aj = JsonObject{{"kind", an.kind}, {"lane", r.lane1.empty() ? (an.lane.empty() ? ph.lane : an.lane) : r.lane1}, {"tick", an.tick}};
            if (an.pitch) aj["pitch"] = *an.pitch;
            if (twoEvents(an.kind) || !an.withLane.empty()) {
                aj["with_lane"] = r.lane2.empty() ? Json(an.withLane) : Json(r.lane2);
                aj["with_tick"] = an.withTick.value_or(an.tick);
                if (an.withPitch) aj["with_pitch"] = *an.withPitch;
            }
            std::string st = "pass";
            std::string reason;
            if (!r.problem.empty()) {
                st = "unknown";
                reason = r.problem;
                unknownList.push("phrase " + ph.id + " anchor " + std::to_string(k) + " (" + an.kind + "): " + r.problem);
            } else {
                auto checkEvents = [&](const std::string& lane, const std::vector<Note>& evs) {
                    for (const auto& e : evs) {
                        const auto c = partner(lane, e);
                        if (c && *c == e) continue;
                        st = "fail";
                        reason = c ? "anchor.changed" : "anchor.attack_missing";
                        Json after;
                        if (c) after = noteJson(*c);
                        else
                            for (const auto& n : laneOf(C, lane).notes)
                                if (n.on == e.on) {
                                    after = noteJson(n);
                                    break;
                                }
                        fails.push_back({"anchors", lane, ph.id, reason, e.on, noteJson(e), after});
                        return;
                    }
                };
                checkEvents(r.lane1, r.first);
                if (st == "pass") checkEvents(r.lane2, r.second);
                if (twoEvents(an.kind)) {
                    auto rel = [&](const Note& a, const Note& b) {
                        return an.kind == "handoff" ? Json(JsonObject{{"gap", b.on - a.off}})
                                                    : Json(JsonObject{{"interval", b.pitch - a.pitch}, {"onset_gap", b.on - a.on}});
                    };
                    const Json before = rel(r.first.front(), r.second.front());
                    const auto c1 = partner(r.lane1, r.first.front());
                    const auto c2 = partner(r.lane2, r.second.front());
                    const Json after = c1 && c2 ? rel(*c1, *c2) : Json();
                    aj["relation"] = JsonObject{{"parent", before}, {"candidate", after}};
                    if (st == "pass" && !(before == after)) {
                        st = "fail";
                        reason = "anchor.relation_changed";
                        fails.push_back({"anchors", r.lane1, ph.id, reason, an.tick, before, after});
                    }
                }
            }
            aj["status"] = st;
            aj["reason"] = reason.empty() ? Json() : Json(reason);
            anchorsJson.push(aj);
            anchorsStatus = worst(anchorsStatus, st);
        }
        // Owner decision 112: every hook occurrence and every answer keeps its exact interval sequence and its doublings.
        std::string hook = "pass";
        if (!ph.role.empty()) {
            const std::string occ = ph.role + " " + std::to_string(++roleCount[ph.role]);
            pj["occurrence"] = occ;
            if (ref.lane.empty()) hook = "unknown";
            auto fail = [&](const std::string& lane, const std::string& kind, const Note& n, std::optional<Note> c, int index,
                            int expected, std::optional<int> actual) {
                hook = "fail";
                Failure f{"anchors", lane, ph.id, kind, n.on, noteJson(n), c ? noteJson(*c) : Json()};
                f.extra = JsonObject{{"occurrence", occ}, {"index", index}, {"expected_interval", expected},
                                     {"actual_interval", actual ? Json(*actual) : Json()}};
                fails.push_back(f);
            };
            for (std::size_t k = 0; hook == "pass" && k + 1 < pn.size(); ++k) {
                const auto a = partner(ref.lane, pn[k]), b = partner(ref.lane, pn[k + 1]);
                const int expected = pn[k + 1].pitch - pn[k].pitch;
                const std::optional<int> actual = a && b ? std::optional<int>(b->pitch - a->pitch) : std::nullopt;
                if (actual != expected) fail(ref.lane, "hook.interval_changed", pn[k + 1], b, static_cast<int>(k) + 1, expected, actual);
            }
            // A doubling layer keeps its octave relation to the lane it doubles, note by note (lead 12-16, song 063).
            if (ph.role == "doubling" && hook == "pass") {
                const std::string with = resolve(ph.doubles);
                if (with.empty()) {
                    hook = "unknown";
                    unknownList.push("phrase " + ph.id + ": doubled lane '" + ph.doubles + "' is not in either file");
                }
                for (std::size_t k = 0; hook == "pass" && k < pn.size(); ++k) {
                    const Note& n = pn[k];
                    const Note* best = nullptr;
                    for (const auto& m : laneOf(P, with).notes)
                        if (std::abs(m.on - n.on) <= kDoublingWindow && (m.pitch - n.pitch) % 12 == 0 &&
                            (!best || std::abs(m.on - n.on) < std::abs(best->on - n.on)))
                            best = &m;
                    if (!best) {
                        hook = "unknown";
                        unknownList.push("phrase " + ph.id + ": no note of " + with + " doubles tick " + std::to_string(n.on));
                        break;
                    }
                    const auto a = partner(ref.lane, n), b = partner(with, *best);
                    const int expected = n.pitch - best->pitch;
                    const std::optional<int> actual = a && b ? std::optional<int>(a->pitch - b->pitch) : std::nullopt;
                    if (actual != expected) fail(ref.lane, "hook.doubling_changed", n, a, static_cast<int>(k) + 1, expected, actual);
                }
            }
            int doubling = 0;
            for (const auto& n : pn) {
                if (hook != "pass") break;
                for (const auto& other : names) {
                    if (other == ref.lane || hook != "pass") continue;
                    for (const auto& m : laneOf(P, other).notes) {
                        if (m.ch == 9 || n.ch == 9 || std::abs(m.on - n.on) > kDoublingWindow || (m.pitch - n.pitch) % 12 != 0) continue;
                        ++doubling;
                        const auto a = partner(ref.lane, n), b = partner(other, m);
                        const int expected = m.pitch - n.pitch;
                        const std::optional<int> actual = a && b ? std::optional<int>(b->pitch - a->pitch) : std::nullopt;
                        if (actual != expected) {
                            fail(other, "hook.doubling_changed", m, b, doubling, expected, actual);
                            break;
                        }
                    }
                }
            }
            pj["intervals"] = pn.empty() ? 0 : static_cast<int>(pn.size()) - 1;
            pj["doublings"] = doubling;
        }
        if (!P.ok || !C.ok) attacks = timing = anchorsStatus = fieldsStatus = hook = "unknown";
        anchorsStatus = worst(anchorsStatus, hook);
        checkStatus["anchors"] = worst(checkStatus["anchors"], anchorsStatus);
        for (const auto& f : fails)
            if (f.check == "anchors") failures.push_back(f);
        const std::string status = worst(worst(attacks, timing), worst(anchorsStatus, fieldsStatus));
        phraseStatus[ph.id] = status;
        pj["parent_attacks"] = pa;
        pj["candidate_attacks"] = ca;
        pj["pitch_changes"] = pitchChanges;
        pj["velocity_changes"] = velChanges;
        pj["checks"] = JsonObject{{"attacks", attacks}, {"timing", timing}, {"anchors", anchorsStatus}, {"fields", fieldsStatus}, {"hook", hook}};
        pj["anchors"] = anchorsJson;
        pj["parent_sha256"] = listingSha(pn);
        pj["candidate_sha256"] = listingSha(cn);
        pj["status"] = status;
        const Failure* first = earliest(fails);
        pj["first_failure"] = first ? first->json() : Json();
        phrasesJson.push(pj);
    }

    // ---- linked returns (FR-7) ----
    Json linksJson = Json::array();
    std::map<std::string, std::vector<std::string>> groups;
    std::vector<std::string> groupOrder;
    for (const auto& ph : anchors.phrases)
        if (!ph.link.empty()) {
            if (!groups.count(ph.link)) groupOrder.push_back(ph.link);
            groups[ph.link].push_back(ph.id);
        }
    for (const auto& g : groupOrder) {
        std::string st = "pass";
        Json members = Json::array();
        bool same = true;
        for (const auto& id : groups[g]) {
            st = worst(st, phraseStatus[id]);
            members.push(JsonObject{{"id", id}, {"status", phraseStatus[id]}});
            if (edits[id] != edits[groups[g].front()]) same = false;
        }
        linksJson.push(JsonObject{{"link", g}, {"members", members}, {"status", st}, {"same_edit", same}});
    }

    // ---- scored denominators (owner decision 128): the same metric set and coverage on both sides ----
    Json denominators = JsonObject{};
    {
        auto known = [](const std::vector<std::uint8_t>& smf, std::size_t& total) -> std::optional<std::set<std::string>> {
            auto opened = midi::openSong(smf, "identity.mid");
            if (!opened.ok()) return std::nullopt;
            theory::completeOpenedSong(opened->song, opened->report.tracksWithoutProgram);
            std::set<std::string> ids;
            const auto metrics = analysis::computeMetricsLegacyV1(opened->song);
            total = metrics.size();
            for (const auto& m : metrics)
                if (!m.unknown) ids.insert(m.id);
            return ids;
        };
        std::size_t pt = 0, ct = 0;
        const auto pk = known(parentIn.smf, pt), ck = known(candidateIn.smf, ct);
        if (!pk || !ck) {
            checkStatus["denominators"] = "unknown";
            unknownList.push("denominators: the metric set cannot be measured on the " + std::string(!pk ? "parent" : "candidate"));
        } else {
            Json lost = Json::array(), gained = Json::array();
            for (const auto& id : *pk)
                if (!ck->count(id)) lost.push(id);
            for (const auto& id : *ck)
                if (!pk->count(id)) gained.push(id);
            const bool same = lost.size() == 0 && gained.size() == 0 && pt == ct;
            denominators = JsonObject{{"parent_known", static_cast<int>(pk->size())}, {"candidate_known", static_cast<int>(ck->size())},
                                      {"parent_total", static_cast<int>(pt)}, {"candidate_total", static_cast<int>(ct)},
                                      {"lost", lost}, {"gained", gained}, {"status", same ? "pass" : "fail"}};
            if (!same) {
                checkStatus["denominators"] = "fail";
                Failure f{"denominators", "", "", "metric_set_changed", 0, Json(), Json()};
                f.extra = JsonObject{{"lost", lost}, {"gained", gained}};
                failures.push_back(f);
            }
        }
    }

    // ---- verdict (FR-8, owner decision 128) ----
    Json checks = Json::array();
    std::string status = "pass";
    std::set<std::string> required;
    for (const auto& r : anchors.required)
        if (identityCheckBlocks(r)) required.insert(r);
    for (const auto& c : identityChecks()) {
        checks.push(JsonObject{{"name", c}, {"required", required.count(c) > 0}, {"blocks", identityCheckBlocks(c)}, {"status", checkStatus[c]}});
        if (required.count(c)) status = worst(status, checkStatus[c]);
    }
    for (const auto& r : anchors.required)
        if (!checkStatus.count(r)) {
            checks.push(JsonObject{{"name", r}, {"required", true}, {"status", "unknown"}});
            unknownList.push("required check '" + r + "' is not known to " + std::string(kIdentityRules));
            status = worst(status, "unknown");
        }
    std::vector<Failure> requiredFailures;
    for (const auto& f : failures)
        if (required.count(f.check)) requiredFailures.push_back(f);
    const Failure* first = earliest(requiredFailures);
    std::vector<Failure> reported;
    for (const auto& f : failures)
        if (!identityCheckBlocks(f.check)) reported.push_back(f);
    const Failure* advisory = earliest(reported);
    report["report_only"] = JsonObject{{"failures", static_cast<int>(reported.size())}, {"first", advisory ? advisory->json() : Json()}};
    report["denominators"] = denominators;
    report["status"] = status;
    report["first_failure"] = first && status == "fail" ? first->json() : Json(JsonObject{});  // {} when nothing blocks (MCP schema types)
    report["checks"] = checks;
    report["lanes"] = lanesJson;
    report["phrases"] = phrasesJson;
    report["links"] = linksJson;
    report["riffs"] = riffsJson;
    report["unknown"] = unknownList;
    report["text"] = textSummary(report);
    return report;
}

}  // namespace mg::chart
