// MG-1567: note authorship from the version history (see authorship.h).
#include "midigenesis/pianoroll/authorship.h"

#include <algorithm>
#include <unordered_map>

#include "midigenesis/workspace/service.h"

namespace mg::roll {
namespace {

struct Placed {
    StableId track = 0;
    const Note* note = nullptr;
};

std::unordered_map<StableId, Placed> notesOf(const Composition& song) {
    std::unordered_map<StableId, Placed> out;
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes) out[n.id] = Placed{t.id, &n};
    return out;
}

// Same musical content: lock flags and release velocity do not count as an edit of the note.
bool sameNote(const Placed& a, const Placed& b) {
    const Note& x = *a.note;
    const Note& y = *b.note;
    return a.track == b.track && x.start == y.start && x.duration == y.duration && x.pitch == y.pitch &&
           x.velocity == y.velocity && x.articulation == y.articulation && x.motifId == y.motifId;
}

// Folds `next` over `prev` (the authors of the previous version's notes).
std::map<StableId, NoteAuthor> step(const std::map<StableId, NoteAuthor>& prevAuthors, const Composition* prevSong,
                                    const AuthoredVersion& next, const std::vector<std::map<StableId, NoteAuthor>>& history,
                                    const std::vector<const Composition*>& songs) {
    std::map<StableId, NoteAuthor> out;
    const auto after = notesOf(next.song);
    const auto before = prevSong ? notesOf(*prevSong) : std::unordered_map<StableId, Placed>{};
    std::unordered_map<StableId, Placed> restored;
    const std::map<StableId, NoteAuthor>* restoredAuthors = nullptr;
    if (next.restores && *next.restores < history.size()) {
        restored = notesOf(*songs[*next.restores]);
        restoredAuthors = &history[*next.restores];
    }
    for (const auto& [id, placed] : after) {
        const auto b = before.find(id);
        if (b != before.end() && sameNote(b->second, placed)) {
            const auto pa = prevAuthors.find(id);
            out[id] = pa == prevAuthors.end() ? NoteAuthor::Unknown : pa->second;
            continue;
        }
        if (restoredAuthors) {
            const auto r = restored.find(id);
            if (r != restored.end() && sameNote(r->second, placed)) {
                const auto ra = restoredAuthors->find(id);
                out[id] = ra == restoredAuthors->end() ? NoteAuthor::Unknown : ra->second;
                continue;
            }
        }
        const bool persons = std::find(next.personNotes.begin(), next.personNotes.end(), id) != next.personNotes.end();
        out[id] = persons ? NoteAuthor::Person : next.author;  // MG-4428
    }
    return out;
}

}  // namespace

NoteAuthor NoteAuthorship::of(StableId note) const {
    const auto it = notes.find(note);
    return it == notes.end() ? NoteAuthor::Unknown : it->second;
}

std::vector<StableId> changedNotes(const Composition& before, const Composition& after) {
    const auto old = notesOf(before);
    std::vector<StableId> out;
    for (const auto& [id, placed] : notesOf(after))
        if (const auto b = old.find(id); b == old.end() || !sameNote(b->second, placed)) out.push_back(id);
    std::sort(out.begin(), out.end());
    return out;
}

NoteAuthorship noteAuthorship(const std::vector<AuthoredVersion>& oldestFirst, bool truncated) {
    NoteAuthorship a;
    if (oldestFirst.empty()) return a;
    std::vector<std::map<StableId, NoteAuthor>> history;
    std::vector<const Composition*> songs;
    history.reserve(oldestFirst.size());
    for (std::size_t i = 0; i < oldestFirst.size(); ++i) {
        const Composition* prev = i == 0 ? nullptr : &oldestFirst[i - 1].song;
        const std::map<StableId, NoteAuthor> empty;
        history.push_back(step(i == 0 ? empty : history.back(), prev, oldestFirst[i], history, songs));
        songs.push_back(&oldestFirst[i].song);
    }
    a.known = true;
    a.truncated = truncated;
    a.notes = history.back();
    return a;
}

TrackAuthorship trackAuthorship(const NoteAuthorship& a, const Composition& song, StableId track) {
    TrackAuthorship t;
    for (const auto& tr : song.tracks) {
        if (tr.id != track) continue;
        for (const auto& n : tr.notes) {
            switch (a.of(n.id)) {
                case NoteAuthor::Person: ++t.person; break;
                case NoteAuthor::Model: ++t.model; break;
                case NoteAuthor::Unknown: ++t.unknown; break;
            }
        }
    }
    return t;
}

std::string_view authorMark(NoteAuthor a) {
    switch (a) {
        case NoteAuthor::Model: return "AI";
        case NoteAuthor::Unknown: return "?";
        case NoteAuthor::Person: return "";
    }
    return "?";
}

std::string_view authorWords(NoteAuthor a) {
    switch (a) {
        case NoteAuthor::Model: return "written by a model";
        case NoteAuthor::Person: return "written by a person";
        case NoteAuthor::Unknown: return "author unknown";
    }
    return "author unknown";
}

std::string trackAuthorshipText(const NoteAuthorship& a, const Composition& song, StableId track) {
    if (!a.known) return "Authorship unknown: the song has no version history";
    std::string name;
    for (const auto& tr : song.tracks)
        if (tr.id == track) name = tr.name;
    const TrackAuthorship t = trackAuthorship(a, song, track);
    std::string text = "Track " + name + ": ";
    std::vector<std::string> parts;
    const auto count = [](int n, const char* who, bool first) {
        return std::to_string(n) + (first ? (n == 1 ? " note by " : " notes by ") : " by ") + who;
    };
    if (t.person > 0) parts.push_back(count(t.person, "a person", parts.empty()));
    if (t.model > 0) parts.push_back(count(t.model, "a model", parts.empty()));
    if (t.unknown > 0) parts.push_back(count(t.unknown, "an unknown author", parts.empty()));
    if (parts.empty()) text += "no notes";
    for (std::size_t i = 0; i < parts.size(); ++i) text += (i ? ", " : "") + parts[i];
    if (a.truncated) text += " (read from the newest " + std::to_string(AuthorshipTracker::kMaxVersions) + " versions)";
    return text;
}

void AuthorshipTracker::reset() {
    head_.clear();
    ids_.clear();
    versions_.clear();
    result_ = {};
}

Result<NoteAuthorship> AuthorshipTracker::update(ws::WorkspaceService& service, std::string_view branch, const Composition* shown,
                                                 const ws::ApprovalAuthorLookup& lookup) {
    // The person's edit not yet stored: unchanged notes keep their stored author, added or changed notes are the person's.
    auto withShown = [&](const NoteAuthorship& stored) -> NoteAuthorship {
        if (!shown || versions_.empty() || shown->tracks == versions_.back().song.tracks) return stored;
        const auto before = notesOf(versions_.back().song);
        NoteAuthorship out = stored;
        out.notes.clear();
        for (const auto& [id, placed] : notesOf(*shown)) {
            const auto b = before.find(id);
            out.notes[id] = (b != before.end() && sameNote(b->second, placed)) ? stored.of(id) : NoteAuthor::Person;
        }
        return out;
    };
    auto hist = service.history(branch, kMaxVersions);
    if (!hist.ok()) return hist.error();
    const auto& newestFirst = hist.value();
    if (newestFirst.empty()) {
        reset();
        return result_;  // a branch without versions: nothing known
    }
    const std::string head = newestFirst.front().record.id.str();
    if (head == head_ && result_.known) return withShown(result_);
    // Newest-first ids; find the cached head to fold only what is new.
    std::size_t fresh = newestFirst.size();
    if (!head_.empty()) {
        for (std::size_t i = 0; i < newestFirst.size(); ++i)
            if (newestFirst[i].record.id.str() == head_) {
                fresh = i;
                break;
            }
        if (fresh == newestFirst.size()) {
            ids_.clear();
            versions_.clear();
        }
    }
    std::vector<std::size_t> order;  // indexes into newestFirst, oldest first
    for (std::size_t i = fresh; i-- > 0;) order.push_back(i);
    for (const std::size_t i : order) {
        const std::string id = newestFirst[i].record.id.str();
        auto md = service.revisionMetadata(id);
        if (!md.ok()) return md.error();
        auto snap = service.snapshotAt(id);
        if (!snap.ok()) return snap.error();
        const auto& m = md.value();
        AuthoredVersion v;
        v.song = snap.value().envelope.score;
        // MG-4428: a model's candidate with the person's edit; only the kept candidate tells their notes apart
        const bool edited = m.authorType == ws::ActorKind::User && m.provider && m.provider->profile == ws::kEditedCandidateProfile;
        if (m.authorType == ws::ActorKind::Agent || (m.provider && !edited)) v.author = NoteAuthor::Model;
        else if (m.authorType == ws::ActorKind::User) {
            v.author = edited ? NoteAuthor::Unknown : NoteAuthor::Person;
            if (const auto a = lookup ? lookup(m) : std::nullopt) {  // MG-4146: an approval stored before the model was named
                v.author = a->author == ws::StoredAuthor::Model     ? NoteAuthor::Model
                           : a->author == ws::StoredAuthor::Unknown ? NoteAuthor::Unknown
                                                                    : NoteAuthor::Person;
                v.personNotes = a->personNotes;
            }
        }
        else v.author = NoteAuthor::Unknown;
        if (m.target) {
            const std::string target = m.target->str();
            const auto it = std::find(ids_.begin(), ids_.end(), target);
            if (it != ids_.end()) v.restores = static_cast<std::size_t>(it - ids_.begin());
        }
        ids_.push_back(id);
        versions_.push_back(std::move(v));
    }
    if (ids_.size() > kMaxVersions) {  // keep the window of the newest versions; shift restore targets with it
        const std::size_t drop = ids_.size() - kMaxVersions;
        ids_.erase(ids_.begin(), ids_.begin() + static_cast<std::ptrdiff_t>(drop));
        versions_.erase(versions_.begin(), versions_.begin() + static_cast<std::ptrdiff_t>(drop));
        for (auto& v : versions_)
            if (v.restores) v.restores = *v.restores >= drop ? std::optional<std::size_t>(*v.restores - drop) : std::nullopt;
    }
    head_ = head;
    const bool truncated = newestFirst.size() >= kMaxVersions && newestFirst.back().record.parents.size() > 0;
    result_ = noteAuthorship(versions_, truncated);
    return withShown(result_);
}

}  // namespace mg::roll
