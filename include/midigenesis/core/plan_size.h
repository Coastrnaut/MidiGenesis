#pragma once
// MG-1709: the one plan size limit of `midigenesis mgl validate|format` and the MCP tools `mgl.validate|mgl.format`.
// Both paths read the limit and the refusal text from here, so a plan is accepted or refused the same way, with the
// same message. Size is counted in bytes of the UTF-8 plan text. Header-only and Qt-free.
#include <cstdint>
#include <optional>
#include <string>

namespace mg::core {

inline constexpr std::uintmax_t kMaxPlanBytes = 262144;  // 256 KiB
inline constexpr const char* kPlanTooLargeCode = "mgl.plan_too_large";

inline std::string planTooLargeMessage(std::uintmax_t bytes) {
    return "the MGL plan is " + std::to_string(bytes) + " bytes; the limit is " + std::to_string(kMaxPlanBytes) +
           " bytes (256 KiB); shorten the plan or split it into sections";
}

// The refusal message when a plan of `bytes` bytes is over the limit; nullopt at or under it.
inline std::optional<std::string> planSizeRefusal(std::uintmax_t bytes) {
    if (bytes <= kMaxPlanBytes) return std::nullopt;
    return planTooLargeMessage(bytes);
}

}  // namespace mg::core
