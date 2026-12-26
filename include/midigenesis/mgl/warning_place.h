#pragma once
// MG-4024: where in the song a message of a plan check holds: bar and tick beside the source line, or the reason why there is
// none. Contract: specs/4024-mg-4024-validate-warning-location/contracts/warning-place.md. Part of mg_core: no Qt, no I/O.
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/lint.h"

namespace mg::mgl {

// Gives every message of one plan its place. A place that a check handed over is completed, never replaced; for the others the
// JSON pointer says which section, track, theme or harmony is meant, and the place is where that first sounds. The plan is laid
// out at most once, and only when a message needs it.
class PlanPlaces {
public:
    // `doc`: null when the plan could not be read (every message then says plan_has_errors). `text`: the plan as it was given;
    // a JSON plan has no source lines. Both must outlive this object.
    PlanPlaces(const Document* doc, std::string_view text);
    ~PlanPlaces();
    PlanPlaces(const PlanPlaces&) = delete;
    PlanPlaces& operator=(const PlanPlaces&) = delete;

    void apply(std::vector<Diagnostic>& diagnostics);
    void apply(std::vector<LintFinding>& findings);

private:
    struct Layout;
    const Document* doc_;
    bool json_ = false;
    std::unique_ptr<Layout> layout_;
    const Layout& layout();
    void complete(WarningPlace& place, const std::string& code, const std::string& path, const SourceLocation& location);
};

// The closing line of a list that was cut after the places were given.
void placeClosingLine(std::vector<Diagnostic>& diagnostics);

// The object "place" of the JSON answers: absent values are left out.
Json placeJson(const WarningPlace& place);
// The same schema for the closed answer forms of the MCP tools (JSON text).
const char* placeSchema();
// "(bar 5, tick 7680)", for the end of a printed line.
std::string placeText(const WarningPlace& place);
// True when a printed message shows its place: warnings and the closing line always, errors and notes when their bar is known.
bool printsPlace(Severity severity, const WarningPlace& place);

}  // namespace mg::mgl
