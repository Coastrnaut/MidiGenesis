#pragma once
// Local server prompt log notice and read-only probe (research finding, arXiv 2609.18526 Tables 10-11: an LM Studio
// default configuration had `logSensitiveData` enabled in its http-server-config.json, so prompts stayed recoverable
// from LM Studio's own plaintext log). MidiGenesis's privacy controls (redacted audit, opt-in encrypted transcripts,
// deletion) cover only its own records; this header gives the fixed notice the consent and provider texts show for the
// local server, and a probe that reads LM Studio's server settings file to report the setting.
// Part of mg_core: no Qt, no network. The probe only opens the file for shared reading; it never writes, creates,
// renames or locks it, and any problem (missing, unreadable, too large, not JSON, no such field) yields Unknown.
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace mg::ai {

enum class PromptLogSetting { Unknown, On, Off };

struct PromptLogProbe {
    PromptLogSetting setting = PromptLogSetting::Unknown;
    // Why: "read" (setting found), "no_path", "missing", "not_a_file", "unreadable", "too_large", "unparsable",
    // "no_field". Never an error to the caller; never contains file content.
    std::string reason = "no_path";
};

// "on", "off", "unknown".
const char* promptLogSettingName(PromptLogSetting s);

// The fixed notice shown whenever the local server (LM Studio) is selected or detected.
std::string localServerLogNotice();
// One sentence about the probed setting.
std::string localServerLogStatus(PromptLogSetting s);
// Notice plus status sentence.
std::string localServerLogNoticeWith(PromptLogSetting s);

// Parses the text of an http-server-config.json. `logSensitiveData` is looked up at the top level first, then in
// nested objects (depth-first, sorted keys); the first boolean found decides. Not JSON or no boolean field: Unknown.
PromptLogProbe parseLmStudioServerConfig(std::string_view text);
// Reads one file read-only (at most 1 MiB) and parses it.
PromptLogProbe probeLmStudioPromptLog(const std::filesystem::path& serverConfig);
// Probes the first candidate that exists; none exists (or the list is empty): Unknown ("missing" / "no_path").
PromptLogProbe probeLmStudioPromptLog(const std::vector<std::filesystem::path>& candidates);

// Where LM Studio keeps its server settings below the user's profile folder (%USERPROFILE% on Windows): the current
// `.lmstudio\.internal\http-server-config.json` first, then the older `.cache\lm-studio\.internal\...` location.
// Empty profile: empty list.
std::vector<std::filesystem::path> lmStudioServerConfigCandidates(const std::filesystem::path& userProfile);

}  // namespace mg::ai
