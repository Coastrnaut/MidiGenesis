#pragma once
// Rendering and production export (MG-097, MG-098, MG-100..MG-104, MG-106). Pure C++20.
#include <functional>
#include <iosfwd>
#include <map>
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/export/notation_text.h"
#include "midigenesis/export/ai_provenance.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

// ---------------- MG-097 synth abstraction ----------------
struct ScheduledEvent { std::size_t sample; bool noteOn; int channel; int pitch; int velocity; StableId note; };
// Sample-accurate schedule of note on/off events (note-off before note-on at equal samples; every on has an off).
std::vector<ScheduledEvent> schedule(const Composition& c, int sampleRate);
// MG-3522: the SoundFont a backend plays, for the record beside a sound file (soundfont_record.h). name is the file name only;
// licence is the text recorded when the SoundFont was approved (MG-294), empty when not known.
// MG-3483: `version` is the SoundFont file's format version ("2.01", from its ifil field) or "unknown"; it goes into the
// bundle manifest's renderer entry only (the MG-3522 record does not carry it).
struct SoundFontUse { std::string name, sha256, licence; std::string version = "unknown"; };
class SynthBackend {
public:
    virtual ~SynthBackend() = default;
    virtual std::string name() const = 0;
    // The name recorded with a render of this song: name(), and more when the song is played in a special way (MG-3544).
    virtual std::string nameFor(const Composition&, const audio::RenderOptions&) const { return name(); }
    virtual bool available(std::string* why = nullptr) const = 0;
    virtual Result<audio::Buffer> render(const Composition& c, const audio::RenderOptions& opt) const = 0;
    // MG-3522: the SoundFont this backend plays; none (the oscillator) means no record is written and no output changes.
    virtual std::optional<SoundFontUse> soundFont() const { return std::nullopt; }
    // MG-3483: the renderer's own version text (FluidSynth: its version string); "unknown" when the backend has none.
    virtual std::string rendererVersion() const { return "unknown"; }
};
class OscillatorBackend : public SynthBackend {
public:
    std::string name() const override { return audio::kInstrumentSetId; }
    bool available(std::string* = nullptr) const override { return true; }
    Result<audio::Buffer> render(const Composition& c, const audio::RenderOptions& opt) const override { return audio::render(c, opt); }
};

// ---------------- MG-098 SoundFont / FluidSynth gate ----------------
struct SoundFontEntry { std::string name, file, license, sha256; bool approved = false; std::string approver; };
Result<std::vector<SoundFontEntry>> parseSoundFontManifest(const std::string& json);
// FluidSynth backend is only constructible when the library is present AND an approved SoundFont exists.
// MidiGenesis does not bundle or download FluidSynth or any SoundFont. The real selection with a run-time loaded
// library is qt::resolveBackend (MG-294, midigenesis/export/fluidsynth.h); this core-only helper always falls back.
struct BackendChoice { std::unique_ptr<SynthBackend> backend; std::string reason; };
BackendChoice chooseBackend(const std::vector<SoundFontEntry>& soundfonts, bool fluidsynthLibraryPresent);

// ---------------- MG-100 WAV render ----------------
// MG-3522: with a backend that plays a SoundFont, "<path>.soundfont.json" (soundfont_record.h) is written beside the WAV
// after it; the WAV bytes are the same. Error soundfont_record.io when that record cannot be written (the WAV stays).
struct WavReport { std::string path; int sampleRate; double seconds; double peakDbfs; std::size_t clippedSamples; std::string instrumentSet; };
Result<WavReport> renderWav(const Composition& c, const std::string& path, const audio::RenderOptions& opt = {}, const SynthBackend* backend = nullptr);

// ---------------- MG-101 MIDI package ----------------
struct Variation { std::string name; TrackRole role; std::string strategy; };
std::vector<Variation> defaultVariations();
// Alternative versions regenerate one role with a different strategy and seed (other tracks unchanged).
Result<Composition> makeVariation(const Composition& base, const Variation& v, std::uint64_t seed);
std::string safeFileName(const std::string& raw);  // no path separators, reserved names or traversal

// ---------------- MG-648 (R6-027) export drop report ----------------
// One export difference: what a written file cannot carry (dropped), writes differently (changed) or corrected on
// purpose (fixed: same-pitch overlaps in MIDI files). track, tick and pitch are -1 when they do not apply (JSON null).
struct ExportDrop {
    std::string target;       // "full_composition.mid", "variations/<name>.mid" or "score.musicxml"
    std::string kind;         // tempo_change, key_change, same_pitch_overlap, overlap_truncated, percussion_track,
                              // microtiming, controllers, velocities, chord_symbol, muted_track, value_limited (MG-4193), lyric_left_out (MG-4123) (legato is written as text since
                              // MG-2319; chord_duration and duplicate_pitch are no
                              // longer produced: MG-1267/MG-1268 write such notes in further voices)
    std::string disposition;  // dropped, changed, fixed
    int track = -1;
    std::string trackName;
    Tick tick = -1;
    int pitch = -1;
    std::string detail;
};
// The export report sidecar (export_report.json, schema midigenesis.export_report version 1): every difference as an
// item in a fixed order, counts per kind and the score structure check. No paths, no time stamps.
// MG-2319 (AC-1): how far the written score was checked for interchange. level is the last check passed, in the order
// structure, then read-back: "none" (no score), "structure" (no structure issue) or "read_back" (also read back by the
// product's own score reader; its losses are counted, not failed). The product runs no schema validation and says so.
struct InterchangeCheck {
    std::string level = "none";
    bool structureRun = false;
    int structureIssues = 0;
    bool readBackRun = false;  // needs the song as well as the score
    bool readBackOk = false;
    int readBackNotes = 0, readBackKept = 0, readBackLosses = 0;
    std::string readBackError;  // reader error code when the read-back failed
    Json toJson() const;        // {"level", "schema", "structure": {...}, "read_back": {...}}
};
struct ExportDropReport {
    std::vector<ExportDrop> items;  // sorted by (target, track, tick, pitch, kind, detail)
    bool musicxmlStructureChecked = false;
    std::vector<std::string> musicxmlStructureIssues;
    InterchangeCheck interchange;  // MG-2319: written as "interchange" after "musicxmlStructure"
    Json fidelity;  // MG-2614: exportFidelity of the written files, as "fidelity" (null: not computed, not written)
    Json length;    // MG-2276: lengthReport of the full MIDI file, as "length" (null: not asked for, not written)
    std::map<std::string, int> counts() const;
    Json toJson() const;
};

// MG-1530 (CAP-0175 AC-4): the report's items in three separate counts: key_change items are key-name changes; every
// other item counts for its file, a MIDI file (target ending in ".mid") or the score ("score.musicxml"). The three add up
// to items.size(); any other target counts as MIDI (none is produced today).
struct LossSummary {
    int midi = 0, musicxml = 0, keyNames = 0;
    int total() const { return midi + musicxml + keyNames; }
    // "export_summary: midi_losses=<a> musicxml_losses=<b> key_name_changes=<c>", the line `midigenesis export` prints.
    std::string line() const;
};
LossSummary summarizeLosses(const ExportDropReport& report);

// MG-2276 (extends MG-015): the arranged length of the song beside the span that sounds in a written SMF file `full`
// (contract in specs/2276-.../contracts/length-report.md). Keys: arrangedBars, arrangedEndTick (start of the bar after
// the last arranged bar), arrangedFrom ("sections" or "notes"), soundedStartTick, soundedStartBar, soundedEndTick,
// soundedEndBar (bars 1-based, the end bar holds the last sounding tick), endOfTrackTick (latest end mark of the file's
// tracks), silentLeadTicks, silentTailTicks, overrunTicks. The sounded values and the three silences are null when the
// file has no note.
Json lengthReport(const Composition& song, const midi::SmfFile& full);
// MG-2318 (extends MG-101): the AI disclosure sidecar ai_disclosure.json (contract in specs/2318-.../data-model.md):
// schema "midigenesis.ai_disclosure", version 1, ai_involvement "ai_assisted" (a mark given) or "none_recorded", the
// mark's text, models, roles, app and revision (null and empty lists without a mark), licence ("" = none) and files: one
// {file, sha256, carries_mark} per written MIDI file in `midiFiles` (package-relative name, written bytes), in that order.
Json disclosureSidecar(const AiProvenanceMark* mark, const std::string& licence,
                       const std::vector<std::pair<std::string, std::vector<std::uint8_t>>>& midiFiles);
// "export_length: arranged_bars=<n> sounded_bars=<a>-<b> silent_lead_ticks=<x> silent_tail_ticks=<y> end_of_track_tick=<t>"
// ("none" for null values), the line `midigenesis export --length-report` prints.
std::string lengthReportLine(const Json& length);

// ---------------- MG-1533 (CAP-0178) ----------------
// AC-7: a chord's top note this many velocity steps above every other note of the chord is an accent (kind top_voice_accent
// when the score cannot carry it).
inline constexpr int kTopVoiceAccentSteps = 10;
// AC-3: the class of an export report item, from its kind: "cosmetic" (key_change, chord_symbol, muted_track: notation or
// names only) or "audible" (everything else, unknown kinds too). Derived, never stored: export_report.json is unchanged.
std::string dropAudibility(const std::string& kind);
// "export_drop_class: <kind>=<class>", one per kind present, in kind order (the CLI prints them after the export_drop lines).
std::vector<std::string> exportDropClassLines(const ExportDropReport& report);
// AC-5: the studio's export report view: one row per item of export_report.json, same order:
// "<target> | <kind> | <disposition> | <class> | track <name or -> | tick <tick or -> | <detail>".
std::string exportReportRow(const ExportDrop& item);
std::vector<std::string> exportReportRows(const ExportDropReport& report);
// AC-6: the register check reported beside a successful export (never blocks it): every pitched note (not drums or
// percussion, not channel 10) against its instrument range (theory::instrumentInSong, as the MG-618 hard gate).
// line: "register check: pass - every pitched note is inside its instrument's range" or "register check: <n> note(s) outside
// their instrument's range - first: track <name> note <pitch> at bar <b> (<instrument> range <low>..<high>)".
struct RegisterCheck { bool passed = true; int outside = 0; std::string line; };
RegisterCheck registerCheck(const Composition& c);

// ---------------- MG-102 MusicXML ----------------
// unsupported: one line per kind of detail the score cannot carry (unchanged since MG-102); drops: the same, item by item.
struct MusicXmlReport { std::string xml; std::vector<std::string> unsupported; int parts = 0; int measures = 0; std::vector<ExportDrop> drops; };
// MG-1225: `aiProvenance` (opt-in, default none) adds the mark as the identification field
// <miscellaneous-field name="midigenesis-ai-provenance">; without it the score bytes are unchanged.
// MG-2246: `chordSymbols` (off by default) writes the song's chords above the first part that is not drums (above the first
// part of a song with drums only), each at its own beat. A chord after the last measure or without length is left out and
// is an item of drops (kind chord_symbol).
// MG-2120: `licence` ("" = none) is written as <rights> in the identification.
struct ScoreOptions { bool chordSymbols = false; std::string licence; };
Result<MusicXmlReport> toMusicXml(const Composition& c, const AiProvenanceMark* aiProvenance = nullptr, const ScoreOptions& options = {});
// Structural check against the MusicXML partwise element order this exporter relies on (not a substitute for XSD).
std::vector<std::string> checkMusicXmlStructure(const std::string& xml);

// ---------------- MG-103 production bundle ----------------
// MG-3832: what a project records about the plan of an exported version: the plan itself and, apart from it, the request
// to the model that wrote it (model empty: no version names one).
struct RecordedPlan {
    std::string planSha256;  // empty: the version has no plan
    std::string model;
    std::optional<std::int64_t> auditId;
    // MG-2322: the mg.model_support/1 record of the plan's recorded call (modelRequest.support); unset = not written.
    std::optional<Json> support;
};
struct BundleOptions { bool renderAudio = true; bool includeVariations = true; bool includeMusicXml = true; audio::RenderOptions audio; std::uint64_t variationSeed = 99;
                       std::string failAfterFile;  // test hook: simulate a failure after writing this file
                       // MG-1041: an existing target is refused with bundle.exists unless replace is set (explicit consent:
                       // CLI --replace, the Studio prompt). With replace the old bundle moves aside only after the new one is
                       // complete and is removed only after the new one is in place; on failure it is restored (bundle.swap).
                       // Amendment 002: replace applies only to a bundle or an empty folder (existingBundle below).
                       // MG-4876: and only when the bundle holds no other files (bundle.other_files).
                       // Codes: bundle.exists (target exists, folder or file), bundle.unsafe_name (a ".." segment),
                       // bundle.no_parent, bundle.io (staging or write failed; this call's staging removed), bundle.swap.
                       bool replace = false;
                       bool failAfterSwap = false;  // test hook: simulate a failure after the old bundle moved aside
                       // Amendment 001: how long to wait while another export replaces a bundle in the same parent folder.
                       // Code bundle.busy when it is still not finished.
                       int swapWaitMs = 30000;
                       // Test hook, called at "before_moves", "between_moves" and "after_moves" of the replace.
                       std::function<void(const char*)> onSwapStep;
                       analysis::WeightProfile weights;
                       const SynthBackend* audioBackend = nullptr;  // MG-294: nullptr = original oscillator
                       // MG-669: opt-in near-literal screen report originality_screen.json (the GUI export sets it); the
                       // sources are the reference melodies to compare (none: outcome not_screened). Default off: other
                       // bundle callers are unchanged.
                       bool originalityScreen = false;
                       std::vector<analysis::ScreenSource> screenSources;
                       analysis::ScreenMode screenMode = analysis::ScreenMode::Top;  // MG-4007: the report names it
                       // MG-2304: the screen's track and feature restriction (default none: the report is unchanged);
                       // set, originality_screen.json carries the same restricted_to block as studio screen.
                       std::vector<std::string> screenTracks;
                       std::vector<analysis::SimRepr> screenFeatures;
                       bool screenRecordReferenceSet = false;  // MG-2417: reference_set in originality_screen.json
                       // MG-1225: opt-in AI provenance mark (default none: bytes unchanged). When set, every MIDI file and
                       // the score carry the mark and export_report.json lists its text as "aiProvenance".
                       std::optional<AiProvenanceMark> aiProvenance;
                       std::optional<RecordedPlan> recordedPlan;  // MG-3832: named in generation_settings.json
                       // MG-1523: also write full_composition_format0.mid, one track for players that read no other file.
                       // Code midi.format0_overlap (nothing written) when one track cannot hold the notes.
                       bool format0Midi = false;
                       bool chordSymbols = false;  // MG-2246: ScoreOptions::chordSymbols for score.musicxml
                       // MG-2120: the person's licence ("" = none: bytes unchanged): the copyright event of every MIDI
                       // file (before the AI mark) and <rights> of the score.
                       std::string licence;
                       // MG-1529: leave muted tracks out of every MIDI file, the score and the audio. The JSON files still
                       // describe the whole song; each left-out track with music is an item (muted_track) of the report.
                       // Code bundle.all_muted (nothing written) when no track with music would remain.
                       bool excludeMuted = false;
                       bool songMarks = false;  // MG-1532: midi::addSongMarks for the song file and its format 0 copy
                       bool planMarks = false;  // MG-2723: midi::addPlanMarks for full_composition.mid only; off keeps its bytes
                       // MG-1524: also write score.abc and score.ly (toTextNotation of the song that is read as notes). Codes
                       // notation.empty and notation.meter (nothing written). Default off: bundles keep their bytes.
                       bool textNotation = false;
                       // MG-2991: also write roundtrip_report.json (roundTripReport of the written score and full MIDI file).
                       // Needs the score (includeMusicXml). Default off: bundles keep their bytes.
                       bool roundTripReport = false;
                       // MG-2276: also write "length" (lengthReport of full_composition.mid) to export_report.json. Default
                       // off: bundles keep their bytes.
                       bool lengthReport = false;
                       // MG-2318: also write ai_disclosure.json (disclosureSidecar below) and list it in manifest.json.
                       // Default off: bundles keep their bytes.
                       bool disclosureSidecar = false;
                       Json revision; };  // MG-1532: the version of the song, written as "revision" to export_report.json; null = not
// musicXmlUnsupported: the MusicXML fidelity report (MusicXmlReport::unsupported) of score.musicxml, also written to
// quality_report.json as musicxmlUnsupported; empty when no MusicXML was written. midiRewritten: SmfExportReport::describe()
// of full_composition.mid, one line per same-key overlap the SMF v2 writer rewrote (research mismatch item 10, never
// silent; the per-track files carry the same notes). Callers show or log both.
struct BundleResult { std::string directory; std::vector<std::string> files; std::string manifestSha256; std::vector<std::string> musicXmlUnsupported;
                      std::vector<std::string> midiRewritten;
                      ExportDropReport dropReport;  // MG-648: also written to export_report.json in the bundle
                      // MG-1041 amendment 001: sentences about an earlier interrupted export (old bundle put back, older
                      // copy kept), and one about instruments that share a channel of the format 0 file (MG-3546 amendment 001).
                      // Empty for a normal export; callers show them.
                      std::vector<std::string> notes;
                      std::vector<ScoreFinding> notation;  // MG-1529: ScoreImport::notation of score.musicxml
                      std::optional<TextNotation> textNotation;  // MG-1524: set when score.abc and score.ly were written
                      std::string roundTrip;  // MG-2991: RoundTripReport::summary() when roundtrip_report.json was written
                      std::vector<std::string> dawWarnings; };  // MG-2318: dawExportWarnings of the written song, text lines: RoundTripReport::summary() when roundtrip_report.json was written
// MG-648: merges the score items, the MIDI rewrites and key approximations of each written MIDI file (target name, report)
// and the structure check of the score (when `score` is given) into one sorted report.
// MG-2319: with `song` (the song the score was written from) the score is also read back for the interchange level.
ExportDropReport makeExportDropReport(const MusicXmlReport* score, const std::vector<std::pair<std::string, midi::SmfExportReport>>& midiFiles,
                                      const Composition* song = nullptr);
Result<BundleResult> exportBundle(const Composition& c, const gen::ComposeRequest* request, const std::string& parentDir, const std::string& name, const BundleOptions& opt);
// MG-1041 amendment 001: a replace that was stopped between its two folder moves leaves no bundle `name` in parentDir and
// the old one in "<name>.previous-<token>". Puts that old bundle back, unchanged, and says so in `note`. Does nothing when
// the bundle exists or no such folder is there. exportBundle calls it first; a caller that asks before replacing calls it
// before it looks for an existing bundle.
// Codes: bundle.interrupted (several such folders, or an incomplete one: nothing changed, all named), bundle.busy (another
// export is replacing a bundle there), bundle.unsafe_name, bundle.no_parent, bundle.io, bundle.swap.
// unfinishedCopy: the folder name of the stopped export's own copy when it is still there, else empty.
struct BundleRecovery { bool restored = false; std::string note; std::string unfinishedCopy; };
Result<BundleRecovery> recoverInterruptedBundle(const std::string& parentDir, const std::string& name, int waitMs = 30000);
// MG-1041 amendment 002: what has the bundle's name in parentDir. Bundle: a folder whose manifest.json has the schema
// "midigenesis.bundle"; what else is in it: otherFilesInBundle. Other: any other folder or a file; exportBundle never replaces it.
enum class ExistingBundle { None, Bundle, EmptyFolder, Other };
ExistingBundle existingBundle(const std::string& parentDir, const std::string& name);
// MG-4876: the files in the bundle `name` that the export did not make, quoted and separated by commas, at most 10 and the
// number of the rest; empty when there are none. exportBundle never replaces such a bundle (code bundle.other_files).
std::string otherFilesInBundle(const std::string& parentDir, const std::string& name);
// The names of those kept folders, quoted and separated by commas, for a message about bundle.interrupted; may be empty.
std::string keptBundleCopies(const std::string& parentDir, const std::string& name);
// MG-1529: the notation mistakes of a written score (readMusicXml); empty when it has none. A score that cannot be read back
// gives one finding of the kind not_checked with the reason.
std::vector<ScoreFinding> scoreNotation(const std::string& xml);
// The song without its muted tracks. Code bundle.all_muted when it has music and all of it is muted.
Result<Composition> withoutMutedTracks(const Composition& song);
// MG-4195: one line per track whose mute flag is set, in song order, for the output of export and midi-export:
// "track <n> '<name>' is muted in the song but is in the MIDI files with its <count>, so it plays there (--exclude-muted
// leaves it out)" when leftOut is false, "track <n> '<name>' is muted in the song and is left out of the MIDI files
// (<count>)" when it is true. <n> is the 1-based place in `song`, <name> the track name or its role name, <count>
// "1 note", "N notes" or "no notes"; a part with no notes is not said to play. Empty when no track is muted.
// optionHint false leaves out " (--exclude-muted leaves it out)", for `export SONG --out`, which refuses that option.
// MG-4292: `where` replaces "the MIDI files" ("the score" for an output that is a score alone).
std::vector<std::string> mutedPartLines(const Composition& song, bool leftOut, bool optionHint = true, const std::string& where = "the MIDI files");
// For the report of files that were written from withoutMutedTracks(song): gives its items the track numbers of `song` and
// adds one item (muted_track) for `target` per left-out track with music.
void reportMutedTracks(ExportDropReport& report, const Composition& song, const std::string& target);
// MG-830 (R6-254): the export report of one written MIDI file as every MIDI export path shows it (contracts in
// specs/830-.../contracts/export-report.md). Lines: "midi_rewritten: <SmfExportReport::describe() line>" per rewrite,
// "midi_key_approximated: <the bundle's export_report.json detail>" per key approximation, then
// "export_drop: <kind>=<n>" for key_change and same_pitch_overlap when n > 0 (the bundle's kinds). Empty when nothing
// was changed.
std::vector<std::string> midiExportReportLines(const midi::SmfExportReport& r);
// {"lines": midiExportReportLines(r), "rewrites": n, "key_approximations": m}
Json midiExportReportJson(const midi::SmfExportReport& r);
// MG-1517: "export_report: <target> items=<n>" followed by midiExportReportLines(r); empty for an empty report. The CLI
// prints these lines and the studio's guided export shows them, so both say the same.
std::vector<std::string> midiExportReportText(const std::string& target, const midi::SmfExportReport& r);
// midiExportReportText, one per line; writes nothing for an empty report.
void printMidiExportReport(std::ostream& out, const std::string& target, const midi::SmfExportReport& r);

// ---------------- MG-106 reproducibility ----------------
// MG-3846: the stored request also keeps the end tempo (tempoEnd), each section's declared tension and the chord snap of
// every role that carries it (chordSnap), each written only when set; a request without them is written as before.
Json requestToJson(const gen::ComposeRequest& r);
gen::ComposeRequest requestFromJson(const Json& j);
// MG-3832: the manifest names what the seed covers (`seedScope`), the model request (`modelRequest`: from `recorded`, else
// from the model that the song itself names, else not_recorded) and the plan (`plan`) as three separate entries.
Json reproducibilityManifest(const Composition& c, const gen::ComposeRequest* request, const std::map<std::string, std::string>& environment = {},
                             const RecordedPlan* recorded = nullptr);
// MG-2609: every file that the bundle's manifest.json in `folder` lists has the recorded hash. OK as well when there is no
// manifest.json, or one of another kind. Code bundle.changed, with "<file>: <reason>" in the message.
// MG-3483: when the manifest lists preview.wav.soundfont.json (a preview made with a SoundFont), its audio.renderer entry
// must hold name, version, soundfont.name, soundfont.sha256 and soundfont.version, and the renderer name, SoundFont name
// and SHA-256 must equal the record's (contract specs/3483-mg-3483-bundle-renderer-identity/contracts).
Status checkBundleFiles(const std::string& folder);
struct ReproCheck {
    bool deterministic = false; bool identical = false; std::string reason; std::vector<std::string> missingAssets;
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278: in the song made again
};
ReproCheck reproduce(const Json& manifest, const std::string& expectedMidiSha256);

}  // namespace mg::exporter
