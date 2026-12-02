#pragma once
// Studio 2.0 start screen rules (MG-586). Qt-free, network-free, part of mg_core.
// The start screen offers Compose with AI (recommended), Compose offline and Open recent, with the connection state in
// words. This header holds the rules the dialog and its tests share: when the screen is shown on launch, the per-user
// preference texts, the recent song list (codec, order, cap), the three choices, the connection state words and the
// action journey that measures the "composing state in at most 3 actions" acceptance.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/online_offer.h"

namespace mg::shell {

inline constexpr std::string_view kStartDontShowKey = "ui/startScreen/dontShowAgain";
inline constexpr std::string_view kStartRecentKey = "ui/startScreen/recent";
inline constexpr std::size_t kMaxRecentSongs = 8;
inline constexpr std::size_t kMaxRecentLocationChars = 1024;
inline constexpr int kMaxActionsToCompose = 3;

struct StartScreenContext {
    bool songOpen = false;       // a song workspace is attached or a project file is open
    bool dontShowAgain = false;  // per-user preference
    bool smoke = false;          // --smoke-test style runs never show it on their own
};
bool shouldShowStartScreen(const StartScreenContext& c);  // !songOpen && !dontShowAgain && !smoke
bool parseDontShow(std::string_view v);                   // exact "true" only; anything else false
std::string_view dontShowText(bool v);                    // "true" | "false"

struct RecentSong {
    std::string location;  // folder (song workspace) or project file path, as opened
    std::string name;      // last path component
};
std::string recentName(std::string_view location);  // last component for '\\' and '/' separators (trailing ones ignored)

class RecentSongs {
public:
    // One location per line, newest first. Blank lines, lines longer than kMaxRecentLocationChars and lines with
    // control characters are dropped; duplicates (ASCII case-insensitive, separators '\\' and '/' equal) keep the first;
    // the list is capped at kMaxRecentSongs.
    static RecentSongs decode(std::string_view text);
    std::string encode() const;
    // Moves (or inserts) the location to the front; invalid locations are ignored. Returns true when stored.
    bool add(std::string_view location);
    const std::vector<RecentSong>& entries() const { return entries_; }

private:
    std::vector<RecentSong> entries_;
};

struct StartItem {
    std::string id;           // compose_ai | compose_offline | open_recent
    std::string label;        // button text without the mnemonic marker
    std::string description;  // accessible description
    char mnemonic = 0;        // Alt+<mnemonic>
    bool recommended = false;
};
std::vector<StartItem> startItems();  // in screen order; the first is recommended

// The connection state in words (never a percentage). provider: display name; mock: the provider is a mock (said in
// words); lastAnnouncement: the latest MG-585 fallback message (used in Fallback).
std::string connectionStateText(mg::ai::OfferMode mode, std::string_view provider, bool mock, std::string_view lastAnnouncement);

// Counts the person's actions (key presses, clicks, confirms) until the composing state is reached.
class ActionJourney {
public:
    void act(std::string label);
    void reachedComposing();  // first call wins
    int actionsToComposing() const { return composingAt_; }  // -1 until reached
    const std::vector<std::string>& actions() const { return actions_; }
    std::string summary() const;  // "3 actions: Tab, Enter, confirm (composing reached)"

private:
    std::vector<std::string> actions_;
    int composingAt_ = -1;
};

}  // namespace mg::shell
