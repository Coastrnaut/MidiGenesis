// MG-1109 the scoped paid request builder (see include/midigenesis/evolution/scoped_request.h).
#include "midigenesis/evolution/scoped_request.h"

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/examples.h"

namespace mg::bench {

namespace {

// The bench real-arm repair pieces (src/evolution/comparative_benchmark.cpp, the compile-error repair turn). Held here
// as constants so the bench file stays byte-unchanged; evolution.scoped_request reads the bench source and checks
// that each piece appears there as the same literal.
constexpr const char* kRepairHead = "The plan was not accepted by the MGL compiler. Diagnostics:\n";
constexpr const char* kRepairItem = "- ";
constexpr const char* kRepairTail = "Answer again with the complete corrected MGL 1 document only.";

Json userObject(const ScopedBrief& b, bool withScope, bool blank) {
    Json j = Json::object();
    j["schema"] = kScopedRequestSchema;
    j["prompt"] = blank ? std::string() : b.prompt;
    j["description"] = blank ? std::string() : b.description;
    Json h = Json::object();
    if (b.genreHint) h["genre"] = blank ? Json(std::string()) : Json(*b.genreHint);
    if (b.tempoHint) h["tempo"] = blank ? Json(std::string()) : Json(*b.tempoHint);
    j["hints"] = h;
    j["base_plan"] = blank ? std::string() : b.basePlan;
    if (withScope) j["scope"] = blank ? Json(std::string()) : b.scope;
    j["reply"] = "revised_plan";
    j["instruction"] = scopedRevisedPlanInstruction();
    return j;
}

std::string requestBytes(const std::string& system, const Json& user) {
    Json r = Json::object();
    r["system"] = system;
    r["user"] = user;
    return r.dump();
}

// Template framing: the system turn by its sha256 (the text itself carries mgl::modelReferenceRevision10(), whose schema hash
// has one source, include/midigenesis/mgl/schema.h; governance.r6_model_ref_single_source), the user turn blanked.
std::string templateRequestBytes(const std::string& system, const Json& blankUser) {
    Json r = Json::object();
    r["system_sha256"] = sha256Hex(system);
    r["user"] = blankUser;
    return r.dump();
}

}  // namespace

std::string scopedModeName(ScopedMode m) {
    switch (m) {
        case ScopedMode::S: return "S";
        case ScopedMode::S_nolock: return "S_nolock";
        case ScopedMode::W: return "W";
    }
    return "S";
}

std::string scopedArmSystemPrompt() {
    std::string s =
        "You are a composer working in MidiGenesis. You are given a base plan in MGL 1, the MidiGenesis plan language, and a "
        "change request for it; the MidiGenesis compiler turns the plan into an original multi-track MIDI piece. Revise the "
        "base plan as the change request asks. If a scope is given, change only the material inside it. Keep everything the "
        "change request does not ask to change the same. Your final answer must be exactly one complete MGL 1 document as plain "
        "text starting with the line `MGL 1`, with no prose and no code fences. Do not imitate any artist and do not copy "
        "existing music.\n\n";
    s += mgl::modelReferenceRevision10();  // the text these arms were registered with (T_S.v7, T_W.v7); a later schema revision does not change it
    return s;
}

std::string scopedRevisedPlanInstruction() {
    return "Answer with the complete revised MGL 1 plan. Change what the prompt asks for and keep everything else the same.";
}

std::string scopedCompileRepairText(const std::vector<std::string>& diagnostics) {
    std::string msg = kRepairHead;
    for (const auto& d : diagnostics) msg += std::string(kRepairItem) + d + "\n";
    msg += kRepairTail;
    return msg;
}

std::string scopedLockRefusalLine(std::string_view lock) {
    return "The change was refused with ws.service.locked: it changed locked material (" + std::string(lock) +
           "). Keep every locked note as it is.";
}

Result<Json> scopedScopePayload(const Composition& lockedBase, const orch::RegionInstruction& instruction, std::string_view baseSha256) {
    auto p = orch::instructionPayload(lockedBase, instruction, baseSha256);
    if (!p.ok()) return Result<Json>::fail("scope_invalid", p.error().message);
    return p.value().payload;
}

Result<ScopedRequest> buildScopedRequest(const ScopedBrief& b, ScopedMode mode) {
    using R = Result<ScopedRequest>;
    if (b.basePlan.empty() || b.baseSha256.empty()) return R::fail("base_plan_missing", "a scoped request needs the base plan and its base_sha256");
    const bool withScope = mode != ScopedMode::W;
    if (withScope && !b.scope.isObject()) return R::fail("scope_invalid", "modes S and S_nolock need the brief's scope payload object");
    ScopedRequest r;
    r.mode = mode;
    r.systemText = scopedArmSystemPrompt();
    const Json user = userObject(b, withScope, false);
    r.userBytes = user.dump();
    r.firstRequestBytes = requestBytes(r.systemText, user);
    r.templateBytes = templateRequestBytes(r.systemText, userObject(b, withScope, true)) + "\n" +
                      Json(scopedCompileRepairText({"{diagnostic}"})).dump() + "\n";
    if (withScope) r.templateBytes += Json(scopedLockRefusalLine("{lock}")).dump() + "\n";
    r.firstRequestSha256 = sha256Hex(r.firstRequestBytes);
    r.requestTemplateSha256 = sha256Hex(r.templateBytes);
    if (withScope) r.scopeStrippedRequestSha256 = sha256Hex(requestBytes(r.systemText, userObject(b, false, false)));
    r.systemPromptSha256 = sha256Hex(r.systemText);
    return r;
}

Status checkScopedBeforeSend(const ScopedRequest& r, std::string_view registeredTemplateSha256, const ScopedRequest* storedS) {
    if (sha256Hex(r.templateBytes) != r.requestTemplateSha256)
        return Status::fail("template_mismatch", "the request's template bytes do not match its request_template_sha256");
    if (registeredTemplateSha256.empty() || r.requestTemplateSha256 != registeredTemplateSha256)
        return Status::fail("template_mismatch", "request_template_sha256 " + r.requestTemplateSha256 + " is not the registered template " +
                                                     std::string(registeredTemplateSha256));
    if (r.mode == ScopedMode::S) return okStatus();
    if (!storedS || storedS->mode != ScopedMode::S) return Status::fail("request_differs", "no stored S request of this brief to pair with");
    if (r.mode == ScopedMode::S_nolock && (r.firstRequestBytes != storedS->firstRequestBytes || sha256Hex(r.firstRequestBytes) != storedS->firstRequestSha256))
        return Status::fail("request_differs", "the S_nolock first request is not the stored S bytes");
    if (r.mode == ScopedMode::W && (sha256Hex(r.firstRequestBytes) != r.firstRequestSha256 || r.firstRequestSha256 != storedS->scopeStrippedRequestSha256))
        return Status::fail("request_differs", "the W first request is not the stored S request without its scope");
    return okStatus();
}

}  // namespace mg::bench
