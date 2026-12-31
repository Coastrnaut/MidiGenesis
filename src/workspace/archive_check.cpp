// MG-2645: see include/midigenesis/workspace/archive_check.h.
#include "midigenesis/workspace/archive_check.h"

#include <algorithm>
#include <compare>
#include <deque>
#include <filesystem>
#include <map>
#include <set>
#include <utility>
#include <vector>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/tuning_table.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/archive_renders.h"
#include "midigenesis/workspace/history_replay.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

namespace fs = std::filesystem;

namespace {

struct FileNote {
    int part = 0;
    Tick start = 0;
    int pitch = 0;
    Tick duration = 0;
    int velocity = 0, channel = 0;
    auto operator<=>(const FileNote&) const = default;
};

std::string text(const FileNote& n) {
    return "part " + std::to_string(n.part + 1) + ", tick " + std::to_string(n.start) + ", key " + std::to_string(n.pitch) + ", length " +
           std::to_string(n.duration) + ", loudness " + std::to_string(n.velocity) + ", channel " + std::to_string(n.channel + 1);
}

struct MidiContent {
    std::vector<FileNote> notes;  // sorted
    std::size_t titles = 0, parts = 0, tempos = 0, metres = 0, keys = 0, sections = 0, sounds = 0, controllers = 0, releases = 0;
};

Result<MidiContent> readMidi(const std::string& bytes) {
    auto file = midi::readSmf(std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
    if (!file.ok()) return file.error();
    MidiContent out;
    for (std::size_t t = 0; t < file->tracks.size(); ++t) {
        std::map<std::pair<int, int>, std::deque<std::size_t>> open;
        for (const auto& e : file->tracks[t].events) {
            if (e.isMeta()) {
                if (e.metaType == 0x03) ++(t == 0 ? out.titles : out.parts);
                if (e.metaType == 0x51) ++out.tempos;
                if (e.metaType == 0x58) ++out.metres;
                if (e.metaType == 0x59) ++out.keys;
                if (e.metaType == 0x06) ++out.sections;
                continue;
            }
            if (e.isSysEx() || e.data.empty()) continue;
            if (e.kind() == 0x90 && e.data.size() > 1 && e.data[1] > 0) {
                open[{e.channel(), e.data[0]}].push_back(out.notes.size());
                out.notes.push_back({static_cast<int>(t) - 1, e.tick, e.data[0], 0, e.data[1], e.channel()});
            } else if (e.kind() == 0x80 || e.kind() == 0x90) {
                auto& waiting = open[{e.channel(), e.data[0]}];
                if (waiting.empty()) continue;
                out.notes[waiting.front()].duration = e.tick - out.notes[waiting.front()].start;
                waiting.pop_front();
                if (e.kind() == 0x80 && e.data.size() > 1 && e.data[1] != 0 && e.data[1] != 64) ++out.releases;
            } else if (e.kind() == 0xC0) {
                ++out.sounds;
            } else {
                ++out.controllers;
            }
        }
    }
    std::sort(out.notes.begin(), out.notes.end());
    return out;
}

struct ListContent {
    std::vector<FileNote> notes;  // sorted
    std::size_t parts = 0, tempos = 0, sounds = 0;
};

bool readList(const Json& j, ListContent& out) {
    if (!j["tracks"].isArray() || !j["tempos"].isArray()) return false;
    out.tempos = j["tempos"].size();
    for (const Json& t : j["tracks"].asArray()) {
        if (!t["index"].isInt() || !t["channel"].isInt() || !t["notes"].isArray()) return false;
        if (t["name"].isString()) ++out.parts;
        if (t["program"].isInt()) ++out.sounds;
        for (const Json& n : t["notes"].asArray()) {
            if (!n["pitch"].isInt() || !n["start"].isInt() || !n["duration"].isInt() || !n["velocity"].isInt()) return false;
            out.notes.push_back({static_cast<int>(t["index"].asInt()), n["start"].asInt(), static_cast<int>(n["pitch"].asInt()), n["duration"].asInt(),
                                 static_cast<int>(n["velocity"].asInt()), static_cast<int>(t["channel"].asInt())});
        }
    }
    std::sort(out.notes.begin(), out.notes.end());
    return true;
}

// The notes of a song as a file must have them: overlaps of one key in one part resolved, loudness within 1 to 127.
std::vector<FileNote> songNotes(const Composition& song, const midi::SmfExportReport& report) {
    std::map<std::pair<int, StableId>, std::pair<Tick, Tick>> moved;  // part and note -> start and end
    for (const auto& r : report.rewrites) {
        moved.try_emplace({r.track, r.earlierId}, r.earlierStart, r.earlierEnd).first->second.second = r.earlierNewEnd;
        if (r.laterNewStart == r.laterStart) continue;
        for (const Note& n : song.tracks[static_cast<std::size_t>(r.track)].notes)
            if (n.id == r.laterId) moved[{r.track, r.laterId}] = {r.laterNewStart, std::max(n.end(), r.laterNewStart + 1)};
    }
    std::vector<FileNote> out;
    for (std::size_t t = 0; t < song.tracks.size(); ++t)
        for (const Note& n : song.tracks[t].notes) {
            const auto it = moved.find({static_cast<int>(t), n.id});
            const auto [start, end] = it != moved.end() ? it->second : std::pair<Tick, Tick>{n.start, n.end()};
            out.push_back({static_cast<int>(t), start, n.pitch & 0x7F, end - start, std::clamp(n.velocity, 1, 127), song.tracks[t].channel & 0x0F});
        }
    std::sort(out.begin(), out.end());
    return out;
}

// The first note that only the song or only the file has, or nothing.
std::string firstDifference(std::vector<FileNote> song, std::vector<FileNote> file, bool channels) {
    if (!channels)
        for (auto* side : {&song, &file}) {
            for (FileNote& n : *side) n.channel = 0;
            std::sort(side->begin(), side->end());
        }
    for (std::size_t i = 0; i < std::max(song.size(), file.size()); ++i) {
        if (i < song.size() && i < file.size() && song[i] == file[i]) continue;
        const bool inSong = i < song.size() && (i >= file.size() || song[i] < file[i]);
        return std::string("only the ") + (inSong ? "song" : "file") + " has the note " + text(inSong ? song[i] : file[i]);
    }
    return {};
}

// `change`: why the file says it differently, empty when it does not. `leftOut`: why the file does not have it.
Json eventRow(const char* kind, std::size_t song, std::size_t file, const std::string& change = {},
              const std::string& leftOut = "this file has no place for it") {
    const bool gone = file == 0 && song > 0;
    const bool changed = !gone && (!change.empty() || file != song);
    Json j = Json::object();
    j["kind"] = kind;
    j["song"] = static_cast<std::int64_t>(song);
    j["file"] = static_cast<std::int64_t>(file);
    j["fate"] = gone ? "left_out" : changed ? "changed" : "carried";
    j["reason"] = gone ? leftOut : changed ? (change.empty() ? std::string("the numbers differ") : change) : std::string();
    return j;
}

Json fileRow(const std::string& name, const std::vector<Json>& rows) {
    Json events = Json::array();
    for (const Json& r : rows) events.push(r);
    Json j = Json::object();
    j["name"] = name;
    j["events"] = events;
    return j;
}

Json problem(const char* code, const std::string& take, const std::string& file, const std::string& kind, const std::string& message) {
    const auto orNull = [](const std::string& s) { return s.empty() ? Json() : Json(s); };
    Json j = Json::object();
    j["code"] = code;
    j["take"] = orNull(take);
    j["file"] = orNull(file);
    j["kind"] = orNull(kind);
    j["message"] = message;
    return j;
}

// Refuses a take file of another format than `known`, for example mg.archive.notes/2.
Status sameFormat(const Json& j, const std::string& file, const std::string& known) {
    const std::string found = j["schema"].isString() ? j["schema"].asString() : std::string();
    if (found == known) return okStatus();
    const std::string family = known.substr(0, known.find('/') + 1);
    if (found.rfind(family, 0) != 0) return Status::fail("ws.archive.manifest", "the file " + file + " in the archive is not what its name says");
    return Status::fail("ws.archive.version", "the file " + file + " has format " + found.substr(family.size()) + "; this program reads format " +
                                                  known.substr(family.size()) + "; a newer MidiGenesis is needed");
}

struct KeptSong {
    Composition song;
    std::string bytes;
};
Result<KeptSong> keptSong(StoreReader& reader, const RevisionId& id) {
    using R = Result<KeptSong>;
    auto rec = reader.revision(id);
    if (!rec.ok()) return rec.error();
    if (!rec.value()) return R::fail("ws.archive.manifest", "the version " + id.str() + " is not in the archive");
    auto blob = reader.blobs().get(rec.value()->scoreHash, BlobKind::Score);
    if (!blob.ok()) return blob.error();
    auto j = Json::parse(blob.value(), Json::ownTextLimits(kMaxBlobBytes));  // MG-4922
    if (!j.ok()) return j.error();
    auto song = compositionFromJson(j.value());
    if (!song.ok()) return song.error();
    return KeptSong{std::move(song).take(), std::move(blob).take()};
}

const Json* rowWith(const Json& list, const char* key, const std::string& value) {
    if (!list.isArray()) return nullptr;
    for (const Json& r : list.asArray())
        if (r[key].isString() && r[key].asString() == value) return &r;
    return nullptr;
}

// Compares the archive's own list for one take with the new count. A kind that only the archive lists is left alone.
void compareEvents(const Json& listed, const Json& counted, const std::string& take, Json& problems) {
    const auto numbers = [](const Json& r) { return r["song"].dump() + " in the song, " + r["file"].dump() + " in the file, " + r["fate"].dump(); };
    for (const Json& file : counted.asArray()) {
        const std::string name = file["name"].asString();
        const Json* same = rowWith(listed["files"], "name", name);
        if (!same) {
            problems.push(problem("take.losses", take, name, {}, "the archive's list of events does not name this file"));
            continue;
        }
        for (const Json& e : file["events"].asArray()) {
            const Json* row = rowWith((*same)["events"], "kind", e["kind"].asString());
            if (row && (*row)["song"] == e["song"] && (*row)["file"] == e["file"] && (*row)["fate"] == e["fate"]) continue;
            problems.push(problem("take.losses", take, name, e["kind"].asString(),
                                  "counted " + numbers(e) + (row ? "; the archive says " + numbers(*row) : "; the archive does not list this kind")));
        }
    }
}

// One take: its two files against the kept version and the archive's list.
Result<Json> checkTake(const BranchRecord& branch, const Composition& song, const ArchiveRenders& renders, const Json& index, const ArchiveManifest& manifest,
                       Json& problems) {
    const std::string rev = branch.head->str();
    const std::string midiName = std::string(kArchiveRendersPrefix) + rev + ".mid", notesName = std::string(kArchiveRendersPrefix) + rev + ".notes.json";
    const std::string* midiBytes = renders.find(midiName);
    const std::string* notesText = renders.find(notesName);
    std::size_t notes = 0;
    for (const Track& t : song.tracks) notes += t.notes.size();
    Json take = Json::object();
    take["branch"] = branch.name;
    take["revision"] = rev;
    take["notes"] = static_cast<std::int64_t>(notes);
    take["readable_without_program"] = midiBytes && notesText;
    take["files"] = Json::array();
    const auto found = [&](const char* code, const std::string& file, const std::string& kind, const std::string& message) {
        problems.push(problem(code, branch.name, file, kind, message));
    };
    if (renders.empty()) return take;

    const Json* head = rowWith(index["heads"], "branch", branch.name);
    const auto names = [&](const char* key, const std::string& name, bool there) { return there ? (*head)[key] == Json(name) : (*head)[key].isNull(); };
    if (!head || (*head)["revision"] != Json(rev) || !names("midi", midiName, midiBytes) || !names("notes", notesName, notesText))
        found("take.missing", kArchiveRenderIndexEntry, {}, "the index does not name this take's newest version and its files");
    if (!midiBytes && !notesText) return take;  // more takes than the archive renders
    if (!midiBytes || !notesText) {
        found("take.missing", midiBytes ? notesName : midiName, {}, "one of the two files of this take is not in the archive");
        return take;
    }
    const auto list = Json::parse(*notesText);
    if (list.ok())
        if (auto s = sameFormat(list.value(), notesName, kArchiveNotesSchema); !s.ok()) return s.error();
    auto events = takeFileEvents(song, *midiBytes, *notesText, midiName, notesName);
    if (!events.ok()) {
        found("take.unreadable", {}, {}, events.error().message);
        return take;
    }
    take["files"] = events.value();
    midi::SmfExportReport report;
    (void)midi::compositionToSmf(song, midi::SmfExportVersion::V3, &report);
    const auto expected = songNotes(song, report);
    ListContent listContent;
    (void)readList(list.value(), listContent);
    if (const auto d = firstDifference(expected, readMidi(*midiBytes)->notes, !midi::tuningOfSong(song)); !d.empty()) found("take.notes", midiName, "notes", d);
    if (const auto d = firstDifference(expected, listContent.notes, true); !d.empty()) found("take.notes", notesName, "notes", d);
    if (!manifest.takes.isNull()) {
        if (const Json* row = rowWith(manifest.takes, "revision", rev)) compareEvents(*row, events.value(), branch.name, problems);
        else found("take.losses", {}, {}, "the archive's list of events does not name this version");
    }
    return take;
}

}  // namespace

std::string systemName() {
#if defined(_WIN32)
    const std::string os = "windows";
#elif defined(__APPLE__)
    const std::string os = "macos";
#else
    const std::string os = "linux";
#endif
#if defined(_M_ARM64) || defined(__aarch64__)
    return os + "-arm64";
#elif defined(_M_X64) || defined(__x86_64__)
    return os + "-x64";
#else
    return os + "-other";
#endif
}

Json archiveOrigin() {
    Json j = Json::object();
    j["system"] = systemName();
    j["toolchain"] = thisToolchain().toJson();
    return j;
}

Result<Json> takeFileEvents(const Composition& song, const std::string& midiBytes, const std::string& notesJson, const std::string& midiName,
                            const std::string& notesName) {
    using R = Result<Json>;
    const auto file = readMidi(midiBytes);
    if (!file.ok()) return R::fail("ws.archive.render", "the file " + midiName + " cannot be read: " + file.error().message);
    const auto parsed = Json::parse(notesJson);
    ListContent list;
    if (!parsed.ok() || !readList(parsed.value(), list)) return R::fail("ws.archive.render", "the file " + notesName + " cannot be read");
    midi::SmfExportReport report;
    (void)midi::compositionToSmf(song, midi::SmfExportVersion::V3, &report);
    const bool tuned = midi::tuningOfSong(song).has_value();

    std::size_t notes = 0, articulated = 0, released = 0, locks = 0, programs = 0, controls = 0, silent = 0, unnamed = 0, loud = 0;
    for (const Track& t : song.tracks) {
        notes += t.notes.size();
        if (t.locked) ++locks;
        if (t.muted || t.solo) ++silent;
        if (t.name.empty()) ++unnamed;
        for (const Note& n : t.notes) {
            if (n.articulation != Articulation::Normal) ++articulated;
            if (n.releaseVelocity >= 1 && n.releaseVelocity <= 127 && n.releaseVelocity != 64) ++released;
            if (n.locked) ++locks;
            if (n.velocity < 1 || n.velocity > 127) ++loud;
        }
        for (const ControlEvent& c : t.controls) ++(c.type == ControlType::ProgramChange ? programs : controls);
    }
    for (const Section& s : song.sections) locks += s.locked ? 1u : 0u;
    for (const ChordEvent& c : song.chords) locks += c.locked ? 1u : 0u;

    std::string noteChange;
    const auto add = [](std::string& all, const std::string& s) { all += (all.empty() ? "" : "; ") + s; };
    if (!report.rewrites.empty()) add(noteChange, std::to_string(report.rewrites.size()) + " overlaps of one key: the earlier note ends sooner or the later one starts later");
    if (loud) add(noteChange, std::to_string(loud) + " notes have their loudness brought into 1 to 127");
    std::string midiNoteChange = noteChange;
    if (tuned) add(midiNoteChange, "notes of the tuned song use other channels");
    const std::size_t parts = song.tracks.size(), sounds = parts + programs, keys = 1 + song.keyChanges.size();
    const std::size_t tempos = song.timeMap.tempos().size(), metres = song.timeMap.meters().size();
    const std::string shapeOnly = "the file keeps only the length and the loudness of the note", muted = "a muted part is written like any other";

    Json out = Json::array();
    out.push(fileRow(midiName,
                     {eventRow("title", 1, file->titles),
                      eventRow("parts", parts, file->parts, unnamed ? std::to_string(unnamed) + " parts without a name are named after their role" : ""),
                      eventRow("part_roles", parts, 0), eventRow("notes", notes, file->notes.size(), midiNoteChange), eventRow("note_numbers", notes, 0),
                      eventRow("release_speeds", released, file->releases), eventRow("articulations", articulated, 0, {}, shapeOnly),
                      eventRow("tempos", tempos, file->tempos, {}, "the song names no tempo; players use 120"), eventRow("metres", metres, file->metres),
                      eventRow("keys", keys, file->keys,
                               report.keyApprox.empty() ? "" : std::to_string(report.keyApprox.size()) + " keys have the nearest signature and their exact name as text",
                               "the song names no key"),
                      eventRow("sections", song.sections.size(), file->sections, song.sections.empty() ? "" : "only the name and the first bar are written"),
                      eventRow("chords", song.chords.size(), 0, {}, "the files of an archive have no chord names"),
                      eventRow("sounds", sounds, file->sounds, file->sounds == sounds ? "" : "a sound that the song does not choose, or that another replaces at the start, is not written"),
                      eventRow("controllers", controls, file->controllers, tuned ? "pitch bends for the tuning are added" : ""),
                      eventRow("motifs", song.motifs.size(), 0), eventRow("locks", locks, 0), eventRow("mute_solo", silent, 0, {}, muted)}));
    out.push(fileRow(notesName,
                     {eventRow("title", 1, 0), eventRow("parts", parts, list.parts), eventRow("part_roles", parts, 0),
                      eventRow("notes", notes, list.notes.size(), noteChange), eventRow("note_numbers", notes, 0), eventRow("release_speeds", released, 0),
                      eventRow("articulations", articulated, 0, {}, shapeOnly), eventRow("tempos", tempos, list.tempos), eventRow("metres", metres, 0),
                      eventRow("keys", keys, 0), eventRow("sections", song.sections.size(), 0), eventRow("chords", song.chords.size(), 0),
                      eventRow("sounds", sounds, list.sounds, programs ? "only the first sound of each part is written" : ""), eventRow("controllers", controls, 0),
                      eventRow("motifs", song.motifs.size(), 0), eventRow("locks", locks, 0), eventRow("mute_solo", silent, 0, {}, muted)}));
    return out;
}

Result<Json> checkArchive(const std::string& archive, const std::string& scratch, const StoreOpener& open) {
    using R = Result<Json>;
    std::error_code ec;
    const fs::path root = pathFromUtf8(scratch);
    if (fs::exists(root, ec) || !fs::create_directory(root, ec) || ec) return R::fail("ws.archive.scratch", "the temporary folder for the check cannot be created");
    struct Cleanup {
        fs::path folder;
        ~Cleanup() {
            std::error_code e;
            fs::remove_all(folder, e);
        }
    } cleanup{root};

    // The refusals: directory, list of contents, every checksum, the song data.
    auto whole = sha256File(archive);
    if (!whole.ok()) return R::fail("ws.archive.io", "the archive cannot be read");
    auto entries = validateArchiveEntries(archive);
    if (!entries.ok()) return entries.error();
    if (auto manifest = readArchiveManifest(archive, entries.value()); !manifest.ok()) return manifest.error();
    auto inspected = inspectArchive(archive, pathToUtf8(root / "x"), open);
    if (!inspected.ok()) return inspected.error();
    const ArchiveManifest& manifest = inspected->manifest;
    auto renders = readArchiveRenders(archive);
    if (!renders.ok()) return renders.error();
    Json index;
    if (!renders->empty()) {
        const std::string* indexText = renders->find(kArchiveRenderIndexEntry);
        auto j = indexText ? Json::parse(*indexText) : R::fail("ws.archive.entries", "the archive has take files without their index");
        if (!j.ok()) return j.error();
        index = j.value();
        if (auto s = sameFormat(index, kArchiveRenderIndexEntry, kArchiveRenderIndexSchema); !s.ok()) return s.error();
    }

    Json problems = Json::array(), takes = Json::array(), replays = Json::array();
    std::vector<BranchRecord> branches;
    std::vector<std::string> withoutCopy;  // MG-4921
    std::map<std::string, std::string> music;  // version -> checksum of its music
    {
        // The archive's own database, through a private copy when it is of an earlier version.
        auto kept = openBackupCopy(pathToUtf8(pathFromUtf8(inspected->backupDirectory) / kBackupDatabaseFile), open);
        if (!kept.ok()) return kept.error();
        auto reader = kept->store->read();
        if (!reader.ok()) return reader.error();
        auto list = reader.value()->branches();
        if (!list.ok()) return list.error();
        for (const BranchRecord& b : list.value())
            if (b.head) branches.push_back(b);
        for (const BranchRecord& b : branches) {
            auto song = keptSong(*reader.value(), *b.head);
            if (!song.ok()) return song.error();
            auto take = checkTake(b, song->song, renders.value(), index, manifest, problems);
            if (!take.ok()) return take.error();
            if (!renders->empty() && !take.value()["readable_without_program"].asBool()) withoutCopy.push_back(b.name);
            takes.push(take.value());
        }
        auto stock = reader.value()->inventory();
        if (!stock.ok()) return stock.error();
        for (const RevisionId& id : stock->revisions) {
            auto song = keptSong(*reader.value(), id);
            if (!song.ok()) return song.error();
            music[id.str()] = sha256Hex(song->bytes);
        }
    }

    // Restore as a person would, compare every version and make the planned ones again.
    auto restored = restoreBackupAsNewWorkspace(inspected->backupDirectory, pathToUtf8(root / "restored"), "song.db", open);
    if (!restored.ok()) return restored.error();
    std::size_t same = 0;
    {
        auto store = open(pathToUtf8(root / "restored" / "song.db"), false);
        if (!store.ok()) return store.error();
        {
            auto reader = store.value()->read();
            if (!reader.ok()) return reader.error();
            for (const auto& [rev, checksum] : music) {
                const auto song = keptSong(*reader.value(), RevisionId::parse(rev).value());
                if (!song.ok()) problems.push(problem("version.missing", {}, {}, {}, "the restored copy does not have the version " + rev));
                else if (sha256Hex(song->bytes) != checksum) problems.push(problem("version.music", {}, {}, {}, "the restored version " + rev + " has other music"));
                else ++same;
            }
        }
        auto service = WorkspaceService::open(*store.value());
        if (!service.ok()) return service.error();
        for (const BranchRecord& b : branches) {
            auto replay = replayHistory(service.value(), b.name);
            if (!replay.ok()) {
                problems.push(problem("replay.stopped", b.name, {}, {}, replay.error().message));
                continue;
            }
            std::map<std::string, std::int64_t> states;
            for (const auto& v : replay->versions) ++states[v.state];
            Json j = Json::object();
            j["branch"] = b.name;
            for (const char* state : {"reproduced", "differs", "failed", "not_replayable"}) j[state] = states[state];
            j["first_difference"] = historyReplayJson(replay.value(), thisToolchain())["first_difference"];
            replays.push(j);
        }
    }

    const Json& origin = manifest.writtenBy;
    const bool originKnown = origin["system"].isString();
    Json versions = Json::object();
    versions["compared"] = static_cast<std::int64_t>(music.size());
    versions["same"] = static_cast<std::int64_t>(same);
    Json unknown = Json::array();
    unknown.push("a pass on another computer: this check ran on one computer, and another system does not prove another computer");
    unknown.push("how the song sounds: the files hold notes, not audio");
    if (!originKnown) unknown.push("where the archive was written: it records no origin");
    if (renders->empty()) unknown.push("that the song can be read without this program: the archive has no plain files");
    if (!withoutCopy.empty()) unknown.push("that these branches can be read without this program: " + branchNamesText(withoutCopy));
    Json out = Json::object();
    out["schema"] = kArchiveCheckSchema;
    out["ok"] = problems.size() == 0;
    out["archive_id"] = manifest.archiveId;
    out["sha256"] = whole.value().first;
    out["written_by"] = origin;
    out["checked_by"] = archiveOrigin();
    out["other_system"] = originKnown ? Json(origin["system"].asString() != systemName()) : Json();
    out["takes"] = takes;
    if (!withoutCopy.empty()) {  // MG-4921: not in the archive as plain files; the song itself is whole
        Json names = Json::array();
        for (const auto& name : withoutCopy) names.push(Json(name));
        out["without_readable_copy"] = names;
    }
    out["versions"] = versions;
    out["restored"] = true;
    out["replay"] = replays;
    out["problems"] = problems;
    out["not_established"] = unknown;
    return out;
}

}  // namespace mg::ws
