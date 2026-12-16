// MG-3546: CHANNELS REPEAT lets a plan have more than 15 melodic tracks. The plans are made up for this test.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/arrange/song_from_source.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"

using namespace mg;

#define RC_CHECK(x) do { if (!(x)) { std::printf("mgl_repeat_channels_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

const std::string kBody = "SECTION A 4 BARS { HARMONY main }\nHARMONY main { Am | F | C | G }\n";

// `melodic` tracks and one drum track; `line` is written under the title.
std::string planWith(const std::string& line, int melodic) {
    std::string plan = "MGL 1\nCOMPOSITION \"Made up\"\n" + line + kBody;
    for (int i = 0; i < melodic; ++i) {
        const std::string name = "LAYER_" + std::string(1, static_cast<char>('A' + i / 26)) + std::string(1, static_cast<char>('A' + i % 26));
        plan += "TRACK " + name + " { ENGINE arp_up; ROLE " + (i % 2 == 0 ? "LEAD" : "PAD") + " }\n";
    }
    return plan + "TRACK KIT { ENGINE drums_rock; ROLE DRUMS }\n";
}

int countOf(const std::vector<mgl::Diagnostic>& all, const std::string& code) {
    int n = 0;
    for (const auto& d : all) n += d.code == code ? 1 : 0;
    return n;
}

std::string smfOf(const Composition& song) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(song));
    return std::string(bytes.begin(), bytes.end());
}

int plans() {
    // 30 melodic tracks and drums, with the line.
    const auto wide = mgl::checkPlan(planWith("CHANNELS REPEAT\n", 30));
    RC_CHECK(wide.ok() && wide.document && wide.document->repeatChannels);
    RC_CHECK(countOf(wide.diagnostics, "mgl.arr.channel_conflict") == 1 && countOf(wide.diagnostics, "mgl.arr.too_many_tracks") == 0);
    RC_CHECK(mgl::lintPlan(*wide.document).errors() == 0);
    const auto compiled = mgl::compile(*wide.document);
    RC_CHECK(compiled.ok() && compiled.composition->tracks.size() == 31);
    std::set<int> used;
    for (std::size_t i = 0; i < 30; ++i) {
        const int channel = compiled.composition->tracks[i].channel;
        RC_CHECK(channel != kPercussionChannel && !compiled.composition->tracks[i].notes.empty());
        RC_CHECK(i < 15 || channel == compiled.composition->tracks[i - 15].channel);  // again in the same order
        used.insert(channel);
    }
    RC_CHECK(used.size() == 15 && compiled.composition->tracks[30].channel == kPercussionChannel);
    const auto readBack = midi::readSmf(midi::writeSmf(midi::compositionToSmf(*compiled.composition)));
    RC_CHECK(readBack.ok() && readBack.value().tracks.size() >= 31);

    // Without the line: refused, and the hint names it.
    const auto refused = mgl::checkPlan(planWith("", 30));
    // one refusal; the semantic stage also gives the same code as an early warning (MG-154: plans from before stay valid there)
    int refusals = 0;
    for (const auto& d : refused.diagnostics) refusals += d.code == "mgl.arr.too_many_tracks" && d.severity == mgl::Severity::Error ? 1 : 0;
    RC_CHECK(!refused.ok() && refusals == 1);
    for (const auto& d : refused.diagnostics)
        if (d.code == "mgl.arr.too_many_tracks") RC_CHECK(d.hint.find("CHANNELS REPEAT") != std::string::npos);

    // Up to 15 melodic tracks the line changes nothing, and there is no warning.
    const auto fifteen = mgl::checkPlan(planWith("CHANNELS REPEAT\n", 15)), usual = mgl::checkPlan(planWith("", 15));
    RC_CHECK(fifteen.ok() && usual.ok() && countOf(fifteen.diagnostics, "mgl.arr.channel_conflict") == 0);
    RC_CHECK(smfOf(*mgl::compile(*fifteen.document).composition) == smfOf(*mgl::compile(*usual.document).composition));

    // A channel written in the plan stays; the others get around it first.
    auto own = mgl::parseText(planWith("CHANNELS REPEAT\n", 16));
    RC_CHECK(own.document.has_value());
    own.document->tracks[4].channel = 1;
    const auto assigned = mgl::assignChannels(*own.document).channels;
    RC_CHECK(assigned[4] == 1 && assigned[0] == 2 && assigned[15] == 1);

    // Another word and a second line are refused; CHANNELS is still a name.
    RC_CHECK(countOf(mgl::checkPlan(planWith("CHANNELS SHARED\n", 2)).diagnostics, "mgl.parse.expected") == 1);
    RC_CHECK(countOf(mgl::checkPlan(planWith("CHANNELS REPEAT\nCHANNELS REPEAT\n", 2)).diagnostics, "mgl.parse.duplicate_statement") == 1);
    RC_CHECK(mgl::checkPlan("MGL 1\nSECTION CHANNELS 4 BARS\nTRACK CHANNELS { ENGINE bass_octave; ROLE BASS }\n").ok());
    return 0;
}

int writtenForms() {
    const auto with = mgl::parseText(planWith("GENRE POP\nCHANNELS REPEAT\n", 2)), without = mgl::parseText(planWith("GENRE POP\n", 2));
    RC_CHECK(with.document && without.document);
    const auto text = mgl::formatText(*with.document);
    RC_CHECK(text.ok() && text.text->find("GENRE POP\nCHANNELS REPEAT\n") != std::string::npos);
    RC_CHECK(mgl::sameAst(*mgl::parseText(*text.text).document, *with.document));
    RC_CHECK(mgl::toJson(*with.document)["channels"].asString() == "repeat");
    RC_CHECK(mgl::fromJson(mgl::toJson(*with.document)).document->repeatChannels);
    RC_CHECK(!mgl::toJson(*without.document).contains("channels") && mgl::formatText(*without.document).text->find("CHANNELS") == std::string::npos);
    Json wrong = mgl::toJson(*without.document);
    wrong["channels"] = Json("shared");
    RC_CHECK(countOf(mgl::fromJson(wrong).diagnostics, "mgl.schema.enum") == 1);
    return 0;
}

// Eight bars with 15 melodic tracks, and a section plan whose preset adds further parts.
int songFromSource() {
    arrange::SongFromSourceRequest request;
    for (int i = 0; i < 15; ++i) {
        Track t;
        t.id = request.source.allocateId();
        t.name = "SOURCE_" + std::string(1, static_cast<char>('A' + i));
        t.role = TrackRole::Guitar;
        t.channel = i < kPercussionChannel ? i : i + 1;
        Note n;
        n.id = request.source.allocateId();
        n.start = 0;
        n.duration = 480;
        n.pitch = 50 + i;
        t.notes.push_back(n);
        request.source.tracks.push_back(t);
    }
    request.source.sections.push_back({"A", "verse", 0, arrange::kSourceBars});
    const auto chords = mgl::compile(*mgl::parseText("MGL 1\nSECTION A 8 BARS { HARMONY main }\nHARMONY main { Am | F | C | G }\nTRACK B { ENGINE bass_octave; ROLE BASS }\n").document);
    RC_CHECK(chords.ok());
    request.source.chords = chords.composition->chords;
    arrange::SourceSection section;
    section.label = "verse";
    section.roles = {TrackRole::Guitar, TrackRole::Lead, TrackRole::Bass, TrackRole::Pad, TrackRole::Drums};
    request.sections.push_back(section);
    request.requestedBars = section.bars;

    const auto refused = arrange::songFromSource(request);
    RC_CHECK(!refused.ok() && refused.error().code == "score.channels_exhausted");
    request.repeatChannels = true;
    arrange::SongFromSourceReport report;
    const auto song = arrange::songFromSource(request, &report);
    RC_CHECK(song.ok() && song.value().tracks.size() > 15);
    for (std::size_t i = 0; i < 15; ++i) RC_CHECK(song.value().tracks[i].channel == request.source.tracks[i].channel);
    for (const auto& t : song.value().tracks)
        RC_CHECK((t.channel == kPercussionChannel) == (t.role == TrackRole::Drums || t.role == TrackRole::Percussion));
    RC_CHECK(!report.notes.empty() && report.notes.back().find("share 15 MIDI channels") != std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN(mgl_repeat_channels_check) {
    if (plans() != 0 || writtenForms() != 0 || songFromSource() != 0) return 1;
    std::printf("mgl_repeat_channels_check: OK\n");
    return 0;
}
