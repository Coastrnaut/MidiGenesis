// MG-1530 (CAP-0175): boundary-aware melody endings, the export plan before writing, the track loss preview and the loss
// summary by target. Modes (first argument):
//   melody                 backlog.cap_0175.ac01_boundary_aware_melody_endings
//   plan WORK              backlog.cap_0175.ac02_export_plan_before_write
//   preview                backlog.cap_0175.ac03_track_loss_preview_two_lists
//   summary WORK           backlog.cap_0175.ac04_loss_summary_by_target (also writes WORK/summary_song.json and prints the
//                          expected summary line for export_owner_summary.cmake, which runs `midigenesis export` on it)
// The chord-tone and median rules are recomputed here from the contract, not by calling the generator's own helpers.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/export_assistant.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
namespace fs = std::filesystem;

namespace {

// ---------------- AC-1 ----------------
std::vector<int> tonesAt(const Composition& c, Tick t) {
    const ChordEvent* latest = nullptr;
    for (const auto& ch : c.chords) {
        if (ch.pitchClasses.empty() || ch.start > t) continue;
        if (t < ch.start + ch.duration) return ch.pitchClasses;
        if (!latest || ch.start >= latest->start) latest = &ch;
    }
    if (latest) return latest->pitchClasses;
    const bool minor = c.key.scale.find("minor") != std::string::npos || c.key.scale == "dorian" || c.key.scale == "phrygian" ||
                       c.key.scale == "aeolian" || c.key.scale == "locrian";
    return {c.key.tonic % 12, (c.key.tonic + (minor ? 3 : 4)) % 12, (c.key.tonic + 7) % 12};
}

// Sections with melody notes, and how many of them break the ending rule (chord tone; longer than the median with 2+ notes).
struct Endings { int sections = 0, broken = 0; };
Endings endings(const Composition& c) {
    Endings e;
    for (const auto& t : c.tracks) {
        if (t.role != TrackRole::Lead) continue;
        for (const auto& s : c.sections) {
            const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
            std::vector<const Note*> in;
            for (const auto& n : t.notes)
                if (n.start >= a && n.start < b) in.push_back(&n);
            if (in.empty()) continue;
            ++e.sections;
            const Note* last = in.front();
            for (const Note* n : in)
                if (n->start > last->start || (n->start == last->start && n->pitch > last->pitch)) last = n;
            const auto pcs = tonesAt(c, last->start);
            bool ok = std::find(pcs.begin(), pcs.end(), last->pitch % 12) != pcs.end();
            if (in.size() >= 2) {
                std::vector<Tick> d;
                for (const Note* n : in) d.push_back(n->duration);
                std::sort(d.begin(), d.end());
                const std::size_t k = d.size();
                const double median = k % 2 ? double(d[k / 2]) : (double(d[k / 2 - 1]) + double(d[k / 2])) / 2.0;
                ok = ok && double(last->duration) > median;
            }
            if (!ok) ++e.broken;
        }
    }
    return e;
}

int melody() {
    // The first seed whose mode-off song breaks the rule somewhere, so the test proves the mode changes endings.
    for (std::uint64_t seed = 1; seed <= 12; ++seed) {
        gen::ComposeRequest off;
        off.seed = seed;
        auto plain = gen::composeSong(off);
        CHECK(plain.ok());
        const Endings before = endings(plain.value());
        CHECK(before.sections > 0);
        if (before.broken == 0) continue;
        gen::ComposeRequest on = off;
        on.boundaryMelody = true;
        gen::ComposeReport rep;
        auto song = gen::composeSong(on, &rep);
        CHECK(song.ok());
        const Endings after = endings(song.value());
        std::printf("seed %llu: %d of %d sections broke the rule with the mode off, %d with it on\n",
                    static_cast<unsigned long long>(seed), before.broken, before.sections, after.broken);
        CHECK(after.sections > 0 && after.broken == 0);
        CHECK(song.value().metadata.count("melody_endings") && song.value().metadata.at("melody_endings") == "boundary");
        CHECK(!plain.value().metadata.count("melody_endings"));
        CHECK(std::any_of(rep.notes.begin(), rep.notes.end(), [](const std::string& n) { return n.find("ending held on a chord tone") != std::string::npos; }));
        // The mode is saved in the request and re-realising gives the same canonical MIDI hash.
        const Json rj = exporter::requestToJson(on);
        CHECK(rj["boundaryMelody"].asBool(false));
        CHECK(!exporter::requestToJson(off).contains("boundaryMelody"));
        CHECK(exporter::requestFromJson(rj).boundaryMelody);
        const Json m = exporter::reproducibilityManifest(song.value(), &on);
        const auto r = exporter::reproduce(m, m["midiSha256"].asString());
        CHECK(r.deterministic && r.identical);
        // Mode off: the default route, the same bytes as a second plain run.
        auto again = gen::composeSong(off);
        CHECK(again.ok() && midi::writeSmf(midi::compositionToSmf(again.value())) == midi::writeSmf(midi::compositionToSmf(plain.value())));
        return 0;
    }
    std::fprintf(stderr, "no seed broke the rule with the mode off\n");
    return 1;
}

// ---------------- AC-2 ----------------
Composition smallSong() {
    Composition c;
    c.title = "Plan";
    c.sections = {{"a", "verse", 0, 2}};
    Track lead;
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    for (int i = 0; i < 8; ++i) lead.notes.push_back({0, Tick(i) * 480, 480, 60 + i, 90});
    Track bass;
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    bass.channel = 1;
    bass.program = 33;
    bass.notes.push_back({0, 0, 1920, 36, 90});
    c.tracks = {lead, bass};
    for (auto& t : c.tracks) {
        t.id = c.allocateId();
        for (auto& n : t.notes) n.id = c.allocateId();
    }
    return c;
}

std::set<std::string> filesUnder(const fs::path& dir) {
    std::set<std::string> out;
    if (!fs::exists(dir)) return out;
    for (const auto& e : fs::recursive_directory_iterator(dir))
        if (e.is_regular_file()) out.insert(fs::relative(e.path(), dir).generic_string());
    return out;
}

int plan(const std::string& work) {
    const fs::path parent = fs::path(work) / "plan_parent";
    std::error_code ec;
    fs::remove_all(parent, ec);
    fs::create_directories(parent);
    const Composition song = smallSong();
    exporter::AssistantChoice choice;
    choice.name = "Chosen";
    auto p = exporter::planAssistantExport(song, parent.string(), choice);
    CHECK(p.ok());
    CHECK(!p.value().files.empty());
    CHECK(fs::path(p.value().directory).filename() == "Chosen");
    CHECK(filesUnder(parent).empty() && !fs::exists(parent / "Chosen"));  // planning wrote nothing
    std::set<std::string> listed;
    for (const auto& f : p.value().files) listed.insert(f.relative);
    int asked = 0;
    auto r = exporter::runAssistantExport(song, parent.string(), choice, [&](const std::vector<std::string>&) { ++asked; return true; }, nullptr, &p.value());
    CHECK(r.ok() && !r.value().cancelled);
    CHECK(filesUnder(parent / "Chosen") == listed);  // exactly the listed files
    CHECK(std::set<std::string>(r.value().written.begin(), r.value().written.end()) == listed);
    std::printf("plan: %zu files listed before writing, the same %zu written\n", listed.size(), filesUnder(parent / "Chosen").size());
    return 0;
}

// ---------------- AC-3 ----------------
bool has(const std::vector<std::string>& v, const std::string& part) {
    return std::any_of(v.begin(), v.end(), [&](const std::string& s) { return s.find(part) != std::string::npos; });
}

int preview() {
    Composition c;
    Track a;  // no name, velocities 0 and 130, no controllers
    a.role = TrackRole::Piano;
    a.notes = {{0, 0, 480, 60, 0}, {0, 480, 480, 62, 130}, {0, 960, 480, 64, 90}};
    Track b;  // named, controllers: bank select, program change, CC 7 x2, CC 11
    b.name = "Strings";
    b.role = TrackRole::Strings;
    b.channel = 1;
    b.program = 48;
    b.notes = {{0, 0, 960, 67, 80}};
    b.controls = {{0, ControlType::ControlChange, 0, 1}, {0, ControlType::ProgramChange, 49, 0}, {0, ControlType::ControlChange, 7, 100},
                  {480, ControlType::ControlChange, 7, 90}, {480, ControlType::ControlChange, 11, 64}};
    Track m;  // muted, with a pitch bend
    m.name = "Muted";
    m.role = TrackRole::Lead;
    m.channel = 2;
    m.muted = true;
    m.notes = {{0, 0, 480, 72, 90}};
    m.controls = {{0, ControlType::PitchBend, 0, 9000}};
    c.tracks = {a, b, m};

    // Guided export defaults (program changes on, muted kept, no score): nothing is left out; only defaults.
    auto p = exporter::trackLossPreview(c);
    CHECK(p.size() == 3);
    CHECK(p[0].trackName == "piano" || p[0].trackName == roleName(TrackRole::Piano));
    CHECK(has(p[0].defaults, "track name written as") && has(p[0].defaults, "1 note velocities written as 1") &&
          has(p[0].defaults, "1 note velocities written as 127"));
    CHECK(p[0].missingControllers.empty());
    CHECK(p[1].defaults.empty() && p[1].missingControllers.empty());
    CHECK(p[2].defaults.size() == 1 && has(p[2].defaults, "pitch bend values") && p[2].missingControllers.empty());

    // No program changes and muted tracks left out.
    exporter::LossPreviewOptions o;
    o.programChanges = false;
    o.excludeMuted = true;
    p = exporter::trackLossPreview(c, o);
    CHECK(has(p[1].missingControllers, "CC 0: 1 event not in the MIDI files") && has(p[1].missingControllers, "program change: 1 event not in the MIDI files") &&
          has(p[1].missingControllers, "track program 48 not in the MIDI files"));
    CHECK(!has(p[1].missingControllers, "CC 7") && !has(p[1].missingControllers, "CC 11"));  // ordinary controllers stay in MIDI
    CHECK(has(p[2].missingControllers, "pitch bend: 1 event not in the MIDI files (muted track left out)"));
    for (const auto& t : p) {  // the two lists never mix
        for (const auto& d : t.defaults) CHECK(d.find("not in") == std::string::npos);
        for (const auto& x : t.missingControllers) CHECK(x.find("written as") == std::string::npos && x.find("written at") == std::string::npos);
    }

    // A bundle with a score: every controller is missing from score.musicxml.
    exporter::LossPreviewOptions withScore;
    withScore.score = true;
    p = exporter::trackLossPreview(c, withScore);
    CHECK(has(p[1].missingControllers, "CC 7: 2 events not in score.musicxml") && has(p[1].missingControllers, "CC 11: 1 event not in score.musicxml") &&
          has(p[1].missingControllers, "program change: 1 event not in score.musicxml"));
    CHECK(has(p[2].missingControllers, "pitch bend: 1 event not in score.musicxml"));
    CHECK(has(p[0].defaults, "track name written as"));

    const auto lines = exporter::trackLossPreviewLines(exporter::trackLossPreview(c));
    CHECK(lines.size() == 6);
    CHECK(lines[0].find(": filled with defaults: ") != std::string::npos && lines[1].find(": controllers missing: none") != std::string::npos);
    for (const auto& l : lines) std::printf("%s\n", l.c_str());
    return 0;
}

// ---------------- AC-4 ----------------
Composition lossySong() {
    Composition c;
    c.title = "Losses";
    c.key = KeySignature{2, "dorian"};  // a modal key the MIDI key signature cannot name: key_change
    c.sections = {{"a", "verse", 0, 2}};
    Track lead;
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    // Two overlapping notes of one key: the MIDI writer rewrites them (same_pitch_overlap).
    lead.notes = {{0, 0, 960, 64, 90}, {0, 480, 960, 64, 70}, {0, 1920, 480, 67, 100}};
    lead.controls = {{0, ControlType::ControlChange, 11, 80}};  // the score carries no controllers
    c.tracks = {lead};
    for (auto& t : c.tracks) {
        t.id = c.allocateId();
        for (auto& n : t.notes) n.id = c.allocateId();
    }
    return c;
}

int summary(const std::string& work) {
    const Composition song = lossySong();
    const fs::path parent = fs::path(work) / "summary_bundles";
    std::error_code ec;
    fs::remove_all(parent, ec);
    fs::create_directories(parent);
    exporter::BundleOptions bo;
    bo.renderAudio = false;
    auto b = exporter::exportBundle(song, nullptr, parent.string(), "losses", bo);
    CHECK(b.ok());
    const auto& items = b.value().dropReport.items;
    int midi = 0, score = 0, keys = 0;
    for (const auto& d : items) {
        if (d.kind == "key_change") ++keys;
        else if (d.target == "score.musicxml") ++score;
        else if (d.target.size() > 4 && d.target.substr(d.target.size() - 4) == ".mid") ++midi;
    }
    const auto s = exporter::summarizeLosses(b.value().dropReport);
    std::printf("items=%zu midi=%d musicxml=%d key_names=%d\n", items.size(), s.midi, s.musicxml, s.keyNames);
    CHECK(midi > 0 && score > 0 && keys > 0);  // all three kinds are present in the planted song
    CHECK(s.midi == midi && s.musicxml == score && s.keyNames == keys);
    CHECK(s.total() == static_cast<int>(items.size()));
    CHECK(s.line() == "export_summary: midi_losses=" + std::to_string(midi) + " musicxml_losses=" + std::to_string(score) +
                          " key_name_changes=" + std::to_string(keys));
    CHECK(exporter::summarizeLosses(exporter::ExportDropReport{}).total() == 0);
    // The song for the CLI half of the test, and the line it must print.
    std::ofstream(fs::path(work) / "summary_song.json", std::ios::binary) << toJson(song).dump(1) << "\n";
    std::printf("expected: %s\n", s.line().c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(export_owner_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    const std::string work = argc > 2 ? argv[2] : ".";
    int rc = 1;
    if (which == "melody") rc = melody();
    else if (which == "plan") rc = plan(work);
    else if (which == "preview") rc = preview();
    else if (which == "summary") rc = summary(work);
    else std::fprintf(stderr, "usage: export_owner_check melody|plan WORK|preview|summary WORK\n");
    if (rc == 0) std::printf("export_owner_check: OK\n");
    return rc;
}
