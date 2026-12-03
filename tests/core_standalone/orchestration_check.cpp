// Qt-free orchestration check (MG-202+): links only mg_core and runs in every preset including the core-only one,
// proving the orchestration module keeps the MG-009 / ADR 0003 boundary. Each orchestration feature appends a step.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/bass_specialist.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/context_compression.h"
#include "midigenesis/orchestration/critique_iteration.h"
#include "midigenesis/orchestration/counterpoint_specialist.h"
#include "midigenesis/orchestration/expression_specialist.h"
#include "midigenesis/orchestration/harmony_specialist.h"
#include "midigenesis/orchestration/lead_composer.h"
#include "midigenesis/orchestration/melody_specialist.h"
#include "midigenesis/orchestration/orchestrator.h"
#include "midigenesis/orchestration/percussion_specialist.h"
#include "midigenesis/orchestration/rhythm_specialist.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/theorist.h"
#include "midigenesis/orchestration/transition_specialist.h"
#include "midigenesis/orchestration/form_specialist.h"
#include "midigenesis/orchestration/genre_specialist.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/revision_specialist.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
const char* kPlan = "MGL 1\nCOMPOSITION \"Core check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

mg::mgl::TxOp program(int p) {
    mg::mgl::TxOp o;
    o.kind = mg::mgl::TxOpKind::AdjustTrack;
    o.track = "BASS";
    o.program = p;
    return o;
}
}  // namespace

MG_TEST_MAIN(orchestration_core_check) {
    namespace orch = mg::orch;
    auto parsed = mg::mgl::parseText(kPlan);
    CHECK(parsed.ok());
    mg::mgl::Project p;
    p.plan = *parsed.document;
    auto c = mg::mgl::compile(p.plan);
    CHECK(c.ok());
    p.score = *c.composition;

    // MG-202: stage/approve, stale refusal, lock refusal
    auto created = orch::CompositionState::create(p);
    CHECK(created.ok());
    auto& st = *created.state;
    auto s1 = st.current();
    auto a = orch::requestOn(*s1, "lead_composer", orch::ChangeKind::Transaction);
    a.transaction.ops = {program(40)};
    auto b = a;
    b.transaction.ops = {program(41)};
    auto pa = st.stage(a);
    auto pb = st.stage(b);
    CHECK(pa.ok() && pb.ok());
    CHECK(st.current() == s1);  // nothing applied before approval
    CHECK(st.approve({pa.pending->id, pa.pending->baseRevision, "user"}).ok());
    CHECK(st.approve({pb.pending->id, pb.pending->baseRevision, "user"}).error.code == "orch.state.stale");
    CHECK(st.current()->sequence == 2);
    auto lock = orch::requestOn(*st.current(), "user", orch::ChangeKind::LockUpdate);
    orch::LockEdit e;
    e.target = orch::LockTarget::Track;
    e.name = "BASS";
    lock.lockEdits = {e};
    auto pl = st.stage(lock);
    CHECK(pl.ok());
    CHECK(st.approve({pl.pending->id, pl.pending->baseRevision, "user"}).ok());
    auto locked = orch::requestOn(*st.current(), "lead_composer", orch::ChangeKind::Transaction);
    locked.transaction.ops = {program(42)};
    CHECK(!st.stage(locked).ok());
    CHECK(st.history().size() == 3);

    // MG-203: the lead composer plans offline, the plan compiles and is staged through a fresh state
    {
        orch::CompositionBrief brief;
        brief.genre = "synthwave";
        brief.durationSeconds = 120;
        auto lead = orch::planComposition(brief);
        CHECK(lead.ok());
        CHECK(lead.plan->provenance.source == orch::ProvenanceSource::Offline);
        CHECK(mg::mgl::compile(lead.plan->plan).ok());
        auto fresh = orch::CompositionState::create(p);
        CHECK(fresh.ok());
        auto staged = fresh.state->stage(orch::leadProposal(*lead.plan, *fresh.state->current()));
        CHECK(staged.ok());
        CHECK(fresh.state->approve({staged.pending->id, staged.pending->baseRevision, "user"}).ok());
        for (const auto& chk : orch::checkIntent(fresh.state->current()->project.plan, lead.plan->leadConstraints, lead.plan->genre))
            CHECK(chk.status != orch::CheckStatus::Violated);
    }

    // MG-204: the theorist links every finding to a score chord; its proposal (if any) stages
    {
        auto fresh = orch::CompositionState::create(p);
        CHECK(fresh.ok());
        const auto snap = fresh.state->current();
        const auto review = orch::reviewHarmony(*snap);
        CHECK(review.chords.size() == snap->project.score.chords.size());
        for (const auto& f : review.findings) {
            CHECK(f.chordIndex < snap->project.score.chords.size());
            CHECK(f.chord == snap->project.score.chords[f.chordIndex].symbol);
            CHECK(f.explanation.find(f.chord) != std::string::npos);
        }
        if (auto prop = orch::theoristProposal(review, *snap)) CHECK(fresh.state->stage(*prop).ok());
    }

    // MG-205: hook candidates stay in range; a revision preserves its head motif
    {
        orch::MelodyRequest req;
        req.key = mg::KeySignature{0, "major"};
        req.low = 60;
        req.high = 79;
        auto hooks = orch::generateHooks(req);
        CHECK(hooks.ok() && !hooks.candidates.empty());
        for (const auto& m : hooks.candidates)
            for (const auto& n : m.notes) CHECK(n.pitch && *n.pitch >= 60 && *n.pitch <= 79);
        orch::RevisionConstraints rc;
        rc.preserveHead = 2;
        rc.endOnTonic = true;
        auto rev = orch::reviseTheme(hooks.candidates.front().notes, rc, req);
        CHECK(rev.ok());
        for (const auto& m : rev.candidates) CHECK(orch::headPreserved(hooks.candidates.front().notes, m.notes, 2));
    }

    // MG-206: the harmony specialist links every chord to its bar; a candidate keeps locks and stages
    {
        auto fresh = orch::CompositionState::create(p);
        CHECK(fresh.ok());
        const auto snap = fresh.state->current();
        const auto review = orch::reviewHarmonyPlan(*snap);
        CHECK(review.chords.size() == snap->project.score.chords.size());
        for (const auto& h : review.chords) CHECK(h.chord == snap->project.score.chords[h.index].symbol);
        CHECK(orch::voicingProblem({48, 52, 55}, 0, {0, 4, 7}).empty());
        CHECK(!orch::voicingProblem({48, 53, 55}, 0, {0, 4, 7}).empty());
        auto plan = orch::planProgressions(*snap, {});
        CHECK(plan.ok() && !plan.candidates.empty());
        auto staged = fresh.state->stage(orch::harmonyProposal(*snap, plan.candidates.front()));
        CHECK(staged.ok());
        CHECK(fresh.state->approve({staged.pending->id, staged.pending->baseRevision, "user"}).ok());
    }

    // MG-207: the rhythm specialist's 6/8 grid weights; a distinct candidate stages
    {
        CHECK((orch::metricGrid(6, 8, 96).weights == std::vector<int>{4, 0, 1, 0, 1, 0, 2, 0, 1, 0, 1, 0}));
        auto fresh = orch::CompositionState::create(p);
        CHECK(fresh.ok());
        const auto snap = fresh.state->current();
        CHECK(!orch::reviewRhythm(*snap).profiles.empty());
        orch::RhythmRequest req;
        req.track = "MEL";
        req.section = "A";
        req.candidates = 2;
        req.strategies = {"rg_additive_grouping", "rg_hocket", "rg_complementary"};
        auto res = orch::proposeRhythms(*snap, req);
        CHECK(res.ok() && !res.candidates.empty());
        auto staged = fresh.state->stage(orch::rhythmProposal(*snap, res.candidates.front()));
        CHECK(staged.ok());
    }

    // MG-208: the bass specialist reviews BASS against harmony; a candidate stays in register and stages
    {
        auto fresh = orch::CompositionState::create(p);
        CHECK(fresh.ok());
        const auto snap = fresh.state->current();
        const auto review = orch::analyseBass(*snap);
        CHECK(review.error.empty() && review.bassTrack == "BASS");
        orch::BassRequest req;
        req.section = "A";
        req.candidates = 2;
        auto res = orch::proposeBassLines(*snap, req);
        CHECK(res.ok() && !res.candidates.empty());
        CHECK(res.candidates.front().measures.collisions == 0);
        auto staged = fresh.state->stage(orch::bassProposal(*snap, res.candidates.front()));
        CHECK(staged.ok());
    }

    // MG-209: GM percussion keys; a drum part for a plan with drums is playable and stages
    {
        CHECK(orch::isGmPercussionKey(36) && !orch::isGmPercussionKey(82));
        auto drumsPlan = mg::mgl::parseText("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | G }\n"
                                            "TRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n");
        CHECK(drumsPlan.ok());
        mg::mgl::Project dp;
        dp.plan = *drumsPlan.document;
        auto dc = mg::mgl::compile(dp.plan);
        CHECK(dc.ok());
        dp.score = *dc.composition;
        auto fresh = orch::CompositionState::create(dp);
        CHECK(fresh.ok());
        const auto snap = fresh.state->current();
        CHECK(orch::analysePercussion(*snap).error.empty());
        orch::PercRequest req;
        req.section = "A";
        req.candidates = 2;
        auto res = orch::proposeGrooves(*snap, req);
        CHECK(res.ok() && !res.candidates.empty());
        auto staged = fresh.state->stage(orch::percussionProposal(*snap, res.candidates.front()));
        CHECK(staged.ok());
    }

    // MG-210: counterpoint styles; a two-voice strings plan is reviewed and a style-clean candidate stages
    {
        CHECK(orch::counterpointStyle("species").has_value() && !orch::counterpointStyle("baroque").has_value());
        auto cpPlan = mg::mgl::parseText("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
                                         "TRACK STRINGS { ENGINE cpx_second_species; ROLE strings; REGISTER C3..C6 }\n");
        CHECK(cpPlan.ok());
        mg::mgl::Project cp;
        cp.plan = *cpPlan.document;
        auto cc = mg::mgl::compile(cp.plan);
        CHECK(cc.ok());
        cp.score = *cc.composition;
        auto fresh = orch::CompositionState::create(cp);
        CHECK(fresh.ok());
        const auto snap = fresh.state->current();
        CHECK(orch::analyseCounterpoint(*snap).error.empty());
        orch::CpRequest req;
        req.track = "STRINGS";
        req.section = "A";
        req.candidates = 2;
        req.style = *orch::counterpointStyle("free");
        auto res = orch::proposeCounterpoint(*snap, req);
        CHECK(res.ok() && !res.candidates.empty());
        CHECK(res.candidates.front().measures.crossings == 0 && res.candidates.front().measures.violations == 0);
        auto staged = fresh.state->stage(orch::counterpointProposal(*snap, res.candidates.front()));
        CHECK(staged.ok());
    }

    // MG-211: orchestra layers; an arrangement is reviewed and an in-range string texture stages
    {
        mg::Track lead;
        lead.role = mg::TrackRole::Lead;
        CHECK(orch::orchestraLayer(lead) == orch::OrcLayer::Foreground);
        auto orcPlan = mg::mgl::parseText("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
                                          "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
                                          "TRACK STRINGS { ENGINE ot_register_partition; ROLE strings; REGISTER G3..G5 }\n");
        CHECK(orcPlan.ok());
        mg::mgl::Project op;
        op.plan = *orcPlan.document;
        auto oc = mg::mgl::compile(op.plan);
        CHECK(oc.ok());
        op.score = *oc.composition;
        auto fresh = orch::CompositionState::create(op);
        CHECK(fresh.ok());
        const auto snap = fresh.state->current();
        CHECK(orch::analyseOrchestration(*snap).error.empty());
        orch::OrcRequest req;
        req.track = "STRINGS";
        req.section = "A";
        req.candidates = 2;
        auto res = orch::proposeOrchestration(*snap, req);
        CHECK(res.ok() && !res.candidates.empty());
        auto staged = fresh.state->stage(orch::orchestrationProposal(*snap, res.candidates.front()));
        CHECK(staged.ok());
    }

    // MG-212: metric weights; a melody is profiled and a crescendo plan revision stages
    {
        auto exPlan = mg::mgl::parseText("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
                                         "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n");
        CHECK(exPlan.ok());
        mg::mgl::Project ep;
        ep.plan = *exPlan.document;
        auto ec = mg::mgl::compile(ep.plan);
        CHECK(ec.ok());
        ep.score = *ec.composition;
        CHECK(orch::expressionWeight(ep.score, 0) == 3 && orch::expressionWeight(ep.score, 48) == 0);
        auto fresh = orch::CompositionState::create(ep);
        CHECK(fresh.ok());
        const auto snap = fresh.state->current();
        CHECK(orch::analyseExpression(*snap).error.empty());
        orch::ExprRequest req;
        req.track = "LEAD";
        req.section = "A";
        req.shape = "crescendo";
        auto res = orch::proposeExpression(*snap, req);
        CHECK(res.ok() && res.candidates.size() == 1);
        auto staged = fresh.state->stage(orch::expressionProposal(*snap, res.candidates.front()));
        CHECK(staged.ok());
    }

    // MG-213: transition devices; a two-section plan has one boundary and a window bridge stages
    {
        CHECK(orch::trDeviceStrategy(orch::TrDevice::Fill) == "tr_drum_fill");
        auto trPlan = mg::mgl::parseText("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS { ENERGY 0.3 }\nSECTION B 4 BARS { ENERGY 0.8 }\n"
                                         "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n");
        CHECK(trPlan.ok());
        mg::mgl::Project tp;
        tp.plan = *trPlan.document;
        auto tc = mg::mgl::compile(tp.plan);
        CHECK(tc.ok());
        tp.score = *tc.composition;
        auto fresh = orch::CompositionState::create(tp);
        CHECK(fresh.ok());
        const auto snap = fresh.state->current();
        const auto review = orch::analyseTransitions(*snap);
        CHECK(review.error.empty() && review.boundaries.size() == 1);
        orch::TrRequest req;
        req.into = "B";
        req.track = "LEAD";
        req.candidates = 2;
        auto res = orch::proposeTransitions(*snap, req);
        CHECK(res.ok() && !res.candidates.empty() && res.candidates.front().outOfRange == 0);
        auto staged = fresh.state->stage(orch::transitionProposal(*snap, res.candidates.front()));
        CHECK(staged.ok());
    }

    // MG-214: form devices; a three-section plan has a review and a contrast candidate stages
    {
        CHECK(orch::formDeviceName(orch::FormDevice::Development) == "development");
        auto fmPlan = mg::mgl::parseText("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS { ENERGY 0.3 }\nSECTION B 4 BARS { ENERGY 0.8 }\n"
                                         "SECTION A2 4 BARS { ENERGY 0.5 }\nHARMONY { C | Am | F | G }\n"
                                         "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n");
        CHECK(fmPlan.ok());
        mg::mgl::Project fp;
        fp.plan = *fmPlan.document;
        auto fc = mg::mgl::compile(fp.plan);
        CHECK(fc.ok());
        fp.score = *fc.composition;
        auto fresh = orch::CompositionState::create(fp);
        CHECK(fresh.ok());
        const auto snap = fresh.state->current();
        const auto review = orch::analyseForm(*snap);
        CHECK(review.error.empty() && review.sections.size() == 3 && review.climax == "B");
        orch::FormRequest req;
        req.device = "contrast";
        req.section = "B";
        req.reference = "A";
        req.track = "LEAD";
        req.candidates = 1;
        auto res = orch::proposeForm(*snap, req);
        CHECK(res.ok() && !res.candidates.empty() && res.candidates.front().confirmed);
        auto staged = fresh.state->stage(orch::formProposal(*snap, res.candidates.front()));
        CHECK(staged.ok());
    }

    // MG-215: artist references refused; a house review lists the tempo target and a tempo candidate stages
    {
        CHECK(orch::artistReference("in the style of someone").has_value());
        auto gnPlan = mg::mgl::parseText("MGL 1\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
                                         "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n");
        CHECK(gnPlan.ok());
        mg::mgl::Project gp;
        gp.plan = *gnPlan.document;
        auto gc = mg::mgl::compile(gp.plan);
        CHECK(gc.ok());
        gp.score = *gc.composition;
        auto fresh = orch::CompositionState::create(gp);
        CHECK(fresh.ok());
        const auto snap = fresh.state->current();
        orch::GenreOptions go;
        go.profile = "house";
        const auto review = orch::analyseGenre(*snap, go);
        CHECK(review.error.empty() && !review.targets.empty() && review.targets.front().id == "tempo" && review.targets.front().status == "missed");
        orch::GenreRequest req;
        req.profile = "house";
        req.targets = {"tempo"};
        auto res = orch::proposeGenre(*snap, req);
        CHECK(res.ok() && res.candidates.size() == 1);
        auto staged = fresh.state->stage(orch::genreProposal(*snap, res.candidates.front()));
        CHECK(staged.ok());
    }

    // MG-216: an independent critique of a compiled plan is bounded, honest and converts to a valid MG-281 critique
    {
        auto crPlan = mg::mgl::parseText("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G }\n"
                                         "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n");
        CHECK(crPlan.ok());
        mg::mgl::Project cp;
        cp.plan = *crPlan.document;
        auto cc = mg::mgl::compile(cp.plan);
        CHECK(cc.ok());
        cp.score = *cc.composition;
        const auto snap = orch::buildSnapshot(cp, {}, 1, 0);
        orch::CriticOptions co;
        co.flagThreshold = 0.05;
        const auto report = orch::critique(orch::criticInputFrom(snap), co);
        CHECK(report.error.empty() && report.findings.size() <= orch::kMaxCriticFindings);
        for (const auto& f : report.findings) CHECK(!orch::claimsListening(f.text) && f.bar >= 1);
        CHECK(mg::evo::critiqueFromJson(mg::evo::critiqueToJson(orch::toCritique(report))).ok());
    }

    // MG-217: critic findings of a compiled plan produce a bounded revision result whose first patch stages
    {
        auto rvPlan = mg::mgl::parseText("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G }\n"
                                         "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n");
        CHECK(rvPlan.ok());
        mg::mgl::Project rp;
        rp.plan = *rvPlan.document;
        auto rc = mg::mgl::compile(rp.plan);
        CHECK(rc.ok());
        rp.score = *rc.composition;
        auto fresh = orch::CompositionState::create(rp);
        CHECK(fresh.ok());
        const auto snap = fresh.state->current();
        orch::CriticOptions co;
        co.flagThreshold = 0.05;
        const auto report = orch::critique(orch::criticInputFrom(*snap), co);
        CHECK(report.error.empty());
        const auto res = orch::proposeRevisions(*snap, report);
        CHECK(res.candidates.size() <= 4 * 2);
        if (res.ok()) {
            auto staged = fresh.state->stage(orch::revisionProposal(*snap, res.candidates.front()));
            CHECK(staged.ok());
        } else {
            CHECK(res.error.code == "orch.revision.infeasible" || res.error.code == "orch.revision.no_findings");
        }
    }

    // MG-218: a default coordinated session leaves the score unchanged (staging only) and ends with a final status
    {
        auto cp = mg::mgl::parseText("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G }\n"
                                     "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n"
                                     "TRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n");
        CHECK(cp.ok());
        mg::mgl::Project pp;
        pp.plan = *cp.document;
        auto pc = mg::mgl::compile(pp.plan);
        CHECK(pc.ok());
        pp.score = *pc.composition;
        auto fresh = orch::CompositionState::create(pp);
        CHECK(fresh.ok());
        const auto before = fresh.state->current()->contentRevision;
        orch::Coordinator coord(*fresh.state, {});
        const auto status = coord.run();
        CHECK(status == orch::SessionStatus::Completed);
        CHECK(fresh.state->current()->contentRevision == before);
        CHECK(!coord.log().entries().empty() && coord.log().entries().back().event == "status");
        CHECK(orch::builtinRoleProfiles().size() >= 20);

        // MG-219: a bounded critique iteration on a private copy leaves the shared state unchanged
        orch::IterationOptions io;
        io.maxRounds = 2;
        io.critic.flagThreshold = 0.05;
        const auto it = orch::iterateCritique(*fresh.state->current(), io);
        CHECK(it.ok());
        CHECK(it.rounds.size() <= 2);
        CHECK(it.stop != orch::IterationStop::None);
        CHECK(fresh.state->current()->contentRevision == before);

        // MG-220: a bounded context summary keeps the lock and reference ids
        orch::ContextOptions co;
        co.maxBytes = 4096;
        const auto ctx = orch::compressContext(*fresh.state->current(), co);
        CHECK(ctx.ok());
        CHECK(ctx.bytes <= 4096);
        CHECK(ctx.context["revision"].asString() == before);
        CHECK(ctx.context["tracks"].asArray().size() == 3);
    }

    std::printf("orchestration_check: OK\n");
    return 0;
}
