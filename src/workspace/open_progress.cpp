#include "midigenesis/workspace/open_progress.h"

// Open progress (MG-550). Contract: specs/550-mg-550-startup-resume-performance/contracts/open-progress.md.
namespace mg::ws {

static_assert(kOpenPhaseCount == static_cast<int>(OpenPhase::Done) + 1);

std::string_view openPhaseName(OpenPhase p) {
    switch (p) {
        case OpenPhase::Lock: return "lock";
        case OpenPhase::Database: return "database";
        case OpenPhase::Head: return "head";
        case OpenPhase::RecoveryScan: return "recovery_scan";
        case OpenPhase::Recovery: return "recovery";
        case OpenPhase::SessionStart: return "session_start";
        case OpenPhase::Services: return "services";
        case OpenPhase::Done: return "done";
    }
    return "done";
}

std::string openPhaseText(OpenPhase p) {
    switch (p) {
        case OpenPhase::Lock: return "Taking the project lock...";
        case OpenPhase::Database: return "Opening the song database...";
        case OpenPhase::Head: return "Reading the current version...";
        case OpenPhase::RecoveryScan: return "Checking the previous session...";
        case OpenPhase::Recovery: return "Recording the recovery of the previous session...";
        case OpenPhase::SessionStart: return "Starting the session...";
        case OpenPhase::Services: return "Starting background saving and backups...";
        case OpenPhase::Done: return "Song workspace opened.";
    }
    return {};
}

double openPhaseFraction(OpenPhase p) {
    switch (p) {
        case OpenPhase::Lock: return 0.0;
        case OpenPhase::Database: return 0.05;
        case OpenPhase::Head: return 0.15;
        case OpenPhase::RecoveryScan: return 0.6;
        case OpenPhase::Recovery: return 0.75;
        case OpenPhase::SessionStart: return 0.85;
        case OpenPhase::Services: return 0.95;
        case OpenPhase::Done: return 1.0;
    }
    return 1.0;
}

// The observer is asked when a phase starts; Recovery writes its marks only after that question, so it may still be
// cancelled there. From SessionStart on the open has written and completes.
bool openPhaseCancellable(OpenPhase p) { return static_cast<int>(p) < static_cast<int>(OpenPhase::SessionStart); }

}  // namespace mg::ws
