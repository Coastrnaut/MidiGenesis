// MG-3825 `studio album bible` and `studio album opinion`: one announced and approved call each, to a mock or a replay only. The call goes
// through the pipeline of `studio provider send` (consent, budget, exactly one call, no retry, switch or fallback). A bible reply that the
// album accepts becomes a new album revision; an opinion is stored beside the album and never changes it. Contract:
// specs/3825-mg-3825-album-bible-call/contracts/album-bible-call.md.
#include <string>
#include <utility>
#include <vector>

#include "studio_album_common.h"
#include "studio_core.h"
#include "studio_provider.h"

#include "midigenesis/ai/audit.h"
#include "midigenesis/workspace/album_bible_call.h"
#include "midigenesis/workspace/commands.h"

namespace mg::studio {

namespace {

using albumcmd::strParam;
using JsonResult = Result<Json>;

constexpr int kAlbumCallMaxTokens = 4096;

// Everything one call needs, read once: the album now, its opinions, the receiver, the request and its approval code.
struct PreparedCall {
    ws::AlbumRevision album;
    std::vector<ws::AlbumOpinion> opinions;
    ResolvedProvider receiver;
    ai::StructuredRequest request;
    std::string approval;
};

Json receiverJson(const ResolvedProvider& p) {
    Json j = Json::object();
    j["class"] = p.providerClass;
    j["name"] = p.name;
    j["file_sha256"] = p.fileSha256;
    j["is_mock"] = true;  // mock and replay only
    return j;
}

Result<PreparedCall> prepare(Invocation& inv, ws::AlbumCall kind) {
    using R = Result<PreparedCall>;
    auto head = ws::AlbumService(inv.service).head();
    if (!head.ok()) return R(head.error());
    if (!head.value()) return R::fail("ws.album.none", "the workspace has no album yet; create one with `studio album create`");
    auto opinions = ws::albumOpinions(inv.service);
    if (!opinions.ok()) return R(opinions.error());
    auto receiver = resolveProvider(strParam(inv.params, "provider"));
    if (!receiver.ok()) return R(receiver.error());
    if (!receiver->provider) return R::fail("studio.usage.provider", "choose the receiver with --provider mock:FILE or replay:FILE; nothing was sent");

    PreparedCall call;
    call.album = *head.value();
    call.opinions = std::move(opinions).take();
    call.receiver = std::move(receiver).take();
    const std::string model = strParam(inv.params, "model");
    const int maxTokens = inv.params["max_tokens"].isInt() ? static_cast<int>(inv.params["max_tokens"].asInt()) : kAlbumCallMaxTokens;
    call.request = ws::albumCallRequest(kind, call.album.album, strParam(inv.params, "prompt"), model.empty() ? kDefaultRequestModel : model, maxTokens);
    const std::string to = call.receiver.providerClass + ":" + call.receiver.name + ":" + call.receiver.fileSha256;
    call.approval = ws::albumCallApproval(kind, to, call.request, call.album.token(), call.opinions.size());
    return call;
}

// What would be sent, to whom, and the code that approves exactly this.
Json announcement(const PreparedCall& call) {
    Json j = Json::object();
    j["outcome"] = "announced";
    j["album"] = albumcmd::revisionJson(call.album);
    j["receiver"] = receiverJson(call.receiver);
    j["system"] = call.request.system;
    j["text"] = call.request.turns[0].text;
    j["max_tokens"] = call.request.maxTokens;
    j["approval"] = call.approval;
    j["note"] = "nothing was sent; repeat the command with --approval and this code to send exactly this once";
    return j;
}

// The approved call. The reply text, or the reason with the run manifest beside it. `sent` is false in a dry run.
struct Reply {
    bool sent = false;
    std::string text;
    Json manifest;
};
Result<Reply> sendApproved(Invocation& inv, PreparedCall& call) {
    using R = Result<Reply>;
    if (strParam(inv.params, "approval") != call.approval)
        return R::fail("studio.refused.approval", "the approval code does not fit this text, receiver, limit and album; nothing was sent. Without --approval the "
                                                  "command shows what it would send and the code for it");
    const std::string named = strParam(inv.params, "session");
    Json manifest;
    auto done = dispatchProvider(inv, call.receiver, call.request, named.empty() ? kDefaultBudgetSession : named, &manifest);
    if (!done.ok()) {
        inv.errorResult = Json::object();
        (*inv.errorResult)["call"] = manifest;
        return R(done.error());
    }
    return Reply{done->manifest["outcome"].asString() == "sent", done->reply, done->manifest};
}

// A reply that arrived and is not used: the album stays, and nothing is sent again.
JsonResult notUsed(Invocation& inv, const Reply& reply, const Error& why) {
    inv.errorResult = Json::object();
    (*inv.errorResult)["call"] = reply.manifest;
    return JsonResult::fail("studio.provider.invalid_reply", "the reply was not used and nothing was stored: " + why.code + ": " + why.message);
}

Json answer(const char* outcome, const ws::AlbumRevision& album, const Reply& reply) {
    Json j = Json::object();
    j["outcome"] = outcome;
    j["album"] = albumcmd::revisionJson(album);
    j["call"] = reply.manifest;
    return j;
}

JsonResult cmdAlbumBible(Invocation& inv) {
    auto prepared = prepare(inv, ws::AlbumCall::Bible);
    if (!prepared.ok()) return JsonResult(prepared.error());
    PreparedCall& call = prepared.value();
    if (!inv.params["approval"].isString()) return announcement(call);
    auto reply = sendApproved(inv, call);
    if (!reply.ok()) return JsonResult(reply.error());
    if (!reply->sent) return answer("would_send", call.album, reply.value());
    auto next = ws::albumWithBibleReply(call.album.album, reply->text);
    if (!next.ok()) return notUsed(inv, reply.value(), next.error());
    if (next->bible == call.album.album.bible) return answer("unchanged", call.album, reply.value());
    const std::string reason = "bible from " + call.receiver.providerClass + " " + call.receiver.name + ", request " + ai::requestHash(call.request);
    auto stored = ws::AlbumService(inv.service).commit(next.value(), call.album.token(), reason, ws::hostActor(ws::Host::Cli));
    if (!stored.ok()) {
        inv.errorResult = Json::object();
        (*inv.errorResult)["call"] = reply->manifest;
        return JsonResult(stored.error());
    }
    Json j = answer("stored", stored.value(), reply.value());
    j["bible"] = album::albumToJson(stored->album)["bible"];
    return j;
}

Json opinionJson(const ws::AlbumOpinion& o, const std::string& bibleNow) {
    Json j = Json::object();
    j["opinion"] = o.opinion;
    j["provider"] = o.provider;
    j["provider_class"] = o.providerClass;
    j["is_mock"] = o.isMock;
    j["album"] = o.album;
    j["bible_sha256"] = o.bible;
    j["current"] = o.bible == bibleNow;
    j["created_at"] = ws::formatUtc(o.createdAt);
    return j;
}

JsonResult listOpinions(Invocation& inv) {
    auto head = ws::AlbumService(inv.service).head();
    if (!head.ok()) return JsonResult(head.error());
    if (!head.value()) return JsonResult::fail("ws.album.none", "the workspace has no album yet; create one with `studio album create`");
    auto stored = ws::albumOpinions(inv.service);
    if (!stored.ok()) return JsonResult(stored.error());
    const std::string bibleNow = ws::bibleSha256(head.value()->album);
    Json list = Json::array();
    for (const ws::AlbumOpinion& o : stored.value()) list.push(opinionJson(o, bibleNow));
    Json j = Json::object();
    j["outcome"] = "listed";
    j["album"] = albumcmd::revisionJson(*head.value());
    j["opinions"] = list;
    return j;
}

JsonResult cmdAlbumOpinion(Invocation& inv) {
    if (!inv.params["provider"].isString()) {
        if (inv.params["approval"].isString())
            return JsonResult::fail("studio.usage.provider", "--approval needs the receiver it was given for: --provider mock:FILE or replay:FILE; nothing was sent");
        return listOpinions(inv);
    }
    auto prepared = prepare(inv, ws::AlbumCall::Opinion);
    if (!prepared.ok()) return JsonResult(prepared.error());
    PreparedCall& call = prepared.value();
    if (!inv.params["approval"].isString()) return announcement(call);
    auto reply = sendApproved(inv, call);
    if (!reply.ok()) return JsonResult(reply.error());
    if (!reply->sent) return answer("would_send", call.album, reply.value());
    auto text = ws::opinionFromReply(reply->text);
    if (!text.ok()) return notUsed(inv, reply.value(), text.error());
    ws::AlbumOpinion opinion;
    opinion.opinion = text.value();
    opinion.provider = call.receiver.name;
    opinion.providerClass = call.receiver.providerClass;
    opinion.album = call.album.token();
    opinion.bible = ws::bibleSha256(call.album.album);
    opinion.requestHash = ai::requestHash(call.request);
    opinion.createdAt = inv.now ? inv.now() : ws::utcNow();
    if (auto s = ws::storeAlbumOpinion(inv.service, opinion, inv.ids ? *inv.ids : ws::processIdGenerator()); !s.ok()) {
        inv.errorResult = Json::object();
        (*inv.errorResult)["call"] = reply->manifest;
        return JsonResult(s.error());
    }
    Json j = answer("stored", call.album, reply.value());
    j["stored_opinion"] = opinionJson(opinion, opinion.bible);
    return j;
}

CommandRow callRow(const char* name, const char* summary, Handler handler, bool needsReceiver, std::vector<std::string> outcomes, CatalogExample example) {
    CommandRow row{name, summary, [](const Json& p) { return p["approval"].isString(); }, true, {0, 1, 2, 3, 4, 5, 7, 8, 9, 10}, std::move(handler)};
    CatalogInfo& c = row.catalog;
    c.params = Json::parse(R"js({"type": "object", "additionalProperties": false, "properties": {
        "prompt": {"type": "string", "minLength": 1, "maxLength": 4000, "description": "your own request, sent beside the album's title, concept and present bible"},
        "provider": {"type": "string", "minLength": 1, "maxLength": 4100, "description": "the receiver: mock:<mock script file> or replay:<session audit file>; no real model"},
        "approval": {"type": "string", "minLength": 1, "maxLength": 64, "description": "the code that the same command showed without it; approves exactly that text, receiver, limit and album"},
        "session": {"type": "string", "minLength": 1, "maxLength": 64, "description": "budget session label, default studio"},
        "model": {"type": "string", "minLength": 1, "maxLength": 128, "description": "model label of the request, default studio-cli"},
        "max_tokens": {"type": "integer", "minimum": 1, "maximum": 4096, "description": "limit of the reply, default 4096"}}})js")
                   .value();
    if (needsReceiver) {
        Json required = Json::array();
        required.push(Json("provider"));
        required.push(Json("prompt"));
        c.params["required"] = required;
    }
    c.output = Json::parse(R"js({"type": "object", "required": ["outcome", "album"], "properties": {
        "outcome": {"type": "string"}, "album": {"type": "object", "description": "the album revision after the command"},
        "receiver": {"type": "object", "description": "announced: class, name and file sha256 of the receiver"},
        "system": {"type": "string", "description": "announced: the instructions that would be sent"},
        "text": {"type": "string", "description": "announced: the text that would be sent"},
        "max_tokens": {"type": "integer"}, "approval": {"type": "string", "description": "announced: the code that approves exactly this call"},
        "call": {"type": "object", "description": "the run manifest of the one call (mg.studio.provider_run)"},
        "bible": {"type": "object", "description": "album bible, stored: the new bible"},
        "stored_opinion": {"type": "object", "description": "album opinion, stored: the opinion beside the album"},
        "opinions": {"type": "array", "items": {"type": "object"}, "description": "album opinion, listed: oldest first; current is false when the bible changed since"},
        "note": {"type": "string"}}})js")
                   .value();
    c.outcomes = std::move(outcomes);
    c.sideEffect = "provider";
    c.needsConsent = true;
    c.needsBudget = true;
    c.examples = {std::move(example)};
    return row;
}

}  // namespace

void addAlbumBibleCommands(Registry& r) {
    r.add(callRow("album bible",
                  "ask a mock or a replay for the album's bible: without --approval it shows what it would send, with the shown code it makes one call",
                  cmdAlbumBible, true, {"announced", "would_send", "stored", "unchanged"},
                  {{"studio", "album", "bible", "--project", "{project}", "--prompt", "darker", "--provider", "local:qwen", "--json"}, 7,
                   "no real model can be chosen, and without an album there is nothing to ask about"}));
    r.add(callRow("album opinion",
                  "a second opinion on the album's bible, stored beside it and changing nothing; without --provider it lists the stored opinions",
                  cmdAlbumOpinion, false, {"announced", "would_send", "stored", "listed"},
                  {{"studio", "album", "opinion", "--project", "{project}", "--json"}, 7, "without an album there is no opinion to list"}));
}

}  // namespace mg::studio
