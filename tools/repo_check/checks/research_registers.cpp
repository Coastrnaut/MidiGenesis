// The part `registers` of research-records (MG-3446, governance.research_registers): the literature records follow the
// conventions research wrote down in RP-388. Read are the claim records (C01.json ...), the screening file beside each
// (screening-C01.csv ...) and claim-evidence-matrix.csv. Nine rules; each break belongs to one rule and one claim.
// Old breaks are known: a small table holds one number per rule and claim. More breaks than known fail, fewer give a
// note, and `missing-field` can never be known. A person edits the table; --print-counts only shows the numbers.
#include <algorithm>
#include <iostream>
#include <iterator>
#include <map>

#include "research_records.h"

namespace mg::repo_check::research {
namespace {

constexpr const char* kMatrixPath = "docs/lab/paper/claim-evidence-matrix.csv";
constexpr const char* kKnownPath = "tests/repo_check/research_registers_known.tsv";
constexpr const char* kAllClaims = "all";  // two-keys is counted once per title for all claims together
const std::vector<std::string> kRules = {"missing-field", "key-form", "two-keys", "contrary-twice", "review-status",
                                         "answer-code", "screening-reversal", "directness", "internal-evidence"};

const std::vector<std::string> kLinkFields = {"work_key", "title",  "authors", "year",    "venue",       "url",
                                              "access",   "locator", "finding", "entailment", "limitations",
                                              "directness"};
const std::vector<std::string> kContraryFields = {"work_key", "title", "locator", "finding"};
const std::vector<std::string> kScreeningFields = {"work_key", "title", "stage", "decision", "reason", "claim_reason"};
const std::vector<std::string> kStages = {"title", "abstract", "title_abstract", "full_text", "not_screened"};
const std::vector<std::string> kDecisions = {"include", "exclude", "contrary", "defer"};
const std::vector<std::string> kReviewCodes = {"reviewed", "accepted-as-contrary", "awaiting-re-review", "unreviewed"};
const std::vector<std::string> kAnswerCodes = {"a", "b", "c", "d"};

bool holds(const std::vector<std::string>& list, const std::string& text) {
    return std::find(list.begin(), list.end(), text) != list.end();
}
bool startsWith(const std::string& text, std::string_view start) { return text.compare(0, start.size(), start) == 0; }
bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isClaimId(const std::string& text) {
    return text.size() == 3 && text[0] == 'C' && isDigit(text[1]) && isDigit(text[2]);
}
bool isEmpty(const Json& value) { return value.isNull() || (value.isString() && trim(value.asString()).empty()); }

// ---- what is read ----

// One work listed under a claim: a link of a reason, or a contrary entry of a reason or of the claim itself.
struct Entry {
    std::string claim;
    std::string scope;  // the reason id, or the claim id for the claim's own list
    bool isLink = false;
    Json fields;
    std::string key;
    std::string name;  // "C01-R1 link 3 arxiv:2306.00110"
};
struct Answer {
    std::string claim;
    std::string name;  // "C17-R1 answer 4"
    Json fields;
};
using CsvRow = std::map<std::string, std::string>;  // column -> field
struct ScreeningRow {
    std::string claim;
    std::string name;  // "screening-C04.csv row 17"; the header is row 1
    CsvRow fields;

    std::string text(const std::string& column) const {
        const auto found = fields.find(column);
        return found == fields.end() ? std::string() : trim(found->second);
    }
};
struct Registers {
    std::set<std::string> claims;
    std::vector<Entry> entries;
    std::vector<Answer> answers;
    std::vector<ScreeningRow> screening;
    std::map<std::pair<std::string, std::string>, std::string> matrixDirectness;  // (reason, lower-case key)
};

// Splits a CSV text into rows of fields. A comma, a line break or a doubled quote may stand inside a quoted field.
// False when a quote is never closed.
bool splitCsv(const std::string& text, std::vector<std::vector<std::string>>* table) {
    table->assign(1, std::vector<std::string>(1));
    bool quoted = false;
    const std::size_t start = startsWith(text, "\xEF\xBB\xBF") ? 3 : 0;  // byte order mark
    for (std::size_t i = start; i < text.size(); ++i) {
        const char c = text[i];
        std::string& field = table->back().back();
        if (quoted) {
            if (c != '"') field += c;
            else if (i + 1 < text.size() && text[i + 1] == '"') field += text[++i];
            else quoted = false;
        } else if (c == '"') {
            quoted = true;
        } else if (c == ',') {
            table->back().emplace_back();
        } else if (c == '\n') {
            table->emplace_back(1);
        } else if (c != '\r') {
            field += c;
        }
    }
    return !quoted;
}

// Reads a CSV file whose first row names the columns.
bool readCsvFile(const fs::path& path, std::vector<CsvRow>* rows, std::string* error) {
    const std::string name = utf8(path.filename());
    const auto text = readText(path);
    if (!text) {
        *error = "cannot read " + name;
        return false;
    }
    std::vector<std::vector<std::string>> table;
    if (!splitCsv(*text, &table)) {
        *error = name + ": a quoted field is never closed";
        return false;
    }
    const std::vector<std::string>& header = table.front();
    for (std::size_t r = 1; r < table.size(); ++r) {
        if (table[r].size() == 1 && table[r][0].empty()) continue;  // blank line, also the end of the file
        if (table[r].size() != header.size()) {
            *error = name + " row " + std::to_string(r + 1) + ": " + std::to_string(table[r].size()) +
                     " fields, the header has " + std::to_string(header.size());
            return false;
        }
        CsvRow row;
        for (std::size_t c = 0; c < header.size(); ++c) row[header[c]] = table[r][c];
        rows->push_back(std::move(row));
    }
    return true;
}

void addEntries(const Json& list, const std::string& claim, const std::string& scope, bool isLink, Registers& out) {
    int position = 0;
    for (const auto& fields : list.asArray()) {
        const std::string key = fields["work_key"].asString();
        const std::string name = scope + (isLink ? " link " : " contrary ") + std::to_string(++position) + " " +
                                 (key.empty() ? "(no work key)" : key);
        out.entries.push_back({claim, scope, isLink, fields, key, name});
    }
}

// Every list inside a red-team response holds answers; a plain text in such a list is a lead, not an answer.
void addAnswers(const Json& response, const std::string& claim, const std::string& place, Registers& out) {
    for (const auto& [name, value] : response.asObject()) addAnswers(value, claim, place + " " + name, out);
    int position = 0;
    for (const auto& fields : response.asArray()) {
        ++position;
        if (fields.isObject()) out.answers.push_back({claim, place + " answer " + std::to_string(position), fields});
    }
}

void addClaimRecord(const Json& record, const std::string& claim, Registers& out) {
    for (const auto& reason : record["reasons"].asArray()) {
        const std::string id = reason["id"].asString();
        addEntries(reason["links"], claim, id, true, out);
        addEntries(reason["contrary"], claim, id, false, out);
        addAnswers(reason["redteam_response"], claim, id, out);
    }
    addEntries(record["claim_contrary"], claim, claim, false, out);
    addAnswers(record["redteam_response"], claim, claim, out);
}

bool readMatrix(const fs::path& path, Registers* out, std::string* error) {
    std::vector<CsvRow> rows;
    if (!readCsvFile(path, &rows, error)) return false;
    for (const auto& row : rows) {
        for (const char* column : {"claim", "reason", "work_key", "directness"})
            if (!row.count(column)) {
                *error = std::string("the matrix has no column ") + column;
                return false;
            }
        out->claims.insert(row.at("claim"));
        out->matrixDirectness[{row.at("reason"), asciiLower(row.at("work_key"))}] = row.at("directness");
    }
    return true;
}

bool readRegisters(const Context& ctx, Registers* out, std::string* error) {
    if (!readMatrix(pathOption(ctx, "--matrix", kMatrixPath), out, error)) return false;
    // A claim is known from the matrix, its record or its screening file, so a lost file is noticed.
    const fs::path folder = pathOption(ctx, "--literature-dir", kLiteratureDir);
    std::error_code ec;
    for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = utf8(it->path().filename());
        const std::string claim = startsWith(name, "screening-") ? name.substr(10, 3) : name.substr(0, 3);
        if (isClaimId(claim) && (name == claim + ".json" || name == "screening-" + claim + ".csv"))
            out->claims.insert(claim);
    }
    if (out->claims.empty()) {
        *error = "no claim records";
        return false;
    }
    for (const auto& claim : out->claims) {
        const auto record = readJson(folder / (claim + ".json"), error);
        if (!record) return false;
        addClaimRecord(*record, claim, *out);
        const std::string file = "screening-" + claim + ".csv";
        std::vector<CsvRow> rows;
        if (!readCsvFile(folder / file, &rows, error)) return false;
        for (std::size_t i = 0; i < rows.size(); ++i)
            out->screening.push_back({claim, file + " row " + std::to_string(i + 2), std::move(rows[i])});
    }
    return true;
}

// ---- the rules ----

using RuleClaim = std::pair<std::string, std::string>;
using Breaks = std::map<RuleClaim, std::vector<std::string>>;  // (rule, claim) -> the rows that break it

void missingField(const Registers& r, Breaks& breaks) {
    for (const auto& e : r.entries)
        for (const auto& field : e.isLink ? kLinkFields : kContraryFields)
            if (isEmpty(e.fields[field])) breaks[{"missing-field", e.claim}].push_back(e.name + ": missing " + field);
    for (const auto& row : r.screening) {
        const RuleClaim place{"missing-field", row.claim};
        for (const auto& field : kScreeningFields)
            if (row.text(field).empty()) breaks[place].push_back(row.name + ": no " + field);
        const std::string stage = row.text("stage"), decision = row.text("decision");
        if (!stage.empty() && !holds(kStages, stage))
            breaks[place].push_back(row.name + ": unknown stage \"" + stage + "\"");
        if (!decision.empty() && !holds(kDecisions, decision))
            breaks[place].push_back(row.name + ": unknown decision \"" + decision + "\"");
    }
}

// The first thing wrong with the form of a work key, or an empty text.
std::string keyProblem(const std::string& key) {
    const std::string lower = asciiLower(key);
    if (key.find(' ') != std::string::npos) return "the key contains a space";
    if (startsWith(lower, "doi:10.48550/arxiv")) return "an arXiv DOI; use the arxiv: key";
    if (startsWith(lower, "doi:") && key != lower) return "a DOI key in capital letters";
    if (startsWith(lower, "arxiv:")) {
        std::size_t digits = key.size();
        while (digits > 0 && isDigit(key[digits - 1])) --digits;
        if (digits < key.size() && lower[digits - 1] == 'v') return "an arXiv key with a version";
    }
    return {};
}

void keyForm(const Registers& r, Breaks& breaks) {
    for (const auto& e : r.entries) {
        const std::string problem = keyProblem(e.key);
        if (!problem.empty()) breaks[{"key-form", e.claim}].push_back(e.name + ": " + problem);
    }
}

// Only lower-case letters and digits, so that punctuation and spacing do not hide the same title.
std::string comparableTitle(const std::string& title) {
    std::string out;
    for (const char c : asciiLower(title))
        if ((c >= 'a' && c <= 'z') || isDigit(c)) out += c;
    return out;
}

void twoKeys(const Registers& r, Breaks& breaks) {
    std::map<std::string, std::set<std::string>> keysOfTitle;
    std::map<std::string, std::string> shownTitle;
    for (const auto& e : r.entries) {
        const std::string title = comparableTitle(e.fields["title"].asString());
        if (title.empty() || e.key.empty()) continue;
        keysOfTitle[title].insert(e.key);
        shownTitle.emplace(title, e.fields["title"].asString());
    }
    for (const auto& [title, keys] : keysOfTitle) {
        if (keys.size() < 2) continue;
        std::string row = "\"" + shownTitle[title] + "\":";
        for (const auto& key : keys) row += " " + key;
        breaks[{"two-keys", kAllClaims}].push_back(row);
    }
}

void contraryTwice(const Registers& r, Breaks& breaks) {
    std::map<std::string, std::map<std::string, int>> times;  // "<scope> contrary <key>" per claim
    for (const auto& e : r.entries)
        if (!e.isLink && !e.key.empty()) ++times[e.claim][e.scope + " contrary " + asciiLower(e.key)];
    for (const auto& [claim, works] : times)
        for (const auto& [work, count] : works)
            if (count > 1)
                breaks[{"contrary-twice", claim}].push_back(work + " (" + std::to_string(count) + " times)");
}

void reviewStatus(const Registers& r, Breaks& breaks) {
    for (const auto& e : r.entries) {
        const Json& status = e.fields["review_status"];
        if (status.isNull() || holds(kReviewCodes, status.asString())) continue;
        breaks[{"review-status", e.claim}].push_back(e.name + ": review_status " + status.dump());
    }
}

// The code stands in `answer_type`; older answers without that field have it in `answer`, as research's tool reads it.
void answerCode(const Registers& r, Breaks& breaks) {
    for (const auto& a : r.answers) {
        const std::string code = a.fields["answer_type"].asString();
        if (holds(kAnswerCodes, code) || (code.empty() && holds(kAnswerCodes, a.fields["answer"].asString()))) continue;
        breaks[{"answer-code", a.claim}].push_back(a.name + (code.empty() ? ": no code" : ": code \"" + code + "\""));
    }
}

// A work whose decision for a reason changed is counted once, at the first change without a `supersedes` text.
void screeningReversal(const Registers& r, Breaks& breaks) {
    std::map<std::string, std::string> lastDecision;  // per claim, work and reason
    std::set<std::string> counted;
    for (const auto& row : r.screening) {
        const std::string decision = row.text("decision"), key = asciiLower(row.text("work_key"));
        if (decision.empty() || key.empty()) continue;  // reported as missing-field
        const std::string work = row.claim + "\n" + key + "\n" + row.text("claim_reason");
        const std::string before = lastDecision[work];
        lastDecision[work] = decision;
        if (before.empty() || before == decision) continue;
        if (asciiLower(row.text("supersedes")).find(key) != std::string::npos) continue;
        if (!counted.insert(work).second) continue;
        breaks[{"screening-reversal", row.claim}].push_back(row.name + ": " + row.text("work_key") + " " +
                                                            row.text("claim_reason") + " was " + before + ", now " +
                                                            decision + ", without supersedes");
    }
}

void directness(const Registers& r, Breaks& breaks) {
    for (const auto& e : r.entries) {
        const Json& field = e.fields["directness"];
        if (!e.isLink || isEmpty(field)) continue;
        const std::string value = field.asString();
        if (value != "direct" && value != "indirect") {
            breaks[{"directness", e.claim}].push_back(e.name + ": unknown directness " + field.dump());
            continue;
        }
        const auto inMatrix = r.matrixDirectness.find({e.scope, asciiLower(e.key)});
        if (inMatrix != r.matrixDirectness.end() && inMatrix->second != value)
            breaks[{"directness", e.claim}].push_back(e.name + ": " + value + " in the claim record, " +
                                                      inMatrix->second + " in the matrix");
    }
}

void internalEvidence(const Registers& r, Breaks& breaks) {
    for (const auto& e : r.entries) {
        const std::string key = asciiLower(e.key);
        if (startsWith(key, "midigenesis:") || startsWith(key, "paper x"))
            breaks[{"internal-evidence", e.claim}].push_back(e.name + ": the project's own experiment is not literature");
    }
}

Breaks findBreaks(const Registers& r) {
    Breaks breaks;
    missingField(r, breaks);
    keyForm(r, breaks);
    twoKeys(r, breaks);
    contraryTwice(r, breaks);
    reviewStatus(r, breaks);
    answerCode(r, breaks);
    screeningReversal(r, breaks);
    directness(r, breaks);
    internalEvidence(r, breaks);
    return breaks;
}

// ---- known old breaks ----

using Known = std::map<RuleClaim, std::size_t>;

// Reads one line `rule<TAB>claim<TAB>number`. Returns what is wrong with it, or an empty text.
std::string addKnownLine(const std::string& line, Known* known) {
    const std::size_t tab1 = line.find('\t');
    const std::size_t tab2 = tab1 == std::string::npos ? tab1 : line.find('\t', tab1 + 1);
    if (tab2 == std::string::npos) return "expected rule, claim and number with tabs between them";
    const std::string rule = line.substr(0, tab1), claim = line.substr(tab1 + 1, tab2 - tab1 - 1);
    const std::string number = line.substr(tab2 + 1);
    if (!holds(kRules, rule)) return "unknown rule \"" + rule + "\"";
    if (rule == "missing-field") return "missing-field cannot be a known break";
    if (rule == "two-keys" ? claim != kAllClaims : !isClaimId(claim)) return "unknown claim \"" + claim + "\"";
    if (number.empty() || number.size() > 6 || number[0] == '0' || !std::all_of(number.begin(), number.end(), isDigit))
        return "the number must be 1 or more";
    const bool isNew = known->emplace(RuleClaim{rule, claim}, static_cast<std::size_t>(std::stoul(number))).second;
    return isNew ? std::string() : "rule and claim occur twice";
}

// Without the default table no break is known, which is the strictest case; a table named with --known must exist.
bool readKnown(const Context& ctx, Known* known, std::string* error) {
    const fs::path path = pathOption(ctx, "--known", kKnownPath);
    const std::string name = utf8(path.filename());
    const auto text = readText(path);
    if (!text) {
        *error = "cannot read " + name;
        return optionValue(ctx, "--known").empty();
    }
    int number = 0;
    for (const auto& line : splitLines(*text)) {
        ++number;
        if (trim(line).empty() || line[0] == '#') continue;
        const std::string wrong = addKnownLine(line, known);
        if (wrong.empty()) continue;
        *error = name + " line " + std::to_string(number) + ": " + wrong;
        return false;
    }
    return true;
}

void printCounts(const Breaks& breaks) {
    for (const auto& [place, rows] : breaks)
        if (place.first != "missing-field")
            std::cout << place.first << "\t" << place.second << "\t" << rows.size() << "\n";
}

// Prints a note for every known number that is too high and collects a failure for every one that is exceeded.
void compare(const Breaks& breaks, const Known& known, const std::set<std::string>& claims, Reporter& failures) {
    for (const auto& [place, number] : known) {
        const auto found = breaks.find(place);
        const std::size_t count = found == breaks.end() ? 0 : found->second.size();
        const std::string name = "note: " + place.first + " " + place.second + ": ";
        if (place.second != kAllClaims && !claims.count(place.second))
            std::cout << name << "no such claim record; remove the line in " << kKnownPath << "\n";
        else if (count < number)
            std::cout << name << count << " found, " << number << " known; lower the number in " << kKnownPath << "\n";
    }
    for (const auto& [place, rows] : breaks) {
        const auto found = known.find(place);
        const std::size_t number = found == known.end() ? 0 : found->second;
        if (rows.size() <= number) continue;
        failures.raw("DEFECT " + place.first + " " + place.second + ": " + std::to_string(rows.size()) + " found, " +
                     std::to_string(number) + " known");
        for (const auto& row : rows) failures.raw("  " + row);
    }
}

}  // namespace

int runRegisters(const Context& ctx) {
    Registers registers;
    Known known;
    std::string error;
    if (!readRegisters(ctx, &registers, &error) || !readKnown(ctx, &known, &error)) {
        std::cout << "research registers: " << error << "\n";
        return kExitError;
    }
    const Breaks breaks = findBreaks(registers);
    if (std::find(ctx.args.begin(), ctx.args.end(), "--print-counts") != ctx.args.end()) {
        printCounts(breaks);
        return kExitOk;
    }
    Reporter failures;
    compare(breaks, known, registers.claims, failures);
    if (failures.count() > 0) return failures.finish();

    std::cout << "research registers: OK, " << registers.claims.size() << " claim records, "
              << registers.screening.size() << " screening rows; known old breaks: ";
    std::string totals;
    for (const auto& rule : kRules) {
        std::size_t total = 0;
        for (const auto& [place, rows] : breaks)
            if (place.first == rule) total += rows.size();
        if (total > 0) totals += (totals.empty() ? "" : ", ") + rule + " " + std::to_string(total);
    }
    std::cout << (totals.empty() ? "none" : totals) << "\n";
    return kExitOk;
}

// ---- planted cases ----

namespace {

const std::string kC01 = std::string(kLiteratureDir) + "/C01.json";
const std::string kC02 = std::string(kLiteratureDir) + "/C02.json";
const std::string kScreening01 = std::string(kLiteratureDir) + "/screening-C01.csv";
const std::string kScreening02 = std::string(kLiteratureDir) + "/screening-C02.csv";

// Two good claim records, their screening files and the matrix. The matrix has its keys in lower case and lacks the
// link of C02; the first screening file has a field with a comma, quotes and a line break; a work is contrary in two
// reasons; a reversal of C02 names the row it supersedes.
std::map<std::string, std::string> goodFiles() {
    std::map<std::string, std::string> files;
    files[kC01] = R"({"reasons": [
      {"id": "C01-R1",
       "links": [{"work_key": "openalex:W7", "title": "Seven Songs", "authors": "A", "year": 2020, "venue": "V",
                  "url": "u", "access": "full_text", "locator": "p. 1", "finding": "f", "entailment": "e",
                  "limitations": "l", "directness": "direct", "review_status": "reviewed"}],
       "contrary": [{"work_key": "doi:10.1/b", "title": "Against", "locator": "p. 2", "finding": "f"}],
       "redteam_response": [{"finding": "x", "answer_type": "a"}]},
      {"id": "C01-R2", "links": [],
       "contrary": [{"work_key": "doi:10.1/b", "title": "Against!", "locator": "p. 3", "finding": "f"}]}],
      "claim_contrary": [{"work_key": "arxiv:2401.00001", "title": "Third", "locator": "p. 4", "finding": "f"}],
      "redteam_response": {"source": "s", "round5": [{"finding": "y", "answer": "b"}], "unread_leads": ["Z 1999"]}})";
    files[kC02] = R"({"reasons": [{"id": "C02-R1",
       "links": [{"work_key": "acl:2024.x-1", "title": "Second", "authors": "B", "year": "2024", "venue": "V",
                  "url": "u", "access": "abstract", "locator": "p. 1", "finding": "f", "entailment": "e",
                  "limitations": "l", "directness": "indirect"}]}]})";
    files[kScreening01] =
        "work_key,title,year,stage,decision,reason,claim_reason\r\n"
        "openalex:W7,Seven Songs,2020,title,include,\"fits, \"\"well\"\"\nand is open\",C01-R1\r\n"
        "openalex:W7,Seven Songs,2020,full_text,include,read,C01-R1\r\n"
        "doi:10.1/b,Against,,full_text,contrary,read,C01-R1\r\n";
    files[kScreening02] =
        "work_key,title,year,stage,decision,reason,claim_reason,supersedes\n"
        "acl:2024.x-1,Second,2024,title,exclude,off topic,C02-R1,\n"
        "acl:2024.x-1,Second,2024,full_text,include,read again,C02-R1,ACL:2024.x-1 title exclude\n";
    files[kMatrixPath] = "claim,reason,work_key,directness\nC01,C01-R1,openalex:w7,direct\n";
    return files;
}

// One planted change: in `file`, the first `from` becomes `to`.
struct Change {
    std::string file;
    std::string from;
    std::string to;
};

void plant(const TempTree& tree, const std::vector<Change>& changes) {
    auto files = goodFiles();
    for (const auto& change : changes) {
        std::string& text = files[change.file];
        const std::size_t at = text.find(change.from);
        if (at == std::string::npos) text = "planted change not found: " + change.from;
        else text.replace(at, change.from.size(), change.to);
    }
    for (const auto& [file, text] : files) tree.write(file, text);
}

const std::vector<std::string> kArgs = {"--part", "registers"};
const std::string kOk = "research registers: OK, 2 claim records, 5 screening rows; known old breaks: ";

void plantBrokenRows(Cases& cases) {
    const std::string link = "C01-R1 link 1 openalex:W7: ";
    const std::string fourth = "screening-C01.csv row 4: ";
    const std::string second = "acl:2024.x-1";  // the key of the one link of C02
    // One broken row per case.
    struct Planted {
        const char* name;
        Change change;
        std::string place;
        std::string row;
    };
    const std::vector<Planted> planted = {
        {"link-locator", {kC01, "\"locator\": \"p. 1\", ", ""}, "missing-field C01", link + "missing locator"},
        {"link-key", {kC01, "\"work_key\": \"openalex:W7\", ", ""}, "missing-field C01",
         "C01-R1 link 1 (no work key): missing work_key"},
        {"contrary-finding", {kC01, "\"locator\": \"p. 2\", \"finding\": \"f\"", "\"locator\": \"p. 2\""},
         "missing-field C01", "C01-R1 contrary 1 doi:10.1/b: missing finding"},
        {"no-decision", {kScreening01, "full_text,contrary", "full_text,"}, "missing-field C01", fourth + "no decision"},
        {"decision", {kScreening01, "full_text,contrary", "full_text,maybe"}, "missing-field C01",
         fourth + "unknown decision \"maybe\""},
        {"stage", {kScreening01, "full_text,contrary", "skimmed,contrary"}, "missing-field C01",
         fourth + "unknown stage \"skimmed\""},
        {"doi-capital", {kC02, second, "doi:10.1/B"}, "key-form C02",
         "C02-R1 link 1 doi:10.1/B: a DOI key in capital letters"},
        {"key-space", {kC02, second, "acl: 1"}, "key-form C02", "C02-R1 link 1 acl: 1: the key contains a space"},
        {"arxiv-version", {kC02, second, "arxiv:2401.00002v3"}, "key-form C02",
         "C02-R1 link 1 arxiv:2401.00002v3: an arXiv key with a version"},
        {"arxiv-doi", {kC02, second, "doi:10.48550/arxiv.2401.00002"}, "key-form C02",
         "C02-R1 link 1 doi:10.48550/arxiv.2401.00002: an arXiv DOI; use the arxiv: key"},
        {"two-keys", {kC02, "\"Second\"", "\"SEVEN songs.\""}, "two-keys all",
         "\"Seven Songs\": acl:2024.x-1 openalex:W7"},
        {"twice-in-reason",
         {kC01, "\"contrary\": [",
          "\"contrary\": [{\"work_key\": \"doi:10.1/b\", \"title\": \"Against\", \"locator\": \"p\", \"finding\": \"f\"}, "},
         "contrary-twice C01", "C01-R1 contrary doi:10.1/b (2 times)"},
        {"twice-in-claim",
         {kC01, "\"claim_contrary\": [",
          "\"claim_contrary\": [{\"work_key\": \"arxiv:2401.00001\", \"title\": \"Third\", \"locator\": \"p\", "
          "\"finding\": \"f\"}, "},
         "contrary-twice C01", "C01 contrary arxiv:2401.00001 (2 times)"},
        {"review-status", {kC01, "\"reviewed\"", "\"reviewed (by C)\""}, "review-status C01",
         link + "review_status \"reviewed (by C)\""},
        {"answer-two-codes", {kC01, "\"answer_type\": \"a\"", "\"answer_type\": \"a+b\""}, "answer-code C01",
         "C01-R1 answer 1: code \"a+b\""},
        {"answer-no-code", {kC01, "\"answer\": \"b\"", "\"answer\": \"We agree.\""}, "answer-code C01",
         "C01 round5 answer 1: no code"},
        {"reversal", {kScreening01, "full_text,include", "full_text,exclude"}, "screening-reversal C01",
         "screening-C01.csv row 3: openalex:W7 C01-R1 was include, now exclude, without supersedes"},
        {"reversal-other-work", {kScreening02, "ACL:2024.x-1", "acl:2024.x-9"}, "screening-reversal C02",
         "screening-C02.csv row 3: acl:2024.x-1 C02-R1 was exclude, now include, without supersedes"},
        {"directness-word", {kC02, "\"indirect\"", "\"partly\""}, "directness C02",
         "C02-R1 link 1 acl:2024.x-1: unknown directness \"partly\""},
        {"directness-matrix", {kMatrixPath, "openalex:w7,direct", "openalex:w7,indirect"}, "directness C01",
         link + "direct in the claim record, indirect in the matrix"},
        {"own-experiment", {kC02, second, "midigenesis:x7"}, "internal-evidence C02",
         "C02-R1 link 1 midigenesis:x7: the project's own experiment is not literature"},
    };
    for (const auto& p : planted) {
        TempTree tree("research_registers");
        plant(tree, {p.change});
        expectOutput(cases, std::string("registers/") + p.name, tree, kArgs, kExitDefects,
                     {"DEFECT " + p.place + ": 1 found, 0 known", "  " + p.row});
    }
    {
        TempTree tree("research_registers");
        plant(tree, {{kC02, second, "paper X7"}});
        expectOutput(cases, "registers/own-experiment-in-words", tree, kArgs, kExitDefects,
                     {"DEFECT internal-evidence C02: 1 found, 0 known",
                      "  C02-R1 link 1 paper X7: the project's own experiment is not literature",
                      "DEFECT key-form C02: 1 found, 0 known", "  C02-R1 link 1 paper X7: the key contains a space"});
    }
}

void plantKnownBreaks(Cases& cases) {
    const std::string table = "tests/repo_check/research_registers_known.tsv";
    const Change first{kC01, "\"reviewed\"", "\"old\""};
    const Change second{kC01, "\"title\": \"Against\",", "\"title\": \"Against\", \"review_status\": \"old\","};
    const Change third{kC01, "\"title\": \"Third\",", "\"title\": \"Third\", \"review_status\": \"old\","};
    TempTree tree("research_registers");
    tree.write(table, "# rule, claim, number\nreview-status\tC01\t2\n");

    plant(tree, {first, second});
    expectOutput(cases, "registers/known-same", tree, kArgs, kExitOk, {kOk + "review-status 2"});
    expectOutput(cases, "registers/print-counts", tree, {"--part", "registers", "--print-counts"}, kExitOk,
                 {"review-status\tC01\t2"});
    plant(tree, {first, second, third});
    expectOutput(cases, "registers/known-one-more", tree, kArgs, kExitDefects,
                 {"DEFECT review-status C01: 3 found, 2 known", "  C01-R1 link 1 openalex:W7: review_status \"old\"",
                  "  C01-R1 contrary 1 doi:10.1/b: review_status \"old\"",
                  "  C01 contrary 1 arxiv:2401.00001: review_status \"old\""});
    plant(tree, {first});
    expectOutput(cases, "registers/known-one-repaired", tree, kArgs, kExitOk,
                 {"note: review-status C01: 1 found, 2 known; lower the number in " + table, kOk + "review-status 1"});
    plant(tree, {});
    tree.write(table, "key-form\tC77\t1\n");
    expectOutput(cases, "registers/known-no-claim", tree, kArgs, kExitOk,
                 {"note: key-form C77: no such claim record; remove the line in " + table, kOk + "none"});

    const std::vector<std::pair<std::string, std::string>> badLines = {
        {"missing-field\tC01\t1", "missing-field cannot be a known break"},
        {"review-status C01 2", "expected rule, claim and number with tabs between them"},
        {"review\tC01\t2", "unknown rule \"review\""},
        {"two-keys\tC01\t2", "unknown claim \"C01\""},
        {"key-form\tall\t2", "unknown claim \"all\""},
        {"key-form\tC01\t0", "the number must be 1 or more"},
        {"key-form\tC01\tten", "the number must be 1 or more"},
    };
    for (const auto& [line, why] : badLines) {
        tree.write(table, "# comment\n" + line + "\n");
        expectOutput(cases, "registers/known-bad-line/" + why, tree, kArgs, kExitError,
                     {"research registers: research_registers_known.tsv line 2: " + why});
    }
    tree.write(table, "key-form\tC01\t1\nkey-form\tC01\t2\n");
    expectOutput(cases, "registers/known-twice", tree, kArgs, kExitError,
                 {"research registers: research_registers_known.tsv line 2: rule and claim occur twice"});
    expectOutput(cases, "registers/known-missing", tree, {"--part", "registers", "--known", "none.tsv"}, kExitError,
                 {"research registers: cannot read none.tsv"});
}

void plantUnreadableFiles(Cases& cases) {
    const auto without = [&](const std::string& name, const std::string& file, const std::string& start) {
        TempTree tree("research_registers");
        plant(tree, {});
        tree.remove(file);
        expectUnreadable(cases, "registers/" + name, tree, kArgs, "research registers: " + start);
    };
    without("no-matrix", kMatrixPath, "cannot read claim-evidence-matrix.csv");
    without("no-screening-file", kScreening02, "cannot read screening-C02.csv");
    without("no-claim-record", kC02, "cannot read ");
    {
        TempTree tree("research_registers");
        plant(tree, {{kScreening01, "\"fits, \"\"well\"\"\nand is open\"", "\"fits"}});
        expectOutput(cases, "registers/open-quote", tree, kArgs, kExitError,
                     {"research registers: screening-C01.csv: a quoted field is never closed"});
        plant(tree, {{kScreening01, "full_text,contrary", "full_text,for,contrary"}});
        expectOutput(cases, "registers/extra-field", tree, kArgs, kExitError,
                     {"research registers: screening-C01.csv row 4: 8 fields, the header has 7"});
    }
}

}  // namespace

void selfTestRegisters(Cases& cases, const Context&) {
    {
        TempTree tree("research_registers");
        plant(tree, {});
        expectOutput(cases, "registers/good", tree, kArgs, kExitOk, {kOk + "none"});
        tree.write("moved/claim-evidence-matrix.csv", goodFiles()[kMatrixPath]);
        tree.remove(kMatrixPath);
        expectOutput(cases, "registers/moved-matrix", tree,
                     {"--part", "registers", "--matrix", "moved/claim-evidence-matrix.csv"}, kExitOk, {kOk + "none"});
    }
    plantBrokenRows(cases);
    plantKnownBreaks(cases);
    plantUnreadableFiles(cases);
}

}  // namespace mg::repo_check::research
