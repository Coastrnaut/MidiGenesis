// MG-4303: present private marks of a workspace, and setting, removing and settling them. Qt-free.
#include "midigenesis/workspace/private_present.h"

#include <algorithm>
#include <filesystem>
#include <map>
#include <mutex>
#include <set>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/workspace/envelope.h"

namespace mg::ws {

namespace {

PrivateMarks unreadable() { return PrivateMarks{PrivateState::Unreadable, {}}; }

// What one stored score says. A score is stored under the hash of its bytes, so an answer stays right for ever.
struct StoredMarks {
    PrivateMarks marks;
    std::string raw;  // the text of an unreadable list
    std::optional<Error> fault;
};

// Only a failing database; a damaged or missing song stays "can't be read", which the person can settle.
std::optional<Error> ioFault(const Error& e) { return e.code == "ws.store.io" ? std::optional<Error>(e) : std::nullopt; }

StoredMarks marksOfScore(StoreReader& reader, const std::string& scoreHash) {
    static std::mutex mutex;
    static std::map<std::string, StoredMarks> known;
    {
        std::lock_guard lock(mutex);
        if (const auto it = known.find(scoreHash); it != known.end()) return it->second;
    }
    auto bytes = reader.blobs().get(scoreHash);
    if (!bytes.ok()) return {unreadable(), {}, ioFault(bytes.error())};  // not kept: the next read may succeed
    StoredMarks out;
    // Most songs have no marks; then the text alone tells it, without reading a million notes.
    if (bytes->find(kPrivateMarksKey) != std::string::npos || bytes->find("\"schemaVersion\":1") == std::string::npos) {
        auto j = Json::parse(bytes.value(), Json::ownTextLimits(kMaxBlobBytes));  // MG-4922
        auto song = j.ok() ? compositionFromJson(j.value()) : Result<Composition>::fail("private.unreadable", "damaged song");
        if (song.ok()) {
            out.marks = privateMarksOf(song.value());
            if (out.marks.state == PrivateState::Unreadable) out.raw = song->metadata.at(kPrivateMarksKey);
        } else {
            out.marks = unreadable();
        }
    }
    std::lock_guard lock(mutex);
    if (known.size() > 4096) known.clear();
    known[scoreHash] = out;
    return out;
}

struct Removals {
    std::set<std::string> ids;
    std::set<std::string> unreadableLists;  // hashes of unreadable lists that a person has settled
    int highest = 0;
    bool readable = true;
    std::optional<Error> fault;
};

Removals removalsOf(StoreReader& reader, const WorkspaceId& workspace) {
    Removals out;
    auto events = reader.eventsFor(workspace.str());
    if (!events.ok()) return Removals{{}, {}, 0, false, ioFault(events.error())};
    for (const auto& e : events.value()) {
        if (e.kind != kPrivateMarksRemovedEvent) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j->isObject()) continue;  // a damaged record removes nothing
        if (j.value()["marks"].isArray())
            for (const auto& id : j.value()["marks"].asArray())
                if (id.isString()) out.ids.insert(id.asString());
        if (j.value()["lists"].isArray())
            for (const auto& h : j.value()["lists"].asArray())
                if (h.isString()) out.unreadableLists.insert(h.asString());
        if (j.value()["highest"].isInt()) out.highest = std::max(out.highest, static_cast<int>(j.value()["highest"].asInt()));
    }
    return out;
}

bool isAgents(const RevisionRecord& r) { return r.author.rfind("agent:", 0) == 0; }

}  // namespace

PresentPrivateMarks presentPrivateMarks(StoreReader& reader, const WorkspaceId& workspace) {
    PresentPrivateMarks out;
    const auto failed = [&](std::optional<Error> fault) {
        out.marks = unreadable();
        out.fault = std::move(fault);
        return out;
    };
    auto branches = reader.branches();
    if (!branches.ok()) return failed(ioFault(branches.error()));
    struct Head { bool agent; StoredMarks stored; };
    std::vector<Head> heads;
    for (const auto& b : branches.value()) {
        if (!b.head) continue;
        auto r = reader.revision(*b.head);
        if (!r.ok()) return failed(ioFault(r.error()));
        if (!r.value()) return failed(std::nullopt);
        heads.push_back({isAgents(*r.value()), marksOfScore(reader, r.value()->scoreHash)});
        if (heads.back().stored.fault) return failed(heads.back().stored.fault);
    }
    if (std::none_of(heads.begin(), heads.end(), [](const Head& h) { return h.stored.marks.any(); })) {
        // Numbers and removals matter only to the callers that change marks; they ask again below.
        const Removals removed = removalsOf(reader, workspace);
        out.removed.assign(removed.ids.begin(), removed.ids.end());
        out.highestNumber = removed.highest;
        out.fault = removed.fault;
        return out;
    }
    const Removals removed = removalsOf(reader, workspace);
    if (!removed.readable) return failed(removed.fault);
    out.highestNumber = removed.highest;
    std::set<std::string> persons;
    for (const auto& h : heads) {
        out.highestNumber = std::max(out.highestNumber, highestPrivateMarkNumber(h.stored.marks.marks));
        if (!h.agent)
            for (const auto& m : h.stored.marks.marks) persons.insert(m.id);
    }
    for (const auto& id : removed.ids)
        if (!persons.count(id)) out.removed.push_back(id);
    const auto isRemoved = [&](const std::string& id) { return std::find(out.removed.begin(), out.removed.end(), id) != out.removed.end(); };
    for (const auto& h : heads) {
        PrivateMarks m = h.stored.marks;
        if (h.agent) {
            if (m.state == PrivateState::Unreadable && removed.unreadableLists.count(sha256Hex(h.stored.raw))) continue;
            if (m.state != PrivateState::Unreadable && m.any()) {
                std::erase_if(m.marks, [&](const PrivateMark& x) { return isRemoved(x.id); });
                if (m.marks.empty()) continue;
                // The state is only used to name a reason; with marks left the draft is at least "some".
            }
        }
        out.marks = joinPrivateMarks(out.marks, m);
    }
    return out;
}

Composition withPresentPrivateMarks(Composition song, const PrivateMarks& present) {
    const PrivateMarks own = privateMarksOf(song);
    if (!present.any() || own.state == PrivateState::Unreadable) return song;
    if (present.state == PrivateState::Unreadable) {
        song.metadata[kPrivateMarksKey] = "unreadable";
        return song;
    }
    if (!setPrivateMarks(song, joinPrivateMarks(own, present).marks).ok()) song.metadata[kPrivateMarksKey] = "unreadable";
    return song;
}

Result<EarlierSends> earlierSends(WorkspaceStore& store, const std::string& folder) {
    EarlierSends all;
    std::vector<EarlierSend>& out = all.sends;
    const auto toTheSecond = [](std::string at) {  // the two records keep the time with and without a fraction
        if (const auto dot = at.find('.'); dot != std::string::npos && at.ends_with('Z')) at.replace(dot, std::string::npos, "Z");
        return at;
    };
    auto reader = store.read();
    if (!reader.ok()) return reader.error();
    auto rows = reader.value()->providerAuditEntries(1000000);
    if (!rows.ok()) return rows.error();
    for (const auto& r : rows.value()) {
        if (r.mock || r.outcome == AuditOutcome::Refused) continue;
        out.push_back({toTheSecond(formatUtc(r.createdAt)), (r.providerName.empty() ? r.providerProfile : r.providerName) + (r.model.empty() ? "" : " " + r.model)});
    }
    const auto calls = pathFromUtf8(folder) / "provider" / "claude-cli" / "calls.jsonl";
    std::error_code ec;
    const bool there = !folder.empty() && std::filesystem::exists(calls, ec);
    if (ec) return Error{"ws.store.io", "the record of the Claude Code calls can't be read"};  // never taken as "no calls"
    if (there) {
        const auto lines = readRecordLines(calls);
        if (!lines.ok()) return Error{"ws.store.io", "the record of the Claude Code calls can't be read"};
        for (const auto& line : lines.value()) {
            const auto j = Json::parse(line.text);
            if (!j.ok() || !j.value().isObject()) {
                ++all.damagedLines;  // MG-4774: one damaged line doesn't hide the others, and it is told
                continue;
            }
            if (!j.value()["mock"].asBool(false)) out.push_back({toTheSecond(j.value()["started_at"].asString()), "Claude Code " + j.value()["model"].asString()});
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const EarlierSend& a, const EarlierSend& b) { return a.at < b.at; });
    return all;
}

std::string privateMarkNotice(const Result<EarlierSends>& sends) {
    std::string text = "AI features and connected assistants of MidiGenesis no longer get this part. For now they don't get the rest of this song either. "
                       "The file isn't encrypted: an assistant that can read your files can still read it. What was sent earlier can't be called back. ";
    if (!sends.ok()) return text + "The record of earlier sends can't be read.";
    const auto& all = sends.value().sends;
    const std::size_t damaged = sends.value().damagedLines;
    const std::string missing = damaged == 0   ? std::string()
                                : damaged == 1 ? " 1 line of the record of earlier sends can't be read, so sends may be missing here."
                                               : " " + std::to_string(damaged) + " lines of the record of earlier sends can't be read, so sends may be missing here.";
    if (all.empty()) return text + (damaged ? missing.substr(1) : "No earlier send of this song is recorded.");
    constexpr std::size_t kShown = 5;
    text += "Sent earlier: ";
    for (std::size_t i = 0; i < std::min(all.size(), kShown); ++i) {
        const auto& s = all[all.size() - 1 - i];
        text += (i ? "; " : "") + s.at + " to " + s.to;
    }
    if (all.size() > kShown) text += "; and " + std::to_string(all.size() - kShown) + " more";
    return text + "." + missing;
}

PrivateMarks presentPrivateMarksFrom(const WorkspaceStore::ReadingOpener& open) {
    if (!open) return unreadable();
    auto store = open();
    if (!store.ok() || !store.value()) return unreadable();
    auto reader = store.value()->read();
    if (!reader.ok()) return unreadable();
    auto info = reader.value()->workspace();
    if (!info.ok() || !info.value()) return unreadable();
    return presentPrivateMarks(*reader.value(), info.value()->id).marks;
}

Result<Composition> changedPrivateMarks(const Composition& song, const PrivateMarksChange& change, int& highest, const std::string& at) {
    using R = Result<Composition>;
    if (change.add.has_value() + !change.remove.empty() + change.settle != 1)
        return R::fail("private.bad_mark", "one step sets, removes or settles");
    const PrivateMarks now = privateMarksOf(song);
    if (!change.settle && now.state == PrivateState::Unreadable)
        return R::fail("private.unreadable", "the private marks of this song can't be read; settle them first (the whole song then is private)");
    if (change.settle && !now.any()) return R::fail("private.no_mark", "this song has no private mark");
    highest = std::max(highest, highestPrivateMarkNumber(now.marks));
    std::vector<PrivateMark> list = change.settle ? std::vector<PrivateMark>{} : now.marks;
    for (const auto& id : change.remove) {
        const auto it = std::find_if(list.begin(), list.end(), [&](const PrivateMark& m) { return m.id == id; });
        if (it == list.end()) return R::fail("private.no_mark", "this song has no private mark " + id);
        if (!it->lost.empty()) return R::fail("private.unsettled", "a private part lost its place; settle the marks first");
        list.erase(it);
    }
    if (change.add || change.settle) {
        PrivateMark m = change.add.value_or(PrivateMark{});
        for (auto track : m.tracks)
            if (std::none_of(song.tracks.begin(), song.tracks.end(), [&](const Track& x) { return x.id == track; }))
                return R::fail("private.bad_mark", "this song has no track " + std::to_string(track));
        m.id = "pm" + std::to_string(++highest);
        m.by = "person";
        m.at = at;
        m.lost.clear();
        list.push_back(std::move(m));
    }
    Composition out = song;
    if (auto s = setPrivateMarks(out, std::move(list)); !s.ok()) return s.error();
    return out;
}

// ---- WorkspaceService: set, remove, settle ----

PresentPrivateMarks WorkspaceService::presentPrivateMarks() {
    auto rd = store_->read();
    if (!rd.ok()) return PresentPrivateMarks{unreadable(), {}, 0, ioFault(rd.error())};
    return ws::presentPrivateMarks(*rd.value(), info_.id);
}

std::function<PrivateMarks()> WorkspaceService::privateMarksSource() const {
    return [open = store_->readingOpener()] { return presentPrivateMarksFrom(open); };
}

Result<PrivateMarksChanged> WorkspaceService::changePrivateMarks(const PrivateMarksChange& change, const Actor& caller) {
    using R = Result<PrivateMarksChanged>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    if (caller.kind != ActorKind::User) return R::fail("private.not_a_person", "only the person sets or removes private marks");
    const bool adds = change.add.has_value();
    if (!adds && caller.nonInteractive && caller.driver == CliDriver::AgentSession)
        return R::fail("private.not_a_person", "an assistant's session can't remove or settle a private mark; do it yourself");
    if (adds + !change.remove.empty() + change.settle != 1) return R::fail("private.bad_mark", "one step sets, removes or settles");
    auto evtId = ids_->next<IdKind::Event>();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) {
        if (tx.error().code == "ws.store.read_only") return R::fail("ws.service.read_only", tx.error().message);
        return tx.error();
    }
    auto& w = *tx.value();
    const PresentPrivateMarks present = ws::presentPrivateMarks(w, info_.id);
    if (present.fault) return *present.fault;
    if (!change.settle && present.marks.state == PrivateState::Unreadable)
        return R::fail("private.unreadable", "the private marks of this song can't be read; settle them first (the whole song then is private)");
    if (!adds && !change.settle) {
        for (const auto& id : change.remove) {
            const auto it = std::find_if(present.marks.marks.begin(), present.marks.marks.end(), [&](const PrivateMark& m) { return m.id == id; });
            if (it == present.marks.marks.end()) return R::fail("private.no_mark", "this song has no private mark " + id);
            if (!it->lost.empty()) return R::fail("private.unsettled", "a private part lost its place; settle the marks first");
        }
    }
    const UtcTime t = now();
    int highest = present.highestNumber;
    const std::string id = "pm" + std::to_string(highest + 1);
    if (adds || change.settle) ++highest;
    auto branches = w.branches();
    if (!branches.ok()) return branches.error();
    struct Open { BranchRecord branch; RevisionRecord head; RevisionEnvelope envelope; bool agent = false; };
    std::vector<Open> open;
    const Open* chosen = nullptr;
    for (const auto& b : branches.value()) {
        if (!b.head) continue;
        auto r = w.revision(*b.head);
        if (!r.ok()) return r.error();
        if (!r.value()) return R::fail("ws.service.revision", "branch '" + b.name + "' has no head");
        const bool agent = isAgents(*r.value());
        const bool asked = b.name == change.branch || b.id.str() == change.branch;
        if (agent && !asked && !change.settle) continue;  // a draft of a role or assistant keeps its version
        auto env = envelopeAt(w, *r.value());
        if (!env.ok()) return env.error();
        open.push_back({b, *r.value(), std::move(env).take(), agent});
    }
    for (const auto& o : open)
        if (o.branch.name == change.branch || o.branch.id.str() == change.branch) chosen = &o;
    if (adds && !chosen) return R::fail("ws.service.branch", "no branch named '" + change.branch + "'");

    PrivateMark mark;
    if (adds) mark = *change.add;
    mark.id = id;
    mark.by = "person";
    mark.at = formatUtc(t);
    mark.lost.clear();
    if (change.settle) mark.kind = PrivateMarkKind::Song;
    Composition marked;  // the chosen version with only the new mark: the other branches take it over from here
    if (adds) {
        marked = withoutPrivateMarks(chosen->envelope.score);
        for (auto track : mark.tracks)
            if (std::none_of(marked.tracks.begin(), marked.tracks.end(), [&](const Track& x) { return x.id == track; }))
                return R::fail("private.bad_mark", "this song has no track " + std::to_string(track));
        if (auto s = setPrivateMarks(marked, {mark}); !s.ok()) return s.error();
    }
    PrivateMarksChanged out;
    std::vector<std::string> lists;
    for (auto& o : open) {
        const PrivateMarks now_ = privateMarksOf(o.envelope.score);
        if (change.settle && now_.state == PrivateState::Unreadable) lists.push_back(sha256Hex(o.envelope.score.metadata.at(kPrivateMarksKey)));
        if (o.agent) continue;
        Composition song = o.envelope.score;
        if (adds) {
            KeepPrivateMarks options;
            options.missingIsGone = true;
            options.usedNumbers = highest;
            options.at = mark.at;
            if (&o == chosen) {
                auto list = now_.marks;
                list.push_back(mark);
                if (auto s = setPrivateMarks(song, std::move(list)); !s.ok()) return s.error();
            } else {
                keepPrivateMarks(marked, song, options);
            }
            highest = std::max(highest, highestPrivateMarkNumber(privateMarksOf(song).marks));
        } else if (change.settle) {
            if (!present.marks.any()) return R::fail("private.no_mark", "this song has no private mark");
            if (auto s = setPrivateMarks(song, {mark}); !s.ok()) return s.error();
        } else {
            auto list = now_.marks;
            std::erase_if(list, [&](const PrivateMark& m) { return std::find(change.remove.begin(), change.remove.end(), m.id) != change.remove.end(); });
            if (list.size() == now_.marks.size()) continue;
            if (auto s = setPrivateMarks(song, std::move(list)); !s.ok()) return s.error();
        }
        ChangeRequest req;
        req.branch = o.branch.id.str();
        req.baseToken = RevisionToken{o.head.sequence, o.head.envelopeHash}.str();
        req.proposed = o.envelope;
        req.proposed.score = std::move(song);
        req.kind = ChangeKind::LockChange;
        req.reason = adds ? "marked private" : change.settle ? "settled the private marks" : "removed a private mark";
        auto c = writeCommit(w, req, caller, true);
        if (!c.ok()) {
            if (c.error().code == "ws.service.noop") continue;
            return c.error();
        }
        if (&o == chosen) out.version = c.value();
    }
    if (adds && chosen->agent) {
        // The person marks what they see in an assistant's draft. The draft keeps its version, so the mark can only be held by the
        // person's own versions; when none has this place, nothing would protect it.
        if (ws::presentPrivateMarks(w, info_.id).marks.marks.size() <= present.marks.marks.size())
            return R::fail("private.draft", "this part is only in an assistant's draft; keep the draft first, then mark it");
    }
    if (!adds) {
        Json j = Json::object();
        j["actor"] = Json(caller.label());
        j["driver"] = Json(std::string(cliDriverName(caller.driver)));
        j["interactive"] = Json(!caller.nonInteractive);
        Json gone = Json::array();
        if (change.settle)
            for (const auto& m : present.marks.marks) gone.push(Json(m.id));
        else
            for (const auto& m : change.remove) gone.push(Json(m));
        j["marks"] = gone;
        Json l = Json::array();
        for (const auto& h : lists) l.push(Json(h));
        j["lists"] = l;
        j["highest"] = Json(static_cast<std::int64_t>(highest));
        if (auto s = w.appendEvent(EventRecord{evtId.value(), kPrivateMarksRemovedEvent, info_.id.str(), j.dump(), t}); !s.ok()) return s.error();
    }
    if (auto s = w.commit(); !s.ok()) return s.error();
    out.mark = mark.id;
    out.present = presentPrivateMarks().marks;
    return out;
}

}  // namespace mg::ws
