#include "midigenesis/shell/aux_windows.h"

#include <algorithm>

namespace mg::shell {

namespace {
std::size_t ix(AuxKind k) { return static_cast<std::size_t>(k); }
long long overlap(const AuxRect& a, const AuxRect& b) {
    const long long w = std::max(0, std::min(a.x + a.w, b.x + b.w) - std::max(a.x, b.x));
    const long long h = std::max(0, std::min(a.y + a.h, b.y + b.h) - std::max(a.y, b.y));
    return w * h;
}
}  // namespace

std::string_view auxKindId(AuxKind k) { return k == AuxKind::Editor ? "editor" : "analysis"; }
std::string_view auxKindLabel(AuxKind k) { return k == AuxKind::Editor ? "Editor" : "Analysis"; }
std::string_view auxActionId(AuxKind k) { return k == AuxKind::Editor ? "actionOpenEditorWindow" : "actionOpenAnalysisWindow"; }
std::string auxGeometryKey(AuxKind k, int slot) { return "shell/aux/" + std::string(auxKindId(k)) + "/" + std::to_string(slot); }

std::optional<AuxRect> placeOnScreens(const AuxRect& saved, const std::vector<AuxRect>& screens, int minW, int minH) {
    if (screens.empty()) return std::nullopt;
    const AuxRect title{saved.x, saved.y, saved.w, std::min(saved.h, 32)};
    for (const auto& s : screens) {
        const long long w = std::max(0, std::min(title.x + title.w, s.x + s.w) - std::max(title.x, s.x));
        const long long h = std::max(0, std::min(title.y + title.h, s.y + s.h) - std::max(title.y, s.y));
        if (w >= 64 && h >= std::min(32, title.h) && saved.w >= minW && saved.h >= minH) return saved;
    }
    std::size_t best = 0;
    long long bestArea = -1;
    for (std::size_t i = 0; i < screens.size(); ++i) {
        const long long a = overlap(saved, screens[i]);
        if (a > bestArea) {
            bestArea = a;
            best = i;
        }
    }
    if (bestArea <= 0) best = 0;  // the primary monitor
    const AuxRect& s = screens[best];
    AuxRect r;
    r.w = std::clamp(saved.w, std::min(minW, s.w), s.w);
    r.h = std::clamp(saved.h, std::min(minH, s.h), s.h);
    r.x = std::clamp(saved.x, s.x, s.x + s.w - r.w);
    r.y = std::clamp(saved.y, s.y, s.y + s.h - r.h);
    return r;
}

Result<int> AuxRegistry::open(AuxKind k) {
    auto& slots = open_[ix(k)];
    for (int i = 0; i < kMaxAuxPerKind; ++i)
        if (!slots[static_cast<std::size_t>(i)]) {
            slots[static_cast<std::size_t>(i)] = true;
            return i;
        }
    return Error{"shell.aux.limit", "at most " + std::to_string(kMaxAuxPerKind) + " " + std::string(auxKindId(k)) + " windows are open at once"};
}

Status AuxRegistry::close(AuxKind k, int slot) {
    if (slot < 0 || slot >= kMaxAuxPerKind || !open_[ix(k)][static_cast<std::size_t>(slot)])
        return Status::fail("shell.aux.unknown", "no such auxiliary window");
    open_[ix(k)][static_cast<std::size_t>(slot)] = false;
    return okStatus();
}

int AuxRegistry::count(AuxKind k) const {
    return static_cast<int>(std::count(open_[ix(k)].begin(), open_[ix(k)].end(), true));
}

int AuxRegistry::total() const { return count(AuxKind::Editor) + count(AuxKind::Analysis); }

std::vector<int> AuxRegistry::openSlots(AuxKind k) const {
    std::vector<int> out;
    for (int i = 0; i < kMaxAuxPerKind; ++i)
        if (open_[ix(k)][static_cast<std::size_t>(i)]) out.push_back(i);
    return out;
}

}  // namespace mg::shell
