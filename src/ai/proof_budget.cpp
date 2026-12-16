// MG-3588 FR-018: the append-only proof budget record (see the header).
#include "midigenesis/ai/proof_budget.h"

#include <cstdio>
#include <fstream>
#include <system_error>

#include "midigenesis/core/json.h"

namespace mg::ai {

std::string proofBudgetRowLine(const ProofBudgetRow& row) {
    return Json(JsonObject{{"schema", "mg.proof_budget_row/1"},
                           {"proof", proofRunName(row.proof)},
                           {"project_id", row.projectId},
                           {"call_number", row.callNumber},
                           {"started_at", row.startedAt}})
        .dump();
}

Result<std::vector<ProofBudgetRow>> readProofBudget(const std::filesystem::path& file, bool missingIsEmpty) {
    std::error_code ec;
    if (!std::filesystem::exists(file, ec)) {
        if (missingIsEmpty && !ec) return std::vector<ProofBudgetRow>{};
        return Error{"proof.budget_unreadable", "the proof budget record does not exist"};
    }
    std::ifstream in(file, std::ios::binary);
    if (!in) return Error{"proof.budget_unreadable", "the proof budget record cannot be opened"};
    std::vector<ProofBudgetRow> rows;
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        auto j = Json::parse(line);
        if (!j || !j.value().isObject() || j.value()["schema"].asString() != "mg.proof_budget_row/1")
            return Error{"proof.budget_unreadable", "line " + std::to_string(lineNo) + " of the proof budget record does not read"};
        const Json& o = j.value();
        const auto proof = parseProofRun(o["proof"].asString());
        if (!proof || *proof == ProofRun::None || !o["call_number"].isNumber() || !o["started_at"].isNumber())
            return Error{"proof.budget_unreadable", "line " + std::to_string(lineNo) + " of the proof budget record does not read"};
        rows.push_back(ProofBudgetRow{*proof, o["project_id"].asString(), o["call_number"].asInt(), o["started_at"].asInt()});
    }
    if (in.bad()) return Error{"proof.budget_unreadable", "the proof budget record could not be read to the end"};
    return rows;
}

Status initProofBudget(const std::filesystem::path& file) {
    std::error_code ec;
    if (std::filesystem::exists(file, ec)) return Unit{};
    if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path(), ec);
    std::ofstream out(file, std::ios::binary | std::ios::app);
    if (!out) return Error{"proof.budget_write", "the proof budget record cannot be created"};
    return Unit{};
}

Status appendProofBudgetRow(const std::filesystem::path& file, const ProofBudgetRow& row) {
    if (row.proof == ProofRun::None) return Error{"proof.budget_none", "only proof runs write to the proof budget"};
    std::error_code ec;
    if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path(), ec);
    std::FILE* f = nullptr;
#if defined(_WIN32)
    if (_wfopen_s(&f, file.wstring().c_str(), L"ab") != 0) f = nullptr;
#else
    f = std::fopen(file.string().c_str(), "ab");
#endif
    if (!f) return Error{"proof.budget_write", "the proof budget record cannot be written; nothing was started"};
    const std::string line = proofBudgetRowLine(row) + "\n";
    const bool ok = std::fwrite(line.data(), 1, line.size(), f) == line.size() && std::fflush(f) == 0;
    const bool closed = std::fclose(f) == 0;
    if (!ok || !closed) return Error{"proof.budget_write", "the proof budget record could not be written; nothing was started"};
    return Unit{};
}

}  // namespace mg::ai
