#pragma once
// MGL diagnostics (MG-147): severity, stable code, actionable message, JSON path or source location.
// Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/time.h"

namespace mg::mgl {

enum class Severity { Error, Warning, Note };

// 1-based line/column (columns count Unicode code points); 0 means unknown. offset is in bytes.
struct SourceLocation {
    int line = 0;
    int column = 0;
    std::size_t offset = 0;
    bool known() const { return line > 0; }
    bool operator==(const SourceLocation&) const = default;
};

// MG-750: one edit of a machine-applicable fix. Exactly one form: text form [start, end) UTF-8 byte span of the exact
// input (BOM included) with `replacement` (pointer empty), or JSON form `pointer` (non-empty JSON pointer) with `value`.
struct FixEdit {
    std::size_t start = 0;
    std::size_t end = 0;
    std::string replacement;
    std::string pointer;
    std::string value;
    bool operator==(const FixEdit&) const = default;
};

// MG-750: a fix offered with a diagnostic (never applied by validation): a one-line rationale and at least one edit.
struct Fix {
    std::string rationale;
    std::vector<FixEdit> edits;
    bool operator==(const Fix&) const = default;
};

// MG-4024: where in the song a message holds. A check that names a bar hands over the tick (and what it knows beside it);
// PlanPlaces (warning_place.h) completes it, or works the whole place out from the JSON pointer. Bars count from 1, a pickup
// is bar 0; the tick counts from the start of the song.
struct WarningPlace {
    std::string lane;             // the track; empty when the message is not about one track
    std::string section;          // with sectionBar; empty for a pickup
    int sectionBar = 0;           // from 1
    std::optional<int> songBar;   // absent with a barReason
    std::optional<Tick> tick;     // absent with a barReason
    std::size_t places = 0;       // 1 or more when songBar is there
    std::string scope = "construct";  // construct | track | song
    std::string barReason;        // whole_song | not_played | plan_has_errors | list_cut
    std::string lineReason;       // json_plan | list_cut
    std::string namesKind;        // theme | harmony, when the message counts the bars of that one
    std::string namesName;
    int namesBar = 0;
    // What a check hands over for PlanPlaces, never written out:
    std::optional<std::size_t> themeItem;  // with namesKind theme: the index of the note or rest that the message names
    std::string engine;           // the message holds only where the track plays this engine
    // False until PlanPlaces has run (or the check itself gave a reason): commands that are no plan check show no place.
    bool complete() const { return songBar.has_value() || !barReason.empty(); }
    bool operator==(const WarningPlace&) const = default;
};

struct Diagnostic {
    Severity severity = Severity::Error;
    std::string code;     // e.g. "mgl.schema.unknown_field"
    std::string message;  // human-readable, actionable
    std::string path;     // JSON pointer for JSON input ("/tracks/0/engine"), empty for text input
    SourceLocation location;
    std::string hint;     // optional suggestion ("did you mean 'bass_octave'?")
    std::vector<Fix> fixes;  // MG-750: offered fixes (at most one today); filled by mgl::attachFixes, empty by default
    std::optional<WarningPlace> place;  // MG-4024: filled by the plan checks only; never part of the message or of formatDiagnostic
};

std::string severityName(Severity s);
// "<line>:<col>: error <code>: <message>" or "<path>: error <code>: <message>" (+ " (hint: ...)").
std::string formatDiagnostic(const Diagnostic& d);
// MG-2238: the offending text of a diagnostic in its source: the token at its location (an identifier or number run, a
// quoted string through its closing quote, else one UTF-8 character), "end of file" at the end of the text, the value at
// its JSON pointer (compact JSON) when the text is JSON and no line is known; "" when there is nothing to quote (a
// song-level diagnostic). Terminal-safe and at most 40 bytes (sanitizeText). formatDiagnostic is unchanged.
std::string diagnosticQuote(const Diagnostic& d, std::string_view text);
bool hasErrors(const std::vector<Diagnostic>& ds);
// MG-166: terminal-safe text. Escapes C0 controls and DEL (`\xNN`), invalid UTF-8 bytes (`\xNN`) and bidirectional controls
// U+200E/F, U+202A..U+202E, U+2066..U+2069 (`\u{XXXX}`); clips to maxBytes with "...". Applied by DiagnosticSink::report (message,
// hint, path) and formatDiagnostic, so diagnostics never carry raw input control sequences.
std::string sanitizeText(std::string_view text, std::size_t maxBytes = 1024);
// MG-166: sanitizes every text field and keeps at most `limit` diagnostics plus one final "mgl.too_many_diagnostics" (an error
// when the whole list has one, else a warning, MG-5331);
// applied where stages concatenate diagnostics (compile, preview, plan check) so API results stay bounded.
void boundDiagnostics(std::vector<Diagnostic>& ds, std::size_t limit = 100);
std::size_t countCode(const std::vector<Diagnostic>& ds, const std::string& code);

// Bounded diagnostic collector: after `limit` entries one final "mgl.too_many_diagnostics" error is
// appended and further reports are dropped (full() becomes true so callers can stop early).
class DiagnosticSink {
public:
    explicit DiagnosticSink(std::size_t limit = 100) : limit_(limit) {}
    void report(Diagnostic d);
    void error(std::string code, std::string message, std::string path = {}, SourceLocation loc = {}, std::string hint = {});
    void warning(std::string code, std::string message, std::string path = {}, SourceLocation loc = {}, std::string hint = {});
    bool full() const { return overflowed_; }
    bool hasErrors() const { return errors_ > 0; }
    const std::vector<Diagnostic>& diagnostics() const { return ds_; }
    std::vector<Diagnostic> take() { return std::move(ds_); }

private:
    std::size_t limit_;
    std::size_t errors_ = 0;
    bool overflowed_ = false;
    std::vector<Diagnostic> ds_;
};

}  // namespace mg::mgl
