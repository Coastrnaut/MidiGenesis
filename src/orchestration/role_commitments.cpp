// MG-3055: role commitment record and its declared cross-track dependency check. See role_commitments.h.
#include "midigenesis/orchestration/role_commitments.h"

#include <algorithm>
#include <utility>

namespace mg::orch {

namespace {

Result<std::vector<std::string>> textList(const Json& v, const std::string& what) {
    if (!v.isArray()) return Result<std::vector<std::string>>::fail("orch.commitments.malformed", what + " is not a list");
    std::vector<std::string> out;
    for (const Json& item : v.asArray()) {
        if (!item.isString())
            return Result<std::vector<std::string>>::fail("orch.commitments.malformed", what + " holds an item that is not text");
        out.push_back(item.asString());
    }
    return out;
}

Json toArray(const std::vector<std::string>& items) {
    Json a = Json::array();
    for (const auto& s : items) a.push(Json(s));
    return a;
}

bool writesTrack(const RoleCommitment& c, const std::string& track) {
    return c.writes.empty() || std::find(c.writes.begin(), c.writes.end(), track) != c.writes.end();
}

}  // namespace

Result<RoleCommitmentRecord> parseRoleCommitments(const Json& record) {
    using R = Result<RoleCommitmentRecord>;
    if (!record.isObject()) return R::fail("orch.commitments.malformed", "the record is not an object");
    if (record["schema"].asString() != kRoleCommitmentsSchema)
        return R::fail("orch.commitments.schema", std::string("the schema is not ") + kRoleCommitmentsSchema);
    RoleCommitmentRecord out;
    if (record.contains("base_tracks")) {
        auto base = textList(record["base_tracks"], "base_tracks");
        if (!base) return base.error();
        out.baseTracks = std::move(base).take();
    }
    if (!record["roles"].isArray()) return R::fail("orch.commitments.malformed", "roles is not a list");
    for (const Json& r : record["roles"].asArray()) {
        if (!r.isObject()) return R::fail("orch.commitments.malformed", "a role entry is not an object");
        RoleCommitment c;
        if (!r["role"].isString() || r["role"].asString().empty())
            return R::fail("orch.commitments.malformed", "a role entry has no role name");
        c.role = r["role"].asString();
        if (r.contains("writes")) {
            auto w = textList(r["writes"], "writes of " + c.role);
            if (!w) return w.error();
            c.writes = std::move(w).take();
        }
        if (!r["merge_position"].isInt() || r["merge_position"].asInt() < 1)
            return R::fail("orch.commitments.position", "role " + c.role + " has a merge position below 1 or none");
        c.mergePosition = static_cast<int>(r["merge_position"].asInt());
        if (r.contains("depends_on")) {
            auto d = textList(r["depends_on"], "depends_on of " + c.role);
            if (!d) return d.error();
            c.dependsOn = std::move(d).take();
        }
        out.roles.push_back(std::move(c));
    }
    return out;
}

Json roleCommitmentsToJson(const RoleCommitmentRecord& record) {
    Json j = Json::object();
    j["schema"] = Json(kRoleCommitmentsSchema);
    j["base_tracks"] = toArray(record.baseTracks);
    Json roles = Json::array();
    for (const auto& c : record.roles) {
        Json r = Json::object();
        r["role"] = Json(c.role);
        r["writes"] = toArray(c.writes);
        r["merge_position"] = Json(c.mergePosition);
        if (c.dependsOn) r["depends_on"] = toArray(*c.dependsOn);
        roles.push(std::move(r));
    }
    j["roles"] = std::move(roles);
    return j;
}

Json checkRoleCommitments(const RoleCommitmentRecord& record) {
    std::vector<const RoleCommitment*> order;
    for (const auto& c : record.roles) order.push_back(&c);
    std::stable_sort(order.begin(), order.end(), [](const RoleCommitment* a, const RoleCommitment* b) {
        if (a->mergePosition != b->mergePosition) return a->mergePosition < b->mergePosition;
        return a->role < b->role;
    });

    Json roles = Json::array();
    Json findings = Json::array();
    for (const RoleCommitment* reader : order) {
        Json r = Json::object();
        r["role"] = Json(reader->role);
        r["merge_position"] = Json(reader->mergePosition);
        r["declared"] = Json(reader->dependsOn.has_value());
        Json deps = Json::array();
        if (reader->dependsOn) {
            std::vector<std::string> seen;
            for (const auto& track : *reader->dependsOn) {
                if (std::find(seen.begin(), seen.end(), track) != seen.end()) continue;
                seen.push_back(track);
                Json d = Json::object();
                d["track"] = Json(track);
                std::string reason;
                if (writesTrack(*reader, track)) {
                    reason = "self_dependency";
                } else {
                    // The last writer before the reader: the largest merge position below the reader's.
                    const RoleCommitment* by = nullptr;
                    bool otherWriter = false;
                    for (const RoleCommitment* w : order) {
                        if (w == reader || !writesTrack(*w, track)) continue;
                        if (w->mergePosition < reader->mergePosition) {
                            if (!by || w->mergePosition >= by->mergePosition) by = w;
                        } else {
                            otherWriter = true;
                        }
                    }
                    const bool inBase =
                        std::find(record.baseTracks.begin(), record.baseTracks.end(), track) != record.baseTracks.end();
                    if (by) {
                        d["met"] = Json(true);
                        d["source"] = Json("role");
                        d["satisfied_by"] = Json(by->role);
                    } else if (inBase) {
                        d["met"] = Json(true);
                        d["source"] = Json("base_song");
                        d["satisfied_by"] = Json("base_song");
                    } else {
                        reason = otherWriter ? "later_writer" : "missing_track";
                    }
                }
                if (!reason.empty()) {
                    d["met"] = Json(false);
                    d["reason"] = Json(reason);
                    Json f = Json::object();
                    f["role"] = Json(reader->role);
                    f["track"] = Json(track);
                    f["reason"] = Json(reason);
                    f["message"] = Json("role " + reader->role + " depends on track " + track + ": " + reason);
                    findings.push(std::move(f));
                }
                deps.push(std::move(d));
            }
        }
        r["dependencies"] = std::move(deps);
        roles.push(std::move(r));
    }
    Json report = Json::object();
    report["schema"] = Json(kRoleCommitmentsSchema);
    report["kind"] = Json("check");
    report["ok"] = Json(findings.size() == 0);
    report["roles"] = std::move(roles);
    report["findings"] = std::move(findings);
    return report;
}

}  // namespace mg::orch
