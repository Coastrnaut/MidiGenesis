#pragma once
// Where the studio looks for LM Studio's server settings file, and the local server prompt log notice as shown in the
// consent, detection and provider texts (core logic in midigenesis/ai/local_server_log.h; read-only, never writes).
#include <QString>
#include <filesystem>
#include <vector>

#include "midigenesis/ai/local_server_log.h"

namespace mg::qt {

// Environment override for the server settings file: set to a path to probe that file only, set empty to probe nothing.
inline constexpr char kLmStudioServerConfigEnv[] = "MIDIGENESIS_LMSTUDIO_SERVER_CONFIG";

// Files to probe: the override when set; nothing while the test suite runs (MIDIGENESIS_TEST_SYSTEM_PREFS is set by
// CTest), so tests never read the person's real LM Studio files; otherwise the documented locations below %USERPROFILE%.
std::vector<std::filesystem::path> lmStudioServerConfigPaths();
// Probes those files (read-only); Unknown when none can be read.
mg::ai::PromptLogProbe probeLmStudioPromptLogSetting();
// The notice plus the probed status sentence.
QString localServerLogNoticeText();
// MG-2334: the note for a server on another computer; its settings cannot be read from here, so nothing is probed.
QString lanServerLogNoteText();

}  // namespace mg::qt
