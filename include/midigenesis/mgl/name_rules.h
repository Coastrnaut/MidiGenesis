#pragma once
// MG-1970 (contract specs/1970-mg-1970-mgl-plan-and-diagnostics-system-guard-part-2-of--part-4/contracts/name-rules.md):
// invisible code points in the title and reserved names of plan entries. Reading a plan reports them as warnings
// (mgl::checkPlan); the workspace's plan commit (ws::compilePlan) refuses a new one with ws.plan.name before anything is
// written. Parse and compile are unchanged. Part of mg_core: no Qt, no I/O.
#include <string>
#include <vector>

#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

inline constexpr const char* kNameInvisibleCode = "mgl.name.invisible_code_point";
inline constexpr const char* kNameReservedCode = "mgl.name.reserved";

struct NameCodePoint {
    char32_t value = 0;
    std::string name;     // "ZERO WIDTH SPACE"
    int firstColumn = 1;  // the first place in the title, counted in code points from 1
    int count = 1;        // how many times it occurs in the title
};

struct NameFinding {
    std::string code;  // kNameInvisibleCode | kNameReservedCode
    std::string kind;  // title | track | section | theme | phrase | harmony
    std::string name;  // sanitized
    std::vector<NameCodePoint> codePoints;  // one per distinct invisible code point (title findings only)
    SourceLocation location;
    std::string path;  // JSON pointer: /title, /tracks/2, ...
    std::string message;
};

// The findings of `doc`. With a parent (the plan the song holds now), a title identical to the parent's and an entry
// that the parent has of the same kind with the same name are not findings, so an older song stays editable.
// Patches name no entry of their own (they refer to a track), so they add nothing.
std::vector<NameFinding> nameFindings(const Document& doc, const Document* parent = nullptr);
// The findings as warnings (read path); an invisible title finding carries no fix here (fixits.cpp adds it).
std::vector<Diagnostic> nameDiagnostics(const std::vector<NameFinding>& findings);
// "U+0000..U+0008, ..." exactly as the contract states.
const char* invisibleCodePoints();
bool isInvisibleCodePoint(char32_t c);
// The name used in messages; "" for a code point outside the list.
std::string codePointName(char32_t c);
// "U+200B"
std::string codePointText(char32_t c);

}  // namespace mg::mgl
