// MG-1077 recovery catalogue (see include/midigenesis/shell/recovery.h).
#include "midigenesis/shell/recovery.h"

#include <algorithm>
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
    Entry{"bundle.other_files", RecoveryFocus::Command},
    Entry{"export.target_changed", RecoveryFocus::Command},
    // quick-start wizard refusals
    Entry{"composer.brief.empty", RecoveryFocus::BriefField}, Entry{"composer.brief.limit", RecoveryFocus::BriefField},
    Entry{"composer.brief.artist_reference", RecoveryFocus::BriefField}, Entry{"composer.quickstart.title", RecoveryFocus::BriefField},
    Entry{"composer.quickstart.limit", RecoveryFocus::BriefField},
    // MG-3461: network refusals of the model connection (src/qt); fixed text, never a key, payload or address
    Entry{"net.redirect", RecoveryFocus::None},
    Entry{"net.bad_url", RecoveryFocus::None},
    Entry{"net.too_long", RecoveryFocus::None},
    Entry{"net.scheme", RecoveryFocus::None},
    Entry{"net.userinfo", RecoveryFocus::None},
    Entry{"net.noncanonical_address", RecoveryFocus::None},
    Entry{"net.mapped_address", RecoveryFocus::None},
    Entry{"net.port", RecoveryFocus::None},
    Entry{"net.not_allowlisted", RecoveryFocus::None},
    Entry{"net.private_address", RecoveryFocus::None},
    Entry{"net.local_only", RecoveryFocus::None},
    Entry{"net.unchecked_destination", RecoveryFocus::None},
    Entry{"net.offline", RecoveryFocus::None},
    Entry{"net.dns_failed", RecoveryFocus::None},
    Entry{"net.resolved_private", RecoveryFocus::None},
    Entry{"net.ui_thread", RecoveryFocus::None},
    Entry{"net.method", RecoveryFocus::None},
    Entry{"net.uncertain_delivery", RecoveryFocus::None},
    Entry{"net.unreachable", RecoveryFocus::None},
    Entry{"net.relay_endpoint", RecoveryFocus::None},
};

// MG-3461: the fixed sentences of the network refusals (cause, action); no fact is ever inserted.
struct NetText {
    std::string_view code, cause, action;
};
constexpr std::array kNetTexts{
    NetText{"net.redirect", "The model address tried to send the request to another address, and the request did not follow it.",
            "Check the endpoint address in the AI settings, then try again."},
    NetText{"net.bad_url", "The model address is not a valid web address.",
            "Correct the endpoint address in the AI settings."},
    NetText{"net.too_long", "The model address is longer than the studio accepts.",
            "Correct the endpoint address in the AI settings."},
    NetText{"net.scheme", "The model address uses a kind of connection the studio does not allow.",
            "Use an https address, or an http address only for a server on this computer."},
    NetText{"net.userinfo", "The model address holds a user name or password, which the studio does not send.",
            "Remove the user name and password from the endpoint address."},
    NetText{"net.noncanonical_address", "The model address is written in an unusual form that the studio does not accept.",
            "Write the address in its plain form, then try again."},
    NetText{"net.mapped_address", "The model address hides one kind of network address inside another, which the studio does not accept.",
            "Write the plain address of the server, then try again."},
    NetText{"net.port", "The model address uses a port the studio does not allow.",
            "Use the address and port of an approved endpoint."},
    NetText{"net.not_allowlisted", "The model address is not on the list of approved addresses, so nothing was sent.",
            "Choose an approved endpoint in the AI settings."},
    NetText{"net.private_address", "The model address points into a private network, which is allowed only for a server on this computer.",
            "Use a server on this computer or an approved public endpoint."},
    NetText{"net.local_only", "The studio is set to use only servers on this computer, and this address is elsewhere.",
            "Choose a server on this computer, or change the network setting."},
    NetText{"net.unchecked_destination", "The request would go to another address than the one you agreed to, so nothing was sent.",
            "Check the endpoint address in the AI settings, then give your consent for it again."},
    NetText{"net.offline", "Network use is turned off, so nothing was sent.",
            "Turn on the model connection in the AI settings if you want to send."},
    NetText{"net.dns_failed", "The name of the model server could not be found.",
            "Check the endpoint address and your network connection, then try again."},
    NetText{"net.resolved_private", "The name of the model server led to a private network address, so nothing was sent.",
            "Check the endpoint address in the AI settings."},
    NetText{"net.ui_thread", "The request was started from the wrong place in the studio and was stopped before sending.",
            "Try again, and report it as a fault if it happens again."},
    NetText{"net.method", "The request used a kind of web request the studio does not send, so nothing was sent.",
            "Try again, and report it as a fault if it happens again."},
    NetText{"net.uncertain_delivery", "The connection ended after the request was sent, so it may have reached the model.",
            "Check the provider's usage before you send again, because the studio does not resend it."},
    NetText{"net.unreachable", "The model server could not be reached.",
            "Check that the server is running and the address is right, then try again."},
    NetText{"net.relay_endpoint", "The model address belongs to a public relay that passes requests on to an unknown computer, so nothing was sent.",
            "Use the provider's own address, or a server on this computer."},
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
    else if (code == "bundle.other_files")
        set((name.empty() ? "The folder with the song's name" : "The folder " + name) + " also holds files that the export did not make" +
                (f.otherFiles.empty() ? "" : ": " + f.otherFiles) + "; nothing was changed.",
            "Move them out of that folder, or choose another folder.");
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
    else if (const auto t = std::find_if(kNetTexts.begin(), kNetTexts.end(), [&](const NetText& n) { return n.code == code; }); t != kNetTexts.end())
        set(std::string(t->cause), std::string(t->action));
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
