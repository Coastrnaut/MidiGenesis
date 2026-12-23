// MG-3686: per-parent provenance records (include/midigenesis/orchestration/factory_provenance.h).
#include "midigenesis/orchestration/factory_provenance.h"

#include <filesystem>
#include <set>
#include <sstream>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/analysis/corpus.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace mg::orch::provenance {

namespace fs = std::filesystem;

const char* const kMakersStatement =
    "V2 is the revision of 2026-12-15 made by the Codex Music sessions under the owner's direction: Music A coordinated and "
    "installed it, three Codex workers contributed, and Music B supplied 80 submissions (63 installed unchanged, 17 "
    "superseded). No record ties each edit to a session; a transform is known only where a submission's bytes equal the "
    "V2 chart.";

namespace {

constexpr std::size_t kRecordLimit = 4u * 1024u * 1024u;
constexpr std::size_t kFileLimit = 64u * 1024u * 1024u;

bool hex64(const std::string& h) {
    if (h.size() != 64) return false;
    for (char c : h)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

std::optional<Json> loadJson(const fs::path& p) {
    auto t = platform::readLimited(p, kRecordLimit);
    if (!t.ok()) return std::nullopt;
    auto j = Json::parse(t.value());
    if (!j.ok() || !j.value().isObject()) return std::nullopt;
    return j.value();
}

std::optional<std::string> fileSha(const fs::path& p) {
    auto t = platform::readLimited(p, kFileLimit);
    if (!t.ok()) return std::nullopt;
    return sha256Hex(t.value());
}

Json pairJson(const std::string& name, const std::string& before, const std::string& after) {
    return Json(JsonObject{{"name", Json(name)}, {"before_sha256", Json(before)}, {"after_sha256", Json(after)}});
}

}  // namespace

std::string seal(const Json& record) {
    if (!record.isObject()) return sha256Hex(record.dump());
    JsonObject o = record.asObject();
    o.erase("sha256");
    return sha256Hex(Json(o).dump());
}

Json sealed(Json record) {
    JsonObject o = record.isObject() ? record.asObject() : JsonObject{};
    o.erase("sha256");
    Json out(o);
    out["sha256"] = Json(sha256Hex(Json(o).dump()));
    return out;
}

Json buildForward(const ForwardInput& in) {
    Json unknown = Json::array();
    Json flags = Json::array();
    auto take = [&](const std::string& field, const std::string& v) -> Json {
        if (!v.empty()) return Json(v);
        unknown.push(Json(field));
        return Json(kUnknown);
    };
    const fs::path replyDir = pathFromUtf8(in.replyPath).parent_path();
    std::optional<Json> rec = loadJson(replyDir / "record.json");
    if (rec && (*rec)["schema"].asString() != "mg.factory.attempt/1") rec.reset();
    std::string recSha;
    if (rec) {
        if (auto h = fileSha(replyDir / "record.json")) recSha = *h;
        rec = ai::factory::withAcceptedJoin(replyDir, *rec);  // MG-3912
    }
    // The run pin: <run>/cells/<cell>/attempt-<k>/reply.txt -> <run>/run.json.
    std::optional<Json> pin;
    if (rec) {
        const fs::path run = replyDir.parent_path().parent_path().parent_path();
        pin = loadJson(run / "run.json");
        if (pin && (*pin)["label"].asString() != (*rec)["label"].asString()) pin.reset();
    }
    const Json none;
    const Json& r = rec ? *rec : none;
    Json row;
    if (pin && (*pin)["cells"].isArray())
        for (const auto& c : (*pin)["cells"].asArray())
            if (c["number"].isInt() && r["cell"].isInt() && c["number"].asInt() == r["cell"].asInt()) row = c;

    Json out = Json::object();
    out["schema"] = Json(kForwardSchema);
    const bool first = in.kind == "first";
    out["cohort"] = Json(first ? "factory" : "step");
    out["operation"] = Json("factory post " + in.kind);
    out["title"] = take("title", r["title"].asString());
    if (!rec) {
        out["anchor"] = Json(kUnknown);
        unknown.push(Json("anchor"));
    } else {
        out["anchor"] = r["anchor"].isObject() ? r["anchor"] : Json("none");
    }

    Json send = Json::object();
    send["brief_sha256"] = take("send.brief_sha256", row["brief_sha256"].asString());
    send["request_sha256"] = take("send.request_sha256", r["request_sha256"].asString());
    send["arm_label"] = take("send.arm_label", r["label"].asString());
    send["arm_sha256"] = take("send.arm_sha256", pin && (*pin)["arm"].isObject() ? sha256Hex((*pin)["arm"].dump()) : std::string());
    const std::string route = r["route_actual"].asString();
    send["route"] = take("send.route", route);
    std::string cli = r["route_identity"]["cli_version"].asString();
    if (cli.empty() && pin) cli = (*pin)["arm"]["cli_version"].asString();
    if (cli.empty() && !route.empty() && route != "cli") cli = "none";  // an API or local route has no CLI
    send["cli_version"] = take("send.cli_version", cli);
    send["reply_sha256"] = take("send.reply_sha256", r["reply_sha256"].asString());
    send["record_sha256"] = take("send.record_sha256", recSha);
    out["send"] = send;

    Json steps = Json::array();
    const std::string sentReply = r["reply_sha256"].asString();
    const std::string joinedSha = r["joined"]["sha256"].asString();
    if (!sentReply.empty() && sentReply != in.replySha) {
        if (!joinedSha.empty() && joinedSha == in.replySha) {
            steps.push(pairJson("turns->joined", sentReply, joinedSha));  // the runner's joined text was posted
        } else {
            flags.push(Json("reply_mismatch"));
            out["posted_reply_sha256"] = Json(in.replySha);
        }
    }
    steps.push(pairJson("reply->chart", in.replySha, in.chartSha));
    if (!in.midiSha.empty()) steps.push(pairJson("chart->midi", in.chartSha, in.midiSha));
    out["transformations"] = steps;
    out["credited"] = Json(JsonObject{{"chart_sha256", Json(in.chartSha)},
                                      {"midi_sha256", in.midiSha.empty() ? Json() : Json(in.midiSha)},
                                      {"credit", Json(in.credit)}});
    if (in.parentChartSha.empty()) {
        out["parent"] = Json();
    } else {
        out["parent"] = Json(JsonObject{{"chart_sha256", Json(in.parentChartSha)}});
        const Json& a = out["anchor"];
        if (a.isObject() && a["chart_sha256"].isString() && a["chart_sha256"].asString() != in.parentChartSha)
            flags.push(Json("anchor_mismatch"));
    }
    if (first) {
        out["parent_record_sha256"] = Json();
    } else {
        out["parent_record_sha256"] = take("parent_record_sha256", in.parentRecordSha.value_or(std::string()) == kUnknown
                                                                       ? std::string()
                                                                       : in.parentRecordSha.value_or(std::string()));
    }
    out["flags"] = flags;
    out["unknown"] = unknown;
    return sealed(out);
}

Json buildConformance(const ConformanceInput& in) {
    Json out = Json::object();
    out["schema"] = Json(kForwardSchema);
    out["cohort"] = Json("conformance");
    out["operation"] = Json("nollm run");
    out["title"] = Json(in.fixture);
    out["anchor"] = Json("none");
    out["send"] = Json();  // no send: no brief, request, arm or reply exists
    Json steps = Json::array();
    if (!in.midiSha.empty()) steps.push(pairJson("chart->midi", in.chartSha, in.midiSha));
    out["transformations"] = steps;
    out["credited"] = Json(JsonObject{{"chart_sha256", Json(in.chartSha)},
                                      {"midi_sha256", in.midiSha.empty() ? Json() : Json(in.midiSha)},
                                      {"credit", Json("")}});
    out["parent"] = Json();
    out["parent_record_sha256"] = Json();
    out["conformance"] = in.conformance;
    out["flags"] = Json::array();
    out["unknown"] = Json::array();
    return sealed(out);
}

Result<Json> buildStep(const Json& parent, const std::string& operation, const std::string& beforeChart,
                       const std::string& afterChart, const std::string& beforeMidi, const std::string& afterMidi) {
    using R = Result<Json>;
    if (operation.empty()) return R::fail("provenance.usage", "a step names its operation");
    for (const auto& h : {beforeChart, afterChart})
        if (!hex64(h)) return R::fail("provenance.usage", "a step needs the before and after chart sha256");
    if (beforeMidi.empty() != afterMidi.empty()) return R::fail("provenance.usage", "give both MIDI files or neither");
    if (!parent.isObject() || parent["schema"].asString() != kForwardSchema || seal(parent) != parent["sha256"].asString())
        return R::fail("provenance_changed", "the parent record's seal does not match its content");
    const Json& cred = parent["credited"];
    if (cred["chart_sha256"].asString() != beforeChart)
        return R::fail("provenance_mismatch", "the before chart is not the parent record's credited chart");
    if (!beforeMidi.empty() && cred["midi_sha256"].isString() && cred["midi_sha256"].asString() != beforeMidi)
        return R::fail("provenance_mismatch", "the before MIDI is not the parent record's credited MIDI");
    Json out = Json::object();
    out["schema"] = Json(kForwardSchema);
    out["cohort"] = Json("step");
    out["operation"] = Json(operation);
    out["title"] = parent["title"];
    out["anchor"] = parent["anchor"];
    out["send"] = Json();
    out["parent_record_sha256"] = parent["sha256"];
    Json steps = Json::array();
    steps.push(pairJson(operation + ":chart", beforeChart, afterChart));
    if (!beforeMidi.empty()) steps.push(pairJson(operation + ":midi", beforeMidi, afterMidi));
    out["transformations"] = steps;
    out["credited"] = Json(JsonObject{{"chart_sha256", Json(afterChart)},
                                      {"midi_sha256", afterMidi.empty() ? Json() : Json(afterMidi)},
                                      {"credit", cred["credit"]}});
    out["parent"] = Json(JsonObject{{"chart_sha256", Json(beforeChart)}, {"midi_sha256", beforeMidi.empty() ? Json() : Json(beforeMidi)}});
    out["flags"] = Json::array();
    out["unknown"] = Json::array();
    return sealed(out);
}

CheckResult checkRecord(const Json& record, const std::string& chartSha, const std::string& midiSha, const Json* parentRecord) {
    if (!record.isObject() || record["schema"].asString() != kForwardSchema)
        return {"provenance_changed", "not an mg.provenance.forward/1 record"};
    if (seal(record) != record["sha256"].asString()) return {"provenance_changed", "the record's seal does not match its content"};
    const Json& cred = record["credited"];
    if (cred["chart_sha256"].asString() != chartSha)
        return {"provenance_mismatch", "the chart is not the record's credited chart"};
    if (!midiSha.empty() && cred["midi_sha256"].asString() != midiSha)
        return {"provenance_mismatch", "the MIDI is not the record's credited MIDI"};
    if (parentRecord) {
        if (!parentRecord->isObject() || seal(*parentRecord) != (*parentRecord)["sha256"].asString() ||
            record["parent_record_sha256"].asString() != (*parentRecord)["sha256"].asString())
            return {"provenance_chain", "the record does not name this parent record, or the parent record changed"};
    }
    return {"ok", ""};
}

Result<Json> buildHistorical(const std::string& inventoryPath) {
    using R = Result<Json>;
    if (auto g = analysis::corpus::holdoutGuard(inventoryPath); !g.ok()) return R::fail("factory.holdout_path", g.error().message);
    auto text = platform::readLimited(pathFromUtf8(inventoryPath), kRecordLimit);
    if (!text.ok()) return R::fail("provenance.io", "cannot read " + inventoryPath + ": " + text.error().message);
    const fs::path base = pathFromUtf8(inventoryPath).parent_path();
    Json titles = Json::array();
    std::set<std::string> seen;
    int known = 0, unknownCount = 0, lineNo = 0;
    std::istringstream lines(text.value());
    std::string line;
    while (std::getline(lines, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#' || line.rfind("title\t", 0) == 0) continue;
        std::vector<std::string> cells;
        std::string cell;
        std::istringstream ls(line);
        while (std::getline(ls, cell, '\t')) cells.push_back(cell);
        if (!line.empty() && line.back() == '\t') cells.emplace_back();
        if (cells.size() != 6) return R::fail("provenance.usage", "inventory line " + std::to_string(lineNo) + " needs 6 tab-separated cells");
        if (cells[0].empty() || !seen.insert(cells[0]).second)
            return R::fail("provenance.usage", "inventory line " + std::to_string(lineNo) + ": empty or duplicate title");
        auto hashOf = [&](const std::string& rel, Json& outValue) -> Status {
            if (rel.empty()) { outValue = Json(kUnknown); return okStatus(); }
            const fs::path p = base / pathFromUtf8(rel);
            if (auto g = analysis::corpus::holdoutGuard(pathToUtf8(p)); !g.ok()) return Status::fail("factory.holdout_path", g.error().message);
            auto h = fileSha(p);
            outValue = h ? Json(*h) : Json(kUnknown);
            return okStatus();
        };
        Json v1c, v1m, v2c, v2m, sub;
        for (auto [rel, dst] : {std::pair<const std::string*, Json*>{&cells[1], &v1c}, {&cells[2], &v1m}, {&cells[3], &v2c},
                                {&cells[4], &v2m}, {&cells[5], &sub}})
            if (auto st = hashOf(*rel, *dst); !st.ok()) return R(st.error());
        if (cells[5].empty()) sub = Json("none");
        const bool match = hex64(sub.asString()) && sub.asString() == v2c.asString();
        Json t = Json::object();
        t["title"] = Json(cells[0]);
        t["v1"] = Json(JsonObject{{"chart_sha256", v1c}, {"midi_sha256", v1m}});
        t["v2"] = Json(JsonObject{{"chart_sha256", v2c}, {"midi_sha256", v2m}});
        t["submission_sha256"] = sub;
        t["transform"] = Json(match ? "music_b_submission_installed_unchanged" : kUnknown);
        t["note"] = Json(match ? "the Music B submission's bytes equal the V2 chart"
                               : "edit made in a Codex Music A session (coordinating, three workers); not recorded per edit");
        (match ? known : unknownCount) += 1;
        titles.push(t);
    }
    Json out = Json::object();
    out["schema"] = Json(kHistoricalSchema);
    out["makers"] = Json(kMakersStatement);
    out["inventory_sha256"] = Json(sha256Hex(text.value()));
    out["counts"] = Json(JsonObject{{"titles", Json(static_cast<std::int64_t>(titles.size()))}, {"known", Json(known)},
                                    {"unknown", Json(unknownCount)}});
    out["titles"] = titles;
    return sealed(out);
}

}  // namespace mg::orch::provenance
