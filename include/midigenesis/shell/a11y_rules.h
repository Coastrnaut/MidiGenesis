#pragma once
// MG-2787 (specs/2787-mg-2787-extends-mg-541-accessibility-gate) Qt-free accessibility rules for the studio gate:
// - AC-2: the reading-order rule (MG-608) as a function over a Tab cycle, now applied to panels as well as dialogs;
// - AC-3: rules over a snapshot of the accessibility tree that mirror Axe.Windows error rules as they apply to Qt's UI
//   Automation bridge. The ids are ours; each names the Axe.Windows rule it mirrors. No tool result is claimed.
// Contract: specs/2787-mg-2787-extends-mg-541-accessibility-gate/contracts/a11y-rules.md.
#include <cstddef>
#include <string>
#include <vector>

namespace mg::shell {

struct TabStop {
    int x = 0, y = 0;  // window coordinates, px
};
// Upward moves (next stop more than `tolerance` px above the current one) around the cycle, the wrap included.
// More than 1 is a reading-order finding.
int readingOrderUpMoves(const std::vector<TabStop>& cycle, int tolerance = 24);

struct UiaElement {
    std::string path, role, name, help;
    bool visible = true;
    int x = 0, y = 0, w = 0, h = 0;  // screen bounds
    int parent = -1;                 // index into the snapshot, -1 for the root
    bool clipsChildren = false;      // a scrolling viewport: its children may extend beyond it
};
struct A11yFinding {
    std::string rule, path, detail;
    bool operator==(const A11yFinding&) const = default;
};
inline constexpr std::size_t kUiaMaxNameLength = 512;

// uia.bounds_empty            (BoundingRectangleNotAllZeros): a visible element with zero width or height
// uia.bounds_outside_parent   (BoundingRectangleContainedInParent): a visible element not inside its visible parent
//                              (1 px tolerance; children of a clipping viewport are exempt)
// uia.name_whitespace         (NameNotWhiteSpace): a non-empty name made only of white space
// uia.name_length             (NameIsReasonableLength): a name over 512 characters
// uia.help_equals_name        (HelpTextNotEqualToName): help text equal to a non-empty name
std::vector<A11yFinding> uiaRuleFindings(const std::vector<UiaElement>& tree);

}  // namespace mg::shell
