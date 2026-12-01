#pragma once
// Open progress (MG-550). Contract: specs/550-mg-550-startup-resume-performance/contracts/open-progress.md. Opening a
// song workspace runs in named phases, in this order; each is reported to an optional observer before it starts with
// the fraction of the open done so far. The observer may ask to cancel; the request is honoured only while the phase is
// cancellable (every phase before SessionStart, Recovery included because the question comes before its marks are
// written: nothing has been written to the workspace yet - except that a brand-new workspace is created in the Database
// phase, so opening a folder without a workspace is cancellable only before it).
// Part of mg_core: no Qt, no network.
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

namespace mg::ws {

enum class OpenPhase : std::uint8_t { Lock, Database, Head, RecoveryScan, Recovery, SessionStart, Services, Done };
inline constexpr int kOpenPhaseCount = 8;

std::string_view openPhaseName(OpenPhase p);  // lock | database | head | recovery_scan | recovery | session_start | services | done
std::string openPhaseText(OpenPhase p);       // "Reading the current version..." etc. (person-facing)
double openPhaseFraction(OpenPhase p);        // 0 at Lock ... 1 at Done, non-decreasing
bool openPhaseCancellable(OpenPhase p);       // phases before SessionStart

// Called before each phase (and once with Done). Returning false asks to cancel; ignored for phases that cannot be
// cancelled.
using OpenObserver = std::function<bool(OpenPhase)>;

}  // namespace mg::ws
