#pragma once
// Legacy import (MG-333). Contract: specs/333-mg-333-legacy-import/contracts/legacy-import.md; decision:
// docs/lab/engineering/rounds/round3/adr/0001-workspace.md (imports create a new revision in a workspace and never overwrite the original).
// Reads a v1 .mgproj project, a standard MIDI file, an MGL plan or an MG-122 recovery journal with the existing legacy
// readers (which stay the oracles), reports everything they do not carry over, and commits the result into a freshly
// created workspace through the workspace service as the person. Sources are only read. Only the file name and the
// SHA-256 of the source bytes are recorded, never a directory path. Part of mg_core: no Qt, no network; file access
// only through the existing core readers.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

inline constexpr const char* kRecoveredBranchName = "recovered-journal";
inline constexpr std::size_t kMaxReportedDrops = 200;

// MG-2319: MusicXml is read only by `ws reimport` (an edited score of a song); `ws import` does not offer it, so neither
// legacyFormatFromName nor legacyFormatForPath returns it.
enum class LegacyFormat { Project, Midi, Mgl, Journal, SongText, MusicXml };
std::string_view legacyFormatName(LegacyFormat f);  // mgproj | midi | mgl | journal | songtext | musicxml
std::optional<LegacyFormat> legacyFormatFromName(std::string_view name);
// By extension (case-insensitive): .mgproj, .mid/.midi, .mgl/.json, .txt (a song text, MG-3545). A journal is never inferred.
std::optional<LegacyFormat> legacyFormatForPath(const std::string& path);

struct DroppedItem {
    std::string where;  // JSON Pointer (project) or importer code (midi.sysex, midi.meta, ...), or "line N" (song text)
    std::string what;   // one sentence
};

struct LegacyRead {
    LegacyFormat format = LegacyFormat::Project;
    std::string fileName;      // last path component only
    std::string sourceSha256;  // of the exact source bytes
    std::string title;         // score title, else the file name without extension
    std::string sourceVersion; // MG-878: "formatVersion N" (project), "smf format N" (MIDI); empty when not recorded
    RevisionEnvelope envelope;
    std::string scoreHash;     // contentHash(Score, toJson(score).dump())
    std::vector<DroppedItem> dropped;
    std::vector<std::string> warnings;
    mgl::FamilyCounts familyCounts;  // MG-897: MGL plans only (zero otherwise)
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4262: MGL plans only; `warnings` has a sentence about each
    bool planHasNoSections = false;  // MG-1830: the plan compiled with mgl.compile.no_sections (MGL only); in memory only, never stored
    bool planHoldsKey = false;       // MG-5023: the plan text looks like it holds an access key; every caller that makes a version from it must refuse it (ws.plan.key_text), as importLegacy does
};

// Errors: ws.import.format, ws.import.read (legacy reader error passed through), ws.import.plan (MGL errors, with the
// diagnostics), ws.import.journal (no complete snapshot), ws.envelope.* (score fails workspace validation).
// MG-2445: ws.import.too_large (a project file over kMaxProjectFileBytes, or a song whose stored score text is over
// kMaxBlobBytes, any format), one plain sentence naming the limit, no path; refused before any caller touches a target.
// MG-891: `engineMode` is the realisation mode of an MGL plan (the --engine-mode of mgl compile); other formats ignore it.
// MG-897: `family` is the engine family an MGL plan is realised with (ignored for other formats); Declared (the default)
// leaves the import byte-identical to the import before MG-897.
// MG-1544: `guardPadBass` makes the notes of an MGL plan with the pad and bass guard (other formats hold their notes).
// MG-1604: `open` says how a MIDI file is opened (ignored for other formats); the losses of a lenient read are in `dropped`.
Result<LegacyRead> readLegacy(const std::string& path, LegacyFormat format, std::uint64_t seed = 1,
                              gen::EngineMode engineMode = gen::EngineMode::Default,
                              gen::EngineFamily family = gen::EngineFamily::Declared, const midi::OpenOptions& open = {},
                              bool guardPadBass = false);

// MG-4262, MG-4264: the warnings to pass on when the song joins an album: those of a compiled plan, and the tracks of a MIDI
// file that were not read. The other import remarks also come with good files and are left to the import commands.
std::vector<std::string> songWarnings(const LegacyRead& r);

// MG-1871: the MIDI branch of readLegacy over bytes already in memory; `path` names the source (file name and title).
// readLegacy(path, Midi) reads the file and returns exactly this.
Result<LegacyRead> readLegacyMidiBytes(const std::vector<std::uint8_t>& bytes, const std::string& path,
                                       const midi::OpenOptions& open = {});

// JSON Pointer paths of object keys present in `original` but absent from `kept` (arrays compared index-wise).
std::vector<std::string> droppedJsonPaths(const Json& original, const Json& kept);

// Bounded provenance summary stored as the version's scope: "import mgproj song.mgproj sha256=... dropped=N".
std::string importScope(const LegacyRead& r);

struct ImportOutcome {
    CommitResult main;
    std::optional<CommitResult> recovered;  // journal imported next to a primary source
};

// `svc` must hold only its initial version (ws.import.not_empty otherwise). The primary source (or the journal when
// there is no primary) becomes the next version of main; a journal next to a primary becomes the head of the draft
// branch "recovered-journal" forked from the initial version (never merged). Kind: lock_change when the score carries
// locks (the service requires it for any lock-summary change), mgl_compile for plans, manual_edit otherwise.
// Errors: ws.import.none, ws.import.not_empty, service errors.
Result<ImportOutcome> importLegacy(WorkspaceService& svc, const std::optional<LegacyRead>& primary,
                                   const std::optional<LegacyRead>& journal, const Actor& caller);

}  // namespace mg::ws
