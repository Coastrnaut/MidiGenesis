#pragma once
// Standard MIDI File reader/writer (MG-014, MG-015, MG-016) and score conversion (MG-017).
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::midi {

struct RawEvent {
    Tick tick = 0;            // absolute tick
    std::uint8_t status = 0;  // channel status (0x80..0xEF), 0xF0/0xF7 SysEx, 0xFF meta
    std::uint8_t metaType = 0;
    std::vector<std::uint8_t> data;  // channel data bytes, or meta/SysEx payload
    bool isMeta() const { return status == 0xFF; }
    bool isSysEx() const { return status == 0xF0 || status == 0xF7; }
    int channel() const { return status & 0x0F; }
    int kind() const { return status & 0xF0; }
};

struct RawTrack {
    std::vector<RawEvent> events;  // in file order; includes End Of Track
};

// MG-4264: a track after the last one that the header names.
struct LeftOutTrack {
    int number = 0;    // its place in the file, from 1
    std::string name;  // readable, at most 128 bytes; empty when it has none or it cannot be read
};

struct SmfFile {
    int format = 1;
    int division = 480;  // PPQ (SMPTE division unsupported -> error)
    std::vector<RawTrack> tracks;
    // SMF export version 3 (chore RP-178 F3-05): writeSmf keeps same-tick program changes and controllers in the order
    // they were added (program changes share the controller rank), so a bank select stays before its program change.
    // Off by default so every other SmfFile (versions 1 and 2) keeps its historical bytes.
    bool bankSelectFirst = false;
    // Set by readSmf: what it read past without using it (the tracks after the last one the header names, and the bytes after end
    // marks inside the tracks). Not written.
    std::size_t tracksLeftOut = 0;
    std::vector<LeftOutTrack> leftOut;  // MG-4264: the first 256 of them
    std::size_t bytesLeftOut = 0;
    // MG-2742: set by readSmf with ReadLimits::acceptMissingEot: the 0-based tracks read to their chunk end without End Of
    // Track. The import reports each as import.missing_eot. Not written.
    std::vector<int> tracksWithoutEot;
};

struct ReadLimits {
    std::size_t maxFileBytes = 64u * 1024u * 1024u;
    std::size_t maxTracks = 256;
    std::size_t maxEventsTotal = 4'000'000;
    std::size_t maxMetaBytes = 1u * 1024u * 1024u;
    Tick maxTick = Tick(1) << 40;
    // Scoring path only (MG-1045 kit check, S-6 G17): refuse bytes after a track's End Of Track inside its declared
    // chunk length (`midi.data_after_eot`). Off by default: the app's import stays tolerant and ignores such bytes.
    bool refuseDataAfterEot = false;
    // MG-2742 (P-E-0039): keep a track chunk read to its declared end without an error but without End Of Track, and list it
    // in SmfFile::tracksWithoutEot. Off by default: every reader but the person's own workspace import refuses it
    // (`midi.missing_eot`).
    bool acceptMissingEot = false;
};

Result<SmfFile> readSmf(const std::vector<std::uint8_t>& bytes, const ReadLimits& limits = {});
// MG-4264: names the tracks that were left out: `the file has 2 more tracks than its header names, not imported: "KEYS" (track 4), track 5`.
// Empty when there are none.
std::string leftOutTracksText(const SmfFile& file);
// MG-1601: whether an error code of the reader means that the file is over one of its limits (the message then has both numbers).
bool isOverLimit(const std::string& code);

// MG-1604: one loss or repair of the lenient reader. The codes and what `count` counts are in
// specs/1604-mg-1604-song-import-musician-create-cap-0220-part-5/data-model.md.
struct SmfLoss {
    std::string code;
    std::string message;
    int track = -1;          // 0-based track of the file, -1 for the whole file
    std::size_t offset = 0;  // the first byte concerned
    std::size_t count = 0;
};
struct LenientSmf {
    SmfFile file;
    std::vector<SmfLoss> losses;
};
// Reads what can be read of a damaged file, when the person asks for it. The limits are those of readSmf; a file that is over one, of
// an unsupported kind, or without any channel event is refused with the error of readSmf.
Result<LenientSmf> readSmfLenient(const std::vector<std::uint8_t>& bytes, const ReadLimits& limits = {});
// Writes events sorted with deterministic same-tick ordering; appends End Of Track if missing.
std::vector<std::uint8_t> writeSmf(const SmfFile& file);

void writeVlq(std::vector<std::uint8_t>& out, std::uint32_t value);
Result<std::uint32_t> readVlq(const std::vector<std::uint8_t>& bytes, std::size_t& pos, std::size_t end);

// Deterministic same-tick ordering rank: meta (tempo/meter) < program < CC < bend/pressure < note-off < note-on.
// With `bankSelectFirst` (SMF export version 3) a program change shares the CC rank (same-tick order kept as added).
int eventOrderRank(const RawEvent& e, bool bankSelectFirst = false);

// ---- Score conversion ----
// SMF export version (owner decision 2026-12-01 on the REAPER import findings: "Fix both, versioned").
//  V1: historical bytes; stored notes are written as they are, so same-key overlapping notes stay overlapped.
//  V2: in the written file only, a note that starts while the previous note of the same key still sounds on the track
//      ends that previous note one tick before the restart (keeping at least one tick); a unison double that cannot
//      fit restarts one tick after the shortened note and keeps its own end. Note count is preserved and the stored
//      composition is not changed. V1 stays available to reproduce historical files.
//  V3 (chore RP-178, 2026-12-04; version note: files of modal songs, of songs with bank select and of songs that
//      declare no key or tempo differ from V2, every other file is byte-identical to V2): V2 plus
//      - F3-03: a mode is written with the key signature of its parent major scale (D dorian: 0 sharps/flats), with
//        the minor flag for the minor-type modes (dorian, phrygian, locrian, and minor/aeolian/harmonic/melodic minor
//        as before), plus a text event "mg:key <tonic> <scale>" at the same tick for every key the signature cannot
//        name exactly; import reads it back when it agrees with the signature;
//      - F3-05: a bank select (CC0/CC32) is written before the program change at the same tick;
//      - OPP-14: no key signature at tick 0 when the song does not declare its key (Composition::keyDeclared false
//        and the key still the default C major) and no tempo at tick 0 when it does not declare its tempo
//        (tempoDeclared false and the tick-0 tempo still 120 qpm); SMF readers then apply the SMF defaults.
//  Every new export uses V3; V1 and V2 stay available to reproduce the hashes manifests recorded with them.
enum class SmfExportVersion { V1 = 1, V2 = 2, V3 = 3 };
inline constexpr int kSmfExportVersion = 3;
// One V2 rewrite of a same-key overlap (research mismatch item 10, C08: never silent). `track` is the 0-based score
// track index; the earlier note ends at earlierNewEnd instead of earlierEnd; a unison double that could not fit also
// restarts at laterNewStart instead of laterStart (equal when it keeps its start).
struct SmfOverlapRewrite {
    int track = 0;
    std::string trackName;
    int pitch = 0;
    StableId earlierId = 0, laterId = 0;
    Tick earlierStart = 0, earlierEnd = 0, earlierNewEnd = 0;
    Tick laterStart = 0, laterNewStart = 0;
};
// MG-648: a key whose mode the key signature meta event cannot hold (only sharps/flats and a major/minor flag), written
// as the major or minor signature of the same tonic (minor for the minor modes). Exact: major, ionian, minor, aeolian.
struct SmfKeyApprox {
    Tick tick = 0;
    int bar = 0;
    KeySignature key;
    bool writtenMinor = false;
    int sharpsFlats = 0;       // the written signature (negative: flats)
    bool modeText = false;     // V3: the exact key is kept in an "mg:key" text event at the same tick
};
// MG-1424: notes of a tuned song that found no free channel for their bend; track -1: the song's tuning record cannot be read.
struct SmfTuningGap {
    int track = 0;
    std::string trackName;
    int notes = 0;     // notes that found no free channel for their bend
    int keyTuned = 0;  // MG-3916: of these, kept by a key tuning message (MIDI Tuning Standard single-note change)
    int notKept = 0;   // MG-3916: of these, left on the channel's bend (same-key overlap or a bend change during the note)
};
// MG-4193: a value outside its MIDI range that the writer limited to the range (never cut to seven bits). Ranges:
// program, controller number and value, channel and poly pressure 0..127; pitch bend -8192..8191; velocity 1..127;
// release velocity 1..127 (0 = not set, written as 64 without a record; below 0 written as 64 with one).
struct SmfValueLimit {
    int track = 0;            // 0-based score track index
    std::string trackName;    // the name, or the role name when empty
    std::string kind;         // program, controller, controller number, pitch bend, channel pressure, poly pressure key,
                              // poly pressure, velocity, release velocity
    int number = -1;          // the controller number, the poly pressure key or the note key; -1 otherwise
    StableId noteId = 0;      // velocity kinds only
    Tick tick = 0;
    std::string position;     // "bar.beat.tick", bar and beat from 1
    int value = 0;            // as in the song
    int written = 0;          // as in the file
};
// MG-4123 FR-008: a fitted syllable that is not in the file, because no note of its part starts at its place any more.
struct SmfLyricGap {
    int track = 0;            // 0-based score track index
    std::string trackName;    // the name, or the role name when empty
    Tick tick = 0;
    int bar = 0;              // from 1
    std::string text;         // the syllable
};
struct SmfExportReport {
    std::vector<SmfOverlapRewrite> rewrites;  // in track order, then in note order
    std::vector<SmfKeyApprox> keyApprox;      // MG-648: in conductor-track order (song key first, then key changes)
    std::vector<SmfTuningGap> tuningGaps;     // MG-1424: in track order; describe() names them after the rewrites
    std::vector<SmfValueLimit> limited;       // MG-4193: in track order, then controls before notes
    std::vector<SmfLyricGap> lyricsLeftOut;   // MG-4123: in track order, then in tick order
    // One line per rewrite, 1-based track number: "track 1 'strings' key 60: note 1 at tick 0 ends at tick 239
    // instead of 480 before note 2 at tick 240" (", which restarts at tick T instead of S" for a moved unison double).
    std::vector<std::string> describe() const;
    // MG-4193: one line per limited value, "track 2 'GTR': controller 7 200 at tick 0 (1.1.0) written as 127" (a velocity:
    // "track 1 'Keys': note 7 key 60 velocity 200 at tick 0 (1.1.0) written as 127"); at most 100, then "N more values limited".
    std::vector<std::string> limitLines() const;
    // MG-4123: one line per part with left-out syllables, "track 1 'Lead': 2 fitted syllables left out, no note starts at
    // their place any more: ery (bar 1), call (bar 2)"; at most 50 syllables are named, then "and N more".
    std::vector<std::string> lyricLines() const;
};
// Shared by the score and MG Chart writers. V3 pairs the standard signature with exact mode text when needed.
void appendKeySignature(RawTrack& track, Tick tick, const KeySignature& key, SmfExportVersion version = SmfExportVersion::V3,
                        SmfExportReport* report = nullptr, int bar = 0);
// `report` (optional) receives every rewrite the writer made; the written events are the same with or without it.
SmfFile compositionToSmf(const Composition& c, SmfExportVersion version = SmfExportVersion::V3, SmfExportReport* report = nullptr);
SmfExportVersion smfExportVersionFromInt(int v);  // 1 -> V1, 2 -> V2, anything else -> V3 (current)
// Stem and per-track files (version 2): names the tempo/conductor track (track 0) after the part on track 1, so the
// first track name a DAW sees is the part's. No-op when the file has fewer than two tracks or the part has no name.
void namePartFile(SmfFile& f);
// MG-1523: the same song as a format 0 file, for players that read only one track. The part names are left out: one track
// has one name, the song's title. Refused with midi.format0_overlap when two tracks share a channel and a note of one lies
// inside a longer note of the same key of the other, because one track could not say which of them ends. `map` gives the bar
// of the message.
Result<SmfFile> joinTracks(const SmfFile& f, const TimeMap& map);

// MG-2722: import.duplicate_note (a pitch struck again on the same file track and channel while it still sounds; value =
// the pitch) and import.key_untrusted (a C major signature at tick 0 without mg:key text, with at least 16 note onsets off
// channel 10 of which under 70% are in C major; value = that share in percent). Warnings only: the song is as read.
struct ImportWarning {
    std::string code;
    std::string message;
    int track = -1;
    Tick tick = -1;
    std::string value;  // MG-879: the implausible value as read; empty for the codes before MG-879
};
// MG-2742: import.missing_eot (a track kept without End Of Track, ReadLimits::acceptMissingEot; track = the file track, tick = its
// last event tick).
// MG-879 (RP-178 F3-09): plausibility limits of an imported SMF. Values outside them are imported exactly as before
// and reported as import.tempo_out_of_range, import.meter_zero_numerator, import.meter_denominator_out_of_range and
// import.too_long (one warning per value; documented in docs/cli/README.md).
inline constexpr int kPlausibleMinBpm = 10;                    // 6,000,000 us per quarter
inline constexpr int kPlausibleMaxBpm = 1000;                  // 60,000 us per quarter
inline constexpr int kPlausibleMaxDenominatorExponent = 6;     // denominator 64
inline constexpr int kPlausibleMaxBars = 1024;                 // the MGL section limit
bool isPlausibilityWarning(const std::string& code);
// MG-1606: a channel that changes to another instrument after its first note; its notes stay in one part (one warning per
// change: file track, channel, tick, "instrument <old> -> <new>", 1-based).
inline constexpr const char* kChannelInstrumentChange = "import.channel_instrument_change";
// MG-1606: the warnings that the import shows one line each, with their place: the plausibility codes and kChannelInstrumentChange.
bool isPlacedImportWarning(const std::string& code);
// "<code> at track <N> tick <T>: value <V>; <message>" (N 1-based) or "<code> at end tick <T>: ..." without a track.
std::string describeImportWarning(const ImportWarning& w);
// MG-2177: one created song part and the SMF track it was read from (0-based index, the file track's name).
struct ImportSourceTrack {
    StableId part = 0;
    int smfTrack = -1;
    std::string name;
};
struct ImportReport {
    std::vector<ImportWarning> warnings;
    int unmatchedNoteOffs = 0;
    int danglingNoteOns = 0;
    int droppedSysEx = 0;
    int droppedMeta = 0;
    int releaseVelocities = 0;  // MG-1604: notes whose release velocity (neither 0 nor 64) a song cannot keep; openSong says it
    std::vector<StableId> tracksWithoutProgram;  // MG-3552: tracks for which the file names no program anywhere
    std::vector<ImportSourceTrack> sourceTracks;  // MG-2177: every created part and its SMF track, in creation order
    // MG-4177: the parts whose role came from their file track name (RoleReading::NamesV2), in creation order; empty under
    // ProgramV1. A part with a role mark is never here. MG-3974 reports the parts that are neither marked nor here as guessed.
    std::vector<StableId> namedRoles;
    // MG-4177 (FR-014): the parts whose name says drums or percussion but which play on another channel than 10 (NamesV2
    // only; same order). A drum role is valid on channel 10 only (validateComposition), so such a part keeps the role of
    // ProgramV1 and is told to the person; its notes and its channel stay.
    std::vector<StableId> drumNamesOffChannel10;
    std::optional<FileSounds> sounds;  // MG-4868: only with ImportOptions::keepFileSounds
    bool hasWarning(const std::string& code) const;
};
Result<Composition> smfToComposition(const SmfFile& smf, ImportReport& report);
// MG-4177 (specs/4177-mg-4177-import-role-from-own-names/contracts/role-reading.md): how a part with notes and no role mark
// gets its role. ProgramV1 ("program_v1", today's reading and every reader's default): channel and program. NamesV2
// ("names_v2", only the person's own import in the studio window): the role its file track name says, else as ProgramV1;
// on channel 10 only a name that says drums or percussion counts, and such a name counts only there. The contract lists
// every reader and its reading.
// MG-4724 (specs/4724-mg-4724-import-program-in-force/contracts/role-reading-v2.md): ProgramV2 ("program_v2", only where a caller
// names it): each part with notes, not on channel 10, takes the program in force at its own first note (the last program
// change on its channel in its own file track at or before that tick, else the last one on its port and channel in any
// file track in merged order); a part without notes whose program reads as bass is other. ProgramV1 is unchanged.
enum class RoleReading { ProgramV1, NamesV2, ProgramV2 };
std::string roleReadingName(RoleReading r);
// MG-4724: "program_v1" or "program_v2" (the readings a command line may name); any other text gives none.
std::optional<RoleReading> parseRoleReading(const std::string& name);
// MG-4177: the role a file track name says: after trimming spaces and tabs at both ends and lower-casing the letters A to Z,
// a role name (roleName), alone or followed by exactly one ' ', '_' or '-' and 1 to 3 digits. Anything else says nothing.
std::optional<TrackRole> roleNamedByTrackName(const std::string& name);
// MG-3581: import choices. keepEmptyLanes: a named track after the first (the conductor) of a format 1 file that gives no
// score track becomes an empty lane at its place (instrument and channel of its program change, else of its role mark, else
// channel 1 instrument 1; role from the role mark, else its name when that is a role name, else drums on channel 10, else
// other). Off by default, so every existing import stays as it was.
struct ImportOptions {
    bool keepEmptyLanes = false;
    // MG-3556: keep a note-off's release velocity (neither 0 nor 64) on its note. Off for every reader but the person's own
    // imports (the studio's MIDI import, midigenesis_ws import), so charts, analysis and checks read as before.
    bool keepReleaseVelocity = false;
    // MG-4177: the role reading; ProgramV1 for every reader but the studio window's own import.
    RoleReading roleReading = RoleReading::ProgramV1;
    // MG-4868: fill ImportReport::sounds, which theory::completeOpenedSong gives to the parts. The song is the same either
    // way. Off for every reader but the person's own imports and exports.
    bool keepFileSounds = false;
};
Result<Composition> smfToComposition(const SmfFile& smf, ImportReport& report, const ImportOptions& options);

Result<std::vector<std::uint8_t>> readFileBytes(const std::string& path, std::size_t maxBytes = 64u * 1024u * 1024u);
Status writeFileAtomic(const std::string& path, const std::vector<std::uint8_t>& bytes);

}  // namespace mg::midi
