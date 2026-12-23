// MG-4237 core.mg4237_key_flip_recheck (extends MG-674 / MG-1054). The brief re-check measures the asked key with the
// notes-only key estimate, which names the asked key in only about half of our finished songs (research rp452). A small
// edit that keeps the declared key and keeps every note inside the asked scale, but moves the estimate from C major to
// A minor, is kept with a warning under the default rule scale_share_v2 and rejected under the old rule estimate_v1 (the
// planted fault: today's rule fails the story-1 assertions). An edit that lowers the share of note time inside the asked
// scale, one that declares another key and one on a song without a declared key are still rejected. The record holds
// both estimates, both margins and both shares. Every other result is byte-identical under both rules.
// Spec: specs/4237-mg-4237-flipped-key-estimate-does-not-reject-an-edit. Qt-free, offline, no provider.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/orchestration/critique_iteration.h"

using namespace mg;
using namespace mg::orch;

#define KF_CHECK(x) do { if (!(x)) { std::printf("mg4237_key_flip_recheck_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr int kC5 = 72, kD5 = 74, kE5 = 76, kF5 = 77, kG5 = 79, kGs5 = 80, kA5 = 81, kB4 = 71;

// 22 quarter notes, all in C major: C 4, E 4, G 4, A 4, D 2, F 2, B 2 quarters. The estimate reads C major with a margin
// under 0.05 over A minor (as 62 of research's 215 right answers).
std::vector<int> basePitches() {
    return {kC5, kE5, kG5, kA5, kC5, kE5, kG5, kA5, kD5, kF5, kB4, kC5, kE5, kG5, kA5, kC5, kE5, kG5, kA5, kD5, kF5, kB4};
}
constexpr std::size_t kOneG = 13;  // one G quarter of the second half

Composition song(const std::vector<int>& pitches) {
    Composition c;  // PPQ 480, 120 qpm, 4/4, declares C major
    c.title = "Key flip";
    c.key = KeySignature{0, "major"};
    Track t;
    t.id = 1;
    t.name = "KEYS";
    t.role = TrackRole::Piano;
    StableId id = 10;
    Tick at = 0;
    for (int p : pitches) {
        Note n;
        n.id = id++;
        n.start = at;
        n.duration = 480;
        n.pitch = p;
        n.velocity = 90;
        t.notes.push_back(n);
        at += 480;
    }
    c.tracks.push_back(t);
    c.nextId = id;
    return c;
}

analysis::AdherenceTargets brief(bool withKey = true) {
    analysis::AdherenceTargets t;
    t.source = "brief_targets";
    t.tempo = 120;
    if (withKey) t.key = KeySignature{0, "major"};
    return t;
}

using Rule = std::function<Result<RecheckResult>(const analysis::AdherenceTargets&, const Composition&, const Composition&)>;

const BriefFieldStatus* field(const RecheckResult& r, const std::string& name) {
    for (const auto& f : r.fields)
        if (f.field == name) return &f;
    return nullptr;
}

std::string brokenList(const RecheckResult& r) {
    std::string s;
    for (const auto& f : r.broken) s += (s.empty() ? "" : ",") + f;
    return s;
}

double round6(double v) { return std::round(v * 1e6) / 1e6; }

bool sameMargin(const Json& recorded, const std::optional<double>& m) {
    if (!m) return recorded.isNull();
    return recorded.isNumber() && std::fabs(recorded.asDouble() - round6(*m)) < 1e-12;
}

// Story 1 (AC-1): the flip edit is kept with one warning and the key detail says so.
int keptWithWarning(const Rule& rule, const Composition& before, const Composition& after) {
    const auto b = brief();
    auto r = rule(b, before, after);
    KF_CHECK(r.ok());
    const BriefFieldStatus* k = field(r.value(), "key");
    KF_CHECK(k != nullptr);
    std::printf("flip edit -> key %s, broken [%s]\n", k->status.c_str(), brokenList(r.value()).c_str());
    KF_CHECK(k->status == "kept_estimate_flipped");
    KF_CHECK(!r.value().refused());
    KF_CHECK(r.value().warnings.size() == 1);
    const std::string& w = r.value().warnings.front();
    std::printf("warning: %s\n", w.c_str());
    KF_CHECK(w.find("C major") != std::string::npos && w.find("A minor") != std::string::npos);
    const std::string tail = "the edit is kept";
    KF_CHECK(w.size() > tail.size() && w.compare(w.size() - tail.size(), tail.size(), tail) == 0);
    KF_CHECK(recheckGate(b, before, after).ok());
    const Json j = r.value().toJson();
    KF_CHECK(j.contains("warnings") && j["warnings"].size() == 1);
    KF_CHECK(j.contains("key_check") && j["key_check"]["outcome"].asString() == "warning");
    KF_CHECK(j["key_check"]["reason"].asString() == "declared_key_and_share_held");
    return 0;
}

// Story 3 (AC-3): every value of the key detail.
int detailHolds(const Json& kc, const Composition& before, const Composition& after, const std::string& outcome,
                const std::string& reason, double shareBefore, double shareAfter, const std::string& declaredAfter) {
    const auto vb = analysis::keyVerdictNotesOnly(KeySignature{0, "major"}, before);
    const auto va = analysis::keyVerdictNotesOnly(KeySignature{0, "major"}, after);
    std::printf("key_check %s\n", kc.dump().c_str());
    KF_CHECK(kc["rule"].asString() == "scale_share_v2");
    KF_CHECK(kc["asked"].asString() == "C major");
    KF_CHECK(kc["estimate_before"].asString() == vb.realisedText);
    KF_CHECK(kc["estimate_after"].asString() == va.realisedText);
    KF_CHECK(sameMargin(kc["margin_before"], vb.margin));
    KF_CHECK(sameMargin(kc["margin_after"], va.margin));
    KF_CHECK(kc["scale_share_before"].isNumber() && kc["scale_share_before"].asDouble() == shareBefore);
    KF_CHECK(kc["scale_share_after"].isNumber() && kc["scale_share_after"].asDouble() == shareAfter);
    KF_CHECK(kc["declared_before"].asString() == "C major");
    KF_CHECK(kc["declared_after"].asString() == declaredAfter);
    KF_CHECK(kc["outcome"].asString() == outcome);
    KF_CHECK(kc["reason"].asString() == reason);
    return 0;
}

// Story 2 (AC-2): rejected naming key, under both rules; under the default with the key detail and its reason.
int stillRejected(const char* name, const Composition& before, const Composition& after, const std::string& reason) {
    const auto b = brief();
    for (KeyRecheckRule rule : {KeyRecheckRule::ScaleShareV2, KeyRecheckRule::EstimateV1}) {
        auto r = recheckBriefConstraints(b, before, after, rule);
        KF_CHECK(r.ok());
        std::printf("%s (%s) -> key %s, broken [%s]\n", name, keyRecheckRuleName(rule).c_str(), field(r.value(), "key")->status.c_str(),
                    brokenList(r.value()).c_str());
        KF_CHECK(brokenList(r.value()) == "key" && r.value().refused());
        KF_CHECK(r.value().warnings.empty());
        const Status g = recheckGate(b, before, after, rule);
        KF_CHECK(!g.ok() && g.error().code == kRecheckBrokenCode && g.error().message.find("key") != std::string::npos);
        const Json j = r.value().toJson();
        KF_CHECK(!j.contains("warnings"));
        if (rule == KeyRecheckRule::EstimateV1) {
            KF_CHECK(!j.contains("key_check"));
        } else {
            KF_CHECK(j.contains("key_check") && j["key_check"]["outcome"].asString() == "rejected");
            KF_CHECK(j["key_check"]["reason"].asString() == reason);
        }
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg4237_key_flip_recheck_check) {
    const Composition base = song(basePitches());
    std::vector<int> flipped = basePitches();
    KF_CHECK(flipped[kOneG] == kG5);
    flipped[kOneG] = kA5;  // one quarter G -> A: still C major notes, still declared C major
    const Composition flip = song(flipped);

    // The reproduction: the estimate names C major before and leaves it after the small edit.
    {
        const auto vb = analysis::keyVerdictNotesOnly(KeySignature{0, "major"}, base);
        const auto va = analysis::keyVerdictNotesOnly(KeySignature{0, "major"}, flip);
        std::printf("estimate before %s (margin %.4f, status %s), after %s (margin %.4f, status %s)\n", vb.realisedText.c_str(),
                    vb.margin.value_or(-1), vb.status.c_str(), va.realisedText.c_str(), va.margin.value_or(-1), va.status.c_str());
        KF_CHECK(vb.status == "met" && va.status != "met");
        KF_CHECK(vb.margin && *vb.margin < 0.05);
        KF_CHECK(flip.key == base.key && flip.keyDeclared && base.keyDeclared);
        // today: refused naming key
        auto old = recheckBriefConstraints(brief(), base, flip, KeyRecheckRule::EstimateV1);
        KF_CHECK(old.ok() && brokenList(old.value()) == "key");
        std::printf("today's rule refuses the edit: broken [%s]\n", brokenList(old.value()).c_str());
    }

    // Story 1 with the product's re-check (default rule).
    if (keptWithWarning([](const analysis::AdherenceTargets& b, const Composition& x, const Composition& y) { return recheckBriefConstraints(b, x, y); },
                        base, flip))
        return 1;
    {
        auto r = recheckBriefConstraints(brief(), base, flip);
        KF_CHECK(r.ok());
        if (detailHolds(r.value().toJson()["key_check"], base, flip, "warning", "declared_key_and_share_held", 1.0, 1.0, "C major")) return 1;
    }
    // Planted: today's rule must fail the same assertions.
    std::printf("(planted rule estimate_v1 follows: one FAIL line is expected)\n");
    KF_CHECK(keptWithWarning([](const analysis::AdherenceTargets& b, const Composition& x, const Composition& y) {
                 return recheckBriefConstraints(b, x, y, KeyRecheckRule::EstimateV1);
             },
                             base, flip) != 0);

    // Story 2: the share falls (one G -> G sharp), the declared key changes without being asked, no declared key, and the
    // whole song moved up 5 semitones (the MG-674 case).
    {
        std::vector<int> outside = basePitches();
        outside[kOneG] = kGs5;
        const Composition lowered = song(outside);
        KF_CHECK(analysis::keyVerdictNotesOnly(KeySignature{0, "major"}, lowered).status != "met");
        if (stillRejected("share lowered", base, lowered, "share_lowered")) return 1;
        auto r = recheckBriefConstraints(brief(), base, lowered);
        KF_CHECK(r.ok());
        if (detailHolds(r.value().toJson()["key_check"], base, lowered, "rejected", "share_lowered", 1.0, round6(21.0 / 22.0), "C major")) return 1;

        Composition declaredG = flip;
        declaredG.key = KeySignature{7, "major"};
        if (stillRejected("declared key changed", base, declaredG, "declared_key_changed")) return 1;
        auto d = recheckBriefConstraints(brief(), base, declaredG);
        KF_CHECK(d.ok());
        if (detailHolds(d.value().toJson()["key_check"], base, declaredG, "rejected", "declared_key_changed", 1.0, 1.0, "G major")) return 1;

        Composition noKeyBefore = base, noKeyAfter = flip;
        noKeyBefore.keyDeclared = false;
        noKeyAfter.keyDeclared = false;
        if (stillRejected("no declared key", noKeyBefore, noKeyAfter, "key_not_declared")) return 1;

        Composition moved = base;
        for (auto& t : moved.tracks)
            for (auto& n : t.notes) n.pitch += 5;
        if (analysis::keyVerdictNotesOnly(KeySignature{0, "major"}, moved).status != "met")
            if (stillRejected("moved up 5", base, moved, "share_lowered")) return 1;
    }

    // The declared key changed to exactly the asked key counts as asked.
    {
        Composition before = base;
        before.key = KeySignature{9, "minor"};  // the song declared A minor; the brief asks C major
        Composition after = flip;
        after.key = KeySignature{0, "ionian"};  // the edit declares C ionian: the asked tonic and pitch-class set
        auto r = recheckBriefConstraints(brief(), before, after);
        KF_CHECK(r.ok() && !r.value().refused() && field(r.value(), "key")->status == "kept_estimate_flipped");
        std::printf("declared key changed to the asked key -> kept with a warning\n");
    }

    // Story 4 (AC-4, FR-009): nothing else changes, byte for byte.
    {
        Composition softer = base;
        for (auto& t : softer.tracks)
            for (auto& n : t.notes) n.velocity = 70;
        Composition faster = base;
        faster.timeMap.setTempo(0, 140);
        struct Same { const char* name; analysis::AdherenceTargets b; Composition before, after; };
        std::vector<Same> same{{"unchanged", brief(), base, base},
                               {"velocity", brief(), base, softer},
                               {"tempo", brief(), base, faster},
                               {"flip, no key asked", brief(false), base, flip}};
        for (const auto& s : same) {
            auto v2 = recheckBriefConstraints(s.b, s.before, s.after);
            auto v1 = recheckBriefConstraints(s.b, s.before, s.after, KeyRecheckRule::EstimateV1);
            KF_CHECK(v2.ok() && v1.ok());
            const std::string a = v2.value().toJson().dump(), c = v1.value().toJson().dump();
            std::printf("%s: %s\n", s.name, a.c_str());
            KF_CHECK(a == c);
            KF_CHECK(a.find("key_check") == std::string::npos && a.find("warnings") == std::string::npos);
            KF_CHECK(v2.value().warnings.empty());
        }
    }

    // The iteration option defaults to the new rule.
    {
        IterationOptions o;
        KF_CHECK(o.keyRecheck == KeyRecheckRule::ScaleShareV2);
        KF_CHECK(keyRecheckRuleName(KeyRecheckRule::EstimateV1) == "estimate_v1");
        KF_CHECK(keyRecheckRuleName(KeyRecheckRule::ScaleShareV2) == "scale_share_v2");
    }

    std::printf("mg4237_key_flip_recheck_check: OK\n");
    return 0;
}
