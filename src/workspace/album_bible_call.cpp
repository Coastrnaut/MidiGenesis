// MG-3825. See include/midigenesis/workspace/album_bible_call.h.
#include "midigenesis/workspace/album_bible_call.h"

#include <utility>

#include "midigenesis/ai/audit.h"
#include "midigenesis/core/hash.h"
#include "midigenesis/mgl/ast.h"

namespace mg::ws {

namespace {

const char* const kBibleInstructions =
    "You write the bible of an album: what all its songs share. Answer with one JSON object and nothing else:\n"
    "{\"bible\": {\"motifs\": [{\"name\": \"HOOK\", \"mgl\": \"MOTIF C4 E4 G4; RHYTHM 1/4 1/4 1/2\"}], \"harmonic_signature\": \"i-VI-III-VII\", "
    "\"palette\": [{\"part\": \"lead\", \"program\": 81}], \"tempo_band\": {\"min\": 90, \"max\": 130}, \"keys\": [\"A minor\", \"C major\"]}}\n"
    "Rules: at most 8 motifs, names in capitals; roman numerals joined by '-'; General MIDI programs 0 to 127; tempo 20 to 300; 1 to 6 keys. "
    "Do not quote or imitate an existing song or artist.";

const char* const kOpinionInstructions =
    "You give a second opinion on the bible of an album: what all its songs share. Say what works, what does not, and why. "
    "Your answer is kept as a note; it changes nothing. Answer with one JSON object and nothing else: {\"opinion\": \"...\"}, at most 6000 bytes.";

Error badReply(const std::string& why) { return Error{"ws.album.reply", why}; }

// The reply as an object with exactly this one field.
Result<Json> onlyField(const std::string& reply, const char* field) {
    auto parsed = Json::parse(reply);
    if (!parsed.ok() || !parsed.value().isObject()) return badReply("the reply is not a JSON object");
    if (parsed.value().asObject().size() != 1 || !parsed.value().contains(field))
        return badReply("the reply must hold the field '" + std::string(field) + "' and no other");
    return Json(parsed.value()[field]);
}

}  // namespace

ai::StructuredRequest albumCallRequest(AlbumCall call, const album::Album& album, const std::string& prompt, const std::string& model, int maxTokens) {
    ai::StructuredRequest request;
    request.model = model;
    request.maxTokens = maxTokens;
    request.system = call == AlbumCall::Bible ? kBibleInstructions : kOpinionInstructions;
    ai::ChatTurn turn;
    turn.role = "user";
    turn.text = "Album title: " + album.title + "\nConcept: " + (album.albumConcept.empty() ? std::string("(none)") : album.albumConcept) +
                "\nPresent bible: " + album::albumToJson(album)["bible"].dump();
    if (!prompt.empty()) turn.text += "\nRequest: " + prompt;
    request.turns.push_back(std::move(turn));
    return request;
}

std::string albumCallApproval(AlbumCall call, const std::string& receiver, const ai::StructuredRequest& request, const std::string& albumToken,
                              std::size_t opinions) {
    Json parts = Json::array();
    parts.push(Json("mg.album.call/1"));
    parts.push(Json(call == AlbumCall::Bible ? "bible" : "opinion"));
    parts.push(Json(receiver));
    parts.push(Json(ai::requestHash(request)));
    parts.push(Json(albumToken));
    parts.push(Json(static_cast<std::uint64_t>(opinions)));
    return sha256Hex(parts.dump());
}

Result<album::Album> albumWithBibleReply(const album::Album& now, const std::string& reply) {
    auto bible = onlyField(reply, "bible");
    if (!bible.ok()) return bible.error();
    if (!bible.value().isObject()) return badReply("'bible' is not an object");
    Json changed = album::albumToJson(now);
    changed["bible"] = bible.value();
    auto next = album::albumFromJson(changed);
    if (!next.ok()) return next.error();
    if (auto valid = album::validateAlbum(next.value()); !valid.ok()) return valid.error();
    return next;
}

Result<std::string> opinionFromReply(const std::string& reply) {
    auto field = onlyField(reply, "opinion");
    if (!field.ok()) return field.error();
    if (!field.value().isString()) return badReply("'opinion' is not a text");
    const std::string text = field.value().asString();
    if (text.empty() || text.size() > kMaxOpinionBytes || !mgl::isValidUtf8(text))
        return badReply("the opinion must be 1 to 6000 bytes of valid UTF-8");
    return text;
}

std::string bibleSha256(const album::Album& album) { return sha256Hex(album::albumToJson(album)["bible"].dump()); }

Status storeAlbumOpinion(WorkspaceService& service, const AlbumOpinion& opinion, IdGenerator& ids) {
    if (service.readOnly()) return Error{"ws.service.read_only", "the workspace is open read-only; the opinion was not stored"};
    auto head = AlbumService(service).head();
    if (!head.ok()) return head.error();
    if (!head.value() || head.value()->token() != opinion.album)
        return Error{"ws.album.stale", "the album changed while the opinion was asked for; it was not stored"};
    Json payload = Json::object();
    payload["schema"] = kAlbumOpinionSchema;
    payload["opinion"] = opinion.opinion;
    payload["provider"] = opinion.provider;
    payload["provider_class"] = opinion.providerClass;
    payload["is_mock"] = opinion.isMock;
    payload["album"] = opinion.album;
    payload["bible_sha256"] = opinion.bible;
    payload["request_hash"] = opinion.requestHash;
    EventRecord event;
    auto id = ids.next<IdKind::Event>();
    if (!id.ok()) return id.error();
    event.id = id.value();
    event.kind = kAlbumOpinionEvent;
    event.subject = service.info().id.str();
    event.payload = payload.dump();
    event.createdAt = opinion.createdAt;
    if (event.payload.size() > 16 * 1024) return badReply("the opinion is too long to store");
    auto tx = service.store().write();
    if (!tx.ok()) return tx.error();
    if (auto added = tx.value()->appendEvent(event); !added.ok()) return added.error();
    return tx.value()->commit();
}

Result<std::vector<AlbumOpinion>> albumOpinions(WorkspaceService& service) {
    auto reader = service.store().read();
    if (!reader.ok()) return reader.error();
    auto events = reader.value()->eventsFor(service.info().id.str());
    if (!events.ok()) return events.error();
    std::vector<AlbumOpinion> out;
    for (const EventRecord& event : events.value()) {
        if (event.kind != kAlbumOpinionEvent) continue;
        auto payload = Json::parse(event.payload);
        if (!payload.ok() || payload.value()["schema"].asString() != kAlbumOpinionSchema)
            return Error{"ws.album.corrupt", "opinion event " + event.id.str() + " cannot be read"};
        const Json& p = payload.value();
        out.push_back({p["opinion"].asString(), p["provider"].asString(), p["provider_class"].asString(), p["is_mock"].asBool(),
                       p["album"].asString(), p["bible_sha256"].asString(), p["request_hash"].asString(), event.createdAt});
    }
    return out;
}

}  // namespace mg::ws
