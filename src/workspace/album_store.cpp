// Album persistence (MG-629). See include/midigenesis/workspace/album_store.h.
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/private_present.h"

#include <algorithm>
#include <utility>

#include "midigenesis/mgl/ast.h"

namespace mg::ws {

namespace {

Error err(const char* code, std::string message) { return Error{code, std::move(message)}; }

bool isHex64(std::string_view s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

Status checkCaller(WorkspaceService& svc, const Actor& caller) {
    if (caller.kind == ActorKind::Agent)
        return err("ws.album.not_permitted", "only the person can change the album; an assistant may read it and propose changes");
    if (svc.readOnly()) return err("ws.service.read_only", "the workspace is open read-only; the album was not changed");
    return okStatus();
}

Status checkReason(const std::string& reason) {
    if (reason.size() > kMaxReasonBytes || !mgl::isValidUtf8(reason))
        return err("ws.service.text", "the reason must be valid UTF-8 of at most 2000 bytes");
    return okStatus();
}

// Every album revision of the workspace, verified, oldest first.
Result<std::vector<AlbumRevision>> loadRevisions(StoreReader& rd, const WorkspaceId& workspace) {
    using R = Result<std::vector<AlbumRevision>>;
    auto events = rd.eventsFor(workspace.str());
    if (!events.ok()) return events.error();
    std::vector<AlbumRevision> out;
    for (const auto& e : events.value()) {
        if (e.kind != kAlbumCommittedEvent) continue;
        const std::string where = "album revision event " + e.id.str();
        auto p = Json::parse(e.payload);
        if (!p.ok() || !p.value().isObject()) return R::fail("ws.album.corrupt", where + " is not a JSON object");
        const Json& j = p.value();
        if (j["schema"].asString() != kAlbumRevisionSchema) return R::fail("ws.album.corrupt", where + " has an unknown schema");
        AlbumRevision r;
        r.number = j["number"].isInt() ? static_cast<std::uint64_t>(j["number"].asInt()) : 0;
        if (r.number != out.size() + 1) return R::fail("ws.album.corrupt", where + ": album revision numbers are not consecutive");
        const std::optional<std::string> expectedBase = out.empty() ? std::nullopt : std::optional<std::string>(out.back().token());
        if (j["base"].isString()) r.base = j["base"].asString();
        else if (!j["base"].isNull()) return R::fail("ws.album.corrupt", where + ": base is not a token");
        if (r.base != expectedBase) return R::fail("ws.album.corrupt", where + ": the base does not name the previous album revision");
        auto album = album::albumFromJson(j["album"]);
        if (!album.ok()) return R::fail("ws.album.corrupt", where + ": the stored album is invalid (" + album.error().message + ")");
        r.album = album.value();
        r.hash = j["hash"].asString();
        if (r.hash != album::albumHash(r.album) || album::canonicalAlbum(r.album) != j["album"].dump())
            return R::fail("ws.album.corrupt", where + ": the stored album does not match its content hash");
        r.author = j["author"].asString();
        r.reason = j["reason"].asString();
        r.createdAt = e.createdAt;
        r.event = e.id;
        out.push_back(std::move(r));
    }
    return out;
}

}  // namespace

std::string AlbumRevision::token() const { return "a" + std::to_string(number) + "-" + hash; }

Result<std::pair<std::uint64_t, std::string>> parseAlbumToken(std::string_view token) {
    using R = Result<std::pair<std::uint64_t, std::string>>;
    const auto bad = [&] { return R::fail("ws.album.token", "'" + std::string(token) + "' is not an album revision token (a<number>-<hash>)"); };
    if (token.size() < 3 || token[0] != 'a') return bad();
    const auto dash = token.find('-');
    if (dash == std::string_view::npos || dash < 2 || dash > 20) return bad();
    std::uint64_t n = 0;
    for (std::size_t i = 1; i < dash; ++i) {
        if (token[i] < '0' || token[i] > '9') return bad();
        n = n * 10 + static_cast<std::uint64_t>(token[i] - '0');
    }
    const std::string_view hash = token.substr(dash + 1);
    if (n == 0 || !isHex64(hash)) return bad();
    return std::make_pair(n, std::string(hash));
}

AlbumService::AlbumService(WorkspaceService& service, IdGenerator& ids, Clock clock)
    : svc_(&service), ids_(&ids), clock_(std::move(clock)) {}

UtcTime AlbumService::now() const { return clock_ ? clock_() : utcNow(); }

Result<std::vector<AlbumRevision>> AlbumService::history() {
    auto rd = svc_->store().read();
    if (!rd.ok()) return rd.error();
    return loadRevisions(*rd.value(), svc_->info().id);
}

Result<std::optional<AlbumRevision>> AlbumService::head() {
    auto h = history();
    if (!h.ok()) return h.error();
    if (h.value().empty()) return std::optional<AlbumRevision>();
    return std::optional<AlbumRevision>(h.value().back());
}

namespace {

// The album part of one write transaction: re-reads the head, refuses stale bases, no-ops and missing branches, and
// appends the revision event. Nothing is committed here.
Result<AlbumRevision> writeAlbumRevision(StoreTransaction& tx, const WorkspaceId& workspace, IdGenerator& ids, UtcTime at,
                                         const album::Album& next, std::string_view baseToken, const std::string& reason,
                                         const Actor& caller) {
    using R = Result<AlbumRevision>;
    auto revisions = loadRevisions(tx, workspace);
    if (!revisions.ok()) return revisions.error();
    const auto& revs = revisions.value();
    if (revs.empty()) {
        if (!baseToken.empty())
            return R::fail("ws.album.stale", "the workspace has no album yet; create it without a base revision (nothing was stored)");
    } else if (baseToken != revs.back().token()) {
        return R::fail("ws.album.stale", "the album changed since this change was prepared (current " + revs.back().token() +
                                             "); read it again and retry (nothing was stored)");
    }
    const std::string hash = album::albumHash(next);
    if (!revs.empty() && revs.back().hash == hash) return R::fail("ws.album.noop", "the album is unchanged; nothing was stored");
    auto branches = tx.branches();
    if (!branches.ok()) return branches.error();
    for (const auto& t : next.tracks) {
        if (!t.branch) continue;
        const bool found = std::any_of(branches.value().begin(), branches.value().end(), [&](const BranchRecord& b) { return b.id.str() == *t.branch; });
        if (!found) return R::fail("ws.album.branch", "track '" + t.id + "' names branch " + *t.branch + ", which does not exist (nothing was stored)");
    }
    auto id = ids.next<IdKind::Event>();
    if (!id.ok()) return id.error();
    AlbumRevision r;
    r.number = revs.size() + 1;
    r.hash = hash;
    if (!revs.empty()) r.base = revs.back().token();
    r.author = caller.label();
    r.reason = reason;
    r.createdAt = at;
    r.event = id.value();
    r.album = next;
    Json p = Json::object();
    p["schema"] = kAlbumRevisionSchema;
    p["number"] = static_cast<std::uint64_t>(r.number);
    p["base"] = r.base ? Json(*r.base) : Json();
    p["hash"] = r.hash;
    p["author"] = r.author;
    p["reason"] = r.reason;
    p["album"] = album::albumToJson(next);
    EventRecord e;
    e.id = r.event;
    e.kind = kAlbumCommittedEvent;
    e.subject = workspace.str();
    e.payload = p.dump();
    e.createdAt = at;
    if (auto s = tx.appendEvent(e); !s.ok()) return s.error();
    return r;
}

}  // namespace

Result<AlbumRevision> AlbumService::commit(const album::Album& next, std::string_view baseToken, std::string reason, const Actor& caller) {
    if (auto s = checkCaller(*svc_, caller); !s.ok()) return s.error();
    if (auto s = checkReason(reason); !s.ok()) return s.error();
    if (auto s = album::validateAlbum(next); !s.ok()) return s.error();
    if (!baseToken.empty())
        if (auto t = parseAlbumToken(baseToken); !t.ok()) return t.error();
    auto tx = svc_->store().write();
    if (!tx.ok()) return tx.error();
    auto r = writeAlbumRevision(*tx.value(), svc_->info().id, *ids_, now(), next, baseToken, reason, caller);
    if (!r.ok()) return r.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return r;
}

Result<AlbumTrackAdded> AlbumService::addTrack(std::string_view baseToken, album::Track track, RevisionEnvelope envelope, std::string reason,
                                               const Actor& caller) {
    using R = Result<AlbumTrackAdded>;
    if (auto s = checkCaller(*svc_, caller); !s.ok()) return s.error();
    if (auto s = checkReason(reason); !s.ok()) return s.error();
    if (auto t = parseAlbumToken(baseToken); !t.ok()) return t.error();
    auto current = head();
    if (!current.ok()) return current.error();
    if (!current.value()) return R::fail("ws.album.none", "the workspace has no album yet; create it first (nothing was stored)");
    album::Album next = current.value()->album;
    auto it = std::find_if(next.tracks.begin(), next.tracks.end(), [&](const album::Track& t) { return t.id == track.id; });
    if (it != next.tracks.end()) {
        if (it->branch) return R::fail("ws.album.track", "track '" + track.id + "' already has a song (" + *it->branch + "); nothing was stored");
        // MG-4154: the planned key, tempo and energy stay as planned; the song's values are kept beside them (below).
    } else {
        track.branch.reset();
        track.song.reset();
        next.tracks.push_back(track);  // a new slot: the song's values are also its plan
        it = next.tracks.end() - 1;
    }
    const std::size_t index = static_cast<std::size_t>(it - next.tracks.begin());
    if (auto s = album::validateAlbum(next); !s.ok()) return s.error();

    // The track's branch: reused when a previous attempt left it unreferenced, else created from main's head.
    const std::string name = "album-" + track.id;
    auto branches = svc_->branches();
    if (!branches.ok()) return branches.error();
    std::optional<BranchRecord> branch;
    for (const auto& b : branches.value())
        if (b.name == name) branch = b;
    if (branch) {
        for (const auto& t : next.tracks)
            if (t.branch && *t.branch == branch->id.str())
                return R::fail("ws.album.track", "branch " + name + " already belongs to track '" + t.id + "'; nothing was stored");
    } else {
        auto created = svc_->createBranch(name, BranchKind::Alternative, "main", caller);
        if (!created.ok()) return created.error();
        branch = created.value();
    }
    next.tracks[index].branch = branch->id.str();
    auto snap = svc_->snapshot(branch->id.str());
    if (!snap.ok()) return snap.error();

    ChangeRequest req;
    req.branch = branch->id.str();
    req.baseToken = snap->token.str();
    req.kind = envelope.planState == PlanState::Attached ? ChangeKind::MglCompile : ChangeKind::ManualEdit;
    req.proposed = std::move(envelope);
    req.reason = reason;
    req.scope = "album track " + track.id;
    std::optional<AlbumRevision> written;
    const WorkspaceId workspace = svc_->info().id;
    const UtcTime at = now();
    req.alsoInTransaction = [&](StoreTransaction& tx, const RevisionId& songVersion) -> Status {
        // MG-4154: the song's own values and the version they were read from, stored with that version.
        next.tracks[index].song = album::SongValues{track.key, track.tempo, track.energy, songVersion.str()};
        if (auto v = album::validateAlbum(next); !v.ok()) return v;
        auto r = writeAlbumRevision(tx, workspace, *ids_, at, next, baseToken, reason, caller);
        if (!r.ok()) return r.error();
        written = r.value();
        return okStatus();
    };
    auto song = svc_->commit(req, caller);
    if (!song.ok()) return song.error();
    if (!written) return R::fail("ws.album.corrupt", "the album revision was not written with the song version");
    AlbumTrackAdded out;
    out.album = *written;
    out.branch = *branch;
    out.song = song.value();
    return out;
}

Result<std::vector<AlbumTrackSource>> AlbumService::trackSources(const album::Album& a) {
    std::vector<AlbumTrackSource> out;
    for (const auto& t : a.tracks) {
        AlbumTrackSource s;
        if (t.branch) {
            auto snap = svc_->snapshot(*t.branch);
            if (!snap.ok()) {
                if (snap.error().code == "ws.service.branch")
                    return err("ws.album.branch", "track '" + t.id + "' names branch " + *t.branch + ", which does not exist");
                return snap.error();
            }
            s.snapshot = snap.value();
        }
        out.push_back(std::move(s));
    }
    return out;
}

std::vector<album::PlanEntry> AlbumService::planEntries(const album::Album& a) {
    std::vector<album::PlanEntry> out;
    for (const auto& t : a.tracks) {
        std::optional<album::SongValues> now;
        std::optional<std::string> note;
        if (t.branch && !t.song) {
            if (auto snap = svc_->snapshot(*t.branch); snap.ok()) {
                const auto& env = snap.value().envelope;
                now = album::songValuesOf(env.score, env.plan ? &*env.plan : nullptr, snap.value().revision.id.str());
                if (!now) note = "the song declares no key";  // third reading: never "no song yet" for a song
            } else {
                note = "the song could not be read";
            }
        }
        auto e = album::planEntryWith(t, now);
        if (!e.song) e.songNote = note;
        out.push_back(std::move(e));
    }
    return out;
}

Result<std::vector<album::TrackReadings>> AlbumService::readings(const album::Album& a) {
    auto sources = trackSources(a);
    if (!sources.ok()) return sources.error();
    std::vector<album::TrackReadings> out;
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        const auto& src = sources.value()[i];
        if (!src.snapshot) {
            out.push_back(album::plannedReadings(a.tracks[i]));
            continue;
        }
        const auto& env = src.snapshot->envelope;
        out.push_back(album::measuredReadings(a.tracks[i], env.score, env.plan ? &*env.plan : nullptr));
    }
    return out;
}

Result<std::vector<album::ExportTrackInput>> AlbumService::exportInputs(const album::Album& a) {
    auto sources = trackSources(a);
    if (!sources.ok()) return sources.error();
    const bool isPrivate = svc_->presentPrivateMarks().marks.any();  // MG-4340: every plan written from here carries the private line
    std::vector<album::ExportTrackInput> out;
    for (const auto& src : sources.value()) {
        album::ExportTrackInput in;
        if (src.snapshot) {
            in.score = src.snapshot->envelope.score;
            in.plan = src.snapshot->envelope.plan;
            if (in.plan) in.plan->privateText = isPrivate;
            in.revision = src.snapshot->revision.id.str();
        }
        out.push_back(std::move(in));
    }
    return out;
}

}  // namespace mg::ws
