#pragma once
// Context minimization (MG-488). Pure C++20 in the composition core (no Qt, no network, no I/O). A scoped context
// shares only what a task needs: tempo, meter and key; the selected tracks' notes that start in the selected bars;
// the chords and sections overlapping those bars; the locks there as constraints (locked tracks elsewhere only by
// reference); the musician's constraints (redacted, capped); and, only with the wider-context opt-in, summaries of the
// rest of the song (sections, and the other tracks by role, note count and pitch range, never their notes). Private
// tracks and regions are removed first and are never shared under any option (only counts remain); the metadata map
// is never read; the title and track names follow the MG-179 sharing toggles. The context is compact JSON
// (user-authored strings are JSON strings), deterministic and bounded.
//
// rawMediaViolation detects raw audio or file content in a request (data: and file: URIs, long base64 runs, audio and
// MIDI file signatures, NUL bytes); the shared privacy layer (PrivacyFilteredProvider) refuses such requests with
// privacy.raw_media before anything is sent unless PrivacyPolicy::allowRawMedia is set.
// The private tracks and regions of this file are those the calling code names. The private marks that a person sets are
// another thing: ai/private_gate.h keeps such a song away from every AI as a whole (MG-4338).
#include <cstddef>
#include <cstdint>
#include <map>
#include <string_view>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::ai {

inline constexpr std::size_t kMaxContextNotes = 20000;
inline constexpr std::size_t kMaxContextConstraints = 16;
inline constexpr std::size_t kMaxConstraintChars = 400;
inline constexpr std::size_t kRawMediaBase64Run = 256;

// 0-based bars, like Section::startBar; bars == 0 means "to the end of the song". Track 0 means every track.
struct PrivateRegion {
    StableId track = 0;
    int startBar = 0;
    int bars = 0;
};

struct ContextScope {
    std::vector<StableId> tracks;          // selected tracks (required)
    int startBar = 0;                      // 0-based
    int bars = 0;                          // 0 = to the end of the song; clipped to the song length
    std::vector<std::string> constraints;  // the musician's constraints (redacted; each capped at 400 characters)
    bool widerContext = false;             // opt-in summaries of the rest of the song
    std::vector<StableId> privateTracks;   // never shared
    std::vector<PrivateRegion> privateRegions;
    std::size_t maxNotes = 2000;           // 1..20000; deterministic truncation beyond (marked)
};

struct ScopedContext {
    Json context;
    std::string text;  // compact canonical JSON of `context`
    int sharedTracks = 0;
    int sharedNotes = 0;
    int lockedNotes = 0;            // shared notes marked locked
    int withheldPrivateTracks = 0;  // selected or summarisable tracks withheld as private
    int withheldPrivateNotes = 0;   // notes of shared tracks withheld by private regions
    // MG-1306: chord entries left out whole because they overlap a bar whose harmony is withheld: a private harmony track
    // (pad, piano, chords, strings), or a private region of one, sounds there and no shared harmony track does. The
    // context then carries withheld.harmony {bars, chords, statement}; a song without such a bar is unchanged byte for byte.
    std::size_t withheldChords = 0;
    bool truncated = false;
    bool wider = false;
    RedactionReport report;
};

// MG-2531: the song's bar count and the per-track references ("<role> <n>", or the redacted name when track names are
// shared) exactly as buildScopedContext uses them.
int contextSongBars(const Composition& c);
std::map<StableId, std::string> contextTrackRefs(const Composition& c, const PrivacyPolicy& policy);

// Codes: context.empty_selection, context.unknown_track, context.bad_range, context.bad_limits.
Result<ScopedContext> buildScopedContext(const Composition& c, const ContextScope& scope, const PrivacyPolicy& policy);

// MG-1306: one line per private track ("Private track '<name>': not sent (<n> notes)") and per private region ("Private
// part of '<name>', bars <a>-<b>: not sent (<n> notes)", 1-based bars), in order. For the local preview only: it is never
// passed to a request builder and its lines never reach a request.
std::vector<std::string> localExclusionMarkers(const Composition& c, const ContextScope& scope);

// "data_uri" | "file_uri" | "base64" | "signature" | "binary" for the first match in the system prompt, the turn texts
// or tool-result contents; nullopt when clean. Tool definitions (product constants) are not checked.
std::optional<std::string> rawMediaViolation(const StructuredRequest& req);

// ---- MG-2480 (extends MG-388/MG-488): the consent preview's shared-field rows ----
// Read from the request content itself, never from a fixed list or from the policy alone, so the preview cannot drift
// from what is sent. Order is fixed: tempo, metre, key, title, note_events, chords, sections, locks, constraints,
// song_sections, track_summaries, withheld; a row appears only when its part of the request is present and non-empty.
// `covers` is plain text without note content; `count` is the number of items (1 for tempo, metre, key and title).
struct SharedFieldRow {
    std::string field;
    std::string covers;
    std::int64_t count = 0;
};
// The MG-488 scoped context (ScopedContext::context).
std::vector<SharedFieldRow> scopedContextFields(const Json& context);
// The MG-179 musical summary text (minimalScoreContext).
std::vector<SharedFieldRow> summaryContextFields(std::string_view summary);
// One line per row: "field: covers (count)".
std::string sharedFieldsText(const std::vector<SharedFieldRow>& rows);

}  // namespace mg::ai
