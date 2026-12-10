#include "midigenesis/shell/responsive.h"

#include <algorithm>

namespace mg::shell {

namespace {
std::size_t idx(PanelArea a) { return static_cast<std::size_t>(a); }

std::vector<std::string_view> split(std::string_view s, char sep) {
    std::vector<std::string_view> out;
    std::size_t start = 0;
    for (;;) {
        const std::size_t p = s.find(sep, start);
        out.push_back(s.substr(start, p == std::string_view::npos ? std::string_view::npos : p - start));
        if (p == std::string_view::npos) break;
        start = p + 1;
    }
    return out;
}

bool parseNames(std::string_view list, std::vector<std::string>& out) {
    out.clear();
    if (list.empty()) return true;
    for (std::string_view n : split(list, ',')) {
        if (n.empty() || !findPanel(n)) return false;
        if (std::find(out.begin(), out.end(), n) != out.end()) return false;  // duplicates are not produced by encode
        out.emplace_back(n);
    }
    return true;
}

std::string joinNames(const std::vector<std::string>& names) {
    std::string out;
    for (const auto& n : names) {
        if (!out.empty()) out += ',';
        out += n;
    }
    return out;
}

std::optional<PanelArea> parseArea(std::string_view id) {
    for (PanelArea a : kPanelAreas)
        if (panelAreaId(a) == id) return a;
    return std::nullopt;
}

// Fold order of the automatic planner: bottom, right, left.
constexpr std::array<PanelArea, 3> kAutoOrder{PanelArea::Bottom, PanelArea::Right, PanelArea::Left};
}  // namespace

std::string_view panelAreaId(PanelArea a) {
    switch (a) {
        case PanelArea::Left: return "left";
        case PanelArea::Right: return "right";
        case PanelArea::Bottom: return "bottom";
    }
    return "left";
}

bool FoldState::anyFolded() const {
    return std::any_of(areas.begin(), areas.end(), [](const AreaFold& f) { return f.mode != FoldMode::None; });
}

std::string encodeFoldState(const FoldState& s) {
    std::string out = "v1";
    for (PanelArea a : kPanelAreas) {
        const AreaFold& f = s.at(a);
        out += ';';
        out += panelAreaId(a);
        out += '=';
        if (f.mode == FoldMode::None) continue;
        out += f.mode == FoldMode::User ? "u:" : "a:";
        out += joinNames(f.panels);
        out += '/';
        out += joinNames(f.front);
    }
    return out;
}

std::optional<FoldState> decodeFoldState(std::string_view text) {
    const auto parts = split(text, ';');
    if (parts.size() != 4 || parts[0] != "v1") return std::nullopt;
    FoldState s;
    std::array<bool, 3> seen{};
    for (std::size_t i = 1; i < parts.size(); ++i) {
        const std::size_t eq = parts[i].find('=');
        if (eq == std::string_view::npos) return std::nullopt;
        const auto area = parseArea(parts[i].substr(0, eq));
        if (!area || seen[idx(*area)]) return std::nullopt;
        seen[idx(*area)] = true;
        const std::string_view body = parts[i].substr(eq + 1);
        if (body.empty()) continue;  // not folded
        if (body.size() < 2 || body[1] != ':' || (body[0] != 'u' && body[0] != 'a')) return std::nullopt;
        AreaFold& f = s.at(*area);
        f.mode = body[0] == 'u' ? FoldMode::User : FoldMode::Automatic;
        const std::string_view lists = body.substr(2);
        const std::size_t slash = lists.find('/');
        if (slash == std::string_view::npos || lists.find('/', slash + 1) != std::string_view::npos) return std::nullopt;
        if (!parseNames(lists.substr(0, slash), f.panels) || !parseNames(lists.substr(slash + 1), f.front)) return std::nullopt;
        // A dock may have been moved to another area by the musician, so membership is not checked against the catalog
        // area; the shell folds the docks it finds in the area at fold time.
        for (const auto& n : f.front)
            if (std::find(f.panels.begin(), f.panels.end(), n) == f.panels.end()) return std::nullopt;
    }
    return s;
}

std::string foldSettingKey(Workspace w, Level l) {
    return "shell/fold/" + std::string(workspaceId(w)) + "/" + std::string(levelId(l));
}

std::string editSplitterSettingKey(Level l) { return "shell/editSplitter/" + std::string(levelId(l)); }

bool centreFits(const FitInput& in, const std::array<bool, 3>& shown) {
    int w = in.windowWidth, h = in.windowHeight - in.chromeHeight;
    if (shown[idx(PanelArea::Left)]) w -= in.areas[idx(PanelArea::Left)].extent;
    if (shown[idx(PanelArea::Right)]) w -= in.areas[idx(PanelArea::Right)].extent;
    if (shown[idx(PanelArea::Bottom)]) h -= in.areas[idx(PanelArea::Bottom)].extent;
    return w >= kCentreMinWidth && h >= kCentreMinHeight;
}

std::vector<PanelArea> autoFoldPlan(const FitInput& in, const FoldState& s) {
    std::array<bool, 3> shown{};
    for (PanelArea a : kPanelAreas) shown[idx(a)] = in.areas[idx(a)].visible && !s.folded(a);
    auto width = [&] {
        int w = in.windowWidth;
        if (shown[idx(PanelArea::Left)]) w -= in.areas[idx(PanelArea::Left)].extent;
        if (shown[idx(PanelArea::Right)]) w -= in.areas[idx(PanelArea::Right)].extent;
        return w;
    };
    auto height = [&] {
        return in.windowHeight - in.chromeHeight - (shown[idx(PanelArea::Bottom)] ? in.areas[idx(PanelArea::Bottom)].extent : 0);
    };
    std::vector<PanelArea> plan;
    for (PanelArea a : kAutoOrder) {
        const bool helps = a == PanelArea::Bottom ? height() < kCentreMinHeight : width() < kCentreMinWidth;
        if (!helps || !shown[idx(a)] || in.areas[idx(a)].pinned) continue;
        shown[idx(a)] = false;
        plan.push_back(a);
    }
    return plan;
}

std::vector<PanelArea> autoUnfoldPlan(const FitInput& in, const FoldState& s) {
    std::array<bool, 3> shown{};
    for (PanelArea a : kPanelAreas) shown[idx(a)] = in.areas[idx(a)].visible && !s.folded(a);
    std::vector<PanelArea> plan;
    for (auto it = kAutoOrder.rbegin(); it != kAutoOrder.rend(); ++it) {
        const PanelArea a = *it;
        if (s.at(a).mode != FoldMode::Automatic) continue;
        auto trial = shown;
        trial[idx(a)] = true;
        if (!centreFits(in, trial)) continue;
        shown = trial;
        plan.push_back(a);
    }
    return plan;
}

const std::vector<FoldCommand>& foldCommands() {
    static const std::vector<FoldCommand> k{
        {"actionFoldLeft", "Fold left panels", "Ctrl+F7", PanelArea::Left},
        {"actionFoldRight", "Fold right panels", "Ctrl+F8", PanelArea::Right},
        {"actionFoldBottom", "Fold bottom panels", "Ctrl+F9", PanelArea::Bottom},
        {"actionFocusEditor", "Focus on editor", "Ctrl+F11", std::nullopt},
    };
    return k;
}

const std::vector<std::string_view>& headerCriticalControls() {
    static const std::vector<std::string_view> k{
        // MG-397 project header: song, revision and save state (what is safe is always visible).
        "headerSong", "headerRevision", "headerSaveState",
        // MG-393 / MG-395 / MG-396 header row.
        "studioPanelsTabs", "workspaceTabs", "levelToggle", "transportToStart",  // MG-597 top-level tabs
        "transportPlay", "transportStop", "transportLoop",
        "transportSeek", "transportPosition",
    };
    return k;
}

std::vector<std::string_view> criticalControls(Workspace w) {
    std::vector<std::string_view> out = headerCriticalControls();
    switch (w) {
        case Workspace::Compose: out.insert(out.end(), {"simplePrompt", "simpleCreate", "developImport", "developAccompany"}); break;
        case Workspace::Edit: out.insert(out.end(), {"editViews", "layeredPianoRoll"}); break;
        case Workspace::Arrange: out.insert(out.end(), {"arrangementTimelineView"}); break;
        case Workspace::Analyze: out.insert(out.end(), {"reviewScroll"}); break;  // MG-596 x MG-600: the Review hub (it scrolls)
        case Workspace::History: out.insert(out.end(), {"reviewScroll"}); break;  // the hub History section (its views scroll)
    }
    return out;
}

std::vector<StateCriticalControl> stateCriticalControls(Workspace w) {
    if (w != Workspace::Compose) return {};
    return {{"simpleExportMidi", "song_created"}, {"developLockHook", "idea_imported"}, {"developAccept", "proposal_pending"}};
}

}  // namespace mg::shell
