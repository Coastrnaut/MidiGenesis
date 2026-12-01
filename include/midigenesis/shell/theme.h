#pragma once
// Studio theme choice (MG-403). Qt-free, part of mg_core.
// The musician chooses Follow system theme (default), Light, Dark or High contrast; "system" resolves to High contrast
// when Windows high contrast is on, else Dark when the system colour scheme is dark, else Light. The resolved theme
// selects the MG-312 token colours (MG-533 palettes, MG-410 track palette). Per-user view preference only.
#include <array>
#include <cstdint>
#include <string_view>

#include "midigenesis/pianoroll/palette.h"

namespace mg::shell {

enum class ThemeChoice : std::uint8_t { System, Light, Dark, HighContrast };
inline constexpr std::array<ThemeChoice, 4> kThemeChoices{ThemeChoice::System, ThemeChoice::Light, ThemeChoice::Dark,
                                                          ThemeChoice::HighContrast};
inline constexpr ThemeChoice kDefaultThemeChoice = ThemeChoice::System;

std::string_view themeChoiceId(ThemeChoice c);  // "system", "light", "dark", "high-contrast" (setting ui/theme)
ThemeChoice parseThemeChoice(std::string_view id);  // unknown or empty -> kDefaultThemeChoice
std::string_view themeChoiceAction(ThemeChoice c);  // actionThemeSystem / actionThemeLight / actionThemeDark / actionThemeHighContrast
roll::Theme resolveTheme(ThemeChoice c, bool systemDark, bool systemHighContrast);
std::string_view themeId(roll::Theme t);  // "light", "dark", "high-contrast" (as roll::themeName)

}  // namespace mg::shell
