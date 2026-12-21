// MG-2134: Q1-Q8 of a song folder. See PROTOCOL.md.
//   mg_oracle_q1q8 score <song folder>       verdicts with reasons; exit 0 scored, 3 table refused, 4 implementations differ
//   mg_oracle_q1q8 planted <work folder>     every planted song against its hand-worked verdicts (planted.cpp)
//   mg_oracle_q1q8 frozen <this folder>      the copied rules still have the hash of the design text
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <optional>
#include <sstream>

#include "../fileformat/sha256.h"
#include "score.h"

namespace fs = std::filesystem;

namespace q18 {

namespace {

std::optional<std::string> readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    return std::string(std::istreambuf_iterator<char>(in), {});
}

int number(const std::string& s) {
    std::size_t used = 0;
    int v = 0;
    try { v = std::stoi(s, &used); } catch (const std::exception&) { used = 0; }
    if (used == 0 || used != s.size()) throw TableError("not a number: " + s);
    return v;
}

void judgeRun(const std::string& log, const std::map<std::string, std::string>& receipt, Answer& out) {  // Q1
    if (oracle::sha256Hex(log) != receipt.at("log_sha256")) out.fail(1, "the log is not the one of the receipt");
    if (log.empty() || log.back() != '\n') out.fail(1, "the last log line is cut");
    const auto rows = rowsOf(log);
    if (std::to_string(rows.size()) != receipt.at("log_lines")) out.fail(1, "the log has another number of lines than the receipt");
    static const std::set<std::string> known{"start", "sent", "answered", "uncertain", "resolved", "ceiling_stop", "halt", "end"};
    std::set<std::string> uncertain;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto& r = rows[i];
        if (r.size() < 2 || r[0] != std::to_string(i + 1) || !known.count(r[1])) {
            out.fail(1, "log line " + std::to_string(i + 1) + " is repeated, missing or unknown");
            continue;
        }
        const std::string request = r.size() > 2 ? r[2] : "";
        if (r[1] == "ceiling_stop" || r[1] == "halt") out.fail(1, r[1]);
        if (r[1] == "uncertain") uncertain.insert(request);
        if (r[1] == "resolved") uncertain.erase(request);
    }
    if (rows.empty() || rows.back().size() < 2 || rows.back()[1] != "end") out.fail(1, "no end record");
    for (const auto& r : uncertain) out.fail(1, "request " + r + " stayed uncertain");
}

int scoreMode(const fs::path& folder) {
    const Scored s = score(folder);
    for (int row = 1; row <= 8; ++row) {
        std::printf("Q%d %d", row, s.first.holds(row) ? 1 : 0);
        for (const auto& f : s.first.faults[static_cast<std::size_t>(row - 1)]) std::printf(" | %s", f.c_str());
        std::printf("\n");
    }
    for (const auto& r : s.first.reports) std::printf("report %s\n", r.c_str());
    std::printf("%s\n", verdict(s).c_str());
    return s.agree() ? 0 : 4;
}

int frozenMode(const fs::path& folder) {
    std::string text = readFile(folder / "frozen-rules.md").value_or("");
    std::erase(text, '\r');  // a checkout may write CRLF
    if (oracle::sha256Hex(text) != "f5433e10f173f9a9bf5df04c4479fa6fa47d634eec65f50fba4d89cb0c1dfd7d") {
        std::printf("FAIL frozen-rules.md is not the design text\n");
        return 1;
    }
    const std::string second = readFile(folder / "second.cpp").value_or("oracle::");
    for (const char* shared : {"#include \"../", "oracle::", "judgeFirst"})
        if (second.find(shared) != std::string::npos) {
            std::printf("FAIL second.cpp uses the first implementation or its reader: %s\n", shared);
            return 1;
        }
    std::printf("q1q8 frozen: OK\n");
    return 0;
}

}  // namespace

std::string verdict(const Scored& s) {
    if (s.agree()) return "Q1-Q8 " + s.first.bits();
    return "NO SCORE: the implementations differ: " + s.first.bits() + " and " + s.second.bits();
}

std::vector<std::vector<std::string>> rowsOf(const std::string& text) {
    std::vector<std::vector<std::string>> rows;
    std::istringstream lines(text);
    for (std::string line; std::getline(lines, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::vector<std::string> cells;
        std::istringstream in(line);
        for (std::string cell; std::getline(in, cell, '\t');) cells.push_back(cell);
        if (!cells.empty()) rows.push_back(cells);
    }
    return rows;
}

Table readTable(const std::string& text) {
    Table t;
    std::set<std::string> seen;
    static const std::map<std::string, std::size_t> cells{{"bpm", 2},    {"conductor", 2}, {"expected_meta", 2}, {"role", 6},
                                                          {"drums", 4}, {"drum_note", 2}, {"section", 4},       {"required", 3}};
    for (const auto& r : rowsOf(text)) {
        const auto want = cells.find(r[0]);
        if (want == cells.end() || want->second != r.size()) throw TableError("unknown or incomplete line: " + r[0]);
        seen.insert(r[0]);
        if (r[0] == "bpm") {
            std::istringstream in(r[1]);
            in >> t.bpm;
            if (!in || !in.eof() || !(t.bpm > 0)) throw TableError("bpm " + r[1]);
        } else if (r[0] == "conductor") {
            t.conductor = number(r[1]);
        } else if (r[0] == "expected_meta") {
            if (r[1] != "none") t.expectedMeta.insert(number(r[1]));
        } else if (r[0] == "role") {
            t.roles.push_back({r[1], number(r[2]), number(r[3]), number(r[4]), number(r[5]), false});
        } else if (r[0] == "drums") {
            t.roles.push_back({r[1], number(r[2]), number(r[3]), 0, 127, true});
        } else if (r[0] == "drum_note") {
            t.drumNotes.insert(number(r[1]));
        } else if (r[0] == "section") {
            t.sections.push_back({r[1], number(r[2]), number(r[3])});
        } else {
            t.required.insert({r[1], r[2]});
        }
    }
    for (const auto& cell : cells)
        if (!seen.count(cell.first)) throw TableError("the song table has no " + cell.first);
    for (const auto& need : t.required) {
        const bool section = std::any_of(t.sections.begin(), t.sections.end(), [&](const Section& x) { return x.name == need.first; });
        const bool role = std::any_of(t.roles.begin(), t.roles.end(), [&](const Role& x) { return x.name == need.second; });
        if (!section || !role) throw TableError("required names an unknown section or role: " + need.first + ", " + need.second);
    }
    return t;
}

Scored score(const fs::path& folder) {
    const auto tableText = readFile(folder / "table.tsv");
    if (!tableText) throw TableError("no table.tsv");
    const Table table = readTable(*tableText);
    Scored s;
    std::vector<std::string> exports;
    if (fs::is_directory(folder / "export"))
        for (const auto& e : fs::directory_iterator(folder / "export")) exports.push_back(readFile(e.path()).value_or(""));
    const auto log = readFile(folder / "log.tsv"), receiptText = readFile(folder / "receipt.tsv");
    for (Answer* a : {&s.first, &s.second}) a->reports.push_back("Q1 rests on driver receipts and hashes: independence limited");
    if (exports.empty() || !log || !receiptText) {
        for (Answer* a : {&s.first, &s.second})
            for (int row = 1; row <= 8; ++row) a->fail(row, exports.empty() ? "no export" : !log ? "no log" : "no receipt");
        return s;
    }
    std::map<std::string, std::string> receipt{{"log_sha256", ""}, {"log_lines", ""}, {"export_sha256", ""}};
    for (const auto& r : rowsOf(*receiptText))
        if (r.size() == 2) receipt[r[0]] = r[1];
    const auto recorded = std::find_if(exports.begin(), exports.end(), [&](const std::string& x) { return oracle::sha256Hex(x) == receipt["export_sha256"]; });
    const std::string& midi = recorded != exports.end() ? *recorded : exports.front();
    for (Answer* a : {&s.first, &s.second}) {
        judgeRun(*log, receipt, *a);
        if (exports.size() != 1) a->fail(2, std::to_string(exports.size()) + " exports");
        if (recorded == exports.end()) a->fail(2, "the export is not the recorded one");
        if (midi.empty()) a->fail(2, "the export has zero bytes");
    }
    judgeFirst(midi, table, s.first);
    judgeSecond(midi, table, s.second);
    return s;
}

}  // namespace q18

int main(int argc, char** argv) {
    const std::string mode = argc == 3 ? argv[1] : "";
    try {
        if (mode == "score") return q18::scoreMode(argv[2]);
        if (mode == "planted") return q18::plantedMode(argv[2]);
        if (mode == "frozen") return q18::frozenMode(argv[2]);
    } catch (const q18::TableError& e) {
        std::printf("REFUSED: %s\n", e.what());
        return 3;
    } catch (const std::exception& e) {
        std::printf("FAIL %s\n", e.what());
        return 1;
    }
    std::printf("usage: mg_oracle_q1q8 score <song folder> | planted <work folder> | frozen <source folder>\n");
    return 2;
}
