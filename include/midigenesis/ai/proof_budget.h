#pragma once
// MG-3588 FR-018: the durable 24-send proof budget (Codex ruling 9ede3ea1b item 2). One append-only JSON-lines file
// (`proof-budget.jsonl`, schema mg.proof_budget_row/1) in the studio's per-user data folder, shared across projects and
// restarts, split D 4, B 6, E 4, C 10. A row is appended and flushed BEFORE the program starts, so every started send
// counts even if it is cancelled, fails or the studio crashes. There is deliberately no reset, edit or remove function.
// MG-4775: the check of the limits and the row are one step under one lock (appendRecordLine). A line whose writing was cut
// off counts as one used send in the total and in every share, for good; it is never repaired and never blocks.
// A second file, the count (`proof-budget-count.jsonl` beside the route's settings), says that the record was made and how many
// sends it held at most. With it a record that was deleted or put back from an older copy refuses instead of giving sends back.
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

// Reads every row; a line that is the start of a row and was cut off gives a row with `cutOff`. A file that does not exist
// reads as no rows only when `missingIsEmpty`; otherwise it, or any other line that is not a row, refuses
// `proof.budget_unreadable` with the line and what the person can do (the guard then refuses cli.proof.budget_unknown).
// With a `countFile`, a record with fewer rows than were counted refuses too. An empty path: not looked at.
Result<std::vector<ProofBudgetRow>> readProofBudget(const std::filesystem::path& file, bool missingIsEmpty, const std::filesystem::path& countFile = {});

// Creates the record as an empty file when it does not exist yet (the person chose a proof run for the first time);
// an existing record is left untouched. A record that is missing although it was made before (the count file is there, or
// `madeBefore`) refuses `proof.budget_unreadable` and is never made anew. Refuses `proof.budget_write`.
Status initProofBudget(const std::filesystem::path& file, const std::filesystem::path& countFile = {}, bool madeBefore = false);

// Reads the record again, checks the share and the total, and appends one row durably, all under the record's lock.
// Refuses `proof.budget_spent`, `proof.budget_unreadable` (also when the record does not exist), `proof.budget_write` and,
// for ProofRun::None, `proof.budget_none`; then nothing may start.
// The count follows after the row, so it is never higher than the record.
Status appendProofBudgetRow(const std::filesystem::path& file, const ProofBudgetRow& row, const std::filesystem::path& countFile = {});

}  // namespace mg::ai
