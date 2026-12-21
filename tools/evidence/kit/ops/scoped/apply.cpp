// MG-1109 slices b2, s and c2: dispatch of the stored scoped request through the transport seam, the reply applied
// through the studio plan path (S with L; S_nolock and W over the recorded lock-free copy L0), at most one repair turn,
// the plan-path refusal code copied verbatim into refusal_code (see scoped.h). Nothing here opens a network
// connection: the transport is the kit's spy (MG-1043), real sends 0 by construction.
#include "scoped.h"

#include "files.h"
#include "midigenesis/evolution/comparative_benchmark.h"
#include "midigenesis/orchestration/workbench.h"

namespace mgevidence::kit::scoped {

using mg::bench::ScopedMode;

namespace {

struct Applied {
    std::optional<mg::Composition> song;
    mg::Error refusal;                 // when !song
    std::vector<std::string> diagnostics;  // the error diagnostics, formatted
};

Applied apply(const std::string& reply, const mg::Composition& base, std::uint64_t seed) {
    Applied a;
    auto loaded = mg::orch::wb::loadPlan(mg::bench::extractMgl(reply), seed, &base);
    if (loaded.ok()) {
        a.song = std::move(loaded.composition);
        return a;
    }
    a.refusal = mg::orch::wb::planPathRefusal(loaded);
    for (const auto& d : loaded.diagnostics)
        if (d.severity == mg::mgl::Severity::Error) a.diagnostics.push_back(mg::mgl::formatDiagnostic(d));
    return a;
}

// The repair request: the first request's system turn, the first user turn, the reply and the repair turn.
std::string repairRequest(const std::string& first, const std::string& reply, const std::string& repair) {
    auto j = mg::Json::parse(first);
    mg::Json r = mg::Json::object();
    r["system"] = j.ok() ? j.value()["system"] : mg::Json(std::string());
    mg::Json turns = mg::Json::array();
    auto turn = [&](const char* role, const std::string& text) {
        mg::Json t = mg::Json::object();
        t["role"] = role;
        t["text"] = text;
        turns.push(t);
    };
    turn("user", j.ok() ? j.value()["user"].dump() : std::string());
    turn("assistant", reply);
    turn("user", repair);
    r["turns"] = turns;
    return r.dump();
}

OpOutcome run(const OpContext& c, ScopedMode mode) {
    OpOutcome o;
    o.mock = c.transport && c.transport->mode == "mock";
    mg::Json& f = o.fields;
    f["provider_calls"] = std::int64_t{0};
    f["repairs"] = std::int64_t{0};
    f["refusal_code"] = "";
    auto fail = [&](const std::string& status, const std::string& code, const std::string& message) {
        o.status = status;
        o.code = code;
        o.message = message;
        return o;
    };
    const std::string path = c.prepared["request_path"].asString();
    const auto bytes = path.empty() ? std::nullopt : readBytes(c.runDir / pathFromUtf8(path));
    if (!bytes) return fail("failed", "evidence.kit.request_missing", "request_missing: no stored request for this attempt; nothing was sent");
    if (sha256(*bytes) != c.prepared["first_request_sha256"].asString())
        return fail("failed", "evidence.kit.request_differs",
                    "request_differs: the stored request bytes differ from the recorded first_request_sha256; nothing was sent");
    const Base base = compileBase(c.brief["scoped"]);
    if (!base.error.empty()) return fail("failed", "evidence.kit." + base.error, base.error + ": " + base.message);
    // the base the reply is applied to: S keeps the locks L; S_nolock and W use the recorded lock-free copy (L0)
    const mg::Composition& target = mode == ScopedMode::S ? base.locked : base.copy;
    if (!c.transport) return fail("failed", "evidence.kit.no_reply", "no_reply: no transport");

    std::int64_t calls = 0;
    auto send = [&](const std::string& req) {
        ++calls;
        f["provider_calls"] = calls;
        return c.transport->send(req);
    };
    const auto reply1 = send(*bytes);
    if (!reply1) return fail("failed", "evidence.kit.no_reply", "no_reply: the transport gave no reply in mode " + c.mode + "; nothing was applied");
    Applied a = apply(*reply1, target, base.seed);
    if (!a.song) {
        // one repair turn: the bench compile-error text, plus the lock-refusal line after ws.service.locked (S only)
        std::string repair = mg::bench::scopedCompileRepairText(a.diagnostics);
        const bool lockLine = a.refusal.code == "ws.service.locked";
        if (lockLine) repair += "\n" + mg::bench::scopedLockRefusalLine(a.refusal.message);
        f["repairs"] = std::int64_t{1};
        f["repair_lock_line"] = lockLine;
        f["repair_sha256"] = sha256(repair);
        f["first_refusal_code"] = a.refusal.code;
        const auto reply2 = send(repairRequest(*bytes, *reply1, repair));
        if (!reply2) return fail("failed", "evidence.kit.no_reply", "no_reply: the transport gave no reply to the repair turn");
        a = apply(*reply2, target, base.seed);
    }
    if (!a.song) {
        // second failure: the cell ends with no output (P = 0/|L|, E = E_max)
        f["output"] = "none";
        f["p_num"] = std::int64_t{0};
        f["p_den"] = base.lockedNotes;
        f["edit_cost"] = "E_max";
        const bool locked = a.refusal.code == "ws.service.locked";
        if (locked) f["refusal_code"] = a.refusal.code;  // verbatim from the plan path
        return fail(locked ? "refused" : "failed", a.refusal.code, a.refusal.message);
    }
    o.artifactName = "song.mid";
    o.artifact = smfBytes(*a.song);
    f["output_sha256"] = sha256(o.artifact);
    f["base_mid_sha256"] = sha256(smfBytes(base.locked));
    return o;
}

}  // namespace

OpOutcome opS(const OpContext& c) { return run(c, ScopedMode::S); }
OpOutcome opSNolock(const OpContext& c) { return run(c, ScopedMode::S_nolock); }
OpOutcome opW(const OpContext& c) { return run(c, ScopedMode::W); }

}  // namespace mgevidence::kit::scoped
