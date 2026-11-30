#pragma once
// MGL robustness harness (MG-166). Contract: specs/166-mg-166-mgl-robustness/contracts/robustness.md and mgl-ast-v1.md §9.15.
// Deterministic, seeded mutation fuzzing of MGL text and JSON inputs (and SMF bytes for the decompiler), plus a library of
// adversarial plans (deep references, explosive repeats, extreme numbers, invalid tick math). Every input runs through the
// whole pipeline (lexer, parser or JSON loader, formatter round trip, schema, validation, preview, compile with a note budget,
// transaction loader) and is checked for bounded failure: no exception escapes, every stage finishes within the time budget,
// diagnostics stay bounded and sanitized (no control characters, bounded length), and successful parses round-trip through
// the canonical formatter. Part of mg_core: no Qt, no I/O, no threads.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

struct FuzzOptions {
    std::uint64_t seed = 1;
    std::size_t iterations = 200;        // mutants per run (spread over the seeds)
    std::size_t maxMutations = 4;        // mutation steps per mutant (1..maxMutations)
    std::size_t maxInputBytes = 64 * 1024;
    double caseSeconds = 10.0;           // wall-clock budget per input (all stages)
    std::size_t maxNotes = 20000;        // compile note budget (CompileLimits::maxNotes)
    std::size_t maxDiagnosticBytes = 1024;  // per diagnostic message/hint/path after sanitization
    bool compile = true;
};

struct FuzzFinding {
    std::string kind;    // exception | timeout | unbounded | unsanitized | roundtrip
    std::string stage;   // lex | parse | format | schema | preview | compile | transaction | smf
    std::size_t index = 0;  // mutant index or adversarial case index
    std::string detail;
    std::string input;   // the offending input (clipped to 4 KiB)
};

struct FuzzReport {
    std::size_t cases = 0, parsed = 0, compiled = 0, refused = 0;
    double maxCaseSeconds = 0.0;
    std::vector<FuzzFinding> findings;
    bool ok() const { return findings.empty(); }
};

// One deterministic mutation step (byte flip, delete/duplicate/swap span, insert keyword/symbol/number, extreme numbers,
// nesting, control characters, invalid UTF-8).
std::string mutateInput(std::string_view input, RandomStream& rng, std::size_t maxBytes = 64 * 1024);

// Runs one input through every stage and appends findings (index identifies it in reports).
void checkInput(std::string_view input, const FuzzOptions& options, std::size_t index, FuzzReport& report);
// Seeded mutation campaign over the given seed inputs; identical options and seeds give identical reports.
FuzzReport fuzzInputs(const std::vector<std::string>& seeds, const FuzzOptions& options);
// SMF bytes: mutated MIDI files through readSmf and decompileMidi.
FuzzReport fuzzSmf(const std::vector<std::vector<std::uint8_t>>& seeds, const FuzzOptions& options);

struct AdversarialCase {
    std::string name;
    std::string text;     // MGL text or JSON
    std::string expect;   // code prefix of the expected refusal ("" = may succeed within limits)
};
// Hostile plans: deep FROM chains and phrase nesting, follow cycles, nested and explosive repeats, extreme bars, tempos, PPQ,
// meters, tuplets, transposition and duration factors, out-of-range controller/bend/velocity values, hostile strings.
const std::vector<AdversarialCase>& adversarialCases();

// Diagnostic text is printable: no control characters (except none), valid UTF-8, bounded length.
bool isSanitized(const Diagnostic& d, std::size_t maxBytes);

}  // namespace mg::mgl
