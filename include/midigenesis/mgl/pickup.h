#pragma once
// MG-831 (R6-255, RP-178 F4-04): the silent-pickup warning. PICKUP adds a bar 0 before bar 1, but sections, themes and
// engines start at bar 1, so only PATCH NOTE operations on bar 0 sound in the pickup. Shared by compile and preview, so
// `midigenesis mgl compile`, `mgl validate`, MCP mgl.validate and the studio check report it identically.
// Part of mg_core: no Qt, no I/O.
#include <vector>

#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

// One warning `mgl.compile.pickup_empty` (path /pickup) when the plan sets PICKUP and no PATCH writes a NOTE into bar 0;
// otherwise none. Never an error.
std::vector<Diagnostic> pickupEmptyDiagnostics(const Document& doc);

}  // namespace mg::mgl
