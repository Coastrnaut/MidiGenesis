#pragma once
// The warnings about the time before bar 1. PICKUP adds a bar 0 before bar 1, but sections and engines start at bar 1, so only
// PATCH NOTE operations on bar 0 and the upbeat of a theme (its own PICKUP, MG-1478) sound there. Shared by compile and preview,
// so `midigenesis mgl compile`, `mgl validate`, MCP mgl.validate and the studio check report them identically.
// Part of mg_core: no Qt, no I/O.
#include <vector>

#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {

// MG-831: one warning `mgl.compile.pickup_empty` (path /pickup) when the plan sets PICKUP and nothing sounds in bar 0.
// MG-1478: one warning `mgl.compile.upbeat_silent` (path /themes/<i>/pickup) for each theme that a track starts with in bar 1
// while the plan's PICKUP is missing or shorter than the theme's upbeat. Never an error.
std::vector<Diagnostic> pickupDiagnostics(const Document& doc, const Arrangement& a, const MotifResolution& motifs, const MusicalTimeline& tl);

}  // namespace mg::mgl
