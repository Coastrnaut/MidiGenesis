#pragma once
// Host-independent tests for the Windows display preferences the studio follows (MG-535 text size, MG-536 "Show
// animations in Windows"). Without a stored choice the studio follows the host; the automated test suite must not
// depend on how the machine that runs it is set up (CI and developer machines differ). Mode "neutral" pins the system
// readings to Windows defaults (text size 100 %, animations on); "follow" reads the host. The mode comes from a test
// override, else from the environment variable MIDIGENESIS_TEST_SYSTEM_PREFS ("neutral" or "follow"; CTest sets
// "neutral" for every studio test), else "follow" (the application). Explicit test injections
// (TextScaleController::setSystemPercentForTest, setSystemAnimationsForTest) always win over the mode. GUI layer only.
#include <optional>

namespace mg::gui {

enum class SystemPrefsMode { Follow, Neutral };

inline constexpr char kSystemPrefsEnv[] = "MIDIGENESIS_TEST_SYSTEM_PREFS";
inline constexpr int kNeutralTextScale = 100;          // Windows default text size
inline constexpr bool kNeutralAnimations = true;       // Windows default "Show animations in Windows"

SystemPrefsMode systemPrefsMode();
void setSystemPrefsModeForTest(std::optional<SystemPrefsMode> mode);  // nullopt = environment again

// Pure resolution of a host reading under a mode (used by the readings below; tests inject values).
int resolveTextScale(SystemPrefsMode mode, int hostPercent);
bool resolveAnimations(SystemPrefsMode mode, bool hostAnimations);

// Raw host readings, never pinned (Windows registry / SystemParametersInfo; 100 and true elsewhere).
int hostTextScalePercent();
bool hostAnimationsEnabled();

}  // namespace mg::gui
