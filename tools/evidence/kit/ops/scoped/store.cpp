// MG-1109 slice b1: the scoped base, the requests stored once per brief before any dispatch, the S_nolock and W
// pairing and the pre-dispatch record fields (see scoped.h).
#include "scoped.h"

#include "canonjson.h"
#include "cli.h"
#include "files.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/region_instructions.h"
#include "midigenesis/orchestration/workbench.h"

#include <algorithm>

namespace mgevidence::kit::scoped {

using mg::bench::ScopedMode;

std::string smfBytes(const mg::Composition& c) {
    const auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(c));
    return std::string(bytes.begin(), bytes.end());
}

std::string wholeScopeSha256() {
    mg::Json g = mg::Json::object();
    g["scope"] = "whole";
    return sha256(g.dump());
}
std::string emptyContextSha256() { return sha256(""); }

Base compileBase(const mg::Json& b) {
    Base r;
    const std::string plan = b["base_plan"].isString() ? b["base_plan"].asString() : "";
    if (plan.empty() || !b["seed"].isInt()) {
        r.error = "base_plan_missing";
        r.message = "a scoped brief needs base_plan (MGL text) and seed (the brief seed of the base compile)";
        return r;
    }
    r.seed = static_cast<std::uint64_t>(b["seed"].asInt());
    r.baseSha256 = sha256(plan);
    auto lp = mg::orch::wb::loadPlan(plan, r.seed);
    if (!lp.ok()) {
        r.error = "base_plan_missing";
        r.message = "the base plan does not compile at the brief seed: " + mg::orch::wb::planPathRefusal(lp).message;
        return r;
    }
    mg::Composition c = *lp.composition;
    if (b.contains("lock_tracks") && !b["lock_tracks"].isArray()) {
        r.error = "scope_invalid";
        r.message = "lock_tracks must be a list of track names";
        return r;
    }
    static const mg::JsonArray kNone;
    for (const auto& name : b["lock_tracks"].isArray() ? b["lock_tracks"].asArray() : kNone) {
        auto it = std::find_if(c.tracks.begin(), c.tracks.end(), [&](const mg::Track& t) { return t.name == name.asString(); });
        if (it == c.tracks.end()) {
            r.error = "scope_invalid";
            r.message = "lock track " + name.asString() + " is not a track of the base";
            return r;
        }
        it->locked = true;
        r.lockedNotes += static_cast<std::int64_t>(it->notes.size());
    }
    r.locked = c;
    // kit.scoped.copy_unlocked: the same music with every lock cleared (L0)
    for (auto& t : c.tracks) {
        t.locked = false;
        for (auto& n : t.notes) n.locked = false;
    }
    for (auto& ch : c.chords) ch.locked = false;
    for (auto& s : c.sections) s.locked = false;
    r.copy = c;
    r.lockSha256 = sha256(mg::orch::wb::lockSnapshot(r.locked));
    r.copySha256 = sha256(mg::orch::wb::lockSnapshot(r.copy));
    return r;
}

namespace {
std::string text(const mg::Json& v) { return v.isString() ? v.asString() : ""; }
}  // namespace

// The builder's brief from the scoped object and its compiled base (the scope payload built once from the locked base).
mg::Result<mg::bench::ScopedBrief> scopedBrief(const mg::Json& sb, const Base& base) {
    mg::bench::ScopedBrief brief;
    brief.prompt = text(sb["prompt"]);
    brief.description = text(sb["description"]);
    if (sb["hints"]["genre"].isString()) brief.genreHint = sb["hints"]["genre"].asString();
    if (sb["hints"]["tempo"].isNumber()) brief.tempoHint = sb["hints"]["tempo"].asDouble();
    brief.basePlan = sb["base_plan"].asString();
    brief.baseSha256 = base.baseSha256;
    mg::orch::RegionInstruction ins;
    ins.text = text(sb["scope"]["text"]);
    ins.fromBar = sb["scope"]["from_bar"].isInt() ? static_cast<int>(sb["scope"]["from_bar"].asInt()) : 0;
    ins.toBar = sb["scope"]["to_bar"].isInt() ? static_cast<int>(sb["scope"]["to_bar"].asInt()) : 0;
    if (sb["scope"]["tracks"].isArray())
        for (const auto& t : sb["scope"]["tracks"].asArray()) ins.tracks.push_back(t.asString());
    auto payload = mg::bench::scopedScopePayload(base.locked, ins, base.baseSha256);
    if (!payload.ok()) return mg::Result<mg::bench::ScopedBrief>::fail(payload.error().code, payload.error().message);
    brief.scope = payload.value();
    return brief;
}

namespace {

PrepOutcome refused(const std::string& code, const std::string& message) {
    PrepOutcome p;
    p.ok = false;
    p.code = "evidence.kit." + code;
    p.message = code + ": " + message;
    p.fields["provider_calls"] = std::int64_t{0};
    return p;
}

// Reads the brief's store, or builds and writes it once (S.request, W.request, base.mid, then store.json last).
std::optional<mg::Json> loadOrStore(const OpContext& c, const mg::Json& sb, const Base& base, std::string& code, std::string& message) {
    const std::string briefId = c.brief["id"].asString();
    const fs::path dir = c.runDir / "requests" / briefId;
    if (const auto have = readBytes(dir / "store.json")) {
        auto j = mg::Json::parse(*have);
        if (!j.ok() || j.value()["schema"].asString() != kStoreSchema) {
            code = "request_differs";
            message = "the stored request record of brief " + briefId + " is unreadable; it is never rebuilt";
            return std::nullopt;
        }
        return j.value();
    }
    auto built = scopedBrief(sb, base);
    if (!built.ok()) {
        code = built.error().code;
        message = built.error().message;
        return std::nullopt;
    }
    const mg::bench::ScopedBrief& brief = built.value();
    auto s = mg::bench::buildScopedRequest(brief, ScopedMode::S);
    auto w = mg::bench::buildScopedRequest(brief, ScopedMode::W);
    if (!s.ok() || !w.ok()) {
        const auto& e = !s.ok() ? s.error() : w.error();
        code = e.code;
        message = e.message;
        return std::nullopt;
    }
    std::error_code ec;
    fs::create_directories(dir, ec);
    const std::string baseMid = smfBytes(base.locked);
    if (!atomicWrite(dir / "S.request", s.value().firstRequestBytes) || !atomicWrite(dir / "W.request", w.value().firstRequestBytes) ||
        !atomicWrite(dir / "base.mid", baseMid))
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot store the scoped requests of brief " + briefId);
    mg::Json st = mg::Json::object();
    st["schema"] = kStoreSchema;
    st["brief_id"] = briefId;
    st["base_sha256"] = base.baseSha256;
    st["base_mid_sha256"] = sha256(baseMid);
    st["built_by"] = c.attemptId;
    st["lock_table_sha256"] = base.lockSha256;
    st["copy_lock_table_sha256"] = base.copySha256;
    st["locked_notes"] = base.lockedNotes;
    st["context_sha256"] = emptyContextSha256();
    st["scope_sha256"] = sha256(brief.scope.dump());
    st["whole_song_scope_sha256"] = wholeScopeSha256();
    st["system_prompt_sha256"] = s.value().systemPromptSha256;
    mg::Json S = mg::Json::object();
    S["path"] = "requests/" + briefId + "/S.request";
    S["bytes"] = static_cast<std::int64_t>(s.value().firstRequestBytes.size());
    S["first_request_sha256"] = s.value().firstRequestSha256;
    S["request_template_sha256"] = s.value().requestTemplateSha256;
    S["scope_stripped_request_sha256"] = s.value().scopeStrippedRequestSha256;
    st["S"] = S;
    mg::Json W = mg::Json::object();
    W["path"] = "requests/" + briefId + "/W.request";
    W["bytes"] = static_cast<std::int64_t>(w.value().firstRequestBytes.size());
    W["first_request_sha256"] = w.value().firstRequestSha256;
    W["request_template_sha256"] = w.value().requestTemplateSha256;
    st["W"] = W;
    if (!atomicWrite(dir / "store.json", dumps(st, Form::PrettyUnicode) + "\n"))
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot store the scoped request record of brief " + briefId);
    return st;
}

// The attempt id of the scoped_s attempt with this attempt's pair key ("" when the plan has none).
std::string pairedS(const OpContext& c) {
    if (!c.plan) return "";
    for (const auto& at : (*c.plan)["attempts"].asArray())
        if (at["operation"].asString() == "scoped_s" && at["pair_key"] == c.attempt["pair_key"]) return at["attempt_id"].asString();
    return "";
}

PrepOutcome prepare(const OpContext& c, ScopedMode mode) {
    const mg::Json& sb = c.brief["scoped"];
    if (!sb.isObject()) return refused("base_plan_missing", "brief " + c.brief["id"].asString() + " has no scoped object");
    const Base base = compileBase(sb);
    if (!base.error.empty()) return refused(base.error, base.message);
    std::string code, message;
    const auto st = loadOrStore(c, sb, base, code, message);
    if (!st) return refused(code, message);
    const mg::Json& doc = *st;
    if (doc["base_sha256"].asString() != base.baseSha256)
        return refused("request_differs", "the stored requests of the brief were built from another base");
    const bool whole = mode == ScopedMode::W;
    const mg::Json& req = whole ? doc["W"] : doc["S"];
    PrepOutcome p;
    mg::Json& f = p.fields;
    f["route"] = "paid";
    f["brief_id"] = c.brief["id"].asString();
    f["brief_seed"] = c.briefSeed;
    f["arm"] = c.attempt["arm"];
    f["arm_order_index"] = c.attempt["arm_order_index"];
    f["seed"] = c.attempt["seed"];
    f["base_sha256"] = base.baseSha256;
    f["lock_table_sha256"] = mode == ScopedMode::S ? base.lockSha256 : base.copySha256;
    f["request_template_sha256"] = req["request_template_sha256"];
    f["first_request_sha256"] = req["first_request_sha256"];
    if (!whole) f["scope_stripped_request_sha256"] = req["scope_stripped_request_sha256"];
    f["request_path"] = req["path"];
    f["request_bytes"] = req["bytes"];
    f["context_sha256"] = doc["context_sha256"];
    f["regen_scope_sha256"] = whole ? doc["whole_song_scope_sha256"] : doc["scope_sha256"];
    f["reply_kind"] = "revised_plan";
    f["paired_attempt_id"] = mode == ScopedMode::S ? std::string() : pairedS(c);
    if (mode != ScopedMode::S) {
        mg::Json copy = mg::Json::object();
        copy["operation"] = kCopyOperation;
        copy["lock_table_sha256"] = base.copySha256;
        copy["tag"] = "ablation";
        copy["candidate"] = false;
        f["copy"] = copy;
    }
    // model, effort and protocol pins: the arm asks, the run's pins decide; a difference is refused before send
    const std::string pinnedModel = text(c.pins["model_pinned"]), pinnedEffort = text(c.pins["effort"]);
    const std::string model = c.params["model"].isString() ? c.params["model"].asString() : pinnedModel;
    const std::string effort = c.params["effort"].isString() ? c.params["effort"].asString() : pinnedEffort;
    f["model_requested"] = model;
    f["model_pinned"] = pinnedModel;
    f["effort"] = effort;
    f["protocol_sha256"] = text(c.pins["protocol_sha256"]);
    f["release_sha"] = text(c.pins["release_sha"]);
    auto refuse = [&](const std::string& code2, const std::string& msg) {
        PrepOutcome r = refused(code2, msg);
        for (const auto& [k, v] : f.asObject()) r.fields[k] = v;
        r.fields["provider_calls"] = std::int64_t{0};
        return r;
    };
    if (!pinnedModel.empty() && model != pinnedModel)
        return refuse("model_mismatch", "the arm asks for model " + model + ", the run pins " + pinnedModel + "; nothing was sent");
    if (!pinnedEffort.empty() && effort != pinnedEffort)
        return refuse("effort_mismatch", "the arm asks for effort " + effort + ", the run pins " + pinnedEffort + "; nothing was sent");
    const std::int64_t limit = c.params["max_request_bytes"].isInt() ? c.params["max_request_bytes"].asInt() : kDefaultMaxRequestBytes;
    if (req["bytes"].asInt() > limit)
        return refuse("request_too_large", "the first request is " + std::to_string(req["bytes"].asInt()) + " bytes, above max_request_bytes " +
                                               std::to_string(limit) + "; nothing was sent");
    return p;
}

}  // namespace

PrepOutcome prepareS(const OpContext& c) { return prepare(c, ScopedMode::S); }
PrepOutcome prepareSNolock(const OpContext& c) { return prepare(c, ScopedMode::S_nolock); }
PrepOutcome prepareW(const OpContext& c) { return prepare(c, ScopedMode::W); }

}  // namespace mgevidence::kit::scoped
