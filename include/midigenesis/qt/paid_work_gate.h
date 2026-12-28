#pragma once
// MG-4707: the studio-wide answer to "may paid work start now". The window sets the check when a song is opened or
// attached (StudioDocument::paidWorkPause); the paid doors (verb transports, the AI connection, the Provider studio,
// the Claude Code route) ask it right before sending and refuse with persistence.paused. No check set = nothing
// attached = go on (paidWorkPause); a request that may cost money asks paidRequestPause, which also waits without a song
// folder (ruling 369). Nothing here sends, queues or retries anything (FR-007).
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

namespace mg::qt {

inline constexpr const char* kPersistencePausedCode = "persistence.paused";
// Owner wording (MG-4707 ruling 369, draft).
inline constexpr const char* kNoFolderPauseText =
    "Not sent: this song has no folder, so the answer could not be saved. Choose File > Save to keep the song in a project file, make a song folder "
    "with File > New song..., and open the project file there (File > Open...).";

// Returns the pause reason (owner wording, a whole sentence) while paid work must wait; nullopt when it may start.
using PaidWorkCheck = std::function<std::optional<std::string>()>;

namespace detail {
struct PaidWorkGate {
    std::mutex m;
    PaidWorkCheck check;
    PaidWorkCheck folderCheck;  // MG-4707 ruling 369: the open song has no folder
    std::function<bool()> readOnlyCheck;  // the open song is read-only here (MG-4650 ruling 483)
    const void* owner = nullptr;
};
inline PaidWorkGate& paidWorkGate() {
    static PaidWorkGate g;
    return g;
}
}  // namespace detail

// The newest window that opens a song sets the check; it clears it when it closes (only if it is still the owner).
inline void setPaidWorkCheck(PaidWorkCheck check, const void* owner = nullptr, PaidWorkCheck folderCheck = nullptr,
                             std::function<bool()> readOnlyCheck = nullptr) {
    auto& g = detail::paidWorkGate();
    std::lock_guard lock(g.m);
    g.check = std::move(check);
    g.folderCheck = std::move(folderCheck);
    g.readOnlyCheck = std::move(readOnlyCheck);
    g.owner = owner;
}
inline void clearPaidWorkCheck(const void* owner) {
    auto& g = detail::paidWorkGate();
    std::lock_guard lock(g.m);
    if (g.owner != owner) return;
    g.check = nullptr;
    g.folderCheck = nullptr;
    g.readOnlyCheck = nullptr;
    g.owner = nullptr;
}

// The reason paid work is paused now, or nullopt.
inline std::optional<std::string> paidWorkPause() {
    PaidWorkCheck check;
    {
        auto& g = detail::paidWorkGate();
        std::lock_guard lock(g.m);
        check = g.check;
    }
    return check ? check() : std::nullopt;
}

// MG-4707 ruling 369: a request that may cost money (the Claude API, Claude Code) also waits while the open song has no
// folder, because its answer has no stored place. Local and offline work only asks paidWorkPause().
inline std::optional<std::string> paidRequestPause() {
    if (auto paused = paidWorkPause()) return paused;
    PaidWorkCheck folder;
    {
        auto& g = detail::paidWorkGate();
        std::lock_guard lock(g.m);
        folder = g.folderCheck;
    }
    return folder ? folder() : std::nullopt;
}

// MG-4650 ruling 483: a read-only song holds back what is paid per request and would send the song. For a request that isn't one of
// those (Check status, the connection test, a model on this computer) and for a chain that has asked this itself: the same pause,
// except that a song that is only read-only doesn't hold it. A read-only song has a folder and no failing save.
inline std::optional<std::string> pauseUnlessReadOnly(bool mayCost) {
    std::function<bool()> readOnly;
    {
        auto& g = detail::paidWorkGate();
        std::lock_guard lock(g.m);
        readOnly = g.readOnlyCheck;
    }
    if (readOnly && readOnly()) return std::nullopt;
    return mayCost ? paidRequestPause() : paidWorkPause();
}

}  // namespace mg::qt
