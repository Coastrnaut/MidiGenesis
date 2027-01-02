#pragma once
// Natural-language song brief (MG-447). Contract: specs/447-mg-447-natural-language-brief/contracts/brief.md.
// The musician's free-text prompt plus optional structured fields (genre, mood, tempo, meter, duration, instruments,
// constraints) in one strict versioned record "mg.composer.brief/1" (canonical JSON, sorted keys, exact round trip).
// The brief is user-authored intent kept in the song workspace's checkpoint draft bundle (key "composer.brief") of the
// branch being edited; it never becomes part of an accepted version by itself and never contains credentials.
// Editing only marks the draft dirty (the periodic checkpoint keeps it); nothing here dispatches. saveForDispatch() is
// the only way to obtain a BriefTicket: it validates, refuses artist/work imitation, stores the exact canonical text
// as a checkpoint draft, re-reads it and only then returns the ticket; a caller hands work to an algorithm or provider
// only with a ticket (autocreator.md section 5, commit protocol item 1: the brief is committed before any request).
// Part of mg_core: no Qt, no network.
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/key_text.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/lead_composer.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/workspace/service.h"

namespace mg::composer {

inline constexpr const char* kBriefSchema = "mg.composer.brief/1";
inline constexpr const char* kBriefDraftKey = "composer.brief";
inline constexpr std::size_t kMaxPromptBytes = 16384;  // same as the durable session brief (MG-359)
inline constexpr std::size_t kMaxGenreBytes = 64;
inline constexpr std::size_t kMaxMoodBytes = 128;
inline constexpr std::size_t kMaxInstruments = 16;
inline constexpr std::size_t kMaxInstrumentsWithLayers = 32;  // MG-3538: one name for each layer, when a number is chosen
inline constexpr std::size_t kMaxInstrumentBytes = 64;
inline constexpr std::size_t kMaxConstraints = 32;
inline constexpr std::size_t kMaxConstraintBytes = 300;
inline constexpr std::size_t kMaxProgressionBars = 64;       // MG-2269
inline constexpr std::size_t kMaxProgressionItemBytes = 16;  // MG-2269
inline constexpr double kMinBriefTempo = 20.0, kMaxBriefTempo = 300.0;
inline constexpr double kMinBriefSeconds = 2.0, kMaxBriefSeconds = 1200.0;

struct Meter {
    int numerator = 4;
    int denominator = 4;
    bool operator==(const Meter&) const = default;
};

struct SongBrief {
    std::string prompt;  // free text, may be empty
    std::optional<std::string> genre;  // MG-4135: a gen::genreProfileIds() id (case-insensitive)
    std::optional<std::string> mood;
    std::optional<double> tempo;            // BPM 20..300
    std::optional<Meter> meter;             // 1..32 / 1,2,4,8,16,32
    std::optional<double> durationSeconds;  // 2..1200
    std::vector<std::string> instruments;   // <= 16 (32 with layers), each 1..64 bytes
    std::vector<std::string> constraints;   // <= 32, each 1..300 bytes
    std::optional<int> layers;              // MG-3538: 2..32 TRACKs, drums included; written only when chosen
    std::optional<std::string> tuning;      // MG-3538: theory::lowTunings() id; written only when chosen
    // MG-1613: the lyric with its syllable split and stress marks (gen::parseLyric notation); written only when set.
    std::optional<std::string> lyrics;
    // MG-3948: how the text is read (ai::RequestReading, 2 up to the newest). Absent = 1, the reading before MG-3948, so a
    // brief stored before it, or written by hand, replays as it was made. Written only by markNewBrief.
    std::optional<int> reading;
    // MG-2269: the chords the brief asks for, one roman numeral for each bar from bar 1 (at most 64, each 1..16 bytes); written
    // only when set. `mgl validate --brief` compares them with the plan. They shape no song and are not sent to a model.
    std::vector<std::string> progression;
    bool operator==(const SongBrief&) const = default;
};

// MG-3948: the reading of the brief's text (absent mark = ai::RequestReading::Earlier).
ai::RequestReading briefReading(const SongBrief& b);
// MG-3948 FR-006: for a newly written or changed text. Sets the mark to the newest reading only when that reads the text
// differently from the brief's present reading; otherwise the brief keeps its bytes.
void markNewBrief(SongBrief& b);
// MG-3948 FR-007: for a brief without the mark whose readings differ, one line that names the words read inside other
// words and how to mark it; "" otherwise.
std::string readingNote(const SongBrief& b);

// True when the prompt is blank (spaces only) and no structured field is set.
bool briefIsEmpty(const SongBrief& b);

// ---------------- text form ----------------
Json briefToJson(const SongBrief& b);
std::string canonicalBriefText(const SongBrief& b);  // briefToJson(b).dump()
std::string briefHash(const SongBrief& b);           // sha256Hex(canonicalBriefText(b))
// Strict parse. Errors: composer.brief.json (not JSON / not an object), composer.brief.schema (missing or other
// schema), composer.brief.unknown (unknown key), composer.brief.field (wrong type), composer.brief.limit (text or list
// over its size bound, invalid UTF-8), composer.brief.reading (MG-3948: a reading this version does not know). Out-of-range numbers are kept (a draft may hold what was typed) and reported by
// briefIssues().
Result<SongBrief> parseBrief(std::string_view text);
// MG-4932: for the form that a person is still filling in (the new-song wizard's kept draft). Reads like parseBrief, but a
// text or list over its size bound is kept whole and its composer.brief.limit error is added to `overLimit`, so the person
// can shorten it. validateBrief() still refuses such a brief. Never for a stored brief of a song.
Result<SongBrief> parseKeptBrief(std::string_view text, std::vector<Error>& overLimit);

// ---------------- validation ----------------
struct BriefIssue {
    std::string field;    // prompt | genre | mood | tempo | meter | duration_seconds | instruments | constraints | progression
    std::string code;     // composer.brief.<field>
    std::string message;  // one sentence for the person
};
// Every range/content problem in field order (control characters, key-shaped text, unknown genre, ranges, sizes).
std::vector<BriefIssue> briefIssues(const SongBrief& b);
// The first issue as an error; ok when there is none.
Status validateBrief(const SongBrief& b);
// MG-4498: true when any free text of the brief, of any length, has the shape of an API key. Such a brief is never stored as a draft.
bool briefHoldsKey(const SongBrief& b);
// Which text it is, in the words of briefIssues, also when briefIssues names something else about that text; empty without a key.
std::string briefKeyIssue(const SongBrief& b);
// The rule behind it, for one text, and its message (core/key_text.h).
using mg::keyIssueText;
using mg::looksLikeKey;
// The phrase that asks to imitate an artist or a work (MG-249 detector) in the prompt, mood or constraints.
std::optional<std::string> briefArtistReference(const SongBrief& b);
// Field-by-field conversion for the offline lead composer (MG-203): prompt -> text, genre, mood, tempo, meter,
// duration. Instruments and constraints have no lead-composer field; they stay in the brief and the ticket.
orch::CompositionBrief toCompositionBrief(const SongBrief& b);
// MG-1399: the title of a song composed from a brief. A title the text states wins (called, named,
// titled or title followed by "X" in quotes, or "title: X" up to the line end). Otherwise the first words of the text, up to 60 bytes;
// a longer text gets a short mark made from the whole text, so two different briefs never share a title. A blank text
// gives an empty title.
std::string briefTitle(std::string_view text);
// MG-1399: the offline song request of a brief: the planner's reading of the text (ai::planFromConstraints), with the
// structured genre, tempo, meter, mood and duration of the brief in front of it, and briefTitle as the title. No model is
// contacted. A brief that names no metre gets the one of its genre (a jig runs in 6/8). A non-empty `preset` replaces the
// genre of the brief and leaves everything else it states; what the brief does not state is left to the preset, its form
// included. A stated tempo outside the composer's 40..200 BPM is moved to the nearer limit and `tempoNote` says so (empty
// otherwise). Errors: the first briefIssues() entry, composer.brief.empty,
// composer.brief.artist_reference, song.unknown_preset.
Result<gen::ComposeRequest> requestFromBrief(const SongBrief& b, std::uint64_t seed, const std::string& preset = {},
                                             std::string* tempoNote = nullptr);
// MG-3110: the words of the brief's text that had no effect on the request above, as written, each once, in order. A word is
// unused when the text reads the same without it (genre, tempo, key, metre, length, instruments, stated title) and it is
// not known by itself or as part of the matched genre phrase; common words ("the", "song", "key") are never listed. A
// structured field, or a non-empty `preset`, replaces what the text says, so the words for it are unused.
std::vector<std::string> unusedBriefWords(const SongBrief& b, const std::string& preset = {});
// The sentence for a person: "no effect on this song: bagpipes, dark"; at most 12 words, then the number of the others.
std::string unusedWordsText(const std::vector<std::string>& words);
// EP-25 (2026-12-03): a tempo or metre written only in the prose. tempoFromText finds the first "<n> BPM", "<n>bpm" or
// "BPM: <n>" (case-insensitive, whole word, 20..300); MG-886 adds "<n> beats per minute", "<n> beats a minute" and
// "tempo <n>" ("tempo: <n>", "tempo of <n>"); MG-1408 adds a note value ("dotted quarter = 60" is 90; the forms are in
// ai/beat_unit.h); meterFromText finds the first "<n>/<d>" with n 1..32 and d 1, 2,
// 4, 8, 16 or 32 that is not part of a longer number. toCompositionBrief and toPlanBrief use them only when the
// structured tempo or metre is unset; a structured field always wins.
// MG-4134: with the reading NoteValues (3) or later, the first tempo the prompt compiler reads (spoken form "one forty bpm",
// a correction "120 bpm, no, 126"), when it is within 20..300; the same rule as the command line.
std::optional<double> tempoFromText(std::string_view text, ai::RequestReading reading = ai::RequestReading::Earlier);
// MG-886: a tempo-like phrase of the prose as written and the number it states.
struct TempoPhrase {
    std::string text;
    double value = 0.0;  // quarter notes per minute
};
// MG-886: the tempo-like phrases (same forms as tempoFromText) whose value is outside 20..300, in order, when the text
// states no usable tempo; empty when tempoFromText finds one. Callers announce them instead of defaulting silently.
std::vector<TempoPhrase> tempoPhrasesNotUsed(std::string_view text);
// MG-3952: with the reading NoteValues (3) or later, the rule of ai::statedMeterInPrompt instead, the same rule the
// prompt compiler uses ("1/16 hats" is no metre; "waltz" is 3/4 when no fraction states one).
std::optional<Meter> meterFromText(std::string_view text, ai::RequestReading reading = ai::RequestReading::Earlier);
// MG-4136 (rule of 22 December, contracts/length.md): every length and time of a text ("32 bars", "a 3-minute", "2 minutes 30
// seconds", "two and a half minutes", "sixteen-bar"), in text order, with what it belongs to, decided from the words around it
// in its clause (clauses end at punctuation and at "then", "and", "with", "but", "plus", "followed"): the noun a "N-bar" or
// "N-minute" describes ("a 32-bar funk song", "a 30 second intro", "a 12-bar blues"); a repeat word before or after it
// ("every", "after", "the first", "each", "per"); "in total", "overall"; a part or pattern named in the clause ("the intro is
// 8 bars long", "Intro: 8 bars", "a drum groove for 8 bars"); the song or a length word named in it ("the song is 40 bars",
// "give me 32 bars", "running 52 bars"); or the length alone in its clause ("funk in E minor, 32 bars"), unless the clause before
// names a part ("the bridge, 8 bars"). Anything else is unclear.
enum class LengthOwner { Song, Part, Repeat, Unclear, OutOfRange };
struct LengthMention {
    std::optional<int> seconds;
    std::optional<int> bars;
    std::string text;  // as written
    LengthOwner owner = LengthOwner::Unclear;
};
std::vector<LengthMention> lengthMentions(std::string_view text);
// MG-4136: the length of the whole song written in the text, with the reading NoteValues (3) or later (empty before): the one
// length of lengthMentions that belongs to the whole song (1..2048 bars or 1..3600 seconds). None, or several that differ, give
// no length: the plan keeps the default and lengthNote says so. `text` is the phrase as written.
struct StatedLength {
    std::optional<int> seconds;
    std::optional<int> bars;
    std::string text;
    bool any() const { return seconds || bars; }
    bool operator==(const StatedLength&) const = default;
};
StatedLength lengthFromText(std::string_view text, ai::RequestReading reading = ai::RequestReading::Earlier);
// MG-4136: in doubt the plan keeps the default length and says so. For a brief without a duration field and without a length
// in its text (by the newest reading), whose text has lengths, the line `note: the plan keeps the default length, as the text
// gives no length for the whole song: "8 bars" (a part of the song), "4 bars" (a repeat or a form); write one length for the
// whole song, such as "32 bars long" or "3 minutes", to set it` ("several lengths for the whole song that differ" when it
// gives more than one; the owners "the whole song", "a part of the song", "a repeat or a form", "unclear", "outside 1 to 2048
// bars or 1 second to 60 minutes"); else empty.
std::string lengthNote(const SongBrief& b);
// MG-3952 (FR-004): the lines of ai::statedMeterInPrompt for each fraction of the text that is no metre ("metre 0/4 in the
// text is not used: a metre has 1 to 32 beats"). Empty for a brief with a metre field and for an earlier reading. The brief
// panel shows them; the command line names the fraction among the words without effect instead.
std::vector<std::string> meterNotes(const SongBrief& b);
// MG-4134: the refusal and correction lines of the brief's text, read with the brief's reading (ai::requestNoteLines); a
// correction only when the brief has no tempo field (the field wins). Empty for a brief read with an earlier reading,
// whose reading note names what the newest reading would read.
std::vector<std::string> requestNotes(const SongBrief& b);
// MG-466 follow-up: field-by-field pre-fill of the MG-452 plan brief - prompt, genre, mood, tempo (rounded to whole
// BPM), metre, duration (rounded to whole seconds; MG-4136: else a length in seconds or minutes of lengthFromText), instruments
// and constraints. Fields the brief leaves unset keep the
// value of `base` (the brief has no key field). The brief itself stays the saved source; nothing is stored here and
// out-of-range values are carried over so the plan editor reports them as field diagnostics.
orch::PlanBrief toPlanBrief(const SongBrief& b, orch::PlanBrief base = {});
// `base` (default orch::defaultPlanDraft()) with its brief pre-filled by toPlanBrief; sections and kinds are kept. MG-4136: a
// length in bars of lengthFromText (no duration field, no target) scales the sections to it in their proportions (the last
// takes the rest) and is kept in defaults.statedBars; the sections stay the program's own (defaults.sections).
orch::PlanDraft planDraftFromBrief(const SongBrief& b, orch::PlanDraft base = orch::defaultPlanDraft());

// ---------------- save before dispatch ----------------
struct BriefTicket {
    std::string text;    // canonical brief text exactly as stored
    std::string hash;    // sha256Hex(text)
    std::string branch;  // branch whose draft bundle holds it
    ws::CheckpointId checkpoint;  // checkpoint that stored it
};

// Stores (key, text) durably and returns the checkpoint written.
using BriefSaver = std::function<Result<ws::CheckpointRecord>(const std::string& key, const std::string& text)>;
// Re-reads the stored draft of `key` (nullopt when absent).
using BriefReader = std::function<Result<std::optional<std::string>>(const std::string& key)>;

// validate -> artist check -> save -> re-read and compare -> ticket. Errors: composer.brief.empty,
// composer.brief.<field>, composer.brief.artist_reference, composer.brief.save (the store refused; message names the
// store error), composer.brief.verify (re-read missing or different). No ticket means nothing may be dispatched.
Result<BriefTicket> saveForDispatch(const SongBrief& b, std::string branch, const BriefSaver& save, const BriefReader& reread);
// Workspace form: saver = ws::saveDraft(service, branch, key, text, Manual) (one checkpoint transaction), reader =
// ws::latestDrafts(service, branch).
Result<BriefTicket> saveForDispatch(ws::WorkspaceService& service, std::string_view branch, const SongBrief& b);

// The brief stored in the latest checkpoint drafts of `branch`: nullopt when none. Errors: composer.brief.stored (the
// stored text is not a readable brief; it is left untouched), service errors.
Result<std::optional<SongBrief>> loadBriefDraft(ws::WorkspaceService& service, std::string_view branch);

}  // namespace mg::composer
