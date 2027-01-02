// MG-2422 (extends MG-292): the offline journey by keyboard and screen reader. Case `journey` (backlog.r8_149.ac01):
// the shipped journey passes on the embedded catalogue with 8 steps and at most 16 key actions, its offline words carry
// no percentage, and no step uses an AI, provider or consent command; with the start screen switched off the 7 remaining
// steps pass. Case `planted <entry file>` (backlog.r8_149.ac01_planted): the MG-292-era catalogue entry and five broken
// journeys each fail with their own code at the named step. Qt-free; no network, no provider.
#include "mg_test_main.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/shell/offline_journey.h"

namespace {
using namespace mg;
using namespace mg::shell;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

std::string verdictText(const JourneyVerdict& v) { return v.ok ? "ok (" + std::to_string(v.actions) + " actions)" : v.code + " at " + v.step; }

int journey() {
    const auto& cat = embeddedIaCatalogue();
    check(cat.ok(), "embedded catalogue parses");
    if (!cat.ok()) return 1;
    const auto& steps = offlineJourney();
    check(steps.size() == 8, "8 steps");
    const std::vector<std::string> order = {"start_compose_offline", "open_provider_studio", "provider_offline_status", "new_song",
                                            "generate_offline", "play", "save", "export_midi"};
    for (std::size_t i = 0; i < steps.size() && i < order.size(); ++i) check(steps[i].id == order[i], "step " + std::to_string(i + 1) + " is " + order[i]);
    const auto v = checkJourney(steps, cat.value(), startItems());
    check(v.ok && v.actions <= 16, "the shipped journey passes: " + verdictText(v));
    std::printf("journey: %s\n", verdictText(v).c_str());
    for (const auto& s : steps) {
        check(s.announcement.find('%') == std::string::npos, s.id + ": announcement in words, no percentage");
        check(s.path != "start:compose_ai", s.id + ": not the AI start");
        for (const char* provider : {"studioCheck", "studioSwitchAccount", "studioLoadKeyFile", "consent"})
            check(s.path.find(provider) == std::string::npos && s.control.find(provider) == std::string::npos, s.id + ": no provider or consent command");
    }
    check(steps[0].accessKey == 'O', "Compose offline is Alt+O");
    for (const auto& item : startItems())
        if (item.id == "compose_offline") check(item.description.find("No AI provider is contacted") != std::string::npos, "its description says nothing is contacted");
    check(steps[2].announcement.find("nothing is contacted") != std::string::npos && steps[1].path == "tab:dockProviders/providerStudio",
          "the provider studio says in words that nothing is contacted");
    const IaItem* studio = cat.value().find("tab:dockProviders/providerStudio");
    check(studio && isKeyboardPath(studio->keys) && studio->keys.rfind("Ctrl+K", 0) == 0, "the provider studio's way in is the palette route");
    const auto without = offlineJourneyWithoutStartScreen();
    const auto w = checkJourney(without, cat.value(), startItems());
    check(without.size() == 7 && without.front().id == "open_provider_studio" && w.ok, "start screen switched off: 7 steps pass, " + verdictText(w));
    check(isKeyboardPath("Alt+F, W") && isKeyboardPath("Ctrl+K, Provider studio, Enter") && !isKeyboardPath("Click the header") &&
              !isKeyboardPath("none (retired)") && !isKeyboardPath("Hover the bar, then Enter") && !isKeyboardPath(""),
          "keyboard path rule");
    if (failures) return 1;
    std::printf("offline_journey_check: OK\n");
    return 0;
}

int planted(const std::string& entryFile) {
    const auto& cat = embeddedIaCatalogue();
    if (!cat.ok()) return 1;
    std::ifstream f(entryFile, std::ios::binary);
    std::ostringstream text;
    text << f.rdbuf();
    auto entry = Json::parse(text.str());
    check(entry.ok() && entry.value()["items"].isArray(), "planted entry file reads");
    if (!entry.ok()) return 1;
    auto expect = [](const JourneyVerdict& v, const std::string& code, const std::string& step, const std::string& label) {
        const bool caught = !v.ok && v.code == code && v.step == step;
        check(caught, label + ": expected " + code + " at " + step + ", got " + verdictText(v));
        std::printf("planted fault (%s): %s\n", label.c_str(), caught ? "caught" : "MISSED");
    };
    // 1. The MG-292-era catalogue (provider studio reached by clicking the header).
    IaCatalogue reverted = cat.value();
    for (const auto& e : entry.value()["items"].asArray())
        for (auto& it : reverted.items)
            if (it.id == e["id"].asString()) it.keys = e["keys"].asString();
    expect(checkJourney(offlineJourney(), reverted, startItems()), "journey.no_keyboard_path", "open_provider_studio", "MG-292 catalogue revert");
    // 2. A step whose path is a click.
    IaCatalogue click = cat.value();
    for (auto& it : click.items)
        if (it.id == "action:actionSave") it.keys = "Click the header";
    expect(checkJourney(offlineJourney(), click, startItems()), "journey.no_keyboard_path", "save", "a click path");
    // 3. An empty spoken name; 4. no announcement; 5. an access key equal to a menu-bar key; 6. too many actions;
    // 7. an unknown catalogue id.
    auto steps = offlineJourney();
    steps[5].spokenName.clear();
    expect(checkJourney(steps, cat.value(), startItems()), "journey.unnamed", "play", "an unnamed control");
    steps = offlineJourney();
    steps[6].announcement.clear();
    expect(checkJourney(steps, cat.value(), startItems()), "journey.silent", "save", "a silent step");
    steps = offlineJourney();
    steps[0].accessKey = 'F';
    expect(checkJourney(steps, cat.value(), startItems()), "journey.key_clash", "start_compose_offline", "an access key equal to Alt+F");
    steps = offlineJourney();
    steps[7].extra[0] = "Alt+F";
    expect(checkJourney(steps, cat.value(), startItems()), "journey.key_clash", "export_midi", "a further key equal to Alt+F");
    expect(checkJourney(offlineJourney(), cat.value(), startItems(), 10), "journey.too_long", "save", "a bound of 10 actions");
    steps = offlineJourney();
    steps[3].path = "action:actionNoSuchCommand";
    expect(checkJourney(steps, cat.value(), startItems()), "journey.unknown_path", "new_song", "an unknown catalogue id");
    if (failures) return 1;
    std::printf("offline_journey_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(offline_journey_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "journey") return journey();
    if (which == "planted" && argc > 2) return planted(argv[2]);
    std::printf("usage: offline_journey_check journey | planted <entry file>\n");
    return 2;
}
