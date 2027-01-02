#pragma once
// Optional AI planning layer contracts (MG-061, MG-064..MG-067, MG-069, MG-076). Pure C++20, no network:
// providers are abstract; the loopback HTTP client lives in mg_qtsupport. Mock providers test protocols only and
// are never reported as real model results.
#include <array>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/instrument_requests.h"
#include "midigenesis/ai/private_gate.h"
#include "midigenesis/core/json.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/generators/preset_alias.h"
#include "midigenesis/generators/song.h"

namespace mg::ai {

// ---------------- MG-061 plan schema and provider ----------------
// harmony: optional roman list "i VI III VII"; tension: optional declared section tension 0..1 (absent = neutral, research
// mismatch item 14), carried to gen::FormSection::tension by requestFromPlan.
struct PlanSection { std::string label; std::string type; int bars = 8; double energy = 0.5; std::string harmony; std::optional<double> tension{}; };
struct TrackPlan { TrackRole role = TrackRole::Lead; std::string engine; std::string instrument; std::string notes; };
// MG-3384: the beat unit of a tempo written with another note value ("dotted quarter = 72"): quarters per beat (not 1),
// the number as written per minute (the midpoint for a range) and the written text. Provenance only: the song reads tempo.
struct TempoBeat { double quartersPerBeat = 1; double perMinute = 0; std::string written; };
struct SongPlan {
    std::string title;
    std::string genre;         // preset id
    double tempo = 120;
    // MG-2550: end tempo of an accelerando (JSON "tempo_end", 40..200, written only when set); the song's tempo rises
    // linearly bar by bar from tempo at the first bar to tempoEnd at the last. Unset or equal to tempo = steady.
    std::optional<double> tempoEnd;
    // MG-3384: JSON "tempo_beat" {"quarters_per_beat", "per_minute", "written"}, written only when set (offline plan from a
    // new brief (ConstraintSet::newBrief) whose first tempo has a non-quarter unit, steady tempo); on load it must agree with tempo: |clamp(per_minute x
    // quarters_per_beat, 40, 200) - tempo| <= 0.01, else plan.tempo_beat. A plan without it is read as before.
    std::optional<TempoBeat> tempoBeat;
    // MG-3385: where the metre and the length came from, for a plan of a new brief: control ("meter", "length") -> source
    // ("explicit" stated, "inherited" from the genre word or the preset, "default"). JSON "sources", written only when
    // set; on load every key must be a control and every value a source, else plan.sources. Absent = as before.
    std::map<std::string, std::string> sources;
    // MG-3321: the tracks' instrument names are played (a new brief's prompt named them). JSON "instruments_applied",
    // written only when true; absent = as before (the instrument names of stored plans are not played).
    bool instrumentsApplied = false;
    KeySignature key;
    int meterNumerator = 4, meterDenominator = 4;
    std::vector<PlanSection> sections;
    std::vector<TrackPlan> tracks;
    std::string mood;
    std::vector<std::string> themes;  // textual theme descriptions
    std::string provenance;    // "algorithmic", "mock", or "llm:<model>@<endpoint>"
    int totalBars() const;
};
Json planToJson(const SongPlan& p);
Result<SongPlan> planFromJson(const Json& j);     // strict schema validation, typed errors
Result<SongPlan> planFromText(const std::string& text);  // extracts the first JSON object (models may wrap it)

// MG-4051: `sent` is false when the request failed before it left the computer (a local budget, policy, consent or
// credential refusal: ai::failedBeforeSending); such a request is not counted as sent.
// MG-4883: the code of a request that a lock of the song stopped (StructuredRequest::lastCheck). No offline plan takes its place: that song
// could not go in either.
inline constexpr const char* kComposeLockedCode = "compose.locked";
// MG-4707: a paid request held because saving the song fails (the studio's persistence.paused); like a lock, it ends the
// plan with its own words and no offline song in its place.
inline constexpr const char* kSavePausedCode = "persistence.paused";
// The refusals that end a plan with nothing in its place: a lock of the song (MG-4883), a failing save (MG-4707) and a
// private mark (MG-4338, for every model).
inline bool endsPlanWithoutFallback(const std::string& code) {
    return code == kComposeLockedCode || code == kSavePausedCode || isPrivateRefusal(code);
}
struct ProviderResponse {
    std::string text;
    std::string model;
    bool ok = true;
    std::string error;
    bool sent = true;
    std::string locked;      // the message of a refusal that ends the plan (endsPlanWithoutFallback)
    std::string lockedCode;  // MG-4707: its code (kComposeLockedCode when empty)
};
class PlanProvider {
public:
    virtual ~PlanProvider() = default;
    virtual std::string name() const = 0;
    virtual bool isMock() const = 0;
    virtual ProviderResponse complete(const std::string& system, const std::string& user) = 0;
};
// Scripted mock for protocol tests: returns responses in order (repeating the last).
class MockProvider : public PlanProvider {
public:
    explicit MockProvider(std::vector<std::string> responses) : responses_(std::move(responses)) {}
    std::string name() const override { return "mock"; }
    bool isMock() const override { return true; }
    ProviderResponse complete(const std::string&, const std::string& user) override;
    int calls() const { return calls_; }
    std::string lastUser() const { return lastUser_; }
private:
    std::vector<std::string> responses_;
    int calls_ = 0;
    std::string lastUser_;
};
struct RetryReport { int attempts = 0; std::vector<std::string> failures; int sent = 0; };  // MG-4051: sent = requests that left the computer
// Asks the provider for a plan. A reply that arrived but is not a valid plan is repaired by asking again with the reason,
// up to maxAttempts (MG-061). MG-2570: a failed provider call (timeout, dropped connection, server error, 401/403, a rate
// limit the budget loop gave up on) is never sent again: it ends the attempts at once with plan.retries_exhausted
// ("provider call failed and was not resent: ..."); only the MG-176 budget loop resends, and only a rate limit.
Result<SongPlan> requestPlan(PlanProvider& p, const std::string& prompt, int maxAttempts, RetryReport* report = nullptr);
std::string planSystemPrompt();  // JSON schema instructions sent to models (genre-neutral engine catalogue)

// MG-173 amendment (engine catalogue): the engine ids a model may name per track role. Every id is an enabled
// member of gen::GeneratorRegistry::builtin(); the lists are deterministic and bounded. For each role the order is:
// the strategy of the genre preset named in the prompt (if any), the strategies all genre presets use for that role
// (preset order), the planner default for the role, then registry strategies declaring the role (registry order).
inline constexpr std::size_t kMaxEngineIdsPerRole = 8;
struct EngineCatalog {
    std::string genre;  // preset id detected in the prompt ("" = none)
    std::vector<std::pair<TrackRole, std::vector<std::string>>> roles;  // every TrackRole, in enum order
    const std::vector<std::string>& forRole(TrackRole r) const;
    std::vector<std::string> allIds() const;  // sorted, unique union of the role lists
};
EngineCatalog planEngineCatalog(const std::string& prompt = "");
std::string planSystemPrompt(const std::string& prompt);  // as above, plus the engine catalogue for this prompt
// Repair guidance for a rejected plan reply: for each track (bounded) whose engine is not an allowed catalogue id,
// names the id and lists the allowed ids for that track's role. Empty when every engine is allowed.
std::string engineRepairHint(const Json& plan, const EngineCatalog& catalog);
// Offline-safe planning: try the provider (if any) and fall back to the deterministic algorithmic planner.
// MG-634: presetNote announces how the algorithmic planner chose its preset from the prompt (never a silent fallback).
// MG-064 fix (RP-164 X8): keyNote announces the key the algorithmic planner used: the stated key, or "key not stated;
// using <key> (default of preset <id>)" when the prompt names none (never a silent default).
// MG-064 tempo fix (RP-164 X8): tempoNote likewise announces the tempo: the stated tempo, or "tempo not stated; using
// <n> BPM (default of preset <id>)".
// MG-2207: unsupportedNote names the prompt words the algorithmic planner ignored (unsupportedWordsNotice below); empty
// when every word was read or common, and when a model made the plan.
struct FallbackReport { bool usedProvider = false; std::string note; RetryReport retries; std::string presetNote; std::string keyNote; std::string tempoNote; std::string unsupportedNote; };
struct ConstraintSet;
Result<SongPlan> planWithFallback(PlanProvider* provider, const std::string& prompt, int maxAttempts, std::uint64_t seed, FallbackReport* report = nullptr);

// ---------------- MG-064 prompt compiler ----------------
// Key grammar (MG-064 fix after research RP-164 X8, 2026-12-03). A key is a note letter A-G starting a word, an optional
// accidental and a mode:
//   accidental: "#", "♯", "♭", "b" ("Bb", "Eb"), or "sharp"/"flat" joined by nothing, spaces or a hyphen ("B-flat",
//               "B flat", "F-sharp", "F sharp");
//   mode:       a full mode word (major, minor, dorian, phrygian, lydian, mixolydian, aeolian, locrian; any case,
//               optionally after spaces or a hyphen) is accepted anywhere, as the Round 1 grammar did ("e minor");
//               short forms need the context rule below: "maj"/"min" after a space, or "m" joined to the note ("Em").
//   bare tonic: a note with no mode word is a MAJOR key ("in E", "in C", "in B-flat").
// Context rule for short forms and bare tonics (avoids false positives such as the article in "in a dark mood"): the
// note letter is written as a capital and the previous word is "in", "key" or "key of" ("in E", "in Em", "key of A",
// "key: F#"); a lowercase letter or any other previous word is not a key, except (MG-2603) a lowercase letter with a
// joined accidental after the same words: "in e-flat", "key of a-sharp", "in f#", "in b♭" are bare-tonic major keys
// ("in eb", "in a flat field" and "in g" stay unread).
// Round1 keeps the historical regex (full mode word required, no hyphen); the MG-286 comparative benchmark pins it so
// its committed report stays reproducible. Every key Round1 finds, Current finds identically (tested).
enum class PromptKeyGrammar { Round1, Current };
struct StatedKey { KeySignature key; std::size_t offset = 0; std::string text; bool modeStated = false; };
std::vector<StatedKey> statedKeysInPrompt(const std::string& prompt, PromptKeyGrammar grammar = PromptKeyGrammar::Current);
std::string describeKey(const KeySignature& k, bool preferFlats = false);  // "E major", "Bb minor", "D mixolydian"
struct KeyResolution {
    bool stated = false;
    std::string matched;       // the prompt text that stated the key ("" when none)
    std::string announcement;  // "key E minor (stated "in E minor")", "key E major (tonic stated "in E"; mode not stated,
                               // major by default)" or "key not stated in the prompt" (completed by the planner)
    bool modeStated = false;   // MG-3381: the prompt named the mode (mode word or short form); false for a bare tonic
                               // and when no key was stated. The key value is unchanged: a bare tonic is still major.
};
// Tempo grammar (MG-064 fix after research RP-164 X8, 2026-12-03). A stated tempo is a number with a 2- or 3-digit
// integer part (optional decimals) that does not continue a longer number or word ("1200 bpm", "a1990 bpm" state
// none), written with a unit or after a tempo word (case-insensitive):
//   unit after:   "120 bpm", "120BPM", "120-bpm", "~100 bpm", "92 beats per minute", "92 beats a minute";
//   number words: (MG-3329) 10..999 in the MG-886 forms, before a unit only: "ninety beats a minute", "one hundred
//                 twenty bpm" ("ninety people" and "one-twenty bpm" state none);
//   word before:  "tempo 140", "tempo: 140", "tempo of 140", "a tempo of about 140", "bpm 92", "BPM: 128" (the number
//                 must end the word: "tempo 12/8", "tempo 120s" state none);
//   range:        "90-100 bpm", "90 - 100 bpm", "90–100 bpm", "90 to 100 BPM", "tempo 90-100": the midpoint (95; 92.5
//                 for "90-95 bpm") when the first bound is lower than the second.
// The first stated tempo wins; a different later one is reported as a conflict. Tempo words ("slow", "fast",
// "upbeat") are not read: no word-to-BPM mapping exists, so they state no tempo; genre words such as "downtempo"
// choose a preset whose default tempo is then announced. Numbers without a unit or tempo word ("808", "1990s",
// "track 12") are never a tempo. The planner clamps a stated tempo to 40-200 BPM and says so.
// MG-1408: a tempo written with a note value ("dotted quarter = 60") is converted to quarter notes per minute (90); the
// forms are in beat_unit.h and Round1 does not read them.
// Round1 keeps the historical regex ("<2-3 digits> bpm", read as the last 2-3 digits of a longer number and the upper
// bound of a range); the MG-286 comparative benchmark pins it so its committed report stays reproducible. Every
// single tempo Round1 reads from a number that starts a word, Current reads identically (tested).
enum class PromptTempoGrammar { Round1, Current };
struct StatedTempo {
    double bpm = 0;
    std::size_t offset = 0;
    std::string text;
    bool range = false;
    double quartersPerBeat = 1;  // MG-1408: 1.5 when the text states dotted quarters
    double low = 0, high = 0;    // MG-2550: the range's bounds (Current grammar, range only; else 0)
    double correctedFrom = 0;    // MG-4134 (reading 3): the tempo a correction replaced ("120 bpm, no, 126"); 0 = none
    std::vector<std::string> unread;  // MG-4134 (reading 3): phrases after words of correction not taken ("no 140 bpm")
};
std::vector<StatedTempo> statedTemposInPrompt(const std::string& prompt, PromptTempoGrammar grammar = PromptTempoGrammar::Current);
std::string formatBpm(double bpm);  // "92", "92.5"
struct TempoResolution {
    bool stated = false;
    std::string matched;  // the prompt text that stated the tempo ("" when none)
    bool range = false;   // the tempo is the midpoint of a stated range
    double quartersPerBeat = 1;  // MG-1408: not 1 when the number was converted from another note value
    // MG-2603: set by applyTempoWords when a tempo word, not a number, gave the tempo: the word, its kind (slow, fast,
    // moderate) and the preset whose band it read; otherWords are later tempo words, unusedWord a tempo word that a
    // stated tempo overrode.
    std::string word, wordKind, wordPreset;
    // MG-1405: the fixed range of the word on the TempoWordRoute::Ranges route (0 = no range: a moderate word or the
    // MG-2603 route).
    double rangeLow = 0, rangeHigh = 0;
    std::vector<std::string> otherWords;
    std::string unusedWord;
};
struct ConstraintSet {
    std::optional<std::string> genre;
    std::optional<double> tempo;
    // MG-2550: set only when the first stated tempo is a range and the prompt has an accelerando word (accelerando,
    // accel, accelerating, "speeding up", "speed up"; whole words): the range's lower and upper bound. tempo keeps the
    // midpoint, so every reader other than planFromConstraints is unchanged.
    std::optional<double> tempoStart, tempoEnd;
    std::optional<KeySignature> key;
    std::optional<double> durationSeconds;
    std::optional<std::pair<int, int>> meter;
    std::string durationText, meterText;  // MG-2603: the prompt text that stated the length and the metre ("" when none)
    // MG-3385: "explicit" when the metre was written as digits (MG-4310: or in words, "six-eight"), "inherited" when a genre
    // word gave it ("waltz"), else "".
    std::string meterSource;
    // MG-3385: the first length written in number words ("two-minute", "ninety seconds"; one..twenty, thirty, forty, fifty,
    // sixty, ninety, then minute(s)/second(s), joined by a space or a hyphen). Taken only by readAsNewBrief.
    std::optional<double> proseDurationSeconds;
    std::string proseDurationText;
    std::vector<TrackRole> instruments;
    std::optional<std::string> mood;
    double creativity = 0.5;   // 0 conservative .. 1 adventurous
    double complexity = 0.5;
    std::vector<std::string> conflicts;   // human-readable conflict flags
    std::vector<std::string> explicitChoices;
    gen::PresetResolution presetResolution;  // MG-634: how the prompt's genre words resolved (genre unset on fallback)
    KeyResolution keyResolution;             // MG-064 fix: whether the prompt stated the key (never a silent default)
    TempoResolution tempoResolution;         // MG-064 tempo fix: whether the prompt stated the tempo (never silent)
    // MG-3321: instrument names (instrument_requests.h), Current grammar only (Round1 reads none). The planner gives each
    // untaken catalogued request's part that instrument; the report says whether the song plays it.
    std::vector<InstrumentRequest> instrumentRequests;
    // MG-3321/MG-3385: true only where a new brief is read (generate --prompt sets it after compilePrompt). A stored request
    // or brief replayed leaves it false and is planned as before: the instrument names and the length in words are then
    // reported but not applied.
    bool newBrief = false;
};
// MG-3948: how the words of a request are read. A higher reading includes everything of the lower ones.
//   Earlier (1)    instrument, mood, creativity and complexity words also count inside other words ("arp" in "sharp").
//                  The default: every stored request and brief is read this way, so it replays as it was made.
//   WholeWords (2) those words count only as whole words (a letter, a digit or a byte above 0x7F belongs to a word),
//                  an instrument word also with a plural "s", plus the joined forms of joinedInstrumentWords().
//   NoteValues (3) MG-3952: the metre of the text is statedMeterInPrompt (a note value such as "1/16 hats" is no metre;
//                  a fraction outside 1 to 32 beats is named in a conflict).
//   MetreWords (4) MG-4310, MG-5030: a metre in words is read ("three-quarter time", "in six eight", "common time"), words for
//                  a metre that give none are named, "not a waltz" gives none, and a fraction with upper number 1 is a metre
//                  only before "time", "metre", "meter" or "signature" ("1/16 synth line" is none).
// New requests (typed text, the wizard, the simple window, the offline plan without a model) use kNewestRequestReading; a new
// brief stores leastReadingLikeNewest.
enum class RequestReading { Earlier = 1, WholeWords = 2, NoteValues = 3, MetreWords = 4 };
inline constexpr RequestReading kNewestRequestReading = RequestReading::MetreWords;
// MG-4134: the tempi as a request of `reading` reads them; reading 3 adds the spoken form ("one forty bpm" = 140) and
// corrections ("120 bpm, no, 126" = 126, correctedFrom 120). Earlier readings equal the two-argument form.
std::vector<StatedTempo> statedTemposInPrompt(const std::string& prompt, PromptTempoGrammar grammar, RequestReading reading);
// MG-3952 (specs/3952-mg-3952-request-metre-against-note-values/contracts/metre.md): the metre stated in the text.
// A candidate is N/D (spaces around the slash allowed, N one or two digits, D 2, 4, 8 or 16), no part of a longer number,
// word, date or fraction. It is a note value when a note word follows (after spaces or a hyphen, or after one
// describing word) and N is 1 or the note word is "note"/"notes". The first other candidate with N 1..32 is the metre
// (source "explicit"); every other candidate outside 1..32 gives the conflict "metre 0/4 in the text is not used: a metre
// has 1 to 32 beats". Without a metre, "waltz" gives 3/4 (source "inherited").
struct StatedMeter {
    std::optional<std::pair<int, int>> meter;
    std::string text, source;
    std::vector<std::string> conflicts;
    bool refused = false;  // MG-4310: the only line says that the person refused the waltz; nothing is left open
};
// MG-4310: reading MetreWords also reads the words of specs/4310-mg-4310-metre-in-words-is-read-or-warned/contracts/words.md. A
// fraction wins over words, words over "waltz". Words that give no metre add one conflict line (metreNoteLine is true for it).
StatedMeter statedMeterInPrompt(const std::string& prompt, RequestReading reading = RequestReading::NoteValues);
bool metreNoteLine(const std::string& conflict);
const std::vector<std::string>& noteValueWords();   // note, hat, hihat, hi-hat, bass line, bassline, arp, arpeggio, roll, triplet
const std::vector<std::string>& describingWords();  // straight, swung, dotted, closed, open, steady, running, fast, soft, synth, bass
// MG-3948 FR-002: joined instrument words read by WholeWords (each also with a plural "s") and their parts.
const std::vector<std::pair<std::string, TrackRole>>& joinedInstrumentWords();
ConstraintSet compilePrompt(const std::string& prompt, PromptKeyGrammar grammar = PromptKeyGrammar::Current,
                            PromptTempoGrammar tempoGrammar = PromptTempoGrammar::Current,
                            RequestReading reading = RequestReading::Earlier);
// MG-3948: a new request, read with kNewestRequestReading (Current key and tempo grammar).
ConstraintSet compileNewPrompt(const std::string& prompt);
// MG-4310: the lowest reading from NoteValues on that reads this text as the newest does; a new brief stores this number.
RequestReading leastReadingLikeNewest(const std::string& prompt);
// MG-3948: true when the two readings give a different request for this text (everything the planner uses).
bool requestReadingsDiffer(const std::string& prompt, RequestReading a, RequestReading b);
// MG-3948: the words that the earlier reading finds inside another word, each pair once, in text order:
// {"arp", "sharp"} for "jazz in C sharp minor". Plurals and joined forms of FR-002 are not listed.
struct WordInside { std::string word, inside; };
// MG-3948 FR-003: the instrument words (of instrumentWords()) that `reading` finds in the request, in list order: the
// same matcher compilePrompt uses, so a read-back names exactly the parts the planner was given.
std::vector<std::string> statedInstrumentWords(const std::string& prompt, RequestReading reading);
std::vector<WordInside> wordsReadInside(const std::string& prompt);
// MG-3948/MG-3952: what the earlier reading reads in this text that the newest does not, one phrase each, in the order
// words, metre: "\"arp\" counts inside \"sharp\"", "\"1/16\" is the metre". Empty when both read it alike.
std::vector<std::string> earlierReadingDifferences(const std::string& prompt);
// MG-4134: the conflict lines of c that a person must see for a request: each refused part ("\"without drums\" is not
// understood: ...") and each tempo correction ("tempo 120 corrected to 126"), in their order. The read-back, a studio brief
// and compose show the same lines.
std::vector<std::string> requestNoteLines(const ConstraintSet& c);
// MG-3321/MG-3385: marks c as a new brief (newBrief) and takes a length in words when no digit length was stated. Only
// the entry points that read a new brief call it; a replayed stored brief is planned as before.
void readAsNewBrief(ConstraintSet& c);
// MG-3385: the take comparison columns, "prompt sources: requested meter 4/4; inherited length 32 bars; defaulted none".
// Each item is a control, its value and an optional option suffix (" (--meter)").
struct SourceItem { std::string control, value, source, option; };
std::string sourcesLine(const std::vector<SourceItem>& items);
// The announced key line for a plan made from c: "prompt key: E minor (stated "in E minor")", for a bare tonic (MG-3381)
// "prompt key: E major (tonic stated "in E"; mode not stated, major by default)" or
// "notice: key not stated; using D minor (default of preset progressive_trance)".
std::string keyAnnouncement(const ConstraintSet& c, const KeySignature& used, const std::string& preset);
// The announced tempo line: "prompt tempo: 92 BPM (stated "92 bpm")", "prompt tempo: 95 BPM (stated "90-100 bpm",
// midpoint of the range)", "prompt tempo: 90 BPM (stated "dotted quarter = 60", converted to quarter notes)",
// "prompt tempo: 200 BPM (stated "250 bpm", clamped to 40-200 BPM)",
// "prompt tempo: accelerando 120 to 128 BPM (stated "120 to 128 bpm")" (MG-2550: tempoEnd is the plan's end tempo) or
// "notice: tempo not stated; using 128 BPM (default of preset progressive_trance)".
std::string tempoAnnouncement(const ConstraintSet& c, double used, const std::string& preset, std::optional<double> tempoEnd = std::nullopt);
// MG-2207: the prompt's words that the compiler above does not support, each once (ASCII case ignored), as first written,
// in prompt order. A word is a run of letters, digits and bytes >= 0x80, joined by '-', '\'', '.' or '/' between two
// of them, with a '#' after a letter kept ("F#"). It is unsupported when the compile result reads the same without it
// (the word blanked with 'x', so its neighbours keep their places) and the word alone reads the same as an empty
// prompt, unless it is a common word ("a", "the", "with", "song", "bpm", ...) or a word of the matched genre phrase.
// The reading compared is everything the planner uses: genre and its resolution, tempo with its resolution, key,
// length, metre, instruments, mood, creativity, complexity and the conflicts. Prompts over kUnsupportedWordLimit words
// are not checked (empty list; the notice says so).
inline constexpr std::size_t kUnsupportedWordLimit = 2000;
// MG-3948: read with `reading`, the reading of the planner for the same request (new requests: the newest).
std::vector<std::string> unsupportedPromptWords(const std::string& prompt, RequestReading reading = kNewestRequestReading);
// The notice beside the plan: "" when no word is unsupported, otherwise
// "notice: unsupported words ignored: \"fast\", \"808\"", or for an over-long prompt
// "notice: prompt too long to check for unsupported words".
std::string unsupportedWordsNotice(const std::string& prompt, RequestReading reading = kNewestRequestReading);
// MG-2603 tempo words (whole words, any case; "very" is not read):
//   slow:     slow, slowly, laid-back, laid back, largo, adagio          -> the low end of the preset's tempo band
//   fast:     fast, quick, uptempo, up-tempo, upbeat, allegro, presto    -> the high end
//   moderate: moderate, mid-tempo, midtempo, medium tempo, moderato, andante -> the preset's default tempo
struct TempoWord { std::string word, kind; std::size_t offset = 0; };
std::vector<TempoWord> tempoWordsInPrompt(const std::string& prompt);
// When c states no tempo, the first tempo word sets c.tempo from the band of c's preset (the matched genre, else the
// fallback preset) and c.tempoResolution records it; with a stated tempo the first word is kept as unusedWord. Used by
// `midigenesis generate --prompt` only; compilePrompt itself never reads tempo words.
// MG-1405: the route. PresetBand is the MG-2603 reading above (stored and recorded work: a request without the
// MG-1405 field replays it). Ranges, for new briefs: slow -> the preset low clamped into 60-80 BPM, fast -> the preset
// high clamped into 130-160, "upbeat" (its own kind on this route) -> the preset default clamped into 110-130; moderate
// words keep the preset default.
enum class TempoWordRoute { PresetBand, Ranges };
void applyTempoWords(ConstraintSet& c, const std::string& prompt, TempoWordRoute route = TempoWordRoute::PresetBand);

// ---------------- MG-065 hierarchical planner ----------------
// The instrument words that a prompt and `generate --instruments` know, with their parts ("flute" -> Winds).
const std::vector<std::pair<std::string, TrackRole>>& instrumentWords();
// The parts of a song with these instruments: the preset's parts that are named, its drums, bass, lead and pad, and one
// part for every named instrument that the preset does not have. Without instruments: every part of the preset.
std::vector<TrackPlan> partsForInstruments(const gen::GenrePreset& preset, const std::vector<TrackRole>& instruments);
Result<SongPlan> planFromConstraints(const ConstraintSet& c, std::uint64_t seed);  // algorithmic, deterministic
gen::ComposeRequest requestFromPlan(const SongPlan& p, std::uint64_t seed);
// MG-2791: the composition wizard's Complexity and Creativity (0..1, clamped; 0.5 = no change). Complexity moves every
// section energy by (complexity - 0.5) x 0.6 within 0..1; creativity <= 0.3 turns on shareLabelMaterial and reuseTheme,
// creativity >= 0.7 sets the lead's chord_snap to 0 where the request sets it. At 0.5 / 0.5 the request is unchanged.
void applyWizardDials(gen::ComposeRequest& r, double complexity, double creativity);
// MG-2989: where the two sliders (0..100) rest and what the song hears of them. Creativity has one stop for each of its
// three outcomes. Complexity moves in steps of 5 between low and high; beyond the ends no section's energy changes.
struct WizardDialSteps {
    static constexpr std::array<int, 3> creativityStops{30, 50, 70};
    static constexpr std::array<const char*, 3> creativityNames{"Restate", "As planned", "Free lead"};
    static constexpr int complexityStep = 5;
    int complexityLow = 0, complexityHigh = 100;
    bool hasSections = false;  // false: Complexity has nothing to change
};
// From the section energies of the request as it is before applyWizardDials.
WizardDialSteps wizardDialSteps(const gen::ComposeRequest& beforeDials);
int snapCreativity(int value);  // the stop with the same outcome
int snapComplexity(int value, const WizardDialSteps& steps);  // the nearest step inside the range
// What is wrong with a shown state (empty: nothing): a value off its stops or outside the range, or another range shown.
std::vector<std::string> checkWizardDialState(const WizardDialSteps& steps, int complexity, int creativity, int shownLow, int shownHigh);
struct PhraseRequest { int track; int section; int startBar; int bars; TrackRole role; std::string instruction; };
std::vector<PhraseRequest> phraseRequests(const SongPlan& p);

// ---------------- MG-066 phrase generation with LLM ----------------
struct PhraseValidation { std::vector<Note> notes; std::vector<std::string> rejected; };
// Parses {"notes":[{"start":ticks,"duration":ticks,"pitch":0-127,"velocity":1-127}]} relative to the phrase start.
Result<PhraseValidation> parsePhraseJson(const std::string& text, const PhraseRequest& req, const TimeMap& tm, int low, int high);
// Applies an LLM phrase to a track, never touching locked tracks/notes; falls back to `fallbackStrategy` on failure.
// MG-2302: source is "mock" (notes from a provider that labels itself mock), "model" (from a provider that does not) or
// "fallback" (the deterministic strategy); only "model" counts as model validation. validationNote: "mock result: not model
// validation", "fallback: not model validation", or "" for a model.
struct PhraseOutcome {
    bool usedModel = false;
    std::string engine;
    std::vector<std::string> log;
    std::string source;
    bool modelValidation = false;
    std::string validationNote;
};
Result<PhraseOutcome> generatePhraseWithModel(PlanProvider& p, Composition& c, StableId trackId, const PhraseRequest& req,
                                              const std::string& fallbackStrategy, int maxAttempts);

// ---------------- MG-067 critic ----------------
struct CriticIssue { std::string section; int startBar = 0; int bars = 0; std::string category; double severity = 0.5; std::string explanation; std::string proposal; };
struct CriticReport { std::vector<CriticIssue> issues; std::string source; bool isOpinion = true; };
Result<CriticReport> parseCriticJson(const std::string& text, const Composition& c, const std::string& source);
std::string summarizeForCritic(const Composition& c);  // compact symbolic summary sent to the critic


// ---------------- MG-076 hybrid router ----------------
enum class EngineKind { Rule, Procedural, Neural, LLM };
struct EngineChoice { TrackRole role; EngineKind kind; std::string engine; std::string fallback; };
struct RouteDecision { TrackRole role; std::string requested; std::string actual; EngineKind actualKind; bool fellBack; std::string reason; };
class EngineAvailability {
public:
    virtual ~EngineAvailability() = default;
    virtual bool available(EngineKind kind, const std::string& engine) const = 0;
};
class OfflineAvailability : public EngineAvailability {
public:
    bool available(EngineKind kind, const std::string& engine) const override;
};
Result<std::vector<RouteDecision>> routeEngines(const std::vector<EngineChoice>& choices, const EngineAvailability& avail);
// Composes with routed engines (neural/LLM engines are honoured only when available, else deterministic fallback).
// `engineSwaps` (MG-4278) receives the parts that another engine than the routed one played.
Result<Composition> composeRouted(const gen::ComposeRequest& base, const std::vector<EngineChoice>& choices, const EngineAvailability& avail,
                                  std::vector<RouteDecision>* decisions = nullptr, std::vector<gen::EngineSwap>* engineSwaps = nullptr);

}  // namespace mg::ai
