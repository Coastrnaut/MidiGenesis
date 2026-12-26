// MG-3588 FR-018: the append-only proof budget record (see the header).
#include "midigenesis/ai/proof_budget.h"

#include <fstream>
#include <functional>
#include <optional>
#include <system_error>
#include <utility>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/record_append.h"

namespace mg::ai {
namespace {

// MG-4775: true when `line` is the start of a row as proofBudgetRowLine writes it, with its end missing. The keys stand in
// that fixed order. Anything else is damage.
bool isCutOffRow(const std::string& line) {
    std::size_t at = 0;
    enum class Step { Read, End, Other };
    const auto end = [&] { return at == line.size(); };
    const auto literal = [&](const char* text) {
        for (; *text; ++text, ++at) {
            if (end()) return Step::End;
            if (line[at] != *text) return Step::Other;
        }
        return Step::Read;
    };
    const auto number = [&] {
        if (!end() && line[at] == '-') ++at;
        const std::size_t first = at;
        while (!end() && line[at] >= '0' && line[at] <= '9') ++at;
        return end() ? Step::End : at > first ? Step::Read : Step::Other;
    };
    const auto text = [&] {  // up to and with the closing quote
        for (; !end(); ++at) {
            if (line[at] == '"') {
                ++at;
                return Step::Read;
            }
            if (static_cast<unsigned char>(line[at]) < 0x20) return Step::Other;
            if (line[at] == '\\' && ++at == line.size()) break;
        }
        return Step::End;
    };
    const auto proof = [&] {
        if (end()) return Step::End;
        const char c = line[at++];
        return c == 'D' || c == 'B' || c == 'E' || c == 'C' ? Step::Read : Step::Other;
    };
    for (const auto& step : {std::function<Step()>([&] { return literal("{\"call_number\":"); }), std::function<Step()>(number),
                             std::function<Step()>([&] { return literal(",\"project_id\":\""); }), std::function<Step()>(text),
                             std::function<Step()>([&] { return literal(",\"proof\":\""); }), std::function<Step()>(proof),
                             std::function<Step()>([&] { return literal("\",\"schema\":\"mg.proof_budget_row/1\",\"started_at\":"); }),
                             std::function<Step()>(number)})
        if (const Step s = step(); s != Step::Read) return s == Step::End;
    return false;  // the whole row is there, so it would have been read
}

std::optional<ProofBudgetRow> rowFrom(const std::string& line) {
    auto j = Json::parse(line);
    if (!j || !j.value().isObject() || j.value()["schema"].asString() != "mg.proof_budget_row/1") return std::nullopt;
    const Json& o = j.value();
    const auto proof = parseProofRun(o["proof"].asString());
    if (!proof || *proof == ProofRun::None || !o["call_number"].isNumber() || !o["started_at"].isNumber()) return std::nullopt;
    return ProofBudgetRow{*proof, o["project_id"].asString(), o["call_number"].asInt(), o["started_at"].asInt()};
}

}  // namespace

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
    auto lines = readRecordLines(file);
    if (!lines.ok()) return Error{"proof.budget_unreadable", "the proof budget record cannot be read (" + lines.error().message + ")"};
    std::vector<ProofBudgetRow> rows;
    for (const auto& line : lines.value()) {
        std::string text = line.text;
        while (!text.empty() && text.back() == '\0') text.pop_back();  // bytes a disk fault left after the end
        if (auto row = rowFrom(text)) {
            rows.push_back(std::move(*row));
        } else if (text.empty() || isCutOffRow(text)) {
            ProofBudgetRow used;
            used.cutOff = true;
            rows.push_back(used);
        } else {
            return Error{"proof.budget_unreadable",
                         "line " + std::to_string(line.number) + " of " + pathToUtf8(file.filename()) +
                             " is damaged, so the studio can't tell how many proof sends are used. Put back a whole copy of this file, "
                             "or set the proof run to none in the Claude Code settings"};
        }
    }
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
    auto written = appendRecordLine(file, [&]() -> Result<std::string> {
        auto rows = readProofBudget(file, false);
        if (!rows.ok()) return rows.error();
        if (auto spent = proofSpentRefusal(rows.value(), row.proof)) return Error{"proof.budget_spent", spent->message};
        return proofBudgetRowLine(row);
    });
    if (written.ok()) return Unit{};
    if (written.error().code.rfind("proof.", 0) == 0) return written.error();
    return Error{"proof.budget_write", "the proof budget record could not be written (" + written.error().message + "); nothing was started"};
}

}  // namespace mg::ai
