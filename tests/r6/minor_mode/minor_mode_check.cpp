// MG-2939 core.r6_minor_mode_unseen: minor mode realised on unseen minor plans (capability MG-1108). Argument: <plans.json>.
// Contract: specs/2939-mg-2939-cap-mg-1108-eng/contracts/minor-mode-check.md. Each committed plan is realised over its
// seeds through the A2 plan-to-MGL realisation (bench::realisePlanThroughMgl). Per song: the duration shares of the raised
// third, sixth and seventh of the declared tonic, overall and outside every chord containing them at the note onset, and
// the MG-1054 notes-only key verdict. Rules: raised_where_asked (the named degree sounds, outside share < 0.01, verdict met),
// diatonic_minor (every raised share < 0.01, verdict met), tonic_only_allowed (raised third share < 0.01; verdict met, or
// ambiguous / third_poor with the declared tonic), diatonic_pitch_set (a recorded limitation: every raised share < 0.01;
// verdict met or the relative major). The fitness-ranked seed pool is built twice (equal) and over the next
// seed range (different). Four planted runs must be rejected. Qt-free, offline.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/comparative_benchmark.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/theory.h"

namespace {
using namespace mg;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

constexpr double kShareMax = 0.01;  // the MG-1108 acceptance threshold

struct PlanCase {
    std::string id, rule, raised;
    int first = 1, last = 1;
    ai::SongPlan plan;
};

struct Measure {
    double share[3] = {0, 0, 0};    // raised third, sixth, seventh: overall
    double outside[3] = {0, 0, 0};  // ... outside every chord containing them at the onset
    analysis::KeyVerdict verdict;
};

constexpr int kRaised[3] = {4, 9, 11};  // semitones above the tonic: raised third, sixth, seventh
int degreeIndex(const std::string& name) { return name == "third" ? 0 : name == "sixth" ? 1 : name == "seventh" ? 2 : -1; }

bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != 9; }

bool chordHas(const Composition& c, Tick at, int pc) {
    for (const auto& ch : c.chords)
        if (ch.start <= at && at < ch.start + ch.duration)
            for (int x : ch.pitchClasses)
                if (theory::pc(x) == pc) return true;
    return false;
}

Measure measure(const Composition& c, const KeySignature& declared) {
    Measure m;
    double total = 0;
    for (const auto& t : c.tracks) {
        if (!pitched(t)) continue;
        for (const auto& n : t.notes) {
            const double d = static_cast<double>(n.duration);
            total += d;
            for (int i = 0; i < 3; ++i)
                if (theory::pc(n.pitch) == theory::pc(declared.tonic + kRaised[i])) {
                    m.share[i] += d;
                    if (!chordHas(c, n.start, theory::pc(n.pitch))) m.outside[i] += d;
                }
        }
    }
    for (int i = 0; i < 3; ++i)
        if (total > 0) {
            m.share[i] /= total;
            m.outside[i] /= total;
        }
    m.verdict = analysis::keyVerdictNotesOnly(declared, c);
    return m;
}

// Empty when the song meets its plan's rule, else the reason.
std::string ruleViolation(const PlanCase& pc, const Measure& m, const KeySignature& declared) {
    const auto& v = m.verdict;
    if (pc.rule == "raised_where_asked") {
        const int i = degreeIndex(pc.raised);
        if (!(m.share[i] > 0)) return "the raised " + pc.raised + " the chords ask for does not sound";
        if (m.outside[i] >= kShareMax) return "raised " + pc.raised + " outside its chords: share " + std::to_string(m.outside[i]);
        if (v.status != "met") return "verdict " + v.status + " " + v.reason + " (" + v.realisedText + ")";
        return {};
    }
    if (pc.rule == "diatonic_pitch_set") {
        // Recorded limitation (relative_c_minor): every note diatonic; the notes-only reading may be the relative major,
        // whose pitch-class set equals the declared key's. Any other reading, or a raised degree, still fails.
        for (int i = 0; i < 3; ++i)
            if (m.share[i] >= kShareMax) return "raised degree " + std::to_string(kRaised[i]) + " share " + std::to_string(m.share[i]);
        if (v.status == "met") return {};
        if (v.status == "violated" && v.realised && v.realised->tonic == (declared.tonic + 3) % 12 && v.realised->scale == "major")
            return {};
        return "verdict " + v.status + " " + v.reason + " (" + v.realisedText + ")";
    }
    if (pc.rule == "diatonic_minor") {
        for (int i = 0; i < 3; ++i)
            if (m.share[i] >= kShareMax) return "raised degree " + std::to_string(kRaised[i]) + " share " + std::to_string(m.share[i]);
        if (v.status != "met") return "verdict " + v.status + " " + v.reason + " (" + v.realisedText + ")";
        return {};
    }
    // tonic_only_allowed
    if (m.share[0] >= kShareMax) return "raised third share " + std::to_string(m.share[0]);
    if (v.status == "met") return {};
    if (v.status == "ambiguous" && v.reason == "third_poor" && v.realised && v.realised->tonic == declared.tonic) return {};
    return "verdict " + v.status + " " + v.reason + " (" + v.realisedText + ")";
}

std::string fmt(double x) {
    char b[32];
    std::snprintf(b, sizeof b, "%.4f", x);
    return b;
}

struct PoolEntry {
    int seed = 0;
    double fitness = 0;
    std::string hash;
    bool operator==(const PoolEntry& o) const { return seed == o.seed && fitness == o.fitness && hash == o.hash; }
};

std::string songHash(const Composition& c) {
    return sha256Hex(midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V1)));
}

Result<std::vector<PoolEntry>> pool(const ai::SongPlan& plan, int first, int last) {
    std::vector<PoolEntry> out;
    for (int s = first; s <= last; ++s) {
        auto c = bench::realisePlanThroughMgl(plan, static_cast<std::uint64_t>(s));
        if (!c.ok()) return Result<std::vector<PoolEntry>>::fail(c.error().code, "seed " + std::to_string(s) + ": " + c.error().message);
        out.push_back({s, std::round(bench::offlineFitness(c.value()) * 1e6) / 1e6, songHash(c.value())});
    }
    std::stable_sort(out.begin(), out.end(), [](const PoolEntry& a, const PoolEntry& b) {
        return a.fitness != b.fitness ? a.fitness > b.fitness : a.seed < b.seed;
    });
    return out;
}

// Empty when two pools are the same ranked list.
std::string poolDifference(const std::vector<PoolEntry>& a, const std::vector<PoolEntry>& b) {
    if (a.size() != b.size()) return "pool sizes differ";
    for (std::size_t i = 0; i < a.size(); ++i)
        if (!(a[i] == b[i])) return "rank " + std::to_string(i + 1) + " differs (seed " + std::to_string(a[i].seed) + " vs " + std::to_string(b[i].seed) + ")";
    return {};
}

Result<std::vector<PlanCase>> readPlans(const std::string& path) {
    using R = Result<std::vector<PlanCase>>;
    std::ifstream f(path, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    auto j = Json::parse(o.str());
    if (!j.ok()) return R::fail("plans.bad_json", j.error().message);
    std::vector<PlanCase> out;
    for (const auto& e : j.value()["plans"].asArray()) {
        PlanCase p;
        p.id = e["id"].asString();
        p.rule = e["rule"].asString();
        if (p.rule != "raised_where_asked" && p.rule != "diatonic_minor" && p.rule != "tonic_only_allowed" &&
            p.rule != "diatonic_pitch_set")
            return R::fail("plans.rule", p.id + ": unknown rule '" + p.rule + "'");
        p.raised = e["raised"].asString();
        if (p.rule == "raised_where_asked" && degreeIndex(p.raised) < 0) return R::fail("plans.raised", p.id + ": raised must be third, sixth or seventh");
        if (!e["seeds"].isArray() || e["seeds"].asArray().size() != 2) return R::fail("plans.seeds", p.id + ": seeds must be [first, last]");
        p.first = static_cast<int>(e["seeds"].asArray()[0].asInt());
        p.last = static_cast<int>(e["seeds"].asArray()[1].asInt());
        if (p.first < 1 || p.last < p.first || p.last - p.first >= 12) return R::fail("plans.seeds", p.id + ": 1 <= first <= last, at most 12 seeds");
        auto plan = ai::planFromJson(e["plan"]);
        if (!plan.ok()) return R::fail("plans.plan", p.id + ": " + plan.error().code + " " + plan.error().message);
        if (plan.value().key.scale != "minor") return R::fail("plans.plan", p.id + ": the declared scale must be minor");
        p.plan = plan.value();
        out.push_back(std::move(p));
    }
    if (out.empty()) return R::fail("plans.bad_json", "no plan");
    return out;
}

Note note(Tick start, Tick dur, int pitch) {
    Note n;
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = 80;
    return n;
}

// Contract planted runs 1-4.
void planted(const std::vector<PlanCase>& plans, const std::vector<std::pair<const PlanCase*, Composition>>& songs) {
    const auto find = [&](const std::string& rule) -> const std::pair<const PlanCase*, Composition>* {
        for (const auto& s : songs)
            if (s.first->rule == rule && (rule != "raised_where_asked" || s.first->raised == "seventh")) return &s;
        return nullptr;
    };
    if (const auto* h = find("raised_where_asked")) {  // 1. raised seventh added outside every V chord
        Composition c = h->second;
        const KeySignature key = h->first->plan.key;
        const int pcRaised = theory::pc(key.tonic + 11);
        Tick at = -1;
        for (const auto& ch : c.chords) {
            bool has = false;
            for (int x : ch.pitchClasses) has = has || theory::pc(x) == pcRaised;
            if (!has) {
                at = ch.start;
                break;
            }
        }
        for (auto& t : c.tracks)
            if (pitched(t) && at >= 0) {
                for (int i = 0; i < 16; ++i) t.notes.push_back(note(at, 1920, 60 + (pcRaised + 12 - 0) % 12));
                t.sortEvents();
                break;
            }
        check(at >= 0 && !ruleViolation(*h->first, measure(c, key), key).empty(), "planted: a raised seventh outside V is rejected");
    } else {
        check(false, "planted: no harmonic plan");
    }
    if (const auto* d = find("tonic_only_allowed")) {  // 2. a major third added to the drone song
        Composition c = d->second;
        const KeySignature key = d->first->plan.key;
        for (auto& t : c.tracks)
            if (pitched(t)) {
                const Tick end = c.endTick();
                for (Tick s = 0; s < end; s += 1920) t.notes.push_back(note(s, 1920, 60 + theory::pc(key.tonic + 4)));
                t.sortEvents();
                break;
            }
        check(!ruleViolation(*d->first, measure(c, key), key).empty(), "planted: a major third in the drone song is rejected");
        // 3. a verdict reading the declared tonic in major
        Measure m = measure(d->second, key);
        m.verdict.status = "violated";
        m.verdict.reason = "";
        m.verdict.realised = KeySignature{key.tonic, "major"};
        m.verdict.realisedText = "major reading";
        check(!ruleViolation(*d->first, m, key).empty(), "planted: a major reading of the drone song is rejected");
        Measure amb = measure(d->second, key);
        amb.verdict.status = "ambiguous";
        amb.verdict.reason = "third_poor";
        amb.verdict.realised = KeySignature{(key.tonic + 7) % 12, "minor"};
        check(!ruleViolation(*d->first, amb, key).empty(), "planted: an undecided reading on another tonic is rejected");
        PlanCase rel = *d->first;
        rel.rule = "diatonic_pitch_set";
        Measure dom = measure(d->second, key);
        dom.verdict.status = "violated";
        dom.verdict.realised = KeySignature{(key.tonic + 7) % 12, "major"};
        check(!ruleViolation(rel, dom, key).empty(), "planted: diatonic_pitch_set rejects a reading other than the relative major");
    } else {
        check(false, "planted: no drone plan");
    }
    {  // 4. a pool with two entries swapped
        std::vector<PoolEntry> a = {{1, 0.9, "a"}, {2, 0.8, "b"}, {3, 0.7, "c"}};
        auto b = a;
        std::swap(b[0], b[1]);
        check(!poolDifference(a, b).empty(), "planted: a reordered pool is rejected");
        check(poolDifference(a, a).empty(), "an identical pool is accepted");
    }
    (void)plans;
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_minor_mode_unseen_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: r6_minor_mode_unseen_check <plans.json>\n");
        return 2;
    }
    const auto plans = readPlans(argv[1]);
    if (!plans.ok()) {
        std::printf("FAIL %s: %s\n", plans.error().code.c_str(), plans.error().message.c_str());
        return 1;
    }
    std::vector<std::pair<const PlanCase*, Composition>> firstSongs;
    int songs = 0;
    for (const auto& pc : plans.value()) {
        for (int s = pc.first; s <= pc.last; ++s) {
            auto c = bench::realisePlanThroughMgl(pc.plan, static_cast<std::uint64_t>(s));
            if (!c.ok()) {
                check(false, pc.id + " seed " + std::to_string(s) + ": " + c.error().code + " " + c.error().message);
                continue;
            }
            ++songs;
            const Measure m = measure(c.value(), pc.plan.key);
            const std::string why = ruleViolation(pc, m, pc.plan.key);
            std::printf("%s seed %d: third %s/%s sixth %s/%s seventh %s/%s verdict %s %s (%s)%s\n", pc.id.c_str(), s,
                        fmt(m.share[0]).c_str(), fmt(m.outside[0]).c_str(), fmt(m.share[1]).c_str(), fmt(m.outside[1]).c_str(),
                        fmt(m.share[2]).c_str(), fmt(m.outside[2]).c_str(), m.verdict.status.c_str(), m.verdict.reason.c_str(),
                        m.verdict.realisedText.c_str(), why.empty() ? "" : ("  REJECTED: " + why).c_str());
            check(why.empty(), pc.id + " seed " + std::to_string(s) + ": " + why);
            if (s == pc.first) firstSongs.push_back({&pc, c.value()});
        }
        const auto p1 = pool(pc.plan, pc.first, pc.last), p2 = pool(pc.plan, pc.first, pc.last);
        const int width = pc.last - pc.first + 1;
        const auto other = pool(pc.plan, pc.last + 1, pc.last + width);
        if (!p1.ok() || !p2.ok() || !other.ok()) {
            check(false, pc.id + ": pool build failed");
            continue;
        }
        std::string ranked;
        for (const auto& e : p1.value()) ranked += " " + std::to_string(e.seed) + "(" + fmt(e.fitness) + ")";
        std::printf("%s pool seeds %d..%d ranked:%s\n", pc.id.c_str(), pc.first, pc.last, ranked.c_str());
        check(poolDifference(p1.value(), p2.value()).empty(), pc.id + ": two pools over one seed range differ: " + poolDifference(p1.value(), p2.value()));
        check(!poolDifference(p1.value(), other.value()).empty(), pc.id + ": a pool over another seed range is not told apart");
    }
    planted(plans.value(), firstSongs);
    if (failures) {
        std::printf("r6_minor_mode_unseen_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_minor_mode_unseen_check: OK (%d songs, %zu plans)\n", songs, plans.value().size());
    return 0;
}
