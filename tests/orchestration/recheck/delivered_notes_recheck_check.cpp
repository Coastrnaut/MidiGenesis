// MG-2641 part 1 (backlog.r8_368.ac01; extends MG-674). The brief re-check measures the delivered notes: the songs are
// exported as the person receives them (standard MIDI file, version 3), read back, and only what was read back is checked.
// A revision whose declared key stays C major and which claims every constraint was kept, while its delivered notes moved
// up 5 semitones, is refused naming key: the claim and the declared key earn no credit. A velocity-only revision passes.
// A truncated file is refused by the reader, never replaced by the in-memory song. A planted rule that trusts the
// declared key fails the same assertions. Spec: specs/2641-mg-2641-extends-mg-674-brief-constraint-re-check-gate-privacy-provid.
// Qt-free, offline, no provider.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/critique_iteration.h"

using namespace mg;
using namespace mg::orch;

#define DN_CHECK(x) do { if (!(x)) { std::printf("delivered_notes_recheck_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

const char* kSong =
    "MGL 1\nCOMPOSITION \"Delivered\"\nKEY C_MAJOR\nTEMPO 96\nMETER 4/4\n"
    "SECTION A 4 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION B 4 BARS { TYPE CHORUS; ENERGY 0.7 }\n"
    "HARMONY main { C | F | G | C | Am | F | G | C }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";

// What the person receives, read back. Errors pass through: there is no fallback to the in-memory song.
Result<Composition> delivered(const Composition& c) {
    const std::vector<std::uint8_t> bytes = midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V3));
    auto smf = midi::readSmf(bytes);
    if (!smf.ok()) return smf.error();
    midi::ImportReport report;
    return midi::smfToComposition(smf.value(), report);
}

// Tempo, metre and key: what a plain MIDI file carries (it has no section labels; length follows the sections).
analysis::AdherenceTargets brief() {
    analysis::AdherenceTargets t;
    t.source = "brief_targets";
    t.tempo = 96;
    t.metre = std::make_pair(4, 4);
    t.key = KeySignature{0, "major"};
    return t;
}

struct Revision {
    Composition song;
    std::string claim;  // what the revision says about itself; never an input of the re-check
};

using Rule = std::function<Result<RecheckResult>(const analysis::AdherenceTargets&, const Composition&, const Composition&)>;

std::string brokenList(const RecheckResult& r) {
    std::string s;
    for (const auto& f : r.broken) s += (s.empty() ? "" : ",") + f;
    return s;
}

// The AC-1 assertions against a re-check rule.
int assertions(const Rule& rule, const Composition& before, const Revision& movedKey, const Revision& softer) {
    const auto b = brief();
    auto d0 = delivered(before);
    auto d1 = delivered(movedKey.song);
    auto d2 = delivered(softer.song);
    DN_CHECK(d0.ok() && d1.ok() && d2.ok());
    // The model's statements say everything was kept; the declared key is still C major.
    DN_CHECK(movedKey.claim == "kept" && movedKey.song.key.tonic == 0);
    auto moved = rule(b, d0.value(), d1.value());
    DN_CHECK(moved.ok());
    std::printf("moved notes, declared C major, claim '%s' -> broken [%s]\n", movedKey.claim.c_str(), brokenList(moved.value()).c_str());
    DN_CHECK(brokenList(moved.value()) == "key");
    auto soft = rule(b, d0.value(), d2.value());
    DN_CHECK(soft.ok() && !soft.value().refused());
    std::printf("velocity-only revision -> accepted\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(delivered_notes_recheck_check) {
    auto plan = analysis::instrumentPlanFromMgl(kSong);
    DN_CHECK(plan.ok());
    const Composition base = plan.value().realised;

    Revision movedKey{base, "kept"};
    for (auto& t : movedKey.song.tracks)
        for (auto& n : t.notes) n.pitch += 5;  // the declared key (C major) is left as the model asserts it
    Revision softer{base, "kept"};
    for (auto& t : softer.song.tracks)
        for (auto& n : t.notes) n.velocity = n.velocity > 60 ? n.velocity - 10 : n.velocity;

    // The delivered files carry the notes and the declared key.
    {
        auto d0 = delivered(base);
        auto d1 = delivered(movedKey.song);
        DN_CHECK(d0.ok() && d1.ok());
        DN_CHECK(!d0.value().tracks.empty() && !d1.value().tracks.empty());
        DN_CHECK(recheckGate(brief(), d0.value(), d0.value()).ok());  // the delivered song meets the brief
        const Status g = recheckGate(brief(), d0.value(), d1.value());
        DN_CHECK(!g.ok() && g.error().code == kRecheckBrokenCode && g.error().message.find("key") != std::string::npos);
    }

    // The product re-check on the delivered files.
    if (assertions([](const analysis::AdherenceTargets& b, const Composition& x, const Composition& y) { return recheckBriefConstraints(b, x, y); },
                   base, movedKey, softer))
        return 1;

    // A truncated file is refused by the reader: nothing is measured in its place.
    {
        std::vector<std::uint8_t> bytes = midi::writeSmf(midi::compositionToSmf(movedKey.song, midi::SmfExportVersion::V3));
        bytes.resize(bytes.size() / 2);
        DN_CHECK(!midi::readSmf(bytes).ok());
        std::printf("truncated file -> refused by the reader\n");
    }

    // Planted: a rule that trusts the declared key (the model's assertion). The same assertions must refuse it.
    Rule trustsDeclared = [](const analysis::AdherenceTargets& b, const Composition& x, const Composition& y) -> Result<RecheckResult> {
        auto r = recheckBriefConstraints(b, x, y);
        if (!r.ok()) return r;
        RecheckResult out = r.value();
        out.broken.clear();
        for (auto& f : out.fields) {
            if (f.field == "key" && b.key && y.key.tonic == b.key->tonic) f.status = "kept";
            if (f.status == "broken") out.broken.push_back(f.field);
        }
        return out;
    };
    std::printf("(planted rule that trusts the declared key follows: one FAIL line is expected)\n");
    DN_CHECK(assertions(trustsDeclared, base, movedKey, softer) != 0);

    std::printf("delivered_notes_recheck_check: OK\n");
    return 0;
}
