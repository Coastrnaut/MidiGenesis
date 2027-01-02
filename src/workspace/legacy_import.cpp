// Legacy import (MG-333). See include/midigenesis/workspace/legacy_import.h and
// specs/333-mg-333-legacy-import/contracts/legacy-import.md.
#include "midigenesis/workspace/legacy_import.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <map>

#include "midigenesis/composer/song_text.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/key_text.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/blob_store.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/theory/opened_song.h"

namespace mg::ws {

namespace {

constexpr std::size_t kMaxFileNameBytes = 200;

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string pointerToken(const std::string& key) {
    std::string out;
    for (char c : key) {
        if (c == '~') out += "~0";
        else if (c == '/') out += "~1";
        else out += c;
    }
    return out;
}

void diff(const Json& a, const Json& b, const std::string& at, std::vector<std::string>& out) {
    if (a.isObject()) {
        if (!b.isObject()) return;  // a type change is not a dropped key
        for (const auto& [k, v] : a.asObject()) {
            const std::string path = at + "/" + pointerToken(k);
            if (!b.contains(k)) out.push_back(path);
            else diff(v, b[k], path, out);
        }
    } else if (a.isArray()) {
        if (!b.isArray()) return;
        const auto& aa = a.asArray();
        const auto& ba = b.asArray();
        for (std::size_t i = 0; i < aa.size(); ++i) {
            const std::string path = at + "/" + std::to_string(i);
            if (i >= ba.size()) out.push_back(path);
            else diff(aa[i], ba[i], path, out);
        }
    }
}

std::string fileNameOf(const std::string& path) {
    std::string n = pathToUtf8(pathFromUtf8(path).filename());
    if (n.size() > kMaxFileNameBytes) n.resize(kMaxFileNameBytes);
    return n;
}

std::string stemOf(const std::string& path) { return pathToUtf8(pathFromUtf8(path).stem()); }

template <class T>
Result<T> readFail(const Error& e) {
    return Result<T>::fail("ws.import.read", e.code + ": " + e.message);
}

Result<LegacyRead> finish(LegacyRead r, Composition score, const std::string& path) {
    // MG-829 (R6-253): tracks without a usable id (older files) get ids in stored order; names and locks are kept.
    assignMissingTrackIds(score);
    r.title = score.title.empty() ? stemOf(path) : score.title;
    const std::string stored = toJson(score).dump();
    // MG-2445: a song larger than one stored song may hold is refused here, before any caller creates a target (the
    // blob store would refuse the same bytes at the save, ws.blob.too_large).
    if (stored.size() > kMaxBlobBytes)
        return Result<LegacyRead>::fail("ws.import.too_large", "The song is larger than " + std::to_string(kMaxBlobBytes / (1024u * 1024u)) +
                                                                   " MiB once stored, the most one song may hold; nothing was imported.");
    r.scoreHash = contentHash(BlobKind::Score, stored);
    auto env = envelopeFromScore(std::move(score));
    if (!env.ok()) return env.error();
    r.envelope = std::move(env).take();
    if (r.dropped.size() > kMaxReportedDrops) {
        const std::size_t more = r.dropped.size() - kMaxReportedDrops;
        r.dropped.resize(kMaxReportedDrops);
        r.dropped.push_back({"report.truncated", std::to_string(more) + " more dropped items not listed"});
    }
    return r;
}

std::string lockHashOf(const RevisionEnvelope& e) {
    auto enc = encodeEnvelope(e);
    return enc.ok() ? enc->locks.hash : std::string();
}

std::string kindLabel(LegacyFormat f) { return std::string(legacyFormatName(f)); }

}  // namespace

std::string_view legacyFormatName(LegacyFormat f) {
    switch (f) {
        case LegacyFormat::Project: return "mgproj";
        case LegacyFormat::Midi: return "midi";
        case LegacyFormat::Mgl: return "mgl";
        case LegacyFormat::Journal: return "journal";
        case LegacyFormat::SongText: return "songtext";
        case LegacyFormat::MusicXml: return "musicxml";
    }
    return "mgproj";
}

std::optional<LegacyFormat> legacyFormatFromName(std::string_view name) {
    for (auto f : {LegacyFormat::Project, LegacyFormat::Midi, LegacyFormat::Mgl, LegacyFormat::Journal, LegacyFormat::SongText})
        if (legacyFormatName(f) == name) return f;
    return std::nullopt;
}

std::optional<LegacyFormat> legacyFormatForPath(const std::string& path) {
    const std::string ext = lower(pathToUtf8(pathFromUtf8(path).extension()));
    if (ext == ".mgproj") return LegacyFormat::Project;
    if (ext == ".mid" || ext == ".midi") return LegacyFormat::Midi;
    if (ext == ".mgl" || ext == ".json") return LegacyFormat::Mgl;
    if (ext == ".txt") return LegacyFormat::SongText;
    return std::nullopt;
}

std::vector<std::string> droppedJsonPaths(const Json& original, const Json& kept) {
    std::vector<std::string> out;
    diff(original, kept, "", out);
    return out;
}

std::string importScope(const LegacyRead& r) {
    std::string s = "import " + kindLabel(r.format) + " " + r.fileName + " sha256=" + r.sourceSha256 + " score=" + r.scoreHash +
                    " dropped=" + std::to_string(r.dropped.size());
    if (s.size() > kMaxScopeBytes) s.resize(kMaxScopeBytes);
    return s;
}

std::vector<std::string> songWarnings(const LegacyRead& r) {
    std::vector<std::string> out;
    const auto about = [](const std::string& warning, const std::string& code) { return warning.rfind(code + ":", 0) == 0; };
    for (const std::string& w : r.warnings)
        if (r.format == LegacyFormat::Mgl ? !about(w, mgl::kVoicingHeardCode) : r.format == LegacyFormat::Midi && about(w, midi::kTracksLeftOut))
            out.push_back(w);
    return out;
}

// MG-1871: the MIDI branch of readLegacy over bytes already in memory (`path` names the source: file name and title).
Result<LegacyRead> readLegacyMidiBytes(const std::vector<std::uint8_t>& bytes, const std::string& path, const midi::OpenOptions& open) {
    LegacyRead r;
    r.format = LegacyFormat::Midi;
    r.fileName = fileNameOf(path);
    r.sourceSha256 = sha256Hex(bytes);
    auto opened = midi::openSong(bytes, path, open);
    if (!opened.ok()) return readFail<LegacyRead>(opened.error());
    r.sourceVersion = "smf format " + std::to_string(opened->format);  // MG-878
    const midi::ImportReport& rep = opened->report;
    if (rep.droppedSysEx > 0) r.dropped.push_back({"midi.sysex", std::to_string(rep.droppedSysEx) + " SysEx message(s) not preserved"});
    if (rep.droppedMeta > 0) r.dropped.push_back({"midi.meta", std::to_string(rep.droppedMeta) + " unsupported meta event(s) not preserved"});
    if (rep.unmatchedNoteOffs > 0)
        r.dropped.push_back({"midi.unmatched_note_off", std::to_string(rep.unmatchedNoteOffs) + " note-off(s) without a matching note-on ignored"});
    for (const midi::SmfLoss& loss : opened->losses) r.dropped.push_back({loss.code, loss.message});  // MG-1604
    if (rep.danglingNoteOns > 0 && !open.lenient)
        r.dropped.push_back({"midi.dangling_note_on", std::to_string(rep.danglingNoteOns) + " note-on(s) without a note-off closed at the track end"});
    std::map<std::string, int> codes;
    for (const auto& w : rep.warnings)
        if (!midi::isPlacedImportWarning(w.code) && !midi::isOpenNote(w.code)) ++codes[w.code];
    for (const auto& w : rep.warnings) {
        if (midi::isPlacedImportWarning(w.code)) r.warnings.push_back(midi::describeImportWarning(w));  // MG-879, MG-1606: one line each, with its place
        if (w.code == midi::kReleaseVelocity) r.dropped.push_back({"midi.release_velocity", w.message});  // MG-1604
        else if (midi::isOpenNote(w.code)) r.warnings.push_back(w.code + ": " + w.message);  // MG-2234, MG-1602
    }
    for (const auto& [code, n] : codes) r.warnings.push_back(code + " x" + std::to_string(n));
    for (std::string& remark : theory::completeOpenedSong(opened->song, rep.tracksWithoutProgram, rep.sounds ? &*rep.sounds : nullptr)) r.warnings.push_back(std::move(remark));  // MG-3549, MG-3552
    return finish(std::move(r), std::move(opened->song), path);
}

Result<LegacyRead> readLegacy(const std::string& path, LegacyFormat format, std::uint64_t seed, gen::EngineMode engineMode,
                              gen::EngineFamily family, const midi::OpenOptions& open, bool guardPadBass) {
    using R = Result<LegacyRead>;
    LegacyRead r;
    r.format = format;
    r.fileName = fileNameOf(path);
    switch (format) {
        case LegacyFormat::Project: {
            auto text = readText(path, kMaxProjectFileBytes);
            if (!text.ok() && text.error().code == "io.too_large")  // MG-2445: name the limit, no path
                return R::fail("ws.import.too_large", "The project file is " + std::to_string([&] { std::error_code ec; const auto n = std::filesystem::file_size(pathFromUtf8(path), ec); return ec ? std::uintmax_t{0} : n; }()) + " bytes, larger than " +
                                                          std::to_string(kMaxProjectFileBytes / (1024u * 1024u)) +
                                                          " MiB, the most a project file may hold; nothing was imported.");
            if (!text.ok()) return readFail<LegacyRead>(text.error());
            r.sourceSha256 = sha256Hex(text.value());
            auto score = loadProject(path);  // the legacy loader is the oracle
            if (!score.ok()) return readFail<LegacyRead>(score.error());
            r.sourceVersion = "formatVersion 1";  // MG-878: loadProject accepts only formatVersion 1
            // Dropped keys: the parsed project body against the reserialized legacy-loaded score.
            const std::string& s = text.value();
            const auto nl = s.find('\n');
            std::string body = nl == std::string::npos ? std::string() : s.substr(nl + 1);
            if (!body.empty() && body.back() == '\n') body.pop_back();
            auto original = Json::parse(body, projectJsonLimits());  // the loader's bounds (MG-551 follow-up)
            if (original.ok()) {
                // MG-4911: a file of song version 0 keeps its tempo and ticks per quarter in "bpm" and "ppq"; without a
                // "time" they are read (migrateCompositionJson), so only a value that is no number is named.
                const Json& o = original.value();
                const bool versionZero = o["schemaVersion"].isInt() && o["schemaVersion"].asInt() == 0 && !o.contains("time");
                for (const auto& p : droppedJsonPaths(o, toJson(score.value()))) {
                    const bool bpm = versionZero && p == "/bpm", ppq = versionZero && p == "/ppq";
                    if ((bpm && o["bpm"].isNumber()) || (ppq && o["ppq"].isNumber())) continue;
                    r.dropped.push_back({p, bpm   ? "the tempo is not a number; 120 BPM is used instead"
                                            : ppq ? "the ticks per quarter note are not a number; 480 is used instead"
                                                  : "field not read by the v1 score model; not imported"});
                }
            }
            return finish(std::move(r), std::move(score).take(), path);
        }
        case LegacyFormat::Midi: {
            auto bytes = midi::readMidiFile(path);
            if (!bytes.ok()) return readFail<LegacyRead>(bytes.error());
            return readLegacyMidiBytes(bytes.value(), path, open);  // MG-1871: the one MIDI reader of --input FILE.mid
        }
        case LegacyFormat::Mgl: {
            auto text = readText(path);
            if (!text.ok()) return readFail<LegacyRead>(text.error());
            r.sourceSha256 = sha256Hex(text.value());
            r.planHoldsKey = planTextHoldsKey(text.value());
            auto parsed = mgl::parseAny(text.value());
            auto planError = [](const std::vector<mgl::Diagnostic>& ds) {
                std::string m;
                int n = 0;
                for (const auto& d : ds) {
                    if (d.severity != mgl::Severity::Error) continue;
                    if (n++ < 5) m += (m.empty() ? "" : "; ") + d.code + ": " + d.message;
                }
                return R::fail("ws.import.plan", "the plan has errors and was not imported: " + m);
            };
            if (!parsed.ok()) return planError(parsed.diagnostics);
            mgl::CompileOptions o;
            o.seed = seed;
            o.engineMode = engineMode;  // MG-891: the realisation only
            o.engineFamily = family;  // MG-897
            o.guardPadBass = guardPadBass;  // MG-1544
            auto compiled = mgl::compile(*parsed.document, o);
            if (!compiled.ok()) return planError(compiled.diagnostics);
            r.familyCounts = compiled.familyCounts;
            r.engineSwaps = mgl::engineSwaps(compiled);
            for (const auto& d : compiled.diagnostics)
                if (d.code == "mgl.compile.no_sections") r.planHasNoSections = true;  // MG-1830: `midigenesis_ws import` refuses it
            for (const auto& d : compiled.diagnostics)
                if (d.severity == mgl::Severity::Warning || d.code == mgl::kVoicingHeardCode) r.warnings.push_back(d.code + ": " + d.message);
            mgl::Project project{*parsed.document, *compiled.composition};
            const Composition score = project.score;
            r.title = score.title.empty() ? stemOf(path) : score.title;
            r.scoreHash = contentHash(BlobKind::Score, toJson(score).dump());
            auto env = envelopeFromProject(project);
            if (!env.ok()) return env.error();
            r.envelope = std::move(env).take();
            return r;
        }
        case LegacyFormat::SongText: {  // MG-3545
            auto bytes = midi::readFileBytes(path, songtext::Limits{}.maxBytes);
            if (!bytes.ok()) return readFail<LegacyRead>(bytes.error());
            r.sourceSha256 = sha256Hex(bytes.value());
            auto read = songtext::read(std::string(bytes.value().begin(), bytes.value().end()));
            if (!read.ok()) return readFail<LegacyRead>(read.error());
            for (const auto& n : read.value().notes) {
                if (!n.leftOut) r.warnings.push_back(songtext::describe(n));
                else r.dropped.push_back({n.line > 0 ? "line " + std::to_string(n.line) : "text", n.text.empty() ? n.what : n.what + "   [" + n.text + "]"});
            }
            return finish(std::move(r), std::move(read.value().song), path);
        }
        case LegacyFormat::MusicXml: {  // MG-2319: an edited score (ws reimport only)
            auto bytes = midi::readFileBytes(path);
            if (!bytes.ok()) return readFail<LegacyRead>(bytes.error());
            r.sourceSha256 = sha256Hex(bytes.value());
            auto read = exporter::readMusicXml(std::string(bytes.value().begin(), bytes.value().end()));
            if (!read.ok()) return readFail<LegacyRead>(read.error());
            for (const auto& f : read.value().notRead) r.dropped.push_back({"musicxml." + f.kind, f.text()});
            for (const auto& f : read.value().notation) r.warnings.push_back(f.kind + ": " + f.text());
            return finish(std::move(r), std::move(read.value().song), path);
        }
        case LegacyFormat::Journal: {
            auto text = readText(path);
            if (text.ok()) {
                r.sourceSha256 = sha256Hex(text.value());
            } else {  // MG-4496: a journal above the reading limit still gives its newest song
                if (text.error().code != "io.too_large") return readFail<LegacyRead>(text.error());
                auto digest = sha256File(path);
                if (!digest.ok()) return readFail<LegacyRead>(digest.error());
                r.sourceSha256 = digest.value().first;
            }
            auto score = RecoveryJournal(path).recoverLatest();
            if (!score.ok())
                return R::fail("ws.import.journal", "the recovery journal holds no complete snapshot (" + score.error().message + ")");
            r.warnings.push_back("only the last complete journal snapshot is imported; earlier snapshots and a torn tail are not");
            return finish(std::move(r), std::move(score).take(), path);
        }
    }
    return R::fail("ws.import.format", "unknown legacy format");
}

Result<ImportOutcome> importLegacy(WorkspaceService& svc, const std::optional<LegacyRead>& primary,
                                   const std::optional<LegacyRead>& journal, const Actor& caller) {
    using R = Result<ImportOutcome>;
    if (!primary && !journal) return R::fail("ws.import.none", "nothing to import: give a project, MIDI file, plan or journal");
    if ((primary && primary->planHoldsKey) || (journal && journal->planHoldsKey))
        return R::fail("ws.plan.key_text", keyIssueText("plan text"));  // MG-5023: a version can't be changed later
    auto hist = svc.history("main", 2);
    if (!hist.ok()) return hist.error();
    auto branches = svc.branches();
    if (!branches.ok()) return branches.error();
    if (hist->size() != 1 || branches->size() != 1)
        return R::fail("ws.import.not_empty", "imports go only into a new workspace; this one already holds versions");
    auto initial = svc.snapshot("main");
    if (!initial.ok()) return initial.error();
    const std::string initialLocks = lockHashOf(initial->envelope);

    // Both changes start from the initial version: main holds nothing else yet, and the recovered draft forks from it.
    auto changeOf = [&](const LegacyRead& src) {
        ChangeRequest req;
        req.branch = "main";
        req.baseToken = initial->token.str();
        req.proposed = src.envelope;
        if (lockHashOf(src.envelope) != initialLocks) req.kind = ChangeKind::LockChange;  // required for any lock change
        else if (src.format == LegacyFormat::Mgl) req.kind = ChangeKind::MglCompile;
        else req.kind = ChangeKind::ManualEdit;
        req.reason = "import " + kindLabel(src.format) + " " + src.fileName;
        if (req.reason.size() > kMaxReasonBytes) req.reason.resize(kMaxReasonBytes);
        req.scope = importScope(src);
        return req;
    };

    ImportOutcome out;
    const LegacyRead& mainSrc = primary ? *primary : *journal;
    auto m = svc.commit(changeOf(mainSrc), caller);
    if (!m.ok()) return m.error();
    out.main = m.value();
    if (primary && journal) {
        // MG-4256: the recovered draft and its version in one step, or no draft
        auto rc = svc.commitOnNewBranch(kRecoveredBranchName, BranchKind::Draft, initial->revision.id.str(), changeOf(*journal), caller);
        if (!rc.ok()) return rc.error();
        out.recovered = rc.value();
    }
    return out;
}

}  // namespace mg::ws
