// MG-3040 core.section_contrast_parts: Qt-free check of the section contrast parts report
// (midigenesis/analysis/section_contrast_parts.h). Planted song with six 4-bar sections: verse -> chorus changes only
// velocity (dynamics alone), chorus -> bridge only pitch classes at the same mean pitch (material alone), a silent gap
// between them is skipped with reason "no onset" and no pair uses it, bridge -> shift moves every onset by an eighth
// (onset alone), shift -> chords doubles every note an octave up (voicing and density). A drum-only side gives null
// voicing and material with reasons; a song without sections uses the 8-bar fallback. Planted reports (a merged
// field, an unflagged silent segment) are rejected. song.section_contrast and its MG-2034 report are unchanged.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/section_contrast_parts.h"
#include "midigenesis/analysis/section_report.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;

void add(Track& t, StableId& id, Tick start, Tick len, int pitch, int velocity) {
    Note n;
    n.id = id++;
    n.start = start;
    n.duration = len;
    n.pitch = pitch;
    n.velocity = velocity;
    t.notes.push_back(n);
}

// Four quarter notes per bar over bars [first, first + 4), pitch a/b alternating, optional eighth offset and octave double.
void block(Composition& c, Track& t, StableId& id, int first, int a, int b, int velocity, bool shifted, bool doubled) {
    const Tick bar = c.timeMap.ticksPerBar(0), q = bar / 4;
    for (int bi = first; bi < first + 4; ++bi)
        for (int k = 0; k < 4; ++k) {
            const Tick at = bi * bar + k * q + (shifted ? q / 2 : 0);
            const int pitch = k % 2 ? b : a;
            add(t, id, at, q / 2, pitch, velocity);
            if (doubled) add(t, id, at, q / 2, pitch + 12, velocity);
        }
}

bool near0(double v) { return v < 1e-12; }
}  // namespace

MG_TEST_MAIN(section_contrast_parts_check) {
    Composition c;
    Track lead;
    lead.id = 1;
    lead.name = "LEAD";
    lead.role = TrackRole::Lead;
    StableId id = 100;
    block(c, lead, id, 0, 60, 64, 90, false, false);    // verse
    block(c, lead, id, 4, 60, 64, 120, false, false);   // chorus: velocity only
    block(c, lead, id, 12, 62, 62, 120, false, false);  // bridge: pitch classes only (mean 62 as before); bars 8-11 silent
    block(c, lead, id, 16, 62, 62, 120, true, false);   // shift: onsets an eighth later
    block(c, lead, id, 20, 62, 62, 120, true, true);    // chords: every note doubled an octave up
    c.tracks = {lead};
    c.sections = {Section{"verse", "verse", 0, 4}, Section{"chorus", "chorus", 4, 4}, Section{"gap", "break", 8, 4},
                  Section{"bridge", "bridge", 12, 4}, Section{"shift", "bridge", 16, 4}, Section{"chords", "outro", 20, 4}};
    const auto before = sectionContrastReport(c);
    const auto r = sectionContrastPartsReport(c);
    const Json j = sectionContrastPartsJson(r);
    std::printf("%s\n", j.dump(1).c_str());
    CHECK(r.source == "declared" && r.segments.size() == 6 && r.pairs.size() == 4);
    CHECK(r.segments[2].skipped && r.segments[2].reason == "no onset" && r.segments[2].onsets == 0);
    for (const auto& p : r.pairs) CHECK(p.from != "gap" && p.to != "gap");
    const auto& vc = r.pairs[0];  // verse -> chorus
    CHECK(vc.from == "verse" && vc.to == "chorus" && vc.dynamics > 0.2 && near0(vc.onset) && near0(*vc.voicing) && near0(vc.density) && near0(*vc.material));
    const auto& cb = r.pairs[1];  // chorus -> bridge across the skipped gap
    CHECK(cb.from == "chorus" && cb.to == "bridge" && *cb.material > 0.9 && near0(cb.onset) && near0(*cb.voicing) && near0(cb.dynamics) && near0(cb.density));
    const auto& bs = r.pairs[2];  // bridge -> shift
    CHECK(bs.onset > 0.9 && near0(*bs.voicing) && near0(bs.dynamics) && near0(bs.density) && near0(*bs.material));
    const auto& sc = r.pairs[3];  // shift -> chords
    CHECK(*sc.voicing > 0.4 && sc.density > 0.4 && near0(sc.onset) && near0(sc.dynamics) && near0(*sc.material));
    CHECK(checkSectionContrastParts(j).ok());
    CHECK(sectionContrastPartsJson(sectionContrastPartsReport(c)).dump() == j.dump());

    // The metric and its MG-2034 report are untouched by the parts report.
    const auto after = sectionContrastReport(c);
    CHECK(before.value && after.value && *before.value == *after.value);
    for (const auto& m : computeSongDescriptors(c))
        if (m.id == "song.section_contrast") CHECK(!m.unknown && std::fabs(m.raw - *after.value) < 1e-12);

    // Planted reports: a merged field and an unflagged silent segment are rejected.
    Json merged = j;
    Json p0 = merged["pairs"].asArray()[0];
    p0["voicing_and_dynamics"] = p0["dynamics"];
    p0["voicing"] = Json();
    p0["dynamics"] = Json();
    Json ps = Json::array();
    ps.push(p0);
    merged["pairs"] = ps;
    CHECK(checkSectionContrastParts(merged).error().code == "section.parts.field");
    Json unflagged = j;
    Json segs = Json::array();
    for (const auto& s : j["segments"].asArray()) {
        Json e = s;
        e["skipped"] = false;
        segs.push(e);
    }
    unflagged["segments"] = segs;
    CHECK(checkSectionContrastParts(unflagged).error().code == "section.parts.skipped");

    // A drum-only side: voicing and material null with reasons; the check accepts them.
    Composition d;
    Track kit;
    kit.id = 2;
    kit.name = "KIT";
    kit.role = TrackRole::Drums;
    kit.channel = 9;
    Track lead2;
    lead2.id = 3;
    lead2.name = "LEAD";
    lead2.role = TrackRole::Lead;
    StableId id2 = 500;
    block(d, kit, id2, 0, 36, 38, 100, false, false);
    block(d, lead2, id2, 4, 60, 64, 100, false, false);
    d.tracks = {kit, lead2};
    d.sections = {Section{"intro", "intro", 0, 4}, Section{"verse", "verse", 4, 4}};
    const auto dr = sectionContrastPartsReport(d);
    CHECK(dr.pairs.size() == 1 && !dr.pairs[0].voicing && !dr.pairs[0].material && dr.pairs[0].reasons.at("voicing") == "no pitched onset");
    CHECK(checkSectionContrastParts(sectionContrastPartsJson(dr)).ok());

    // No sections: the 8-bar fallback blocks; a silent song has no pairs and says why.
    Composition f = c;
    f.sections.clear();
    CHECK(sectionContrastPartsReport(f).source == "fallback_8_bar_blocks");
    const auto empty = sectionContrastPartsReport(Composition{});
    CHECK(empty.pairs.empty() && !empty.reason.empty());

    std::printf("section_contrast_parts_check: 4 pairs, 2 planted reports rejected\n");
    std::printf("section_contrast_parts_check: OK\n");
    return 0;
}
