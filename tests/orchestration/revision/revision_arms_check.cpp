// MG-682 (R6-037) core.r6_revision_arms: located repair and resample at the same evaluation budget on scripted
// failed-constraint cases (the first up to 3 R6-004 songs with a pitched ENGINE track and section whose highest or
// lowest note moves with the seed; max_pitch or min_pitch set to the best extreme of the round seeds 1001..1008,
// beyond the seed-1 extreme; brief = the song's sidecar). Both arms record 8 rounds and 8
// evaluations with a per-round curve; runs are deterministic; the round limit 1..8 is enforced; stop-on-satisfied
// reports unused rounds; comparisons refuse different budgets or cases; every located-repair round keeps the hash of
// the notes outside its span and a planted leak is refused; every accepted round passes the MG-674 re-check and a
// planted brief-breaking candidate (tempo moved 30 BPM) is refused. MG-4158: every run starts from the seed-1 song,
// given as the start (the test's input, not an option of the product); a hand edit of another track in the start is in
// both arms' best song, and a start whose tempo or tracks the plan does not describe is refused (revision.start_mismatch).
//   mg_core_tests r6_revision_arms_check ROOT
// mg_core only (Qt-free), offline, writes nothing.
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/orchestration/revision_arms.h"

namespace {
namespace fs = std::filesystem;
std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}
std::string lower(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_revision_arms_check, int argc, char** argv) {
    using namespace mg;
    using namespace mg::orch;
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_revision_arms_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    int failures = 0;
    auto fail = [&](const std::string& s) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", s.c_str());
    };

    int cases = 0, leakRefusals = 0, recheckRefusals = 0, accepted = 0;
    std::vector<std::string> ids;
    for (const auto& e : fs::directory_iterator(root / "tests/fixtures/r6/main/songs"))
        if (e.path().extension() == ".mgl") ids.push_back(e.path().stem().string());
    std::sort(ids.begin(), ids.end());
    for (const std::string& idText : ids) {
        if (cases == 3) break;
        const char* id = idText.c_str();
        const auto parsed = mgl::parseText(readFile(root / "tests/fixtures/r6/main/songs" / (std::string(id) + ".mgl")));
        if (!parsed.ok()) {
            fail(std::string(id) + ": does not parse");
            continue;
        }
        const mgl::Document& plan = *parsed.document;
        auto brief = analysis::adherenceTargetsFromText(readFile(root / "tests/fixtures/r6/main/sidecars" / (std::string(id) + ".targets.json")));
        if (!brief.ok()) {
            fail(std::string(id) + ": sidecar brief does not load: " + brief.error().code);
            continue;
        }
        const auto initial = mgl::compile(plan, mgl::CompileOptions{});
        std::vector<Composition> roundSongs;  // the round seeds 1001..1008 realised whole
        for (std::uint64_t seed = 1001; seed <= 1008; ++seed) {
            mgl::CompileOptions co;
            co.seed = seed;
            const auto r = mgl::compile(plan, co);
            if (r.ok()) roundSongs.push_back(*r.composition);
        }
        const auto tl = mgl::buildTimeline(plan);
        if (!initial.ok() || roundSongs.size() != 8 || !tl.ok()) {
            fail(std::string(id) + ": no seed-1 or round-seed realisation");
            continue;
        }
        const mgl::Project start{plan, *initial.composition};  // MG-4158: the song the arms revise
        // The extreme pitch of a track in a span: highest (sign +1) or lowest (sign -1, returned negated); -1000 = no note.
        auto extremeIn = [](const Composition& song, const std::string& name, Tick s0, Tick s1, int sign) {
            int top = -1000;
            for (const auto& x : song.tracks)
                if (x.name == name)
                    for (const Note& n : x.notes)
                        if (n.start >= s0 && n.start < s1) top = std::max(top, sign * n.pitch);
            return top;
        };
        // The scripted case: the first pitched ENGINE track and section whose seed-1 highest note lies above the lowest
        // highest note any round seed realises there; max_pitch = that lowest highest note. The seed-1 realisation
        // fails and the constraint is reachable at the budget (a seed-independent engine never qualifies).
        LocatedConstraint c;
        bool found = false;
        for (const auto& t : plan.tracks) {
            const std::string role = lower(t.role.value_or(""));
            if (!t.engine || role == "drums" || role == "percussion") continue;
            int bar = 1;
            for (const auto& s : plan.sections) {
                const Tick s0 = tl.timeline->barStart(bar).value(), s1 = tl.timeline->barStart(bar + s.bars).value();
                for (int sign : {+1, -1}) {
                    const int top1 = extremeIn(*initial.composition, t.name, s0, s1, sign);
                    int best = 1000;
                    for (const auto& song : roundSongs) {
                        const int top = extremeIn(song, t.name, s0, s1, sign);
                        if (top > -1000) best = std::min(best, top);
                    }
                    if (top1 > -1000 && best < top1) {
                        c.track = t.name;
                        c.fromBar = bar;
                        c.toBar = bar + s.bars - 1;
                        c.kind = sign > 0 ? "max_pitch" : "min_pitch";
                        c.bound = sign * best;
                        found = true;
                        break;
                    }
                }
                if (found) break;
                bar += s.bars;
            }
            if (found) break;
        }
        if (!found) {
            std::printf("%s: no revisable pitched ENGINE track (every pitched engine gives the same extremes for seeds 1 and 1001..1008)\n", id);
            continue;
        }
        std::printf("case %s: %s %s bars %d..%d bound %d\n", id, c.track.c_str(), c.kind.c_str(), c.fromBar, c.toBar, c.bound);
        ++cases;
        auto d0 = constraintDistance(c, plan, *initial.composition);
        if (!d0.ok() || d0.value() == 0) fail(std::string(id) + ": the scripted case does not fail at round 0");

        ArmOptions o;
        o.rounds = 8;
        o.brief = brief.value();
        std::vector<ArmRecord> records;
        for (RevisionArm arm : {RevisionArm::LocatedRepair, RevisionArm::Resample}) {
            auto r1 = runArm(arm, id, start, c, o), r2 = runArm(arm, id, start, c, o);
            const std::string tag = std::string(id) + " " + revisionArmName(arm);
            if (!r1.ok() || !r2.ok()) {
                fail(tag + ": refused: " + (r1.ok() ? r2.error().message : r1.error().message));
                continue;
            }
            const ArmRecord& r = r1.value();
            if (r.json().dump() != r2.value().json().dump()) fail(tag + ": two runs differ");
            if (!r.refused.empty()) fail(tag + ": arm refused: " + r.refused);
            if (r.budget != 8 || r.roundsRun != 8 || r.evaluations != 8 || r.unusedRounds != 0 || r.curve.size() != 8)
                fail(tag + ": not 8 rounds / 8 evaluations / 8 curve points");
            if (r.initialDistance != d0.value()) fail(tag + ": wrong initial distance");
            for (std::size_t k = 0; k < r.rounds.size(); ++k) {
                const ArmRound& rd = r.rounds[k];
                if (rd.seed != 1000 + k + 1) fail(tag + ": round seed is not base + round");
                if (k > 0 && r.curve[k] > r.curve[k - 1]) fail(tag + ": the best distance rose");
                if (arm == RevisionArm::LocatedRepair && rd.refusal != "span_leak" && rd.hashBefore != rd.hashAfter)
                    fail(tag + ": span hash changed without a refusal");
                if (arm == RevisionArm::LocatedRepair && (rd.hashBefore.empty() || rd.hashBefore != rd.hashAfter))
                    fail(tag + ": located repair changed a note outside its span in round " + std::to_string(rd.index));
                if (rd.accepted) {
                    ++accepted;
                    if (rd.recheck.isNull() || rd.recheck["refused"].asBool()) fail(tag + ": an accepted round has no kept re-check");
                }
            }
            if (r.finalDistance > r.initialDistance) fail(tag + ": final distance above initial");
            std::printf("%s\n", r.json().dump().c_str());
            records.push_back(r);
        }
        if (records.size() == 2) {
            auto cmp = compareArms(records[0], records[1]);
            if (!cmp.ok()) fail(std::string(id) + ": matched arms not comparable: " + cmp.error().message);
            ArmRecord shorter = records[1];
            shorter.budget = 4;
            shorter.evaluations = 4;
            auto bad = compareArms(records[0], shorter);
            if (bad.ok() || bad.error().code != "revision.budget_mismatch") fail(std::string(id) + ": a budget mismatch is not refused");
            ArmRecord other = records[1];
            other.caseId = "other";
            auto badCase = compareArms(records[0], other);
            if (badCase.ok() || badCase.error().code != "revision.case_mismatch") fail(std::string(id) + ": a case mismatch is not refused");
        }

        // Round limit and stop-on-satisfied.
        for (int bad : {0, 9}) {
            ArmOptions b = o;
            b.rounds = bad;
            auto r = runArm(RevisionArm::Resample, id, start, c, b);
            if (r.ok() || r.error().code != "revision.bad_options") fail(std::string(id) + ": round limit " + std::to_string(bad) + " not refused");
        }
        {
            LocatedConstraint easy = c;
            easy.bound = 127;  // satisfied at the start
            ArmOptions s = o;
            s.stopOnSatisfied = true;
            auto r = runArm(RevisionArm::Resample, id, start, easy, s);
            if (!r.ok() || r.value().roundsRun != 0 || r.value().unusedRounds != 8 || !r.value().satisfied)
                fail(std::string(id) + ": stop-on-satisfied does not report 8 unused rounds");
        }

        // MG-4158: the arms start from the song they are given. One note of another track is changed by hand in the start;
        // the best song of both arms has it (planted: the plan's own seed-1 song, the old start, does not).
        {
            mgl::Project edited = start;
            StableId editedId = 0;
            int editedPitch = 0;
            for (auto& t : edited.score.tracks)
                if (t.name != c.track && !t.notes.empty()) {
                    Note& n = t.notes.front();
                    n.pitch = n.pitch == 60 ? 61 : 60;
                    editedId = n.id;
                    editedPitch = n.pitch;
                    break;
                }
            auto pitchOf = [&](const Composition& song) {
                for (const auto& t : song.tracks)
                    for (const Note& n : t.notes)
                        if (n.id == editedId) return n.pitch;
                return -1;
            };
            if (editedId == 0) fail(std::string(id) + ": no other track to edit");
            if (pitchOf(start.score) == editedPitch) fail(std::string(id) + ": planted old start already has the edit");
            for (RevisionArm arm : {RevisionArm::LocatedRepair, RevisionArm::Resample}) {
                auto r = runArm(arm, id, edited, c, o);
                if (!r.ok() || !r.value().best) fail(std::string(id) + " " + revisionArmName(arm) + ": edited start refused");
                else if (pitchOf(r.value().best->score) != editedPitch)
                    fail(std::string(id) + " " + revisionArmName(arm) + ": the hand edit is not in the best song");
            }
            mgl::Project otherTempo = start;
            otherTempo.score.timeMap.setTempo(0, 200.0);
            auto t = runArm(RevisionArm::LocatedRepair, id, otherTempo, c, o);
            if (t.ok() || t.error().code != "revision.start_mismatch") fail(std::string(id) + ": a start with another tempo is not refused");
            mgl::Project extra = start;
            Track added;
            added.name = "BY_HAND";
            added.id = extra.score.allocateId();
            Note an;
            an.id = extra.score.allocateId();
            an.start = 0;
            an.duration = 480;
            an.pitch = 60;
            an.velocity = 90;
            added.notes.push_back(an);
            extra.score.tracks.push_back(added);
            LocatedConstraint onIt = c;
            onIt.track = "BY_HAND";
            auto x = runArm(RevisionArm::Resample, id, extra, onIt, o);
            if (x.ok() || x.error().code != "revision.start_mismatch") fail(std::string(id) + ": a part the plan does not have is not refused");
        }
        // Planted leak: one note of another track moves in every candidate.
        {
            ArmOptions leak = o;
            const std::string located = c.track;
            leak.candidateHook = [located](Composition& song) {
                for (auto& t : song.tracks)
                    if (t.name != located && !t.notes.empty()) {
                        t.notes.front().pitch = t.notes.front().pitch == 60 ? 61 : 60;
                        return;
                    }
            };
            auto r = runArm(RevisionArm::LocatedRepair, id, start, c, leak);
            if (!r.ok()) fail(std::string(id) + ": leak run refused");
            else {
                for (const auto& rd : r.value().rounds) {
                    if (rd.refusal == "span_leak") ++leakRefusals;
                    else fail(std::string(id) + ": a leaking round was not refused");
                    if (rd.accepted) fail(std::string(id) + ": a leaking round was accepted");
                }
                if (r.value().finalDistance != r.value().initialDistance) fail(std::string(id) + ": the best changed under a leak");
            }
        }
        // Planted brief break: every candidate's tempo moves 30 BPM away from the brief (tempo no longer met).
        {
            ArmOptions cut = o;
            const double tempo = brief.value().tempo.value_or(120.0);
            cut.candidateHook = [tempo](Composition& song) { song.timeMap.setTempo(0, tempo + 30.0); };
            auto r = runArm(RevisionArm::Resample, id, start, c, cut);
            if (!r.ok()) fail(std::string(id) + ": brief-break run refused");
            else
                for (const auto& rd : r.value().rounds) {
                    if (rd.refusal == "recheck_broken") ++recheckRefusals;
                    else fail(std::string(id) + ": a brief-breaking round was not refused (" + rd.refusal + ")");
                    if (rd.accepted) fail(std::string(id) + ": a brief-breaking round was accepted");
                }
        }
    }
    if (cases < 2) fail("expected at least 2 scripted cases");
    if (accepted == 0) fail("no arm improved any case: the comparison would be degenerate");
    if (failures) {
        std::fprintf(stderr, "r6_revision_arms_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_revision_arms_check: OK cases %d, both arms 8 rounds each, %d accepted rounds, %d leak refusals, %d re-check refusals\n", cases,
                accepted, leakRefusals, recheckRefusals);
    return 0;
}
