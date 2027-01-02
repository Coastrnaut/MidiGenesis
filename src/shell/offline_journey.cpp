// MG-2422: offline journey table and check (see include/midigenesis/shell/offline_journey.h).
#include "midigenesis/shell/offline_journey.h"

#include <cctype>

namespace mg::shell {
namespace {

std::string lower(std::string_view s) {
    std::string out(s);
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::vector<std::string> parts(std::string_view keys) {
    std::vector<std::string> out;
    std::size_t at = 0;
    while (at <= keys.size()) {
        const auto comma = keys.find(", ", at);
        const std::string_view p = keys.substr(at, comma == std::string_view::npos ? std::string_view::npos : comma - at);
        if (!p.empty()) out.emplace_back(p);
        if (comma == std::string_view::npos) break;
        at = comma + 2;
    }
    return out;
}

// A key sequence starts with a key; what follows may be typed ("Ctrl+K, Provider studio, Enter"). "Header connection status, then
// Provider studio" names a place in the window and no key, so it is no keyboard path (MG-2422, research R2).
bool startsWithKey(std::string_view keys) {
    const std::string k = lower(keys);
    const std::string first = k.substr(0, k.find_first_of(" ,"));
    if (first.size() == 1) return true;  // a character key
    for (const char* modifier : {"ctrl+", "alt+", "shift+"})
        if (first.rfind(modifier, 0) == 0) return true;
    for (const char* key : {"space", "enter", "esc", "escape", "tab", "delete"})
        if (first == key) return true;
    return first.size() >= 2 && first.size() <= 3 && first[0] == 'f' && first.find_first_not_of("0123456789", 1) == std::string::npos;  // F1 to F12
}

JourneyVerdict fail(std::string code, std::string step, int actions) {
    JourneyVerdict v;
    v.code = std::move(code);
    v.step = std::move(step);
    v.actions = actions;
    return v;
}

}  // namespace

const std::vector<JourneyStep>& offlineJourney() {
    static const std::vector<JourneyStep> steps = [] {
        // The announcements are the opening words of what the studio says itself (status bar, focused control, status lines);
        // tests/gui/test_offline_journey_window.cpp walks the real window and compares them.
        std::vector<JourneyStep> s;
        s.push_back({"start_compose_offline", "start_screen", "startComposeOffline", "start:compose_offline", {}, false, 0, "Compose offline",
                     "You chose to compose offline."});
        s.push_back({"open_provider_studio", "provider_studio", "providerStudio", "tab:dockProviders/providerStudio", {}, false, 0, "Provider studio",
                     "Provider studio"});
        s.push_back({"provider_offline_status", "provider_studio", "studioStatus", "tab:dockProviders/providerStudio", {}, true, 0,
                     "Provider status", "Offline - nothing is contacted."});
        // The offline song starts on the Create page (its first control is Compose with AI, the next one the description).
        // The New song wizard only writes a plan; it makes no song by itself.
        // Provider studio is a tab of the Settings window: Esc closes that window, and the description has the focus again.
        s.push_back({"new_song", "main_window", "simplePrompt", "", {"Esc"}, false, 0, "Describe your song", "The song is empty."});
        s.push_back({"generate_offline", "main_window", "simpleCreate", "", {"description", "Ctrl+Enter"}, false, 0, "Create song", "Song created."});
        // Space plays outside a text field; from the description the Transport menu does it.
        s.push_back({"play", "main_window", "actionPlay", "menu:Transport", {"P"}, false, 0, "Play/Pause", "Playing"});
        s.push_back({"save", "main_window", "actionSave", "action:actionSave", {"file name", "Enter"}, false, 0, "Save", "Saved"});
        s.push_back({"export_midi", "main_window", "simpleExportMidi", "", {"Alt+X", "folder", "Enter"}, false, 0, "Export MIDI", "Exported"});
        // The start item's own Alt access key comes from the start screen's table (Alt+O), not repeated here.
        for (const auto& item : startItems())
            if (item.id == "compose_offline") s[0].accessKey = item.mnemonic;
        return s;
    }();
    return steps;
}

std::vector<JourneyStep> offlineJourneyWithoutStartScreen() {
    std::vector<JourneyStep> s = offlineJourney();
    s.erase(s.begin());
    return s;
}

bool isKeyboardPath(std::string_view keys) {
    const std::string k = lower(keys);
    if (k.empty() || k.rfind("none", 0) == 0) return false;
    for (const auto& p : parts(k))
        for (const char* pointer : {"click", "drag", "hover", "mouse"})
            if (p.find(pointer) != std::string::npos) return false;
    return true;
}

JourneyVerdict checkJourney(const std::vector<JourneyStep>& steps, const IaCatalogue& catalogue, const std::vector<StartItem>& start,
                            int maxActions) {
    // Menu-bar access keys: menu items whose keys are a single Alt+<letter>.
    std::string menuKeys;
    for (const auto& it : catalogue.items)
        if (it.kind == "menu" && it.keys.size() == 5 && it.keys.rfind("Alt+", 0) == 0)
            menuKeys += static_cast<char>(std::toupper(static_cast<unsigned char>(it.keys[4])));
    int actions = 0;
    for (const auto& s : steps) {
        std::string keys;
        if (s.path.rfind("start:", 0) == 0) {
            const std::string id = s.path.substr(6);
            const StartItem* found = nullptr;
            for (const auto& item : start)
                if (item.id == id) found = &item;
            if (!found) return fail("journey.unknown_path", s.id, actions);
            keys = found->mnemonic ? std::string("Alt+") + found->mnemonic : std::string("none");
        } else if (!s.path.empty()) {
            const IaItem* item = catalogue.find(s.path);
            if (!item) return fail("journey.unknown_path", s.id, actions);
            keys = item->keys;
        } else if (s.extra.empty()) {
            return fail("journey.no_keyboard_path", s.id, actions);
        }
        if (!s.path.empty() && !(isKeyboardPath(keys) && startsWithKey(keys))) return fail("journey.no_keyboard_path", s.id, actions);
        for (const auto& e : s.extra)
            if (!isKeyboardPath(e)) return fail("journey.no_keyboard_path", s.id, actions);
        if (s.spokenName.empty()) return fail("journey.unnamed", s.id, actions);
        if (s.announcement.empty()) return fail("journey.silent", s.id, actions);
        const auto inMenuBar = [&](char key) { return menuKeys.find(static_cast<char>(std::toupper(static_cast<unsigned char>(key)))) != std::string::npos; };
        if (s.accessKey && inMenuBar(s.accessKey)) return fail("journey.key_clash", s.id, actions);
        for (const auto& e : s.extra)  // an access key among the further keys, such as Alt+X for Export MIDI
            if (e.size() == 5 && e.rfind("Alt+", 0) == 0 && inMenuBar(e[4])) return fail("journey.key_clash", s.id, actions);
        if (!s.focusOnly) actions += static_cast<int>((s.path.empty() ? 0 : parts(keys).size()) + s.extra.size());
        if (actions > maxActions) return fail("journey.too_long", s.id, actions);
    }
    JourneyVerdict v;
    v.ok = true;
    v.actions = actions;
    return v;
}

}  // namespace mg::shell
