// MG-3014: a proposal's change kind, apart from its decision (proposal_change.h).
#include "midigenesis/workspace/proposal_change.h"

#include <algorithm>
#include <set>

namespace mg::ws {

std::string_view proposalChangeKindName(ProposalChangeKind k) {
    switch (k) {
        case ProposalChangeKind::Notes: return "notes";
        case ProposalChangeKind::Sound: return "sound";
        case ProposalChangeKind::Both: return "both";
        case ProposalChangeKind::Other: return "other";
        case ProposalChangeKind::Nothing: return "nothing";
        case ProposalChangeKind::Unknown: return "unknown";
    }
    return "unknown";
}

ProposalChange classifyChange(const VersionDiff& diff) {
    static const std::set<std::string> kSound = {"channel", "controls", "engine", "group", "muted", "program", "solo"};
    ProposalChange c;
    c.notes = diff.notes.size();
    std::set<std::string> other;
    for (const TrackChange& t : diff.tracks) {
        SoundTrackChange s;
        s.track = t.track;
        for (const std::string& f : t.fields) {
            if (kSound.count(f)) s.fields.push_back(f);
            else if (f == "name" || f == "role") other.insert("track_names");
        }
        // A track added or removed without a listed field is named among the other changes, never hidden as nothing.
        if (s.fields.empty() && (t.kind == DiffKind::Added || t.kind == DiffKind::Removed)) other.insert("tracks");
        if (!s.fields.empty()) {
            std::sort(s.fields.begin(), s.fields.end());
            c.soundTracks.push_back(std::move(s));
        }
    }
    std::sort(c.soundTracks.begin(), c.soundTracks.end(), [](const SoundTrackChange& a, const SoundTrackChange& b) { return a.track < b.track; });
    if (!diff.chords.empty()) other.insert("chords");
    if (!diff.constraints.empty()) other.insert("constraints");
    if (!diff.locks.empty()) other.insert("locks");
    if (diff.plan) other.insert("plan");
    if (!diff.sections.empty()) other.insert("sections");
    if (!diff.song.empty()) other.insert("song");
    c.other.assign(other.begin(), other.end());
    if (c.notes > 0 && c.soundTracks.empty()) c.kind = ProposalChangeKind::Notes;
    else if (c.notes == 0 && !c.soundTracks.empty()) c.kind = ProposalChangeKind::Sound;
    else if (c.notes > 0) c.kind = ProposalChangeKind::Both;
    else if (!c.other.empty() || !diff.empty()) c.kind = ProposalChangeKind::Other;
    else c.kind = ProposalChangeKind::Nothing;
    return c;
}

ProposalChange proposalChange(WorkspaceService& service, std::string_view base, std::string_view candidate) {
    ProposalChange unknown;
    unknown.kind = ProposalChangeKind::Unknown;
    std::string from(base);
    if (from.empty()) {
        auto meta = service.revisionMetadata(candidate);
        if (meta.ok() && meta.value().baseRevision) from = meta.value().baseRevision->str();
    }
    if (from.empty()) {
        unknown.reason = "no base version";
        return unknown;
    }
    unknown.base = from;
    auto to = resolveVersionRef(service, candidate);
    if (!to.ok()) {
        unknown.reason = "candidate unreadable: " + to.error().code;
        return unknown;
    }
    auto at = resolveVersionRef(service, from);
    if (!at.ok()) {
        unknown.reason = "base unreadable: " + at.error().code;
        return unknown;
    }
    ProposalChange c = classifyChange(diffEnvelopes(at.value().envelope, to.value().envelope));
    c.base = from;
    return c;
}

Json proposalChangeJson(const ProposalChange& c) {
    Json j = Json::object();
    j["kind"] = Json(std::string(proposalChangeKindName(c.kind)));
    j["base"] = Json(c.base);
    j["notes"] = Json(static_cast<std::int64_t>(c.notes));
    Json tracks = Json::array();
    for (const SoundTrackChange& s : c.soundTracks) {
        Json t = Json::object();
        t["track"] = Json(static_cast<std::int64_t>(s.track));
        Json f = Json::array();
        for (const std::string& x : s.fields) f.push(Json(x));
        t["fields"] = f;
        tracks.push(t);
    }
    j["sound_tracks"] = tracks;
    Json other = Json::array();
    for (const std::string& x : c.other) other.push(Json(x));
    j["other"] = other;
    if (c.kind == ProposalChangeKind::Unknown) j["reason"] = Json(c.reason);
    return j;
}

}  // namespace mg::ws
