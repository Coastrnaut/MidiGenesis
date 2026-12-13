#pragma once
// Studio 2.0 shell integration (MG-406). Qt-free, part of mg_core.
// - the startup shell choice: --shell=<name> or --shell <name> (last wins, case-insensitive); without the flag the
//   default shell, which is Studio 2.0 only because the parity gate passed (kStudio2IsDefault, recorded in
//   docs/lab/engineering/rounds/round3/performance/measured-results.md). Windows built in code keep the classic studio unless they ask for Studio 2.0;
// - the per-user preference table: which settings both shells share and which each shell keeps for itself;
// - the parity report: every classic menu command and panel and how the Studio 2.0 window reaches it.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace mg::shell {

inline constexpr std::string_view kClassicShell = "classic";
inline constexpr std::string_view kStudio2Shell = "studio2";
// The parity gate's recorded outcome. When true the studio starts in Studio 2.0 unless --shell=classic is given.
inline constexpr bool kStudio2IsDefault = true;
inline constexpr std::string_view kDefaultShell = kStudio2IsDefault ? kStudio2Shell : kClassicShell;

struct ShellChoice {
    std::string shell;      // "classic" or "studio2"
    bool fromFlag = false;  // a recognised --shell chose it
    bool unknown = false;   // the last --shell named something else (or nothing): the default is used
    std::string requested;  // that unknown name, for the message
};
// Parses the command line (arguments after the program name). Other arguments are ignored.
ShellChoice chooseShell(const std::vector<std::string>& args);
// The status message for an unknown choice ("" when the choice is known).
std::string unknownShellMessage(const ShellChoice& c);

struct PreferenceRule {
    std::string_view key;   // a settings key, or a group prefix ending in '/'
    bool shared;            // the same value applies in both shells
    std::string_view note;  // why (shown in the parity document)
};
// Every per-user settings group the studio writes, and whether both shells share it.
const std::vector<PreferenceRule>& preferenceRules();
const PreferenceRule* preferenceRule(std::string_view key);  // exact key, else longest prefix; null when unknown
// Where each shell keeps its dock arrangement ("window/state" classic, "window/studio2/state" Studio 2.0).
std::string dockStateKey(std::string_view shell);

// Parity: a classic window object and how the Studio 2.0 window reaches it.
enum class Reach : std::uint8_t { SameMenuCommand, MergedDock, SameDock, Missing };
std::string_view reachId(Reach r);  // "same-menu-command", "merged-dock", "same-dock", "missing"
struct ParityRow {
    std::string object;  // action or dock object name
    std::string kind;    // "action" | "dock"
    Reach reach = Reach::Missing;
    std::string route;   // menu path or merged dock and tab
    bool keysDiffer = false;
};
struct ParityReport {
    std::vector<ParityRow> rows;
    std::size_t missing() const;
    std::size_t keyDifferences() const;
    bool passes() const { return !rows.empty() && missing() == 0 && keyDifferences() == 0; }
    std::string summary() const;  // "parity: <n> objects (<a> commands, <d> docks), <m> missing, <k> key differences"
};

}  // namespace mg::shell
