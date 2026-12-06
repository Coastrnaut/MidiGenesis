// Decision log and promotion guard (MG-762, R6-093). See include/midigenesis/orchestration/autonomy_log.h.
#include "midigenesis/orchestration/autonomy_log.h"

#include <algorithm>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/transaction.h"

namespace mg::orch {

namespace {

const std::string kZeroHash(64, '0');

// The step JSON with check results reduced to id, family, satisfied and distance (no detail text, no seam table).
Json reducedStep(const LoopStep& s) {
    Json j = s.toJson();
    if (!s.evaluation.isObject()) return j;
    JsonObject e;
    for (const auto& [k, v] : s.evaluation.asObject()) {
        if (k == "checks" || k == "seams") continue;
        e[k] = v;
    }
    JsonArray checks;
    for (const auto& c : s.evaluation["checks"].asArray())
        checks.push_back(Json(JsonObject{{"id", c["id"]}, {"family", c["family"]}, {"satisfied", c["satisfied"]}, {"distance", c["distance"]}}));
    e["checks"] = Json(std::move(checks));
    j["evaluation"] = Json(std::move(e));
    return j;
}

}  // namespace

Json DecisionRecord::body() const {
    JsonObject o;
    o["schema"] = Json(kDecisionSchema);
    o["run"] = Json(run);
    o["seq"] = Json(seq);
    o["step"] = step;
    o["provider"] = Json(provider);
    o["budget"] = budget;
    if (!workspaceRevision.empty()) o["workspace_revision"] = Json(workspaceRevision);
    o["prev"] = Json(prev);
    return Json(std::move(o));
}

std::string DecisionRecord::computeHash() const { return sha256Hex(body().dump()); }

Json DecisionRecord::toJson() const {
    Json j = body();
    j["hash"] = Json(hash);
    return j;
}

Result<DecisionRecord> decisionRecordFromJson(const Json& j) {
    if (!j.isObject() || j["schema"].asString() != kDecisionSchema || !j["run"].isInt() || !j["seq"].isInt() || !j["step"].isObject() ||
        !j["prev"].isString() || !j["hash"].isString())
        return Result<DecisionRecord>::fail("orch.auto.log.parse", "not an mg.auto.decision/1 record");
    DecisionRecord r;
    r.run = static_cast<int>(j["run"].asInt());
    r.seq = static_cast<int>(j["seq"].asInt());
    r.step = j["step"];
    r.provider = j["provider"].asString();
    r.budget = j["budget"];
    r.workspaceRevision = j["workspace_revision"].asString();
    r.prev = j["prev"].asString();
    r.hash = j["hash"].asString();
    return r;
}

DecisionLog::DecisionLog(ws::WorkspaceStore& store, ws::IdGenerator& ids, Clock clock) : store_(&store), ids_(&ids), clock_(std::move(clock)) {}

Result<std::vector<DecisionRecord>> DecisionLog::read(const ws::SessionId& session) {
    auto reader = store_->read();
    if (!reader.ok()) return reader.error();
    auto events = reader.value()->eventsFor(session.str());
    if (!events.ok()) return events.error();
    std::vector<DecisionRecord> out;
    for (const auto& e : events.value()) {
        if (e.kind != kDecisionEventKind) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok()) return Result<std::vector<DecisionRecord>>::fail("orch.auto.log.parse", "a decision record is not JSON");
        auto r = decisionRecordFromJson(j.value());
        if (!r.ok()) return r.error();
        out.push_back(std::move(r).take());
    }
    std::stable_sort(out.begin(), out.end(), [](const DecisionRecord& a, const DecisionRecord& b) { return a.seq < b.seq; });
    return out;
}

Result<int> DecisionLog::beginRun(const ws::SessionId& session) {
    auto records = read(session);
    if (!records.ok()) return records.error();
    session_ = session.str();
    int run = 0;
    for (const auto& r : records.value()) run = std::max(run, r.run);
    nextSeq_ = records.value().empty() ? 0 : records.value().back().seq + 1;
    lastHash_ = records.value().empty() ? kZeroHash : records.value().back().hash;
    return run + 1;
}

Status DecisionLog::append(const ws::SessionId& session, int run, const LoopStep& step, std::string provider, Json budget,
                           std::string workspaceRevision) {
    if (session_ != session.str()) return Status::fail("orch.auto.log.not_begun", "beginRun was not called for this session");
    DecisionRecord r;
    r.run = run;
    r.seq = nextSeq_;
    r.step = reducedStep(step);
    r.provider = std::move(provider);
    r.budget = std::move(budget);
    r.workspaceRevision = std::move(workspaceRevision);
    r.prev = lastHash_;
    r.hash = r.computeHash();
    const std::string payload = r.toJson().dump();
    if (payload.size() > kMaxDecisionBytes)
        return Status::fail("orch.auto.log.too_large", "a decision record is " + std::to_string(payload.size()) + " bytes (at most 16384)");
    auto id = ids_->next<ws::IdKind::Event>();
    if (!id.ok()) return id.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{id.value(), kDecisionEventKind, session.str(), payload, clock_()}); !s.ok()) return s;
    if (auto s = tx.value()->commit(); !s.ok()) return s;
    ++nextSeq_;
    lastHash_ = r.hash;
    return okStatus();
}

ChainCheck verifyDecisionChain(const std::vector<DecisionRecord>& records) {
    ChainCheck c;
    std::string prev = kZeroHash;
    for (std::size_t k = 0; k < records.size(); ++k) {
        const DecisionRecord& r = records[k];
        std::string why;
        if (r.seq != static_cast<int>(k)) why = "sequence gap or reorder";
        else if (r.prev != prev) why = "previous hash does not match";
        else if (r.computeHash() != r.hash) why = "record hash does not match its content";
        if (!why.empty()) {
            c.intact = false;
            c.firstBad = static_cast<int>(k);
            c.reason = why;
            return c;
        }
        prev = r.hash;
        ++c.checked;
    }
    return c;
}

std::vector<std::string> replayStaged(const std::vector<DecisionRecord>& records, int run) {
    std::vector<std::string> out;
    for (const auto& r : records)
        if (r.run == run && r.step["kind"].asString() == "stage") out.push_back(r.step["revision_out"].asString());
    return out;
}

Result<ChainCheck> checkReplay(ws::WorkspaceService& song, std::string_view branch, const std::vector<DecisionRecord>& records, int run) {
    auto hist = song.history(branch, 1000);
    if (!hist.ok()) return hist.error();
    std::vector<std::string> order;  // oldest first
    for (const auto& h : hist.value()) order.push_back(h.record.id.str());
    if (!hist.value().empty() && hist.value().front().record.sequence > hist.value().back().record.sequence) std::reverse(order.begin(), order.end());
    ChainCheck c;
    std::size_t from = 0;
    const DecisionRecord* lastStage = nullptr;
    for (const auto& r : records) {
        if (r.run != run || r.step["kind"].asString() != "stage") continue;
        auto fail = [&](std::string why) {
            c.intact = false;
            c.firstBad = r.seq;
            c.reason = std::move(why);
            return c;
        };
        auto at = std::find(order.begin() + static_cast<std::ptrdiff_t>(std::min(from, order.size())), order.end(), r.workspaceRevision);
        if (at == order.end()) return fail("the logged draft revision is not on the branch in order");
        from = static_cast<std::size_t>(at - order.begin());
        auto snap = song.snapshotAt(r.workspaceRevision);
        if (!snap.ok()) return snap.error();
        if (!snap.value().envelope.plan) return fail("the logged draft revision has no plan");
        const std::string stored = mgl::revisionOf(mgl::Project{*snap.value().envelope.plan, snap.value().envelope.score});
        if (stored != r.step["revision_out"].asString()) return fail("the stored song differs from the logged revision");
        ++c.checked;
        lastStage = &r;
    }
    // The newest run's last stage record must name the draft head: a draft revision written without its record (a kill
    // between the write and the record) is reported, not silent.
    int newest = 0;
    for (const auto& r : records) newest = std::max(newest, r.run);
    if (lastStage && run == newest) {
        auto head = song.snapshot(branch);
        if (!head.ok()) return head.error();
        if (head.value().revision.id.str() != lastStage->workspaceRevision) {
            c.intact = false;
            c.firstBad = lastStage->seq;
            c.reason = "the draft head has no stage record";
        }
    }
    return c;
}

}  // namespace mg::orch
