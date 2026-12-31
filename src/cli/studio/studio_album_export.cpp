// MG-691 (R6-069): album, export, analyze and metrics commands on workspace revisions (studio family mg.studio.cli/1).
//   studio export --format mid|musicxml|mgproj|archive|package|production|wav [--revision ID | --branch B] --out DIR
//   studio analyze [--all] [--seeds LIST] [--mgl FILE]      studio metrics [--seeds LIST] [--mgl FILE]
//   studio album create|add-track|order|check|export|lanes|export-lanes        (persistent project only)
// Every export calls the mg_core function the studio calls for the same revision (byte-identical outputs) and writes an
// export manifest (mg.studio.export_manifest/1: revision, content hash, engine version, files; no time, no path).
// Analyze and metrics read only the one registry report engine (midigenesis/analysis/registry_report.h); every value is
// "diagnostic, not quality" and an unknown value is null, never 0. Album commands use the workspace album store
// (ws::AlbumService) as the person. Offline: no provider, no network, no process launch. Contract:
// docs/lab/engineering/rounds/round6/contracts/album-export-analyze.md. Qt-free.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <tuple>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/workspace/private_present.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/key_text.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/analysis/groove_baseline.h"
#include "midigenesis/analysis/lead_repetition.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/analysis/theme_check.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_slots.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/written_folder.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/export_take.h"
#include "midigenesis/export/lane_export.h"
#include "midigenesis/export/package.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/occurrences.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/plan_marks.h"
#include "midigenesis/midi/song_marks.h"
#include "midigenesis/workspace/ai_provenance.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_estimate.h"
#include "midigenesis/workspace/rescue_note.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/history_replay.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/lineage_check.h"
#include "midigenesis/workspace/merge_action.h"

namespace mg::studio {

// MG-891: defined in studio_analyze_seams.cpp, the one analysis-only source that names the seam report (external
// linkage, so it is declared outside the anonymous namespace below).
Json analyzeSeamsBlock(const Composition& score);

namespace fs = std::filesystem;

namespace {

inline constexpr const char* kExportManifestSchema = "mg.studio.export_manifest/1";
inline constexpr const char* kAnalyzeSchema = "mg.studio.analyze/1";
inline constexpr const char* kMetricsSchema = "mg.studio.metrics/1";
inline constexpr const char* kSmfRoundtripSchema = "mg.studio.smf_roundtrip_metrics/1";  // MG-1871
inline constexpr const char* kSongStem = "song";
inline constexpr const char* kPhraseLineageName = "song.phrase_lineage.json";  // MG-3048
constexpr std::size_t kMaxSeeds = 100;
constexpr std::size_t kMaxAlbumFileBytes = 64u * 1024u;
constexpr std::size_t kMaxReadBackBytes = 1024u * 1024u * 1024u;

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

std::string str(const Json& p, const char* key) { return p[key].isString() ? p[key].asString() : std::string(); }

// ---------------- revision addressing ----------------
Result<ws::Snapshot> addressed(Invocation& inv) {
    const Json& rev = inv.params["revision"];
    if (rev.isString() && inv.params["branch"].isString())
        return Result<ws::Snapshot>::fail("studio.usage.snapshot", "give either --branch or --revision, not both");
    auto snap = rev.isString() ? inv.service.snapshotAt(rev.asString()) : inv.service.snapshot(inv.branch());
    if (!snap.ok() && snap.error().code.rfind("ws.id.", 0) == 0)  // a malformed id is a usage error, not I/O
        return Result<ws::Snapshot>::fail("studio.usage.revision", "--revision is not a revision id: " + snap.error().message);
    if (snap.ok())  // MG-4340: an older version or a draft goes out with the present marks
        snap->envelope.score = ws::withPresentPrivateMarks(std::move(snap->envelope.score), inv.service.presentPrivateMarks().marks);
    return snap;
}

Json revisionJson(const ws::Snapshot& s) {
    Json j = Json::object();
    j["id"] = s.revision.id.str();
    j["token"] = s.token.str();
    j["branch"] = s.branch.name;
    j["content_hash"] = s.revision.envelopeHash;
    j["score_hash"] = s.revision.scoreHash;
    j["plan_state"] = std::string(ws::planStateName(s.envelope.planState));
    return j;
}

// ---------------- output helpers ----------------
// The --out folder: must exist; never inside the project.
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

// Refuses when any planned name exists and --overwrite is not given (nothing is written then).
Status checkTargets(Invocation& inv, const fs::path& dir, const std::vector<std::string>& names) {
    for (const auto& n : names)
        if (auto kept = inv.keepInputs({pathToUtf8(dir / pathFromUtf8(n))}); !kept.ok()) return kept;  // MG-4917
    if (inv.params["overwrite"].asBool()) return okStatus();
    std::error_code ec;
    for (const auto& n : names)
        if (fs::exists(dir / pathFromUtf8(n), ec))
            return Status::fail("studio.output.exists", "the output '" + n + "' already exists and was not changed; pass --overwrite to replace it");
    return okStatus();
}

Json fileEntry(const std::string& name, std::optional<std::uint64_t> bytes, std::optional<std::string> sha) {
    Json f = Json::object();
    f["name"] = name;
    f["bytes"] = bytes ? Json(*bytes) : Json();
    f["sha256"] = sha ? Json(*sha) : Json();
    return f;
}

Json sortedFiles(std::vector<Json> files) {
    std::sort(files.begin(), files.end(), [](const Json& a, const Json& b) { return a["name"].asString() < b["name"].asString(); });
    Json arr = Json::array();
    for (auto& f : files) arr.push(std::move(f));
    return arr;
}

// ---------------- export manifest ----------------
// The manifest file beside an export, and the hash of the one that was there before the export wrote anything (MG-1282).
struct ManifestPlace {
    fs::path dir;
    std::string name;
    std::string oldSha;  // "" when there was none, or it could not be read
    fs::path path() const { return dir / pathFromUtf8(name); }
};

std::string fileSha(const fs::path& p) {
    auto bytes = readText(pathToUtf8(p), kMaxReadBackBytes);
    return bytes.ok() ? sha256Hex(bytes.value()) : std::string();
}

// Called before the first write. Only an --overwrite run can replace the files an old manifest describes.
ManifestPlace manifestPlace(const Invocation& inv, const fs::path& dir, const std::string& name) {
    ManifestPlace m{dir, name, {}};
    std::error_code ec;
    if (!inv.dryRun && inv.params["overwrite"].asBool() && fs::is_regular_file(m.path(), ec)) m.oldSha = fileSha(m.path());
    return m;
}

// Why a save failed, without the folder and without "original preserved": the exported files were replaced (FR-013).
std::string saveReason(const Error& e, const std::string& name) {
    if (e.code == "io.open") return "cannot create a temporary file for '" + name + "'";
    if (e.code == "io.write") return "'" + name + "' could not be written";
    return e.message;  // the replace step: no path, the system's reason
}

// MG-1282 (FR-008, FR-012): `what` is in place but its manifest was not saved. An old manifest describes files that were
// replaced, so it is removed now (never before the replace), and only if it is still the one found before the export.
Result<Json> manifestNotSaved(const ManifestPlace& place, const std::string& what, const std::string& code, const std::string& reason) {
    std::string message = "the " + what + " was written but its manifest was not";
    std::error_code ec;
    if (fs::is_regular_file(place.path(), ec)) {
        if (place.oldSha.empty() || fileSha(place.path()) != place.oldSha)
            message += "; '" + place.name + "' is not known to be the old manifest and was left in place";
        else if (fs::remove(place.path(), ec))
            message += "; the old manifest was removed";
        else
            message += "; the old manifest '" + place.name + "' could not be removed and does not describe the new files";
    }
    return Result<Json>::fail(code, message + " (" + reason + ")");
}

// Writes the manifest (sorted keys, trailing newline) through Invocation::writeOutput; returns its file entry. `what`
// names the exported files, which are in place by now.
Result<Json> writeManifest(Invocation& inv, const ManifestPlace& place, const std::string& what, Json manifest) {
    manifest["schema"] = kExportManifestSchema;
    manifest["engine_version"] = std::string(ws::kEngineVersion);
    const std::string bytes = manifest.dump(1) + "\n";
    OutputSave save;
    if (inv.host) save.failAt = inv.host->exportFaults.manifestSave;
    auto w = inv.writeOutput(pathToUtf8(place.path()), bytes, "json", &save);
    if (w.ok()) return fileEntry(place.name, static_cast<std::uint64_t>(bytes.size()), w.value()["sha256"].asString());
    if (inv.dryRun) return w;
    const std::string reason = save.cause ? saveReason(*save.cause, place.name) : w.error().message;
    return manifestNotSaved(place, what, w.error().code, reason);
}

// MG-4478: with --overwrite, an album file a person changed since the last export (its SHA-256 is not the one the old
// export manifest lists, it is not listed, there is no readable manifest, or it is not a plain file) is never replaced
// unless they name it in --replace-changed. The rule is MG-4915's, limited to the names this export writes, so the
// folder's other files (a DAW's own) are neither read nor named. A dry run refuses the same way.
Status keepChangedAlbumFiles(const Invocation& inv, const fs::path& dir, const std::string& manifestName,
                             const std::vector<std::string>& names) {
    if (!inv.params["overwrite"].asBool()) return okStatus();
    std::map<std::string, std::string> listed;
    if (auto text = readText(pathToUtf8(dir / pathFromUtf8(manifestName)), kMaxReadBackBytes); text.ok()) {
        if (auto m = Json::parse(text.value()); m.ok() && m.value()["files"].isArray())
            for (const auto& e : m.value()["files"].asArray())
                if (e["name"].isString() && e["sha256"].isString()) listed[e["name"].asString()] = e["sha256"].asString();
    }
    std::set<std::string> named;
    const std::string given = str(inv.params, "replace_changed");
    for (std::size_t start = 0; start <= given.size();) {
        const std::size_t comma = std::min(given.find(',', start), given.size());
        std::string n = given.substr(start, comma - start);
        while (!n.empty() && n.front() == ' ') n.erase(n.begin());
        while (!n.empty() && n.back() == ' ') n.pop_back();
        if (!n.empty()) named.insert(n);
        start = comma + 1;
    }
    const std::set<std::string> planned(names.begin(), names.end());
    bool unreadable = false;
    std::set<std::string> differs;
    for (const auto& r : mg::notAsWritten(dir, listed, {manifestName}, false)) {
        if (r.name == ".") unreadable = true;
        else if (planned.count(r.name) && r.name != manifestName) differs.insert(r.name);
    }
    // Outside reading finding 3: on a drive that ignores letter case, a file saved under other case ("01-Ignition.MID") is the
    // file this export would replace. It was not written under that spelling, so it counts as changed (file identity).
    std::set<std::string> otherCase;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
        const std::string actual = pathToUtf8(it->path().filename());
        if (planned.count(actual)) continue;
        for (const auto& n : names) {
            std::error_code eq;
            if (fs::equivalent(it->path(), dir / pathFromUtf8(n), eq) && !eq) otherCase.insert(n);
        }
    }
    if (ec) unreadable = true;
    std::vector<std::string> changed;
    for (const auto& n : names) {
        if (n == manifestName || named.count(n)) continue;
        const fs::path p = dir / pathFromUtf8(n);
        const bool present = fs::exists(fs::symlink_status(p, ec));
        if (!present) continue;
        if (differs.count(n) || otherCase.count(n) || unreadable || !listed.count(n)) changed.push_back(n);
    }
    if (changed.empty()) return okStatus();
    std::sort(changed.begin(), changed.end());
    std::string list;
    for (std::size_t i = 0; i < changed.size() && i < 3; ++i) list += (i ? ", '" : "'") + changed[i] + "'";
    if (changed.size() > 3) list += " and " + std::to_string(changed.size() - 3) + " more";
    // Owner wording (MG-4478).
    if (changed.size() == 1)
        return Status::fail("studio.output.exists", list + " changed since the last export and was kept; nothing was written. "
                                                    "Name it with --replace-changed to replace it");
    return Status::fail("studio.output.exists", list + " changed since the last export and were kept; nothing was written. "
                                                "Name them with --replace-changed to replace them");
}

// ---------------- studio export ----------------
const std::vector<std::string>& exportFormats() {
    static const std::vector<std::string> f = {"archive", "mgproj", "mid", "musicxml", "package", "production", "wav"};
    return f;
}

Result<Json> cmdExport(Invocation& inv) {
    const std::string format = str(inv.params, "format");
    if (std::find(exportFormats().begin(), exportFormats().end(), format) == exportFormats().end())
        return Result<Json>::fail("studio.usage.format", "give --format mid, musicxml, mgproj, archive, package, production or wav");
    // MG-893: the studio window's bundle option (BundleOptions.originalityScreen); it only means something for the bundle.
    const bool originalityScreen = inv.params["originality_screen"].isBool() && inv.params["originality_screen"].asBool();
    if (originalityScreen && format != "package")
        return Result<Json>::fail("studio.usage.originality_screen", "--originality-screen is valid only with --format package");
    // MG-2304 FR-003, MG-2417 FR-002: what the bundle's screen compares and records, chosen as with studio screen.
    analysis::ScreenOptions screenChoice;
    std::vector<analysis::ScreenSource> screenSources;
    for (const char* k : {"references", "tracks", "features", "record_reference_set"})
        if (!originalityScreen && inv.params.contains(k))
            return Result<Json>::fail("studio.usage.originality_screen", "--references, --tracks, --features and --record-reference-set belong to --originality-screen");
    if (originalityScreen) {
        if (auto s = readScreenChoice(inv.params, screenChoice); !s.ok()) return Result<Json>(s.error());
        if (const std::string refs = str(inv.params, "references"); !refs.empty()) {
            auto loaded = loadScreenReferences(refs);
            if (!loaded.ok()) return Result<Json>(loaded.error());
            screenSources = std::move(loaded).take();
        }
    }
    // MG-1225 (owner decision PG-01: opt-in, off by default): the AI provenance mark for MIDI, MusicXML and the package.
    const bool aiRequested = inv.params["ai_provenance"].isBool() && inv.params["ai_provenance"].asBool();
    if (aiRequested && format != "mid" && format != "musicxml" && format != "package")
        return Result<Json>::fail("studio.usage.ai_provenance", "--ai-provenance is valid only with --format mid, musicxml or package");
    const auto given = [&](const char* name) { return inv.params[name].isBool() && inv.params[name].asBool(); };
    const bool chordSymbols = given("chord_symbols");  // MG-2246
    if (chordSymbols && format != "musicxml" && format != "package")
        return Result<Json>::fail("studio.usage.chord_symbols", "--chord-symbols is valid only with --format musicxml or package");
    const std::string articulations = str(inv.params, "articulations");
    const bool clipsGiven = inv.params["clips"].isString();  // MG-3555
    if (format != "production" && (given("no_program_changes") || !articulations.empty() || clipsGiven))
        return Result<Json>::fail("studio.usage.production_option", "--articulations, --no-program-changes and --clips are valid only with --format production");
    const bool excludeMuted = given("exclude_muted"), songMarks = given("song_marks"), exportReport = given("export_report");
    if (excludeMuted && (format == "mgproj" || format == "archive" || format == "wav"))  // MG-1529
        return Result<Json>::fail("studio.usage.exclude_muted", "--exclude-muted is valid only with --format mid, musicxml, package or production");
    if (songMarks && format != "mid" && format != "package")  // MG-1532
        return Result<Json>::fail("studio.usage.song_marks", "--song-marks is valid only with --format mid or package");
    if (exportReport && format != "mid" && format != "musicxml" && format != "package")
        return Result<Json>::fail("studio.usage.export_report", "--export-report is valid only with --format mid, musicxml or package");
    // MG-2120: the person's licence, written as the copyright of the MIDI files and the rights of the score.
    const bool licenceGiven = inv.params["licence"].isString();
    const std::string licence = str(inv.params, "licence");
    if (licenceGiven && (format != "mid" && format != "musicxml" && format != "package"))
        return Result<Json>::fail("studio.usage.licence", "--licence is valid only with --format mid, musicxml or package");
    if (licenceGiven && (licence.empty() || licence.size() > exporter::kMaxLicenceBytes))
        return Result<Json>::fail("studio.usage.licence", "--licence must be 1 to 256 bytes of text");
    // MG-3048: --phrase TRACK:FROM-TO also writes where that phrase came from.
    const std::string phrase = str(inv.params, "phrase");
    const auto colon = phrase.find(':');
    std::optional<std::pair<int, int>> phraseBars;
    if (inv.params["phrase"].isString()) {
        if (format != "mid" && format != "musicxml" && format != "package")
            return Result<Json>::fail("studio.usage.phrase", "--phrase is valid only with --format mid, musicxml or package");
        const std::string track = phrase.substr(0, colon);
        const auto bars = ws::parseMergeBars(colon == std::string::npos ? std::string() : phrase.substr(colon + 1));
        if (!bars.ok() || track.empty() || track.size() > 9 || track.find_first_not_of("0123456789") != std::string::npos)
            return Result<Json>::fail("studio.usage.phrase", "--phrase is TRACK:FROM-TO, the track's number and its bars, such as 3:5-8");
        phraseBars = bars.value();
    }
    auto dir = outFolder(inv);
    if (!dir.ok()) return Result<Json>(dir.error());
    auto snap = addressed(inv);
    if (!snap.ok()) return Result<Json>(snap.error());
    std::string phraseText;  // the record, made and checked before anything is written
    if (phraseBars) {
        const auto record = phraseRecord(inv, snap.value(), static_cast<StableId>(std::stoull(phrase.substr(0, colon))), phraseBars->first, phraseBars->second);
        if (!record.ok()) return record;
        phraseText = record.value().dump(1) + "\n";
        if (auto s = checkTargets(inv, dir.value(), {kPhraseLineageName}); !s.ok()) return Result<Json>(s.error());
    }
    const Composition& whole = snap->envelope.score;
    std::optional<Composition> audible;  // MG-1529: the song without its muted tracks
    if (excludeMuted && (format == "mid" || format == "musicxml")) {
        auto rest = exporter::withoutMutedTracks(whole);
        if (!rest.ok()) return Result<Json>::fail("studio.export.all_muted", rest.error().message);
        audible = std::move(rest).take();
    }
    const Composition& score = audible ? *audible : whole;
    Json versionOf = Json::object();  // MG-1532: the version an export report speaks about
    versionOf["id"] = snap->revision.id.str();
    versionOf["token"] = snap->token.str();
    // PG-01: a song with no model-written version is never marked (the result says why).
    std::optional<exporter::AiProvenanceMark> aiMark = aiRequested ? ws::aiProvenanceMark(inv.service, snap.value(), orch::approvalAuthorLookup(inv.service)) : std::nullopt;
    if (aiMark) aiMark->licence = licence;  // MG-2120: the mark names the licence when both are written
    const std::string manifestName = std::string(kSongStem) + "." + format + ".manifest.json";
    const ManifestPlace place = manifestPlace(inv, dir.value(), manifestName);
    std::vector<Json> files;
    Json archiveEstimate;  // MG-1629: archive only
    std::vector<ws::HeadWithoutCopy> withoutCopy;  // MG-4921: branches of an archive without readable copies
    Json bundleNotes = Json::array();  // MG-1041 amendment 001: BundleResult::notes of a package; MG-2246: chords left out, rewritten notes
    const auto noteMuted = [&bundleNotes](const exporter::ExportDropReport& report) {  // MG-1529: also without --export-report
        for (const auto& d : report.items)
            if (d.kind == "muted_track") bundleNotes.push("track " + std::to_string(d.track + 1) + " \"" + d.trackName + "\": " + d.detail);
    };
    bool written = !inv.dryRun;
    Json render;  // MG-1725: how the sound file was made; wav only

    if (format == "mid" || format == "musicxml" || format == "mgproj" || format == "wav") {
        std::string bytes;
        std::string ext;
        exporter::ExportDropReport report;  // MG-1532: written with --export-report only
        if (format == "mid") {
            midi::SmfExportReport changes;
            auto file = midi::compositionToSmf(score, midi::SmfExportVersion::V3, &changes);  // the studio's song MIDI (production song file)
            if (songMarks) {
                midi::addSongMarks(score, file);
                midi::addPlanMarks(score, file);  // MG-3923: the sections (energy, tension) and the motifs too (MG-2723 marks)
            }
            report = exporter::makeExportDropReport(nullptr, {{"song.mid", changes}});
            if (aiMark) exporter::addToSmf(*aiMark, file);
            exporter::addLicenceToSmf(licence, file);  // MG-2120: before the mark
            const auto smf = midi::writeSmf(file);
            bytes.assign(smf.begin(), smf.end());
            ext = ".mid";
        } else if (format == "musicxml") {
            auto mx = exporter::toMusicXml(score, aiMark ? &*aiMark : nullptr, {chordSymbols, licence});  // score.musicxml of the studio bundle
            if (!mx.ok()) return Result<Json>::fail("studio.export.musicxml", "[" + mx.error().code + "] " + mx.error().message);
            bytes = mx->xml;
            for (const auto& d : mx->drops)
                if (d.kind == "chord_symbol") bundleNotes.push(d.detail);
            for (const auto& f : exporter::scoreNotation(bytes)) bundleNotes.push("score notation: " + f.text());  // MG-1529
            for (auto& d : mx->drops) d.target = "song.musicxml";
            report = exporter::makeExportDropReport(&mx.value(), {});
            ext = ".musicxml";
        } else if (format == "wav") {  // MG-1725: the built-in sound of this version, not of the newest one
            auto sound = audio::render(score);
            if (!sound.ok()) return Result<Json>::fail("studio.export.wav", "[" + sound.error().code + "] " + sound.error().message);
            const auto wav = audio::encodeWav16(sound.value());
            bytes.assign(wav.begin(), wav.end());
            const auto level = audio::describe(sound.value());
            const bool silent = std::all_of(sound->samples.begin(), sound->samples.end(), [](float x) { return x == 0.0f; });
            render = Json::object();
            render["instrument_set"] = level.instrumentSet;
            render["sample_rate"] = sound->sampleRate;
            render["seconds"] = sound->seconds();
            if (!silent) render["peak_dbfs"] = level.peakDbfs;
            render["clipped_samples"] = static_cast<std::uint64_t>(level.clippedSamples);
            ext = ".wav";
        } else {
            bytes = projectText(score);  // the studio's project save
            if (auto st = checkProjectText(bytes); !st.ok()) return Result<Json>::fail("studio.export.too_large", st.error().message);  // MG-4922
            ext = ".mgproj";
        }
        if (bytes.empty()) return Result<Json>::fail("studio.export.empty", "the realised output is empty; nothing was written");
        const std::string name = std::string(kSongStem) + ext;
        const std::string reportName = name + ".export_report.json";
        std::vector<std::string> targets = {name, manifestName};
        if (exportReport) targets.push_back(reportName);
        if (auto s = checkTargets(inv, dir.value(), targets); !s.ok()) return Result<Json>(s.error());
        if (excludeMuted) exporter::reportMutedTracks(report, whole, name);
        noteMuted(report);
        OutputSave save;
        if (inv.host) save.failAt = inv.host->exportFaults.outputSave;
        auto w = inv.writeOutput(pathToUtf8(dir.value() / pathFromUtf8(name)), bytes, format, &save);
        if (!w.ok()) return w;
        files.push_back(fileEntry(name, static_cast<std::uint64_t>(bytes.size()), w.value()["sha256"].asString()));
        if (exportReport) {
            Json doc = report.toJson();
            doc["revision"] = versionOf;
            // MG-3524: the report names the take of the file written just before it (the MIDI's sha256), so an old
            // report left beside a new MIDI by a cut between the two saves is refused by `studio export verify`.
            if (format == "mid") doc["take_sha256"] = exporter::takeHash(bytes);
            const std::string text = doc.dump(1) + "\n";
            OutputSave reportSave;
            if (inv.host) reportSave.failAt = inv.host->exportFaults.reportSave;
            auto r = inv.writeOutput(pathToUtf8(dir.value() / pathFromUtf8(reportName)), text, "json", &reportSave);
            if (!r.ok()) return manifestNotSaved(place, "export", r.error().code, r.error().message);
            files.push_back(fileEntry(reportName, static_cast<std::uint64_t>(text.size()), r.value()["sha256"].asString()));
        }
    } else if (format == "package") {
        const std::string folder = kSongStem;
        // MG-1041 amendment 002: refused in a dry run too, and --overwrite is no way out.
        if (exporter::existingBundle(pathToUtf8(dir.value()), folder) == exporter::ExistingBundle::Other)
            return Result<Json>::fail("studio.output.exists", "the output '" + folder + "' already exists and is not a song bundle; it was not changed and is never replaced, so choose another folder");
        if (const auto others = exporter::otherFilesInBundle(pathToUtf8(dir.value()), folder); !others.empty())  // MG-4876
            return Result<Json>::fail("studio.output.exists", "the bundle '" + folder + "' also holds files that the export did not make: " + others +
                                                                  "; nothing was changed. Move them out of that folder, or choose another folder");
        if (auto s = checkTargets(inv, dir.value(), {folder, manifestName}); !s.ok()) return Result<Json>(s.error());
        if (inv.dryRun) {
            files.push_back(fileEntry(folder + "/", std::nullopt, std::nullopt));
        } else {
            // The studio's production bundle (MainWindow::exportBundleTo). A workspace revision stores no compose request, so
            // none is recorded (MG-732 research R2). --originality-screen sets the window's screen option (MG-893;
            // without --references: outcome not_screened, as in the window).
            exporter::BundleOptions opt;
            opt.originalityScreen = originalityScreen;
            opt.screenSources = std::move(screenSources);
            opt.screenTracks = screenChoice.tracks;
            opt.screenFeatures = screenChoice.features;
            opt.screenRecordReferenceSet = screenChoice.recordReferenceSet;
            opt.aiProvenance = aiMark;
            opt.recordedPlan = ws::recordedPlanOf(inv.service, snap.value());  // MG-3832
            opt.chordSymbols = chordSymbols;
            opt.licence = licence;  // MG-2120
            opt.excludeMuted = excludeMuted;
            opt.songMarks = songMarks;
            opt.planMarks = songMarks;  // MG-3923: full_composition.mid carries the plan as well
            if (exportReport) opt.revision = versionOf;
            // MG-1041: --overwrite is the person's explicit replace choice (checkTargets already refused without it).
            opt.replace = inv.params["overwrite"].asBool();
            auto b = exporter::exportBundle(score, nullptr, pathToUtf8(dir.value()), folder, opt);
            if (!b.ok()) return Result<Json>::fail("studio.export.package", "[" + b.error().code + "] " + b.error().message);
            for (const auto& n : b->notes) bundleNotes.push(n);
            noteMuted(b->dropReport);
            for (const auto& f : b->notation) bundleNotes.push("score notation: " + f.text());
            for (const auto& rel : b->files) {
                auto bytes = readText(pathToUtf8(dir.value() / pathFromUtf8(folder) / pathFromUtf8(rel)), kMaxReadBackBytes);
                if (!bytes.ok()) return manifestNotSaved(place, "export", "studio.io.output", "cannot read back the written bundle file " + rel);
                files.push_back(fileEntry(folder + "/" + rel, static_cast<std::uint64_t>(bytes->size()), sha256Hex(bytes.value())));
            }
        }
    } else if (format == "production") {  // MG-2246: the folder of `midi-export --name song`
        const std::string folder = kSongStem;
        std::error_code ec;
        if (fs::exists(dir.value() / pathFromUtf8(folder), ec))  // --overwrite is no way out: the folder may hold a DAW's own files
            return Result<Json>::fail("studio.output.exists", "the output '" + folder + "' already exists; it was not changed and is never replaced, so choose another folder");
        if (auto s = checkTargets(inv, dir.value(), {manifestName}); !s.ok()) return Result<Json>(s.error());
        exporter::ProductionOptions opt = exporter::defaultProductionOptions(folder, score.timeMap.ppq());  // MG-1786: the window's default
        opt.excludeMuted = excludeMuted;
        opt.programChanges = !given("no_program_changes");
        if (!articulations.empty()) {
            auto map = exporter::builtinArticulationMap(articulations, score.timeMap.ppq());
            if (!map.ok()) return Result<Json>::fail("studio.usage.production_option", map.error().message);
            opt.articulation = map.value();
        }
        if (clipsGiven) {
            auto clips = exporter::parseClips(str(inv.params, "clips"), score);
            if (!clips.ok() && clips.error().code == "production.clip_text")
                return Result<Json>::fail("studio.usage.production_option", clips.error().message);
            if (!clips.ok()) return Result<Json>::fail("studio.export.production", "[" + clips.error().code + "] " + clips.error().message);
            opt.clips = std::move(clips).take();
        }
        if (inv.dryRun) {
            auto built = exporter::buildProductionSmf(score, opt);
            if (!built.ok()) return Result<Json>::fail("studio.export.production", "[" + built.error().code + "] " + built.error().message);
            if (auto clips = exporter::productionClips(score, built.value(), opt); !clips.ok())
                return Result<Json>::fail("studio.export.production", "[" + clips.error().code + "] " + clips.error().message);
            files.push_back(fileEntry(folder + "/", std::nullopt, std::nullopt));
        } else {
            auto p = exporter::exportProductionMidi(score, pathToUtf8(dir.value()), opt);
            if (!p.ok()) return Result<Json>::fail("studio.export.production", "[" + p.error().code + "] " + p.error().message);
            for (const auto& n : p->midiReport.describe()) bundleNotes.push(n);
            for (const auto& n : p->midiReport.limitLines()) bundleNotes.push(n);  // MG-4193
            for (const auto& n : p->midiReport.lyricLines()) bundleNotes.push(n);  // MG-4123
            if (excludeMuted) {
                exporter::ExportDropReport muted;
                exporter::reportMutedTracks(muted, whole, folder);
                noteMuted(muted);
            }
            for (const auto& rel : p->files) {
                auto bytes = readText(pathToUtf8(dir.value() / pathFromUtf8(folder) / pathFromUtf8(rel)), kMaxReadBackBytes);
                if (!bytes.ok()) return manifestNotSaved(place, "export", "studio.io.output", "cannot read back the written file " + rel);
                files.push_back(fileEntry(folder + "/" + rel, static_cast<std::uint64_t>(bytes->size()), sha256Hex(bytes.value())));
            }
        }
    } else {  // archive
        if (inv.projectDir.empty() || !inv.store || !inv.host || !inv.host->storeOpener)
            return Result<Json>::fail("studio.host.no_persistent_store",
                                      "a portable archive is made from a persistent song workspace: use midigenesis_ws with --project DIR");
        const std::string name = std::string(kSongStem) + ws::kArchiveExtension;
        if (auto s = checkTargets(inv, dir.value(), {name, manifestName}); !s.ok()) return Result<Json>(s.error());
        const fs::path target = dir.value() / pathFromUtf8(name);
        ws::ArchiveRequest request;  // transcripts and local-only drafts excluded (the studio's only policy)
        {  // MG-1629: the size with the same choices, before anything is written (dry run and real export)
            auto rd = inv.store->read();
            if (!rd.ok()) return Result<Json>(rd.error());
            archiveEstimate = ws::archiveEstimateJson(ws::estimateArchive(*rd.value(), request));  // a failure never stops the export
        }
        if (inv.dryRun) {
            files.push_back(fileEntry(name, std::nullopt, std::nullopt));
        } else {
            request.target = pathToUtf8(target);
            // MG-1282: --overwrite replaces the old archive only after the new one is written and read back.
            request.replace = inv.params["overwrite"].asBool();
            request.siblings = {manifestName};  // MG-1282: the manifest written beside the archive is in the path check
            request.replaceOptions.failAt = inv.host->exportFaults.archiveReplace;
            auto a = ws::exportArchive(*inv.store, request, inv.host->storeOpener);
            if (!a.ok() && a.error().code == ws::kArchiveNoSafeName)
                return Result<Json>::fail(a.error().code, a.error().message + ", or pass --overwrite to save it here anyway");
            if (!a.ok()) return Result<Json>(a.error());
            if (!a->folderNotFlushed.empty()) inv.warnFolderNotFlushed(a->folderNotFlushed);
            files.push_back(fileEntry(name, a->bytes, a->sha256));
            withoutCopy = std::move(a->withoutCopy);
        }
    }

    if (!phraseText.empty()) {  // MG-3048
        auto w = inv.writeOutput(pathToUtf8(dir.value() / pathFromUtf8(kPhraseLineageName)), phraseText, "json");
        if (!w.ok()) return manifestNotSaved(place, "export", w.error().code, w.error().message);
        files.push_back(fileEntry(kPhraseLineageName, static_cast<std::uint64_t>(phraseText.size()), w.value()["sha256"].asString()));
    }

    Json manifest = Json::object();
    manifest["format"] = format;
    manifest["revision"] = revisionJson(snap.value());
    manifest["files"] = sortedFiles(files);
    manifest["reproducible"] = format != "archive";
    if (format == "wav") manifest["render"] = render;
    if (aiRequested) {  // MG-1225: listed only when the setting was given, so default outputs are unchanged
        Json a = Json::object();
        a["requested"] = true;
        a["marked"] = aiMark.has_value();
        if (aiMark) a["text"] = aiMark->text();
        else a["reason"] = std::string("no_model_written_version");
        manifest["ai_provenance"] = a;
    }
    auto m = writeManifest(inv, place, format == "archive" ? "archive" : "export", manifest);
    if (!m.ok()) return m;

    Json j = Json::object();
    j["outcome"] = "exported";
    j["format"] = format;
    j["revision"] = revisionJson(snap.value());
    j["files"] = manifest["files"];
    j["manifest"] = m.value();
    j["engine_version"] = std::string(ws::kEngineVersion);
    j["written"] = written;
    if (aiRequested) j["ai_provenance"] = manifest["ai_provenance"];
    if (licenceGiven) j["licence"] = licence;  // MG-2120
    if (format == "wav") j["render"] = render;
    if (format == "mid" || format == "production") {  // MG-2120: what a MIDI file cannot carry
        Json n = Json::array();
        for (const auto& x : exporter::exportNotices()) {
            Json o = Json::object();
            o["code"] = x.code;
            o["text"] = x.text;
            n.push(o);
        }
        j["notices"] = n;
    }
    // MG-1624: the project file is written, and it is easily taken for the whole song. Not in the written manifest.
    if (format == "mgproj" && written && !inv.projectDir.empty()) j["not_kept"] = ws::rescueNoteResultJson(ws::rescueNote(inv.service, snap->revision.id));
    if (format == "archive") {  // MG-4921: what the archive does not hold
        j["left_out"] = std::string(ws::kArchiveLeftOut);
        if (!withoutCopy.empty()) j["without_readable_copy"] = ws::headsWithoutCopyJson(withoutCopy);
        for (const auto& line : ws::headsWithoutCopyLines(withoutCopy)) inv.warnings.push_back("studio.export.left_out: " + line);
    }
    if (bundleNotes.size() > 0) j["notes"] = bundleNotes;  // only when there is something to say
    if (format == "archive") j["archive_estimate"] = archiveEstimate;  // MG-1629: not in the written manifest
    if (format == "mid" || format == "musicxml" || format == "package" || format == "production") {  // MG-4292: each muted part
        Json muted = Json::array();
        for (const auto& line : exporter::mutedPartLines(whole, excludeMuted, true, format == "musicxml" ? "the score" : "the MIDI files")) muted.push(line);
        if (muted.size() > 0) j["muted_parts"] = muted;
    }
    return j;
}

// ---------------- analyze and metrics ----------------
Result<std::vector<std::uint64_t>> parseSeeds(const std::string& text) {
    using R = Result<std::vector<std::uint64_t>>;
    const std::string msg = "--seeds must be 1 to 100 unique whole numbers from 1 to 18446744073709551615, comma-separated without spaces";
    std::vector<std::uint64_t> out;
    std::set<std::uint64_t> seen;
    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t comma = text.find(',', start);
        const std::string part = text.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        if (part.empty() || part.size() > 20) return R::fail("studio.usage.seeds", msg);
        for (char ch : part)
            if (ch < '0' || ch > '9') return R::fail("studio.usage.seeds", msg);
        std::uint64_t v = 0;
        try {
            v = std::stoull(part);
        } catch (...) {
            return R::fail("studio.usage.seeds", msg);
        }
        if (v == 0 || !seen.insert(v).second) return R::fail("studio.usage.seeds", msg);
        out.push_back(v);
        if (out.size() > kMaxSeeds) return R::fail("studio.usage.seeds", msg);
        if (comma == std::string::npos) break;
        start = comma + 1;
    }
    if (out.empty()) return R::fail("studio.usage.seeds", msg);
    return out;
}

struct Analysed {
    ws::Snapshot snap;
    Json source;
    std::optional<analysis::SeedVariance> seeds;
    Json engineSwaps = Json::array();  // MG-4278: with --seeds, for each listed seed
};

// The addressed revision, its source identity and (with --seeds) the seed variance of its attached plan.
Result<Analysed> analysed(Invocation& inv) {
    using R = Result<Analysed>;
    auto snap = addressed(inv);
    if (!snap.ok()) return R(snap.error());
    Analysed a{std::move(snap).take(), Json::object(), std::nullopt, Json::array()};
    a.source["revision"] = revisionJson(a.snap);
    const std::string mglPath = str(inv.params, "mgl");
    if (!mglPath.empty()) {
        auto text = readText(mglPath, 16u * 1024u * 1024u);
        if (!text.ok()) return R::fail("studio.io.mgl", "cannot read the MGL file: " + text.error().message);
        Json f = Json::object();
        f["file"] = pathToUtf8(pathFromUtf8(mglPath).filename());  // never a directory
        f["sha256"] = sha256Hex(text.value());
        a.source["mgl"] = f;
    }
    if (inv.params["seeds"].isString()) {
        auto list = parseSeeds(inv.params["seeds"].asString());
        if (!list.ok()) return R(list.error());
        const auto& env = a.snap.envelope;
        if (env.planState != ws::PlanState::Attached || !env.plan)
            return R::fail("studio.validation.no_plan",
                           "the revision has no attached MGL plan (plan state " + std::string(ws::planStateName(env.planState)) +
                               "), so there is nothing to realise with other seeds");
        const mgl::Document& plan = *env.plan;
        const std::vector<std::uint64_t> seeds = list.value();
        // seedVariance asks for seeds 1..n; the call index selects the listed seed (one engine, research R5).
        auto realise = [&](std::uint64_t index) -> Result<analysis::SeedRealisation> {
            mgl::CompileOptions o;
            o.seed = seeds[static_cast<std::size_t>(index - 1)];
            o.engineMode = inv.engineMode;  // MG-891: every listed seed is realised in the given mode
            const gen::PadBassGuard guard = gen::padBassGuardOf(a.snap.envelope.score);  // MG-1544: as the song was made
            o.guardPadBass = guard.on;
            o.oneNoteRiff = guard.oneNoteRiff;
            auto compiled = mgl::compile(plan, o);
            if (!compiled.ok()) {
                std::string m;
                for (const auto& d : compiled.diagnostics)
                    if (d.severity == mgl::Severity::Error && m.empty()) m = d.code + ": " + d.message;
                return Result<analysis::SeedRealisation>::fail("studio.validation.compile", "seed " + std::to_string(o.seed) + ": " + m);
            }
            Json swaps = Json::object();
            swaps["seed"] = Json(o.seed);
            gen::addEngineSwaps(swaps, mgl::engineSwaps(compiled));
            a.engineSwaps.push(swaps);
            const Composition& c = *compiled.composition;
            return analysis::SeedRealisation{c, ws::contentHash(ws::BlobKind::Score, toJson(c).dump())};
        };
        auto v = analysis::seedVariance(realise, static_cast<int>(seeds.size()));
        if (!v.ok()) return R(v.error());
        a.seeds = std::move(v).take();
        a.seeds->seeds = seeds;
    }
    return a;
}

bool known(const analysis::MetricValue& v) { return !v.unknown && std::isfinite(v.value); }

// MG-895: the MG-086 composite of the addressed revision, profile chosen by the rule legacy `midigenesis analyze` uses.
Json compositeJson(const Composition& score, const analysis::CompositeChoice& choice, const analysis::WeightProfile& profile) {
    const auto s = analysis::compositeScore(analysis::computeMetrics(score), profile);
    Json excluded = Json::array();
    for (const auto& id : s.excluded) excluded.push(Json(id));
    Json c = Json::object();
    c["profile"] = choice.profile;
    c["score"] = s.score;
    c["coverage"] = s.coverage;
    c["basis"] = profile.basis;
    c["source"] = choice.source;
    if (!choice.note.empty()) c["note"] = choice.note;
    c["excluded"] = excluded;
    c["interpretation"] = "explained estimate, not a judgement of quality";
    return c;
}

// MG-2996: the written event of every note of the analysed song, from an mg.export.occurrences/1 sidecar of the same
// MIDI file (--input). Notes are joined by lane (track name), onset and pitch to the sidecar's midi_id. Every refusal is
// studio.usage.trace and nothing is analysed.
Result<std::map<StableId, std::string>> traceRoots(Invocation& inv, const Composition& score) {
    using R = Result<std::map<StableId, std::string>>;
    const auto refuse = [](const std::string& m) { return R::fail("studio.usage.trace", m); };
    if (!inv.params["all"].asBool()) return refuse("--trace needs --all");
    const std::string input = inv.inputPath;  // the --input file the song was read from (empty with --project)
    if (input.empty()) return refuse("--trace reads the MIDI file given with --input");
    auto midi = readText(input, 64u * 1024u * 1024u);
    auto side = readText(inv.params["trace"].asString(), 64u * 1024u * 1024u);
    if (!midi.ok() || !side.ok()) return refuse("cannot read the MIDI file or the trace");
    auto sidecar = Json::parse(side.value());
    if (!sidecar.ok()) return refuse("the trace is not JSON");
    auto roots = chart::rootEventsByMidiId(sidecar.value());
    if (!roots.ok()) return refuse(roots.error().message);
    if (sidecar.value()["midi_sha256"].asString() != sha256Hex(midi.value()))
        return refuse("the trace belongs to another MIDI file (midi_sha256 differs)");
    const std::vector<std::uint8_t> bytes(midi.value().begin(), midi.value().end());
    auto pos = chart::positionNotes(bytes);
    if (!pos.ok()) return refuse(pos.error().message);
    const auto& [notes, smfPpq] = pos.value();
    std::map<std::tuple<std::string, Tick, int>, std::vector<std::string>> idAt;  // (lane, onset, pitch) -> midi ids
    for (const auto& n : notes)
        idAt[{n.lane, static_cast<Tick>(n.onset * score.timeMap.ppq() / std::max(1, smfPpq)), n.pitch}].push_back(n.midiId);
    std::map<StableId, std::string> out;
    for (const auto& t : score.tracks)
        for (const auto& n : t.notes) {
            auto it = idAt.find({t.name, n.start, n.pitch});
            if (it == idAt.end() || it->second.empty())
                return refuse("note " + std::to_string(n.id) + " of track '" + t.name + "' has no row in the trace");
            const auto root = roots.value().find(it->second.back());
            out[n.id] = root == roots.value().end() ? std::string() : root->second;
            it->second.pop_back();
        }
    return out;
}

Result<Json> cmdAnalyze(Invocation& inv) {
    // MG-895: --weights only with --composite, and only a known profile; refused before anything is read or scored.
    const bool composite = inv.params["composite"].asBool();
    std::optional<std::string> weights;
    if (inv.params["weights"].isString()) weights = inv.params["weights"].asString();
    if (weights && !composite)
        return Result<Json>::fail("studio.usage.weights", "--weights names the composite's profile; give it with --composite");
    if (weights && !analysis::weightProfileFor(*weights))
        return Result<Json>::fail("studio.usage.weights", "unknown weight profile '" + *weights + "'; nothing was scored");
    if (inv.params["trace"].isString() && !inv.params["all"].asBool())  // MG-2996: refused before anything is read
        return Result<Json>::fail("studio.usage.trace", "--trace needs --all");
    auto a = analysed(inv);
    if (!a.ok()) return Result<Json>(a.error());
    const Composition& score = a->snap.envelope.score;
    const bool all = inv.params["all"].asBool();
    std::optional<std::map<StableId, std::string>> traced;  // MG-2996
    if (inv.params["trace"].isString()) {
        auto roots = traceRoots(inv, score);
        if (!roots.ok()) return Result<Json>(roots.error());
        traced = std::move(roots).take();
    }
    analysis::RegistryReport report = analysis::registryReport(score);  // the one registry-wide engine (MG-667)
    if (!all) {
        // Baseline scope: the metric ids of the legacy default analyze set, same entries and order as the registry.
        std::set<std::string> baseline;
        for (const auto& m : analysis::computeMetrics(score)) baseline.insert(m.id);
        analysis::RegistryReport filtered;
        filtered.registrySize = report.registrySize;
        for (std::size_t i = 0; i < report.values.size(); ++i)
            if (baseline.count(report.values[i].id)) {
                filtered.values.push_back(report.values[i]);
                if (i < report.entries.size()) filtered.entries.push_back(report.entries[i]);
            }
        report = std::move(filtered);
    }
    std::size_t unknown = 0;
    for (const auto& v : report.values) unknown += known(v) ? 0 : 1;
    Json j = Json::object();
    j["schema"] = kAnalyzeSchema;
    j["interpretation"] = analysis::kMetricInterpretation;
    j["scope"] = all ? "all" : "baseline";
    j["source"] = a->source;
    j["report"] = analysis::registryReportToJson(report);
    j["unknown_count"] = Json(static_cast<std::uint64_t>(unknown));
    if (a->seeds) j["seeds"] = analysis::seedVarianceToJson(*a->seeds);
    if (a->seeds) j["engine_swaps_by_seed"] = a->engineSwaps;
    if (all) j["seams"] = analyzeSeamsBlock(score);  // MG-891: the legacy seam report of the analysed song
    if (all) {
        j["lead_repetition"] = analysis::leadRepetitionJson(traced ? analysis::leadRepetition(score, *traced)  // MG-2996
                                                                   : analysis::leadRepetition(score));    // MG-1264
        j["theme_check"] = analysis::themeCheckJson(analysis::themeCheck(score));              // MG-1270
        j["groove_baseline"] = analysis::grooveBaselineJson(analysis::grooveBaseline(score));  // MG-1233
    }
    if (all && inv.mglRealisation) j["realisation"] = realisationJson(inv, score);
    if (composite) {
        const auto choice = analysis::chooseCompositeProfile(score, weights);
        auto profile = analysis::weightProfileFor(choice.profile);
        if (!profile.ok()) return Result<Json>::fail("studio.usage.weights", profile.error().message);
        j["composite"] = compositeJson(score, choice, profile.value());
    }
    return j;
}

// MG-1871: a metric value as the round-trip block writes it (null when unknown, never 0) and as its table prints it.
Json valueJson(const analysis::MetricValue& v) { return known(v) ? Json(v.value) : Json(); }
std::string tableCell(const analysis::MetricValue& v) {
    if (!known(v)) return "unknown";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6g", v.value);
    return buf;
}

// MG-1871: the song written as `studio export --format mid` writes it (no song marks, mark or licence), read back with the
// reader of `--input FILE.mid`, and every registered metric of both songs side by side. Diagnostic, not quality.
Result<Json> smfRoundtripBlock(const Composition& score) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(score, midi::SmfExportVersion::V3));
    auto reread = ws::readLegacyMidiBytes(bytes, "song.mid");
    if (!reread.ok()) return Result<Json>::fail(reread.error().code, "the round-trip MIDI file could not be read back: " + reread.error().message);
    const auto before = analysis::registryReport(score);
    const auto after = analysis::registryReport(reread->envelope.score);
    std::map<std::string, const analysis::MetricValue*> afterById;
    for (const auto& v : after.values) afterById[v.id] = &v;
    Json rows = Json::array();
    Json table = Json::array();
    table.push("metric | original | re-read | changed");
    std::uint64_t changedCount = 0;
    analysis::MetricValue unknownValue{};  // a metric the re-read report lacks counts as unknown
    unknownValue.unknown = true;
    for (const auto& o : before.values) {
        const auto it = afterById.find(o.id);
        const analysis::MetricValue& r = it == afterById.end() ? unknownValue : *it->second;
        const bool changed = known(o) != known(r) || (known(o) && known(r) && o.value != r.value);
        changedCount += changed ? 1 : 0;
        Json row = Json::object();
        row["id"] = o.id;
        row["original"] = valueJson(o);
        row["reread"] = valueJson(r);
        row["changed"] = Json(changed);
        rows.push(row);
        table.push(o.id + " | " + tableCell(o) + " | " + tableCell(r) + " | " + (changed ? "changed" : ""));
    }
    Json b = Json::object();
    b["schema"] = kSmfRoundtripSchema;
    b["interpretation"] = analysis::kMetricInterpretation;
    b["smf_bytes"] = Json(static_cast<std::uint64_t>(bytes.size()));
    b["smf_sha256"] = sha256Hex(std::string(bytes.begin(), bytes.end()));
    b["changed_count"] = Json(changedCount);
    b["rows"] = rows;
    b["table"] = table;
    return b;
}

Result<Json> cmdMetrics(Invocation& inv) {
    const bool roundtrip = inv.params["smf_roundtrip"].asBool();  // MG-1871
    if (roundtrip && inv.params["seeds"].isString())
        return Result<Json>::fail("studio.usage.smf_roundtrip", "--smf-roundtrip compares one revision with its MIDI file; leave --seeds out");
    auto a = analysed(inv);
    if (!a.ok()) return Result<Json>(a.error());
    Json values = Json::object();
    Json unknownIds = Json::array();
    std::vector<std::string> unknown;
    std::size_t knownCount = 0, registrySize = 0;
    if (a->seeds) {
        registrySize = a->seeds->registrySize;
        for (const auto& m : a->seeds->metrics) {
            values[m.id] = m.mean ? Json(*m.mean) : Json();
            if (m.mean) ++knownCount;
            else unknown.push_back(m.id);
        }
    } else {
        const auto report = analysis::registryReport(a->snap.envelope.score);
        registrySize = report.registrySize;
        for (const auto& v : report.values) {
            values[v.id] = known(v) ? Json(v.value) : Json();
            if (known(v)) ++knownCount;
            else unknown.push_back(v.id);
        }
    }
    std::sort(unknown.begin(), unknown.end());
    for (const auto& id : unknown) unknownIds.push(id);
    Json j = Json::object();
    j["schema"] = kMetricsSchema;
    j["interpretation"] = analysis::kMetricInterpretation;
    j["source"] = a->source;
    j["registry_size"] = Json(static_cast<std::uint64_t>(registrySize));
    j["known"] = Json(static_cast<std::uint64_t>(knownCount));
    j["values"] = values;
    j["unknown"] = unknownIds;
    j["statistic"] = a->seeds ? "mean over seeds" : "value";
    if (a->seeds) {
        Json s = analysis::seedVarianceToJson(*a->seeds);
        j["seeds"] = s["seeds"];
        j["realisations"] = s["realisations"];
        j["engine_swaps_by_seed"] = a->engineSwaps;
    }
    if (roundtrip) {
        auto block = smfRoundtripBlock(a->snap.envelope.score);
        if (!block.ok()) return block;
        j["smf_roundtrip"] = std::move(block).take();
    }
    return j;
}

// ---------------- album ----------------
ws::Actor person() { return ws::hostActor(ws::Host::Cli); }

Json albumRevisionJson(const ws::AlbumRevision& r) {
    Json j = Json::object();
    j["number"] = Json(r.number);
    j["token"] = r.token();
    j["hash"] = r.hash;
    j["author"] = r.author;
    j["reason"] = r.reason;
    j["tracks"] = Json(static_cast<std::uint64_t>(r.album.tracks.size()));
    return j;
}

Result<ws::AlbumRevision> needAlbum(ws::AlbumService& albums) {
    auto h = albums.head();
    if (!h.ok()) return Result<ws::AlbumRevision>(h.error());
    if (!h.value()) return Result<ws::AlbumRevision>::fail("ws.album.none", "the workspace has no album yet; create one with `studio album create`");
    return *h.value();
}

// --album-revision TOKEN (an earlier revision) or the head.
Result<ws::AlbumRevision> chosenAlbum(Invocation& inv, ws::AlbumService& albums) {
    const std::string want = str(inv.params, "album_revision");
    if (want.empty()) return needAlbum(albums);
    if (auto t = ws::parseAlbumToken(want); !t.ok()) return Result<ws::AlbumRevision>(t.error());
    auto h = albums.history();
    if (!h.ok()) return Result<ws::AlbumRevision>(h.error());
    for (const auto& r : h.value())
        if (r.token() == want) return r;
    return Result<ws::AlbumRevision>::fail("ws.album.token", "no album revision " + want + " in this workspace");
}

std::string baseToken(Invocation& inv, const ws::AlbumRevision& head) {
    const std::string b = str(inv.params, "album_base");
    return b.empty() ? head.token() : b;  // default: the head read in this command (the store re-checks it, research R7)
}

std::string reasonOr(Invocation& inv, std::string fallback) {
    const std::string r = str(inv.params, "reason");
    return r.empty() ? fallback : r;
}

// MG-1724: the planned track list of `album create --tracks N` / `--track-titles "A,B"` (specs/1724-mg-1724-album-operator-create):
// ids t1..tN, titles from --track-titles (else "Track N"), keys cycled through the album keys in order, tempo the middle of
// the album tempo band, slots opener, up, down, ... closer (one track: opener), energies by slot. No music, no branch.
Result<std::vector<album::Track>> plannedTracks(const album::Bible& bible, const std::string& count, const std::string& titles) {
    using R = Result<std::vector<album::Track>>;
    std::vector<std::string> names;
    if (!titles.empty()) {
        std::size_t start = 0;
        while (true) {
            const std::size_t comma = titles.find(',', start);
            std::string t = titles.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
            while (!t.empty() && t.front() == ' ') t.erase(t.begin());
            while (!t.empty() && t.back() == ' ') t.pop_back();
            if (t.empty()) return R::fail("studio.usage.album", "--track-titles has an empty title");
            if (t.size() > album::kMaxTitleBytes) return R::fail("studio.usage.album", "a track title is longer than 128 bytes");
            names.push_back(t);
            if (comma == std::string::npos) break;
            start = comma + 1;
        }
    }
    std::size_t n = names.size();
    if (!count.empty()) {
        if (count.size() > 3 || count.find_first_not_of("0123456789") != std::string::npos)
            return R::fail("studio.usage.album", "--tracks takes a whole number from 1 to 16");
        n = static_cast<std::size_t>(std::stoi(count));
        if (!names.empty() && names.size() != n)
            return R::fail("studio.usage.album", "--tracks " + count + " does not match the " + std::to_string(names.size()) + " --track-titles");
    }
    if (n < 1 || n > album::kMaxTracks) return R::fail("studio.usage.album", "--tracks takes a whole number from 1 to 16");
    if (bible.keys.empty()) return R::fail("studio.usage.album", "the album has no keys");
    std::vector<album::Track> out;
    for (std::size_t i = 0; i < n; ++i) {
        album::Track t;
        t.id = "t" + std::to_string(i + 1);
        t.title = names.empty() ? "Track " + std::to_string(i + 1) : names[i];
        t.key = bible.keys[i % bible.keys.size()];
        t.tempo = (bible.tempoBand.minBpm + bible.tempoBand.maxBpm) / 2;
        t.slot = i == 0 ? "opener" : (i + 1 == n ? "closer" : (i % 2 == 1 ? "up" : "down"));
        t.energy = t.slot == "opener" ? 0.6 : t.slot == "up" ? 0.8 : t.slot == "down" ? 0.4 : 0.5;
        out.push_back(std::move(t));
    }
    return out;
}

Result<Json> cmdAlbumCreate(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto head = albums.head();
    if (!head.ok()) return Result<Json>(head.error());
    if (head.value())
        return Result<Json>::fail("ws.album.stale", "the workspace already has an album (" + head.value()->token() +
                                                        "); nothing was changed. Change it with add-track or order");
    album::Album a;
    const std::string file = str(inv.params, "file");
    if (!file.empty()) {
        auto text = readText(file, kMaxAlbumFileBytes + 1);
        if (!text.ok()) return Result<Json>::fail("studio.io.album", "cannot read the album file: " + text.error().message);
        if (text->size() > kMaxAlbumFileBytes) return Result<Json>::fail("studio.io.album", "the album file is larger than 64 KiB");
        auto parsed = Json::parse(text.value());
        if (!parsed.ok()) return Result<Json>::fail("studio.parse.album", "the album file is not valid JSON: " + parsed.error().message);
        auto al = album::albumFromJson(parsed.value());
        if (!al.ok()) return Result<Json>(al.error());
        a = std::move(al).take();
    } else {
        const std::string title = str(inv.params, "title");
        const std::string keys = str(inv.params, "keys");
        if (title.empty() || keys.empty())
            return Result<Json>::fail("studio.usage.album", "give --file ALBUM.json, or --title TEXT with --keys \"D major,A minor\"");
        a.title = title;
        std::size_t start = 0;
        while (start <= keys.size()) {
            const std::size_t comma = keys.find(',', start);
            std::string k = keys.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
            std::replace(k.begin(), k.end(), '_', ' ');  // C_major == "C major" (no quoting needed)
            while (!k.empty() && k.front() == ' ') k.erase(k.begin());
            while (!k.empty() && k.back() == ' ') k.pop_back();
            const auto sp = k.find(' ');
            if (sp != std::string::npos)
                for (std::size_t i = sp; i < k.size(); ++i) k[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(k[i])));
            a.bible.keys.push_back(k);
            if (comma == std::string::npos) break;
            start = comma + 1;
        }
    }
    // MG-1724: --tracks N and/or --track-titles "A,B" also write the planned track list (no music yet).
    const std::string tracksParam = str(inv.params, "tracks");
    const std::string titlesParam = str(inv.params, "track_titles");
    const bool planTracks = !tracksParam.empty() || !titlesParam.empty();
    if (planTracks) {
        if (!file.empty()) return Result<Json>::fail("studio.usage.album", "--tracks and --track-titles go with --title and --keys, not --file (put the tracks in the file)");
        auto plan = plannedTracks(a.bible, tracksParam, titlesParam);
        if (!plan.ok()) return Result<Json>(plan.error());
        a.tracks = std::move(plan).take();
    }
    auto r = albums.commit(a, "", reasonOr(inv, "create album"), person());
    if (!r.ok()) return Result<Json>(r.error());
    Json j = Json::object();
    j["outcome"] = "created";
    j["album"] = albumRevisionJson(r.value());
    if (planTracks) {
        JsonArray list;
        for (const auto& t : r.value().album.tracks)
            list.push_back(Json(JsonObject{{"energy", Json(t.energy)}, {"id", Json(t.id)}, {"key", Json(t.key)}, {"slot", Json(t.slot)},
                                           {"tempo", Json(t.tempo)}, {"title", Json(t.title)}}));
        j["track_list"] = Json(std::move(list));
    }
    return j;
}

Result<Json> cmdAlbumAddTrack(Invocation& inv) {
    const std::string mglPath = str(inv.params, "mgl");
    const std::string songPath = str(inv.params, "song");  // chore C57 (E32): a composition file as the track
    const std::string id = str(inv.params, "id");
    // usage first (exit 2), as the schema refused a missing --mgl before --song existed
    if (mglPath.empty() == songPath.empty() || id.empty())
        return Result<Json>::fail("studio.usage.album", "give exactly one of --mgl FILE and --song FILE, and --id ID");
    if (!mglPath.empty() && inv.params.contains("compile_seed"))
        return Result<Json>::fail("studio.usage.album", "--compile-seed goes with --song FILE only");
    ws::AlbumService albums(inv.service);
    auto head = needAlbum(albums);
    if (!head.ok()) return Result<Json>(head.error());
    ws::LegacyFormat format = ws::LegacyFormat::Mgl;
    std::uint64_t compileSeed = 1;  // --mgl: unchanged since MG-691
    if (!songPath.empty()) {
        const auto f = ws::legacyFormatForPath(songPath);
        if (!f || *f == ws::LegacyFormat::Journal)
            return Result<Json>::fail("studio.usage.song_format", "--song must be a .mgproj, .mid, .midi, .mgl, .json or song text (.txt) file");
        format = *f;
        // the lab song readers' compile seed (lab plant --song compiles an MGL song at it, so an MGL original and its planted
        // copies are the same realisation)
        compileSeed = 20261203;
        if (inv.params.contains("compile_seed")) {
            const Json& v = inv.params["compile_seed"];
            const std::string sv = v.isString() ? v.asString() : std::string();
            bool digits = !sv.empty() && sv.size() <= 18;
            for (char ch : sv) digits = digits && ch >= '0' && ch <= '9';
            if (!digits) return Result<Json>::fail("studio.usage.compile_seed", "--compile-seed must be a whole number");
            compileSeed = static_cast<std::uint64_t>(std::stoull(sv));
        }
    }
    const std::string& path = mglPath.empty() ? songPath : mglPath;
    auto read = ws::readLegacy(path, format, compileSeed);
    if (!read.ok()) return Result<Json>(read.error());
    if (read->planHoldsKey) return Result<Json>::fail("ws.plan.key_text", keyIssueText("plan text"));  // MG-5023: the track is a version
    const ws::RevisionEnvelope& env = read->envelope;
    album::Track t;
    t.id = id;
    t.title = str(inv.params, "title").empty() ? read->title : str(inv.params, "title");
    t.slot = str(inv.params, "slot").empty() ? std::string("unassigned") : str(inv.params, "slot");
    if (env.plan && env.plan->key) {
        t.key = album::albumKeyName(*env.plan->key);
        t.tempo = !env.plan->tempos.empty() ? static_cast<int>(std::lround(env.plan->tempos.front().bpm)) : 120;
        t.energy = album::planEnergyOf(*env.plan).value_or(0.5);
    } else if (!mglPath.empty() || (env.plan && !env.plan->key)) {
        return Result<Json>::fail("ws.album.key", "the plan has no KEY statement; add one so the album knows the track's key");
    } else {
        // --song without a plan (.mgproj, .mid): the score's own key and initial tempo
        const Composition& c = env.score;
        if (!c.keyDeclared)
            return Result<Json>::fail("ws.album.key", "the song declares no key; the album needs the track's key");
        static const char* const kPc[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        std::string mode = c.key.scale;
        std::transform(mode.begin(), mode.end(), mode.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        t.key = std::string(kPc[((c.key.tonic % 12) + 12) % 12]) + " " + mode;
        if (auto k = album::parseAlbumKey(t.key); !k.ok())
            return Result<Json>::fail("ws.album.key", "the song's key '" + t.key + "' is not an album key (major, minor or a church mode)");
        t.tempo = static_cast<int>(std::lround(c.timeMap.bpmAt(0)));
        t.energy = 0.5;
    }
    auto added = albums.addTrack(baseToken(inv, head.value()), t, env, reasonOr(inv, "add track " + t.id + " from " + read->fileName), person());
    if (!added.ok()) return Result<Json>(added.error());
    for (std::string& w : ws::songWarnings(read.value())) inv.warnings.push_back(std::move(w));  // MG-4262
    Json j = Json::object();
    j["outcome"] = "added";
    gen::addEngineSwapList(j, read->engineSwaps);  // without the number: E31 and E32 record this answer
    j["album"] = albumRevisionJson(added->album);
    j["branch"] = added->branch.name;
    j["branch_id"] = added->branch.id.str();
    j["song_revision"] = added->song.revision.str();
    // MG-4154: planned values beside the song's values and the version they were read from.
    for (const auto& tr : added->album.album.tracks)
        if (tr.id == t.id) j["plan"] = album::planEntryToJson(album::planEntry(tr));
    return j;
}

Result<Json> cmdAlbumOrder(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto head = needAlbum(albums);
    if (!head.ok()) return Result<Json>(head.error());
    const album::Album& al = head->album;
    auto readings = albums.readings(al);
    if (!readings.ok()) return Result<Json>(readings.error());
    const album::SequenceResult s = album::sequenceAlbum(al, readings.value());
    Json j = Json::object();
    j["sequence"] = album::sequenceToJson(al, s);
    j["applied"] = false;
    j["album"] = albumRevisionJson(head.value());
    if (inv.params["apply"].asBool()) {
        auto r = albums.commit(album::applySequence(al, s), baseToken(inv, head.value()), reasonOr(inv, "sequence by " + album::orderProfileInForce(al)), person());
        if (!r.ok()) return Result<Json>(r.error());
        j["applied"] = true;
        j["album"] = albumRevisionJson(r.value());
    }
    j["outcome"] = j["applied"].asBool() ? "applied" : "previewed";
    return j;
}

// Palette result (research R6): per album track, the programs of its pitched, non-drum tracks against the bible palette.
Json paletteJson(const album::Album& al, const std::vector<album::ExportTrackInput>& inputs, bool* failed) {
    std::set<int> palette;
    for (const auto& p : al.bible.palette) palette.insert(p.program);
    Json j = Json::object();
    Json progs = Json::array();
    for (int p : palette) progs.push(Json(static_cast<std::int64_t>(p)));
    j["palette_programs"] = progs;
    j["status"] = palette.empty() ? "not_applicable" : "checked";
    std::set<int> used;
    Json tracks = Json::array();
    for (std::size_t i = 0; i < al.tracks.size(); ++i) {
        Json t = Json::object();
        t["id"] = al.tracks[i].id;
        const Composition* score = i < inputs.size() && inputs[i].score ? &*inputs[i].score : nullptr;
        std::set<int> programs;
        if (score)
            for (const auto& tr : score->tracks)
                if (tr.role != TrackRole::Drums && tr.channel != kPercussionChannel && !tr.notes.empty()) programs.insert(tr.program);
        Json pj = Json::array();
        Json off = Json::array();
        for (int p : programs) {
            pj.push(Json(static_cast<std::int64_t>(p)));
            used.insert(p);
            if (!palette.empty() && !palette.count(p)) off.push(Json(static_cast<std::int64_t>(p)));
        }
        std::string outcome = "pass";
        if (palette.empty() || !score) outcome = "not_applicable";
        else if (off.size() > 0) outcome = "fail";
        if (outcome == "fail") *failed = true;
        t["outcome"] = outcome;
        t["programs"] = pj;
        t["off_palette"] = off;
        t["reason"] = !score ? "no song version" : palette.empty() ? "the bible palette is empty" : "";
        tracks.push(t);
    }
    j["tracks"] = tracks;
    Json unused = Json::array();
    for (const auto& p : al.bible.palette)
        if (!used.count(p.program)) unused.push(p.part);
    j["unused_parts"] = unused;
    return j;
}

Result<Json> cmdAlbumCheck(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto rev = chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    const album::Album& al = rev->album;
    auto readings = albums.readings(al);
    if (!readings.ok()) return Result<Json>(readings.error());
    auto inputs = albums.exportInputs(al);
    if (!inputs.ok()) return Result<Json>(inputs.error());
    const album::ArcReport report = album::checkArcForPerson(al, readings.value());  // MG-4798
    bool paletteFailed = false;
    Json palette = paletteJson(al, inputs.value(), &paletteFailed);
    Json j = Json::object();
    j["outcome"] = report.pass && !paletteFailed ? "pass" : "fail";
    j["album"] = albumRevisionJson(rev.value());
    j["order"] = album::arcReportToJson(report);
    j["palette"] = palette;
    // MG-1417: cross-track figures, including undeclared ones (a descriptor beside the palette and order results; it
    // never changes the outcome). A bible motif that does not resolve is reported here instead of failing the check.
    {
        std::vector<const Composition*> scores;
        for (const auto& in : inputs.value()) scores.push_back(in.score ? &*in.score : nullptr);
        auto links = album::albumLinks(al, scores);
        if (links.ok()) {
            j["links"] = album::albumLinksToJson(links.value());
        } else {
            Json l = Json::object();
            l["status"] = "not_applicable";
            l["reason"] = links.error().code + ": " + links.error().message;
            j["links"] = l;
        }
        // MG-3826: the stated slot fields against the songs; nothing is added when no slot states one.
        auto slots = album::checkSlotFields(al, scores);
        if (!slots.ok()) return Result<Json>(slots.error());
        if (!slots->tracks.empty()) j["slot_fields"] = album::slotReportToJson(slots.value());
        if (slots->outcome == "fail") j["outcome"] = "fail";
    }
    j["note"] = "guards and descriptors, not quality judgements";
    return j;
}

Result<Json> cmdAlbumExport(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto dir = outFolder(inv);
    if (!dir.ok()) return Result<Json>(dir.error());
    auto rev = chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    const album::Album& al = rev->album;
    auto readings = albums.readings(al);
    if (!readings.ok()) return Result<Json>(readings.error());
    auto inputs = albums.exportInputs(al);
    if (!inputs.ok()) return Result<Json>(inputs.error());
    const album::ArcReport report = album::checkArc(al, readings.value());
    auto bundle = album::exportBundle(al, rev->token(), inputs.value(), report);  // the album store export (midigenesis_ws album export)
    if (!bundle.ok()) return Result<Json>(bundle.error());
    const std::string manifestName = "album.export.manifest.json";
    std::vector<std::string> names{manifestName};
    for (const auto& f : bundle.value()) names.push_back(f.name);
    if (auto s = checkTargets(inv, dir.value(), names); !s.ok()) return Result<Json>(s.error());
    if (auto s = keepChangedAlbumFiles(inv, dir.value(), manifestName, names); !s.ok()) return Result<Json>(s.error());
    const ManifestPlace place = manifestPlace(inv, dir.value(), manifestName);
    std::vector<Json> files;
    for (const auto& f : bundle.value()) {
        OutputSave save;
        if (inv.host) save.failAt = inv.host->exportFaults.outputSave;
        auto w = inv.writeOutput(pathToUtf8(dir.value() / pathFromUtf8(f.name)), f.bytes, "album", &save);
        if (!w.ok()) {
            if (files.empty() || inv.dryRun) return w;  // nothing was replaced: the old manifest still holds
            return manifestNotSaved(place, "part of the album", w.error().code,
                                    save.cause ? saveReason(*save.cause, f.name) : w.error().message);
        }
        files.push_back(fileEntry(f.name, static_cast<std::uint64_t>(f.bytes.size()), f.sha256));
    }
    Json albumJ = albumRevisionJson(rev.value());
    Json tracks = Json::array();
    for (std::size_t i = 0; i < al.tracks.size(); ++i) {
        Json t = Json::object();
        t["id"] = al.tracks[i].id;
        t["branch"] = al.tracks[i].branch ? Json(*al.tracks[i].branch) : Json();
        t["song_revision"] = i < inputs->size() ? Json(inputs.value()[i].revision) : Json();
        tracks.push(t);
    }
    albumJ["track_sources"] = tracks;
    Json manifest = Json::object();
    manifest["format"] = "album";
    manifest["album"] = albumJ;
    manifest["files"] = sortedFiles(files);
    manifest["reproducible"] = true;
    auto m = writeManifest(inv, place, "album", manifest);
    if (!m.ok()) return m;
    Json j = Json::object();
    j["outcome"] = "exported";
    j["format"] = "album";
    j["album"] = albumJ;
    j["files"] = manifest["files"];
    j["manifest"] = m.value();
    j["engine_version"] = std::string(ws::kEngineVersion);
    j["written"] = !inv.dryRun;
    Json muted = Json::array();  // MG-4292: each muted part of each track's song, after the manifest (never in it)
    for (std::size_t i = 0; i < al.tracks.size() && i < inputs->size(); ++i)
        if (inputs.value()[i].score)
            for (const auto& line : exporter::mutedPartLines(*inputs.value()[i].score, false, false)) muted.push(al.tracks[i].id + ": " + line);
    if (muted.size() > 0) j["muted_parts"] = muted;
    return j;
}

// MG-3542: shows, stores or removes the DAW lane layout of the album.
Result<Json> cmdAlbumLanes(Invocation& inv) {
    const std::string source = str(inv.params, "set");
    const bool clear = inv.params["clear"].asBool();
    if (!source.empty() && clear) return Result<Json>::fail("studio.usage.album", "give --set LAYOUT or --clear, not both");
    ws::AlbumService albums(inv.service);
    auto rev = needAlbum(albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    album::Album next = rev->album;
    if (!source.empty()) {
        // As in `midigenesis lanes`: anything with a dot or a slash is a file.
        const bool file = source.find_first_of("./\\") != std::string::npos;
        auto text = file ? readText(source, exporter::kMaxLayoutBytes) : Result<std::string>(std::string());
        if (!text.ok()) return Result<Json>::fail("studio.io.album", "cannot read the layout file: " + text.error().message);
        auto layout = file ? exporter::parseLayout(text.value()) : exporter::shippedLayout(source);
        if (!layout.ok()) return Result<Json>::fail("ws.album.lane_layout", layout.error().message);
        next.laneLayout = std::move(layout).take();
    } else if (clear) {
        if (!next.laneLayout) return Result<Json>::fail("ws.album.lane_layout", "the album has no lane layout");
        next.laneLayout.reset();
    }
    if (!source.empty() || clear) {
        auto saved = albums.commit(next, baseToken(inv, rev.value()), reasonOr(inv, clear ? "remove the lane layout" : "lane layout " + next.laneLayout->name), person());
        if (!saved.ok()) return Result<Json>(saved.error());
        rev = std::move(saved);
    }
    Json j = Json::object();
    j["outcome"] = clear ? "cleared" : source.empty() ? "shown" : "set";
    j["album"] = albumRevisionJson(rev.value());
    j["lane_layout"] = next.laneLayout ? exporter::layoutToJson(*next.laneLayout) : Json();
    return j;
}

// MG-3542: every song of the album on the lanes of the album's layout. All files or none.
Result<Json> cmdAlbumExportLanes(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto dir = outFolder(inv);
    if (!dir.ok()) return Result<Json>(dir.error());
    auto rev = chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    const album::Album& al = rev->album;
    if (!al.laneLayout)
        return Result<Json>::fail("ws.album.lane_layout", "the album has no lane layout; store one with `studio album lanes --set industrial-26` or a layout file");
    auto inputs = albums.exportInputs(al);
    if (!inputs.ok()) return Result<Json>(inputs.error());
    std::vector<exporter::LaneAlbumSong> songs;
    for (std::size_t i = 0; i < al.tracks.size(); ++i) songs.push_back({al.tracks[i].title, inputs.value()[i].score ? &*inputs.value()[i].score : nullptr});
    exporter::LaneOptions options;
    options.keepSounds = inv.params["keep_sounds"].asBool();
    options.excludeMuted = inv.params["exclude_muted"].asBool();
    if (const std::string assign = str(inv.params, "assign"); !assign.empty()) {
        auto parsed = exporter::parseLaneAssignments(assign);
        if (!parsed.ok()) return Result<Json>::fail("studio.usage.album", parsed.error().message);
        options.assign = std::move(parsed.value());
    }
    const auto built = exporter::buildLaneAlbum(songs, *al.laneLayout, options);
    // MG-3542 contract album-lanes.md: every failure of the build is a refused layout, song or assignment (lanes.*), exit 5,
    // not an export failure (6); the lanes code stays in front of the message.
    if (!built.ok()) return Result<Json>::fail("ws.album.lanes_refused", built.error().code + ": " + built.error().message);

    const ManifestPlace place = manifestPlace(inv, dir.value(), "album.lanes.manifest.json");
    std::vector<std::string> names{place.name};
    for (const auto& f : built.value()) names.push_back(f.name);
    for (const auto& n : names)
        if (std::error_code ec; fs::exists(dir.value() / pathFromUtf8(n), ec))
            return Result<Json>::fail("studio.output.exists", "the output '" + n + "' already exists and is never replaced; choose an empty folder");
    std::vector<Json> files;
    const auto undo = [&](const Error& why) {
        std::error_code ec;
        std::string left;
        if (!inv.dryRun)
            for (const auto& f : files) {
                const fs::path file = dir.value() / pathFromUtf8(f["name"].asString());
                if (!fs::remove(file, ec) && fs::exists(file, ec)) left += (left.empty() ? "" : ", ") + f["name"].asString();
            }
        return Result<Json>::fail(why.code, why.message + (left.empty() ? "; no song of the album was exported" : "; these files could not be removed again: " + left));
    };
    for (const auto& f : built.value()) {
        OutputSave save;
        if (inv.host) save.failAt = inv.host->exportFaults.outputSave;
        auto w = inv.writeOutput(pathToUtf8(dir.value() / pathFromUtf8(f.name)), std::string(f.bytes.begin(), f.bytes.end()), "album", &save);
        if (!w.ok()) return undo(w.error());
        files.push_back(fileEntry(f.name, static_cast<std::uint64_t>(f.bytes.size()), f.sha256));
    }
    Json manifest = Json::object();
    manifest["schema"] = kExportManifestSchema;
    manifest["engine_version"] = std::string(ws::kEngineVersion);
    manifest["format"] = "album-lanes";
    manifest["album"] = albumRevisionJson(rev.value());
    manifest["files"] = sortedFiles(files);
    manifest["lanes"] = exporter::laneAlbumReportJson(*al.laneLayout, built.value());
    manifest["reproducible"] = true;
    const std::string text = manifest.dump(1) + "\n";
    OutputSave save;
    if (inv.host) save.failAt = inv.host->exportFaults.manifestSave;
    auto m = inv.writeOutput(pathToUtf8(place.path()), text, "json", &save);
    if (!m.ok()) return undo(m.error());
    Json j = Json::object();
    j["outcome"] = "exported";
    j["format"] = "album-lanes";
    j["album"] = manifest["album"];
    j["files"] = manifest["files"];
    j["lanes"] = manifest["lanes"];
    j["manifest"] = fileEntry(place.name, static_cast<std::uint64_t>(text.size()), sha256Hex(text));
    j["engine_version"] = manifest["engine_version"];
    j["written"] = !inv.dryRun;
    return j;
}

// ---------------- catalog records ----------------
const char* kAddressProps =
    R"("branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is addressed, default main"},
       "revision": {"type": "string", "minLength": 1, "maxLength": 256, "description": "revision id instead of a branch head"})";

const char* kRevisionSchema =
    R"({"type": "object", "required": ["id", "token", "branch", "content_hash", "score_hash", "plan_state"], "properties": {
        "id": {"type": "string"}, "token": {"type": "string"}, "branch": {"type": "string"}, "content_hash": {"type": "string"},
        "score_hash": {"type": "string"}, "plan_state": {"type": "string"}}})";

const char* kFilesSchema =
    R"({"type": "array", "items": {"type": "object", "required": ["name"],
        "description": "also bytes (integer) and sha256 (string), both null in a dry run of a folder or archive output",
        "properties": {"name": {"type": "string"}}}})";

const char* kAlbumRevSchema =
    R"({"type": "object", "required": ["number", "token", "hash", "author", "reason", "tracks"], "properties": {
        "number": {"type": "integer", "minimum": 1}, "token": {"type": "string"}, "hash": {"type": "string"},
        "author": {"type": "string"}, "reason": {"type": "string"}, "tracks": {"type": "integer", "minimum": 0}}})";

std::string fill(std::string text, const std::map<std::string, std::string>& subs) {
    for (const auto& [k, v] : subs)
        for (std::size_t pos; (pos = text.find(k)) != std::string::npos;) text.replace(pos, k.size(), v);
    return text;
}

// MG-3524: `studio export verify --file F` reads a MIDI file and the export report beside it and refuses a pair whose
// report names another take (an old report left by a cut between the two saves, or a MIDI changed after export).
Result<Json> cmdExportVerify(Invocation& inv) {
    const std::string path = str(inv.params, "file");
    const fs::path midiPath = pathFromUtf8(path);
    std::error_code ec;
    if (path.empty() || !fs::is_regular_file(midiPath, ec)) return Result<Json>::fail("studio.io.file", "the --file MIDI file cannot be read");
    auto midiBytes = readText(pathToUtf8(midiPath));
    if (!midiBytes.ok()) return Result<Json>::fail("studio.io.file", "the --file MIDI file cannot be read");
    const std::string& bytes = midiBytes.value();
    if (!midi::readSmf(std::vector<std::uint8_t>(bytes.begin(), bytes.end())).ok())
        return Result<Json>::fail("studio.parse.midi", "the --file file is not a Standard MIDI File");
    const std::string reportName = pathToUtf8(midiPath.filename()) + ".export_report.json";
    const fs::path reportPath = midiPath.parent_path() / pathFromUtf8(reportName);
    std::optional<Json> report;
    if (fs::exists(reportPath, ec)) {
        auto text = fs::is_regular_file(reportPath, ec) ? readText(pathToUtf8(reportPath)) : Result<std::string>::fail("io", "");
        if (!text.ok()) return Result<Json>::fail("studio.io.export_report", "the export report '" + reportName + "' cannot be read");
        auto parsed = Json::parse(text.value());
        if (!parsed.ok() || !parsed.value().isObject())
            return Result<Json>::fail("studio.parse.export_report", "the export report '" + reportName + "' is not a JSON object");
        report = std::move(parsed).take();
    }
    const exporter::PairVerdict v = exporter::judgePair(bytes, report ? &*report : nullptr);
    if (v.mixed())
        return Result<Json>::fail("studio.validation.export_pair_mixed",
                                  "'" + reportName + "' names take " + v.reportTake.value_or("") + " but the MIDI file is take " + v.midiTake +
                                      " (" + v.reason + "): the two files are not from the same export, so neither is trusted as the pair");
    Json j = Json::object();
    j["pair"] = v.pair;
    j["midi_take"] = v.midiTake;
    if (v.reportTake) j["report_take"] = *v.reportTake;
    j["report"] = reportName;
    return j;
}

CatalogInfo exportVerifyCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"({"type": "object", "additionalProperties": false, "required": ["file"], "properties": {
        "file": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the exported MIDI file; its report is the file name plus .export_report.json beside it"}}})");
    c.output = schemaOf(R"({"type": "object", "required": ["pair", "midi_take", "report"], "properties": {
        "pair": {"type": "string", "enum": ["same_take", "no_report", "unmarked_report"], "description": "same_take: the report names this MIDI file; no_report: none beside it; unmarked_report: a report written before takes were recorded"},
        "midi_take": {"type": "string", "description": "sha256 of the MIDI file"},
        "report_take": {"type": "string", "description": "the report's take_sha256; absent when there is no report or it names no take"},
        "report": {"type": "string", "description": "the report's file name"}}})");
    c.outcomes = {"same_take", "no_report", "unmarked_report"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "export", "verify", "--json"}, 2, "--file is required"},
                  {{"studio", "export", "verify", "--file", "{outdir}/missing.mid", "--json"}, 3, "a file that does not exist cannot be read"}};
    return c;
}

CatalogInfo exportCatalog() {
    CatalogInfo c;
    c.params = schemaOf(fill(R"js({"type": "object", "additionalProperties": false, "required": ["format", "out"], "properties": {
        @ADDR@,
        "format": {"type": "string", "enum": ["mid", "musicxml", "mgproj", "archive", "package", "production", "wav"], "description": "what to export; production: the MIDI folder for a DAW that midi-export writes; wav: the chosen version played by the built-in sounds"},
        "chord_symbols": {"type": "boolean", "description": "musicxml and package: write the song's chords above the first part that is not drums (off by default)"},
        "articulations": {"type": "string", "enum": ["none", "keyswitch-basic", "cc-basic"], "description": "production only: the articulation map (default none)"},
        "exclude_muted": {"type": "boolean", "description": "mid, musicxml, package and production: leave muted tracks out (off by default)"},
        "song_marks": {"type": "boolean", "description": "mid and package: write the chords, the role of each part, the sections (energy and tension) and the motifs as text events that a later import reads back (off by default)"},
        "export_report": {"type": "boolean", "description": "mid and musicxml: also write song.<format>.export_report.json, which lists what the file says differently and names the version (mid: also the take, the sha256 of song.mid, checked by studio export verify); package: name the version in export_report.json"},
        "no_program_changes": {"type": "boolean", "description": "production only: no program changes and no bank selects; the sounds are chosen in the DAW"},
        "clips": {"type": "string", "description": "production only: also write sections as clips, one MIDI file per track: all, or a comma-separated list of section names and NAME=FIRST-LAST bars"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "existing output folder outside the project"},
        "overwrite": {"type": "boolean", "description": "replace existing outputs"},
        "originality_screen": {"type": "boolean", "description": "package only: add originality_screen.json as the studio window's bundle does (without references: not_screened)"},
        "references": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "with --originality-screen: the references file that studio screen reads"},
        "tracks": {"type": "string", "maxLength": 4224, "description": "with --originality-screen: screen only these song tracks, comma-separated"},
        "features": {"type": "string", "maxLength": 64, "description": "with --originality-screen: compare every voice line by these, comma-separated: interval, contour, onset"},
        "record_reference_set": {"type": "boolean", "description": "with --originality-screen: add reference_set, the references with their versions and one digest"},
        "ai_provenance": {"type": "boolean", "description": "mid, musicxml and package: add the opt-in AI provenance mark when a version of the song was model-written (off by default)"},
        "licence": {"type": "string", "description": "mid, musicxml and package: your licence text (1 to 256 bytes, else studio.usage.licence), written as the copyright of every MIDI file and the rights of the score; the AI mark names it too"},
        "phrase": {"type": "string", "description": "mid, musicxml and package: TRACK:FROM-TO, the track's number and its bars (else studio.usage.phrase); also writes song.phrase_lineage.json, where that phrase came from"}}})js",
                             {{"@ADDR@", kAddressProps}})
                            .c_str());
    c.output = schemaOf(fill(R"js({"type": "object", "required": ["outcome", "format", "revision", "files", "manifest", "engine_version", "written"],
        "properties": {"outcome": {"type": "string", "enum": ["exported"]},
        "format": {"type": "string"}, "revision": @REV@, "files": @FILES@,
        "manifest": {"type": "object", "required": ["name", "bytes", "sha256"], "properties": {"name": {"type": "string"},
            "bytes": {"type": "integer", "minimum": 0}, "sha256": {"type": "string"}}},
        "engine_version": {"type": "string"}, "written": {"type": "boolean"},
        "archive_estimate": {"type": "object", "required": ["text"], "description": "archive only (dry run too): the size worked out before anything is written; parts largest first add up to bytes; dominant names the parts with at least a fifth (at most three), else the largest; when the size could not be worked out, error and text say so instead and the export goes on", "properties": {
            "error": {"type": "string"},
            "bytes": {"type": "integer", "minimum": 0}, "text": {"type": "string"}, "compact_may_be_smaller": {"type": "boolean"},
            "parts": {"type": "array", "items": {"type": "object", "required": ["kind", "text", "bytes"], "properties": {
                "kind": {"type": "string"}, "text": {"type": "string"}, "bytes": {"type": "integer", "minimum": 0}}}},
            "dominant": {"type": "array", "items": {"type": "string"}}}},
        "not_kept": {"type": "object", "required": ["text"], "description": "mgproj, once the file is written: what stays only in the song workspace; complete is false when there may be more than was counted, MG-1624", "properties": {
            "other_versions": {"type": "integer", "minimum": 0}, "other_branches": {"type": "integer", "minimum": 0},
            "pending_proposals": {"type": "integer", "minimum": 0}, "saved_drafts": {"type": "integer", "minimum": 0},
            "unreadable_drafts": {"type": "integer", "minimum": 0}, "complete": {"type": "boolean"}, "text": {"type": "string"}, "error": {"type": "string"}}},
        "ai_provenance": {"type": "object", "required": ["requested", "marked"], "properties": {
            "requested": {"type": "boolean"}, "marked": {"type": "boolean"},
            "text": {"type": "string", "description": "the mark text (present only when a mark was written)"},
            "reason": {"type": "string", "enum": ["no_model_written_version"], "description": "why no mark was written (present only when none was)"}}},
        "render": {"type": "object", "description": "wav only: how the sound file was made", "required": ["instrument_set", "sample_rate", "seconds", "clipped_samples"],
            "properties": {"instrument_set": {"type": "string"}, "sample_rate": {"type": "integer"}, "seconds": {"type": "number"},
            "peak_dbfs": {"type": "number", "description": "left out when the song is silent"}, "clipped_samples": {"type": "integer", "minimum": 0}}},
        "licence": {"type": "string", "description": "the licence written (present only with --licence)"},
        "notices": {"type": "array", "description": "mid and production: what a MIDI file cannot carry", "items": {"type": "object", "required": ["code", "text"],
            "properties": {"code": {"type": "string", "enum": ["midi_no_timbre", "polymeter"]}, "text": {"type": "string"}}}}}})js",
                             {{"@REV@", kRevisionSchema}, {"@FILES@", kFilesSchema}})
                            .c_str());
    c.outcomes = {"exported"};
    c.sideEffect = "read";  // the song is never changed; outputs go to --out
    c.examples = {{{"studio", "export", "--input", "{song}", "--format", "mid", "--out", "{outdir}", "--json"}, 0,
                   "the head as the studio's song MIDI plus song.mid.manifest.json"},
                  {{"studio", "export", "--project", "{project}", "--format", "archive", "--out", "{outdir}", "--json"}, 0,
                   "the portable archive of the song workspace (transcripts excluded) plus its manifest"},
                  {{"studio", "export", "--input", "{song}", "--format", "wav", "--out", "{outdir}", "--json"}, 0,
                   "the version played by the built-in sounds as song.wav (16 bit, stereo) plus song.wav.manifest.json"},
                  {{"studio", "export", "--input", "{song}", "--format", "ogg", "--out", "{outdir}", "--json"}, 2,
                   "an unknown format is refused before anything runs"},
                  {{"studio", "export", "--input", "{song}", "--format", "mid", "--originality-screen", "--out", "{outdir}", "--json"}, 2,
                   "--originality-screen is for the package bundle only (studio.usage.originality_screen)"},
                  {{"studio", "export", "--input", "{song}", "--format", "mgproj", "--ai-provenance", "--out", "{outdir}", "--json"}, 2,
                   "--ai-provenance is for mid, musicxml and package only (studio.usage.ai_provenance)"},
                  {{"studio", "export", "--input", "{song}", "--format", "production", "--no-program-changes", "--out", "{outdir}", "--json"}, 0,
                   "the song and its stems as MIDI files for a DAW, without sound changes"},
                  {{"studio", "export", "--input", "{song}", "--format", "mid", "--song-marks", "--export-report", "--out", "{outdir}", "--json"}, 0,
                   "the song's MIDI file with its chords and part roles, and the report of what the file says differently"}};
    return c;
}

const char* kAnalyzeParams = R"js({"type": "object", "additionalProperties": false, "properties": {
        @ADDR@,
        "all": {"type": "boolean", "description": "every registered metric (default: the baseline set)"},
        "seeds": {"type": "string", "minLength": 1, "maxLength": 2200, "pattern": "^[0-9]+(,[0-9]+)*$",
                  "description": "re-realise the attached plan with these seeds (1..100 unique, comma-separated)"},
        "mgl": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "an MGL plan outside any workspace (opens like --input)"},
        "composite": {"type": "boolean", "description": "add the MG-086 composite, as legacy midigenesis analyze (explained estimate, not a judgement of quality)"},
        "trace": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "MG-2996, with --all and --input FILE.mid: the mg.export.occurrences/1 sidecar of that file; bar copies that are later passes of one written pattern are marked copies and break the looping run; each lead gains traced, marked_bar_copies, distinct_bars and loop_filled when flagged"},
        "weights": {"type": "string", "minLength": 1, "maxLength": 64, "description": "the composite's weight profile (only with --composite; default: the song's preset profile, else the announced default)"}@REALISE@}})js";

// MG-891: realisation options of analyze and snapshot (MGL plan inputs only; the mode reaches the realisation only).
const char* kRealiseProps =
    R"js(, "engine_mode": {"type": "string", "enum": ["default", "boundary-aware"], "description": "realise the MGL plan in this engine mode (MGL plan inputs only)"},
       "humanize": {"type": "string", "enum": ["off"], "description": "assert the unhumanised realisation (MGL plan inputs only)"},
       "groove": {"type": "string", "enum": ["0"], "description": "assert no groove (MGL plan inputs only)"})js";

CatalogInfo analyzeCatalog() {
    CatalogInfo c;
    c.params = schemaOf(fill(kAnalyzeParams, {{"@ADDR@", kAddressProps}, {"@REALISE@", kRealiseProps}}).c_str());
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "interpretation", "scope", "source", "report", "unknown_count"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.analyze/1"]},
        "interpretation": {"type": "string", "enum": ["diagnostic, not quality"]},
        "scope": {"type": "string", "enum": ["all", "baseline"]},
        "source": {"type": "object", "required": ["revision"], "properties": {"revision": {"type": "object"},
            "mgl": {"type": "object", "description": "file name and sha256 of an --mgl input"}}},
        "report": {"type": "object", "required": ["schema", "count", "registry_size", "metrics"], "properties": {
            "schema": {"type": "string", "enum": ["mg.registry_report.v1"]}, "count": {"type": "integer", "minimum": 0},
            "registry_size": {"type": "integer", "minimum": 0}, "metrics": {"type": "array", "items": {"type": "object"}}},
            "description": "mg.registry_report.v1; value and raw are null for unknown metrics (never 0)"},
        "unknown_count": {"type": "integer", "minimum": 0},
        "seeds": {"type": "object", "description": "mg.analyze_seeds.v1 over the listed seeds"},
        "engine_swaps_by_seed": {"type": "array", "items": {"type": "object"}, "description": "--seeds only, one entry for each listed seed: the number of parts of a section that another engine than the asked one played, or none (engine_swap_count, also 0), and the list when there are any (engine_swaps)"},
        "seams": {"type": "object", "description": "--all only: the per-boundary seam report (mg.seam_report/2) of the analysed song, as midigenesis analyze --all prints it"},
        "lead_repetition": {"type": "object", "description": "--all only: mg.lead_repetition/1, exact bar repetition per lead with the advisory finding melody.looping"},
        "theme_check": {"type": "object", "description": "--all only: mg.theme_check/1, whether the notes tagged with a theme play its intervals, per section"},
        "groove_baseline": {"type": "object", "description": "--all only: mg.groove_baseline/1, every groove descriptor with its shuffled-pairing baseline and style reference"},
        "realisation": {"type": "object", "description": "--all with an MGL plan input: source mgl_plan, seed, engine_mode, humanize off, groove 0"},
        "composite": {"type": "object", "required": ["profile", "score", "coverage", "basis", "source", "excluded", "interpretation"], "properties": {
            "profile": {"type": "string"}, "score": {"type": "number", "minimum": 0, "maximum": 1},
            "coverage": {"type": "number", "minimum": 0, "maximum": 1}, "basis": {"type": "string", "enum": ["authored", "derived", "neutral"]},
            "source": {"type": "string", "enum": ["explicit", "project", "default"]},
            "note": {"type": "string", "description": "why the default profile was used (legacy profileNote)"},
            "excluded": {"type": "array", "items": {"type": "string"}, "description": "unknown metrics left out, never scored as 0"},
            "interpretation": {"type": "string", "enum": ["explained estimate, not a judgement of quality"]}},
            "description": "with --composite: the MG-086 composite, equal to legacy midigenesis analyze"}}})js");
    c.sideEffect = "read";
    c.examples = {{{"studio", "analyze", "--all", "--input", "{song}", "--json"}, 0,
                   "every registered metric of the head (diagnostic, not quality; unknown values null)"},
                  {{"studio", "analyze", "--all", "--input", "{song}", "--seeds", "1,2", "--json"}, 0,
                   "seed statistics of every metric over seeds 1 and 2 of the attached plan"},
                  {{"studio", "analyze", "--composite", "--input", "{song}", "--json"}, 0,
                   "the baseline report plus the MG-086 composite of the head (explained estimate, not a judgement of quality)"},
                  {{"studio", "analyze", "--input", "{song}", "--seeds", "0", "--json"}, 2, "seed 0 is a usage error"}};
    return c;
}

CatalogInfo metricsCatalog() {
    CatalogInfo c;
    std::string params = fill(kAnalyzeParams, {{"@ADDR@", kAddressProps}, {"@REALISE@", ""}});  // no realisation options
    // metrics has no --all (it always covers the whole registry)
    const auto pos = params.find("\"all\"");
    const auto end = params.find("\"seeds\"");
    params.erase(pos, end - pos);
    // MG-1871: --smf-roundtrip, the metrics of the song beside those of its re-read Standard MIDI File.
    params.erase(params.size() - 2);
    params += R"js(, "smf_roundtrip": {"type": "boolean", "description": "also write the song as the MIDI file studio export --format mid writes, read it back as --input FILE.mid does, and list every metric of both side by side (not with --seeds)"}}})js";
    c.params = schemaOf(params.c_str());
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "interpretation", "source", "registry_size", "known", "values", "unknown", "statistic"],
        "properties": {"schema": {"type": "string", "enum": ["mg.studio.metrics/1"]},
        "interpretation": {"type": "string", "enum": ["diagnostic, not quality"]},
        "source": {"type": "object"}, "registry_size": {"type": "integer", "minimum": 0}, "known": {"type": "integer", "minimum": 0},
        "values": {"type": "object", "description": "metric id -> number, or null when unknown (never 0)"},
        "unknown": {"type": "array", "items": {"type": "string"}}, "statistic": {"type": "string"},
        "engine_swaps_by_seed": {"type": "array", "items": {"type": "object"}, "description": "--seeds only, one entry for each listed seed: the number of parts of a section that another engine than the asked one played, or none (engine_swap_count, also 0), and the list when there are any (engine_swaps)"},
        "smf_roundtrip": {"type": "object", "required": ["schema", "interpretation", "smf_bytes", "smf_sha256", "changed_count", "rows", "table"],
            "description": "with --smf-roundtrip (MG-1871): every registered metric of the song and of its re-read MIDI file",
            "properties": {"schema": {"type": "string", "enum": ["mg.studio.smf_roundtrip_metrics/1"]},
            "interpretation": {"type": "string", "enum": ["diagnostic, not quality"]},
            "smf_bytes": {"type": "integer", "minimum": 0}, "smf_sha256": {"type": "string"},
            "changed_count": {"type": "integer", "minimum": 0},
            "rows": {"type": "array", "items": {"type": "object", "required": ["id", "changed"],
                "description": "also original and reread, always present: numbers, or null when unknown (never 0)", "properties": {
                "id": {"type": "string"},
                "changed": {"type": "boolean", "description": "exactly one side unknown, or both known and unequal"}}}},
            "table": {"type": "array", "items": {"type": "string"}, "description": "header, then one line per row: metric | original | re-read | changed"}}}}})js");
    c.sideEffect = "read";
    c.examples = {{{"studio", "metrics", "--input", "{song}", "--json"}, 0, "metric id -> value (null when unknown) for the head"},
                  {{"studio", "metrics", "--input", "{song}", "--smf-roundtrip", "--json"}, 0,
                   "every metric of the head beside the same metric of its re-read MIDI file, changed ones marked"},
                  {{"studio", "metrics", "--input", "{song}", "--seeds", "1", "--smf-roundtrip", "--json"}, 2,
                   "--smf-roundtrip with --seeds is refused with studio.usage.smf_roundtrip"}};
    return c;
}

CatalogInfo albumCatalog(const char* params, const char* output, std::string sideEffect, std::vector<CatalogExample> examples,
                         std::vector<std::string> outcomes) {
    CatalogInfo c;
    c.params = schemaOf(params);
    c.output = schemaOf(fill(output, {{"@ALBUM@", kAlbumRevSchema}, {"@FILES@", kFilesSchema}}).c_str());
    c.sideEffect = std::move(sideEffect);
    c.examples = std::move(examples);
    c.outcomes = std::move(outcomes);
    return c;
}

CommandRow row(std::string name, std::string summary, std::function<bool(const Json&)> writes, bool persistent, std::vector<int> codes,
               Handler h, CatalogInfo info) {
    CommandRow r{std::move(name), std::move(summary), std::move(writes), persistent, std::move(codes), std::move(h)};
    r.catalog = std::move(info);
    return r;
}

}  // namespace

// MG-2204: the export manifest schema id, shared with the album cue-sheet and transition commands.
const char* exportManifestSchema() { return kExportManifestSchema; }

void addAlbumExportCommands(Registry& r) {
    r.add(row("export", "the studio's export of one revision (--format mid|musicxml|mgproj|archive|package|production|wav --out DIR) plus a manifest",
              nullptr, false, {0, 1, 2, 3, 4, 5, 6, 7}, cmdExport, exportCatalog()));
    {
        CommandRow verify = row("export verify", "MG-3524: check that an exported MIDI file and its export report are from the same export (--file song.mid); read-only",
                                nullptr, false, {0, 1, 2, 3, 4, 5}, cmdExportVerify, exportVerifyCatalog());
        verify.songOptional = true;
        r.add(std::move(verify));
    }
    {
        CommandRow analyze = row("analyze", "registry metrics of one revision (--all: every registered metric; --seeds LIST; --mgl FILE; --composite [--weights NAME]: the MG-086 composite; --trace FILE with --all: marked repeats from an occurrence sidecar); diagnostic, not quality",
                                 nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdAnalyze, analyzeCatalog());
        analyze.valueOptions = {"trace"};  // MG-2996: here --trace takes the sidecar file (elsewhere it is a flag)
        r.add(std::move(analyze));
    }
    r.add(row("metrics", "metric id -> value (null when unknown) of one revision (--seeds LIST: means); diagnostic, not quality", nullptr,
              false, {0, 1, 2, 3, 4, 5, 7}, cmdMetrics, metricsCatalog()));

    const std::vector<int> albumCodes = {0, 1, 2, 3, 4, 5, 7};
    r.add(row("album create", "create the workspace album (--file ALBUM.json, or --title T --keys \"C major,A minor\" [--tracks N] [--track-titles \"A,B\"]: the bible and a planned track list)",
              [](const Json&) { return true; }, true, albumCodes, cmdAlbumCreate,
              albumCatalog(R"js({"type": "object", "additionalProperties": false, "properties": {
                  "file": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "mg.album/1 JSON file"},
                  "title": {"type": "string", "minLength": 1, "maxLength": 128}, "keys": {"type": "string", "minLength": 1, "maxLength": 200,
                  "description": "album keys, comma-separated, e.g. C_major,A_minor"},
                  "tracks": {"type": "string", "minLength": 1, "maxLength": 3, "pattern": "^[0-9]+$", "description": "MG-1724: number of planned tracks (1..16), written with the bible"},
                  "track_titles": {"type": "string", "minLength": 1, "maxLength": 2200, "description": "MG-1724: planned track titles, comma-separated, in album order"},
                  "reason": {"type": "string", "minLength": 1, "maxLength": 2000}}})js",
                           R"js({"type": "object", "required": ["outcome", "album"], "properties": {"outcome": {"type": "string", "enum": ["created"]},
                  "album": @ALBUM@, "track_list": {"type": "array", "description": "MG-1724: the planned tracks (only with --tracks or --track-titles)", "items": {"type": "object",
                  "properties": {"id": {"type": "string"}, "title": {"type": "string"}, "key": {"type": "string"}, "tempo": {"type": "integer"},
                  "energy": {"type": "number"}, "slot": {"type": "string"}},
                  "required": ["id", "title", "key", "tempo", "energy", "slot"]}}}})js",
                           "write",
                           {{{"studio", "album", "create", "--project", "{project}", "--title", "Demo", "--keys", "C_major", "--json"}, 0,
                             "create a one-key album in the song workspace"},
                            {{"studio", "album", "create", "--project", "{project}", "--json"}, 2,
                             "without --file or --title and --keys the command is refused"}},
                           {"created"})));
    r.add(row("album add-track", "add a track from an MGL plan (--mgl FILE) or a song file (--song FILE) as its own branch and song version (--id ID [--album-base TOKEN])",
              [](const Json&) { return true; }, true, albumCodes, cmdAlbumAddTrack,
              albumCatalog(R"js({"type": "object", "additionalProperties": false, "required": ["id"], "properties": {
                  "mgl": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the track's MGL plan (needs KEY); exactly one of mgl and song"},
                  "song": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the track as a song file: .mgproj (e.g. from lab plant --out), .mid/.midi, or .mgl/.json compiled at --compile-seed; key and tempo from the plan, else the song's declared key and initial tempo; exactly one of mgl and song"},
                  "compile_seed": {"type": "string", "minLength": 1, "maxLength": 18, "pattern": "^[0-9]+$", "description": "MGL compile seed of an MGL --song (default 20261203, the lab default)"},
                  "id": {"type": "string", "minLength": 1, "maxLength": 32, "pattern": "^[a-z0-9][a-z0-9-]*$"},
                  "title": {"type": "string", "minLength": 1, "maxLength": 128},
                  "slot": {"type": "string", "enum": ["opener", "up", "down", "closer", "unassigned"]},
                  "album_base": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album token the change is prepared against, default the head"},
                  "reason": {"type": "string", "minLength": 1, "maxLength": 2000}}})js",
                           R"js({"type": "object", "required": ["outcome", "album", "branch", "branch_id", "song_revision", "plan"], "properties": {
                  "outcome": {"type": "string", "enum": ["added"]},
                  "engine_swaps": {"type": "array", "items": {"type": "object"}, "description": "when another engine wrote a part of the song, or a part is silent: track, section, asked, played, silent, code, reason, message"},
                  "album": @ALBUM@, "branch": {"type": "string"},
                  "branch_id": {"type": "string"}, "song_revision": {"type": "string"},
                  "plan": {"type": "object", "description": "the track's planned key, tempo and energy (kept as planned), the song's own values, the song version they were read from and which of key and tempo differ"}}})js",
                           "write",
                           {{{"studio", "album", "add-track", "--project", "{project}", "--mgl", "{song}", "--id", "one", "--json"}, 7,
                             "without an album the track is refused with ws.album.none"},
                            {{"studio", "album", "add-track", "--project", "{project}", "--song", "{song}", "--id", "one", "--json"}, 7,
                             "a song file as the track; without an album it is refused with ws.album.none"},
                            {{"studio", "album", "add-track", "--project", "{project}", "--mgl", "{song}", "--song", "{song}", "--id", "one", "--json"}, 2,
                             "--mgl and --song together are refused (give exactly one)"}},
                           {"added"})));
    r.add(row("album order", "propose the album order by its arc template; --apply stores it as a new album revision",
              [](const Json& p) { return p["apply"].asBool(); }, true, albumCodes, cmdAlbumOrder,
              albumCatalog(R"js({"type": "object", "additionalProperties": false, "properties": {
                  "apply": {"type": "boolean", "description": "store the proposed order"},
                  "album_base": {"type": "string", "minLength": 1, "maxLength": 128},
                  "reason": {"type": "string", "minLength": 1, "maxLength": 2000}}})js",
                           R"js({"type": "object", "required": ["outcome", "sequence", "applied", "album"], "properties": {
                  "outcome": {"type": "string", "enum": ["previewed", "applied"]}, "sequence": {"type": "object"},
                  "applied": {"type": "boolean"}, "album": @ALBUM@}})js",
                           "write",
                           {{{"studio", "album", "order", "--project", "{project}", "--json"}, 7, "without an album nothing can be ordered"}},
                           {"previewed", "applied"})));
    r.add(row("album check", "palette and order results of the album (outcome pass|fail; guards, not quality)", nullptr, true, albumCodes,
              cmdAlbumCheck,
              albumCatalog(R"js({"type": "object", "additionalProperties": false, "properties": {
                  "album_revision": {"type": "string", "minLength": 1, "maxLength": 128, "description": "an earlier album revision token"}}})js",
                           R"js({"type": "object", "required": ["outcome", "album", "order", "palette", "note"], "properties": {
                  "outcome": {"type": "string", "enum": ["pass", "fail"]}, "album": @ALBUM@,
                  "order": {"type": "object", "description": "arc template rules, violations, findings, key flow"},
                  "palette": {"type": "object", "required": ["status", "palette_programs", "tracks", "unused_parts"], "properties": {
                      "status": {"type": "string", "enum": ["checked", "not_applicable"]},
                      "palette_programs": {"type": "array", "items": {"type": "integer"}},
                      "tracks": {"type": "array", "items": {"type": "object", "required": ["id", "outcome", "programs", "off_palette"], "properties": {
                          "id": {"type": "string"}, "outcome": {"type": "string", "enum": ["pass", "fail", "not_applicable"]},
                          "programs": {"type": "array", "items": {"type": "integer"}},
                          "off_palette": {"type": "array", "items": {"type": "integer"}}}}},
                      "unused_parts": {"type": "array", "items": {"type": "string"}}}},
                  "links": {"type": "object", "required": ["status", "reason"], "description": "figures shared by songs, declared in the bible or not; never changes the outcome", "properties": {
                      "status": {"type": "string", "enum": ["measured", "not_applicable"]}, "reason": {"type": "string"},
                      "declared": {"type": "integer", "description": "declared motifs found in two or more songs"},
                      "undeclared": {"type": "integer", "description": "shared figures that the bible does not declare"},
                      "pairs": {"type": "array", "items": {"type": "array", "items": {"type": "string"}}},
                      "pairs_complete": {"type": "boolean"}, "figures": {"type": "array", "items": {"type": "object"}},
                      "not_measured": {"type": "array", "items": {"type": "string"}}}},
                  "slot_fields": {"type": "object", "required": ["outcome", "tracks", "note"], "description": "only when a track states brightness, metre, form_template, bars, motif or transform; a fail here makes the outcome fail", "properties": {
                      "outcome": {"type": "string", "enum": ["pass", "fail", "not_measured"]}, "note": {"type": "string"},
                      "tracks": {"type": "array", "items": {"type": "object", "required": ["id", "fields"], "properties": {"id": {"type": "string"},
                      "fields": {"type": "array", "items": {"type": "object", "required": ["field", "outcome", "wanted", "found", "reason"], "properties": {
                          "field": {"type": "string"}, "outcome": {"type": "string", "enum": ["pass", "fail", "not_measured"]},
                          "wanted": {"type": "string"}, "found": {"type": "string"}, "reason": {"type": "string"}}}}}}}}},
                  "note": {"type": "string"}}})js",
                           "read",
                           {{{"studio", "album", "check", "--project", "{project}", "--json"}, 7, "without an album there is nothing to check"}},
                           {"pass", "fail"})));
    r.add(row("album export", "the album store's export bundle (one .mid and .mgl per track, manifest.json) plus an export manifest (--out DIR)",
              nullptr, true, {0, 1, 2, 3, 4, 5, 6, 7}, cmdAlbumExport,
              albumCatalog(R"js({"type": "object", "additionalProperties": false, "required": ["out"], "properties": {
                  "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "existing output folder outside the project"},
                  "album_revision": {"type": "string", "minLength": 1, "maxLength": 128},
                  "overwrite": {"type": "boolean"},
                  "replace_changed": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "comma-separated album file names changed since the last export that --overwrite may replace"}}})js",
                           R"js({"type": "object", "required": ["outcome", "format", "album", "files", "manifest", "engine_version", "written"], "properties": {
                  "outcome": {"type": "string", "enum": ["exported"]}, "format": {"type": "string"}, "album": @ALBUM@,
                  "files": @FILES@, "manifest": {"type": "object"}, "engine_version": {"type": "string"}, "written": {"type": "boolean"}}})js",
                           "read",
                           {{{"studio", "album", "export", "--project", "{project}", "--out", "{outdir}", "--json"}, 7,
                             "without an album there is nothing to export"}},
                           {"exported"})));
    r.add(row("album lanes", "show the album's DAW lane layout, store one (--set industrial-26 or a layout file) or remove it (--clear)",
              [](const Json& p) { return p["set"].isString() || p["clear"].asBool(); }, true, albumCodes, cmdAlbumLanes,
              albumCatalog(R"js({"type": "object", "additionalProperties": false, "properties": {
                  "set": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "a shipped layout name or a layout file (midigenesis lanes copy); the album keeps its own copy"},
                  "clear": {"type": "boolean", "description": "remove the stored layout"},
                  "album_base": {"type": "string", "minLength": 1, "maxLength": 128},
                  "reason": {"type": "string", "minLength": 1, "maxLength": 2000}}})js",
                           R"js({"type": "object", "required": ["outcome", "album"],
                  "description": "also lane_layout, always present: the stored mg.daw_layout document (object), or null", "properties": {
                  "outcome": {"type": "string", "enum": ["shown", "set", "cleared"]}, "album": @ALBUM@}})js",
                           "write",
                           {{{"studio", "album", "lanes", "--project", "{project}", "--json"}, 7, "without an album there is no layout to show"}},
                           {"shown", "set", "cleared"})));
    r.add(row("album export-lanes", "one MIDI file per song on the lanes of the album's layout, every lane in every file, plus a manifest (--out DIR)",
              nullptr, true, {0, 1, 2, 3, 4, 5, 6, 7}, cmdAlbumExportLanes,
              albumCatalog(R"js({"type": "object", "additionalProperties": false, "required": ["out"], "properties": {
                  "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "existing output folder outside the project; existing files are never replaced"},
                  "album_revision": {"type": "string", "minLength": 1, "maxLength": 128},
                  "keep_sounds": {"type": "boolean", "description": "keep program changes, bank selects and a volume and pan set once (at most 15 lanes besides the drums)"},
                  "exclude_muted": {"type": "boolean"},
                  "assign": {"type": "string", "minLength": 3, "maxLength": 8192, "description": "PART=LANE,...: in every song the part with this name goes to this lane"}}})js",
                           R"js({"type": "object", "required": ["outcome", "format", "album", "files", "lanes", "manifest", "engine_version", "written"], "properties": {
                  "outcome": {"type": "string", "enum": ["exported"]}, "format": {"type": "string"}, "album": @ALBUM@,
                  "files": @FILES@, "lanes": {"type": "object", "description": "mg.lane_album/1: per song, where every part went"},
                  "manifest": {"type": "object"}, "engine_version": {"type": "string"}, "written": {"type": "boolean"}}})js",
                           "read",
                           {{{"studio", "album", "export-lanes", "--project", "{project}", "--out", "{outdir}", "--json"}, 7,
                             "without an album there is nothing to export"}},
                           {"exported"})));
}

}  // namespace mg::studio
