// MG-406 shell integration. See integration.h.
#include "midigenesis/shell/integration.h"

#include <algorithm>
#include <cctype>

namespace mg::shell {

namespace {
std::string lower(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}
}  // namespace

ShellChoice chooseShell(const std::vector<std::string>& args) {
    ShellChoice c;
    c.shell = std::string(kDefaultShell);
    constexpr std::string_view kEq = "--shell=";
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        bool given = false;
        std::string value;
        if (a.size() >= kEq.size() && std::string_view(a).substr(0, kEq.size()) == kEq) {
            given = true;
            value = a.substr(kEq.size());
        } else if (a == "--shell") {
            given = true;
            if (i + 1 < args.size()) value = args[++i];
        }
        if (!given) continue;
        const std::string name = lower(value);
        if (name == kClassicShell || name == kStudio2Shell) {
            c.shell = name;
            c.fromFlag = true;
            c.unknown = false;
            c.requested.clear();
        } else {  // the last flag wins: an unknown name falls back to the default
            c.shell = std::string(kDefaultShell);
            c.fromFlag = false;
            c.unknown = true;
            c.requested = value;
        }
    }
    return c;
}

std::string unknownShellMessage(const ShellChoice& c) {
    if (!c.unknown) return {};
    const std::string shown = c.requested.empty() ? std::string("(no value)") : "\"" + c.requested + "\"";
    return "Unknown --shell value " + shown + "; started " + (c.shell == kStudio2Shell ? "Studio 2.0" : "the classic studio") +
           ". Use --shell=classic or --shell=studio2.";
}

const std::vector<PreferenceRule>& preferenceRules() {
    static const std::vector<PreferenceRule> rules = {
        {"keymap/", true, "key overrides (MG-527 editor): one map for both shells"},
        {"ui/", true, "theme choice, reduced motion, follow playhead, text scale"},
        {"midi/", true, "MIDI input and output devices"},
        {"export/", true, "export assistant choices"},
        {"network/", true, "network mode, allowlist and local endpoint profiles"},
        {"consent/", true, "provider consent grants and policy"},
        {"studio/", true, "provider and model choices"},
        {"window/geometry", true, "the main window's size and place (the same window in both shells)"},
        {"window/state", false, "classic dock arrangement (classic panel set)"},
        {"window/studio2/state", false, "Studio 2.0 dock arrangement (consolidated panel set)"},
        {"shell/", false, "Studio 2.0 workspace, level, layouts, folds, splitter sizes and undocked windows"},
        {"viewSession/", false, "Studio 2.0 per-song view of .mgproj files (MG-404)"},
    };
    return rules;
}

const PreferenceRule* preferenceRule(std::string_view key) {
    const PreferenceRule* best = nullptr;
    for (const auto& r : preferenceRules()) {
        const bool prefix = !r.key.empty() && r.key.back() == '/';
        const bool match = prefix ? key.substr(0, r.key.size()) == r.key : key == r.key;
        if (match && (!best || r.key.size() > best->key.size())) best = &r;
    }
    return best;
}

std::string dockStateKey(std::string_view shell) { return shell == kStudio2Shell ? "window/studio2/state" : "window/state"; }

std::string_view reachId(Reach r) {
    switch (r) {
        case Reach::SameMenuCommand: return "same-menu-command";
        case Reach::MergedDock: return "merged-dock";
        case Reach::SameDock: return "same-dock";
        case Reach::Missing: break;
    }
    return "missing";
}

std::size_t ParityReport::missing() const {
    return static_cast<std::size_t>(std::count_if(rows.begin(), rows.end(), [](const ParityRow& r) { return r.reach == Reach::Missing; }));
}
std::size_t ParityReport::keyDifferences() const {
    return static_cast<std::size_t>(std::count_if(rows.begin(), rows.end(), [](const ParityRow& r) { return r.keysDiffer; }));
}
std::string ParityReport::summary() const {
    const auto actions = std::count_if(rows.begin(), rows.end(), [](const ParityRow& r) { return r.kind == "action"; });
    const auto docks = std::count_if(rows.begin(), rows.end(), [](const ParityRow& r) { return r.kind == "dock"; });
    return "parity: " + std::to_string(rows.size()) + " objects (" + std::to_string(actions) + " commands, " + std::to_string(docks) +
           " docks), " + std::to_string(missing()) + " missing, " + std::to_string(keyDifferences()) + " key differences";
}

}  // namespace mg::shell
