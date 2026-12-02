// MG-586 start screen rules. See include/midigenesis/shell/start_screen.h.
#include "midigenesis/shell/start_screen.h"

#include <algorithm>

namespace mg::shell {

bool shouldShowStartScreen(const StartScreenContext& c) { return !c.songOpen && !c.dontShowAgain && !c.smoke; }
bool parseDontShow(std::string_view v) { return v == "true"; }
std::string_view dontShowText(bool v) { return v ? "true" : "false"; }

std::string recentName(std::string_view location) {
    while (!location.empty() && (location.back() == '\\' || location.back() == '/')) location.remove_suffix(1);
    const auto cut = location.find_last_of("\\/");
    return std::string(cut == std::string_view::npos ? location : location.substr(cut + 1));
}

namespace {
bool validLocation(std::string_view v) {
    if (v.empty() || v.size() > kMaxRecentLocationChars) return false;
    if (std::all_of(v.begin(), v.end(), [](char c) { return c == ' ' || c == '\t'; })) return false;
    return std::none_of(v.begin(), v.end(), [](char c) { return static_cast<unsigned char>(c) < 0x20 || c == 0x7f; });
}
// Windows paths: ASCII case-insensitive, '\\' and '/' equal, trailing separators ignored.
std::string key(std::string_view v) {
    while (!v.empty() && (v.back() == '\\' || v.back() == '/')) v.remove_suffix(1);
    std::string k(v);
    for (char& c : k) {
        if (c == '/') c = '\\';
        else if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return k;
}
}  // namespace

RecentSongs RecentSongs::decode(std::string_view text) {
    RecentSongs r;
    std::size_t pos = 0;
    while (pos <= text.size() && r.entries_.size() < kMaxRecentSongs) {
        const auto nl = text.find('\n', pos);
        std::string_view line = text.substr(pos, nl == std::string_view::npos ? std::string_view::npos : nl - pos);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (validLocation(line)) {
            const std::string k = key(line);
            const bool dup = std::any_of(r.entries_.begin(), r.entries_.end(), [&](const RecentSong& e) { return key(e.location) == k; });
            if (!dup) r.entries_.push_back({std::string(line), recentName(line)});
        }
        if (nl == std::string_view::npos) break;
        pos = nl + 1;
    }
    return r;
}

std::string RecentSongs::encode() const {
    std::string out;
    for (const auto& e : entries_) {
        if (!out.empty()) out += '\n';
        out += e.location;
    }
    return out;
}

bool RecentSongs::add(std::string_view location) {
    if (!validLocation(location)) return false;
    const std::string k = key(location);
    entries_.erase(std::remove_if(entries_.begin(), entries_.end(), [&](const RecentSong& e) { return key(e.location) == k; }), entries_.end());
    entries_.insert(entries_.begin(), RecentSong{std::string(location), recentName(location)});
    if (entries_.size() > kMaxRecentSongs) entries_.resize(kMaxRecentSongs);
    return true;
}

std::vector<StartItem> startItems() {
    return {
        {"compose_ai", "Compose with AI (recommended)",
         "Recommended. Starts the AI connection: nothing is contacted until you accept, and you can always compose offline instead.",
         'A', true},
        {"compose_offline", "Compose offline",
         "Composes with the studio's own algorithms on this computer. No AI provider is contacted.", 'O', false},
        {"open_recent", "Open recent", "Opens a song you worked on recently.", 'R', false},
    };
}

std::string connectionStateText(mg::ai::OfferMode mode, std::string_view provider, bool mock, std::string_view lastAnnouncement) {
    const std::string who = provider.empty() ? std::string("the AI provider") : std::string(provider);
    switch (mode) {
        case mg::ai::OfferMode::Offered: return "Not connected. Nothing is contacted until you choose Compose with AI.";
        case mg::ai::OfferMode::Accepted: return "Connecting to " + who + "...";
        case mg::ai::OfferMode::Connected: return "Connected to " + who + "." + (mock ? " (mock)" : "");
        case mg::ai::OfferMode::Offline: return "Composing offline. No AI provider is contacted.";
        case mg::ai::OfferMode::Fallback:
            return "Offline: " + (lastAnnouncement.empty() ? std::string("AI could not be used.") : std::string(lastAnnouncement));
    }
    return "Not connected.";
}

void ActionJourney::act(std::string label) { actions_.push_back(std::move(label)); }
void ActionJourney::reachedComposing() {
    if (composingAt_ < 0) composingAt_ = static_cast<int>(actions_.size());
}
std::string ActionJourney::summary() const {
    if (composingAt_ < 0) return std::to_string(actions_.size()) + " actions, composing not reached";
    std::string s = std::to_string(composingAt_) + (composingAt_ == 1 ? " action" : " actions");
    for (int i = 0; i < composingAt_; ++i) s += (i == 0 ? ": " : ", ") + actions_[static_cast<std::size_t>(i)];
    return s + " (composing reached)";
}

}  // namespace mg::shell
