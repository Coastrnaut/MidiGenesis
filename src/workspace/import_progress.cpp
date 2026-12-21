#include "midigenesis/workspace/import_progress.h"

#include <algorithm>

// Archive import progress (MG-3814). Contract: specs/3814-mg-3814-archive-import-progress-cancel/contracts/import-progress.md.
namespace mg::ws {

namespace {
struct StepInfo {
    const char* name;
    const char* text;
    double from;  // share of the whole import done when the step starts (estimates; only the order is promised)
};
constexpr StepInfo kSteps[kImportStepCount] = {
    {"check", "Checking the archive", 0.0},
    {"unpack", "Unpacking", 0.02},
    {"verify", "Checking the copy", 0.30},
    {"read_versions", "Reading every version", 0.50},
    {"create", "Creating the song folder", 0.85},
    {"finish", "Finishing", 0.95},
    {"done", "Done", 1.0},
};
}  // namespace

std::string_view importStepName(ImportStep s) { return kSteps[static_cast<int>(s)].name; }
std::string importStepText(ImportStep s) { return kSteps[static_cast<int>(s)].text; }

double importFraction(const ImportProgress& p) {
    const int i = static_cast<int>(p.step);
    if (p.step == ImportStep::Done) return 1.0;
    return kSteps[i].from + (kSteps[i + 1].from - kSteps[i].from) * std::clamp(p.within, 0.0, 1.0);
}

Status reportImport(const ImportObserver& observer, ImportStep step, double within) {
    if (!observer || observer(ImportProgress{step, within}) || step == ImportStep::Done) return okStatus();
    return Status::fail(kImportCancelled, "the import was cancelled; nothing was created");
}

}  // namespace mg::ws
