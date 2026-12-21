#pragma once
// MG-3825: what is special about asking a model for an album's bible, or for an opinion on it. Contract:
// specs/3825-mg-3825-album-bible-call/contracts/album-bible-call.md. This part builds the two request texts, computes the
// approval code, reads the two reply forms and keeps the opinions. It never sends anything: the call itself is made by
// the caller's provider pipeline. An opinion is an event of its own beside the album ("album.opinion"); the album reader
// takes only "album.committed", so an opinion can never become part of an album. Part of mg_core: no Qt, no network.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::ws {

inline constexpr const char* kAlbumOpinionEvent = "album.opinion";
inline constexpr const char* kAlbumOpinionSchema = "mg.album.opinion/1";
inline constexpr std::size_t kMaxOpinionBytes = 6000;

enum class AlbumCall { Bible, Opinion };

// The request: fixed instructions, then the album's title, concept and bible and the person's own words. Nothing else of
// the album is sent (no songs, no notes, no file names).
ai::StructuredRequest albumCallRequest(AlbumCall call, const album::Album& album, const std::string& prompt, const std::string& model, int maxTokens);

// The approval code of one announced call: a SHA-256 over the kind of call, the receiver, the request, the album revision
// and the number of stored opinions. Any difference gives another code, and storing a result uses the code up.
std::string albumCallApproval(AlbumCall call, const std::string& receiver, const ai::StructuredRequest& request, const std::string& albumToken,
                              std::size_t opinions);

// The album with the bible of the reply {"bible": {...}}; everything else as in `now`. The album's own reader and rules
// check the whole result. Errors: ws.album.reply (not this form) and the album's own errors.
Result<album::Album> albumWithBibleReply(const album::Album& now, const std::string& reply);

// The text of the reply {"opinion": "..."}: 1 to 6000 bytes of valid UTF-8. Error: ws.album.reply.
Result<std::string> opinionFromReply(const std::string& reply);

std::string bibleSha256(const album::Album& album);

struct AlbumOpinion {
    std::string opinion;
    std::string provider;
    std::string providerClass;  // mock | replay
    bool isMock = true;
    std::string album;          // token of the album revision that was current
    std::string bible;          // bibleSha256 of the bible the opinion is about
    std::string requestHash;
    UtcTime createdAt;
};

// Stores the opinion beside the album; the album is not touched. Errors: ws.service.read_only, ws.album.stale (the album
// changed since the call was announced), ws.album.reply (too long to store), ws.store.*.
Status storeAlbumOpinion(WorkspaceService& service, const AlbumOpinion& opinion, IdGenerator& ids);

// Every stored opinion, oldest first. Errors: ws.album.corrupt, ws.store.*.
Result<std::vector<AlbumOpinion>> albumOpinions(WorkspaceService& service);

}  // namespace mg::ws
