#pragma once
// MG-524 export assistant (Qt-free). It guides an export of the full song MIDI, one MIDI file per track, the stem
// metadata (stems.json and the DAW import checklist) and audio previews (a WAV of the song and of each track) into
// <parentDir>/<name>/.
//
// Planning writes nothing. It lists every file and marks the ones that already exist, using the same names as the
// MG-295 production export.
//
// Running works in this order:
//   1. Asks `confirm` with the existing files. Declining writes nothing (cancelled).
//   2. Calls exportProductionMidi unchanged into a staging parent, so the MIDI files and metadata are byte-identical
//      to the production export.
//   3. Checks that the produced files equal the plan.
//   4. Writes only the selected planned files into place, each one atomically. Files outside the plan are never
//      touched or deleted.
//   5. Renders the audio previews with the given backend.
//   6. Always removes the staging folder.
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::exporter {

class SynthBackend;

enum class AssistantKind : std::uint8_t { SongMidi, TrackMidi, StemMetadata, AudioPreview };

struct AssistantChoice {
    bool songMidi = true;
    bool trackMidi = true;
    bool stemMetadata = true;
    bool audioPreviews = false;
    bool programChanges = true;  // MG-2246: false leaves out program changes and bank selects (ProductionOptions::programChanges)
    std::string name;  // empty = the song title ("Untitled" when empty); always made file-safe
    std::string failAfterFile;  // MG-1077 test hook, passed to ProductionOptions::failAfterFile; empty = off
};

struct AssistantFile {
    std::string relative;  // '/'-separated, relative to the destination
    AssistantKind kind = AssistantKind::SongMidi;
    bool exists = false;
};

struct AssistantPlan {
    std::string directory;  // <parentDir>/<name>
    std::string name;
    std::vector<AssistantFile> files;  // song, stems, metadata, audio
    std::vector<std::string> existing() const;
};

struct AssistantResult {
    AssistantPlan plan;
    std::vector<std::string> written;   // every file written (new or replaced)
    std::vector<std::string> replaced;  // the written files that existed before
    bool cancelled = false;             // the overwrite confirmation was declined: nothing written
    std::string audioError;             // MIDI files are still written when audio rendering fails
    std::string sharedChannels;         // channelConflictText when MIDI files were written; "" = nothing to say
};

using ConfirmReplace = std::function<bool(const std::vector<std::string>& existingRelative)>;

// Errors: export.nothing, production.no_parent, production.empty and production.* from building the stems.
Result<AssistantPlan> planAssistantExport(const Composition& c, const std::string& parentDir, const AssistantChoice& choice);
// Errors: as planAssistantExport, plus export.plan_mismatch, export.io and production.*.
Result<AssistantResult> runAssistantExport(const Composition& c, const std::string& parentDir, const AssistantChoice& choice,
                                           const ConfirmReplace& confirm, const SynthBackend* backend = nullptr);

}  // namespace mg::exporter
