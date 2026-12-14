#pragma once
// MG-3577: isolate a shared theme before a local edit. A replace_motif rewrites the theme statement, so every track and
// section that tiles the theme changes (transaction.cpp). cloneThemeForCell copies the theme under a new name and points
// only one track's section at the copy, so a later replace_motif on the copy changes that cell alone. Part of mg_core:
// no Qt, no I/O. Contract: specs/3577-mg-3577-generate-tools-stage-proposals/contracts/theme-isolation.md.
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/mgl/ast.h"

namespace mg::mgl {

struct ThemeCell {
    std::string track;
    std::string section;
    bool viaPhrase = false;  // the cell plays a phrase that uses the theme
    std::string phrase;      // that phrase, empty when the cell plays the theme directly
};

// Every (track, section) that sounds and tiles `theme`, in plan track order then section order. A cell tiles a theme when
// its engine is empty (no override ENGINE, no track ENGINE unless an override THEME replaces it) and its material (the
// override THEME, else the track THEME) is the theme or a phrase that uses it. Muted cells and sections outside the track's
// SECTIONS list are left out. Empty for an unknown theme.
std::vector<ThemeCell> themeConsumers(const Document& plan, const std::string& theme);

struct ThemeClone {
    Document plan;     // the input plan plus the copy, with the cell pointed at it
    std::string name;  // the copy's name: <theme>_<track>_<section>, then _2, _3... while taken
};

// Refusals (the input is never changed): mgl.clone.unknown_theme, mgl.clone.unknown_track, mgl.clone.unknown_section,
// mgl.clone.not_used (the cell does not tile the theme: other material, an engine, muted, or not played),
// mgl.clone.via_phrase (the cell tiles the theme through a phrase).
Result<ThemeClone> cloneThemeForCell(const Document& plan, const std::string& theme, const std::string& track,
                                     const std::string& section);

}  // namespace mg::mgl
