#pragma once
// Archive import progress (MG-3814). Contract: specs/3814-mg-3814-archive-import-progress-cancel/contracts/import-progress.md.
// importArchiveAsNewWorkspace runs in named steps, in this order; an optional observer hears about each step and about
// the part of it that is done. Answering false stops the import at that point: the same clean-up as after a failure
// leaves neither the new folder nor a staging folder, and the result is kImportCancelled. The answer to Done is ignored.
// Part of mg_core: no Qt, no network.
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"

namespace mg::ws {

enum class ImportStep : std::uint8_t { Check, Unpack, Verify, ReadVersions, Create, Finish, Done };
inline constexpr int kImportStepCount = 7;
inline constexpr const char* kImportCancelled = "ws.import.cancelled";

struct ImportProgress {
    ImportStep step = ImportStep::Check;
    double within = 0.0;  // 0..1: part of this step that is done
};
using ImportObserver = std::function<bool(const ImportProgress&)>;  // false: stop

std::string_view importStepName(ImportStep s);  // check | unpack | verify | read_versions | create | finish | done
std::string importStepText(ImportStep s);       // "Reading every version" etc. (person-facing)
double importFraction(const ImportProgress& p);  // 0..1 of the whole import; Done = 1

// Tells the observer (when there is one); fails with kImportCancelled when it answers false.
Status reportImport(const ImportObserver& observer, ImportStep step, double within = 0.0);

}  // namespace mg::ws
