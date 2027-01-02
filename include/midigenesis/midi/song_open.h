#pragma once
// Opening a MIDI file the way a person opens it: the plain reader (readSmf, smfToComposition) plus what helps with files of other
// programs. The scoring tools keep the plain reader, so their results stay repeatable. Contract:
// specs/2234-mg-2234-song-import-musician-create-cap-0593/contracts/song-open.md.
#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"

namespace mg::midi {

// MG-2234: code of the report line (ImportReport::warnings) that names the track imported as the bass.
inline constexpr const char* kBassFromRegister = "import.bass_from_register";
// MG-1602: how many sections and chords were estimated.
inline constexpr const char* kSectionsEstimated = "import.sections_estimated";
inline constexpr const char* kChordsEstimated = "import.chords_estimated";
// MG-1602: an estimate was asked for, and no sections or no chords were made (one line each, with the reason).
inline constexpr const char* kNotEstimated = "import.not_estimated";
// MG-1604: what a normal import read past (SmfFile::tracksLeftOut, bytesLeftOut).
inline constexpr const char* kTracksLeftOut = "import.tracks_left_out";
inline constexpr const char* kBytesLeftOut = "import.bytes_left_out";
// MG-1604: for how many notes the release velocity was not kept (ImportReport::releaseVelocities).
inline constexpr const char* kReleaseVelocity = "import.release_velocity";
// MG-2742 (R-IDEA-23002): which of tempo, time signature and key signature the file does not set at tick 0, so the import
// assumed 120 qpm, 4/4 and no key (only with OpenOptions::noteDefaults).
inline constexpr const char* kDefaultsAssumed = "import.defaults_assumed";
// MG-4163: a file track of a format 1 or 2 file whose events became more than one part (one per channel; track = the file
// track), and a tempo change that is not on a bar line (kept at its tick; track -1). Notes: nothing was lost.
inline constexpr const char* kTrackSplitByChannel = "import.track_split_by_channel";
inline constexpr const char* kTempoInsideBar = "import.tempo_inside_bar";
// MG-4868: channels that the file gives an instrument at tick 0 and on which no part plays (only with keepFileSounds).
inline constexpr const char* kProgramUnused = "import.program_unused";
// MG-4869 (only with keepFileSounds). Losses: a pedal that goes down at the tick at which a note of its channel ends, whole bars of
// silence after the last kept event, and texts that seem to be Shift JIS. Notes: the copyright line stays in the song and is not
// written into an exported file, and a key signature that an exported file spells the other way.
// Contract: specs/4869-mg-4869-small-losses-kept-or-named/contracts/lines.md.
inline constexpr const char* kPedalAtNoteEnd = "import.pedal_at_note_end";
inline constexpr const char* kSilenceAtEnd = "import.silence_at_end";
inline constexpr const char* kTextUnreadable = "import.text_unreadable";
inline constexpr const char* kCopyrightKeptHere = "import.copyright_kept_here";
inline constexpr const char* kKeyRespelled = "import.key_respelled";
// Whether a report line comes from opening the file (the codes above), in contrast to a warning about its events.
bool isOpenNote(const std::string& code);
// MG-4163 follow-up (reader a44): the open-note codes that report a loss (tracks or bytes read past, release velocities
// not kept). Readers show them before the other lines and never as "nothing was lost".
bool isImportLoss(const std::string& code);
// MG-4163: the two notes after which nothing was lost (kTrackSplitByChannel, kTempoInsideBar); `midigenesis validate` prints
// only these as `note [...]`, every other line as before.
bool isNothingLostNote(const std::string& code);
// MG-4163: the number of report lines that are warnings (not open notes; the loss codes count as warnings).
int importWarningCount(const ImportReport& report);
// MG-4163: the report lines as a reader shows them: loss lines first, then the others in their order; more than one
// kTempoInsideBar line becomes one line at the place of the first ("N tempo changes are inside a bar and kept at their
// ticks; the first: tempo change to ..."). ImportReport::warnings keeps every line (JSON and the program interface).
std::vector<ImportWarning> importLinesForPeople(const ImportReport& report);
// MG-4163: the lines of importLinesForPeople as the commands that open a song file print them on the error output
// (`midigenesis analyze`, `lanes export` and the rest): a loss as "lost: <message>", another open note as "note: <message>",
// and, when `warnings` is given, every other line as `midigenesis validate` prints it ("warning ...").
void writeImportLines(const ImportReport& report, std::ostream& notes, std::ostream* warnings = nullptr);
inline constexpr int kBassBelowPitch = 48;  // the middle pitch of the line is below C3

struct OpenedSong {
    Composition song;
    ImportReport report;
    int format = 1;
    std::vector<SmfLoss> losses;  // MG-1604: only with OpenOptions::lenient
};

struct OpenOptions {
    bool lenient = false;  // MG-1604: read a damaged file as far as possible (readSmfLenient) and count what was lost
    bool estimate = false;  // MG-1602: fill missing sections and chords with a guess (analysis::estimateImportedForm)
    bool keepReleaseVelocity = false;  // MG-3556: ImportOptions::keepReleaseVelocity (the person's own imports only)
    bool acceptMissingEot = false;  // MG-2742: ReadLimits::acceptMissingEot (the person's own imports only): import.missing_eot
    bool noteDefaults = false;      // MG-2742: add kDefaultsAssumed when tempo, meter or key are not set at tick 0
    // MG-4177: ImportOptions::roleReading. NamesV2 only for the studio window's own import; the bass by register then
    // leaves the parts whose role came from their name, and those named for drums off channel 10, alone. MG-4724: ProgramV2
    // only where a caller names it (`midigenesis analyze` and `midigenesis_ws import` with --role-reading program_v2); the
    // bass-by-register line then names the rule (specs/4724-mg-4724-import-program-in-force/contracts/role-reading-v2.md).
    RoleReading roleReading = RoleReading::ProgramV1;
    bool keepFileSounds = false;  // MG-4868: ImportOptions::keepFileSounds (the person's own imports and exports only)
};

// readFileBytes, but a file that is too large is refused with its size and the limit.
Result<std::vector<std::uint8_t>> readMidiFile(const std::string& path, std::size_t maxBytes = ReadLimits().maxFileBytes);

// Errors of readSmf and smfToComposition. `path` (UTF-8) only gives the title when the file has none.
Result<OpenedSong> openSong(const std::vector<std::uint8_t>& bytes, const std::string& path = {}, const OpenOptions& options = {});
// Also errors of readMidiFile (io.*).
Result<OpenedSong> openSongFile(const std::string& path, const OpenOptions& options = {});

// MG-1657: the name of the first track; when there is none (or it is "Untitled"), the file name without its extension, and
// "Untitled" without a path. Valid UTF-8 without control characters, at most kMaxTitleBytes long.
inline constexpr std::size_t kMaxTitleBytes = 200;
std::string titleFromFile(const SmfFile& file, const std::string& path);

// MG-2234: when no track with notes is a bass, the lowest low track that plays one note at a time becomes it. Only the role
// changes, and the name when `file` names no track so. Returns whether a track was changed, and reports it. MG-4724: the
// report line names the rule under program_v2 (contracts/role-reading-v2.md); under program_v1 and names_v2 it is as before.
bool assignBassByRegister(Composition& song, const SmfFile& file, ImportReport& report, RoleReading reading = RoleReading::ProgramV1);

}  // namespace mg::midi
