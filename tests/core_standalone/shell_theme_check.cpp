// Qt-free theme choice check (MG-403): links only mg_core; runs in every preset.
// - resolution table: 4 choices x system dark x system high contrast (high contrast wins, then dark, else light;
//   explicit choices ignore the system);
// - ids and actions round trip; unknown or empty ids -> Follow system theme (the default).
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/shell/theme.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;

static_assert(kDefaultThemeChoice == ThemeChoice::System);
static_assert(kThemeChoices.size() == 4);

MG_TEST_MAIN(shell_theme_check) {
    int rows = 0;
    for (bool dark : {false, true})
        for (bool hc : {false, true}) {
            CHECK(resolveTheme(ThemeChoice::System, dark, hc) == (hc ? roll::Theme::HighContrast : dark ? roll::Theme::Dark : roll::Theme::Light));
            CHECK(resolveTheme(ThemeChoice::Light, dark, hc) == roll::Theme::Light);
            CHECK(resolveTheme(ThemeChoice::Dark, dark, hc) == roll::Theme::Dark);
            CHECK(resolveTheme(ThemeChoice::HighContrast, dark, hc) == roll::Theme::HighContrast);
            rows += 4;
        }
    std::set<std::string> ids, actions;
    for (ThemeChoice c : kThemeChoices) {
        CHECK(parseThemeChoice(themeChoiceId(c)) == c);
        CHECK(ids.insert(std::string(themeChoiceId(c))).second);
        CHECK(actions.insert(std::string(themeChoiceAction(c))).second);
        CHECK(themeChoiceAction(c).substr(0, 11) == "actionTheme");
    }
    CHECK(themeChoiceId(ThemeChoice::HighContrast) == "high-contrast");
    for (const char* bad : {"", "Light", "blue", "high contrast", "system "}) CHECK(parseThemeChoice(bad) == ThemeChoice::System);
    for (roll::Theme t : {roll::Theme::Light, roll::Theme::Dark, roll::Theme::HighContrast}) CHECK(themeId(t) == roll::themeName(t));
    std::printf("shell_theme_check: OK (%d resolution rows)\n", rows);
    return 0;
}
