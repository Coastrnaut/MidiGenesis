// MG-2024 AC-3: with ComposeRequest::shareLabelMaterial, sections sharing a label (chorus1, chorus2, chorus3 -> chorus)
// share material by construction: the same chords and, in every track, the same notes at the same offsets within the
// section. Off, the song is the existing one. Same-label sections that cannot share are reported. The song package keeps
// the setting. Contract: specs/2024-mg-2024-evaluation-form-and-tension-system-create-part-3/contracts/label-material.md
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/song.h"

using namespace mg;

#define LM_CHECK(x) do { if (!(x)) { std::printf("label_material_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

const Section* section(const Composition& c, const std::string& label) {
    for (const auto& s : c.sections)
        if (s.label == label) return &s;
    return nullptr;
}

// Notes of one track starting in the section, as offsets from the section start.
std::string trackMaterial(const Composition& c, const Track& t, const Section& s) {
    const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
    std::string k;
    for (const auto& n : t.notes)
        if (n.start >= a && n.start < b)
            k += std::to_string(n.start - a) + ":" + std::to_string(n.duration) + ":" + std::to_string(n.pitch) + ":" + std::to_string(n.velocity) + ";";
    return k;
}

std::string chordMaterial(const Composition& c, const Section& s) {
    const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
    std::string k;
    for (const auto& e : c.chords)
        if (e.start >= a && e.start < b) k += std::to_string(e.start - a) + ":" + std::to_string(e.duration) + ":" + e.roman + ":" + e.symbol + ";";
    return k;
}

// Every track and the chords of `later` equal those of `first`.
bool sameMaterial(const Composition& c, const std::string& first, const std::string& later) {
    const Section* a = section(c, first);
    const Section* b = section(c, later);
    if (!a || !b || chordMaterial(c, *a) != chordMaterial(c, *b) || chordMaterial(c, *a).empty()) return false;
    bool anyNotes = false;
    for (const auto& t : c.tracks) {
        if (trackMaterial(c, t, *a) != trackMaterial(c, t, *b)) return false;
        anyNotes = anyNotes || !trackMaterial(c, t, *a).empty();
    }
    return anyNotes;
}

std::string songKey(const Composition& c) {
    std::string k;
    for (const auto& t : c.tracks) {
        k += t.name + "|";
        for (const auto& n : t.notes) k += std::to_string(n.start) + ":" + std::to_string(n.duration) + ":" + std::to_string(n.pitch) + ":" + std::to_string(n.velocity) + ";";
    }
    for (const auto& e : c.chords) k += std::to_string(e.start) + e.roman + ";";
    return k;
}

bool hasNote(const gen::ComposeReport& r, const std::string& text) {
    for (const auto& n : r.notes)
        if (n == text) return true;
    return false;
}

gen::ComposeRequest popRequest(std::uint64_t seed, bool share) {
    gen::ComposeRequest r;
    r.title = "Label material";
    r.form = "pop";  // intro, verse1, chorus1, verse2, chorus2, bridge, chorus3, outro
    r.seed = seed;
    r.shareLabelMaterial = share;
    return r;
}

}  // namespace

MG_TEST_MAIN(label_material_check) {
    // ---- US1: choruses (and verses) share their material by construction ----
    int differingOff = 0;
    for (std::uint64_t seed = 1; seed <= 5; ++seed) {
        gen::ComposeReport rep;
        auto on = gen::composeSong(popRequest(seed, true), &rep);
        LM_CHECK(on.ok());
        LM_CHECK(sameMaterial(on.value(), "chorus1", "chorus2"));
        LM_CHECK(sameMaterial(on.value(), "chorus1", "chorus3"));
        LM_CHECK(sameMaterial(on.value(), "verse1", "verse2"));
        LM_CHECK(!sameMaterial(on.value(), "verse1", "chorus1"));  // different labels never share
        LM_CHECK(hasNote(rep, "section chorus2: shares chorus1's material (label chorus)"));
        LM_CHECK(hasNote(rep, "section chorus3: shares chorus1's material (label chorus)"));
        LM_CHECK(hasNote(rep, "section verse2: shares verse1's material (label verse)"));
        // off: the existing route (deterministic, no sharing notes) and the test is not vacuous
        gen::ComposeReport offRep;
        auto off = gen::composeSong(popRequest(seed, false), &offRep);
        auto off2 = gen::composeSong(popRequest(seed, false));
        LM_CHECK(off.ok() && off2.ok() && songKey(off.value()) == songKey(off2.value()));
        for (const auto& n : offRep.notes) LM_CHECK(n.find("material") == std::string::npos && n.find("not shared") == std::string::npos);
        if (!sameMaterial(off.value(), "chorus1", "chorus2")) ++differingOff;
        // the song package keeps the setting (and only when on)
        auto j = exporter::requestToJson(popRequest(seed, true));
        LM_CHECK(j["shareLabelMaterial"].asBool(false));
        LM_CHECK(exporter::requestFromJson(j).shareLabelMaterial);
        LM_CHECK(!exporter::requestToJson(popRequest(seed, false)).contains("shareLabelMaterial"));
        auto rebuilt = gen::composeSong(exporter::requestFromJson(j));
        LM_CHECK(rebuilt.ok() && songKey(rebuilt.value()) == songKey(on.value()));
    }
    LM_CHECK(differingOff >= 1);

    // ---- US2: a same-label section that cannot share is named, not forced ----
    gen::ComposeRequest r = popRequest(3, true);
    r.form = "verse1:8,chorus1:16,verse2:8,chorus2:8";
    gen::ComposeReport rep;
    auto c = gen::composeSong(r, &rep);
    LM_CHECK(c.ok());
    LM_CHECK(hasNote(rep, "section chorus2: not shared with chorus1 (length differs)"));
    LM_CHECK(hasNote(rep, "section verse2: shares verse1's material (label verse)"));
    LM_CHECK(sameMaterial(c.value(), "verse1", "verse2"));

    // ---- the final-chorus lift moves the final chorus after sharing ----
    gen::ComposeRequest lifted = popRequest(2, true);
    lifted.finalChorusLift = 2;
    auto l = gen::composeSong(lifted);
    LM_CHECK(l.ok());
    LM_CHECK(sameMaterial(l.value(), "chorus1", "chorus2"));
    LM_CHECK(!sameMaterial(l.value(), "chorus1", "chorus3"));  // lifted

    std::printf("label_material_check: OK (5 seeds shared; %d of 5 differ when off)\n", differingOff);
    return 0;
}
