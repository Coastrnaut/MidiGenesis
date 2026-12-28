// Round 4 Settings window table (MG-601). See include/midigenesis/shell/settings_catalog.h.
#include "midigenesis/shell/settings_catalog.h"

#include <algorithm>
#include <cctype>
#include <set>

namespace mg::shell::settings {

namespace {
using K = EntryKind;

std::string lower(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return out;
}
}  // namespace

const std::vector<Section>& sections() {
    static const std::vector<Section> s = {
        {"ai", "AI", "Connection and key, local model, providers, parameters, consent, budgets and transcripts."},
        {"audio_midi", "Audio and MIDI", "MIDI devices, playing on an external device, SoundFont and FluidSynth."},
        {"appearance", "Appearance", "Theme, text size and reduced motion."},
        {"keyboard", "Keyboard", "Keyboard shortcuts of every command."},
        {"advanced", "Advanced", "Extensions, storage and clean-up."},
    };
    return s;
}

const std::vector<Entry>& entries() {
    static const std::vector<Entry> e = {
        // AI
        {"ai.connection", "ai", "AI connection and key",
         "Replace, test or remove the Claude key, set or detect the local model, and read what is sent and to whom.",
         "claude key api account local lm studio model detect privacy sent connection", K::Page, "aiSettings", {}},
        {"ai.parameters", "ai", "Provider parameters",
         "Context window, output maximum, time and token limits of the connected provider, with their source; override or reset.",
         "parameters context output tokens limit timeout effort caps cost", K::Page, "providerParameters", {}},
        {"ai.providers", "ai", "Providers and provider studio",
         "Model setup, the provider studio, the payload inspector and loading a key file.",
         "providers models setup provider studio payload inspector key file endpoint",
         K::Page, "providers",
         {"dock:dockProviders", "tab:dockProviders/setup", "tab:dockProviders/providerStudio", "dialog:PayloadInspectorDialog",
          "dialog:QFileDialog:Load key file"}},
        {"ai.roles", "ai", "Role settings: consent and budgets",
         "Which provider each AI role uses, its consent and its budget for the open song.",
         "roles role consent budget spend provider per role", K::Page, "roleSettings",
         {"tab:dockRoles/settings", "dialog:QMessageBox:Consent needed"}},
        {"ai.transcripts", "ai", "Transcripts",
         "Whether raw AI transcripts are kept (opt-in, encrypted) and deleting them; deleting never removes music.",
         "transcripts raw log keep delete privacy encrypted", K::Command, "actionTranscriptControls",
         {"action:actionTranscriptControls", "dialog:TranscriptControlsDialog", "dialog:QMessageBox:Delete transcripts"}},
        // Audio and MIDI
        {"audio.external", "audio_midi", "Play on an external MIDI device",
         "Send playback to the chosen external MIDI output instead of the built-in sound.", "external midi output play device synth",
         K::Toggle, "actionPlayExternal", {"action:actionPlayExternal"}},
        {"audio.devices", "audio_midi", "MIDI devices",
         "Choose MIDI input and output devices.", "midi devices input output keyboard controller port", K::Command, "actionMidiDevices",
         {"action:actionMidiDevices", "dialog:MidiDevicesDialog"}},
        {"audio.soundfont", "audio_midi", "SoundFont and FluidSynth",
         "The FluidSynth library and the approved SoundFont used by the instrument preview.",
         "soundfont fluidsynth library sound instrument preview sf2 license", K::Page, "soundSettings",
         {"dialog:QFileDialog:FluidSynth library", "dialog:QFileDialog:SoundFont"}},
        // Appearance
        {"appearance.theme", "appearance", "Theme",
         "Follow the system theme, or use the light, dark or high-contrast theme.", "theme dark light high contrast colours colors system",
         K::Choice, "actionThemeSystem,actionThemeLight,actionThemeDark,actionThemeHighContrast",
         {"action:actionThemeSystem", "action:actionThemeLight", "action:actionThemeDark", "action:actionThemeHighContrast"}},
        {"appearance.textSize", "appearance", "Text size",
         "Follow the Windows text size or choose 100, 125, 150 or 175 percent.", "text size font scale zoom larger percent",
         K::Choice, "actionTextSizeFollowSystem,actionTextSize100,actionTextSize125,actionTextSize150,actionTextSize175",
         {"menu:View/Text size"}},
        {"appearance.motion", "appearance", "Reduce motion",
         "Turn off animations and smooth scrolling.", "reduce motion animation animations scrolling accessibility",
         K::Toggle, "actionReducedMotion", {"action:actionReducedMotion"}},
        // Keyboard
        {"keyboard.shortcuts", "keyboard", "Keyboard shortcuts",
         "See and change the shortcut of every command.", "keyboard shortcuts keys bindings hotkeys", K::Command, "actionKeyboardShortcuts",
         {"action:actionKeyboardShortcuts", "dialog:KeyboardShortcutsDialog"}},
        // Advanced
        {"advanced.newSongs", "advanced", "Folder for new songs",
         "Where new songs are saved, by New song and by New song with AI. Songs made before stay where they are.",
         "folder new songs save location documents onedrive synced where path", K::Page, "newSongFolder", {}},
        {"advanced.extensions", "advanced", "Extensions",
         "Enable or disable generator extensions found in the extensions folder.", "extensions plugins generators enable disable",
         K::Command, "actionExtensions", {"action:actionExtensions", "dialog:ExtensionsDialog"}},
        {"advanced.storage", "advanced", "Storage and clean-up",
         "What the history stores, the storage budget and removing unwanted assistant candidates.",
         "storage disk space cleanup clean up candidates remove history budget", K::Command, "actionStorageCleanup",
         {"action:actionStorageCleanup", "dialog:StorageDialog", "dialog:QMessageBox:Remove candidates"}},
    };
    return e;
}

const Section* findSection(std::string_view id) {
    for (const auto& s : sections())
        if (s.id == id) return &s;
    return nullptr;
}
const Entry* findEntry(std::string_view id) {
    for (const auto& e : entries())
        if (e.id == id) return &e;
    return nullptr;
}
std::vector<const Entry*> entriesOf(std::string_view section) {
    std::vector<const Entry*> out;
    for (const auto& e : entries())
        if (e.section == section) out.push_back(&e);
    return out;
}
const Entry* entryForItem(std::string_view item) {
    for (const auto& e : entries())
        for (auto i : e.items)
            if (i == item) return &e;
    return nullptr;
}
std::vector<std::string_view> targetsOf(const Entry& e) {
    std::vector<std::string_view> out;
    std::string_view t = e.target;
    while (!t.empty()) {
        const auto comma = t.find(',');
        out.push_back(t.substr(0, comma));
        if (comma == std::string_view::npos) break;
        t.remove_prefix(comma + 1);
    }
    return out;
}

std::vector<const Entry*> search(std::string_view query) {
    std::vector<std::string> words;
    std::string cur;
    for (char c : lower(query)) {
        if (std::isspace(static_cast<unsigned char>(c))) {
            if (!cur.empty()) words.push_back(cur), cur.clear();
        } else
            cur += c;
    }
    if (!cur.empty()) words.push_back(cur);
    std::vector<const Entry*> out;
    if (words.empty()) return out;
    for (const auto& e : entries()) {
        const auto* s = findSection(e.section);
        const std::string hay = lower(std::string(e.label) + " " + std::string(e.description) + " " + std::string(e.keywords) + " " +
                                      std::string(s ? s->label : std::string_view{}));
        bool all = true;
        for (const auto& w : words) all = all && hay.find(w) != std::string::npos;
        if (all) out.push_back(&e);
    }
    return out;
}

std::vector<std::string> validate() {
    std::vector<std::string> err;
    std::set<std::string_view> ids, items;
    for (const auto& e : entries()) {
        if (!ids.insert(e.id).second) err.push_back("duplicate entry " + std::string(e.id));
        if (!findSection(e.section)) err.push_back("entry without section " + std::string(e.id));
        if (e.label.empty() || e.description.empty() || e.keywords.empty() || e.target.empty())
            err.push_back("entry text missing " + std::string(e.id));
        if (e.description.size() > 200) err.push_back("entry description too long " + std::string(e.id));
        if ((e.kind == K::Toggle || e.kind == K::Command) && targetsOf(e).size() != 1) err.push_back("entry target " + std::string(e.id));
        if (e.kind == K::Choice && targetsOf(e).size() < 2) err.push_back("choice needs two commands " + std::string(e.id));
        for (auto i : e.items)
            if (!items.insert(i).second) err.push_back("item served twice " + std::string(i));
    }
    for (const auto& s : sections())
        if (entriesOf(s.id).empty()) err.push_back("empty section " + std::string(s.id));
    return err;
}

}  // namespace mg::shell::settings
