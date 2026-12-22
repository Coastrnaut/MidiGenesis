#pragma once
// MG-524 export assistant (Qt-free). It guides an export of the full song MIDI, one MIDI file per track, the stem
// metadata (stems.json and the DAW import checklist) and audio previews (a WAV of the song and of each track) into
// <parentDir>/<name>/.
//
// Planning writes nothing. It lists every file and marks the ones that already exist, using the same names as the
// MG-295 production export.
//
// Running works in this order:
//   1. Asks `confirm` with the existing files. Declining writes nothing (cancelled). The files are then looked at again:
//      a change since they were listed writes nothing either.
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
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

class SynthBackend;

// MG-3701: SoundFontRecord is the MG-3522 record "<preview>.soundfont.json", planned directly after each audio preview
// when the instrument source plays a SoundFont; it is never counted as a preview.
enum class AssistantKind : std::uint8_t { SongMidi, TrackMidi, StemMetadata, AudioPreview, SectionClip, SoundFontRecord };

struct AssistantChoice {
    bool songMidi = true;
    bool trackMidi = true;
    bool stemMetadata = true;
    bool audioPreviews = false;
    bool programChanges = true;  // MG-2246: false leaves out program changes and bank selects (ProductionOptions::programChanges)
    bool excludeMuted = false;  // MG-1532: leave muted tracks out (ProductionOptions::excludeMuted), also out of the previews
    bool sectionClips = false;  // MG-3555: one folder of clips for each section, see sectionClips()
    std::string name;  // empty = the song title ("Untitled" when empty); always made file-safe
    std::string failAfterFile;  // MG-1077 test hook, passed to ProductionOptions::failAfterFile; empty = off
};

struct AssistantFile {
    std::string relative;  // '/'-separated, relative to the destination
    AssistantKind kind = AssistantKind::SongMidi;
    bool exists = false;
    std::string state;  // MG-1529: size and time of the existing file; "" when there is none
};

struct AssistantPlan {
    std::string directory;  // <parentDir>/<name>
    std::string name;
    std::vector<AssistantFile> files;  // song, stems, clips, metadata, audio
    std::vector<std::string> existing() const;
    // True when `other` names the same files in the same place and none of them appeared, went away or was written since.
    bool sameTarget(const AssistantPlan& other) const;
};

struct AssistantResult {
    AssistantPlan plan;
    std::vector<std::string> written;   // every file written (new or replaced)
    std::vector<std::string> replaced;  // the written files that existed before
    bool cancelled = false;             // the overwrite confirmation was declined: nothing written
    std::string audioError;             // MIDI files are still written when audio rendering fails
    std::string sharedChannels;         // channelConflictText when MIDI files were written; "" = nothing to say
    // MG-1517: the song file the production export built (relative, "<name>.mid") and its MG-830 export report, the report
    // `midi-export` prints (midiExportReportText). Empty when only audio previews were exported.
    std::string songFile;
    midi::SmfExportReport midiReport;
};

using ConfirmReplace = std::function<bool(const std::vector<std::string>& existingRelative)>;

// Errors: export.nothing, production.no_parent, production.empty, production.clip_range (clips of a song without
// sections) and production.* from building the stems.
// MG-3701: `backend` is the instrument source that will play the previews; when it plays a SoundFont and audio previews
// are selected, each preview is followed by its SoundFont record. Without it (or with oscillators) the plan is unchanged.
Result<AssistantPlan> planAssistantExport(const Composition& c, const std::string& parentDir, const AssistantChoice& choice,
                                          const SynthBackend* backend = nullptr);
// MG-1529: `shown` is the plan the person looked at. When the planned files are no longer as that list says, or change while
// `confirm` is open, nothing is written (export.target_changed) and the caller shows the list again.
// Errors: as planAssistantExport, plus export.target_changed, export.plan_mismatch, export.io and production.*.
Result<AssistantResult> runAssistantExport(const Composition& c, const std::string& parentDir, const AssistantChoice& choice,
                                           const ConfirmReplace& confirm, const SynthBackend* backend = nullptr, const AssistantPlan* shown = nullptr);

// ---------------- MG-1528 (CAP-0173 AC-7) the guided export questions ----------------
// The questions of the studio's guided export, in the dialog's order, with the dialog's label text (without the '&'
// mnemonic) and its default. `midigenesis export-guided` asks exactly these; the studio test checks the dialog against
// them. Keys: songMidi, trackMidi, stemMetadata, audioPreviews, noProgramChanges, excludeMuted, sectionClips.
struct AssistantQuestion {
    std::string key;
    std::string text;
    bool defaultYes = false;
};
const std::vector<AssistantQuestion>& assistantQuestions();
// Sets the choice field of `key` (noProgramChanges sets programChanges = !yes). False for an unknown key.
bool setAssistantAnswer(AssistantChoice& choice, std::string_view key, bool yes);

// ---------------- MG-1530 (CAP-0175 AC-3) track loss preview ----------------
// What an export will fill in and what it will leave out, per track, before anything is written. Two separate lists:
// `defaults` (values the song does not hold in a form the file can take, written with a default: an empty track name
// as the role name, note velocities outside 1..127 as 1 or 127, pitch bend values outside -8192..8191 at the nearest end)
// and `missingControllers` (controller events the export leaves out, per controller with its count and where).
struct LossPreviewOptions {
    bool programChanges = true;  // false: program changes, the track program and bank selects (CC 0, CC 32) are left out
    bool excludeMuted = false;   // true: every event of a muted track with music is left out of the MIDI files
    bool score = false;          // true: a score (score.musicxml) is written too; it carries no controller events
};
struct TrackLossPreview {
    int track = 0;  // 0-based track index
    std::string trackName;  // as written (the role name when the track has none)
    std::vector<std::string> defaults;
    std::vector<std::string> missingControllers;
};
// One entry per track, in track order. Pure; deterministic.
std::vector<TrackLossPreview> trackLossPreview(const Composition& c, const LossPreviewOptions& options = {});
// Per track two lines, "<name>: filled with defaults: a; b" and "<name>: controllers missing: x; y" ("none" when empty).
std::vector<std::string> trackLossPreviewLines(const std::vector<TrackLossPreview>& preview);

}  // namespace mg::exporter
