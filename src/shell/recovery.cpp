// MG-1077 recovery catalogue (see include/midigenesis/shell/recovery.h).
#include "midigenesis/shell/recovery.h"

#include <array>

namespace mg::shell {

namespace {
struct Entry {
    std::string_view code;
    RecoveryFocus focus;
};

constexpr std::array kEntries{
    // brief refusals (Compose page, shell.simple.*; check order empty, too long, style, tempo, length, key, plan)
    Entry{"shell.simple.empty_brief", RecoveryFocus::BriefField}, Entry{"shell.simple.prompt_too_long", RecoveryFocus::BriefField},
    Entry{"shell.simple.genre", RecoveryFocus::BriefField},       Entry{"shell.simple.tempo", RecoveryFocus::BriefField},
    Entry{"shell.simple.length", RecoveryFocus::BriefField},      Entry{"shell.simple.key", RecoveryFocus::BriefField},
    Entry{"shell.simple.plan", RecoveryFocus::BriefField},
    // export failures (production MIDI writer, also the export assistant's MIDI step)
    Entry{"production.no_parent", RecoveryFocus::Command}, Entry{"production.empty", RecoveryFocus::Command},
    Entry{"production.exists", RecoveryFocus::Command},    Entry{"production.io", RecoveryFocus::Command},
    Entry{"production.clip_range", RecoveryFocus::Command},
    // export failures (song bundle writer)
    Entry{"bundle.no_parent", RecoveryFocus::Command}, Entry{"bundle.unsafe_name", RecoveryFocus::Command},
    Entry{"bundle.exists", RecoveryFocus::Command},    Entry{"bundle.io", RecoveryFocus::Command},
    Entry{"bundle.swap", RecoveryFocus::Command},      Entry{"bundle.cancelled", RecoveryFocus::Command},
    Entry{"bundle.injected", RecoveryFocus::Command},  Entry{"bundle.interrupted", RecoveryFocus::Command},
    Entry{"bundle.busy", RecoveryFocus::Command},      Entry{"bundle.all_muted", RecoveryFocus::Command},
    Entry{"export.target_changed", RecoveryFocus::Command},
    // quick-start wizard refusals
    Entry{"composer.brief.empty", RecoveryFocus::BriefField}, Entry{"composer.brief.limit", RecoveryFocus::BriefField},
    Entry{"composer.brief.artist_reference", RecoveryFocus::BriefField}, Entry{"composer.quickstart.title", RecoveryFocus::BriefField},
    Entry{"composer.quickstart.limit", RecoveryFocus::BriefField},
};

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
bool exportCode(std::string_view code) { return startsWith(code, "production.") || startsWith(code, "bundle.") || startsWith(code, "export."); }

std::string named(const RecoveryFacts& f) { return f.name ? displayName(*f.name) : std::string(); }
}  // namespace

std::string displayName(std::string_view pathOrName) {
    while (!pathOrName.empty() && (pathOrName.back() == '/' || pathOrName.back() == '\\')) pathOrName.remove_suffix(1);
    const auto cut = pathOrName.find_last_of("/\\");
    return std::string(cut == std::string_view::npos ? pathOrName : pathOrName.substr(cut + 1));
}

const std::vector<std::string_view>& knownRecoveryCodes() {
    static const std::vector<std::string_view> codes = [] {
        std::vector<std::string_view> v;
        for (const auto& e : kEntries) v.push_back(e.code);
        return v;
    }();
    return codes;
}

RecoveryMessage recoveryMessage(std::string_view code, const RecoveryFacts& f) {
    RecoveryMessage m;
    m.code = std::string(code);
    const std::string name = named(f);
    const std::string io = "The export stopped while writing; nothing was left behind and the song is unchanged.";
    const std::string ioAction = "Check free space and permissions, then export again.";
    auto set = [&](std::string cause, std::string action) {
        m.cause = std::move(cause);
        m.action = std::move(action);
    };
    if (code == "shell.simple.empty_brief" || code == "composer.brief.empty")
        set("The brief is empty.", code == "composer.brief.empty" ? "Describe the song before you continue." : "Describe the song or choose at least one setting.");
    else if (code == "shell.simple.prompt_too_long")
        set("The description is longer than 4000 characters.", "Shorten the description and create again.");
    else if (code == "shell.simple.genre")
        set(name.empty() ? "The chosen style is not one the studio knows." : "The style " + name + " is not one the studio knows.", "Choose a style from the list.");
    else if (code == "shell.simple.tempo")
        set("The tempo " + (f.value ? *f.value + " " : std::string()) + "is outside the range " + f.range.value_or("40-200") + " beats per minute.",
            "Choose a tempo in that range.");
    else if (code == "shell.simple.length")
        set("The length " + (f.value ? *f.value + " " : std::string()) + "is outside the range " + f.range.value_or("60-1200") + " seconds.",
            "Choose a length in that range.");
    else if (code == "shell.simple.key")
        set("The chosen key is not one the studio knows.", "Choose a key from the list.");
    else if (code == "shell.simple.plan")
        set("The studio could not plan a song from this brief.", "Change the brief or a setting and create again.");
    else if (code == "composer.brief.limit" || code == "composer.quickstart.limit")
        set("A field is longer than its limit or is not valid text.", "Shorten that field and continue.");
    else if (code == "composer.brief.artist_reference")
        set("The brief asks to imitate an artist or a work, which the studio does not do.", "Describe the sound in your own words instead.");
    else if (code == "composer.quickstart.title")
        set("The title is longer than 128 characters or has control characters.", "Type a shorter plain title and continue.");
    else if (code == "production.no_parent" || code == "bundle.no_parent")
        set(name.empty() ? "The chosen folder does not exist." : "The folder " + name + " does not exist.", "Choose an existing folder.");
    else if (code == "production.empty")
        set("The song has no notes to export.", "Create a song or add notes, then export again.");
    else if (code == "production.exists")
        set(name.empty() ? "A folder with the song's name is already there, so nothing was replaced."
                         : "A folder named " + name + " is already there, so nothing was replaced.",
            "Choose another folder or name.");
    else if (code == "bundle.exists" && f.notABundle)
        set((name.empty() ? "A file or folder with the song's name" : "A file or folder named " + name) + " is already there and is not a song bundle, so it was not changed.",
            "Choose another folder, or change the song's title.");
    else if (code == "bundle.exists")
        set(name.empty() ? "A folder with the song's name is already there, so nothing was replaced."
                         : "A folder named " + name + " is already there, so nothing was replaced.",
            "Choose another folder, or export again and confirm replacing it.");
    // export.io: the export assistant (src/export/export_assistant.cpp) could not create its staging folder, for example
    // in a read-only folder on a POSIX host; it is the same write failure, so it shows the same io sentences.
    else if (code == "production.io" || code == "bundle.io" || code == "bundle.injected" || code == "export.io")
        set(io, ioAction);
    else if (code == "export.target_changed")
        set("The files in the chosen folder changed after they were listed, so nothing was written.", "Look at the new list, then export again.");
    else if (code == "bundle.all_muted")
        set("Every track with music is muted, so nothing would be left to export.", "Unmute a track, or export the muted tracks too.");
    else if (code == "production.clip_range")
        set("A clip of the song lies outside the song's bars.", "Fix that clip and export again.");
    else if (code == "bundle.unsafe_name")
        set("The song title does not give a safe folder name.", "Change the title and export again.");
    else if (code == "bundle.swap")
        set("The new export could not be moved into place; any previous export was kept.", "Close programs using that folder, then export again.");
    else if (code == "bundle.interrupted")
        set("An earlier export left " + (name.empty() ? "copies" : name) + " and only you can choose what to keep, so nothing was changed.",
            "In the chosen folder, rename the copy you want to keep to the song's name or move these folders away, then export again.");
    else if (code == "bundle.busy")
        set("Another export is still replacing a bundle in that folder, so this export wrote nothing.", "Wait for it to finish, then export again.");
    else if (code == "bundle.cancelled")
        set(f.putBack ? "The export was cancelled; the copy left by an earlier export was renamed back to " + (name.empty() ? "the song's name" : name) + "."
                      : std::string("The export was cancelled, so nothing was written and the existing folder was not changed."),
            "Choose another folder, or export again and confirm replacing it.");
    else {
        m.generic = true;
        if (exportCode(code)) set("The export did not finish.", "Nothing was changed. Try again, or choose another folder.");
        else set("The action did not finish.", "Nothing was changed. Check the brief and try again.");
    }
    m.focus = exportCode(code) ? RecoveryFocus::Command : RecoveryFocus::BriefField;
    for (const auto& e : kEntries)
        if (e.code == code) m.focus = e.focus;
    return m;
}

std::string recoveryText(const RecoveryMessage& m) { return m.cause + " " + m.action; }

}  // namespace mg::shell
