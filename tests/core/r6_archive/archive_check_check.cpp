// MG-2645: midigenesis_ws check-archive and what it stands on. Modes, each with a work folder: takes (AC-2), members (AC-3),
// losses (AC-4), versions (AC-5), big_song (MG-4922), sound_rules (MG-5322), left_out and limits (MG-4921). `make FILE`: writes the song of the kept archive takes-01.mgarchive (used once, see
// tests/fixtures/r6/archive/README.md). `edit IN OUT MEMBER TEXT`: used by check_archive_cli.cmake.
#include <QCoreApplication>

#include "mg_test_main.h"
#include "r6_archive_checks.h"

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/workspace/archive_check.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace {
using namespace mg::ws;
using mg::Json;
namespace fs = std::filesystem;
using Members = std::map<std::string, std::string>;

// One of everything the loss list counts. 14 notes: 13 of scoreA and one with a release speed.
mg::Composition everyKind() {
    mg::Composition c = r6a::scoreA();
    c.title = "Every kind";
    c.timeMap.setTempo(0, 100);
    c.timeMap.setTempo(960, 90);
    c.timeMap.setMeter(1, 3, 4);
    c.key = {2, "dorian"};
    c.keyChanges.push_back({1, {7, "major"}});
    c.sections.push_back({"Verse", "verse", 0, 2, 0.5, 0.5, true});
    mg::ChordEvent chord;
    chord.duration = 960;
    chord.symbol = "Dm7";
    chord.root = 2;
    chord.pitchClasses = {2, 5, 9, 0};
    c.chords.push_back(chord);
    c.motifs.push_back({"hook", {0, 2, 4}, {240, 240, 480}, "test"});
    mg::Note n;
    n.id = c.allocateId();
    n.start = 1920;
    n.duration = 240;
    n.pitch = 40;
    n.releaseVelocity = 30;
    n.articulation = mg::Articulation::Staccato;
    n.locked = true;
    c.tracks[1].notes.push_back(n);
    c.tracks[1].muted = true;
    c.tracks[0].controls.push_back({0, mg::ControlType::ControlChange, 7, 100});
    c.tracks[0].controls.push_back({480, mg::ControlType::ProgramChange, 74, 0});
    c.tracks[0].controls.push_back({600, mg::ControlType::PitchBend, 0, 200});
    return c;
}

bool commitPlan(WorkspaceService& svc) {
    const auto parsed = mg::mgl::parseText(R"(MGL 1
COMPOSITION "Takes"
KEY C_MAJOR
TEMPO 96
METER 4/4
SECTION VERSE 4 BARS { TYPE VERSE; ENERGY 0.5 }
HARMONY main { C | G | Am | F }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5 }
)");
    if (!parsed.ok()) return false;
    mg::mgl::Project p;
    p.plan = *parsed.document;
    mg::mgl::CompileOptions options;
    options.seed = 7;
    const auto compiled = mg::mgl::compile(p.plan, options);
    if (!compiled.ok()) return false;
    p.score = *compiled.composition;
    const ChangeRequest r{"main", svc.snapshot("main").value().token.str(), envelopeFromProject(p).value(), ChangeKind::MglCompile, "compiled", "song", {}};
    return svc.commit(r, Actor::user()).ok();
}

// MG-5322: a version made with sound rules 3 from a section with an ENERGY and a TENSION. `louder`: one note is stored one step
// louder (or softer, at the top) than the plan makes it. Returns the version, or "" when something failed.
std::string commitTense(WorkspaceService& svc, int tempo, bool louder) {
    const auto parsed = mg::mgl::parseText("MGL 1\nCOMPOSITION \"Tense\"\nKEY C_MAJOR\nTEMPO " + std::to_string(tempo) + R"(
METER 4/4
SECTION VERSE 4 BARS { TYPE VERSE; ENERGY 0.6; TENSION 0.9 }
HARMONY main { C | G | Am | F }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5 }
)");
    if (!parsed.ok()) return {};
    mg::mgl::Project p;
    p.plan = *parsed.document;
    mg::mgl::CompileOptions options;
    options.seed = 7;
    options.soundRules = 3;
    const auto compiled = mg::mgl::compile(p.plan, options);
    if (!compiled.ok()) return {};
    p.score = *compiled.composition;
    const auto mark = p.score.metadata.find(mg::mgl::kSoundRulesMetadata);
    if (mark == p.score.metadata.end() || mark->second != "3") return {};  // otherwise rules 3 changed nothing here
    if (louder) {
        int& velocity = p.score.tracks.at(1).notes.at(2).velocity;
        velocity += velocity < 127 ? 1 : -1;
    }
    const ChangeRequest r{"main", svc.snapshot("main").value().token.str(), envelopeFromProject(p).value(), ChangeKind::MglCompile, "compiled", "song", {}};
    const auto done = svc.commit(r, Actor::user());
    return done.ok() ? done->revision.str() : std::string();
}

// Three takes: "main" (a compiled plan, then scoreA), "ideas" (scoreB) and "every kind". Five versions with the empty first one.
int threeTakes(const fs::path& folder, const fs::path& target) {
    std::error_code ec;
    fs::remove_all(folder, ec);
    fs::create_directories(folder, ec);
    auto store = SqliteWorkspaceStore::open(mg::pathToUtf8(folder / "song.db"));
    R6A_CHECK(store.ok());
    auto svc = WorkspaceService::create(*store.value(), "Takes");
    R6A_CHECK(svc.ok() && commitPlan(svc.value()));
    R6A_CHECK(r6a::commitScore(svc.value(), "main", r6a::scoreA()));
    for (const char* name : {"ideas", "every kind"}) {
        R6A_CHECK(svc->createBranch(name, BranchKind::Alternative, "main", Actor::user()).ok());
        const bool ideas = name[0] == 'i';  // "every kind" locks a section and a note
        R6A_CHECK(r6a::commitScore(svc.value(), name, ideas ? r6a::scoreB() : everyKind(), ideas ? ChangeKind::ManualEdit : ChangeKind::LockChange));
    }
    ArchiveRequest request;
    request.target = mg::pathToUtf8(target);
    request.replace = true;
    const auto done = exportArchive(*store.value(), request, sqliteStoreOpener());
    if (!done.ok()) std::fprintf(stderr, "export: %s\n", done.error().message.c_str());
    R6A_CHECK(done.ok() && done->renderedHeads == 3);
    return 0;
}

bool unpack(const fs::path& archive, ArchiveManifest& m, Members& members) {
    const auto dir = readContainerDirectory(mg::pathToUtf8(archive));
    if (!dir.ok()) return false;
    for (const auto& e : dir.value()) {
        auto bytes = readContainerEntry(mg::pathToUtf8(archive), e, 1u << 28);
        if (!bytes.ok()) return false;
        members[e.name] = bytes.value();
    }
    auto manifest = archiveManifestFromJson(members[kArchiveManifestEntry]);
    if (!manifest.ok()) return false;
    m = std::move(manifest).take();
    return true;
}

// Writes the members again. `list`: also bring the sizes and checksums of the list of contents up to date.
bool pack(const fs::path& target, ArchiveManifest m, Members members, bool list) {
    std::error_code ec;
    fs::remove(target, ec);
    for (auto& e : m.entries)
        if (list) e = {e.name, mg::sha256Hex(members[e.name]), members[e.name].size()};
    std::vector<ContainerSource> sources = {{kArchiveManifestEntry, {}, archiveManifestToJson(m)}};
    for (const auto& [name, bytes] : members)
        if (name != kArchiveManifestEntry) sources.push_back({name, {}, bytes});
    return writeContainer(mg::pathToUtf8(target), sources).ok();
}

mg::Result<Json> check(const fs::path& archive, const fs::path& work) {
    const fs::path scratch = work / "scratch";
    auto r = checkArchive(mg::pathToUtf8(archive), mg::pathToUtf8(scratch), sqliteStoreOpener());
    std::error_code ec;
    if (fs::exists(scratch, ec)) return mg::Result<Json>::fail("test.scratch", "the temporary folder is still there");
    return r;
}

bool hasProblem(const mg::Result<Json>& r, const std::string& code, const std::string& file, const std::string& kind, const std::string& words = {}) {
    if (r.ok() && !r.value()["ok"].asBool())
        for (const Json& p : r.value()["problems"].asArray())
            if (p["code"].asString() == code && (file.empty() || p["file"] == Json(file)) && (kind.empty() || p["kind"] == Json(kind)) &&
                p["message"].asString().find(words) != std::string::npos)
                return true;
    std::fprintf(stderr, "expected %s in %s\n", code.c_str(), r.ok() ? r.value()["problems"].dump().c_str() : r.error().message.c_str());
    return false;
}

const Json* takeOf(const Json& report, const std::string& branch) {
    for (const Json& t : report["takes"].asArray())
        if (t["branch"].asString() == branch) return &t;
    return nullptr;
}
const Json* eventOf(const Json& take, std::size_t file, const std::string& kind) {
    for (const Json& e : take["files"].asArray()[file]["events"].asArray())
        if (e["kind"].asString() == kind) return &e;
    return nullptr;
}

// AC-2: every take opens from its plain files with the same notes, read here by a second MIDI reader; a changed note is found
// although every checksum fits.
int takes(const fs::path& work) {
    const fs::path archive = work / "song.mgarchive";
    if (threeTakes(work / "song", archive) != 0) return 1;
    const auto good = check(archive, work);
    if (!good.ok()) std::fprintf(stderr, "%s: %s\n", good.error().code.c_str(), good.error().message.c_str());
    R6A_CHECK(good.ok());
    if (!good.value()["ok"].asBool()) std::fprintf(stderr, "%s\n", good.value()["problems"].dump(1).c_str());
    R6A_CHECK(good.value()["ok"].asBool() && good.value()["takes"].size() == 3);
    ArchiveManifest m;
    Members members;
    R6A_CHECK(unpack(archive, m, members));
    for (const Json& t : good.value()["takes"].asArray()) {
        const std::string base = "renders/" + t["revision"].asString();
        const auto smf = r6a::smfNotes(members[base + ".mid"]);
        std::vector<r6a::PlainNote> listed;
        int division = 0;
        R6A_CHECK(smf.ok && r6a::notesFromJson(members[base + ".notes.json"], listed, division));
        R6A_CHECK(listed == smf.notes && smf.notes.size() == static_cast<std::size_t>(t["notes"].asInt()));
        R6A_CHECK(t["readable_without_program"].asBool() && t["files"].size() == 2);
        R6A_CHECK(eventOf(t, 0, "notes")->operator[]("file").asInt() == t["notes"].asInt());
    }
    R6A_CHECK(takeOf(good.value(), "every kind") && (*takeOf(good.value(), "every kind"))["notes"].asInt() == 14);
    // Where it was written, and what this run does not show.
    R6A_CHECK(good.value()["written_by"] == archiveOrigin() && !good.value()["other_system"].asBool() && good.value()["not_established"].size() == 2);
    R6A_CHECK(m.writtenBy.asObject().size() == 2 && m.writtenBy["system"].asString() == systemName());
    ArchiveManifest elsewhere = m;
    elsewhere.writtenBy["system"] = "another-system";
    R6A_CHECK(pack(work / "other.mgarchive", elsewhere, members, true));
    const auto other = check(work / "other.mgarchive", work);
    R6A_CHECK(other.ok() && other.value()["ok"].asBool() && other.value()["other_system"].asBool());

    // The first note of the MIDI file gets another loudness; then one entry of the note list another key. All checksums fit.
    const std::string base = "renders/" + (*takeOf(good.value(), "ideas"))["revision"].asString();
    Members changed = members;
    std::string& midi = changed[base + ".mid"];
    const auto on = midi.find(std::string("\x90\x48\x46", 3));  // key 72, loudness 70
    R6A_CHECK(on != std::string::npos);
    midi[on + 2] = 0x47;
    R6A_CHECK(pack(work / "loud.mgarchive", m, changed, true));
    R6A_CHECK(hasProblem(check(work / "loud.mgarchive", work), "take.notes", base + ".mid", "notes", "part 1, tick 0, key 72"));
    changed = members;
    Json list = Json::parse(changed[base + ".notes.json"]).value();
    list["tracks"].mutArray()[1]["notes"].mutArray()[0]["pitch"] = 37;
    changed[base + ".notes.json"] = list.dump(1);
    R6A_CHECK(pack(work / "key.mgarchive", m, changed, true));
    R6A_CHECK(hasProblem(check(work / "key.mgarchive", work), "take.notes", base + ".notes.json", "notes", "part 2, tick 0, key 36"));
    // A file that is no MIDI file, and a take without one of its files.
    changed = members;
    changed[base + ".mid"] = "not music";
    R6A_CHECK(pack(work / "unreadable.mgarchive", m, changed, true));
    R6A_CHECK(hasProblem(check(work / "unreadable.mgarchive", work), "take.unreadable", {}, {}, base + ".mid"));
    changed = members;
    changed.erase(base + ".mid");
    ArchiveManifest less = m;
    std::erase_if(less.entries, [&](const auto& e) { return e.name == base + ".mid"; });
    R6A_CHECK(pack(work / "missing.mgarchive", less, changed, true));
    R6A_CHECK(hasProblem(check(work / "missing.mgarchive", work), "take.missing", base + ".mid", {}));
    // Without plain files the song is whole, but only readable with the program.
    less = m;
    changed = members;
    less.takes = Json();
    std::erase_if(less.entries, [](const auto& e) { return e.name.rfind("renders/", 0) == 0; });
    std::erase_if(changed, [](const auto& e) { return e.first.rfind("renders/", 0) == 0; });
    R6A_CHECK(pack(work / "plain.mgarchive", less, changed, true));
    const auto plain = check(work / "plain.mgarchive", work);
    R6A_CHECK(plain.ok() && plain.value()["ok"].asBool() && plain.value()["not_established"].size() == 3);
    R6A_CHECK(!plain.value()["takes"].asArray()[0]["readable_without_program"].asBool() && !plain.value().contains("without_readable_copy"));
    return 0;
}

// AC-3: every listed file, changed one at a time, is refused by its name in the check and in the restore; all versions come back.
int members(const fs::path& work) {
    const fs::path archive = work / "song.mgarchive", bad = work / "bad.mgarchive";
    if (threeTakes(work / "song", archive) != 0) return 1;
    ArchiveManifest m;
    Members all;
    R6A_CHECK(unpack(archive, m, all) && m.entries.size() == 9);
    for (const auto& e : m.entries) {
        Members one = all;
        std::string& bytes = one[e.name];
        bytes[bytes.size() / 2] = static_cast<char>(bytes[bytes.size() / 2] ^ 1);
        R6A_CHECK(pack(bad, m, one, false));
        const auto r = check(bad, work);
        R6A_CHECK(!r.ok() && r.error().code == "ws.archive.hash" && r.error().message.find(e.name) != std::string::npos);
        const auto restore = importArchiveAsNewWorkspace(mg::pathToUtf8(bad), mg::pathToUtf8(work / "restored"), "song.db", sqliteStoreOpener());
        R6A_CHECK(!restore.ok() && restore.error().message.find(e.name) != std::string::npos && !fs::exists(work / "restored"));
    }
    // A byte that changed on the disk: the container's own checksum names the file too.
    std::string raw = r6a::readAll(archive);
    const auto at = raw.find("MThd");
    R6A_CHECK(at != std::string::npos);
    raw[at + 40] = static_cast<char>(raw[at + 40] ^ 1);
    r6a::writeAll(bad, raw);
    const auto r = check(bad, work);
    R6A_CHECK(!r.ok() && r.error().code == "ws.archive.crc" && r.error().message.find(".mid") != std::string::npos);
    R6A_CHECK(check(archive, work).value()["versions"].dump() == "{\"compared\":5,\"same\":5}");
    return 0;
}

// AC-4: for every kind of event the numbers in the song and in both files, counted here by hand, and the fate.
int losses(const fs::path& work) {
    const fs::path archive = work / "song.mgarchive";
    if (threeTakes(work / "song", archive) != 0) return 1;
    const auto report = check(archive, work);
    R6A_CHECK(report.ok() && report.value()["ok"].asBool());
    const Json* take = takeOf(report.value(), "every kind");
    R6A_CHECK(take);
    struct Row {
        const char *kind, *midi, *list;
        int song, inMidi, inList;
    };
    const std::vector<Row> rows = {
        {"title", "carried", "left_out", 1, 1, 0},          {"parts", "carried", "carried", 2, 2, 2},
        {"part_roles", "left_out", "left_out", 2, 0, 0},    {"notes", "changed", "changed", 14, 14, 14},  // one overlap
        {"note_numbers", "left_out", "left_out", 14, 0, 0}, {"release_speeds", "carried", "left_out", 1, 1, 0},
        {"articulations", "left_out", "left_out", 1, 0, 0}, {"tempos", "carried", "carried", 2, 2, 2},
        {"metres", "carried", "left_out", 2, 2, 0},         {"keys", "changed", "left_out", 2, 2, 0},  // D dorian has no signature
        {"sections", "changed", "left_out", 1, 1, 0},       {"chords", "left_out", "left_out", 1, 0, 0},
        {"sounds", "carried", "changed", 3, 3, 2},          {"controllers", "carried", "left_out", 2, 2, 0},
        {"motifs", "left_out", "left_out", 1, 0, 0},        {"locks", "left_out", "left_out", 2, 0, 0},
        {"mute_solo", "left_out", "left_out", 1, 0, 0}};
    for (std::size_t f = 0; f < 2; ++f) {
        R6A_CHECK((*take)["files"].asArray()[f]["events"].size() == rows.size());
        for (const Row& row : rows) {
            const Json* e = eventOf(*take, f, row.kind);
            const std::string fate = f == 0 ? row.midi : row.list;
            const int count = f == 0 ? row.inMidi : row.inList;
            if (!e || (*e)["song"].asInt() != row.song || (*e)["file"].asInt() != count || (*e)["fate"].asString() != fate ||
                (*e)["reason"].asString().empty() != (fate == "carried")) {
                std::fprintf(stderr, "%s in file %d: %s\n", row.kind, static_cast<int>(f), e ? e->dump().c_str() : "missing");
                return 1;
            }
        }
    }
    // The archive's own list: a wrong number, a wrong fate, a missing kind and a missing version are found.
    ArchiveManifest m;
    Members all;
    R6A_CHECK(unpack(archive, m, all) && m.takes.size() == 3);
    const auto changed = [&](const std::string& code, const std::string& kind, const std::string& words, const auto& edit) {
        ArchiveManifest c = m;
        Json* row = nullptr;
        for (Json& t : c.takes.mutArray())
            if (t["revision"] == (*take)["revision"]) row = &t;
        if (!row) return false;
        edit(c, (*row)["files"].mutArray()[0]["events"].mutArray());
        return pack(work / "bad.mgarchive", c, all, true) && hasProblem(check(work / "bad.mgarchive", work), code, {}, kind, words);
    };
    R6A_CHECK(changed("take.losses", "chords", "counted 1 in the song", [](auto&, auto& events) {
        for (Json& e : events)
            if (e["kind"].asString() == "chords") e["song"] = 0;
    }));
    R6A_CHECK(changed("take.losses", "motifs", "left_out", [](auto&, auto& events) {
        for (Json& e : events)
            if (e["kind"].asString() == "motifs") e["fate"] = "carried";
    }));
    R6A_CHECK(changed("take.losses", "title", "does not list this kind", [](auto&, auto& events) { events.erase(events.begin()); }));
    R6A_CHECK(changed("take.losses", {}, "does not name this version", [](auto& c, auto&) { c.takes = Json::array(); }));
    return 0;
}

// AC-5: a later format or song data version is refused with both numbers, apart from damage; every version has the same
// music after a restore, and the planned one is made again.
int versions(const fs::path& work) {
    const fs::path archive = work / "song.mgarchive", bad = work / "bad.mgarchive";
    if (threeTakes(work / "song", archive) != 0) return 1;
    const auto good = check(archive, work);
    R6A_CHECK(good.ok() && good.value()["versions"]["compared"].asInt() == 5 && good.value()["versions"]["same"].asInt() == 5);
    const Json& replay = good.value()["replay"];
    R6A_CHECK(replay.size() == 3);
    for (const Json& b : replay.asArray())
        R6A_CHECK(b["reproduced"].asInt() == 1 && b["differs"].asInt() == 0 && b["failed"].asInt() == 0 && b["first_difference"].isNull());

    ArchiveManifest m;
    Members all;
    R6A_CHECK(unpack(archive, m, all));
    const std::string base = "renders/" + good.value()["takes"].asArray()[0]["revision"].asString();
    const auto refused = [&](const std::string& code, const std::vector<std::string>& words, bool restoreToo) {
        const auto r = check(bad, work);
        bool ok = !r.ok() && r.error().code == code;
        for (const std::string& w : words) ok = ok && r.error().message.find(w) != std::string::npos;
        if (!ok) std::fprintf(stderr, "expected %s: %s\n", code.c_str(), r.ok() ? "accepted" : (r.error().code + " " + r.error().message).c_str());
        if (ok && restoreToo) {
            const auto i = importArchiveAsNewWorkspace(mg::pathToUtf8(bad), mg::pathToUtf8(work / "restored"), "song.db", sqliteStoreOpener());
            ok = !i.ok() && i.error().code == code && !fs::exists(work / "restored");
        }
        return ok;
    };
    // The archive format.
    const auto withFormat = [&](const std::string& format) {
        std::vector<ContainerSource> sources;
        std::string list = all[kArchiveManifestEntry];
        const auto at = list.find("mg.archive/1");
        list.replace(at, 12, format);
        sources.push_back({kArchiveManifestEntry, {}, list});
        for (const auto& [name, bytes] : all)
            if (name != kArchiveManifestEntry) sources.push_back({name, {}, bytes});
        std::error_code ec;
        fs::remove(bad, ec);
        return at != std::string::npos && writeContainer(mg::pathToUtf8(bad), sources).ok();
    };
    R6A_CHECK(withFormat("mg.archive/2") && refused("ws.archive.version", {"format 2", "reads format 1", "newer MidiGenesis"}, true));
    R6A_CHECK(withFormat("mg.other/2") && refused("ws.archive.manifest", {}, true));
    R6A_CHECK(withFormat("mg.archive/x") && refused("ws.archive.manifest", {}, true));
    // A take's files.
    for (const std::string& name : {base + ".notes.json", std::string(kArchiveRenderIndexEntry)}) {
        Members one = all;
        Json j = Json::parse(one[name]).value();
        const std::string known = j["schema"].asString();
        j["schema"] = known.substr(0, known.size() - 1) + "2";
        one[name] = j.dump(1);
        R6A_CHECK(pack(bad, m, one, true) && refused("ws.archive.version", {name, "format 2", "reads format 1"}, false));
    }
    // The song data.
    ArchiveManifest later = m;
    later.schemaVersion = 9999;
    R6A_CHECK(pack(bad, later, all, true) && refused("ws.restore.schema", {"9999", "reads up to " + std::to_string(m.schemaVersion)}, true));
    return 0;
}
// MG-4922: the most events that a song folder accepts, 2,000,000, are more than 10,000,000 values. What is saved is read on every route.
int bigSong(const fs::path& work) {
    std::error_code ec;
    fs::create_directories(work / "song", ec);
    mg::Composition song;
    song.title = "Pedals";
    mg::Track track;
    track.id = song.allocateId();
    track.name = "Pedals";
    constexpr int kPoints = 2000000;
    track.controls.reserve(kPoints);
    for (int i = 0; i < kPoints; ++i) track.controls.push_back({i, mg::ControlType::ControlChange, 64, i % 128});
    song.tracks.push_back(std::move(track));
    const std::string file = mg::pathToUtf8(work / "song" / "song.db");
    {
        auto store = SqliteWorkspaceStore::open(file);
        R6A_CHECK(store.ok());
        auto svc = WorkspaceService::create(*store.value(), "Pedals");
        R6A_CHECK(svc.ok() && r6a::commitScore(svc.value(), "main", song));
    }
    const auto same = [&song](const std::string& path) {
        auto store = SqliteWorkspaceStore::open(path);
        if (!store.ok()) return false;
        auto svc = WorkspaceService::open(*store.value());
        if (!svc.ok()) return false;
        const auto head = svc->snapshot("main");
        if (!head.ok()) std::fprintf(stderr, "%s: %s\n", head.error().code.c_str(), head.error().message.c_str());
        return head.ok() && head->envelope.score.tracks == song.tracks;
    };
    R6A_CHECK(same(file));
    ArchiveRequest request;
    request.target = mg::pathToUtf8(work / "song.mgarchive");
    {
        auto store = SqliteWorkspaceStore::open(file);
        R6A_CHECK(store.ok());
        const auto made = exportArchive(*store.value(), request, sqliteStoreOpener());
        if (!made.ok()) std::fprintf(stderr, "export: %s\n", made.error().message.c_str());
        R6A_CHECK(made.ok());
        // A part of a version above 64 MiB: the refusal of the store on disk names size and limit.
        auto tx = store.value()->write();
        R6A_CHECK(tx.ok());
        const auto put = tx.value()->writeBlobs().put(BlobKind::Score, std::string(kMaxBlobBytes + 1, ' '));
        R6A_CHECK(!put.ok() && put.error().code == "ws.blob.too_large" && put.error().message == tooLargeToStore(BlobKind::Score, kMaxBlobBytes + 1).error().message);
    }
    const auto report = check(work / "song.mgarchive", work);
    if (!report.ok()) std::fprintf(stderr, "check: %s\n", report.error().message.c_str());
    R6A_CHECK(report.ok() && report.value()["ok"].asBool());
    R6A_CHECK(importArchiveAsNewWorkspace(request.target, mg::pathToUtf8(work / "back"), "song.db", sqliteStoreOpener()).ok());
    R6A_CHECK(same(mg::pathToUtf8(work / "back" / "song.db")));
    return 0;
}

// MG-5322: an unchanged version made with sound rules 3 is made again as it was; one changed note is still found, in its version.
int soundRules(const fs::path& work) {
    for (const bool changed : {false, true}) {
        const fs::path folder = work / (changed ? "b" : "a"), archive = folder / "song.mgarchive";  // short: SQLite refuses long paths
        std::error_code ec;
        fs::create_directories(folder, ec);
        std::string second;
        {
            auto store = SqliteWorkspaceStore::open(mg::pathToUtf8(folder / "song.db"));
            R6A_CHECK(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "Tense");
            R6A_CHECK(svc.ok() && !commitTense(svc.value(), 120, false).empty());
            second = commitTense(svc.value(), 100, changed);
            R6A_CHECK(!second.empty());
            ArchiveRequest request;
            request.target = mg::pathToUtf8(archive);
            R6A_CHECK(exportArchive(*store.value(), request, sqliteStoreOpener()).ok());
        }
        const auto report = check(archive, folder);
        R6A_CHECK(report.ok() && report.value()["replay"].size() == 1);
        const Json& replay = report.value()["replay"].asArray()[0];
        const Json& first = replay["first_difference"];
        if (replay["reproduced"].asInt() != (changed ? 1 : 2) || replay["differs"].asInt() != (changed ? 1 : 0)) std::fprintf(stderr, "%s\n", replay.dump().c_str());
        R6A_CHECK(replay["reproduced"].asInt() == (changed ? 1 : 2) && replay["differs"].asInt() == (changed ? 1 : 0) && replay["failed"].asInt() == 0);
        R6A_CHECK(changed ? first["revision"].asString() == second && first["state"].asString() == "differs" : first.isNull());
    }
    return 0;
}

// MG-4921. `count` branches with a head, main among them; each has its own newest version.
bool manyBranches(WorkspaceStore& store, int count) {
    auto svc = WorkspaceService::create(store, "Many branches");
    if (!svc.ok() || !r6a::commitScore(svc.value(), "main", r6a::scoreA())) return false;
    for (int i = 1; i < count; ++i) {
        const std::string name = "b" + std::to_string(100 + i);
        mg::Composition c = r6a::scoreB();
        c.title = name;
        if (!svc->createBranch(name, BranchKind::Alternative, "main", Actor::user()).ok() || !r6a::commitScore(svc.value(), name, c)) return false;
    }
    return true;
}

std::vector<std::string> namesIn(const fs::path& folder) {
    std::vector<std::string> names;
    for (const auto& e : fs::directory_iterator(folder)) names.push_back(mg::pathToUtf8(e.path().filename()));
    std::sort(names.begin(), names.end());
    return names;
}

// MG-4921 US1: main has its files, the 6 branches without are named by the export and by the check, all 70 come back.
int leftOut(const fs::path& work) {
    std::error_code ec;
    for (const int count : {64, 70}) {
        const fs::path folder = work / std::to_string(count);
        fs::create_directories(folder, ec);
        auto store = SqliteWorkspaceStore::open(mg::pathToUtf8(folder / "song.db"));
        R6A_CHECK(store.ok() && manyBranches(*store.value(), count));
        ArchiveRequest request;
        request.target = mg::pathToUtf8(folder / "song.mgarchive");
        const auto made = exportArchive(*store.value(), request, sqliteStoreOpener());
        if (!made.ok()) std::fprintf(stderr, "%s\n", made.error().message.c_str());
        R6A_CHECK(made.ok() && made->renderedHeads == 64);
        const auto report = check(folder / "song.mgarchive", work);
        R6A_CHECK(report.ok() && report.value()["ok"].asBool());
        const Json* main = takeOf(report.value(), "main");
        R6A_CHECK(main && (*main)["readable_without_program"].asBool());
        if (count == 64) {
            R6A_CHECK(made->withoutCopy.empty() && headsWithoutCopyLines(made->withoutCopy).empty());
            R6A_CHECK(!report.value().contains("without_readable_copy") && report.value()["not_established"].size() == 2);
            continue;
        }
        R6A_CHECK(made->withoutCopy.size() == 6);
        std::vector<std::string> named, checked;
        for (const auto& h : made->withoutCopy) {
            named.push_back(h.branch);
            R6A_CHECK(h.reason == "room" && h.branch != "main" && !(*takeOf(report.value(), h.branch))["readable_without_program"].asBool());
        }
        for (const Json& n : report.value()["without_readable_copy"].asArray()) checked.push_back(n.asString());
        std::sort(checked.begin(), checked.end());
        R6A_CHECK(named == checked && report.value()["not_established"].size() == 3);
        const auto lines = headsWithoutCopyLines(made->withoutCopy);
        R6A_CHECK(lines.size() == 1 && lines[0].find("of 6 branches, because an archive has room for 64: '" + named[0] + "', '") != std::string::npos);
        const auto back = importArchiveAsNewWorkspace(request.target, mg::pathToUtf8(folder / "back"), "song.db", sqliteStoreOpener());
        R6A_CHECK(back.ok() && back->restore.manifest.snapshot.branches.size() == 70);
        auto restored = SqliteWorkspaceStore::open(mg::pathToUtf8(folder / "back" / "song.db"));
        R6A_CHECK(restored.ok());
        auto reader = restored.value()->read();
        R6A_CHECK(reader.ok() && reader.value()->branches().value().size() == 70);
    }
    // More than 10 names: 10 and the number of the others; JSON has all.
    std::vector<HeadWithoutCopy> many;
    for (int i = 10; i < 23; ++i) many.push_back({"b" + std::to_string(i), "r", "room"});
    const auto lines = headsWithoutCopyLines(many);
    R6A_CHECK(lines.size() == 1 && lines[0].find("'b18', 'b19' and 3 more; a restore returns these branches") != std::string::npos);
    R6A_CHECK(headsWithoutCopyJson(many).size() == 13);
    return 0;
}

// MG-4921 US2: at each limit of the import the archive is made and imports; one below, nothing gets the name.
int limits(const fs::path& work) {
    std::error_code ec;
    fs::create_directories(work / "song", ec);
    fs::create_directories(work / "out", ec);
    auto store = SqliteWorkspaceStore::open(mg::pathToUtf8(work / "song" / "song.db"));
    R6A_CHECK(store.ok() && manyBranches(*store.value(), 3));
    r6a::writeAll(work / "take.wav", std::string(5000, 'w'));
    ArchiveRequest request;
    request.target = mg::pathToUtf8(work / "out" / "song.mgarchive");
    request.replace = true;
    request.assets = {{"take.wav", "my own recording", mg::pathToUtf8(work / "take.wav")}};
    const auto first = exportArchive(*store.value(), request, sqliteStoreOpener());
    if (!first.ok()) std::fprintf(stderr, "%s\n", first.error().message.c_str());
    R6A_CHECK(first.ok());
    ArchiveManifest m;
    Members all;
    R6A_CHECK(unpack(work / "out" / "song.mgarchive", m, all));
    const std::uint64_t database = all[kArchiveDatabaseEntry].size(), files = all.size(), contents = all[kArchiveManifestEntry].size();
    std::uint64_t total = 0;
    for (const auto& [name, bytes] : all) total += bytes.size();

    struct Case {
        const char* what;
        std::uint64_t exact;
        std::string part, code;
        void (*set)(ImportLimits&, std::uint64_t);
    };
    const std::vector<Case> cases = {
        {"database", database, "the song's database has", "ws.archive.too_large", [](ImportLimits& l, std::uint64_t n) { l.maxSnapshotBytes = n; }},
        {"asset", 5000, "the asset 'take.wav' has 5000 bytes and an import accepts at most 4999", "ws.archive.too_large",
         [](ImportLimits& l, std::uint64_t n) { l.maxAssetBytes = n; }},
        {"files", files, "files and an import accepts at most", "ws.archive.too_large", [](ImportLimits& l, std::uint64_t n) { l.maxEntries = static_cast<std::size_t>(n); }},
        {"contents", contents, "the archive's list of contents has", "ws.archive.too_large", [](ImportLimits& l, std::uint64_t n) { l.maxManifestBytes = n; }},
        // Only the import's own checks know this one.
        {"all data", total, "because an import would refuse it", "ws.archive.limit", [](ImportLimits& l, std::uint64_t n) { l.maxTotalBytes = n; }},
    };
    for (const Case& c : cases) {
        for (const bool fits : {true, false}) {
            // The list of contents holds times and versions whose length can differ by a few bytes, so its exact size is not repeated.
            if (fits && std::string(c.what) != "asset" && std::string(c.what) != "files" && std::string(c.what) != "database") continue;
            ArchiveRequest r = request;
            c.set(r.limits, fits ? c.exact : std::string(c.what) == "contents" || std::string(c.what) == "all data" ? c.exact / 2 : c.exact - 1);
            const std::string before = r6a::readAll(work / "out" / "song.mgarchive"), song = r6a::readAll(work / "song" / "song.db");
            const auto made = exportArchive(*store.value(), r, sqliteStoreOpener());
            if (fits) {
                if (!made.ok()) std::fprintf(stderr, "%s: %s\n", c.what, made.error().message.c_str());
                R6A_CHECK(made.ok());
                const auto back = importArchiveAsNewWorkspace(r.target, mg::pathToUtf8(work / (std::string("back ") + c.what)), "song.db", sqliteStoreOpener(), r.limits);
                R6A_CHECK(back.ok());
                continue;
            }
            const bool told = !made.ok() && made.error().code == c.code && made.error().message.find(c.part) != std::string::npos &&
                              made.error().message.find("the archive was not made") != std::string::npos;
            if (!told) std::fprintf(stderr, "%s: %s\n", c.what, made.ok() ? "made" : (made.error().code + " " + made.error().message).c_str());
            R6A_CHECK(told);
            R6A_CHECK(r6a::readAll(work / "out" / "song.mgarchive") == before && r6a::readAll(work / "song" / "song.db") == song);
            R6A_CHECK(namesIn(work / "out") == std::vector<std::string>{"song.mgarchive"});
        }
    }
    // A readable copy above its limit is left out and named; the archive is made, passes the check and imports.
    std::uint64_t largest = 0;
    for (const auto& [name, bytes] : all)
        if (name.rfind("renders/rev_", 0) == 0) largest = std::max<std::uint64_t>(largest, bytes.size());
    ArchiveRequest small = request;
    small.limits.maxRenderBytes = largest - 1;
    const auto made = exportArchive(*store.value(), small, sqliteStoreOpener());
    if (!made.ok()) std::fprintf(stderr, "%s\n", made.error().message.c_str());
    R6A_CHECK(made.ok() && made->withoutCopy.size() == 1 && made->withoutCopy[0].branch == "main" && made->withoutCopy[0].reason == "size");
    const auto report = check(work / "out" / "song.mgarchive", work);
    R6A_CHECK(report.ok() && report.value()["ok"].asBool() && report.value()["without_readable_copy"].dump() == "[\"main\"]");
    R6A_CHECK(importArchiveAsNewWorkspace(small.target, mg::pathToUtf8(work / "back small"), "song.db", sqliteStoreOpener()).ok());
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(archive_check_check, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "make" && argc == 3) {
        const fs::path target = mg::pathFromUtf8(argv[2]);
        const fs::path folder = target.parent_path() / "song";
        return threeTakes(folder, target);
    }
    if (mode == "edit" && argc == 6) {  // edit IN OUT MEMBER TEXT: TEXT is added to the end of MEMBER, with fitting checksums
        ArchiveManifest m;
        Members all;
        if (!unpack(mg::pathFromUtf8(argv[2]), m, all) || !all.count(argv[4])) return 1;
        all[argv[4]] += argv[5];
        return pack(mg::pathFromUtf8(argv[3]), m, all, true) ? 0 : 1;
    }
    if (argc != 3) return 2;
    const fs::path work = mg::pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    const int rc = mode == "takes" ? takes(work) : mode == "members" ? members(work) : mode == "losses" ? losses(work) : mode == "versions" ? versions(work) : mode == "sound_rules" ? soundRules(work) : mode == "big_song" ? bigSong(work) : mode == "left_out" ? leftOut(work) : mode == "limits" ? limits(work) : 2;
    if (rc == 0) std::printf("archive_check_check: OK %s\n", mode.c_str());
    return rc;
}
