// MG-2276 (backlog.r8_003.ac01, extends MG-015): with the opt-in length report, export_report.json shows the arranged
// length of the song beside the span that sounds in the written full_composition.mid (silent lead and tail, overrun,
// end-of-track tick). Planted failure: MG-015 behaviour (no length report) leaves the "length" block out, and the
// option off keeps the report without it. Qt-free (mg_core only), offline, no audio. Prints
// "mg2276_length_report_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
namespace fs = std::filesystem;

namespace {

constexpr Tick B = 1920;  // one 4/4 bar at 480 ticks per quarter

// 8 arranged bars; notes in bars 2..6 (1-based) unless `from`/`to` say otherwise.
Composition song(int fromBar, int toBar, bool sections = true) {
    Composition c;
    c.title = "length fixture";
    if (sections) {
        Section s;
        s.label = "a";
        s.type = "verse";
        s.startBar = 0;
        s.bars = 8;
        c.sections = {s};
    }
    Track t;
    t.id = c.allocateId();
    t.name = "keys";
    t.role = TrackRole::Lead;
    t.channel = 0;
    for (int bar = fromBar - 1; bar < toBar; ++bar) {
        Note n;
        n.id = c.allocateId();
        n.start = bar * B;
        n.duration = B;
        n.pitch = 60;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}

Json exportReport(const Composition& c, const fs::path& parent, const std::string& name, bool lengthReport) {
    exporter::BundleOptions o;
    o.renderAudio = false;
    o.includeVariations = false;
    o.lengthReport = lengthReport;
    auto r = exporter::exportBundle(c, nullptr, parent.string(), name, o);
    if (!r) { std::fprintf(stderr, "export failed: %s\n", r.error().message.c_str()); return Json(); }
    auto j = Json::parse(readText(parent / name / "export_report.json"));
    return j ? j.value() : Json();
}

}  // namespace

MG_TEST_MAIN(mg2276_length_report_check) {
    const fs::path work = fs::temp_directory_path() / "mg2276_length_report_check";
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work);

    // AC-1: the planted song.
    const Json on = exportReport(song(2, 6), work, "on", true);
    CHECK(on.isObject() && on.contains("length"));
    const Json& L = on["length"];
    CHECK(L["arrangedBars"].asInt() == 8);
    CHECK(L["arrangedEndTick"].asInt() == 8 * B);
    CHECK(L["arrangedFrom"].asString() == "sections");
    CHECK(L["soundedStartTick"].asInt() == B && L["soundedStartBar"].asInt() == 2);
    CHECK(L["soundedEndTick"].asInt() == 6 * B && L["soundedEndBar"].asInt() == 6);
    CHECK(L["endOfTrackTick"].asInt() == 8 * B);
    CHECK(L["silentLeadTicks"].asInt() == B && L["silentTailTicks"].asInt() == 2 * B && L["overrunTicks"].asInt() == 0);
    // The library function says the same as the file.
    {
        midi::SmfFile f = midi::compositionToSmf(song(2, 6));
        CHECK(exporter::lengthReport(song(2, 6), f) == L);
    }

    // Planted failure / FR-001: without the option the block is absent and the other blocks are unchanged.
    const Json off = exportReport(song(2, 6), work, "off", false);
    CHECK(off.isObject() && !off.contains("length"));
    Json onWithout = Json::parse(on.dump()).value();  // a deep copy (Json shares its object)
    onWithout.mutObject().erase("length");
    CHECK(onWithout == off);
    CHECK(readText(work / "on" / "full_composition.mid") == readText(work / "off" / "full_composition.mid"));

    // No notes: sounded values are null, not invented.
    {
        Composition empty = song(1, 0);
        const Json e = exportReport(empty, work, "empty", true);
        CHECK(e.contains("length"));
        CHECK(e["length"]["arrangedBars"].asInt() == 8);
        CHECK(e["length"]["soundedStartTick"].isNull() && e["length"]["soundedEndBar"].isNull());
        CHECK(e["length"]["silentLeadTicks"].isNull() && e["length"]["silentTailTicks"].isNull() && e["length"]["overrunTicks"].isNull());
    }
    // Notes past the arranged end: tail 0, overrun given.
    {
        Composition c = song(1, 8);
        Note late;
        late.id = c.allocateId();
        late.start = 8 * B;
        late.duration = 480;
        late.pitch = 62;
        c.tracks[0].notes.push_back(late);
        const Json l = exporter::lengthReport(c, midi::compositionToSmf(c));
        CHECK(l["silentTailTicks"].asInt() == 0 && l["overrunTicks"].asInt() == 480);
        CHECK(l["soundedEndBar"].asInt() == 9);
    }
    // No sections: the arranged length comes from the notes.
    {
        const Composition c = song(1, 3, false);
        const Json l = exporter::lengthReport(c, midi::compositionToSmf(c));
        CHECK(l["arrangedFrom"].asString() == "notes" && l["arrangedBars"].asInt() == 3 && l["silentTailTicks"].asInt() == 0);
    }
    // Deterministic.
    CHECK(exportReport(song(2, 6), work, "again", true) == on);

    fs::remove_all(work, ec);
    std::printf("mg2276_length_report_check: OK\n");
    return 0;
}
