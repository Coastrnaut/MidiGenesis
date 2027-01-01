// MG-2204: `studio album cue-sheet` and `studio album transition` (studio family mg.studio.cli/1).
//   studio album cue-sheet --out DIR [--gap S | --gaps S1,S2,...] [--album TOKEN] [--overwrite]
//   studio album transition --from N --out DIR [--tail S] [--head S] [--gap S] [--wav] [--album TOKEN] [--overwrite]
// The cue sheet lists every song of the album in album order with its start time, length (latest note end) and the gap
// after it; the transition preview is the end of song N, the gap and the start of song N+1 as one MIDI file (and with
// --wav as the built-in sounds). Both read the song versions `studio album export` writes, change nothing in the
// workspace and write an export manifest (the schema of `album export`: no time, no path). Offline: no provider, no
// network, no process launch. Contract: specs/2204-mg-2204-rs-001-residual-no-cue-sheet-or-transition-preview-in-src-gi/
// contracts/studio-album-cues.md. Qt-free.
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/composer/album_cues.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/store.h"

namespace mg::studio {

namespace fs = std::filesystem;

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

std::string str(const Json& p, const char* key) { return p[key].isString() ? p[key].asString() : std::string(); }

// The --out folder: must exist; never inside the project (as `album export`).
Result<fs::path> outFolder(Invocation& inv) {
    const std::string out = str(inv.params, "out");
    if (out.empty()) return Result<fs::path>::fail("studio.usage.out", "give the output folder: --out DIR");
    const fs::path dir = pathFromUtf8(out);
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return Result<fs::path>::fail("studio.io.output", "the output folder does not exist; create it first");
    if (!inv.projectDir.empty())
        if (const auto place = mg::compareInside(dir, pathFromUtf8(inv.projectDir), mg::CaseRule::Exact); place != mg::SameFile::No)
            return Result<fs::path>::fail("studio.output.inside_project",
                                          mg::placeText(place, dir, "outputs are copies and are never written inside the project directory; choose a folder outside it"));
    return dir;
}

// A seconds option: absent -> fallback; otherwise S with at most three decimals. `code` names the refusal.
Result<std::int64_t> secondsParam(const Invocation& inv, const char* key, std::int64_t fallback, const char* code) {
    const std::string text = str(inv.params, key);
    if (text.empty()) return fallback;
    auto ms = album::parseSecondsMs(text);
    if (!ms) return Result<std::int64_t>::fail(code, std::string("--") + key + " is a number of seconds with at most three decimals, e.g. 2 or 1.5");
    return *ms;
}

struct Inputs {
    ws::AlbumRevision rev;
    std::vector<album::ExportTrackInput> tracks;
};
Result<Inputs> albumInputs(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto rev = albumcmd::chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Inputs>(rev.error());
    auto in = albums.exportInputs(rev->album);
    if (!in.ok()) return Result<Inputs>(in.error());
    return Inputs{std::move(rev).take(), std::move(in).take()};
}

struct OutFile {
    std::string name, bytes;
};
// Refuses before writing anything when a target exists without --overwrite; then writes the files and the manifest.
Result<Json> writeAll(Invocation& inv, const fs::path& dir, const std::vector<OutFile>& files, const std::string& manifestName, Json manifest) {
    std::vector<std::string> names{manifestName};
    for (const auto& f : files) names.push_back(f.name);
    if (!inv.params["overwrite"].asBool()) {
        std::error_code ec;
        for (const auto& n : names)
            if (fs::exists(dir / pathFromUtf8(n), ec))
                return Result<Json>::fail("studio.output.exists", "the output '" + n + "' already exists and was not changed; pass --overwrite to replace it");
    }
    Json list = Json::array();
    for (const auto& f : files) {  // already in name order
        auto w = inv.writeOutput(pathToUtf8(dir / pathFromUtf8(f.name)), f.bytes, "album");
        if (!w.ok()) return w;
        Json e = Json::object();
        e["name"] = f.name;
        e["bytes"] = static_cast<std::uint64_t>(f.bytes.size());
        e["sha256"] = sha256Hex(f.bytes);
        list.push(e);
    }
    manifest["schema"] = exportManifestSchema();
    manifest["engine_version"] = std::string(ws::kEngineVersion);
    manifest["files"] = list;
    manifest["reproducible"] = true;
    const std::string bytes = manifest.dump(1) + "\n";
    auto w = inv.writeOutput(pathToUtf8(dir / pathFromUtf8(manifestName)), bytes, "json");
    if (!w.ok()) return w;
    Json j = Json::object();
    j["files"] = list;
    Json m = Json::object();
    m["name"] = manifestName;
    m["bytes"] = static_cast<std::uint64_t>(bytes.size());
    m["sha256"] = sha256Hex(bytes);
    j["manifest"] = m;
    return j;
}

Result<Json> cmdAlbumCueSheet(Invocation& inv) {
    auto dir = outFolder(inv);
    if (!dir.ok()) return Result<Json>(dir.error());
    album::CueOptions opt;
    const std::string gaps = str(inv.params, "gaps");
    if (!gaps.empty() && inv.params["gap"].isString())
        return Result<Json>::fail("studio.usage.gap", "give --gap S or --gaps LIST, not both");
    auto gap = secondsParam(inv, "gap", album::kDefaultGapMs, "studio.usage.gap");
    if (!gap.ok()) return Result<Json>(gap.error());
    opt.gapMs = gap.value();
    if (!gaps.empty()) {
        std::vector<std::int64_t> list;
        std::size_t pos = 0;
        while (true) {
            const std::size_t comma = gaps.find(',', pos);
            const std::string item = gaps.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
            auto ms = album::parseSecondsMs(item);
            if (!ms) return Result<Json>::fail("studio.usage.gap", "--gaps is a comma-separated list of seconds, e.g. 2,3.5,0; '" + item + "' is not one");
            list.push_back(*ms);
            if (comma == std::string::npos) break;
            pos = comma + 1;
        }
        opt.gapsMs = std::move(list);
    }
    auto in = albumInputs(inv);
    if (!in.ok()) return Result<Json>(in.error());
    std::vector<const Composition*> scores;
    std::vector<std::string> revisions;
    for (const auto& t : in->tracks) {
        scores.push_back(t.score ? &*t.score : nullptr);
        revisions.push_back(t.revision);
    }
    auto sheet = album::cueSheet(in->rev.album, scores, revisions, opt);
    if (!sheet.ok()) return Result<Json>(sheet.error());
    Json sheetJ = album::cueSheetJson(sheet.value());
    sheetJ["album"] = albumcmd::revisionJson(in->rev);
    const std::vector<OutFile> files = {{"album.cues.csv", album::cueSheetCsv(sheet.value())}, {"album.cues.json", sheetJ.dump(1) + "\n"}};
    Json manifest = Json::object();
    manifest["format"] = "album-cue-sheet";
    manifest["album"] = albumcmd::revisionJson(in->rev);
    auto w = writeAll(inv, dir.value(), files, "album.cues.manifest.json", manifest);
    if (!w.ok()) return w;
    Json j = Json::object();
    j["outcome"] = "exported";
    j["album"] = albumcmd::revisionJson(in->rev);
    j["cue_sheet"] = sheetJ;
    j["files"] = w.value()["files"];
    j["manifest"] = w.value()["manifest"];
    j["engine_version"] = std::string(ws::kEngineVersion);
    j["written"] = !inv.dryRun;
    return j;
}

Json songJson(const album::Track& t, std::size_t position, const std::string& revision) {
    Json j = Json::object();
    j["position"] = static_cast<std::uint64_t>(position);
    j["id"] = t.id;
    j["title"] = t.title;
    j["song_revision"] = revision;
    return j;
}

std::string two(std::size_t n) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%02u", static_cast<unsigned>(n));
    return buf;
}

Result<Json> cmdAlbumTransition(Invocation& inv) {
    auto dir = outFolder(inv);
    if (!dir.ok()) return Result<Json>(dir.error());
    const std::string fromText = str(inv.params, "from");
    if (fromText.empty()) return Result<Json>::fail("studio.usage.from", "give the song the transition starts from: --from N (its album position)");
    album::TransitionOptions opt;
    auto tail = secondsParam(inv, "tail", album::kDefaultWindowMs, "studio.usage.window");
    if (!tail.ok()) return Result<Json>(tail.error());
    auto head = secondsParam(inv, "head", album::kDefaultWindowMs, "studio.usage.window");
    if (!head.ok()) return Result<Json>(head.error());
    auto gap = secondsParam(inv, "gap", album::kDefaultGapMs, "studio.usage.gap");
    if (!gap.ok()) return Result<Json>(gap.error());
    opt.tailMs = tail.value();
    opt.headMs = head.value();
    opt.gapMs = gap.value();
    auto in = albumInputs(inv);
    if (!in.ok()) return Result<Json>(in.error());
    const auto& tracks = in->rev.album.tracks;
    std::size_t from = 0;
    const bool digits = fromText.size() <= 3 && std::all_of(fromText.begin(), fromText.end(), [](char c) { return c >= '0' && c <= '9'; });
    if (digits) from = static_cast<std::size_t>(std::stoul(fromText));
    if (!digits || from < 1 || from + 1 > tracks.size())
        return Result<Json>::fail("studio.usage.from", "--from must be the album position of a song that has a next song: 1 to " +
                                                           std::to_string(tracks.size() > 1 ? tracks.size() - 1 : 0) + " for this album");
    for (std::size_t k : {from - 1, from})
        if (k >= in->tracks.size() || !in->tracks[k].score)
            return Result<Json>::fail("ws.album.cue_track", "track " + std::to_string(k + 1) + " '" + tracks[k].id + "' has no song yet; add its song first");
    opt.fromLabel = std::to_string(from);
    opt.toLabel = std::to_string(from + 1);
    auto preview = album::transitionPreview(*in->tracks[from - 1].score, *in->tracks[from].score, opt);
    if (!preview.ok()) return Result<Json>(preview.error());
    Json report = album::transitionJson(preview.value(), opt.gapMs);
    {
        Json f = songJson(tracks[from - 1], from, in->tracks[from - 1].revision);
        Json t = songJson(tracks[from], from + 1, in->tracks[from].revision);
        for (const char* k : {"window_seconds", "start_bpm", "notes"}) {
            f[k] = report["from"][k];
            t[k] = report["to"][k];
        }
        report["from"] = f;
        report["to"] = t;
    }
    report["album"] = albumcmd::revisionJson(in->rev);
    const std::string stem = "transition-" + two(from) + "-" + two(from + 1);
    std::vector<OutFile> files;
    files.push_back({stem + ".json", report.dump(1) + "\n"});
    {
        const auto smf = midi::writeSmf(midi::compositionToSmf(preview->song, midi::SmfExportVersion::V3));
        files.push_back({stem + ".mid", std::string(smf.begin(), smf.end())});
    }
    if (inv.params["wav"].asBool()) {
        auto sound = audio::render(preview->song);
        if (!sound.ok()) return Result<Json>::fail("studio.export.wav", "[" + sound.error().code + "] " + sound.error().message);
        const auto wav = audio::encodeWav16(sound.value());
        files.push_back({stem + ".wav", std::string(wav.begin(), wav.end())});
    }
    Json manifest = Json::object();
    manifest["format"] = "album-transition";
    manifest["album"] = albumcmd::revisionJson(in->rev);
    auto w = writeAll(inv, dir.value(), files, stem + ".manifest.json", manifest);
    if (!w.ok()) return w;
    Json j = Json::object();
    j["outcome"] = "exported";
    j["album"] = albumcmd::revisionJson(in->rev);
    j["transition"] = report;
    j["files"] = w.value()["files"];
    j["manifest"] = w.value()["manifest"];
    j["engine_version"] = std::string(ws::kEngineVersion);
    j["written"] = !inv.dryRun;
    return j;
}

constexpr const char* kResultSchema = R"js({"type": "object", "required": ["outcome", "album", "@KEY@", "files", "manifest", "engine_version", "written"], "properties": {
    "outcome": {"type": "string", "enum": ["exported"]}, "album": {"type": "object"}, "@KEY@": {"type": "object", "description": "@DESC@"},
    "files": {"type": "array", "items": {"type": "object", "required": ["name", "bytes", "sha256"], "properties": @FILE@}},
    "manifest": {"type": "object", "required": ["name", "bytes", "sha256"], "properties": @FILE@}, "engine_version": {"type": "string"}, "written": {"type": "boolean"}}})js";

std::string resultSchema(const std::string& key, const std::string& desc) {
    std::string s = kResultSchema;
    for (const auto& [from, to] : {std::pair<std::string, std::string>{"@KEY@", key}, {"@DESC@", desc},
                                   {"@FILE@", R"js({"name": {"type": "string"}, "bytes": {"type": "integer"}, "sha256": {"type": "string"}})js"}})
        for (std::size_t p = s.find(from); p != std::string::npos; p = s.find(from, p + to.size())) s.replace(p, from.size(), to);
    return s;
}

CommandRow cueRow() {
    CommandRow r{"album cue-sheet",
                 "the album's cue sheet: every song in album order with start time, length (latest note end) and the gap after it, as album.cues.json and album.cues.csv plus a manifest (--out DIR [--gap S | --gaps LIST])",
                 nullptr, true, {0, 1, 2, 3, 4, 5, 6, 7}, cmdAlbumCueSheet};
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": ["out"], "properties": {
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "existing output folder outside the project"},
        "gap": {"type": "string", "minLength": 1, "maxLength": 12, "description": "seconds of silence after every song but the last, 0 to 600 (default 2)"},
        "gaps": {"type": "string", "minLength": 1, "maxLength": 300, "description": "one gap per transition, comma-separated seconds (not with gap)"},
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"},
        "overwrite": {"type": "boolean"}}})js");
    c.output = schemaOf(resultSchema("cue_sheet", "mg.album.cue_sheet/1: rows (position, id, title, song_revision, start, start_seconds, length_seconds, gap_seconds), gap_rule, total").c_str());
    c.outcomes = {"exported"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "cue-sheet", "--project", "{project}", "--out", "{outdir}", "--json"}, 7,
                   "without an album there is no cue sheet"}};
    r.catalog = std::move(c);
    return r;
}

CommandRow transitionRow() {
    CommandRow r{"album transition",
                 "preview the transition from song N to song N+1: its last seconds, the gap and the next song's first seconds as one MIDI file (--wav: also the built-in sounds) plus a report and a manifest (--from N --out DIR [--tail S] [--head S] [--gap S])",
                 nullptr, true, {0, 1, 2, 3, 4, 5, 6, 7}, cmdAlbumTransition};
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": ["from", "out"], "properties": {
        "from": {"type": "string", "minLength": 1, "maxLength": 3, "pattern": "^[0-9]+$", "description": "album position of the first song (1 to tracks - 1)"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "existing output folder outside the project"},
        "tail": {"type": "string", "minLength": 1, "maxLength": 12, "description": "seconds taken from the end of song N, above 0 and at most 600 (default 15)"},
        "head": {"type": "string", "minLength": 1, "maxLength": 12, "description": "seconds taken from the start of song N+1, above 0 and at most 600 (default 15)"},
        "gap": {"type": "string", "minLength": 1, "maxLength": 12, "description": "seconds of silence between them, 0 to 600 (default 2)"},
        "wav": {"type": "boolean", "description": "also render the preview with the built-in sounds as a WAV file"},
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"},
        "overwrite": {"type": "boolean"}}})js");
    c.output = schemaOf(resultSchema("transition", "mg.album.transition/1: from and to (position, id, title, song_revision, window_seconds, start_bpm, notes), gap_seconds, second_part_starts_at, channels").c_str());
    c.outcomes = {"exported"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "transition", "--project", "{project}", "--from", "1", "--out", "{outdir}", "--json"}, 7,
                   "without an album there is no transition"}};
    r.catalog = std::move(c);
    r.flags = {"wav"};
    return r;
}

}  // namespace

void addAlbumCueCommands(Registry& r) {
    r.add(cueRow());
    r.add(transitionRow());
}

}  // namespace mg::studio
