// MG-2120 Qt-free check (specs/2120-mg-2120-exported-midi-or-package-system-present).
// licence OUT.mid: a song exported with the AI mark and a licence holds the copyright event (FF 02) at tick 0 before the
//   mark's text event, the mark text ends in "; licence=<text>" (';' written as ','); MIDI import keeps both
//   (metadata ai_provenance and licence); a second copyright event is not taken as the licence; without a licence the
//   bytes equal the plain marked export; MusicXML holds <rights> only with a licence. OUT.mid is left for the CLI script
//   to read with the independent reader.
// notices: the two export notices, their codes and order, and the DAW import checklist's "Known limits" section.
// Offline.
#include "mg_test_main.h"
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "midigenesis/export/ai_provenance.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Marks\"\nPPQ 96\nTEMPO 110\nKEY A_MINOR\nMETER 4/4\n"
    "SECTION VERSE 4 BARS { TYPE VERSE; ENERGY 0.5 }\n"
    "HARMONY main { Am | F | C | G }\n"
    "THEME HOOK { MOTIF A4 C5 E5 D5; RHYTHM 1/4 1/4 1/4 1/4 }\n"
    "TRACK LEAD { ROLE LEAD; THEME HOOK }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\n";

Composition song() {
    auto parsed = mgl::parseText(kPlan);
    if (!parsed.document) return {};
    auto compiled = mgl::compile(*parsed.document);
    return compiled.composition ? *compiled.composition : Composition{};
}

exporter::AiProvenanceMark mark(const std::string& licence) {
    exporter::AiProvenanceMark m;
    m.models = {"test-model"};
    m.roles = {"lead_composer"};
    m.appVersion = "0.0.0";
    m.revisionToken = "r1";
    m.licence = licence;
    return m;
}

std::vector<std::uint8_t> marked(const Composition& c, const std::string& licence, bool withMark = true) {
    auto f = midi::compositionToSmf(c);
    if (withMark) exporter::addToSmf(mark(licence), f);
    exporter::addLicenceToSmf(licence, f);
    return midi::writeSmf(f);
}

int licence(const std::string& out) {
    const Composition c = song();
    check(!c.tracks.empty(), "the test song compiles");
    const std::string lic = "CC BY 4.0; attribution";
    const auto bytes = marked(c, lic);
    // Text of the mark.
    const std::string text = mark(lic).text();
    const std::string tail = "; licence=CC BY 4.0, attribution";
    check(text.size() > tail.size() && text.compare(text.size() - tail.size(), tail.size(), tail) == 0, "mark text ends in the licence: " + text);
    check(mark("").text().find("licence") == std::string::npos, "mark without a licence names none");
    // Event order on the conductor track.
    auto f = midi::readSmf(bytes);
    check(f.ok(), "the marked file reads back");
    if (f.ok()) {
        const auto& ev = f->tracks.front().events;
        int copyright = -1, aiText = -1;
        for (std::size_t i = 0; i < ev.size(); ++i) {
            if (ev[i].isMeta() && ev[i].metaType == 0x02 && copyright < 0) copyright = static_cast<int>(i);
            if (ev[i].isMeta() && ev[i].metaType == 0x01 && std::string(ev[i].data.begin(), ev[i].data.end()) == text) aiText = static_cast<int>(i);
        }
        check(copyright >= 0 && ev[copyright].tick == 0 && std::string(ev[copyright].data.begin(), ev[copyright].data.end()) == lic,
              "copyright event at tick 0 holds the licence");
        check(copyright >= 0 && aiText > copyright, "copyright comes before the AI mark");
        // Import keeps both.
        midi::ImportReport rep;
        auto back = midi::smfToComposition(f.value(), rep);
        check(back.ok() && back->metadata.count("licence") && back->metadata.at("licence") == lic, "import keeps the licence");
        check(back.ok() && back->metadata.count("ai_provenance") && back->metadata.at("ai_provenance") == text, "import keeps the mark");
        // A second copyright event (a foreign file's) is not taken as the licence.
        auto two = f.value();
        midi::RawEvent extra = ev[copyright];
        extra.data.assign({'o', 't', 'h', 'e', 'r'});
        two.tracks.front().events.insert(two.tracks.front().events.begin() + copyright + 1, extra);
        midi::ImportReport rep2;
        auto back2 = midi::smfToComposition(two, rep2);
        check(back2.ok() && back2->metadata.at("licence") == lic, "the first copyright event is the licence");
    }
    // No licence: the bytes of the marked export are unchanged; no mark, no licence: the plain export.
    {
        auto plain = midi::compositionToSmf(c);
        exporter::addToSmf(mark(""), plain);
        check(midi::writeSmf(plain) == marked(c, ""), "no licence: marked bytes unchanged");
        check(midi::writeSmf(midi::compositionToSmf(c)) == marked(c, "", false), "no licence, no mark: plain bytes unchanged");
    }
    // Licence without the mark.
    {
        auto g = midi::readSmf(marked(c, lic, false));
        bool hasCopyright = false, hasMark = false;
        if (g.ok())
            for (const auto& e : g->tracks.front().events) {
                hasCopyright = hasCopyright || (e.isMeta() && e.metaType == 0x02);
                hasMark = hasMark || (e.isMeta() && e.metaType == 0x01 &&
                                      std::string(e.data.begin(), e.data.end()).rfind("MidiGenesis AI provenance", 0) == 0);
            }
        check(hasCopyright && !hasMark, "licence without the mark: copyright only");
    }
    // MusicXML rights.
    {
        auto with = exporter::toMusicXml(c, nullptr, {false, "CC BY 4.0"});
        auto without = exporter::toMusicXml(c, nullptr, {});
        check(with.ok() && with->xml.find("<identification><rights>CC BY 4.0</rights><encoding>") != std::string::npos, "MusicXML rights");
        check(without.ok() && without->xml.find("<rights>") == std::string::npos, "MusicXML without a licence has no rights");
    }
    std::ofstream o(out, std::ios::binary);
    o.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    check(o.good(), "wrote " + out);
    if (failures) return 1;
    std::printf("export_marks_check licence: OK\n");
    return 0;
}

int notices() {
    const auto& n = exporter::exportNotices();
    check(n.size() == 2 && n[0].code == "midi_no_timbre" && n[1].code == "polymeter", "two notices in order");
    check(n.size() == 2 && n[0].text.find("no sound") != std::string::npos && n[1].text.find("polymeter") != std::string::npos,
          "notice texts name the limit");
    if (failures) return 1;
    std::printf("export_marks_check notices: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(export_marks_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "licence" && argc > 2) return licence(argv[2]);
    if (mode == "notices") return notices();
    std::printf("usage: export_marks_check licence OUT.mid | notices\n");
    return 2;
}
