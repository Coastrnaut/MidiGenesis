// Qt-free legacy import check (MG-333): links only mg_core and runs in every preset including core-only.
// Oracles are the legacy readers themselves: loadProject, readSmf + smfToComposition, mgl::parseAny + mgl::compile and
// RecoveryJournal::recoverLatest. For each format the imported version's score hash equals the content hash of the
// legacy-read score; sources are byte-identical afterwards; unknown project keys and dropped MIDI content are reported;
// a canonical project exported back with projectText is byte-identical; journals go to a recovery branch.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/legacy_import.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
namespace fs = std::filesystem;
using namespace mg::ws;

fs::path g_dir;

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
void writeAll(const fs::path& p, const std::string& s) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out << s;
}
std::string u8(const fs::path& p) { return mg::pathToUtf8(p); }
std::string scoreHashOf(const mg::Composition& c) { return contentHash(BlobKind::Score, mg::toJson(c).dump()); }

mg::Composition song(int base, bool lockFirst) {
    mg::Composition c;
    c.title = "Legacy song";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 6; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = base + i;
        n.velocity = 80 + i;
        n.locked = lockFirst && i == 0;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::size_t mainLength(WorkspaceService& s) {
    auto h = s.history("main", kMaxHistoryLimit);
    return h.ok() ? h->size() : 0;
}

int checkProject() {
    const fs::path p = g_dir / "song.mgproj";
    CHECK(mg::saveProject(u8(p), song(60, true)).ok());
    const std::string before = readAll(p);
    auto legacy = mg::loadProject(u8(p));
    CHECK(legacy.ok());

    auto r = readLegacy(u8(p), LegacyFormat::Project);
    CHECK(r.ok());
    CHECK(r->scoreHash == scoreHashOf(legacy.value()));
    CHECK(r->fileName == "song.mgproj");
    CHECK(r->sourceSha256 == mg::sha256Hex(before));
    CHECK(r->dropped.empty());
    CHECK(r->title == "Legacy song");

    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, r->title);
    CHECK(svc.ok());
    auto out = importLegacy(svc.value(), r.value(), std::nullopt, Actor::user());
    CHECK(out.ok());
    CHECK(!out->recovered);
    auto head = svc->snapshot("main");
    CHECK(head.ok());
    CHECK(head->revision.scoreHash == r->scoreHash);                       // roundtrip score hash
    CHECK(head->revision.author == "user");
    CHECK(head->revision.reason == "import mgproj song.mgproj");
    CHECK(head->revision.scope.find(r->sourceSha256) != std::string::npos);
    CHECK(head->revision.scope.find('\\') == std::string::npos && head->revision.scope.find(':') == std::string::npos);
    CHECK(head->envelope.score.tracks[0].notes[0].locked);                 // locks kept
    CHECK(mg::projectText(head->envelope.score) == before);                // canonical project exported back byte-identical
    CHECK(readAll(p) == before);                                           // source untouched
    CHECK(mainLength(svc.value()) == 2);
    // A second import into the same workspace is refused: it never adds to or replaces an existing song.
    CHECK(CODE(importLegacy(svc.value(), r.value(), std::nullopt, Actor::user()), "ws.import.not_empty"));
    CHECK(mainLength(svc.value()) == 2);
    return 0;
}

int checkProjectUnknownFieldsAndCorruption() {
    const fs::path p = g_dir / "extra.mgproj";
    // Unknown keys in a project body: written with a valid header hash so the legacy loader accepts the file.
    mg::Json body = mg::toJson(song(50, false));
    body["legacyExtra"] = "kept by an old build";
    body["tracks"].mutArray()[0]["colour"] = "#ff0000";
    const std::string text = body.dump(1);
    mg::Json header = mg::Json::object();
    header["format"] = "midigenesis.project";
    header["formatVersion"] = 1;
    header["contentSha256"] = mg::sha256Hex(text);
    writeAll(p, header.dump() + "\n" + text + "\n");
    const std::string before = readAll(p);
    auto legacy = mg::loadProject(u8(p));
    CHECK(legacy.ok());
    auto r = readLegacy(u8(p), LegacyFormat::Project);
    CHECK(r.ok());
    CHECK(r->scoreHash == scoreHashOf(legacy.value()));
    bool extra = false, colour = false;
    for (const auto& d : r->dropped) {
        extra = extra || d.where == "/legacyExtra";
        colour = colour || d.where == "/tracks/0/colour";
    }
    CHECK(extra && colour && r->dropped.size() == 2);
    CHECK(importScope(r.value()).find("dropped=2") != std::string::npos);
    CHECK(readAll(p) == before);

    // Corrupted body (header hash mismatch) and a duplicate note id are refused before any workspace is touched.
    const fs::path bad = g_dir / "bad.mgproj";
    writeAll(bad, header.dump() + "\n" + text + "x\n");
    CHECK(CODE(readLegacy(u8(bad), LegacyFormat::Project), "ws.import.read"));
    mg::Composition dup = song(40, false);
    dup.tracks[0].notes[1].id = dup.tracks[0].notes[0].id;
    const fs::path dupPath = g_dir / "dup.mgproj";
    writeAll(dupPath, mg::projectText(dup));
    auto d = readLegacy(u8(dupPath), LegacyFormat::Project);
    CHECK(!d.ok() && d.error().code.rfind("ws.", 0) == 0);
    CHECK(CODE(readLegacy(u8(g_dir / "missing.mgproj"), LegacyFormat::Project), "ws.import.read"));
    return 0;
}

int checkDroppedPaths() {
    auto a = mg::Json::parse(R"({"a":1,"b":{"c":2,"d":3},"arr":[{"x":1,"y":2},{"x":3}],"e/f":0})");
    auto b = mg::Json::parse(R"({"a":1,"b":{"c":2},"arr":[{"x":1},{"x":3}]})");
    CHECK(a.ok() && b.ok());
    const auto paths = droppedJsonPaths(a.value(), b.value());
    CHECK(paths.size() == 3);
    CHECK(paths[0] == "/arr/0/y" && paths[1] == "/b/d" && paths[2] == "/e~1f");
    return 0;
}

// MG-4911: the tempo of a file of song version 0 is read, so the import does not call it "not imported".
int checkVersionZeroTempo() {
    const auto fileOf = [](const char* name, const char* body) {
        const fs::path p = g_dir / name;
        const std::string b(body);
        const std::string whole = mg::projectText(song(60, false));
        auto header = mg::Json::parse(whole.substr(0, whole.find('\n')));
        header.value()["contentSha256"] = mg::sha256Hex(b);
        writeAll(p, header.value().dump() + "\n" + b + "\n");
        return u8(p);
    };
    auto r = readLegacy(fileOf("v0.mgproj", R"({"schema":"midigenesis.composition","schemaVersion":0,"title":"Old","ppq":960,"bpm":90,"nextId":1,"tracks":[]})"),
                        LegacyFormat::Project);
    CHECK(r.ok());
    CHECK(r->envelope.score.timeMap.ppq() == 960);
    for (const auto& d : r->dropped) CHECK(d.where != "/bpm" && d.where != "/ppq");
    // A tempo that is no number was not read: that is said, with the tempo used instead.
    auto t = readLegacy(fileOf("v0-text.mgproj", R"({"schema":"midigenesis.composition","schemaVersion":0,"title":"Old","ppq":960,"bpm":"90","nextId":1,"tracks":[]})"),
                        LegacyFormat::Project);
    CHECK(t.ok());
    bool named = false;
    for (const auto& d : t->dropped) named = named || (d.where == "/bpm" && d.what.find("120 BPM") != std::string::npos);
    CHECK(named);
    return 0;
}

int checkMidi() {
    // A MIDI file from the legacy writer imports with the legacy importer's score.
    const fs::path p = g_dir / "song.mid";
    const auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(song(55, false)));
    writeAll(p, std::string(bytes.begin(), bytes.end()));
    const std::string before = readAll(p);
    auto smf = mg::midi::readSmf(bytes);
    CHECK(smf.ok());
    mg::midi::ImportReport rep;
    auto legacy = mg::midi::smfToComposition(smf.value(), rep);
    CHECK(legacy.ok());
    auto r = readLegacy(u8(p), LegacyFormat::Midi);
    CHECK(r.ok());
    CHECK(r->scoreHash == scoreHashOf(legacy.value()));
    CHECK(r->title == (legacy->title.empty() ? std::string("song") : legacy->title));  // score title, else the file name
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, r->title);
    CHECK(svc.ok());
    CHECK(importLegacy(svc.value(), r.value(), std::nullopt, Actor::user()).ok());
    CHECK(svc->snapshot("main")->revision.scoreHash == r->scoreHash);
    CHECK(readAll(p) == before);

    // Hand-built file: one SysEx message, one note, one unmatched note-off.
    const unsigned char raw[] = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0x01, 0xE0,
                                 'M', 'T', 'r', 'k', 0, 0, 0, 0x17,
                                 0x00, 0xF0, 0x03, 0x01, 0x02, 0xF7,
                                 0x00, 0x90, 0x3C, 0x64,
                                 0x83, 0x60, 0x80, 0x3C, 0x40,
                                 0x00, 0x80, 0x3E, 0x40,
                                 0x00, 0xFF, 0x2F, 0x00};
    const fs::path q = g_dir / "dropped.mid";
    writeAll(q, std::string(reinterpret_cast<const char*>(raw), sizeof raw));
    auto d = readLegacy(u8(q), LegacyFormat::Midi);
    CHECK(d.ok());
    bool sysex = false, unmatched = false;
    for (const auto& x : d->dropped) {
        sysex = sysex || x.where == "midi.sysex";
        unmatched = unmatched || x.where == "midi.unmatched_note_off";
    }
    CHECK(sysex && unmatched);
    return 0;
}

int checkMgl() {
    const auto& ex = mg::mgl::modelExamples();
    CHECK(!ex.empty());
    const fs::path p = g_dir / "plan.mgl";
    writeAll(p, ex.front().text);
    for (std::uint64_t seed : {std::uint64_t(1), std::uint64_t(7)}) {
        auto doc = mg::mgl::parseAny(ex.front().text);
        CHECK(doc.ok());
        mg::mgl::CompileOptions o;
        o.seed = seed;
        auto compiled = mg::mgl::compile(*doc.document, o);
        CHECK(compiled.ok());
        auto r = readLegacy(u8(p), LegacyFormat::Mgl, seed);
        CHECK(r.ok());
        CHECK(r->scoreHash == scoreHashOf(*compiled.composition));
        CHECK(r->envelope.planState == PlanState::Attached);
        MemoryWorkspaceStore store;
        auto svc = WorkspaceService::create(store, r->title);
        CHECK(svc.ok());
        CHECK(importLegacy(svc.value(), r.value(), std::nullopt, Actor::user()).ok());
        auto head = svc->snapshot("main");
        CHECK(head.ok() && head->revision.planState == PlanState::Attached && head->revision.scoreHash == r->scoreHash);
    }
    // MG-1518 FR-007: a plan file whose chords follow VOICING says so exactly once at the import; without the word nothing is said.
    for (const bool voicing : {true, false}) {
        const fs::path voiced = g_dir / "voiced.mgl";
        writeAll(voiced, std::string("MGL 1\nKEY C_MAJOR\nSECTION A 4 BARS\nHARMONY { C | Am | F | G") + (voicing ? "; VOICING DROP2 }" : " }") +
                             "\nTRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C2..C7 }\n");
        auto r = readLegacy(u8(voiced), LegacyFormat::Mgl, 1);
        CHECK(r.ok());
        const auto said = std::count_if(r->warnings.begin(), r->warnings.end(),
                                        [](const std::string& w) { return w.rfind(mg::mgl::kVoicingHeardCode, 0) == 0; });
        CHECK(said == (voicing ? 1 : 0));
    }
    // MG-5023: a plan text with an access key, in a remark or in the title, makes no version.
    const std::string key = "sk-ant-fake0123456789";
    std::string titled = ex.front().text;
    const auto quote = titled.find("COMPOSITION \"");
    CHECK(quote != std::string::npos);
    titled.insert(quote + 13, key + " ");
    for (const std::string& text : {ex.front().text + "\n// " + key + "\n", titled}) {
        const fs::path keyed = g_dir / "keyed.mgl";
        writeAll(keyed, text);
        auto r = readLegacy(u8(keyed), LegacyFormat::Mgl);
        CHECK(r.ok());
        MemoryWorkspaceStore store;
        auto svc = WorkspaceService::create(store, "song");
        CHECK(svc.ok());
        const auto refused = importLegacy(svc.value(), r.value(), std::nullopt, Actor::user());
        CHECK(CODE(refused, "ws.plan.key_text") && refused.error().message.find(key) == std::string::npos && mainLength(svc.value()) == 1);
    }
    const fs::path bad = g_dir / "bad.mgl";
    writeAll(bad, "this is not a plan {{{");
    CHECK(CODE(readLegacy(u8(bad), LegacyFormat::Mgl), "ws.import.plan"));
    return 0;
}

int checkJournal() {
    const fs::path proj = g_dir / "j.mgproj";
    CHECK(mg::saveProject(u8(proj), song(60, true)).ok());
    const fs::path j = g_dir / "recovery.mgj";
    std::error_code ec;
    fs::remove(j, ec);
    mg::RecoveryJournal journal(u8(j));
    CHECK(journal.append(song(61, false)).ok());
    const mg::Composition last = song(62, false);
    CHECK(journal.append(last).ok());
    {
        std::ofstream torn(j, std::ios::binary | std::ios::app);
        torn << "MGJ1 999 deadbeef\n{\"tracks\":[";  // torn tail
    }
    const std::string before = readAll(j);
    auto recovered = journal.recoverLatest();
    CHECK(recovered.ok() && scoreHashOf(recovered.value()) == scoreHashOf(last));

    auto pr = readLegacy(u8(proj), LegacyFormat::Project);
    auto jr = readLegacy(u8(j), LegacyFormat::Journal);
    CHECK(pr.ok() && jr.ok());
    CHECK(jr->scoreHash == scoreHashOf(last));
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Recovered");
    CHECK(svc.ok());
    auto initial = svc->snapshot("main");
    CHECK(initial.ok());
    auto out = importLegacy(svc.value(), pr.value(), jr.value(), Actor::user());
    CHECK(out.ok() && out->recovered);
    CHECK(svc->snapshot("main")->revision.scoreHash == pr->scoreHash);                 // main = project
    auto rec = svc->snapshot(kRecoveredBranchName);
    CHECK(rec.ok() && rec->revision.scoreHash == jr->scoreHash);                      // branch = journal
    CHECK(rec->branch.kind == BranchKind::Draft);
    CHECK(rec->branch.forkedFrom && *rec->branch.forkedFrom == initial->revision.id);  // forked from the initial version
    CHECK(mainLength(svc.value()) == 2);                                              // nothing merged into main
    CHECK(readAll(j) == before);

    // Journal alone becomes main.
    MemoryWorkspaceStore store2;
    auto svc2 = WorkspaceService::create(store2, "Journal only");
    CHECK(svc2.ok());
    auto only = importLegacy(svc2.value(), std::nullopt, jr.value(), Actor::user());
    CHECK(only.ok() && !only->recovered);
    CHECK(svc2->snapshot("main")->revision.scoreHash == jr->scoreHash);

    // A journal without a complete snapshot is refused; nothing to import at all is refused.
    const fs::path empty = g_dir / "empty.mgj";
    writeAll(empty, "MGJ1 5 abc\n{\"t");
    CHECK(CODE(readLegacy(u8(empty), LegacyFormat::Journal), "ws.import.journal"));
    MemoryWorkspaceStore store3;
    auto svc3 = WorkspaceService::create(store3, "none");
    CHECK(CODE(importLegacy(svc3.value(), std::nullopt, std::nullopt, Actor::user()), "ws.import.none"));
    return 0;
}

// MG-3545: a song text becomes a workspace song; a line that cannot be read is in the report with its number.
int checkSongText() {
    const fs::path file = g_dir / "source.txt";
    writeAll(file, "SONG \"Made up\"\nTEMPO 100\nMETRE 4/4\nPAT beat KIT\nkick X...X...\ngong X...\nSECTION \"Verse\" bars=2\n1-2 beat\nEND OF SONG\n");
    auto source = readLegacy(u8(file), LegacyFormat::SongText);
    CHECK(source.ok() && source->format == LegacyFormat::SongText);
    const auto line = std::find_if(source->dropped.begin(), source->dropped.end(), [](const auto& d) { return d.where == "line 6"; });
    CHECK(line != source->dropped.end());
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "from text");
    CHECK(svc.ok());
    auto done = importLegacy(svc.value(), source.value(), std::nullopt, Actor::user());
    CHECK(done.ok());
    const auto song = svc->snapshot("main")->envelope.score;
    CHECK(song.tracks.size() == 26 && song.sections.size() == 1 && song.sections[0].label == "Verse");
    const fs::path diary = g_dir / "diary.txt";
    writeAll(diary, "Today it rained.\n");
    CHECK(CODE(readLegacy(u8(diary), LegacyFormat::SongText), "ws.import.read"));
    return 0;
}

int checkFormats() {
    CHECK(legacyFormatForPath("a/b/Song.MGPROJ") == LegacyFormat::Project);
    CHECK(legacyFormatForPath("x.mid") == LegacyFormat::Midi && legacyFormatForPath("x.midi") == LegacyFormat::Midi);
    CHECK(legacyFormatForPath("p.mgl") == LegacyFormat::Mgl && legacyFormatForPath("p.json") == LegacyFormat::Mgl);
    CHECK(legacyFormatForPath("songs/Source.TXT") == LegacyFormat::SongText);  // MG-3545
    CHECK(!legacyFormatForPath("recovery.mgj") && !legacyFormatForPath("noext"));
    for (auto f : {LegacyFormat::Project, LegacyFormat::Midi, LegacyFormat::Mgl, LegacyFormat::Journal, LegacyFormat::SongText})
        CHECK(legacyFormatFromName(legacyFormatName(f)) == f);
    static_assert(kMaxReportedDrops == 200, "report bound is part of the contract");
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_legacy_import_core_check) {
    g_dir = fs::temp_directory_path() / ("mg_legacy_import_" + std::to_string(std::random_device{}()));
    const mgtest::TempGuard tempGuard(g_dir);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    fs::create_directories(g_dir);
    int rc = 0;
    for (auto f : {checkFormats, checkDroppedPaths, checkVersionZeroTempo, checkProject, checkProjectUnknownFieldsAndCorruption, checkMidi, checkMgl, checkJournal, checkSongText})
        if (f() != 0) rc = 1;
    std::error_code ec;
    fs::remove_all(g_dir, ec);
    if (rc == 0) std::printf("workspace_legacy_import_check: OK\n");
    return rc;
}
