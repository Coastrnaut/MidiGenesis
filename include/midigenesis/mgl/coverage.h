#pragma once
// MGL construct coverage catalog (MG-164). Contract: specs/164-mg-164-mgl-coverage/contracts/coverage.md and mgl-ast-v1.md §9.13.
// One entry per meaningful construct of MGL version 1, identified by its canonical JSON identity: a JSON pointer pattern
// ("*" for array indexes and free keys) plus "=value" for an enumerated value or a notation variant. Enumerated fields
// contribute their values, not the field itself. Aliases (other spellings of the same identity: lowercase enum words in
// text, `BPM`, the tuplet shorthand `t`, `LOCK BAR n`, `CLEAR` without target, `FOLLOW HARMONY` without a name, ...) are
// listed on their entry and never counted. Realization says what a construct does today: compiled (changes the score),
// validated (semantic rules and diagnostics only) or recorded (kept in the plan, reported as mgl.compile.unrealized, or since MG-637 as the warning
// mgl.compile.no_effect for VOICING and DEVELOPMENT NONE, and since MG-1401 for FOLLOW TRACK and a THEME beside an ENGINE); only
// compiled and validated entries are counted. tests/unit/test_mgl_coverage.cpp holds one conformance case per entry.
// Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <string>
#include <vector>

namespace mg::mgl {

enum class ConstructKind { Statement, Field, Value, Notation };
const char* constructKindName(ConstructKind k);  // statement | field | value | notation

enum class Realization { Compiled, Validated, Recorded };
const char* realizationName(Realization r);  // compiled | validated | recorded

struct ConstructInfo {
    std::string id;         // stable dotted id, e.g. "track.engine", "articulation.staccato"
    ConstructKind kind = ConstructKind::Field;
    std::string json;       // canonical identity, e.g. "/tracks/*/engine", "/patches/*/ops/*/articulation=staccato"
    std::string text;       // canonical text form
    std::string semantics;  // what the construct means when compiled or validated
    Realization realization = Realization::Compiled;
    std::string since;      // introducing feature (MG-147..MG-164)
    std::vector<std::string> aliases;  // other spellings of the same construct (not counted)
};

inline constexpr std::size_t kMinCoveredConstructs = 100;

const std::vector<ConstructInfo>& constructCatalog();
const ConstructInfo* findConstruct(const std::string& id);
std::size_t countedConstructs();  // entries whose realization is not Recorded
// Markdown coverage matrix generated from the catalog (deterministic).
std::string coverageMatrix();

}  // namespace mg::mgl
