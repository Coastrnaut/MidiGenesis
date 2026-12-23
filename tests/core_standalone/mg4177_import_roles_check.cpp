// MG-4177 core.mg4177_import_roles (spec specs/4177-mg-4177-import-role-from-own-names): a song exported by MidiGenesis
// is read back with its own track roles when the person's import asks for the names_v2 reading; every other reader keeps
// program_v1 and reads as today.
//   - 13 tracks, one per role, each named after its role in another spelling ("Drums", "BASS", "pad 2", "Strings_1", ...)
//     and each with a program that alone reads as another role: names_v2 gives 13 of 13 and lists them in order;
//     program_v1 and the default give today's roles and list nothing.
//   - channel 10: "lead" stays drums and is not listed; "percussion" is percussion and is listed.
//   - a song mark wins over the name, without a remark; a file track on two channels gives two named parts.
//   - foreign names ("Synth 1", "ARP", "Lead Guitar", "pad 2024", "pad - 2", "Bäss", "MEL"): the same song and report in
//     both readings.
//   - openSong: under names_v2 the bass by register does not move a named part (it picks another); under program_v1 it is
//     as today.
// judgeNamed() and judgeDefault() are the acceptance. Planted faults: the program-only reading (SC-001) and a names_v2
// default (SC-004) must fail them. Qt-free, offline.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_marks.h"
#include "midigenesis/midi/song_open.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using midi::ImportOptions;
using midi::ImportReport;
using midi::RoleReading;

struct Part {
    std::string name;
    TrackRole role;  // the role the song has before export (and the name says)
    int program;     // a program that alone reads as another role
    int channel;
    int pitch;
};

// The 13 roles in kRoleNames order, each named in another spelling.
const std::vector<Part> kOwn = {
    {"Drums", TrackRole::Drums, 0, 0, 60},          {"BASS", TrackRole::Bass, 81, 1, 40},
    {"piano", TrackRole::Piano, 33, 2, 60},         {"Lead", TrackRole::Lead, 0, 3, 72},
    {"pad 2", TrackRole::Pad, 81, 4, 64},           {"Strings_1", TrackRole::Strings, 0, 5, 67},
    {"arpeggio", TrackRole::Arpeggio, 81, 6, 76},   {"guitar-12", TrackRole::Guitar, 0, 7, 55},
    {" winds\t", TrackRole::Winds, 0, 8, 79},       {"BRASS", TrackRole::Brass, 0, 10, 58},
    {"Chords", TrackRole::Chords, 0, 11, 62},       {"percussion", TrackRole::Percussion, 0, 12, 50},
    {"OTHER 7", TrackRole::Other, 0, 13, 65},
};

Composition songOf(const std::vector<Part>& parts) {
    Composition c;
    c.title = "Own roles";
    for (const auto& p : parts) {
        Track t;
        t.id = c.allocateId();
        t.name = p.name;
        t.role = p.role;
        t.program = p.program;
        t.channel = p.channel;
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 240;
            n.pitch = p.pitch;
            n.velocity = 90;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

std::vector<std::uint8_t> bytesOf(const Composition& c, bool marks = false) {
    auto f = midi::compositionToSmf(c);
    if (marks) midi::addSongMarks(c, f);
    return midi::writeSmf(f);
}

struct Read {
    bool ok = false;
    Composition song;
    ImportReport report;
};

Read readWith(const std::vector<std::uint8_t>& bytes, const ImportOptions* options) {
    Read r;
    auto smf = midi::readSmf(bytes);
    if (!smf) return r;
    auto c = options ? midi::smfToComposition(smf.value(), r.report, *options) : midi::smfToComposition(smf.value(), r.report);
    if (!c) return r;
    r.song = std::move(c).take();
    r.ok = true;
    return r;
}

ImportOptions reading(RoleReading v) {
    ImportOptions o;
    o.roleReading = v;
    return o;
}

// The roles as the names say them, every part listed in order: "" when that holds.
std::string judgeNamed(const Read& r, const std::vector<Part>& parts) {
    if (!r.ok || r.song.tracks.size() != parts.size()) return "the file was not read as " + std::to_string(parts.size()) + " parts";
    for (std::size_t i = 0; i < parts.size(); ++i)
        if (r.song.tracks[i].role != parts[i].role)
            return "part '" + parts[i].name + "' came back as " + roleName(r.song.tracks[i].role) + ", its name says " + roleName(parts[i].role);
    if (r.report.namedRoles.size() != parts.size()) return "named parts listed: " + std::to_string(r.report.namedRoles.size());
    for (std::size_t i = 0; i < parts.size(); ++i)
        if (r.report.namedRoles[i] != r.song.tracks[i].id) return "the named parts are not listed in order";
    return {};
}

std::vector<TrackRole> programRoles(const std::vector<Part>& parts) {  // what channel and program alone give
    std::vector<TrackRole> out;
    for (const auto& p : parts) {
        const int g = p.program;
        out.push_back(p.channel == kPercussionChannel ? TrackRole::Drums
                      : g < 8 ? TrackRole::Piano : g < 24 ? TrackRole::Chords : g < 32 ? TrackRole::Guitar : g < 40 ? TrackRole::Bass
                      : g < 52 ? TrackRole::Strings : g < 56 ? TrackRole::Pad : g < 64 ? TrackRole::Brass : g < 80 ? TrackRole::Winds
                      : g < 88 ? TrackRole::Lead : g < 96 ? TrackRole::Pad : TrackRole::Other);
    }
    return out;
}

// A reader with these (default) options reads today's roles and lists nothing: "" when that holds.
std::string judgeDefault(const ImportOptions& options, const midi::OpenOptions& open, const std::vector<std::uint8_t>& bytes, const std::vector<Part>& parts) {
    if (options.roleReading != RoleReading::ProgramV1 || open.roleReading != RoleReading::ProgramV1)
        return "the default reading is " + midi::roleReadingName(options.roleReading) + "/" + midi::roleReadingName(open.roleReading);
    const Read r = readWith(bytes, &options);
    const auto want = programRoles(parts);
    if (!r.ok || r.song.tracks.size() != want.size()) return "not read";
    for (std::size_t i = 0; i < want.size(); ++i)
        if (r.song.tracks[i].role != want[i]) return "part '" + parts[i].name + "' is " + roleName(r.song.tracks[i].role) + " by default";
    if (!r.report.namedRoles.empty()) return "a default reader lists named parts";
    auto opened = midi::openSong(bytes, "own.mid", open);
    if (!opened || !opened->report.namedRoles.empty()) return "openSong by default lists named parts";
    return {};
}

std::string reportText(const ImportReport& r) {
    std::string s;
    for (const auto& w : r.warnings) s += w.code + "|" + w.message + "|" + std::to_string(w.track) + "|" + std::to_string(w.tick) + "|" + w.value + "\n";
    s += std::to_string(r.unmatchedNoteOffs) + " " + std::to_string(r.danglingNoteOns) + " " + std::to_string(r.droppedSysEx) + " " +
         std::to_string(r.droppedMeta) + " " + std::to_string(r.releaseVelocities) + "\n";
    for (const auto id : r.tracksWithoutProgram) s += std::to_string(id) + ",";
    for (const auto& t : r.sourceTracks) s += std::to_string(t.part) + ":" + std::to_string(t.smfTrack) + ":" + t.name + ";";
    for (const auto id : r.namedRoles) s += "named " + std::to_string(id) + ";";
    return s;
}

std::string songText(const Composition& c) {
    std::string s = edit::canonicalEventHash(c) + "\n";
    for (const auto& t : c.tracks)
        s += std::to_string(t.id) + " " + t.name + " " + roleName(t.role) + " " + std::to_string(t.program) + " " + std::to_string(t.channel) + "\n";
    const auto again = midi::writeSmf(midi::compositionToSmf(c));
    s += std::to_string(again.size()) + ":" + std::string(again.begin(), again.end());
    return s;
}

const Track* named(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

bool listed(const ImportReport& r, StableId id) { return std::find(r.namedRoles.begin(), r.namedRoles.end(), id) != r.namedRoles.end(); }

}  // namespace

MG_TEST_MAIN(mg4177_import_roles_check) {
    // The name rule (FR-003).
    CHECK(midi::roleNamedByTrackName("Arpeggio") == TrackRole::Arpeggio);
    CHECK(midi::roleNamedByTrackName("  LEAD\t") == TrackRole::Lead);
    CHECK(midi::roleNamedByTrackName("pad 2") == TrackRole::Pad && midi::roleNamedByTrackName("bass_1") == TrackRole::Bass);
    CHECK(midi::roleNamedByTrackName("guitar-123") == TrackRole::Guitar);
    for (const char* none : {"", "ARP", "MEL", "KEYS", "Lead Guitar", "bassline", "pad 2024", "pad - 2", "pad  2", "pad2", "pad_", "Bäss", "2 pad"})
        CHECK(!midi::roleNamedByTrackName(none).has_value());
    CHECK(midi::roleReadingName(RoleReading::ProgramV1) == "program_v1" && midi::roleReadingName(RoleReading::NamesV2) == "names_v2");

    // Story 1: 13 of 13 under names_v2 (SC-001).
    const auto own = bytesOf(songOf(kOwn));
    const ImportOptions v2 = reading(RoleReading::NamesV2);
    const Read byName = readWith(own, &v2);
    std::string why = judgeNamed(byName, kOwn);
    if (!why.empty()) std::fprintf(stderr, "%s\n", why.c_str());
    CHECK(why.empty());
    // planted (SC-001): the program alone
    const ImportOptions v1 = reading(RoleReading::ProgramV1);
    const Read byProgram = readWith(own, &v1);
    CHECK(byProgram.ok && !judgeNamed(byProgram, kOwn).empty());
    CHECK(byProgram.ok && byProgram.song.tracks[6].role == TrackRole::Lead);  // the arpeggio reads as a lead today

    // Story 2: every other reader keeps program_v1 (SC-004), and the named file reads as today by default.
    why = judgeDefault(ImportOptions{}, midi::OpenOptions{}, own, kOwn);
    if (!why.empty()) std::fprintf(stderr, "%s\n", why.c_str());
    CHECK(why.empty());
    {
        const Read byDefault = readWith(own, nullptr);  // the two-argument reader
        CHECK(byDefault.ok && songText(byDefault.song) == songText(byProgram.song) && reportText(byDefault.report) == reportText(byProgram.report));
        midi::OpenOptions plantedOpen;
        plantedOpen.roleReading = RoleReading::NamesV2;
        CHECK(!judgeDefault(v2, midi::OpenOptions{}, own, kOwn).empty());  // planted: a names_v2 default
        CHECK(!judgeDefault(ImportOptions{}, plantedOpen, own, kOwn).empty());
    }

    // Story 2: foreign names give the same song and report in both readings (SC-002, FR-009).
    {
        const std::vector<Part> foreign = {
            {"Synth 1", TrackRole::Other, 81, 0, 72}, {"ARP", TrackRole::Other, 81, 1, 76},     {"Lead Guitar", TrackRole::Other, 0, 2, 60},
            {"pad 2024", TrackRole::Other, 33, 3, 40}, {"pad - 2", TrackRole::Other, 48, 4, 64}, {"B\xC3\xA4ss", TrackRole::Other, 0, 5, 45},
            {"MEL", TrackRole::Other, 81, 6, 74},
        };
        const auto bytes = bytesOf(songOf(foreign));
        const Read a = readWith(bytes, &v1), b = readWith(bytes, &v2);
        CHECK(a.ok && b.ok && songText(a.song) == songText(b.song) && reportText(a.report) == reportText(b.report));
        CHECK(b.report.namedRoles.empty());
    }

    // Story 3: channel 10 (FR-005, SC-003).
    {
        const std::vector<Part> drums = {{"lead", TrackRole::Drums, 0, kPercussionChannel, 38}, {"percussion", TrackRole::Percussion, 0, kPercussionChannel, 42}};
        const Read r = readWith(bytesOf(songOf(drums)), &v2);
        CHECK(r.ok && r.song.tracks.size() == 2);
        CHECK(r.song.tracks[0].role == TrackRole::Drums && !listed(r.report, r.song.tracks[0].id));
        CHECK(r.song.tracks[1].role == TrackRole::Percussion && listed(r.report, r.song.tracks[1].id));
    }

    // A song mark wins over the name, without a remark (FR-004).
    {
        Composition c = songOf({{"lead", TrackRole::Arpeggio, 81, 0, 76}, {"Strings", TrackRole::Strings, 0, 1, 60}});
        const auto bytes = bytesOf(c, true);
        const Read r = readWith(bytes, &v2), today = readWith(bytes, &v1);
        CHECK(r.ok && r.song.tracks[0].role == TrackRole::Arpeggio && !listed(r.report, r.song.tracks[0].id));
        CHECK(r.ok && r.song.tracks[1].role == TrackRole::Strings && !listed(r.report, r.song.tracks[1].id));
        CHECK(today.ok && r.report.warnings.size() == today.report.warnings.size());
    }

    // One file track on two channels gives two parts, each with the role the file track's name says (edge case).
    {
        auto f = midi::compositionToSmf(songOf({{"pad", TrackRole::Pad, 81, 0, 64}, {"second", TrackRole::Pad, 81, 1, 67}}));
        CHECK(f.tracks.size() == 3);
        for (const auto& e : f.tracks[2].events)
            if (!e.isMeta()) f.tracks[1].events.push_back(e);
        f.tracks.pop_back();
        std::stable_sort(f.tracks[1].events.begin(), f.tracks[1].events.end(), [](const midi::RawEvent& x, const midi::RawEvent& y) {
            const bool xe = x.isMeta() && x.metaType == 0x2F, ye = y.isMeta() && y.metaType == 0x2F;
            return x.tick != y.tick ? x.tick < y.tick : (!xe && ye);
        });
        const Read r = readWith(midi::writeSmf(f), &v2);
        CHECK(r.ok && r.song.tracks.size() == 2);
        CHECK(r.ok && r.song.tracks[0].name == "pad ch1" && r.song.tracks[1].name == "pad ch2");
        CHECK(r.ok && r.song.tracks[0].role == TrackRole::Pad && r.song.tracks[1].role == TrackRole::Pad && r.report.namedRoles.size() == 2);
    }

    // openSong: the bass by register does not move a named part (FR-008).
    {
        const auto bytes = bytesOf(songOf({{"lead", TrackRole::Lead, 0, 0, 36}, {"Low synth", TrackRole::Other, 0, 1, 40}, {"Keys", TrackRole::Piano, 0, 2, 72}}));
        midi::OpenOptions names;
        names.roleReading = RoleReading::NamesV2;
        auto byName = midi::openSong(bytes, "bass.mid", names);
        auto today = midi::openSong(bytes, "bass.mid");
        CHECK(byName.ok() && today.ok());
        const Track* lead = named(byName->song, "lead");
        const Track* low = named(byName->song, "Low synth");
        CHECK(lead && lead->role == TrackRole::Lead && low && low->role == TrackRole::Bass);
        CHECK(byName->report.hasWarning(midi::kBassFromRegister));
        const Track* todayLead = named(today->song, "lead");
        CHECK(todayLead && todayLead->role == TrackRole::Bass && today->report.namedRoles.empty());  // as today: the lowest line
    }

    std::printf("mg4177_import_roles_check: OK\n");
    return 0;
}
