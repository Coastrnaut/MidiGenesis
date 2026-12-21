// MG-2084: the sealed/paid guard (see status_guard.h).
#include "status_guard.h"

#include "canonjson.h"
#include "cli.h"
#include "files.h"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <system_error>

namespace mgevidence::guard {

namespace fs = std::filesystem;

namespace {

[[noreturn]] void malformed(const std::string& message) {
    throw EvidenceError(kExitIo, "evidence.io.status_records", "status records: " + message);
}

std::string listOf(const std::vector<std::string>& ids) {
    std::string s = "[";
    for (std::size_t i = 0; i < ids.size(); ++i) s += (i ? ", " : "") + ids[i];
    return s + "]";
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool wordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }

bool endsWithText(const std::string& s, const std::string& tail) {
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

// Where a lower-case text holds a lower-case id as a whole word.
std::vector<std::size_t> wordPlaces(const std::string& text, const std::string& id) {
    std::vector<std::size_t> out;
    for (std::size_t p = text.find(id); p != std::string::npos; p = text.find(id, p + 1)) {
        const std::size_t end = p + id.size();
        if ((p == 0 || !wordChar(text[p - 1])) && (end == text.size() || !wordChar(text[end]))) out.push_back(p);
    }
    return out;
}

}  // namespace

StatusRecords loadStatusRecords(const fs::path& root, const std::optional<fs::path>& named) {
    std::error_code ec;
    const fs::path file = named ? *named : root / pathFromUtf8(kStatusRecordsFile);
    if (!named && !fs::is_regular_file(file, ec)) return {};
    const auto raw = fs::is_regular_file(file, ec) ? readBytes(file) : std::nullopt;
    if (!raw) malformed("cannot read " + pathToUtf8(file.filename()));
    const auto doc = parseJson(*raw);
    if (!doc || !doc->isObject() || !doc->contains("entries") || !(*doc)["entries"].isArray())
        malformed(pathToUtf8(file.filename()) + " is not a JSON object with an entries list");
    StatusRecords out;
    std::map<std::string, std::string> seen;  // id -> the record's compact form, to find conflicting duplicates
    for (const auto& e : (*doc)["entries"].asArray()) {
        if (!e.isObject() || !e["id"].isString() || e["id"].asString().empty()) malformed("an entry has no string id");
        const std::string id = e["id"].asString();
        const std::string compact = dumps(e, Form::Compact);
        if (const auto it = seen.find(id); it != seen.end()) {
            if (it->second != compact) malformed("two different records for " + id);
            continue;
        }
        seen[id] = compact;
        StatusRecord r;
        r.sealed = e["status"].isString() && e["status"].asString() == "not_run" && e["reason"].isString() &&
                   e["reason"].asString() == "holdout_sealed";
        if (e.contains("provider_spend_usd") && !e["provider_spend_usd"].isNull()) {
            if (!e["provider_spend_usd"].isNumber()) malformed(id + ": provider_spend_usd is not a number");
            r.paid = e["provider_spend_usd"].asDouble() > 0.0;
        }
        out[id] = r;
    }
    return out;
}

// One list file, checked; any defect refuses the run.
static std::set<std::string> readSealedList(const fs::path& file) {
    std::error_code ec;
    const std::string name = pathToUtf8(file.filename());
    auto refuse = [&](const std::string& why) -> void {
        throw EvidenceError(kExitRefused, "evidence.refused.sealed_list",
                            "refused: sealed list " + name + " " + why + "; a guarded run needs it (fails closed)");
    };
    const auto raw = fs::is_regular_file(file, ec) ? readBytes(file) : std::nullopt;
    if (!raw) refuse("is missing or unreadable");
    const auto doc = parseJson(*raw);
    if (!doc || !doc->isObject()) refuse("is not a JSON object");
    if (!(*doc)["schema"].isString() || (*doc)["schema"].asString() != kSealedListSchema)
        refuse(std::string("does not carry schema ") + kSealedListSchema);
    if (!(*doc)["reason"].isString() || (*doc)["reason"].asString() != "holdout_sealed")
        refuse("does not carry reason holdout_sealed");
    if (!(*doc)["ids"].isArray()) refuse("has no ids list");
    std::set<std::string> ids;
    for (const auto& v : (*doc)["ids"].asArray()) {
        if (!v.isString() || v.asString().empty()) refuse("has an id that is not a non-empty string");
        ids.insert(v.asString());
    }
    return ids;
}

std::set<std::string> loadSealedList(const fs::path& root, const std::optional<fs::path>& named) {
    std::set<std::string> ids(std::begin(kAlwaysSealed), std::end(kAlwaysSealed));
    std::error_code ec;
    const fs::path standard = root / pathFromUtf8(kSealedListFile);
    // The list under the root always counts. It may be absent only when another list is named (a clean-room archive of an
    // older revision has none); a broken one refuses.
    if (!named || fs::exists(standard, ec)) ids.merge(readSealedList(standard));
    if (named) ids.merge(readSealedList(*named));
    return ids;
}

StatusRecords loadGuardInputs(const fs::path& root, const std::optional<fs::path>& namedRecords,
                              const std::optional<fs::path>& namedSealedList) {
    const std::set<std::string> sealed = loadSealedList(root, namedSealedList);
    StatusRecords records = loadStatusRecords(root, namedRecords);
    for (const auto& id : sealed) records[id].sealed = true;
    return records;
}

void refuseSealedOrPaid(const StatusRecords& records, const std::vector<std::string>& ids, const std::string& what) {
    std::vector<std::string> sealed, paid;
    for (const auto& id : ids) {
        const auto it = records.find(id);
        if (it == records.end()) continue;
        if (it->second.sealed) sealed.push_back(id);
        if (it->second.paid) paid.push_back(id);
    }
    if (sealed.empty() && paid.empty()) return;
    const std::string message = "refused: " + what + " holds sealed entries " + listOf(sealed) + " and paid entries " +
                                listOf(paid) + "; unsealing is an owner decision";
    throw EvidenceError(kExitRefused, sealed.empty() ? "evidence.refused.paid" : "evidence.refused.sealed", message);
}

std::map<std::string, Skip> skipsOfFullSet(const StatusRecords& records,
                                           const std::vector<std::pair<std::string, std::vector<std::string>>>& order) {
    std::map<std::string, Skip> skips;
    for (const auto& [id, dependencies] : order) {
        const auto it = records.find(id);
        if (it != records.end() && (it->second.sealed || it->second.paid)) {
            skips[id].reason = it->second.sealed ? "holdout_sealed" : "paid_run_of_record";
            continue;
        }
        Skip s;
        for (const auto& d : dependencies) {
            if (!skips.count(d)) continue;
            s.reason += (s.dependencies.empty() ? "depends on skipped " : ", ") + d;
            s.dependencies.push_back(d);
        }
        if (!s.dependencies.empty()) skips[id] = s;
    }
    return skips;
}

std::vector<std::string> sealedIds(const StatusRecords& records) {
    std::vector<std::string> out;
    for (const auto& [id, r] : records)
        if (r.sealed) out.push_back(id);
    return out;
}

void refuseSealed(const std::vector<std::string>& found, const std::string& what) {
    if (found.empty()) return;
    throw EvidenceError(kExitRefused, "evidence.refused.sealed",
                        "refused: " + what + " " + listOf(found) + "; unsealing is an owner decision");
}

bool holdsId(const std::string& text, const std::string& id) { return !wordPlaces(lower(text), lower(id)).empty(); }

bool pointsToEntryCode(const std::string& text, const std::string& id) {
    // every slash form becomes one "/": \, \\ (escaped in a string) and //
    std::string t;
    for (char c : lower(text)) {
        if (c == '\\') c = '/';
        if (c != '/' || t.empty() || t.back() != '/') t.push_back(c);
    }
    const std::string word = lower(id);
    for (const std::size_t p : wordPlaces(t, word)) {
        const std::string before = t.substr(0, p);
        const char next = p + word.size() < t.size() ? t[p + word.size()] : '\0';
        const bool wholeName = next != '-' && next != '_';  // experiments/e43-compare is another folder
        if (wholeName && (endsWithText(before, "experiments/") || endsWithText(before, "experiments.") ||
                          endsWithText(before, "import ")))
            return true;
        if (next == '.' && endsWithText(before, "entries/")) return true;
        if (t.compare(p + word.size(), 9, "/analysis") == 0) return true;
    }
    return false;
}

bool preregNamesEntry(const std::string& name, const std::string& preregMd, const std::string& runPy, const std::string& id) {
    if (holdsId(name, id)) return true;
    const std::string md = lower(preregMd), word = lower(id);
    for (std::size_t start = 0; start < md.size();) {
        const std::size_t nl = std::min(md.find('\n', start), md.size());
        const std::string line = md.substr(start, nl - start);
        start = nl + 1;
        const std::size_t text = line.find_first_not_of("#");
        if (text != 0 && text != std::string::npos) {  // a heading: the title anywhere, a lower one only at its start
            const std::string heading = line.substr(line.find_first_not_of(' ', text) == std::string::npos
                                                        ? line.size() : line.find_first_not_of(' ', text));
            const auto places = wordPlaces(heading, word);
            if (!places.empty() && (text == 1 || places.front() == 0)) return true;
        }
        const std::size_t field = line.find("**entry");  // "- **Entry**: E43"
        if (field != std::string::npos && line.find_first_not_of("-* \t") == field + 2 && holdsId(line, word)) return true;
    }
    const std::string run = lower(runPy);
    for (const std::size_t p : wordPlaces(run, word)) {
        const char prev = p > 0 ? run[p - 1] : '\0';
        const char next = p + word.size() < run.size() ? run[p + word.size()] : '\0';
        if ((prev == '"' || prev == '\'') && next == prev) return true;
        const std::string before = run.substr(0, p);
        if (endsWithText(before, "--entry=") || endsWithText(before, "--entry ")) return true;
    }
    return false;
}

}  // namespace mgevidence::guard
