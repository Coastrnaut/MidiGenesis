#pragma once
// Studio 2.0 auxiliary windows (MG-405). Qt-free, part of mg_core.
// Detachable editor and analysis views in their own top-level windows (for a second monitor). An auxiliary window is a
// view: it reads the one song through the shared presentation model, edits only through the one document (one undo
// step per gesture), shares the one transport, selection and playhead, and owns nothing. Closing it detaches the view
// and nothing else: playback, AI tasks, the song, pending saves and the main window carry on.
// This module holds the bookkeeping (kinds, limits, open set, saved placement) and the placement rule that puts a saved
// window back on a monitor that still exists.
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::shell {

enum class AuxKind : std::uint8_t { Editor, Analysis };
inline constexpr std::array<AuxKind, 2> kAuxKinds{AuxKind::Editor, AuxKind::Analysis};
inline constexpr int kMaxAuxPerKind = 2;  // two extra editors (e.g. two monitors) and two analysis windows

std::string_view auxKindId(AuxKind k);     // "editor", "analysis"
std::string_view auxKindLabel(AuxKind k);  // "Editor", "Analysis"
std::string_view auxActionId(AuxKind k);   // "actionOpenEditorWindow", "actionOpenAnalysisWindow"
std::string auxGeometryKey(AuxKind k, int slot);  // "shell/aux/<kind>/<slot>" (view preference)

struct AuxRect {
    int x = 0, y = 0, w = 0, h = 0;
    bool operator==(const AuxRect&) const = default;
};

// Places a saved window rectangle on the current monitors (available areas, primary first): unchanged when at least
// a 64x64 piece of its title strip (top 32 px) is on one monitor; otherwise moved to the monitor it overlaps most, or
// the primary one, keeping its size but shrunk to fit; never smaller than minSize. Empty screens -> nullopt.
std::optional<AuxRect> placeOnScreens(const AuxRect& saved, const std::vector<AuxRect>& screens, int minW = 480, int minH = 320);

class AuxRegistry {
public:
    // Errors: shell.aux.limit (kMaxAuxPerKind windows of that kind already open).
    Result<int> open(AuxKind k);          // returns the slot (0-based, lowest free)
    Status close(AuxKind k, int slot);    // shell.aux.unknown when not open
    int count(AuxKind k) const;
    int total() const;
    std::vector<int> openSlots(AuxKind k) const;  // ("slots" is a Qt keyword)

private:
    std::array<std::array<bool, kMaxAuxPerKind>, 2> open_{};
};

}  // namespace mg::shell
