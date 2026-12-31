// MG-4237 core.mg4237_key_flip_recheck (extends MG-674 / MG-1054). The brief re-check measures the asked key with the
// notes-only key estimate, which names the asked key in only about half of our finished songs (research rp452). A small
// edit that keeps the declared key and keeps every note inside the asked scale, but moves the estimate from C major to
// A minor, is kept with a warning under scale_share_v2 (named by the studio window and new callers) and rejected under
// estimate_v1, which stays every default so recorded experiment scripts give today's records (the planted fault: today's
// rule, by name or by default, fails the story-1 assertions; under it the person is told the option, never recorded). An edit that lowers the share of note time inside the asked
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
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/critique_iteration.h"
#include "midigenesis/orchestration/revision_arms.h"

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
using Gate = std::function<Status(const analysis::AdherenceTargets&, const Composition&, const Composition&)>;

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

// The lead's addition (studio auto revise): a one-track plan whose realised song carries the fixture's notes, so the arm's
// brief re-check sees the same before/after pair as the direct calls below.
constexpr const char* kArmPlan =
    "MGL 1\nCOMPOSITION \"Key Flip\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 6 BARS\n"
    "THEME T { MOTIF C5 E5 G5 A5 C5 E5 G5 A5 D5 F5 B4 R }\nTRACK KEYS { ROLE PIANO; THEME T }\n";

void setNotes(Composition& c, const std::string& track, const std::vector<int>& pitches) {
    const Tick q = c.timeMap.ppq();
    for (auto& t : c.tracks) {
        if (t.name != track) continue;
        t.notes.clear();
        Tick at = 0;
        for (int p : pitches) {
            Note n;
            n.id = c.nextId++;
            n.start = at;
            n.duration = q;
            n.pitch = p;
            n.velocity = 90;
            t.notes.push_back(n);
            at += q;
        }
    }
}

bool sameMargin(const Json& recorded, const std::optional<double>& m) {
    if (!m) return recorded.isNull();
    return recorded.isNumber() && std::fabs(recorded.asDouble() - round6(*m)) < 1e-12;
}

// Story 1 (AC-1): the flip edit is kept with one warning and the key detail says so.
int keptWithWarning(const Rule& rule, const Gate& gate, const Composition& before, const Composition& after) {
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
    KF_CHECK(gate(b, before, after).ok());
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
        KF_CHECK(r.value().hint.empty());  // the rule would not keep it: no option is offered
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
        // FR-012: the person is told the option; the record is today's, byte for byte, by name and by default.
        std::printf("hint: %s\n", old.value().hint.c_str());
        KF_CHECK(old.value().hint.find("--key-recheck scale-share-v2") != std::string::npos);
        auto byDefault = recheckBriefConstraints(brief(), base, flip);
        KF_CHECK(byDefault.ok() && byDefault.value().hint == old.value().hint);
        const std::string recorded = old.value().toJson().dump();
        KF_CHECK(byDefault.value().toJson().dump() == recorded);
        KF_CHECK(recorded.find("key_check") == std::string::npos && recorded.find("warnings") == std::string::npos &&
                 recorded.find("key-recheck") == std::string::npos && recorded.find("scale_share") == std::string::npos);
        KF_CHECK(!recheckGate(brief(), base, flip).ok());
        // The hint is offered only when the key alone broke: the same flip with the tempo broken too gets none.
        Composition slower = flip;
        slower.timeMap.setTempo(0, 90);
        auto both = recheckBriefConstraints(brief(), base, slower);
        KF_CHECK(both.ok() && both.value().refused() && brokenList(both.value()) != "key" && both.value().hint.empty());
        // Under scale_share_v2 there is nothing to hint.
        auto kept = recheckBriefConstraints(brief(), base, flip, KeyRecheckRule::ScaleShareV2);
        KF_CHECK(kept.ok() && kept.value().hint.empty());
    }

    // Story 1 with the product's re-check (default rule).
    if (keptWithWarning([](const analysis::AdherenceTargets& b, const Composition& x, const Composition& y) {
                            return recheckBriefConstraints(b, x, y, KeyRecheckRule::ScaleShareV2);
                        },
                        [](const analysis::AdherenceTargets& b, const Composition& x, const Composition& y) {
                            return recheckGate(b, x, y, KeyRecheckRule::ScaleShareV2);
                        },
                        base, flip))
        return 1;
    {
        auto r = recheckBriefConstraints(brief(), base, flip, KeyRecheckRule::ScaleShareV2);
        KF_CHECK(r.ok());
        if (detailHolds(r.value().toJson()["key_check"], base, flip, "warning", "declared_key_and_share_held", 1.0, 1.0, "C major")) return 1;
    }
    // Planted: today's rule, by name and by default, must fail the same assertions.
    std::printf("(planted rule estimate_v1 follows: two FAIL lines are expected)\n");
    KF_CHECK(keptWithWarning([](const analysis::AdherenceTargets& b, const Composition& x, const Composition& y) {
                 return recheckBriefConstraints(b, x, y, KeyRecheckRule::EstimateV1);
             },
                             [](const analysis::AdherenceTargets& b, const Composition& x, const Composition& y) {
                                 return recheckGate(b, x, y, KeyRecheckRule::EstimateV1);
                             },
                             base, flip) != 0);
    KF_CHECK(keptWithWarning([](const analysis::AdherenceTargets& b, const Composition& x, const Composition& y) { return recheckBriefConstraints(b, x, y); },
                             [](const analysis::AdherenceTargets& b, const Composition& x, const Composition& y) { return recheckGate(b, x, y); },
                             base, flip) != 0);

    // Story 2: the share falls (one G -> G sharp), the declared key changes without being asked, no declared key, and the
    // whole song moved up 5 semitones (the MG-674 case).
    {
        std::vector<int> outside = basePitches();
        outside[kOneG] = kGs5;
        const Composition lowered = song(outside);
        KF_CHECK(analysis::keyVerdictNotesOnly(KeySignature{0, "major"}, lowered).status != "met");
        if (stillRejected("share lowered", base, lowered, "share_lowered")) return 1;
        auto r = recheckBriefConstraints(brief(), base, lowered, KeyRecheckRule::ScaleShareV2);
        KF_CHECK(r.ok());
        if (detailHolds(r.value().toJson()["key_check"], base, lowered, "rejected", "share_lowered", 1.0, round6(21.0 / 22.0), "C major")) return 1;

        Composition declaredG = flip;
        declaredG.key = KeySignature{7, "major"};
        if (stillRejected("declared key changed", base, declaredG, "declared_key_changed")) return 1;
        auto d = recheckBriefConstraints(brief(), base, declaredG, KeyRecheckRule::ScaleShareV2);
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
        auto r = recheckBriefConstraints(brief(), before, after, KeyRecheckRule::ScaleShareV2);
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
            auto v2 = recheckBriefConstraints(s.b, s.before, s.after, KeyRecheckRule::ScaleShareV2);
            auto v1 = recheckBriefConstraints(s.b, s.before, s.after, KeyRecheckRule::EstimateV1);
            auto none = recheckBriefConstraints(s.b, s.before, s.after);
            KF_CHECK(v2.ok() && v1.ok() && none.ok());
            const std::string a = v2.value().toJson().dump(), c = v1.value().toJson().dump();
            std::printf("%s: %s\n", s.name, a.c_str());
            KF_CHECK(a == c && none.value().toJson().dump() == c);
            KF_CHECK(v1.value().hint.empty() && none.value().hint.empty());
            KF_CHECK(a.find("key_check") == std::string::npos && a.find("warnings") == std::string::npos);
            KF_CHECK(v2.value().warnings.empty());
        }
    }

    // The lead's addition: studio auto revise takes the rule through ArmOptions::keyRecheck. A resample round whose candidate
    // is the flip edit (planted by the arm's test hook) is not refused under scale_share_v2, records the key detail, and is
    // refused as recheck_broken under estimate_v1. Planted fault: an arm that ignores keyRecheck (always the default) fails
    // the estimate_v1 assertion; one that always uses estimate_v1 fails the scale_share_v2 assertion.
    {
        const auto parsed = mgl::parseText(kArmPlan);
        KF_CHECK(parsed.ok());
        const auto realised = mgl::compile(*parsed.document, mgl::CompileOptions{});
        KF_CHECK(realised.ok());
        mgl::Project start{*parsed.document, *realised.composition};
        start.score.key = KeySignature{0, "major"};
        start.score.keyDeclared = true;
        setNotes(start.score, "KEYS", basePitches());
        std::vector<int> armFlipped = basePitches();
        armFlipped[kOneG] = kA5;
        LocatedConstraint span;
        span.track = "KEYS";
        span.fromBar = 1;
        span.toBar = 6;
        span.kind = "max_pitch";
        span.bound = 127;
        auto armWith = [&](KeyRecheckRule rule) {
            ArmOptions o;
            o.rounds = 1;
            o.brief = brief();
            o.keyRecheck = rule;
            o.candidateHook = [&](Composition& cand) { setNotes(cand, "KEYS", armFlipped); };
            return runArm(RevisionArm::Resample, "key_flip", start, span, o);
        };
        auto v2 = armWith(KeyRecheckRule::ScaleShareV2);
        auto v1 = armWith(KeyRecheckRule::EstimateV1);
        KF_CHECK(v2.ok() && v1.ok());
        KF_CHECK(v2.value().rounds.size() == 1 && v1.value().rounds.size() == 1);
        const ArmRound& r2 = v2.value().rounds[0];
        const ArmRound& r1 = v1.value().rounds[0];
        std::printf("revise arm, scale_share_v2: refusal '%s' recheck %s\n", r2.refusal.c_str(), r2.recheck.dump().c_str());
        std::printf("revise arm, estimate_v1: refusal '%s'\n", r1.refusal.c_str());
        KF_CHECK(r2.refusal.empty());
        KF_CHECK(r2.recheck["key_check"]["rule"].asString() == "scale_share_v2");
        KF_CHECK(r2.recheck["key_check"]["outcome"].asString() == "warning");
        KF_CHECK(r1.refusal == "recheck_broken");
        KF_CHECK(r1.recheck.dump().find("key_check") == std::string::npos);
        KF_CHECK(r1.hint.find("--key-recheck scale-share-v2") != std::string::npos && r2.hint.empty());
        // The default arm is today's: the same record, byte for byte, and the hint is never part of it.
        ArmOptions d;
        KF_CHECK(d.keyRecheck == KeyRecheckRule::EstimateV1);
        d.rounds = 1;
        d.brief = brief();
        d.candidateHook = [&](Composition& cand) { setNotes(cand, "KEYS", armFlipped); };
        auto byDefault = runArm(RevisionArm::Resample, "key_flip", start, span, d);
        KF_CHECK(byDefault.ok() && byDefault.value().json().dump() == v1.value().json().dump());
        KF_CHECK(v1.value().json().dump().find("key-recheck") == std::string::npos);
        KF_CHECK(keyRecheckRuleFromFlag("estimate-v1") == KeyRecheckRule::EstimateV1);
        KF_CHECK(keyRecheckRuleFromFlag("scale-share-v2") == KeyRecheckRule::ScaleShareV2);
        KF_CHECK(!keyRecheckRuleFromFlag("estimate_v1") && !keyRecheckRuleFromFlag(""));
    }

    // FR-008 (amendment 001): one round of the critique iteration takes the rule through IterationOptions::keyRecheck. The
    // round's candidate is planted (the iteration's test hook); applying, measuring, re-checking and deciding are the real
    // ones. LEAD holds the one G of the second half, KEYS the other notes, so moving LEAD up two semitones is the flip edit.
    // The critic measures velocity only: bar 1 stands out before and after, so the finding load is equal and the key
    // re-check alone decides. A round that ignores keyRecheck fails one of the two rules below.
    {
        const auto parsed = mgl::parseText(
            "MGL 1\nCOMPOSITION \"Key Flip Round\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 6 BARS\n"
            "THEME T { MOTIF C5 E5 G5 A5 C5 E5 G5 A5 D5 F5 B4 R }\n"
            "TRACK KEYS { ROLE PIANO; THEME T }\nTRACK LEAD { ROLE PIANO; THEME T }\n");
        KF_CHECK(parsed.ok());
        const auto realised = mgl::compile(*parsed.document, mgl::CompileOptions{});
        KF_CHECK(realised.ok());
        mgl::Project start{*parsed.document, *realised.composition};
        start.score.key = KeySignature{0, "major"};
        start.score.keyDeclared = true;
        const std::vector<int> pitches = basePitches();
        const Tick q = start.score.timeMap.ppq();
        for (auto& t : start.score.tracks) {
            t.notes.clear();
            for (std::size_t i = 0; i < pitches.size(); ++i) {
                if ((i == kOneG) != (t.name == "LEAD")) continue;
                Note n;
                n.id = start.score.nextId++;
                n.start = static_cast<Tick>(i) * q;
                n.duration = q;
                n.pitch = pitches[i];
                n.velocity = i < 4 ? 50 + 20 * static_cast<int>(i) : 90;
                t.notes.push_back(n);
            }
        }
        const Snapshot snap = buildSnapshot(start, {}, 1, 0);
        auto options = [] {
            IterationOptions o;
            o.maxRounds = 1;
            o.margin = 0.0;
            o.critic.metrics = {"expression.velocity_range"};
            o.brief = brief();
            o.candidateHook = [](RevisionResult& rev) {
                RevisionCandidate cand;
                cand.id = "planted";
                cand.track = "LEAD";
                cand.bar = 4;
                mgl::TxOp up;
                up.kind = mgl::TxOpKind::AdjustTrack;
                up.track = "LEAD";
                up.transpose = 2;
                cand.transaction.ops.push_back(up);
                rev = RevisionResult{};
                rev.candidates.push_back(cand);
            };
            return o;
        };
        IterationOptions o2 = options(), o1 = options();
        o2.keyRecheck = KeyRecheckRule::ScaleShareV2;
        o1.keyRecheck = KeyRecheckRule::EstimateV1;
        const IterationResult v2 = iterateCritique(snap, o2), v1 = iterateCritique(snap, o1), byDefault = iterateCritique(snap, options());
        KF_CHECK(v2.ok() && v1.ok() && byDefault.ok());
        std::printf("critique iteration stops: %s, %s\n", v2.stopDetail.c_str(), v1.stopDetail.c_str());
        KF_CHECK(v2.rounds.size() == 1 && v1.rounds.size() == 1);
        std::printf("critique round, scale_share_v2: %s\n", v2.rounds[0].reason.c_str());
        std::printf("critique round, estimate_v1: %s\n", v1.rounds[0].reason.c_str());
        KF_CHECK(v2.rounds[0].accepted && v2.acceptedRounds == std::vector<int>{1});
        const Json recorded2 = iterationResultToJson(v2)["rounds"].asArray()[0]["recheck"];
        KF_CHECK(recorded2["key_check"]["rule"].asString() == "scale_share_v2");
        KF_CHECK(recorded2["key_check"]["outcome"].asString() == "warning");
        KF_CHECK(recorded2["warnings"].isArray() && recorded2["warnings"].size() == 1);
        KF_CHECK(!v1.rounds[0].accepted && v1.acceptedRounds.empty());
        KF_CHECK(v1.rounds[0].reason == "rejected, rolled back: recheck: breaks key");
        const std::string recorded1 = iterationResultToJson(v1).dump();
        KF_CHECK(recorded1.find("key_check") == std::string::npos && recorded1.find("warnings") == std::string::npos);
        KF_CHECK(iterationResultToJson(byDefault).dump() == recorded1);
    }

    // Every option defaults to today's rule; the new one is named.
    {
        IterationOptions o;
        KF_CHECK(!o.candidateHook);  // no program sets it
        KF_CHECK(o.keyRecheck == KeyRecheckRule::EstimateV1);
        KF_CHECK(keyRecheckRuleName(KeyRecheckRule::EstimateV1) == "estimate_v1");
        KF_CHECK(keyRecheckRuleName(KeyRecheckRule::ScaleShareV2) == "scale_share_v2");
    }

    std::printf("mg4237_key_flip_recheck_check: OK\n");
    return 0;
}
