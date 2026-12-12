// Local server prompt log notice and read-only probe of LM Studio's server settings file. Core module: no Qt, no
// network; the only I/O is one shared, read-only open of the file the caller names.
#include "midigenesis/ai/local_server_log.h"

#include <cstdint>
#include <fstream>
#include <ios>
#include <system_error>

#include "midigenesis/core/json.h"

namespace mg::ai {

namespace {
constexpr std::uintmax_t kMaxConfigBytes = 1024u * 1024u;
constexpr int kMaxSearchDepth = 8;

PromptLogProbe probe(PromptLogSetting s, const char* reason) {
    PromptLogProbe p;
    p.setting = s;
    p.reason = reason;
    return p;
}

// First boolean `logSensitiveData`, top level before nested objects.
const Json* findFlag(const Json& v, int depth) {
    if (!v.isObject() || depth > kMaxSearchDepth) return nullptr;
    const auto& obj = v.asObject();
    if (auto it = obj.find("logSensitiveData"); it != obj.end() && it->second.isBool()) return &it->second;
    for (const auto& [key, child] : obj) {
        (void)key;
        if (const Json* f = findFlag(child, depth + 1)) return f;
    }
    return nullptr;
}
}  // namespace

const char* promptLogSettingName(PromptLogSetting s) {
    switch (s) {
        case PromptLogSetting::On: return "on";
        case PromptLogSetting::Off: return "off";
        default: return "unknown";
    }
}

std::string localServerLogNotice() {
    return "LM Studio may keep its own log of your prompts and replies (its server setting logSensitiveData); "
           "MidiGenesis's transcript, redaction and deletion settings do not cover that log. Check or clear it in LM Studio.";
}

std::string localServerLogStatus(PromptLogSetting s) {
    switch (s) {
        case PromptLogSetting::On: return "LM Studio's server settings file has logSensitiveData on: prompt text is written to its log.";
        case PromptLogSetting::Off: return "LM Studio's server settings file has logSensitiveData off.";
        default: return "Whether LM Studio logs prompt text is unknown (its server settings file was not read).";
    }
}

std::string localServerLogNoticeWith(PromptLogSetting s) { return localServerLogNotice() + " " + localServerLogStatus(s); }

PromptLogProbe parseLmStudioServerConfig(std::string_view text) {
    Json::Limits limits;
    limits.maxBytes = kMaxConfigBytes;
    limits.maxDepth = 32;
    limits.maxElements = 100000;
    // A UTF-8 byte order mark is not JSON; skip it.
    if (text.size() >= 3 && text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);
    const auto parsed = Json::parse(text, limits);
    if (!parsed.ok()) return probe(PromptLogSetting::Unknown, "unparsable");
    const Json* flag = findFlag(parsed.value(), 0);
    if (!flag) return probe(PromptLogSetting::Unknown, "no_field");
    return probe(flag->asBool() ? PromptLogSetting::On : PromptLogSetting::Off, "read");
}

PromptLogProbe probeLmStudioPromptLog(const std::filesystem::path& serverConfig) {
    if (serverConfig.empty()) return probe(PromptLogSetting::Unknown, "no_path");
    std::error_code ec;
    const auto st = std::filesystem::status(serverConfig, ec);
    if (ec || !std::filesystem::exists(st)) return probe(PromptLogSetting::Unknown, ec && ec != std::errc::no_such_file_or_directory ? "unreadable" : "missing");
    if (!std::filesystem::is_regular_file(st)) return probe(PromptLogSetting::Unknown, "not_a_file");
    const auto size = std::filesystem::file_size(serverConfig, ec);
    if (ec) return probe(PromptLogSetting::Unknown, "unreadable");
    if (size > kMaxConfigBytes) return probe(PromptLogSetting::Unknown, "too_large");
    // Input only: std::ifstream opens for shared reading (no write access, no exclusive lock) and creates nothing.
    std::ifstream in(serverConfig, std::ios::in | std::ios::binary);
    if (!in) return probe(PromptLogSetting::Unknown, "unreadable");
    std::string text(static_cast<std::size_t>(size), '\0');
    in.read(text.data(), static_cast<std::streamsize>(text.size()));
    if (in.bad()) return probe(PromptLogSetting::Unknown, "unreadable");
    text.resize(static_cast<std::size_t>(in.gcount()));
    return parseLmStudioServerConfig(text);
}

PromptLogProbe probeLmStudioPromptLog(const std::vector<std::filesystem::path>& candidates) {
    if (candidates.empty()) return probe(PromptLogSetting::Unknown, "no_path");
    for (const auto& c : candidates) {
        std::error_code ec;
        if (!c.empty() && std::filesystem::exists(c, ec) && !ec) return probeLmStudioPromptLog(c);
    }
    return probe(PromptLogSetting::Unknown, "missing");
}

std::vector<std::filesystem::path> lmStudioServerConfigCandidates(const std::filesystem::path& userProfile) {
    if (userProfile.empty()) return {};
    return {userProfile / ".lmstudio" / ".internal" / "http-server-config.json",
            userProfile / ".cache" / "lm-studio" / ".internal" / "http-server-config.json"};
}

}  // namespace mg::ai
