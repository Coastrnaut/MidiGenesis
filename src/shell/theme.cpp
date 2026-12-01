#include "midigenesis/shell/theme.h"

namespace mg::shell {

std::string_view themeChoiceId(ThemeChoice c) {
    switch (c) {
        case ThemeChoice::System: return "system";
        case ThemeChoice::Light: return "light";
        case ThemeChoice::Dark: return "dark";
        case ThemeChoice::HighContrast: return "high-contrast";
    }
    return "system";
}

ThemeChoice parseThemeChoice(std::string_view id) {
    for (ThemeChoice c : kThemeChoices)
        if (themeChoiceId(c) == id) return c;
    return kDefaultThemeChoice;
}

std::string_view themeChoiceAction(ThemeChoice c) {
    switch (c) {
        case ThemeChoice::System: return "actionThemeSystem";
        case ThemeChoice::Light: return "actionThemeLight";
        case ThemeChoice::Dark: return "actionThemeDark";
        case ThemeChoice::HighContrast: return "actionThemeHighContrast";
    }
    return "actionThemeSystem";
}

roll::Theme resolveTheme(ThemeChoice c, bool systemDark, bool systemHighContrast) {
    switch (c) {
        case ThemeChoice::Light: return roll::Theme::Light;
        case ThemeChoice::Dark: return roll::Theme::Dark;
        case ThemeChoice::HighContrast: return roll::Theme::HighContrast;
        case ThemeChoice::System: break;
    }
    if (systemHighContrast) return roll::Theme::HighContrast;  // a contrast theme always wins (S343, S395)
    return systemDark ? roll::Theme::Dark : roll::Theme::Light;
}

std::string_view themeId(roll::Theme t) { return roll::themeName(t); }

}  // namespace mg::shell
