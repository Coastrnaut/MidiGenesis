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
#include <cstdint>
#include <filesystem>
#include <functional>
#include <iterator>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/export_assistant.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/export/ai_provenance.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/expression.h"
#include "independent_reader.h"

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
    CHECK(saveProject((fs::path(work) / "summary_song.mgproj").string(), song).ok());
    std::printf("expected: %s\n", s.line().c_str());
    return 0;
}

// ======================= MG-1533 (CAP-0178) =======================
std::vector<std::uint8_t> fileBytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
std::string fileText(const fs::path& p) {
    const auto b = fileBytes(p);
    return std::string(b.begin(), b.end());
}
Result<exporter::BundleResult> bundleOf(const Composition& song, const std::string& work, const std::string& name, exporter::BundleOptions bo = {}) {
    const fs::path parent = fs::path(work) / "cap0178";
    std::error_code ec;
    fs::remove_all(parent / name, ec);
    fs::create_directories(parent);
    bo.renderAudio = false;
    bo.includeVariations = false;  // the report's targets: full_composition.mid and score.musicxml
    return exporter::exportBundle(song, nullptr, parent.string(), name, bo);
}
void giveIds(Composition& c) {
    for (auto& t : c.tracks) {
        t.id = c.allocateId();
        for (auto& n : t.notes) n.id = c.allocateId();
    }
}

// ---------------- AC-1: controller ramp ----------------
bool monotonic(const std::vector<roll::LaneValue>& v, bool up) {
    for (std::size_t i = 1; i < v.size(); ++i)
        if (up ? v[i].value < v[i - 1].value : v[i].value > v[i - 1].value) return false;
    return true;
}
bool evenlySpaced(const std::vector<roll::LaneValue>& v, Tick step) {
    for (std::size_t i = 1; i + 1 < v.size(); ++i)
        if (v[i].tick - v[i - 1].tick != step) return false;
    return v.size() < 2 || (v.back().tick - v[v.size() - 2].tick > 0 && v.back().tick - v[v.size() - 2].tick <= step);
}

int ramp() {
    const roll::ExpressionLane cc11 = roll::controllerLane(11);
    const auto grid = [](Tick step) { return std::function<Tick(Tick)>([step](Tick t) { return t + step; }); };
    // A shallow rise: the free line drops repeated values, the ramp keeps one event per grid step.
    const auto up = roll::rampLine(cc11, 0, 64, 960, 70, grid(120));
    CHECK(up.size() == 9 && up.front().tick == 0 && up.back().tick == 960 && up.front().value == 64 && up.back().value == 70);
    CHECK(monotonic(up, true) && evenlySpaced(up, 120));
    CHECK(roll::drawLine(cc11, 0, 64, 960, 70, grid(120)).size() < up.size());
    // SC-001: 8 value steps over 16 grid steps -> 17 events, equal spacing, no reversal.
    const auto sc1 = roll::rampLine(cc11, 0, 40, 16 * 120, 48, grid(120));
    CHECK(sc1.size() == 17 && evenlySpaced(sc1, 120) && monotonic(sc1, true) && sc1.back().value == 48);
    const auto down = roll::rampLine(cc11, 1920, 20, 0, 100, grid(480));  // drawn right to left: falls from 100 to 20
    CHECK(down.size() == 5 && monotonic(down, false) && evenlySpaced(down, 480) && down.front().value == 100 && down.back().value == 20);
    const auto ragged = roll::rampLine(cc11, 0, 0, 1000, 127, grid(480));  // the end off the grid: last step shorter
    CHECK(ragged.size() == 4 && ragged.back().tick == 1000 && monotonic(ragged, true) && evenlySpaced(ragged, 480));
    CHECK(roll::rampLine(cc11, 240, 50, 240, 90, grid(120)).size() == 1);  // zero length: one point
    CHECK(roll::rampLine(cc11, 0, 10, 60, 90, grid(120)).size() == 2);     // shorter than one step: start and end
    const roll::ExpressionLane sus = roll::sustainLane();
    CHECK(roll::rampLine(sus, 0, 0, 960, 127, grid(120)) == roll::drawLine(sus, 0, 0, 960, 127, grid(120)));
    // Drawn into a song as one edit; saving and reopening reads the same events back.
    Composition c = smallSong();
    const roll::Scene sc = roll::Scene::build(c).value();
    const roll::EditScope scope = roll::focusScope(c, roll::LayerOrder::fromScene(sc));
    const StableId track = c.tracks[0].id;
    const auto edit = roll::drawEdit(track, cc11, up, scope.token());
    CHECK(roll::applyExpressionEdit(c, edit, scope).ok());
    const auto written = roll::laneValues(c.tracks[0], cc11);
    CHECK(written == up);
    auto reopened = compositionFromJson(Json::parse(toJson(c).dump(1)).value());
    CHECK(reopened.ok());
    CHECK(roll::laneValues(reopened.value().tracks[0], cc11) == up);
    std::printf("ramp: %zu events at 120 ticks, %d..%d\n", up.size(), up.front().value, up.back().value);
    return 0;
}

// ---------------- AC-2: marks round trip ----------------
int marks(const std::string& work) {
    const std::string licence = "CC BY 4.0 <test & licence>";
    exporter::AiProvenanceMark mark;
    mark.models = {"model-a"};
    mark.roles = {"composer"};
    mark.appVersion = "test";
    mark.revisionToken = "rev-1";
    mark.licence = licence;
    exporter::BundleOptions bo;
    bo.aiProvenance = mark;
    bo.licence = licence;
    auto b = bundleOf(smallSong(), work, "marked", bo);
    CHECK(b.ok());
    const fs::path dir = b.value().directory;
    auto smf = midi::readSmf(fileBytes(dir / "full_composition.mid"));
    CHECK(smf.ok());
    midi::ImportReport rep;
    auto fromMidi = midi::smfToComposition(smf.value(), rep);
    CHECK(fromMidi.ok());
    CHECK(fromMidi.value().metadata.count("ai_provenance") && fromMidi.value().metadata.at("ai_provenance") == mark.text());
    CHECK(fromMidi.value().metadata.count("licence") && fromMidi.value().metadata.at("licence") == licence);
    auto fromScore = exporter::readMusicXml(fileText(dir / "score.musicxml"));
    CHECK(fromScore.ok());
    CHECK(fromScore.value().song.metadata.count("ai_provenance") && fromScore.value().song.metadata.at("ai_provenance") == mark.text());
    CHECK(fromScore.value().song.metadata.count("licence") && fromScore.value().song.metadata.at("licence") == licence);
    // Without marks nothing comes back (no empty values).
    auto plain = bundleOf(smallSong(), work, "plain");
    CHECK(plain.ok());
    auto smf2 = midi::readSmf(fileBytes(fs::path(plain.value().directory) / "full_composition.mid"));
    CHECK(smf2.ok());
    auto m2 = midi::smfToComposition(smf2.value(), rep);
    auto s2 = exporter::readMusicXml(fileText(fs::path(plain.value().directory) / "score.musicxml"));
    CHECK(m2.ok() && s2.ok());
    CHECK(!m2.value().metadata.count("ai_provenance") && !m2.value().metadata.count("licence"));
    CHECK(!s2.value().song.metadata.count("ai_provenance") && !s2.value().song.metadata.count("licence"));
    std::printf("marks: both files read back the mark and the licence\n");
    return 0;
}

// ---------------- AC-3: tempo drop classed audible ----------------
Composition tempoSong() {
    Composition c = smallSong();  // 2 bars
    c.timeMap.setTempo(0, 120.0);
    c.timeMap.setTempo(960, 100.75);  // written to the score as 101 BPM (changed)
    c.timeMap.setTempo(7680, 90.0);   // after the last measure: not in the score (dropped)
    return c;
}

int tempo(const std::string& work) {
    auto b = bundleOf(tempoSong(), work, "tempo");
    CHECK(b.ok());
    const auto& report = b.value().dropReport;
    int listed = 0;
    for (const auto& d : report.items)
        if (d.kind == "tempo_change") {
            ++listed;
            CHECK(d.target == "score.musicxml" && exporter::dropAudibility(d.kind) == "audible");
        }
    CHECK(listed == 2);
    const auto lines = exporter::exportDropClassLines(report);
    CHECK(std::find(lines.begin(), lines.end(), std::string("export_drop_class: tempo_change=audible")) != lines.end());
    CHECK(exporter::dropAudibility("key_change") == "cosmetic" && exporter::dropAudibility("chord_symbol") == "cosmetic" &&
          exporter::dropAudibility("muted_track") == "cosmetic" && exporter::dropAudibility("controllers") == "audible" &&
          exporter::dropAudibility("no_such_kind") == "audible");
    const auto score = mgtest::readScoreIndependently(fileText(fs::path(b.value().directory) / "score.musicxml"));
    CHECK(std::find(score.tempoValues.begin(), score.tempoValues.end(), 90) == score.tempoValues.end());
    CHECK(std::find(score.tempoValues.begin(), score.tempoValues.end(), 101) != score.tempoValues.end());
    std::printf("tempo: %d tempo items, audible\n", listed);
    return 0;
}

// ---------------- AC-7 song: chords with and without a top-voice accent ----------------
Composition accentSong() {
    Composition c;
    c.title = "Accents";
    c.sections = {{"a", "verse", 0, 4}};
    Track keys;
    keys.name = "Keys";
    keys.role = TrackRole::Piano;
    keys.channel = 0;
    keys.notes = {{0, 0, 480, 60, 70}, {0, 0, 480, 64, 70}, {0, 0, 480, 67, 70},                  // bar 1: even, no accent
                  {0, 1920, 480, 60, 70}, {0, 1920, 480, 64, 72}, {0, 1920, 480, 67, 95},         // bar 2: top +23 -> lost
                  {0, 3840, 480, 60, 70}, {0, 3840, 480, 64, 70}, {0, 3840, 480, 67, 79},         // bar 3: +9 -> not an accent
                  {0, 5760, 480, 60, 70}, {0, 5760, 480, 64, 70}, {0, 5760, 480, 67, 100}};       // bar 4: accented chord
    for (std::size_t i = 9; i < 12; ++i) keys.notes[i].articulation = Articulation::Accent;  // the chord is written with <accent/>
    Track drums;
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    drums.channel = 9;
    drums.notes = {{0, 1920, 120, 36, 60}, {0, 1920, 120, 42, 120}};  // drums: never a chord
    c.tracks = {keys, drums};
    giveIds(c);
    return c;
}

int accent(const std::string& work) {
    auto b = bundleOf(accentSong(), work, "accents");
    CHECK(b.ok());
    std::vector<const exporter::ExportDrop*> lost;
    for (const auto& d : b.value().dropReport.items)
        if (d.kind == "top_voice_accent") lost.push_back(&d);
    CHECK(lost.size() == 1);
    CHECK(lost[0]->target == "score.musicxml" && lost[0]->tick == 1920 && lost[0]->pitch == 67 && lost[0]->trackName == "Keys");
    CHECK(lost[0]->detail.find("bar 2") != std::string::npos);
    CHECK(exporter::dropAudibility("top_voice_accent") == "audible");
    const auto score = mgtest::readScoreIndependently(fileText(fs::path(b.value().directory) / "score.musicxml"));
    CHECK(score.accents == 1 && score.perNoteDynamics == 0);  // only bar 4's written accent is in the score
    // A song with no accented chord top gets no such item.
    auto plain = bundleOf(smallSong(), work, "no_accents");
    CHECK(plain.ok());
    for (const auto& d : plain.value().dropReport.items) CHECK(d.kind != "top_voice_accent");
    std::printf("accent: %s\n", lost[0]->detail.c_str());
    return 0;
}

// ---------------- AC-4: an independent reader confirms the report ----------------
int reader(const std::string& work) {
    Composition song = lossySong();  // dorian key, same-pitch overlap, CC 11
    song.timeMap.setTempo(0, 120.0);
    song.timeMap.setTempo(960, 100.75);
    Track keys = accentSong().tracks[0];
    keys.channel = 2;
    keys.notes.resize(6);  // bars 1-2 chords: one lost top-voice accent
    song.tracks.push_back(keys);
    giveIds(song);
    song.sections = {{"a", "verse", 0, 2}};
    auto b = bundleOf(song, work, "reader");
    CHECK(b.ok());
    const fs::path dir = b.value().directory;
    const auto& items = b.value().dropReport.items;
    auto listed = [&](const std::string& target, const std::string& kind) {
        return std::any_of(items.begin(), items.end(), [&](const exporter::ExportDrop& d) { return d.target == target && d.kind == kind; });
    };
    std::set<std::string> confirmed;
    // ---- the MIDI file ----
    const auto midiFile = mgtest::readSmfIndependently(fileBytes(dir / "full_composition.mid"));
    if (!midiFile.ok) std::fprintf(stderr, "independent reader: %s\n", midiFile.error.c_str());
    CHECK(midiFile.ok);
    std::size_t songNotes = 0, songCc = 0;
    bool songOverlap = false;
    for (const auto& t : song.tracks) {
        songNotes += t.notes.size();
        for (const auto& e : t.controls) songCc += e.type == ControlType::ControlChange ? 1 : 0;
        for (std::size_t i = 0; i < t.notes.size(); ++i)
            for (std::size_t j = 0; j < t.notes.size(); ++j)
                if (i != j && t.notes[i].pitch == t.notes[j].pitch && t.notes[j].start > t.notes[i].start &&
                    t.notes[j].start < t.notes[i].end()) songOverlap = true;
    }
    // same-pitch overlap: the song has one, the file has none -> must be listed; listed -> the file must show it rewritten.
    CHECK(midiFile.overlappingOns == 0);
    CHECK(songOverlap == listed("full_composition.mid", "same_pitch_overlap"));
    if (songOverlap) confirmed.insert("full_composition.mid/same_pitch_overlap");
    // MG-2614 (FR-005): the per-track files are in the report too. Each per-track file is read on its own: its part
    // holds a same-pitch overlap in the song, the file has none -> listed for that file; listed -> the part had one.
    for (const auto& entry : fs::directory_iterator(dir / "tracks")) {
        const std::string name = entry.path().filename().string();
        const std::string target = "tracks/" + name;
        const std::size_t ti = static_cast<std::size_t>(std::stoi(name.substr(0, 2))) - 1;  // NN_<name>.mid, no muted parts
        CHECK(ti < song.tracks.size());
        const auto& t = song.tracks[ti];
        bool partOverlap = false;
        for (std::size_t i = 0; i < t.notes.size(); ++i)
            for (std::size_t j = 0; j < t.notes.size(); ++j)
                if (i != j && t.notes[i].pitch == t.notes[j].pitch && t.notes[j].start > t.notes[i].start &&
                    t.notes[j].start < t.notes[i].end()) partOverlap = true;
        const auto partFile = mgtest::readSmfIndependently(fileBytes(entry.path()));
        if (!partFile.ok) std::fprintf(stderr, "independent reader %s: %s\n", target.c_str(), partFile.error.c_str());
        CHECK(partFile.ok);
        CHECK(partFile.overlappingOns == 0);
        CHECK(partFile.notes.size() == t.notes.size());
        CHECK(partOverlap == listed(target, "same_pitch_overlap"));
        if (partOverlap) confirmed.insert(target + "/same_pitch_overlap");
    }
    // key: a dorian key has no MIDI key signature of its own -> listed; the file holds a major/minor signature.
    CHECK(!midiFile.keySignatures.empty());
    CHECK(listed("full_composition.mid", "key_change"));
    confirmed.insert("full_composition.mid/key_change");
    // notes, controllers and tempos are all in the MIDI file -> nothing of them may be listed for it.
    CHECK(midiFile.notes.size() == songNotes);
    std::size_t fileCc = 0;
    for (const auto& [cc, n] : midiFile.controllerCounts) fileCc += cc == 11 ? n : 0;
    CHECK(fileCc >= 1 && !listed("full_composition.mid", "controllers"));
    CHECK(midiFile.tempoTicks.size() == song.timeMap.tempos().size() && !listed("full_composition.mid", "tempo_change"));
    // ---- the score ----
    const auto score = mgtest::readScoreIndependently(fileText(dir / "score.musicxml"));
    CHECK(score.notes > 0);
    CHECK(songCc > 0 && score.controllerElements == 0 && listed("score.musicxml", "controllers"));
    confirmed.insert("score.musicxml/controllers");
    CHECK(score.perNoteDynamics == 0 && listed("score.musicxml", "velocities"));  // velocities become dynamics marks
    confirmed.insert("score.musicxml/velocities");
    CHECK(std::find(score.tempoValues.begin(), score.tempoValues.end(), 101) != score.tempoValues.end() && listed("score.musicxml", "tempo_change"));
    confirmed.insert("score.musicxml/tempo_change");
    CHECK(score.accents == 0 && listed("score.musicxml", "top_voice_accent"));
    confirmed.insert("score.musicxml/top_voice_accent");
    // overlapping notes of one key in the first part (the Lead): the song holds two E4s of 2 quarters each, starting a
    // quarter apart; a written E4 shorter than 2 quarters shows the truncation.
    {
        bool shortE4 = false;
        for (const auto& n : score.noteList)
            if (n.part == 0 && !n.rest && n.step == "E" && n.alter == 0 && n.octave == 4 && n.duration < 2 * score.divisions) shortE4 = true;
        CHECK(score.divisions > 0);
        CHECK(shortE4 == listed("score.musicxml", "overlap_truncated"));
        if (shortE4) confirmed.insert("score.musicxml/overlap_truncated");
    }
    // No unlisted drop and no unconfirmed item: every item's (target, kind) is one the reader confirmed, or a kind this
    // reader cannot see in a file (listed in the contract) and then only with a detail.
    const std::set<std::string> unseen = {"microtiming", "legato"};  // not planted in this song
    for (const auto& d : items) {
        const std::string key = d.target + "/" + d.kind;
        if (!confirmed.count(key) && !unseen.count(d.kind)) {
            std::fprintf(stderr, "unconfirmed item %s: %s\n", key.c_str(), d.detail.c_str());
            return 1;
        }
    }
    std::printf("reader: %zu items, %zu confirmed (target, kind) pairs\n", items.size(), confirmed.size());
    return 0;
}

// ---------------- AC-5: the studio's report rows match export_report.json ----------------
int rows(const std::string& work) {
    auto b = bundleOf(lossySong(), work, "rows");
    CHECK(b.ok());
    const auto view = exporter::exportReportRows(b.value().dropReport);
    auto j = Json::parse(fileText(fs::path(b.value().directory) / "export_report.json"));
    CHECK(j.ok());
    const auto& items = j.value()["items"].asArray();
    CHECK(!items.empty() && view.size() == items.size());
    for (std::size_t i = 0; i < items.size(); ++i) {
        const Json& it = items[i];
        const std::string kind = it["kind"].asString();
        const std::string cls = kind == "key_change" || kind == "chord_symbol" || kind == "muted_track" ? "cosmetic" : "audible";
        const std::string row = it["target"].asString() + " | " + kind + " | " + it["disposition"].asString() + " | " + cls + " | track " +
                                (it["track"].isNull() ? std::string("-") : it["trackName"].asString()) + " | tick " +
                                (it["tick"].isNull() ? std::string("-") : std::to_string(it["tick"].asInt())) + " | " + it["detail"].asString();
        if (view[i] != row) {
            std::fprintf(stderr, "row %zu: view '%s' json '%s'\n", i, view[i].c_str(), row.c_str());
            return 1;
        }
    }
    std::printf("rows: %zu rows equal export_report.json\n", view.size());
    return 0;
}

// ---------------- AC-6: the register check beside the success message ----------------
int registerMode(const std::string& work) {
    const Composition inside = smallSong();
    Composition outside = smallSong();
    outside.tracks[1].notes.push_back({0, 1920, 480, 100, 90});  // a bass note far above any bass
    giveIds(outside);
    Composition drumsOnly = accentSong();
    drumsOnly.tracks.erase(drumsOnly.tracks.begin());
    const auto a = exporter::registerCheck(inside), o = exporter::registerCheck(outside), d = exporter::registerCheck(drumsOnly);
    CHECK(a.passed && a.outside == 0 && a.line == "register check: pass - every pitched note is inside its instrument's range");
    CHECK(!o.passed && o.outside == 1 && o.line.rfind("register check: 1 note outside their instrument's range - first: track Bass note ", 0) == 0);
    CHECK(o.line.find("at bar 2") != std::string::npos);
    CHECK(d.passed);  // drums are never checked
    // The export still succeeds with notes outside (report only).
    CHECK(bundleOf(outside, work, "register_outside").ok());
    CHECK(saveProject((fs::path(work) / "register_inside.mgproj").string(), inside).ok());
    CHECK(saveProject((fs::path(work) / "register_outside.mgproj").string(), outside).ok());
    std::printf("expected_inside: %s\nexpected_outside: %s\n", a.line.c_str(), o.line.c_str());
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
    else if (which == "ramp") rc = ramp();
    else if (which == "marks") rc = marks(work);
    else if (which == "tempo") rc = tempo(work);
    else if (which == "reader") rc = reader(work);
    else if (which == "rows") rc = rows(work);
    else if (which == "register") rc = registerMode(work);
    else if (which == "accent") rc = accent(work);
    else std::fprintf(stderr, "usage: export_owner_check melody|plan WORK|preview|summary WORK|ramp|marks WORK|tempo WORK|reader WORK|rows WORK|register WORK|accent WORK\n");
    if (rc == 0) std::printf("export_owner_check: OK\n");
    return rc;
}
