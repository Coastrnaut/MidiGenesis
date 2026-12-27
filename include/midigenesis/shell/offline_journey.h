#pragma once
// MG-2422 (extends MG-292): the whole offline journey by keyboard and screen reader, as a Qt-free table and its check.
// Eight steps in order: compose offline on the start screen, open the provider studio, read its offline status, new
// song, generate offline, play, save, export MIDI. Each step names its surface, its control (objectName, for the GUI
// window walk), its keyboard path as a catalogue id (the IA catalogue, resources/ux/ia-catalogue.json, is the single
// source of key text) or a start item id, further key parts typed in the surface the previous step opened, the spoken
// name and the opening words of what the studio says when it finishes. No step contacts a provider or asks for consent.
// Qt-free, no I/O. tests/gui/test_offline_journey_window.cpp walks the table in the real window.
// Contract: specs/2422-mg-2422-extends-mg-292-provider-studio-ux/contracts/offline-journey.md.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/shell/ia_catalogue.h"
#include "midigenesis/shell/start_screen.h"

namespace mg::shell {

struct JourneyStep {
    std::string id;       // start_compose_offline | open_provider_studio | provider_offline_status | new_song |
                          // generate_offline | play | save | export_midi
    std::string surface;  // start_screen | provider_studio | main_window
    std::string control;  // objectName of the control the step lands on
    std::string path;     // catalogue id ("action:actionSave"), "start:<start item id>", or "" (keys typed in the
                          // surface the previous step opened, given in `extra`)
    std::vector<std::string> extra;  // key parts after the path, e.g. {"Enter"} or {"file name", "Enter"}
    bool focusOnly = false;  // read where the previous step left focus: its path is checked but counts no action
    char accessKey = 0;      // the step's own Alt access key (start items), 0 when none
    std::string spokenName;    // accessible name
    std::string announcement;  // opening words announced when the step finishes (no song content, paths or provider text)
};

struct JourneyVerdict {
    bool ok = false;
    std::string code;  // journey.unknown_path | journey.no_keyboard_path | journey.unnamed | journey.silent |
                       // journey.key_clash | journey.too_long; empty when ok
    std::string step;  // the failing step id (the last step for journey.too_long); empty when ok
    int actions = 0;   // counted key actions (research R5)
};

// The shipped journey (8 steps).
const std::vector<JourneyStep>& offlineJourney();
// The journey when the start screen is switched off ("don't show again"): step 1 dropped, Offline already the mode.
std::vector<JourneyStep> offlineJourneyWithoutStartScreen();

// A keys text is a keyboard path when it is not empty, does not start with "none" and no part (split on ", ") contains
// click, drag, hover or mouse (ASCII case-insensitive).
bool isKeyboardPath(std::string_view keys);

// The first failure in step order, else ok with the action count. Each key, chord or typed field counts one action;
// a focus-only step counts none.
JourneyVerdict checkJourney(const std::vector<JourneyStep>& steps, const IaCatalogue& catalogue, const std::vector<StartItem>& start,
                            int maxActions = 16);

}  // namespace mg::shell
