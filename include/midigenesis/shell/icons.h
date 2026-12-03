#pragma once
// Studio 2.0 semantic icons (MG-403). Qt-free, part of mg_core.
// The icons are the project's original MG-312 drawings (docs/lab/engineering/rounds/round3/design/icons/*.svg, 16x16 grid, single colour
// "currentColor"); the build embeds the files and this module parses the small SVG subset they use into flattened
// shapes, so the GUI draws them with the theme's colour at any scale without an SVG renderer and without image assets.
// Supported subset (anything else is refused): <path d> with absolute M, L, H, V, A, Z; <rect x y width height rx>;
// <circle cx cy r>; attributes fill and stroke ("none" | "currentColor"), stroke-width, stroke-dasharray.
// An icon never carries meaning alone: every control that shows one keeps its text or spoken name (color redundancy
// and icon redundancy, MG-532).
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::shell {

struct IconPoint {
    double x = 0, y = 0;
    bool operator==(const IconPoint&) const = default;
};

struct IconShape {
    std::vector<IconPoint> points;  // flattened outline (arcs and rounded corners as short segments)
    bool closed = false;
    bool filled = false;
    bool stroked = true;
    double strokeWidth = 1.5;
    std::vector<double> dash;  // stroke-dasharray (empty = solid)
};

struct IconSpec {
    std::string id;       // token id, e.g. "play", "save-failed"
    std::string meaning;  // tokens.json icons.<id>.meaning (spoken / tooltip text)
    std::string file;     // e.g. "play.svg"
    std::vector<IconShape> shapes;
};

// Errors: shell.icon.malformed (not an <svg> 16x16 document), shell.icon.unsupported (element, attribute value or
// path command outside the subset), shell.icon.empty (no drawable shape).
Result<std::vector<IconShape>> parseIconSvg(std::string_view svg);

// Every icon named in the embedded tokens (icons section), parsed from the embedded files, in token order.
const std::vector<IconSpec>& builtinIcons();
const IconSpec* findIcon(std::string_view id);
std::string_view embeddedIconFile(std::string_view file);  // raw bytes as built ("" when unknown)

// Shell control -> icon id (transport buttons, status words). Every entry names an existing icon.
struct IconUse {
    std::string_view control;  // object name or status id
    std::string_view icon;
};
const std::vector<IconUse>& shellIconUses();
// Icon of a project-header save state (mg::shell::headerSaveId): saved and saved_to_file -> "saved", saving ->
// "saving", not_saved -> "not-saved", save_failed -> "save-failed", read_only -> "lock", no_changes -> "" (none).
std::string_view saveStateIcon(std::string_view headerSaveId);

// Geometry fingerprint for distinctness checks: the shapes rasterised on a coarse 32x32 grid (row-major bits).
std::vector<bool> iconMask(const IconSpec& icon);

}  // namespace mg::shell
