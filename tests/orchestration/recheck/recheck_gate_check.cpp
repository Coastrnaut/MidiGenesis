// MG-674 (R6-017): core.r6_recheck_gate. A revision that breaks a brief constraint the song satisfied before is refused
// (orch.recheck.broken) naming the field; unsatisfied-before fields are not protected; a revision that keeps every
// satisfied field passes; the critique iteration records the re-check of each round when given a brief. The rules are
// the MG-668 adherence instrument's score rules. Qt-free, offline, no provider.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/critique_iteration.h"

using namespace mg;
using namespace mg::orch;

#define RG_CHECK(x) do { if (!(x)) { std::printf("r6_recheck_gate_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

const char* kSong =
    "MGL 1\nCOMPOSITION \"Recheck\"\nKEY C_MAJOR\nTEMPO 96\nMETER 4/4\n"
    "SECTION A 4 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION B 4 BARS { TYPE CHORUS; ENERGY 0.7 }\n"
    "HARMONY main { C | F | G | C | Am | F | G | C }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";

analysis::AdherenceTargets brief(bool length = true) {
    analysis::AdherenceTargets t;
    t.source = "brief_targets";
    t.tempo = 96;
    t.metre = std::make_pair(4, 4);
    t.key = KeySignature{0, "major"};
    if (length) t.lengthBars = 8;
    t.sections = std::vector<analysis::SectionTarget>{{"A", 4}, {"B", 4}};
    return t;
}

std::string brokenList(const RecheckResult& r) {
    std::string s;
    for (const auto& f : r.broken) s += (s.empty() ? "" : ",") + f;
    return s;
}

const BriefFieldStatus* field(const RecheckResult& r, const std::string& name) {
    for (const auto& f : r.fields)
        if (f.field == name) return &f;
    return nullptr;
}

}  // namespace

MG_TEST_MAIN(r6_recheck_gate_check) {
    auto plan = analysis::instrumentPlanFromMgl(kSong);
    RG_CHECK(plan.ok());
    const Composition base = plan.value().realised;
    const auto b = brief();

    // Baseline satisfies every stated field.
    {
        auto r = recheckBriefConstraints(b, base, base);
        RG_CHECK(r.ok());
        for (const auto& f : r.value().fields) std::printf("baseline %s: %s (requested %s, actual %s)\n", f.field.c_str(), f.status.c_str(), f.requested.c_str(), f.before.c_str());
        for (const auto& f : r.value().fields) RG_CHECK(f.status == "kept");
        RG_CHECK(recheckGate(b, base, base).ok());
    }

    struct Case { const char* name; Composition after; analysis::AdherenceTargets brief; std::string expect; };
    std::vector<Case> cases;
    {
        Composition c = base;
        c.timeMap.setTempo(0, 120);
        cases.push_back({"tempo", c, b, "tempo"});
    }
    {
        Composition c = base;
        c.timeMap.setMeter(0, 3, 4);
        cases.push_back({"metre", c, brief(false), "metre"});  // a metre change also moves the bar count: length not stated here
    }
    {
        Composition c = base;
        for (auto& t : c.tracks)
            for (auto& n : t.notes) n.pitch += 5;
        cases.push_back({"key", c, b, "key"});
    }
    {
        Composition c = base;
        const Tick half = c.timeMap.barToTick(4);
        for (auto& t : c.tracks) {
            std::vector<Note> keep;
            for (const auto& n : t.notes)
                if (n.start + n.duration <= half) keep.push_back(n);
            t.notes = keep;
        }
        std::vector<Section> first;  // the song's end follows its sections too: drop section B (sections not stated here)
        for (const auto& sec : c.sections)
            if (sec.startBar + sec.bars <= 4) first.push_back(sec);
        c.sections = first;
        cases.push_back({"length", c, [&] { auto x = b; x.sections.reset(); return x; }(), "length"});
    }
    {
        Composition c = base;
        for (auto& s : c.sections)
            if (s.label == "B") s.bars = 3;
        cases.push_back({"sections", c, b, "sections"});
    }
    {
        Composition c = base;
        c.timeMap.setTempo(0, 120);
        for (auto& t : c.tracks)
            for (auto& n : t.notes) n.pitch += 5;
        cases.push_back({"tempo+key", c, b, "tempo,key"});
    }
    for (const auto& k : cases) {
        auto r = recheckBriefConstraints(k.brief, base, k.after);
        RG_CHECK(r.ok());
        std::printf("break %-9s -> broken [%s]\n", k.name, brokenList(r.value()).c_str());
        RG_CHECK(brokenList(r.value()) == k.expect);
        const Status g = recheckGate(k.brief, base, k.after);
        RG_CHECK(!g.ok() && g.error().code == kRecheckBrokenCode);
        RG_CHECK(g.error().message.find(k.name == std::string("tempo+key") ? "tempo, key" : k.name) != std::string::npos);
        RG_CHECK(g.error().message.find("nothing was committed") != std::string::npos);
    }

    // A notes-only change inside the constraints is kept.
    {
        Composition c = base;
        for (auto& t : c.tracks)
            for (auto& n : t.notes) n.velocity = n.velocity > 60 ? n.velocity - 10 : n.velocity;
        RG_CHECK(recheckGate(b, base, c).ok());
        std::printf("velocity edit -> accepted\n");
    }

    // Unsatisfied before: not protected; fixed: accepted; not stated.
    {
        Composition slow = base;
        slow.timeMap.setTempo(0, 70);
        Composition slower = base;
        slower.timeMap.setTempo(0, 60);
        auto r = recheckBriefConstraints(b, slow, slower);
        RG_CHECK(r.ok() && !r.value().refused());
        RG_CHECK(field(r.value(), "tempo")->status == "unsatisfied_before");
        auto f = recheckBriefConstraints(b, slow, base);
        RG_CHECK(f.ok() && !f.value().refused() && field(f.value(), "tempo")->status == "fixed");
        analysis::AdherenceTargets only;
        only.tempo = 96;
        auto n = recheckBriefConstraints(only, base, base);
        RG_CHECK(n.ok() && field(n.value(), "key")->status == "not_stated" && field(n.value(), "tempo")->status == "kept");
        RG_CHECK(r.value().toJson()["refused"].isBool() && !r.value().toJson()["refused"].asBool(true));
        std::printf("unsatisfied_before, fixed, not_stated: as specified\n");
    }

    // The critique iteration re-checks each round when given a brief.
    {
        // The MG-219 iteration fixture (PPQ 96, its critic threshold), which produces revision rounds.
        const char* kIter =
            "MGL 1\nCOMPOSITION \"Iteration fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
            "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
        auto parsed = mgl::parseText(kIter);
        RG_CHECK(parsed.ok());
        mgl::Project p;
        p.plan = *parsed.document;
        auto compiled = mgl::compile(p.plan);
        RG_CHECK(compiled.ok());
        p.score = *compiled.composition;
        auto created = CompositionState::create(p);
        RG_CHECK(created.ok());
        const Snapshot snap = *created.state->current();
        IterationOptions o;
        o.critic.flagThreshold = 0.05;
        o.maxRounds = 4;
        o.patience = 2;
        o.margin = 0.0;
        analysis::AdherenceTargets ib = b;
        ib.tempo = 100;
        o.brief = ib;
        const IterationResult it = iterateCritique(snap, o);
        RG_CHECK(it.ok() && !it.rounds.empty());
        for (const auto& round : it.rounds) {
            RG_CHECK(round.recheck.isObject());
            if (round.recheck["refused"].asBool()) RG_CHECK(!round.accepted && round.reason.find("recheck: breaks") != std::string::npos);
        }
        RG_CHECK(iterationResultToJson(it).dump().find(it.rounds.empty() ? "\"rounds\"" : "\"recheck\"") != std::string::npos);
        std::printf("iteration: %zu round(s) re-checked, stop %s\n", it.rounds.size(), iterationStopName(it.stop).c_str());
    }

    std::printf("r6_recheck_gate_check: OK\n");
    return 0;
}
