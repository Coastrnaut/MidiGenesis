// MG-3588 FR-018: the append-only proof budget record (see the header).
#include "midigenesis/ai/proof_budget.h"

#include <algorithm>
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

constexpr const char* kPutBack = "Put back the whole file, for example from a backup. Sends outside a proof run still work";

Error missingRecord(const std::filesystem::path& file) {
    return Error{"proof.budget_unreadable", pathToUtf8(file.filename()) + " is missing, so the studio can't tell how many proof sends are used. " + kPutBack};
}

// The highest count in the count file; nothing when there is no such file. Its lines are {"rows":N,"schema":...}; a line that
// can't be read is passed over: the others and the file itself still say that the record was made.
Result<std::optional<std::size_t>> countedRows(const std::filesystem::path& countFile) {
    std::error_code ec;
    const bool there = !countFile.empty() && std::filesystem::exists(countFile, ec);
    if (!there && !ec) return std::optional<std::size_t>{};
    auto lines = readRecordLines(countFile);
    if (ec || !lines.ok())
        return Error{"proof.budget_unreadable", pathToUtf8(countFile.filename()) + " cannot be read, so the studio can't tell how many proof sends are used"};
    std::size_t rows = 0;
    for (const auto& line : lines.value())
        if (auto j = Json::parse(line.text); j.ok() && j.value().isObject() && j.value()["schema"].asString() == "mg.proof_budget_count/1")
            rows = std::max(rows, static_cast<std::size_t>(std::max<std::int64_t>(0, j.value()["rows"].asInt(0))));
    return std::optional<std::size_t>{rows};
}

// Notes that the record held `rows` sends, unless that or more is noted already.
Status noteRows(const std::filesystem::path& countFile, std::size_t rows) {
    if (countFile.empty()) return Unit{};
    std::error_code ec;
    if (countFile.has_parent_path()) std::filesystem::create_directories(countFile.parent_path(), ec);
    auto done = appendRecordLine(countFile, [&]() -> Result<std::string> {
        auto counted = countedRows(countFile);
        if (!counted.ok()) return counted.error();
        if (counted.value() && *counted.value() >= rows) return std::string{};
        return Json(JsonObject{{"schema", "mg.proof_budget_count/1"}, {"rows", static_cast<std::int64_t>(rows)}}).dump();
    });
    return done.ok() ? okStatus() : Status(done.error());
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

Result<std::vector<ProofBudgetRow>> readProofBudget(const std::filesystem::path& file, bool missingIsEmpty, const std::filesystem::path& countFile) {
    // Before the record: another window writes the record first, so a count read first is never too high.
    auto counted = countedRows(countFile);
    if (!counted.ok()) return counted.error();
    std::error_code ec;
    if (!std::filesystem::exists(file, ec)) {
        if (missingIsEmpty && !ec) return std::vector<ProofBudgetRow>{};
        return missingRecord(file);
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
                             " is damaged, so the studio can't tell how many proof sends are used. " + kPutBack};
        }
    }
    if (counted.value() && rows.size() < *counted.value())
        return Error{"proof.budget_unreadable", pathToUtf8(file.filename()) + " shows fewer proof sends (" + std::to_string(rows.size()) +
                                                    ") than were counted (" + std::to_string(*counted.value()) + "); it may be an older copy. " + kPutBack};
    return rows;
}

Status initProofBudget(const std::filesystem::path& file, const std::filesystem::path& countFile, bool madeBefore) {
    auto counted = countedRows(countFile);  // before the record, as in readProofBudget
    if (!counted.ok()) return counted.error();
    std::error_code ec;
    if (std::filesystem::exists(file, ec)) {
        // A record of an older version has no count yet. A damaged one can't be counted; reading it refuses anyway.
        if (auto rows = readProofBudget(file, false, countFile); rows.ok()) return noteRows(countFile, rows.value().size());
        return Unit{};
    }
    if (ec) return Error{"proof.budget_unreadable", "the proof budget record cannot be looked at (" + ec.message() + ")"};
    if (counted.value() || madeBefore) return missingRecord(file);
    if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path(), ec);
    std::ofstream out(file, std::ios::binary | std::ios::app);
    if (!out) return Error{"proof.budget_write", "the proof budget record cannot be created"};
    out.close();
    return noteRows(countFile, 0);
}

Status appendProofBudgetRow(const std::filesystem::path& file, const ProofBudgetRow& row, const std::filesystem::path& countFile) {
    if (row.proof == ProofRun::None) return Error{"proof.budget_none", "only proof runs write to the proof budget"};
    std::size_t before = 0;
    auto written = appendRecordLine(file, [&]() -> Result<std::string> {
        auto rows = readProofBudget(file, false, countFile);
        if (!rows.ok()) return rows.error();
        before = rows.value().size();
        if (auto spent = proofSpentRefusal(rows.value(), row.proof)) return Error{"proof.budget_spent", spent->message};
        return proofBudgetRowLine(row);
    });
    if (written.ok()) {
        // The send is booked. A count that can't be written now is made up for by the next booking.
        (void)noteRows(countFile, before + 1);
        return Unit{};
    }
    if (written.error().code.rfind("proof.", 0) == 0) return written.error();
    return Error{"proof.budget_write", "the proof budget record could not be written (" + written.error().message + "); nothing was started"};
}

}  // namespace mg::ai
