#pragma once
// MGL exact note directives (MG-155). Contract: specs/155-mg-155-exact-note-directives/contracts/patch-directives.md
// and mgl-ast-v1.md §9.4. Patches are plan data; applying them edits the score of record (mg::Composition) inside
// whole-bar regions only, honours track/note/section/chord locks and is transactional (all patches or nothing).
// Part of mg_core: no Qt, no I/O.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {

struct PatchReport {
    int notesAdded = 0;
    int notesRemoved = 0;
    int notesModified = 0;  // distinct notes whose velocity or articulation changed
    int controlsAdded = 0;
    int controlsReplaced = 0;
    int controlsRemoved = 0;
};

struct PatchResult {
    bool ok = false;
    std::vector<Diagnostic> diagnostics;  // errors (when !ok) and warnings such as mgl.patch.boundary_note
    PatchReport report;
};

// normal | staccato | legato | accent | tenuto | marcato
std::optional<Articulation> articulationFromName(const std::string& name);

// Static patch rules (region, per-op arguments, MIDI ranges); called by validateSemantics.
std::vector<Diagnostic> checkPatches(const Document& doc);

// Applies every patch of `doc` in order to `c`. On any error `c` is left unchanged.
PatchResult applyPatches(Composition& c, const Document& doc, const MusicalTimeline& timeline);

}  // namespace mg::mgl
