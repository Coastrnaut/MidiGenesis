// MG-1147 G7 receipt rows (see include/midigenesis/orchestration/gen_receipts.h). No Qt.
#include "midigenesis/orchestration/gen_receipts.h"

#include <fstream>
#include <map>
#include <sstream>

namespace mg::orch {

Json receiptToJson(const GenReceipt& r) {
    Json j = Json::object();
    j["kind"] = "gen_receipt";
    j["order"] = r.order;
    j["cell"] = r.cell;
    j["window"] = r.window;
    j["attempt"] = r.attempt;
    j["request_index"] = r.requestIndex;
    j["tool"] = r.tool;
    j["call_id"] = r.callId;
    j["schema_sha256"] = r.schemaSha256;
    j["handler_digest"] = r.handlerDigest;
    j["seed"] = r.seed;
    j["snapshot_sha256"] = r.snapshotSha256;
    j["args"] = r.argsJson;
    j["args_sha256"] = r.argsSha256;
    j["outcome"] = r.outcome;
    if (r.outcome == "refused") j["refusal_code"] = r.refusalCode;
    else {
        j["output_sha256"] = r.outputSha256;
        j["output_bytes"] = r.outputBytes;
        j["output_kept"] = r.outputKept;
    }
    return j;
}

Result<GenReceipt> receiptFromJson(const Json& j) {
    using R = Result<GenReceipt>;
    auto bad = [](const std::string& why) { return R::fail("gen.receipt_invalid", "receipt row: " + why); };
    if (!j.isObject() || j["kind"].asString() != "gen_receipt") return bad("not a gen_receipt row");
    for (const char* k : {"cell", "window", "tool", "call_id", "schema_sha256", "handler_digest", "snapshot_sha256", "args", "args_sha256", "outcome"})
        if (!j[k].isString()) return bad(std::string("missing ") + k);
    for (const char* k : {"order", "attempt", "request_index", "seed"})
        if (!j[k].isInt()) return bad(std::string("missing ") + k);
    GenReceipt r;
    r.order = static_cast<int>(j["order"].asInt());
    r.cell = j["cell"].asString();
    r.window = j["window"].asString();
    r.attempt = static_cast<int>(j["attempt"].asInt());
    r.requestIndex = static_cast<int>(j["request_index"].asInt());
    r.tool = j["tool"].asString();
    r.callId = j["call_id"].asString();
    r.schemaSha256 = j["schema_sha256"].asString();
    r.handlerDigest = j["handler_digest"].asString();
    r.seed = static_cast<std::uint64_t>(j["seed"].asInt());
    r.snapshotSha256 = j["snapshot_sha256"].asString();
    r.argsJson = j["args"].asString();
    r.argsSha256 = j["args_sha256"].asString();
    r.outcome = j["outcome"].asString();
    if (r.outcome == "refused") {
        if (!j["refusal_code"].isString() || !j["output_sha256"].isNull()) return bad("a refused row has a code and no output hash");
        r.refusalCode = j["refusal_code"].asString();
    } else if (r.outcome == "delivered") {
        if (!j["output_sha256"].isString() || !j["refusal_code"].isNull()) return bad("a delivered row has an output hash and no code");
        r.outputSha256 = j["output_sha256"].asString();
        r.outputBytes = j["output_bytes"].asInt();
        r.outputKept = j["output_kept"].asString();
    } else {
        return bad("outcome must be delivered or refused");
    }
    return r;
}

Status appendReceipt(const std::filesystem::path& log, const GenReceipt& r) {
    std::ofstream f(log, std::ios::binary | std::ios::app);
    if (!f) return Status::fail("gen.receipt_log_unwritable", "cannot open the tool-result log");
    f << receiptToJson(r).dump() << '\n';
    f.flush();
    if (!f) return Status::fail("gen.receipt_log_unwritable", "cannot write the tool-result log");
    return okStatus();
}

Result<std::vector<GenReceipt>> readReceipts(const std::filesystem::path& log) {
    using R = Result<std::vector<GenReceipt>>;
    std::ifstream f(log, std::ios::binary);
    if (!f) return R::fail("gen.receipt_log_unreadable", "the tool-result log cannot be read");
    std::vector<GenReceipt> out;
    std::string line;
    int n = 0;
    while (std::getline(f, line)) {
        ++n;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        auto j = Json::parse(line);
        if (!j.ok()) return R::fail("gen.receipt_log_unreadable", "line " + std::to_string(n) + " is not JSON");
        if (j.value()["kind"].asString() != "gen_receipt") continue;
        auto r = receiptFromJson(j.value());
        if (!r.ok()) return R::fail("gen.receipt_log_unreadable", "line " + std::to_string(n) + ": " + r.error().message);
        out.push_back(r.value());
    }
    return out;
}

std::optional<std::string> checkReceiptCounts(const std::vector<GenReceipt>& rows, const std::vector<std::pair<std::string, int>>& windowToolCalls) {
    std::map<std::string, int> count;
    for (const auto& r : rows) ++count[r.window];
    for (const auto& [window, calls] : windowToolCalls)
        if (count[window] != calls)
            return "gen.receipt_count: window " + window + " has " + std::to_string(count[window]) + " receipts for " + std::to_string(calls) +
                   " tool calls";
    return std::nullopt;
}

}  // namespace mg::orch
