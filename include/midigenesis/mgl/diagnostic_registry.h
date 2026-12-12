#pragma once
// MGL diagnostic code registry and diagnostic-quality census (MG-735, R6-169). Contract:
// specs/735-mg-735-diagnostic-code-registry-and-diagnostic-quality/contracts/diagnostic-registry.md.
// One static table of every MGL diagnostic code (stage, severity, hint flag, production or rule, message template),
// a static seed table (per code an input template with a marked offending span and at least 25 deterministic variants,
// or an `unreachable` note), a source scan helper and a census that runs the seeds plus the MG-726 invalid cases
// through the matching MGL stage pipeline and scores each produced diagnostic of the seeded code on Q1 (registered
// code), Q2 (locator inside or next to the seeded span), Q3 (message names the offending text), Q4 (non-empty hint),
// with Wilson 95% intervals. The JSON registry (resources/mgl/diagnostics.json, MG-1019) and the census table are generated
// in process. Part of mg_core: no Qt, no I/O, no threads.
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

inline constexpr const char* kDiagnosticRegistrySchema = "midigenesis.mgl.diagnostics.v1";
inline constexpr int kCensusMinInstances = 25;

struct DiagnosticCodeInfo {
    std::string code;         // unique, e.g. "mgl.sem.range"
    std::string stage;        // one of diagnosticStages()
    std::string severity;     // error | warning | note
    std::string hint;         // always | sometimes | never
    std::string rule;         // grammar production (MG-724 table) or rule family
    std::string templ;        // message template; {x} marks variable parts
    std::string unreachable;  // empty when seeded; else the reason ("dead: ..." when nothing emits the code)
};

// Input kinds: plan (MGL text or MGL JSON through load, preview, lint, compile), jsonschema (MGL JSON Schema
// validator), migrate (version detection and migration), format (format to canonical text), tx (transaction JSON
// loader), midi (decompile; bytes as hex).
struct DiagnosticSeed {
    std::string code;
    std::string kind;
    // Text template. "{v}" is replaced by the variant value; "<<" and ">>" mark the offending span (removed before the
    // run). For JSON kinds the span markers are not used; `pointer` names the offending JSON pointer ({v} allowed).
    std::string templ;
    std::vector<std::string> values;  // at least one; variant i uses values[i % n]
    std::string pointer;              // JSON kinds: the offending pointer
    std::string offending;            // the offending text for Q3 when it differs from the span text ("-" = none)
};

const std::vector<DiagnosticCodeInfo>& diagnosticRegistry();
const DiagnosticCodeInfo* findDiagnosticCode(std::string_view code);
const std::vector<std::string>& diagnosticStages();
const std::vector<DiagnosticSeed>& diagnosticSeeds();

// String literals of the form "mgl.<...>" or "lint.<...>" in a C++ source text, in order of appearance (duplicates
// kept). Literals ending in '.' are prefixes and are not returned.
std::vector<std::string> scanDiagnosticCodes(std::string_view sourceText);
// Literals the scan finds that are not diagnostic codes, with the reason (composition metadata keys).
struct NonDiagnosticKey {
    std::string key;
    std::string reason;
};
const std::vector<NonDiagnosticKey>& nonDiagnosticKeys();

// Structural defects of a registry table (duplicate code, unknown stage, bad severity or hint, empty field, neither a
// seed nor an unreachable note, a seed for an unregistered code). Empty when sound.
std::vector<std::string> checkRegistry(const std::vector<DiagnosticCodeInfo>& registry, const std::vector<DiagnosticSeed>& seeds);

// One seed variant: the input text after marker removal, the span (text kinds) and the offending text.
struct SeedInstance {
    std::string code, kind, text;
    int line = 0, colFrom = 0, colTo = 0;  // 1-based; 0 = no span
    std::string pointer;                   // JSON kinds
    std::string offending;                 // "" = Q3 not scored
};
SeedInstance seedInstance(const DiagnosticSeed& seed, int variant);
// Runs one instance through the pipeline of its kind and returns every diagnostic produced (census and --probe).
std::vector<Diagnostic> runSeedInstance(const SeedInstance& instance);

// The registry as JSON (codes sorted; each with stage, severity, hint, rule, template and the first seed variant as
// example, or the unreachable note). registryJsonText() = dump(2) + "\n".
Json diagnosticRegistryJson();
std::string diagnosticRegistryJsonText();

// ---------------- census ----------------
struct Wilson {
    double rate = 0, low = 0, high = 0;
};
Wilson wilsonInterval(std::size_t hits, std::size_t n, double z = 1.96);

struct CensusRow {
    std::string key;       // code or stage
    std::string stage, severity;
    std::size_t seeded = 0, reached = 0;
    std::array<std::size_t, 4> hits{};    // Q1..Q4
    std::array<std::size_t, 4> scored{};  // Q1..Q4 denominators (scored diagnostics)
    std::size_t withHint = 0;             // reached instances whose diagnostic has a hint (for the hint-flag check)
};

struct CensusOptions {
    int variants = kCensusMinInstances;    // variants per hand-written seed
    int fuzzPerClass = 5;                  // MG-726 invalid cases per mutation class (0 = off)
    const std::vector<DiagnosticSeed>* seeds = nullptr;  // null = diagnosticSeeds()
};

struct CensusReport {
    std::vector<CensusRow> codes;     // errors, per code (sorted)
    std::vector<CensusRow> stages;    // errors, per stage (sorted)
    std::vector<CensusRow> warnings;  // warnings and notes, per code
    std::vector<std::string> unreached;      // seeded codes reached fewer than kCensusMinInstances times ("code n")
    std::vector<std::string> malformed;      // seeds without a span or pointer ("code #i: reason")
    std::vector<std::string> disagreements;  // registry severity or hint flag contradicted by the observation
    std::vector<std::string> unregistered;   // codes observed in the census that the registry lacks
    std::size_t instances = 0, fuzzInstances = 0;
    std::array<std::size_t, 4> totalHits{}, totalScored{};
    Json json() const;
    std::string markdown() const;  // the generated table (deterministic)
};

CensusReport runDiagnosticCensus(const CensusOptions& options = {});

}  // namespace mg::mgl
