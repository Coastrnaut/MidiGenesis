// Qt-free MG-1389 check (specs/1389-mg-1389-a-b-player-musician-present): the A/B player's words.
// ac01: a two-order judge decision whose orders disagree reads "tie" with both orders and their picks; agreeing
//       (MG-5130: also on a tie), invalid, escalated, missing and other-pair readings read as the contract says.
//       ac01-planted: a stand-in that skips the disagreement step (shows the first order's pick) must be caught by the same oracle.
// ac02: the raw/aligned render labels with the count of changed settings, for a changed setting, no change and a track
//       only in B. ac02-planted: a listing without the labels must be caught.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/export/ab_audition.h"
#include "midigenesis/orchestration/pairwise_judge.h"

using namespace mg;

namespace {

int fail(const std::string& what) {
    std::fprintf(stderr, "ab_player_text_check: FAIL %s\n", what.c_str());
    return 1;
}
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

orch::OrderVerdict verdict(orch::JudgeOrder o, orch::JudgePick p, std::string code = {}) {
    orch::OrderVerdict v;
    v.order = o;
    v.pick = p;
    v.invalidCode = std::move(code);
    return v;
}
orch::PairDecision decide(orch::JudgePick aFirst, orch::JudgePick bFirst, orch::DisagreementPolicy policy = orch::DisagreementPolicy::Tie) {
    orch::JudgePolicy pol;
    pol.onDisagreement = policy;
    return orch::decidePair("pair-01", verdict(orch::JudgeOrder::AFirst, aFirst, aFirst == orch::JudgePick::Invalid ? "orch.judge.reply.schema" : ""),
                            verdict(orch::JudgeOrder::BFirst, bFirst), pol);
}

// The AC-1 oracle: a disagreeing decision reads tie, says the orders disagree and names both orders and their picks.
bool disagreementShown(const std::string& t) {
    return has(t, "Judge: tie") && has(t, "The two orders disagree") && has(t, "A shown first: picked A") && has(t, "B shown first: picked B") &&
           !has(t, "(the original)") && !has(t, "(the candidate)");
}
// Planted stand-in: the disagreement step skipped, the first order's pick shown as the verdict.
std::string skippedDisagreementText(const orch::PairDecision& d) {
    if (!d.verdicts.empty() && d.verdicts[0].pick == orch::JudgePick::A) return "Judge: A (the original).";
    return orch::judgeDecisionText(&d);
}

Composition song(int program) {
    Composition c;
    Track t;
    t.id = 1;
    t.name = "Bass";
    t.channel = 1;
    t.program = program;
    Note n;
    n.id = 100;
    n.start = 0;
    n.duration = 480;
    n.pitch = 40;
    n.velocity = 80;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}
std::string listing(const exporter::AbPair& p) {
    std::string t;
    for (const auto& l : exporter::abRenderLabels(p)) t += l + "\n";
    for (const auto& l : p.aligned) t += l + "\n";
    for (const auto& l : p.onlyInB) t += l + "\n";
    return t;
}
std::string skippedLabelsListing(const exporter::AbPair& p) {
    std::string t;
    for (const auto& l : p.aligned) t += l + "\n";
    return t;
}
// The AC-2 oracle for a pair with one changed setting.
bool labelled(const std::string& t) {
    return has(t, "A (original): raw render, its own settings") && has(t, "B (candidate): aligned render, 1 setting changed to A's") &&
           has(t, "Bass: program 33 -> 32 (A's)");
}

int ac01() {
    const orch::PairDecision flip = decide(orch::JudgePick::A, orch::JudgePick::B);
    if (!flip.flipped) return fail("fixture: the decision is not a flip");
    const std::string t = orch::judgeDecisionText(&flip, "pair-01");
    if (!disagreementShown(t)) return fail("disagreement not shown: " + t);
    const orch::PairDecision esc = decide(orch::JudgePick::A, orch::JudgePick::B, orch::DisagreementPolicy::Escalate);
    const std::string te = orch::judgeDecisionText(&esc);
    if (!has(te, "Judge: tie (sent for a further reading).") || !has(te, "disagree")) return fail("escalate: " + te);
    const orch::PairDecision agree = decide(orch::JudgePick::B, orch::JudgePick::B);
    const std::string ta = orch::judgeDecisionText(&agree);
    if (!has(ta, "Judge: B (the candidate). Both orders agree")) return fail("agree: " + ta);
    const orch::PairDecision tie = decide(orch::JudgePick::Tie, orch::JudgePick::Tie);  // MG-5130: both orders answer tie
    const std::string tt = orch::judgeDecisionText(&tie, "pair-01");
    if (tie.flipped || tt != "Judge: tie. Both orders agree (A shown first: answered tie; B shown first: answered tie).") return fail("tie: " + tt);
    const orch::PairDecision bad = decide(orch::JudgePick::Invalid, orch::JudgePick::B);
    const std::string tb = orch::judgeDecisionText(&bad);
    if (!has(tb, "Judge: no verdict.") || !has(tb, "A shown first (orch.judge.reply.schema)")) return fail("invalid: " + tb);
    const std::string tn = orch::judgeDecisionText(nullptr);
    if (tn != "Judge: no reading loaded for this pair.") return fail("none: " + tn);
    const std::string to = orch::judgeDecisionText(&agree, "pair-02");
    if (!has(to, "for pair pair-01, not this one; no verdict shown") || has(to, "the candidate")) return fail("other pair: " + to);
    std::printf("ab_player_text_check: OK ac01 (disagreeing orders read tie with both picks; agree, invalid, escalate, none and other pair as the contract)\n");
    return 0;
}

int ac01Planted() {
    const orch::PairDecision flip = decide(orch::JudgePick::A, orch::JudgePick::B);
    if (!disagreementShown(orch::judgeDecisionText(&flip))) return fail("the real text fails the oracle");
    if (disagreementShown(skippedDisagreementText(flip))) return fail("planted: the skipped disagreement step was not caught");
    std::printf("ab_player_text_check: OK planted ac01 (skipped disagreement step caught: a flipped reading shown as a winner)\n");
    return 0;
}

int ac02() {
    const Composition a = song(32), b = song(33);
    const exporter::AbPair changed = exporter::prepareAbPair(a, b, {}, "tokA", "candB");
    const std::string t = listing(changed);
    if (!labelled(t)) return fail("changed: " + t);
    const exporter::AbPair same = exporter::prepareAbPair(a, a, {}, "tokA", "candA");
    const auto ls = exporter::abRenderLabels(same);
    if (ls.size() != 2 || ls[1] != "B (candidate): aligned render, no setting changed" || !same.aligned.empty()) return fail("no change");
    Composition b2 = a;
    Track pad = a.tracks[0];
    pad.id = 2;
    pad.name = "Pad";
    pad.channel = 3;
    b2.tracks.push_back(pad);
    const exporter::AbPair extra = exporter::prepareAbPair(a, b2, {}, "tokA", "candC");
    if (extra.onlyInB.empty() || !has(listing(extra), "Pad")) return fail("only in B: " + listing(extra));
    std::printf("ab_player_text_check: OK ac02 (raw and aligned renders labelled; changed settings and tracks only in B listed)\n");
    return 0;
}

int ac02Planted() {
    const exporter::AbPair changed = exporter::prepareAbPair(song(32), song(33), {}, "tokA", "candB");
    if (!labelled(listing(changed))) return fail("the real listing fails the oracle");
    if (labelled(skippedLabelsListing(changed))) return fail("planted: the skipped labels were not caught");
    std::printf("ab_player_text_check: OK planted ac02 (skipped raw/aligned labels caught)\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(ab_player_text_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") return ac01();
    if (mode == "ac01-planted") return ac01Planted();
    if (mode == "ac02") return ac02();
    if (mode == "ac02-planted") return ac02Planted();
    std::fprintf(stderr, "usage: ab_player_text_check ac01|ac01-planted|ac02|ac02-planted\n");
    return 2;
}
