// MG-2084: the sealed/paid guard (see status_guard.h).
#include "status_guard.h"

#include "canonjson.h"
#include "cli.h"
#include "files.h"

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

}  // namespace mgevidence::guard
