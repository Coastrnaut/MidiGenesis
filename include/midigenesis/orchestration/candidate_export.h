#pragma once
// Candidate export (MG-510). Contract: specs/510-mg-510-candidate-export/contracts/candidate-export.md.
// Exports a selected alternative or candidate version - by version id, branch name or named version - as Standard MIDI
// File, WAV (the built-in original oscillator renderer) and/or one bundle (a stored ZIP container holding the chosen
// files and the manifest), WITHOUT changing the workspace: the version is read and verified against the content
// identity the person saw, nothing is written to the store. Every export writes a manifest (schema
// mg.candidate-export/1) that ties the files to the exact version: workspace id, version id and sequence, branch, content
// and score hashes, author/role/provider, MG-363 record and MG-507 origin when known, main's token at export time, the
// export time and every file's name, kind, size and SHA-256. Manifests name files only, never folders or user paths.
// No overwrites: every target name is checked before anything is written, each file is written completely under a
// temporary name and then published with a hard link that fails when the name exists (a checked rename where hard
// links are unavailable), and a failure removes only the files this export created. Part of mg_core: no Qt, no network.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kCandidateExportSchema = "mg.candidate-export/1";

enum class ExportFormat { Midi, Wav, Bundle };
std::string_view exportFormatName(ExportFormat f);  // midi | wav | bundle

struct CandidateExportRequest {
    std::string version;       // "rev_..." id, branch name/id, or named version
    std::string expectedHash;  // envelope content hash the person saw (required)
    std::string directory;     // existing folder (UTF-8)
    std::string baseName;      // file stem; sanitized (no separators, reserved names or traversal)
    std::vector<ExportFormat> formats;  // at least one
    audio::RenderOptions audio;
    std::string failAfterFile;  // test hook: simulate a failure after publishing this file name
};

struct ExportedFile {
    std::string name;  // file name only
    std::string kind;  // midi | wav | manifest | bundle
    std::uint64_t bytes = 0;
    std::string sha256;
};

struct CandidateExportResult {
    std::string manifest;              // canonical manifest JSON (also written as <base>.manifest.json)
    std::vector<ExportedFile> files;   // every file written, manifest last
    ws::RevisionId revision;
    std::string contentHash;
    // MG-4292: each muted part written into the MIDI file (exporter::mutedPartLines, no option hint); shown by the panel,
    // never written into the manifest. Empty for a WAV-only export.
    std::vector<std::string> mutedParts;
};

// Errors: cand.export.request (no formats, empty base name, no expected hash), cand.export.folder (missing or not a
// folder), cand.export.exists (a target name is taken; nothing written), cand.export.io, ws.promote.hash (content
// differs from what was seen), ws.service.revision / ws.version.* / ws.merge.unknown (unresolvable version), audio.*.
Result<CandidateExportResult> exportCandidate(ws::WorkspaceService& service, const CandidateExportRequest& request, ws::UtcTime at);

// Names the export would write for `baseName` (sanitized), in writing order.
std::vector<std::string> exportFileNames(const std::string& baseName, const std::vector<ExportFormat>& formats);
// The first stem ("<base>", "<base>-2", ...) none of whose export names exist in `directory`.
std::string suggestFreeExportName(const std::string& directory, const std::string& baseName, const std::vector<ExportFormat>& formats);

struct ExportVerification {
    bool ok = false;
    std::vector<std::string> problems;  // missing file, size or digest mismatch, unreadable manifest
    std::string revision, contentHash;
};
// Recomputes every listed file's size and SHA-256 next to the manifest. Reads only.
ExportVerification verifyExport(const std::string& manifestPath);

}  // namespace mg::orch
