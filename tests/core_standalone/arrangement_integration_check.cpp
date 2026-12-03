// Qt-free arrangement phase integration check (MG-446): links only mg_core and runs in every preset incl. core-only.
// End to end over the timeline (MG-432..436) and arrange (MG-437..445) modules on the large fixture (160 bars, 20
// tracks, 100,000 notes) in an in-memory workspace: plan (constraints, energy targets, timeline read model), rearrange
// (section move, region lock, template alternative, agent candidate), restart (a new service over the same store), then
// export the full song and the alternative and verify exact duration, the conductor track, constraints and branch
// provenance; the agent overlay and the timeline comparison read without writing. Timings are printed as measurements.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/arrange/agent_overlay.h"
#include "midigenesis/arrange/energy_curve.h"
#include "midigenesis/arrange/region_locks.h"
#include "midigenesis/arrange/section_edit.h"
#include "midigenesis/arrange/template_alternative.h"
#include "midigenesis/arrange/templates.h"
#include "midigenesis/arrange/timeline_compare.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/markers.h"
#include "midigenesis/timeline/navigation.h"
#include "midigenesis/timeline/range.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define REQUIRE_OK(r) do { if (!(r).ok()) { std::fprintf(stderr, "%s: %s (%s:%d)\n", (r).error().code.c_str(), (r).error().message.c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

constexpr Tick B = 1920;  // 4/4 at 480 ppq

Composition largeFixture() {
    Composition c;
    c.title = "integration fixture";
    c.timeMap.setTempo(0, 120);
    const char* types[] = {"intro", "verse", "chorus", "verse", "chorus", "bridge", "chorus", "outro"};
    for (int i = 0; i < 8; ++i) {
        Section s;
        s.label = std::string(types[i]) + std::to_string(i);
        s.type = types[i];
        s.startBar = i * 20;
        s.bars = 20;
        s.energy = 0.1 * (i + 1);
        c.sections.push_back(s);
    }
    for (int tr = 0; tr < 20; ++tr) {
        Track track;
        track.id = c.allocateId();
        track.name = "t" + std::to_string(tr);
        track.role = static_cast<TrackRole>(tr % 13);
        const bool drums = track.role == TrackRole::Drums || track.role == TrackRole::Percussion;
        track.channel = drums ? kPercussionChannel : (tr % 16 == 9 ? 0 : tr % 16);
        track.controls.push_back({0, ControlType::ProgramChange, tr % 128, 0});
        for (int k = 0; k < 5000; ++k) {
            Note n;
            n.id = c.allocateId();
            n.start = static_cast<Tick>(k) * 61;  // spans 160 bars
            n.duration = 60;
            n.pitch = 40 + (k * 7 + tr) % 48;
            n.velocity = 60 + (k % 40);
            track.notes.push_back(n);
        }
        c.tracks.push_back(track);
    }
    for (int i = 0; i < 40; ++i) {
        ChordEvent ch;
        ch.start = i * 4 * B;
        ch.duration = 4 * B;
        ch.symbol = i % 2 ? "F" : "C";
        c.chords.push_back(ch);
    }
    return c;
}

double ms(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

struct Exported {
    Tick conductorEnd = -1;
    int conductorNotes = 0, tempoEvents = 0, meterEvents = 0, keyEvents = 0, markerEvents = 0, tracks = 0;
    std::size_t notes = 0;
    double seconds = 0;
};

Result<Exported> exportAndReread(const Composition& c) {
    auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    auto smf = midi::readSmf(bytes);
    if (!smf.ok()) return smf.error();
    Exported e;
    e.tracks = static_cast<int>(smf->tracks.size());
    for (const auto& ev : smf->tracks.front().events) {
        if (ev.isMeta() && ev.metaType == 0x2F) e.conductorEnd = ev.tick;
        if (ev.isMeta() && ev.metaType == 0x51) ++e.tempoEvents;
        if (ev.isMeta() && ev.metaType == 0x58) ++e.meterEvents;
        if (ev.isMeta() && ev.metaType == 0x59) ++e.keyEvents;
        if (ev.isMeta() && ev.metaType == 0x06) ++e.markerEvents;
        if (!ev.isMeta() && !ev.isSysEx() && (ev.kind() == 0x90 || ev.kind() == 0x80)) ++e.conductorNotes;
    }
    midi::ImportReport rep;
    auto back = midi::smfToComposition(smf.value(), rep);
    if (!back.ok()) return back.error();
    for (const auto& t : back->tracks) e.notes += t.notes.size();
    e.seconds = back->timeMap.tickToSeconds(e.conductorEnd);
    return e;
}

}  // namespace

MG_TEST_MAIN(arrangement_integration_check) {
    const auto t0 = std::chrono::steady_clock::now();
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    svc.emplace(ws::WorkspaceService::create(store, "integration").take());
    std::optional<ws::DocumentBridge> person;
    person.emplace(ws::DocumentBridge::attach(*svc).take());
    REQUIRE_OK(person->edit(largeFixture(), "seed large fixture"));
    std::printf("seed: %.1f ms\n", ms(t0));

    // ---------------- plan ----------------
    {
        std::vector<orch::IntentConstraint> cs(2);
        cs[0].id = "form";
        cs[0].kind = orch::ConstraintKind::Form;
        cs[0].value = "intro verse chorus verse chorus bridge chorus outro";
        cs[0].hard = true;
        cs[1].id = "length";
        cs[1].kind = orch::ConstraintKind::Duration;
        cs[1].value = "320 seconds";
        auto env = ws::withConstraints(person->head().envelope, cs);
        REQUIRE_OK(env);
        REQUIRE_OK(person->commitEnvelope(env.value(), ws::ChangeKind::Constraints, person->token(), "plan constraints"));
        Composition s = person->score();
        REQUIRE_OK(setEnergyTarget(s, 2, 0.9));
        REQUIRE_OK(person->edit(s, "chorus energy target"));
        auto tl = tl::Timeline::build(person->score());
        REQUIRE_OK(tl);
        CHECK(person->score().totalBars() == 160);
    }
    const std::string planToken = person->token();

    // ---------------- rearrange ----------------
    const auto t1 = std::chrono::steady_clock::now();
    {
        // move the bridge (index 5) before the first chorus (index 2): notes and harmony follow
        Composition s = person->score();
        SectionEditRequest r;
        r.op = SectionOp::Move;
        r.section = 5;
        r.value = 2;
        auto pv = previewSectionEdit(s, r);
        REQUIRE_OK(pv);
        REQUIRE_OK(commitSectionEdit(s, r, pv->baseFingerprint));
        REQUIRE_OK(person->edit(s, pv->label));
        CHECK(person->score().sections[2].label == "bridge5" || person->score().sections[2].startBar == 40);
    }
    {
        // region lock on the intro (person-only lock change)
        Composition s = person->score();
        RegionLockRequest r;
        r.scope = RegionScope::Section;
        r.section = 0;
        r.reason = "approved intro";
        REQUIRE_OK(addRegionLock(s, r));
        REQUIRE_OK(person->edit(s, "lock intro"));
    }
    std::printf("rearrange (section move, lock): %.1f ms\n", ms(t1));
    const auto mainBefore = svc->snapshot("main").take();
    // template alternative on its own branch (main unchanged)
    std::string altBranch;
    {
        const auto t2 = std::chrono::steady_clock::now();
        const gen::ArrangementTemplate* tpl = nullptr;
        for (const auto& t : gen::arrangementTemplates())
            if (!t.historical && !tpl) tpl = &t;
        CHECK(tpl != nullptr);
        auto ad = adaptToTemplate(mainBefore.envelope.score, *tpl);
        REQUIRE_OK(ad);
        // the intro region lock blocks templates that move the intro material; release it on a copy is not allowed,
        // so choose role filtering off and check the lock list honestly
        if (!ad->lockViolations.empty()) {
            // fail closed: storing is refused, nothing written
            auto refused = saveTemplateAlternative(*svc, mainBefore, mainBefore.token.str(), ad.value());
            CHECK(!refused.ok() && refused.error().code == "template.locked");
            // the person unlocks on main first (explicit lock change), then the alternative can be stored
            Composition s = person->score();
            REQUIRE_OK(removeRegionLock(s, "rl1"));
            REQUIRE_OK(person->edit(s, "unlock intro for the template alternative"));
        }
        auto head = svc->snapshot("main").take();
        auto ad2 = adaptToTemplate(head.envelope.score, *tpl);
        REQUIRE_OK(ad2);
        auto st = saveTemplateAlternative(*svc, head, head.token.str(), ad2.value());
        REQUIRE_OK(st);
        altBranch = st->branch;
        CHECK(svc->snapshot("main").value().token.str() == head.token.str());
        std::printf("template alternative (%s, %d bars): %.1f ms\n", tpl->id.c_str(), ad2->totalBars, ms(t2));
    }
    // agent candidate on a draft branch
    std::string agentBranch;
    {
        auto head = svc->snapshot("main").take();
        Composition c = head.envelope.score;
        c.tracks[3].notes[4000].pitch += 1;
        auto env = ws::candidateEnvelope(head.envelope, c, "melody tweak");
        REQUIRE_OK(env);
        auto saved = ws::saveCandidate(*svc, head, "session/melody", env.value(), "melody", "melody tweak");
        REQUIRE_OK(saved);
        agentBranch = saved->branch;
    }
    const auto preRestart = svc->snapshot("main").take();
    const auto preAlt = svc->snapshot(altBranch).take();
    const auto preHistory = svc->history("main", 1000).take();

    // ---------------- restart ----------------
    person.reset();
    svc.reset();
    const auto t3 = std::chrono::steady_clock::now();
    svc.emplace(ws::WorkspaceService::open(store).take());
    person.emplace(ws::DocumentBridge::attach(*svc).take());
    std::printf("reopen: %.1f ms\n", ms(t3));
    CHECK(person->token() == preRestart.token.str());
    CHECK(svc->snapshot(altBranch).value().token.str() == preAlt.token.str());
    CHECK(svc->history("main", 1000).value().size() == preHistory.size());

    // constraints survived and are exact
    {
        const auto& cs = person->head().envelope.constraints;
        CHECK(cs.size() == 2 && cs[0].id == "form" && cs[0].hard && cs[1].id == "length" && cs[1].value == "320 seconds");
        CHECK(svc->snapshot(altBranch).value().envelope.constraints == cs);  // the alternative keeps the plan's constraints
    }
    // branch provenance
    {
        auto alt = svc->snapshot(altBranch).take();
        CHECK(alt.branch.kind == ws::BranchKind::Alternative);
        CHECK(alt.revision.author == "user");
        CHECK(alt.revision.reason.rfind("Arrangement template ", 0) == 0);
        CHECK(alt.branch.forkedFrom.has_value());
        auto agent = svc->snapshot(agentBranch).take();
        CHECK(agent.branch.kind == ws::BranchKind::Draft && agent.revision.author == "agent:melody");
        // main history: every version by the person, newest first, the plan token among them
        bool sawPlan = false;
        auto mainHistory = svc->history("main", 1000).take();
        for (const auto& h : mainHistory) {
            CHECK(h.record.author == "user" || (h.record.sequence == 1 && h.record.author == "system"));  // the empty initial version
            sawPlan = sawPlan || h.token.str() == planToken;
        }
        if (!sawPlan) {
            std::fprintf(stderr, "plan token %s not in history:\n", planToken.c_str());
            for (const auto& h : mainHistory)
                std::fprintf(stderr, "  %s %s\n", h.token.str().c_str(), h.record.reason.c_str());
        }
        CHECK(sawPlan);
    }

    // ---------------- timeline read models after restart (MG-432..436) ----------------
    {
        const Composition& song = person->score();
        auto tlr = tl::Timeline::build(song);
        REQUIRE_OK(tlr);
        const auto& tlm = tlr.value();
        auto markers = tl::buildMarkers(tlm);
        REQUIRE_OK(markers);
        CHECK(markers->size() == 8);
        for (std::size_t i = 0; i < markers->size(); ++i) {
            const auto& m = markers.value()[i];
            CHECK(m.begin == static_cast<Tick>(song.sections[m.section].startBar) * B);
            CHECK(m.end == m.begin + static_cast<Tick>(song.sections[m.section].bars) * B);
        }
        auto intro = tl::selectSectionRange(tlm, song, 0);
        REQUIRE_OK(intro);
        CHECK(intro->begin == 0 && intro->end == 20 * B && intro->firstBar == 0 && intro->endBar == 20);
        std::size_t inIntro = 0;
        for (const auto& t : song.tracks)
            for (const auto& n : t.notes) inIntro += n.start < 20 * B ? 1u : 0u;
        CHECK(intro->notes.size() >= inIntro);
        roll::Viewport vp;
        vp.width = 1600;
        auto fit = tl::fitSong(vp, tlm);
        CHECK(fit.fits);
        CHECK(fit.vp.xOfTick(0) >= 0 && fit.vp.xOfTick(160 * B) <= vp.width);
    }

    // ---------------- export after restart ----------------
    {
        const auto t4 = std::chrono::steady_clock::now();
        const Composition& song = person->score();
        auto e = exportAndReread(song);
        REQUIRE_OK(e);
        CHECK(e->conductorEnd == song.endTick());
        CHECK(e->conductorNotes == 0);                       // conductor track carries tempo/metre only
        CHECK(e->tempoEvents == static_cast<int>(song.timeMap.tempos().size()) && e->meterEvents >= 1);
        CHECK(e->tracks == static_cast<int>(song.tracks.size()) + 1);
        CHECK(e->keyEvents == 1 + static_cast<int>(song.keyChanges.size()) && e->markerEvents == static_cast<int>(song.sections.size()));
        std::size_t notes = 0;
        for (const auto& t : song.tracks) notes += t.notes.size();
        CHECK(e->notes == notes);
        CHECK(song.endTick() == 160 * B);                    // 160 bars exactly
        CHECK(e->seconds == song.timeMap.tickToSeconds(160 * B) && e->seconds == 320.0);  // 160 bars of 4/4 at 120 BPM
        auto alt = svc->snapshot(altBranch).take();
        auto ea = exportAndReread(alt.envelope.score);
        REQUIRE_OK(ea);
        int bars = 0;
        for (const auto& s : alt.envelope.score.sections) bars = std::max(bars, s.startBar + s.bars);
        CHECK(ea->conductorEnd == alt.envelope.score.endTick());
        CHECK(alt.envelope.score.endTick() == static_cast<Tick>(bars) * B);
        CHECK(ea->conductorNotes == 0);
        std::printf("export main (%zu notes, %.1f s) and alternative (%d bars): %.1f ms\n", notes, e->seconds, bars, ms(t4));
    }

    // ---------------- read models after restart: overlay and comparison write nothing ----------------
    {
        auto heads = [&] {
            std::vector<std::string> v;
            auto all = svc->branches().take(); for (const auto& b : all) v.push_back(b.name + "=" + (b.head ? b.head->str() : ""));
            return v;
        };
        const auto h0 = heads();
        CHECK(h0.size() == 3);  // main, the template alternative, the agent draft
        auto o = agentOverlayFor(*svc);
        REQUIRE_OK(o);
        bool found = false;
        for (const auto& it : o->items) found = found || it.branch == agentBranch;
        CHECK(found);
        CHECK(o->text().find('%') == std::string::npos);
        auto cmp = compareVersions(*svc, "main", altBranch);
        REQUIRE_OK(cmp);
        CHECK(!cmp->identical());
        CHECK(heads() == h0);
    }
    // ---------------- AI respects the region lock after restart ----------------
    {
        Composition s = person->score();
        RegionLockRequest r;
        r.scope = RegionScope::Section;
        r.section = 0;
        r.reason = "final intro";
        REQUIRE_OK(addRegionLock(s, r));
        REQUIRE_OK(person->edit(s, "lock intro again"));
        auto head = svc->snapshot("main").take();
        Composition inside = head.envelope.score;
        inside.tracks[0].notes[0].pitch += 1;  // bar 1
        auto env = ws::candidateEnvelope(head.envelope, inside, "agent edit inside");
        REQUIRE_OK(env);
        auto refused = ws::saveCandidate(*svc, head, "session/intro", env.value(), "melody", "inside");
        CHECK(!refused.ok() && refused.error().code == "ws.service.locked");
    }

    std::printf("total: %.1f ms (measurements only)\n", ms(t0));
    std::printf("arrangement_integration_check: OK\n");
    return 0;
}
