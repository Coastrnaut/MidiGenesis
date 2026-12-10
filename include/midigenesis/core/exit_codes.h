#pragma once
// The one canonical exit-code table (MG-1023, Round 8 F08-1). Part of mg_core: no Qt, no I/O, never throws.
// Every command-line front end uses a subset of this table with the same meaning per number; each subset is checked
// against it (static_assert in the subset's header, core.util_exit_table_agree for the row tables). The repository
// checker keeps its own separate table (kRepoCheckTable) because CTest relies on 1 = defects found.
#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace mg::exitcode {

inline constexpr int kOk = 0;
inline constexpr int kInternal = 1;
inline constexpr int kUsage = 2;
inline constexpr int kIo = 3;
inline constexpr int kParse = 4;
inline constexpr int kValidation = 5;
inline constexpr int kExport = 6;
inline constexpr int kRefused = 7;
inline constexpr int kConsentRequired = 8;
inline constexpr int kBudget = 9;
inline constexpr int kProviderFailure = 10;

struct Row {
    int code;
    std::string_view key;
};

inline constexpr std::array<Row, 11> kTable = {{
    {kOk, "ok"},
    {kInternal, "internal"},
    {kUsage, "usage"},
    {kIo, "io"},
    {kParse, "parse"},
    {kValidation, "validation"},
    {kExport, "export"},
    {kRefused, "refused"},
    {kConsentRequired, "consent_required"},
    {kBudget, "budget"},
    {kProviderFailure, "provider_failure"},
}};

// mg_repo_check: 0 no defects, 1 a check found defects (CTest relies on it), 2 usage or input error.
inline constexpr std::array<Row, 3> kRepoCheckTable = {{{0, "ok"}, {1, "defects"}, {2, "error"}}};

// Meaning key of a canonical code; "" when the code is not in the table.
constexpr std::string_view keyOf(int code) {
    for (const auto& r : kTable)
        if (r.code == code) return r.key;
    return {};
}

// True iff `code` is canonical and carries `key` (alias: "generation" is "export").
constexpr bool agrees(int code, std::string_view key) {
    if (key == "generation") key = "export";
    const auto k = keyOf(code);
    return !k.empty() && k == key;
}

// One line `<table>: <code> <key>` per row that is not canonical or carries another key.
inline std::vector<std::string> disagreements(std::string_view table, const std::vector<Row>& rows) {
    std::vector<std::string> out;
    for (const auto& r : rows)
        if (!agrees(r.code, r.key))
            out.push_back(std::string(table) + ": " + std::to_string(r.code) + " " + std::string(r.key));
    return out;
}

}  // namespace mg::exitcode
