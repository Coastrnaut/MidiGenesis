#pragma once
// MG-3588 FR-018: the durable 24-send proof budget (Codex ruling 9ede3ea1b item 2). One append-only JSON-lines file
// (`proof-budget.jsonl`, schema mg.proof_budget_row/1) in the studio's per-user data folder, shared across projects and
// restarts, split D 4, B 6, E 4, C 10. A row is appended and flushed BEFORE the program starts, so every started send
// counts even if it is cancelled, fails or the studio crashes. There is deliberately no reset, edit or remove function.
// Captured cases on the fake program never write here. Qt-free; never throws.
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

// One line of the record: {"call_number":N,"project_id":"...","proof":"D","schema":"mg.proof_budget_row/1","started_at":T}.
std::string proofBudgetRowLine(const ProofBudgetRow& row);

// Reads every row. A file that does not exist reads as no rows only when `missingIsEmpty`; otherwise it, or any line
// that does not read, refuses `proof.budget_unreadable` (the guard then refuses cli.proof.budget_unknown).
Result<std::vector<ProofBudgetRow>> readProofBudget(const std::filesystem::path& file, bool missingIsEmpty);

// Creates the record as an empty file when it does not exist yet (the person chose a proof run for the first time);
// an existing record is left untouched. Refuses `proof.budget_write`.
Status initProofBudget(const std::filesystem::path& file);

// Appends one row and flushes it. Refuses `proof.budget_write` when the folder or file cannot be written, and
// `proof.budget_none` for ProofRun::None. Creates the folder and the file on the first row.
Status appendProofBudgetRow(const std::filesystem::path& file, const ProofBudgetRow& row);

}  // namespace mg::ai
