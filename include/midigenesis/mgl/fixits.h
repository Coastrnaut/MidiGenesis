#pragma once
// MG-750 (R6-170): machine-applicable fixes for the most frequent MGL diagnostics. A fix is computed after validation
// from the diagnostic itself (code, message, hint, location, JSON path) and the exact input text; no emitter changes,
// so codes, messages, hints and their order stay byte-identical. Fixes are offered only: nothing here changes a
// document unless a caller passes a fix to applyFix. Contract:
// specs/750-mg-750-machine-applicable-fixes-for-the-most-frequent-d/contracts/mgl-fixits.md. Part of mg_core: no Qt,
// no I/O, deterministic.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

// The covered codes, sorted.
const std::vector<std::string>& fixedCodes();

// At most one fix for `d` on the input `text` (MGL text, or MGL JSON when its first non-space character is '{');
// nullopt when the code has no fixer or no safe edit is found.
std::optional<Fix> computeFix(const Diagnostic& d, std::string_view text);
// Fills `fixes` of every diagnostic (up to the first mgl.too_many_diagnostics entry); clears nothing else.
void attachFixes(std::vector<Diagnostic>& ds, std::string_view text);

// Applies the text edits of `fix` to `text`. Errors: fix.form (a pointer edit, or no edit), fix.range (an edit outside
// the text or start > end), fix.overlap (two edits overlap). The input is never modified.
Result<std::string> applyFix(std::string_view text, const Fix& fix);
// Applies the pointer edits of `fix` to a JSON document. Errors: fix.form (a text edit, or no edit), fix.range (a
// pointer that does not name an existing member or element).
Result<Json> applyFixJson(const Json& doc, const Fix& fix);

// [{"rationale", "edits": [{"start", "end", "replacement"} | {"pointer", "value"}]}] (the one serialiser of every
// validation surface; callers write it only when d.fixes is non-empty).
Json fixesToJson(const Diagnostic& d);

}  // namespace mg::mgl
