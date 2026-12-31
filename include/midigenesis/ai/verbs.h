#pragma once
// MG-3589: the studio's four AI verbs over MG Chart songs (Create, Ask, Section edit, Global change), Qt-free.
// buildVerbRequest turns the person's sentence, the song (chart text and maps), the selection, the locks and the latest
// critique into one deterministic user turn (fixed section order, UTF-8, LF, no timestamps); it asks one question first
// when the target is ambiguous or a control conflicts, refuses requests that do not fit the route, songs without chart
// text for the edit verbs, and charts that no longer match the song's notes (FR-018). checkVerbReply reads the reply with
// the MG-3570 chart reader, splices a section edit into a private copy of the placement's pattern (MG-3573), rebuilds the
// notes and checks scope, locks, permitted fields and no-op. A passing reply carries the scoped proposal that the MG-3590
// candidate flow keeps; nothing here writes the song, sends anything or reads a file. Part of mg_core.
// Contract: specs/3589-mg-3589-studio-ai-verbs/contracts/verbs.md (+ amendments/001.md).
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/private_gate.h"
#include "midigenesis/ai/send_rights.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/mgl/chart.h"

namespace mg::ai::verbs {

enum class Verb { Create, Ask, SectionEdit, GlobalChange };
const char* verbName(Verb v);  // create | ask | section_edit | global_change
std::optional<Verb> verbFromName(std::string_view name);

enum class Field { Pitch, Velocity, Length, Timing, Program, Controllers };
const char* fieldName(Field f);  // pitch | velocity | length | timing | program | controllers
std::optional<Field> fieldFromName(std::string_view name);
// The fields a sentence names ("higher", "pitch", "transpose", "louder", "velocity", ...), in Field order; the panel shows
// them for confirmation as the default permitted set.
std::vector<Field> fieldsNamedIn(std::string_view sentence);

inline constexpr std::size_t kRouteLimitBytes = 400000;  // MG-3588 FR-017
inline constexpr std::size_t kMaxSentenceChars = 4000;
// Recorded by an applied verb result: SHA-256 of chartEventsText of the version's score (FR-018 reads it).
inline constexpr const char* kEventsShaKey = "mgchart.events_sha256";

struct VerbScope {
    std::string occurrenceId;        // section_edit: "s<k>", k from 1 in section order; ask: optional selection
    std::vector<std::string> lanes;  // section_edit: lane codes ("KICK", "BASS", ...)
    Tick begin = 0, end = 0;         // section_edit: [begin, end), inside the occurrence
    std::vector<Field> permittedFields;  // global_change
};

struct VerbControls {  // explicit field values beside the sentence (unset = not given)
    std::optional<int> tempo;          // bpm
    std::optional<std::string> key;    // e.g. "C# minor"
    std::optional<std::string> metre;  // e.g. "4/4"
};

struct VerbInput {
    Verb verb = Verb::Ask;
    std::string sentence;      // verbatim
    std::string baseRevision;  // "rev_..." ("" for create)
    std::string baseToken;     // workspace token of `song`
    const Composition* song = nullptr;  // current notes (create: unused)
    // MG-4740: create only: the open song that the new one would take the place of; only its locks are read. Null = no such song.
    const Composition* replaces = nullptr;
    // MG-4338: reads the private marks of the song that is open. Create without it holds no song; the others are refused.
    PrivateMarksSource privateMarks;
    VerbScope scope;
    std::string critique;  // latest stored critique, "" = none
    VerbControls controls;
    std::set<std::string> resolved;  // answered questions: "target", "tempo", "key", "metre"
    std::size_t limitBytes = kRouteLimitBytes;
    // MG-3602 (proof E): create only. The approved brief's BRIEF section (ai::brief::writerBriefBlock), sent between the
    // sentence and FORMAT; empty = no BRIEF section (the MG-3589 request bytes unchanged).
    std::string brief;
};

struct VerbQuestion {
    std::string kind;   // ambiguous_target | conflicting_control
    std::string topic;  // target | tempo | key | metre
    std::string text;
    std::vector<std::string> choices;  // ambiguous_target: "s<k> <label>"; conflict: the two values
};

struct VerbRequest {
    Verb verb = Verb::Ask;
    std::string sentence, baseRevision, baseToken, baseScoreHash;
    VerbScope scope;
    std::string songForm;  // chart | mgl | none
    bool chartStale = false;
    std::string chartText;  // the song's chart text (edit verbs)
    chart::Dialect dialect = chart::Dialect::Industrial;
    std::vector<std::string> contextBefore, contextAfter;  // section_edit: the bars the reply must repeat unchanged
    std::vector<std::string> placements;                   // section_edit: placements of the occurrence on the scope lanes
    std::string text;        // the one user turn
    std::string textSha256;
    // MG-3449: set by buildVerbRequest from the song (imported when read from a MIDI file or song text); never by the
    // caller. rights: the person's Yes for this request (the panel sets it); transports refuse imported material without it.
    sendrights::Material material;
    std::optional<sendrights::Confirmation> rights;
    SongContent content;  // MG-4338: what `text` holds of the song; transports ask privateRefusal(content) before anything else
    std::function<Status()> lastCheck;  // MG-4740: as StructuredRequest::lastCheck; transports ask it last, after their own questions
    // MG-5284 (FR-004): what the Claude API route records about the request on its opening line, codes only. branch: the branch id it
    // was made on (the panel sets it); brief: the brief part's request, recorded as verb `brief` and never applied as a verb.
    std::string branch;
    bool brief = false;
};
// MG-4805: the code of a last look that found the person's Cancel or Stop.
inline constexpr const char* kStoppedBeforeSendCode = "ai.verb.stopped";
// MG-4784: said after a Cancel, and when a cancelled send is closed, only when its request had left.
inline constexpr const char* kMayBeCharged = "A request had already been sent, so it may still be charged.";
inline std::string cancelledAfterSend() { return std::string("Cancelled. ") + kMayBeCharged; }

struct VerbPrepared {  // exactly one is set
    std::optional<VerbQuestion> question;
    std::optional<VerbRequest> request;
};

// Errors: private.* (MG-4338, first of all), ai.verb.sentence (empty or above 4000 characters), ai.verb.no_song, ai.verb.no_chart_source,
// ai.verb.chart_stale (lanes and bars named), ai.verb.scope (malformed selection), ai.verb.unknown_target (an occurrence
// or lane that does not exist, or an interval covering part of a (...)xN repeat), ai.verb.locked (lockInTheWay below),
// ai.verb.context_overflow.
Result<VerbPrepared> buildVerbRequest(const VerbInput& input);
// MG-4740: which locks of `song` refuse every answer that the verb could bring, and how to go on; empty when the request may be sent.
// buildVerbRequest asks it, and the sender asks it again right before the send with the song as it is then. Ask: always empty.
std::string lockInTheWay(Verb verb, const VerbScope& scope, const Composition& song);

// FR-018 (tightening c): the song's events in the comparable form: every lane in order (empty lanes included) with its
// notes as built (after swing), its controllers and bends in stored order, the tempo map in microseconds per quarter,
// the metre map and the sections.
std::string chartEventsText(const Composition& c);
struct ChartStaleness {
    bool hasChart = false;
    bool stale = false;
    std::vector<std::string> lanes;  // track names that differ
    std::vector<int> bars;           // bars (from 1) that differ, ascending
    std::string summary() const;     // "lanes 05 Bass; bars 17, 18"
};
ChartStaleness chartStaleness(const Composition& song);

// SC-004 (tightening b): the number of note, controller and bend events that differ between `a` and `b` outside
// `scope` (other tracks, and events of the scope tracks whose tick lies outside [begin, end)), plus differing tempo,
// metre and section rows. 0 = nothing outside the scope changed.
std::size_t wholeScoreEventDiff(const Composition& a, const Composition& b, const edit::RegenScope& scope);

enum class ReplyKind { ChartSong, Fragment, ChartFull, Text, Decline };
const char* replyKindName(ReplyKind k);  // chart_song | fragment | chart_full | text | decline

struct BarRef {
    int bar = 0;  // from 1
    bool exists = false;
    std::size_t pos = 0, len = 0;  // in the reply text
};

struct LaneChange {
    std::string lane;  // track name
    int added = 0, removed = 0, changed = 0;
};

struct BoundaryState {
    Tick tick = 0;
    std::vector<std::string> sounding;  // "<lane> <pitch>" of notes sounding across the tick
    std::vector<std::string> pedal;     // lanes with the sustain pedal down
    std::vector<std::string> bends;     // "<lane> <value>" of non-zero bends
};

struct VerbCheck {
    ReplyKind kind = ReplyKind::Text;
    std::string rawSha256;
    std::vector<std::string> diagnostics;  // what refuses the reply: the chart reader's errors with line numbers
    // MG-4260: the reader's other findings (a drum row filled with rests, for example), warnings before notes. They never refuse;
    // for an edit only the ones that the song did not have before.
    std::vector<std::string> warnings;
    std::string text;                      // answer or decline text
    std::vector<BarRef> barRefs;           // ask
    std::optional<Composition> result;     // create, section_edit, global_change
    std::string resultChart;
    bool cutOff = false;  // MG-4619: no END OF SONG line, or a fatal reading (create)
    chart::Dialect dialect = chart::Dialect::Industrial;
    edit::RegenScope scope;
    std::vector<StableId> extraProtected;
    std::vector<LaneChange> changes;
    BoundaryState atBegin, atEnd;
    std::vector<std::string> conflicts;    // boundary conflicts: Apply only after the person accepts them
    std::vector<std::string> unmet;        // checkable clauses not met
    std::vector<std::string> notChecked;   // clauses the studio cannot check
    std::vector<std::string> affectedRanges;  // global_change: "<occurrence> <lane> bars a-b"
    // MG-3795, global_change: the part the sentence names ("chorus; bass", "" when it names none) and the affected ranges
    // outside it. It informs the person; the reply is neither refused nor altered.
    std::string requestedPart;
    std::vector<std::string> outsidePart;
    std::vector<std::string> removedListed;   // section_edit: event ids the reply says it removed
    std::vector<std::string> removedEvents;   // section_edit: event ids of the base notes the reply removed
    bool canApply() const { return result.has_value() && diagnostics.empty(); }
    // The proposal for the candidate flow (base token and score of the request).
    edit::ScopedProposal proposal(const VerbRequest& request, const Composition& base) const;
};

// Refusals (song unchanged): ai.verb.unknown_target, ai.verb.context_mismatch, regen.outside_scope (notes, controllers,
// bends, tempo, metre, sections), regen.lock_violation, ai.verb.no_op, ai.verb.field_not_permitted. A reply that does not
// read is returned with diagnostics and no result (Apply disabled); a reply without the verb's blocks is a decline.
// `base` is the request's song (unused for create); `createDialect` is used by create when the sentence names no genre.
Result<VerbCheck> checkVerbReply(const VerbRequest& request, const Composition* base, std::string_view reply,
                                 chart::Dialect createDialect = chart::Dialect::Industrial);

// MG-4260: a line that starts with "SONG ": the text holds the first line of a song, also when its markers are missing. A
// single pattern is no song.
bool holdsChartText(std::string_view text);

// The dialect the sentence's genre names (industrial or funk), if any.
std::optional<chart::Dialect> dialectNamedIn(std::string_view sentence);

// MG-3589 FR-014: the outcome of one verb, recorded with the MG-3588 call record id.
struct VerbOutcome {
    std::string kind;  // applied | cancelled | refused | declined | answered
    std::string code;  // refused: the refusal code
    std::string versionId;  // applied: the new version
    std::string callRecordId;
    std::string key;  // MG-5284 (M5): the record (project key) of the answer it is about; empty: the song it was sent for
    std::string text() const;  // "ai.verb.outcome <kind> [code] [version] call=<id>"
};

}  // namespace mg::ai::verbs
