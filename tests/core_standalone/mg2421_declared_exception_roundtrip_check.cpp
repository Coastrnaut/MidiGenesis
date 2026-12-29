// MG-2421 (extends MG-288) Qt-free check, backlog.r8_148.ac01: the declarations the MG-288 intentional exceptions rest on
// (analysis.tensions, analysis.swing, analysis.style) survive an export to song.mid with song marks and an import, so the
// exception checks give the same verdict on the re-imported songs. Original hand-built library cases only; no I/O.
// Planted fault (MG-288 state): the same round trip with the declaration marks removed must fail the ninths and swing checks.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "../support/regression_library.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_marks.h"

namespace {
using namespace mg;
using namespace mg::midi;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

constexpr double kTolerance = 1e-9;
const char* kKeys[] = {"analysis.tensions", "analysis.swing", "analysis.style"};
const std::string kDeclare = "mg:declare ";
// The swing-aware rhythm metrics of the MG-288 swing exception (same list as tests/tools/regression_tool.cpp).
const std::vector<std::string> kSwingAware = {"rhythm.onset_entropy", "rhythm.ioi_median", "rhythm.lhl_syncopation",
                                              "rhythm.pattern_similarity", "rhythm.metric_accent_alignment"};

RawEvent text(Tick tick, const std::string& s) {
    RawEvent e;
    e.tick = tick;
    e.status = 0xFF;
    e.metaType = 0x01;
    e.data.assign(s.begin(), s.end());
    return e;
}
bool isDeclare(const RawEvent& e) {
    return e.isMeta() && e.metaType == 0x01 && std::string(e.data.begin(), e.data.end()).rfind(kDeclare, 0) == 0;
}
int declareEvents(const SmfFile& f) {
    int n = 0;
    for (const auto& t : f.tracks)
        for (const auto& e : t.events) n += isDeclare(e) ? 1 : 0;
    return n;
}
void insertBeforeEnd(RawTrack& t, RawEvent e) {
    auto end = t.events.end();
    if (end != t.events.begin() && std::prev(end)->isMeta() && std::prev(end)->metaType == 0x2F) --end;
    t.events.insert(end, std::move(e));
}

SmfFile exportFile(const Composition& c, bool marks) {
    SmfFile f = midi::compositionToSmf(c);
    if (marks) midi::addSongMarks(c, f);
    return f;
}
// The file goes through bytes, as a song.mid would.
Composition importFile(const SmfFile& f, ImportReport& rep) {
    auto file = midi::readSmf(midi::writeSmf(f));
    if (!file.ok()) return {};
    auto c = midi::smfToComposition(file.value(), rep);
    return c.ok() ? c.value() : Composition{};
}
Composition roundTrip(const Composition& c, bool stripDeclarations = false) {
    SmfFile f = exportFile(c, true);
    if (stripDeclarations)
        for (auto& t : f.tracks) std::erase_if(t.events, isDeclare);
    ImportReport rep;
    return importFile(f, rep);
}

const analysis::MetricValue* metric(const std::vector<analysis::MetricValue>& all, const std::string& id) {
    for (const auto& m : all)
        if (m.id == id) return &m;
    return nullptr;
}

struct Verdicts {
    bool ninths = false, swing = false, power = false;
};
// The MG-288 exception rules (tests/tools/regression_tool.cpp evalExceptions), on the given songs.
Verdicts verdicts(const std::map<std::string, Composition>& songs) {
    std::map<std::string, std::vector<analysis::MetricValue>> m;
    for (const auto& [name, c] : songs) m[name] = analysis::computeAllMetrics(c);
    Verdicts v;
    const auto* d = metric(m["ninths_declared"], "harmony.chord_tone_duration");
    const auto* u = metric(m["ninths_undeclared"], "harmony.chord_tone_duration");
    v.ninths = d && u && !d->unknown && !u->unknown && std::fabs(d->value - 1.0) <= kTolerance && d->value - u->value >= 0.05;
    bool eq = true, differs = false;
    for (const auto& id : kSwingAware) {
        const auto* s = metric(m["straight_eighths"], id);
        const auto* sd = metric(m["swung_declared"], id);
        const auto* su = metric(m["swung_undeclared"], id);
        if (!s || !sd || !su || s->unknown || sd->unknown || su->unknown) { eq = false; continue; }
        if (std::fabs(s->value - sd->value) > kTolerance) eq = false;
        if (std::fabs(s->value - su->value) > 1e-6) differs = true;
    }
    v.swing = eq && differs;
    const auto* p = metric(m["power_riff"], "voice.parallel_perfect_rate");
    v.power = p && analysis::interpretMetric(*p, "common_practice") == analysis::TargetFit::Above &&
              analysis::interpretMetric(*p, "electronic") == analysis::TargetFit::Within;
    return v;
}

std::map<std::string, Composition> librarySongs() {
    std::map<std::string, Composition> s;
    for (const auto& c : regression::handCases()) {
        const std::string n = c.name.rfind("exception.", 0) == 0 ? c.name.substr(10) : std::string();
        if (!n.empty()) s[n] = c.build();
    }
    Composition styled = s["power_riff"];
    styled.metadata["analysis.style"] = "electronic";
    s["power_riff_styled"] = styled;
    return s;
}
}  // namespace

MG_TEST_MAIN(mg2421_declared_exception_roundtrip_check) {
    const auto original = librarySongs();
    check(original.size() == 7, "the 6 MG-288 exception cases and the styled power riff are present");
    std::map<std::string, Composition> back, stripped;
    for (const auto& [name, c] : original) {
        back[name] = roundTrip(c);
        stripped[name] = roundTrip(c, true);
    }

    // Declarations come back with the same text; none appears where none was declared.
    int kinds = 0;
    for (const auto& [name, c] : original)
        for (const char* k : kKeys) {
            const bool had = c.metadata.count(k) > 0;
            const bool has = back[name].metadata.count(k) > 0;
            check(had == has && (!had || c.metadata.at(k) == back[name].metadata.at(k)), name + " keeps " + k);
            if (had && has) ++kinds;
        }
    check(kinds == 3, "tensions, swing and style each came back once (3 of 3)");

    const Verdicts before = verdicts(original), after = verdicts(back);
    check(before.ninths && before.swing && before.power, "MG-288 verdicts pass on the original songs");
    check(after.ninths == before.ninths && after.swing == before.swing && after.power == before.power,
          "the three exception verdicts are unchanged after the round trip");

    // Opt-in: no declaration event without song marks, and none for a song without declarations.
    check(declareEvents(exportFile(original.at("ninths_declared"), false)) == 0, "no declaration without song marks");
    check(declareEvents(exportFile(original.at("ninths_undeclared"), true)) == 0, "no declaration for an undeclared song");
    check(declareEvents(exportFile(original.at("swung_declared"), true)) == 1, "one declaration event for one declaration");

    // SC-003: without song marks a declaration changes no byte of the file; with them its event is all that is new.
    for (const auto& [name, c] : original) {
        Composition undeclared = c;
        for (const char* k : kKeys) undeclared.metadata.erase(k);
        check(midi::writeSmf(exportFile(c, false)) == midi::writeSmf(exportFile(undeclared, false)), name + ": the file without song marks is the same with and without the declaration");
        SmfFile marked = exportFile(c, true);
        for (auto& t : marked.tracks) std::erase_if(t.events, isDeclare);
        check(midi::writeSmf(marked) == midi::writeSmf(exportFile(undeclared, true)), name + ": the declaration adds its own event only");
    }

    // Invalid marks are left out with a warning; the first of a repeated name wins.
    SmfFile bad = exportFile(original.at("straight_eighths"), true);
    for (const std::string& s : {kDeclare + "tensions 2", kDeclare + "tensions 9", kDeclare + "mood calm", kDeclare + "style ",
                                 kDeclare + "style " + std::string(65, 'x'), kDeclare + "swing 0.6\x07"})
        insertBeforeEnd(bad.tracks.front(), text(0, s));
    ImportReport rep;
    const Composition got = importFile(bad, rep);
    int ignored = 0;
    for (const auto& w : rep.warnings) ignored += w.code == "import.declaration_text_ignored" ? 1 : 0;
    check(got.metadata.count("analysis.tensions") && got.metadata.at("analysis.tensions") == "2", "the first tensions mark wins");
    check(!got.metadata.count("analysis.style") && !got.metadata.count("analysis.swing"), "invalid style and swing marks are left out");
    check(ignored == 5, "five marks are ignored with import.declaration_text_ignored (got " + std::to_string(ignored) + ")");
    for (const auto& w : rep.warnings) check(w.code != "import.meta_unsupported", "declaration marks are song marks, not unsupported meta");

    // Planted fault: the MG-288 state, where the declarations do not reach the file.
    const Verdicts lost = verdicts(stripped);
    const bool caught = !lost.ninths && !lost.swing;
    check(caught, "the round trip without declaration marks fails the ninths and swing checks");
    std::printf("planted fault (declarations dropped by the MIDI round trip): %s\n", caught ? "caught" : "MISSED");

    if (failures) return 1;
    std::printf("mg2421_declared_exception_roundtrip_check: OK\n");
    return 0;
}
