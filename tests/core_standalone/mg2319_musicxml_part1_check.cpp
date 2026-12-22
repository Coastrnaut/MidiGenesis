// MG-2319 (extends MG-102, CTest backlog.r8_046.ac01..ac05): the MusicXML export, part 1 of 2. Qt-free, links mg_core.
//   ac1  export_report.json names the interchange check level (none, structure, read_back) with the checks run
//   ac2  off-grid performed onsets are written as note attack offsets beside the 1/32 notation and read back exactly
//   ac3  the legato marking is written as expression text at the start of each legato run, no longer dropped
//   ac4  `ws reimport` of an edited score stores the next song version (and refuses unchanged, locked, unreadable)
//   ac5  proof: percussion parts, a later tempo and key, a doubled pitch and per-member chord lengths are in the score
// Usage: mg_core_tests mg2319_musicxml_part1_check ac1|ac2|ac3|ac4|ac5, or write-scores DIR (the planted scores)
#include "mg_temp_dir.h"
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/export/package.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/midi_reimport.h"

namespace {
namespace fs = std::filesystem;
using namespace mg;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
bool writeAll(const fs::path& p, const std::string& text) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out << text;
    return static_cast<bool>(out);
}
std::size_t count(const std::string& hay, const std::string& needle) {
    std::size_t n = 0;
    for (std::size_t p = hay.find(needle); p != std::string::npos; p = hay.find(needle, p + needle.size())) ++n;
    return n;
}

Note note(Composition& c, Tick start, Tick dur, int pitch, Articulation art = Articulation::Normal) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = 90;
    n.articulation = art;
    return n;
}
Track track(Composition& c, const std::string& name, TrackRole role, int channel) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    return t;
}
Composition base(const std::string& title, int bars) {
    Composition c;
    c.title = title;
    c.timeMap.setTempo(0, 100);
    c.key = {0, "major"};
    c.sections = {{"a", "verse", 0, bars, 0.5, 0.5, false}};
    return c;
}

// ---- ac1 ----
int ac1() {
    Composition c = base("interchange", 2);
    Track t = track(c, "Keys", TrackRole::Piano, 0);
    for (int i = 0; i < 8; ++i) t.notes.push_back(note(c, i * 480, 420, 60 + i));
    c.tracks.push_back(t);
    const mgtest::ScopedTempDir temp("mg2319-ac1-");
    check(temp.ok(), "temp dir");
    exporter::BundleOptions bo;
    bo.renderAudio = false;
    bo.includeVariations = false;
    auto b = exporter::exportBundle(c, nullptr, pathToUtf8(temp.path()), "song", bo);
    check(b.ok(), "export succeeds");
    if (!b.ok()) return 1;
    auto rep = Json::parse(readAll(pathFromUtf8(b->directory) / "export_report.json"));
    check(rep.ok(), "export_report.json parses");
    if (!rep.ok()) return 1;
    const Json& ic = rep.value()["interchange"];
    check(ic.isObject(), "report has an interchange block");
    check(ic["level"].asString() == "read_back", "level read_back with a score and its song (got '" + ic["level"].asString() + "')");
    check(ic["schema"].asString() == "not checked by the product", "the schema is stated as not checked by the product");
    check(ic["structure"]["run"].asBool() && ic["structure"]["issues"].asInt() == 0, "structure check run, no issue");
    check(ic["read_back"]["run"].asBool() && ic["read_back"]["ok"].asBool(), "read-back run and ok");
    check(ic["read_back"]["notes"].asInt() == 8 && ic["read_back"]["kept"].asInt() == 8, "read-back counts 8 notes, 8 kept");
    check(ic["read_back"]["losses"].isNumber() && ic["read_back"]["error"].asString().empty(), "losses counted, no error");

    // No score: level none, nothing claimed.
    const auto none = exporter::makeExportDropReport(nullptr, {}).toJson()["interchange"];
    check(none["level"].asString() == "none" && !none["structure"]["run"].asBool() && !none["read_back"]["run"].asBool(), "no score: level none");

    // A score with a structure issue: the level stops before structure; the issue is counted.
    auto mx = exporter::toMusicXml(c);
    check(mx.ok(), "score written");
    if (!mx.ok()) return 1;
    exporter::MusicXmlReport bad = mx.value();
    const auto at = bad.xml.find("<duration>");
    bad.xml.replace(at, bad.xml.find("</duration>", at) + 11 - at, "");
    const auto broken = exporter::makeExportDropReport(&bad, {}, &c).interchange;
    check(broken.structureIssues > 0 && broken.level == "none", "a structure issue keeps the level at none (got '" + broken.level + "')");
    // A score without its song: structure only, read-back not run.
    const auto alone = exporter::makeExportDropReport(&mx.value(), {}).interchange;
    check(alone.level == "structure" && !alone.readBackRun, "a score without its song stops at structure");
    return 0;
}

// ---- ac2 ----
Composition performedSong() {
    Composition c = base("performed", 3);
    Track t = track(c, "Keys", TrackRole::Piano, 0);
    // tick -> written place: 5 -> 0 (+5), 487 -> 480 (+7), 955 -> 960 (-5), 1440 on the grid, 1927 -> 1920 (+7, tied over bar 2)
    t.notes = {note(c, 5, 420, 60), note(c, 487, 420, 62), note(c, 955, 420, 64), note(c, 1440, 420, 65), note(c, 1927, 1980, 67)};
    c.tracks.push_back(t);
    return c;
}
int ac2() {
    const Composition c = performedSong();
    const Track& t = c.tracks[0];
    auto mx = exporter::toMusicXml(c);
    check(mx.ok(), "score written");
    if (!mx.ok()) return 1;
    const std::string& xml = mx->xml;
    check(count(xml, "attack=\"") == 4, "four notes carry an attack offset (tie continuation and on-grid none), got " + std::to_string(count(xml, "attack=\"")));
    for (const char* a : {"<note attack=\"5\">", "<note attack=\"7\">", "<note attack=\"-5\">"}) check(xml.find(a) != std::string::npos, std::string("score holds ") + a);
    bool micro = false;
    for (const auto& d : mx->drops)
        if (d.kind == "microtiming") micro = d.disposition == "changed" && d.detail.find("performed onsets kept as note attack offsets") != std::string::npos;
    check(micro, "the microtiming item stays and says the performed onsets are kept");
    auto back = exporter::readMusicXml(xml);
    check(back.ok() && back->song.tracks.size() == 1, "score reads back");
    if (!back.ok() || back->song.tracks.empty()) return 1;
    const Tick scale = back->song.timeMap.ppq() / c.timeMap.ppq();
    const auto& got = back->song.tracks[0].notes;
    check(got.size() == 5, "five notes read back (the tied note joined)");
    for (std::size_t i = 0; i < got.size() && i < 5; ++i)
        check(got[i].start == t.notes[i].start * scale, "note " + std::to_string(i) + " starts at its performed tick " + std::to_string(t.notes[i].start) + " (got " + std::to_string(got[i].start / scale) + ")");
    auto losses = exporter::musicXmlLosses(c, xml);
    check(losses.ok(), "loss report");
    if (losses.ok())
        for (const auto& l : losses->losses) check(l.kind != "note_start", "no note_start loss: " + l.detail);
    // On the grid: no offset at all.
    Composition grid = base("grid", 1);
    Track g = track(grid, "Keys", TrackRole::Piano, 0);
    for (int i = 0; i < 4; ++i) g.notes.push_back(note(grid, i * 480, 420, 60 + i));
    grid.tracks.push_back(g);
    auto gx = exporter::toMusicXml(grid);
    check(gx.ok() && gx->xml.find("attack=") == std::string::npos, "an on-grid song's score holds no attack");
    return 0;
}

// ---- ac3 ----
Composition legatoSong() {
    Composition c = base("legato", 2);
    Track t = track(c, "Lead", TrackRole::Lead, 0);
    const auto L = Articulation::Legato;
    t.notes = {note(c, 0, 420, 60, L), note(c, 480, 420, 62, L), note(c, 960, 420, 64, L), note(c, 1440, 420, 65),
               note(c, 1920, 420, 67, L), note(c, 2400, 420, 69, L)};
    c.tracks.push_back(t);
    return c;
}
int ac3() {
    const Composition c = legatoSong();
    auto mx = exporter::toMusicXml(c);
    check(mx.ok(), "score written");
    if (!mx.ok()) return 1;
    const std::string& xml = mx->xml;
    const std::string words = "<words>legato</words>";
    check(count(xml, words) == 2, "legato written once per run (2 runs), got " + std::to_string(count(xml, words)));
    // Each text stands right before the first note of its run: C4 in measure 1, G4 in measure 2.
    const auto first = xml.find(words), second = xml.find(words, first + 1);
    if (first != std::string::npos && second != std::string::npos) {
        const auto n1 = xml.find("</note>", first), n2 = xml.find("</note>", second);
        check(xml.substr(first, n1 - first).find("<step>C</step><octave>4</octave>") != std::string::npos, "first text at the C4 that starts run 1");
        check(xml.substr(second, n2 - second).find("<step>G</step><octave>4</octave>") != std::string::npos, "second text at the G4 that starts run 2");
        check(xml.rfind("<measure number=\"2\"", second) > xml.rfind("<measure number=\"1\"", second), "the second text is in measure 2");
    }
    for (const auto& d : mx->drops) check(d.kind != "legato", "legato no longer dropped: " + d.detail);
    for (const auto& u : mx->unsupported) check(u.find("legato") == std::string::npos, "legato not listed unsupported: " + u);
    Composition plain = c;
    for (auto& n : plain.tracks[0].notes) n.articulation = Articulation::Normal;
    auto px = exporter::toMusicXml(plain);
    check(px.ok() && px->xml.find("<words>") == std::string::npos, "a song without legato has no such text");
    return 0;
}

// ---- ac4 ----
bool storeEdit(ws::WorkspaceService& svc, const std::function<void(ws::RevisionEnvelope&)>& change) {
    auto head = svc.snapshot("main");
    if (!head.ok()) return false;
    ws::ChangeRequest q;
    q.branch = "main";
    q.baseToken = head->token.str();
    q.proposed = head->envelope;
    change(q.proposed);
    q.proposed.locks = orch::lockSummaryOf(q.proposed.score);
    q.kind = orch::lockSummaryToJson(q.proposed.locks).dump() == orch::lockSummaryToJson(head->envelope.locks).dump() ? ws::ChangeKind::ManualEdit : ws::ChangeKind::LockChange;
    q.reason = "test edit";
    const auto r = svc.commit(q, ws::Actor::user());
    if (!r.ok()) std::printf("edit: %s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    return r.ok();
}
std::size_t versions(ws::WorkspaceService& svc) {
    const auto h = svc.history("main", ws::kMaxHistoryLimit);
    return h.ok() ? h->size() : 0;
}

int ac4() {
    using namespace mg::ws;
    const mgtest::ScopedTempDir temp("mg2319-ac4-");
    check(temp.ok(), "temp dir");
    Composition song = base("Score round trip", 2);
    Track t = track(song, "Keys", TrackRole::Piano, 0);
    for (int i = 0; i < 8; ++i) t.notes.push_back(note(song, i * 480, 420, 60 + i));
    song.tracks.push_back(t);
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Score round trip");
    check(svc.ok(), "workspace");
    if (!svc.ok()) return 1;
    check(storeEdit(svc.value(), [&](RevisionEnvelope& e) { e.score = song; }), "song stored");
    const auto before = svc->snapshot("main");
    check(before.ok(), "snapshot");
    if (!before.ok()) return 1;
    const std::string beforeText = projectText(before->envelope.score);
    const std::size_t n0 = versions(svc.value());

    // The song's own score: nothing new.
    const fs::path same = temp.path() / "same.musicxml";
    check(writeAll(same, exporter::toMusicXml(before->envelope.score)->xml), "write own score");
    auto unchanged = reimportMidi(svc.value(), pathToUtf8(same), "main", Actor::user());
    check(!unchanged.ok() && unchanged.error().code == "ws.reimport.unchanged", "own score refused as unchanged");
    check(versions(svc.value()) == n0, "nothing stored for the unchanged score");

    // Edited in a notation program: one note moved up a tone.
    Composition edited = before->envelope.score;
    edited.tracks[0].notes[3].pitch += 2;
    const std::string xml = exporter::toMusicXml(edited)->xml;
    const fs::path file = temp.path() / "edited.musicxml";
    check(writeAll(file, xml), "write edited score");
    auto r = reimportMidi(svc.value(), pathToUtf8(file), "main", Actor::user());
    if (!r.ok()) std::printf("reimport: %s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    check(r.ok(), "edited score reimported");
    if (!r.ok()) return 1;
    check(r->kind == "musicxml", "kind musicxml");
    check(r->source.fileName == "edited.musicxml" && r->source.sourceSha256 == sha256Hex(xml), "file name and hash recorded");
    check(r->previous == before->revision.id, "previous version named");
    const auto after = svc->snapshot("main");
    check(after.ok() && after->revision.sequence == before->revision.sequence + 1, "exactly one new version");
    check(after->revision.author == "import" && after->revision.reason == "import musicxml edited.musicxml", "author import, reason names the score (got '" + after->revision.reason + "')");
    check(after->revision.scope.find("sha256=" + sha256Hex(xml)) != std::string::npos, "scope holds the hash");
    check(after->envelope.score.title == "Score round trip", "the song keeps its title");
    bool moved = false;
    for (const auto& n : after->envelope.score.tracks.at(0).notes) moved = moved || (n.start == 3 * 480 && n.pitch == 65);
    check(moved, "the edited note is in the new version");
    check(projectText(svc->snapshotAt(before->revision.id.str())->envelope.score) == beforeText, "the version before is unchanged");

    // Unreadable scores: nothing stored.
    const fs::path broken = temp.path() / "broken.musicxml";
    check(writeAll(broken, "<score-partwise><part"), "write broken score");
    const std::size_t n1 = versions(svc.value());
    auto bad = reimportMidi(svc.value(), pathToUtf8(broken), "main", Actor::user());
    check(!bad.ok() && bad.error().code == "ws.import.read", "a broken score is refused with ws.import.read");
    const fs::path packed = temp.path() / "packed.mxl";
    check(writeAll(packed, std::string("PK\x03\x04", 4) + "not really a zip"), "write mxl");
    auto mxl = reimportMidi(svc.value(), pathToUtf8(packed), "main", Actor::user());
    check(!mxl.ok() && mxl.error().code == "ws.import.read", "a compressed score is refused with ws.import.read");
    check(versions(svc.value()) == n1, "nothing stored for refused scores");

    // A locked song refuses.
    check(storeEdit(svc.value(), [](RevisionEnvelope& e) { e.score.tracks[0].locked = true; }), "lock stored");
    Composition again = edited;
    again.tracks[0].notes[0].pitch += 1;
    const fs::path file2 = temp.path() / "again.musicxml";
    check(writeAll(file2, exporter::toMusicXml(again)->xml), "write second edit");
    auto locked = reimportMidi(svc.value(), pathToUtf8(file2), "main", Actor::user());
    check(!locked.ok() && locked.error().code == "ws.reimport.locked", "a locked song refuses the score");
    return 0;
}

// ---- ac5 ----
Composition proofSong() {
    Composition c = base("proof", 4);
    c.timeMap.setTempo(1920 + 240, 140);  // inside bar 2
    c.keyChanges.push_back({2, {7, "major"}});  // G major from bar 3
    Track d = track(c, "Drums", TrackRole::Drums, kPercussionChannel);
    for (int i = 0; i < 8; ++i) d.notes.push_back(note(c, i * 480, 240, i % 2 ? 38 : 36));
    c.tracks.push_back(d);
    Track p = track(c, "Keys", TrackRole::Piano, 0);
    p.notes = {note(c, 0, 480, 60), note(c, 0, 480, 60),          // a doubled pitch
               note(c, 1920, 960, 64), note(c, 1920, 480, 67),    // a chord of two lengths
               note(c, 3840, 480, 67), note(c, 5760, 480, 71)};
    c.tracks.push_back(p);
    return c;
}
int ac5() {
    const Composition c = proofSong();
    auto mx = exporter::toMusicXml(c);
    check(mx.ok(), "score written");
    if (!mx.ok()) return 1;
    const std::string& xml = mx->xml;
    check(xml.find("<sign>percussion</sign>") != std::string::npos && xml.find("<unpitched>") != std::string::npos, "drums are a percussion part with unpitched notes");
    check(xml.find("<midi-unpitched>37</midi-unpitched>") != std::string::npos, "drum instruments carry their keys");
    check(xml.find("<sound tempo=\"140\"/>") != std::string::npos, "the later tempo is written (its place is checked by the read-back below)");
    const auto m3 = xml.find("<measure number=\"3\"", xml.find("<part id=\"P2\""));
    check(m3 != std::string::npos && xml.find("<key><fifths>1</fifths>", m3) != std::string::npos, "the later key (G major) is written at bar 3 of the pitched part");
    check(xml.find("<voice>2</voice>") != std::string::npos, "the doubled pitch and the shorter chord member use a second voice");
    auto losses = exporter::musicXmlLosses(c, xml);
    check(losses.ok(), "loss report");
    if (losses.ok()) {
        check(losses->kept == losses->notes && losses->notes == 14, "every note read back with its pitch, start and own length (" + std::to_string(losses->kept) + " of " + std::to_string(losses->notes) + ")");
        for (const auto& l : losses->losses) check(l.kind != "tempo" && l.kind.rfind("note_", 0) != 0, "no note or tempo loss: " + l.kind + " " + l.detail);
    }
    return 0;
}
// The planted scores, for the schema check of export.musicxml_xsd.
int writeScores(const std::string& dir) {
    for (const auto& [name, song] : {std::pair<const char*, Composition>{"mg2319_performed", performedSong()}, {"mg2319_legato", legatoSong()},
                                     {"mg2319_proof", proofSong()}}) {
        auto mx = exporter::toMusicXml(song);
        if (!mx.ok() || !writeAll(pathFromUtf8(dir) / (std::string(name) + ".musicxml"), mx->xml)) return 1;
    }
    std::printf("mg2319_musicxml_part1_check write-scores: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg2319_musicxml_part1_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "write-scores" && argc == 3) return writeScores(argv[2]);
    int rc = 2;
    if (which == "ac1") rc = ac1();
    else if (which == "ac2") rc = ac2();
    else if (which == "ac3") rc = ac3();
    else if (which == "ac4") rc = ac4();
    else if (which == "ac5") rc = ac5();
    else std::printf("usage: mg2319_musicxml_part1_check ac1|ac2|ac3|ac4|ac5\n");
    if (rc == 2) return 2;
    if (rc != 0 || failures) {
        std::printf("mg2319_musicxml_part1_check %s: %d FAIL\n", which.c_str(), failures);
        return 1;
    }
    std::printf("mg2319_musicxml_part1_check %s: OK\n", which.c_str());
    return 0;
}
