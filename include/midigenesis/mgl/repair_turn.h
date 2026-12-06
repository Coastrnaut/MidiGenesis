#pragma once
// MG-751 (R6-173): one offline repair turn at a chosen information level. The first error diagnostic of a plan is
// reduced to the level (code < locator < hint < fix), the frozen mechanical repairer edits the plan using only that
// information, and the result is scored by error counts. Contract:
// specs/751-mg-751-agent-facing-mgl-studio-commands-and-grammar-bun/contracts/mgl-studio-cli.md and the spec
// Clarifications. Part of mg_core: no Qt, no I/O, deterministic.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

enum class RepairInfo { Code, Locator, Hint, Fix };
// "code" | "locator" | "hint" | "fix"; nullopt for anything else.
std::optional<RepairInfo> repairInfoFromName(std::string_view name);
std::string repairInfoName(RepairInfo level);

// The diagnostic as the repairer may see it: fields above `level` are cleared (code: code and severity only; locator:
// + location and path; hint: + message and hint; fix: + fixes).
Diagnostic reduceDiagnostic(const Diagnostic& d, RepairInfo level);
// The reduced diagnostic as JSON (only the fields the level carries).
Json reducedDiagnosticJson(const Diagnostic& reduced, RepairInfo level);

// The frozen mechanical repairer: returns the edited text, or the text unchanged when the level gives no usable edit.
//  code:    mgl.parse.missing_header (insert "MGL 1" first), mgl.parse.unclosed_block (append "}");
//  locator: + delete the line the diagnostic points at for mgl.parse.duplicate_statement, mgl.sem.duplicate_name;
//  hint:    + replace the first quoted word of the message by the hint's "did you mean X?" name, at its first whole-word
//           occurrence (no location used);
//  fix:     + apply the first offered fix (text form).
std::string mechanicalRepair(std::string_view text, const Diagnostic& reduced, RepairInfo level);

// repaired (0 errors after) | improved (fewer) | unchanged (equal) | worse (more); not_applicable when before == 0.
std::string scoreRepair(std::size_t errorsBefore, std::size_t errorsAfter);

}  // namespace mg::mgl
