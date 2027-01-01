// MG-4303: present private marks of a workspace, and setting, removing and settling them. Qt-free.
#include "midigenesis/workspace/private_present.h"

#include <algorithm>
#include <filesystem>
#include <map>
#include <mutex>
#include <set>

#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

namespace {

PrivateMarks unreadable() { return PrivateMarks{PrivateState::Unreadable, {}}; }
// Closed as a whole; `own` are the marks that the copy has itself, for the person to see.
PrivateMarks uncheckedCopy(std::vector<PrivateMark> own = {}) { return PrivateMarks{PrivateState::Unreadable, std::move(own), true}; }

PrivateMarks damagedHistory(std::vector<PrivateMark> own = {}) {
    PrivateMarks out{PrivateState::Unreadable, std::move(own)};
    out.damagedHistory = true;
    return out;
}

// What one stored score says. A score is stored under the hash of its bytes, so an answer stays right for ever.
struct StoredMarks {
    PrivateMarks marks;
    std::string raw;  // the text of an unreadable list
    std::optional<Error> fault;
};

// Only a failing database; a damaged or missing song stays "can't be read", which the person can settle.
std::optional<Error> ioFault(const Error& e) { return e.code == "ws.store.io" || e.code == kPartReadCode ? std::optional<Error>(e) : std::nullopt; }

// Every branch of the song, or an error: a mark may lie on a branch that a list which broke off doesn't show.
Result<std::vector<BranchRecord>> allBranches(StoreReader& reader) {
    auto all = reader.branches();
    if (auto s = reader.branchesWhole(); all.ok() && !s.ok()) return s.error();
    return all;
}

// A document of the first form without a mark has no private part. Any other form is read, and one that is newer than this program can't be.
bool onlyFirstForm(const std::string& text) {
    constexpr std::string_view key = "\"schemaVersion\":";
    std::size_t at = text.find(key);
    if (at == std::string::npos) return false;
    for (; at != std::string::npos; at = text.find(key, at)) {
        at += key.size();
        if (at + 1 >= text.size() || text[at] != '1' || (text[at + 1] != ',' && text[at + 1] != '}')) return false;
    }
    return true;
}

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
    if (bytes->find(kPrivateMarksKey) != std::string::npos || !onlyFirstForm(bytes.value())) {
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
    std::vector<std::string> openCopies;    // restores whose original nobody has looked at yet, oldest first
    std::string newestCopy;                 // the last restore
    int highest = 0;
    bool readable = true;
    bool damaged = false;                   // a record can't be read or understood; with `readable` the person opened the song all the same
    std::optional<Error> fault;
};

thread_local std::optional<Removals> damagedBefore;  // DamagedEventsRead

Removals removalsOf(StoreReader& reader, const WorkspaceId& workspace) {
    if (damagedBefore) return *damagedBefore;
    Removals out;
    const auto openedByThePerson = [&] {
        const auto opened = reader.viewPreference(kDamagedOpenScope, kDamagedOpenKey);
        return opened.ok() && opened.value() && !opened.value()->empty();
    };
    auto events = reader.eventsFor(workspace.str());
    const Status whole = reader.whole();  // a list that broke off looks complete, and a closing may be missing in it
    if (!events.ok() || !whole.ok()) {
        if (!events.ok()) out.fault = ioFault(events.error());
        out.damaged = !out.fault;
        out.readable = out.damaged && openedByThePerson();  // no removal is known then, so every mark holds
        return out;
    }
    std::set<std::string> followed;
    for (const auto& e : events.value()) {
        if (!knownSongEvent(e.kind)) out.damaged = true;  // it may say that something is private
        if (e.kind != kPrivateMarksRemovedEvent && e.kind != kPrivateMarksFollowedEvent && e.kind != kWorkspaceRestoredEvent) continue;
        auto j = Json::parse(e.payload);
        if (e.kind == kWorkspaceRestoredEvent) {
            out.newestCopy = e.id.str();
            // A field that can't be read counts as closed. Without the field the copy was restored by a program from before it.
            const bool readable = j.ok() && j->isObject();
            if (!readable || (j->contains(kPrivateMarksOpenField) && j.value()[kPrivateMarksOpenField].asBool(true))) out.openCopies.push_back(e.id.str());
            continue;
        }
        if (!j.ok() || !j->isObject()) continue;  // a damaged record removes nothing
        if (j.value()["restored"].isArray())
            for (const auto& id : j.value()["restored"].asArray())
                if (id.isString()) followed.insert(id.asString());
        if (e.kind == kPrivateMarksFollowedEvent) continue;
        if (j.value()["marks"].isArray())
            for (const auto& id : j.value()["marks"].asArray())
                if (id.isString()) out.ids.insert(id.asString());
        if (j.value()["lists"].isArray())
            for (const auto& h : j.value()["lists"].asArray())
                if (h.isString()) out.unreadableLists.insert(h.asString());
        if (j.value()["highest"].isInt()) out.highest = std::max(out.highest, static_cast<int>(j.value()["highest"].asInt()));
    }
    std::erase_if(out.openCopies, [&](const std::string& id) { return followed.count(id) != 0; });
    if (out.damaged) out.readable = openedByThePerson();
    return out;
}

bool isAgents(const RevisionRecord& r) { return r.author.rfind("agent:", 0) == 0; }

}  // namespace

DamagedEventsRead::DamagedEventsRead(WorkspaceStore& store, const WorkspaceId& workspace) {
    damagedBefore.reset();
    auto rd = store.read();
    if (!rd.ok()) return;
    auto events = rd.value()->eventsFor(workspace.str());
    if (events.ok() ? rd.value()->whole().ok() : events.error().code != "ws.store.corrupt") return;
    if (Removals r = removalsOf(*rd.value(), workspace); r.damaged && !r.fault) damagedBefore = std::move(r);
}
DamagedEventsRead::~DamagedEventsRead() { damagedBefore.reset(); }
bool DamagedEventsRead::damaged() const { return damagedBefore.has_value(); }
bool DamagedEventsRead::opened() const { return damagedBefore && damagedBefore->readable; }

bool knownSongEvent(std::string_view kind) {
    static const std::set<std::string_view> kKinds{
        kPrivateMarksRemovedEvent, kPrivateMarksFollowedEvent, kWorkspaceRestoredEvent, "workspace.created", "version.named", "version.unnamed",
        "history.cleanup", "storage.budget", "provider.audit.build", "album.opinion", "album.committed", "region.instruction", "role.config",
        "campaign.created", "campaign.step.request", "campaign.step.released", "campaign.step.result", "campaign.step.decision", "campaign.step.resolved",
        "context.action", "context.dispatch", "context.result", "judge.pair.request", "judge.pair.result", "plan.revision", "plan.decision",
        "plan.llm.request", "plan.llm.result", "plan.llm.adopted", "plan.llm.repair", "plan.llm.run", "plan.llm.fix_staged",
        "proposal.partial", "proposal.declined"};
    return kKinds.count(kind) != 0;
}

PresentPrivateMarks presentPrivateMarks(StoreReader& reader, const WorkspaceId& workspace) {
    PresentPrivateMarks out;
    const auto failed = [&](std::optional<Error> fault) {
        out.marks = unreadable();
        out.fault = std::move(fault);
        return out;
    };
    auto branches = allBranches(reader);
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
        if (!removed.openCopies.empty()) out.marks = uncheckedCopy();
        if (!removed.readable) out.marks = removed.damaged ? damagedHistory() : unreadable();
        return out;
    }
    const Removals removed = removalsOf(reader, workspace);
    if (removed.fault) return failed(removed.fault);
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
    if (!removed.openCopies.empty() && out.marks.state != PrivateState::Unreadable) out.marks = uncheckedCopy(std::move(out.marks.marks));
    if (!removed.readable) out.marks = damagedHistory(std::move(out.marks.marks));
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

namespace {
// The marks in `list` protect all that `m` does.
bool holds(const std::vector<PrivateMark>& list, const PrivateMark& m) {
    return std::any_of(list.begin(), list.end(), [&](const PrivateMark& x) {
        if (!m.lost.empty()) return x.lost == m.lost;
        if (x.kind == PrivateMarkKind::Song) return true;
        if (m.kind == PrivateMarkKind::Song) return false;
        const bool bars = x.end <= x.start || (m.end > m.start && x.start <= m.start && x.end >= m.end);
        const bool tracks = x.tracks.empty() || (!m.tracks.empty() && std::includes(x.tracks.begin(), x.tracks.end(), m.tracks.begin(), m.tracks.end()));
        return bars && tracks;
    });
}
}  // namespace

Result<std::optional<Composition>> withMarksThatFollow(StoreReader& present, const WorkspaceId& workspace, const Composition& song, const std::string& at) {
    using R = Result<std::optional<Composition>>;
    const PresentPrivateMarks marks = presentPrivateMarks(present, workspace);
    if (marks.fault) return *marks.fault;
    const PrivateMarks own = privateMarksOf(song);
    if (!marks.marks.any() || own.state == PrivateState::Unreadable) return R(std::nullopt);
    const auto unreadableSong = [&] {
        Composition out = song;
        out.metadata[kPrivateMarksKey] = "unreadable";
        return R(std::move(out));
    };
    // Ruling 635: nobody can tell which marks hold, and the list may be readable again later.
    if (damagedBefore && !damagedBefore->readable) return unreadableSong();
    auto branches = allBranches(present);
    if (!branches.ok()) return branches.error();
    const Removals removed = removalsOf(present, workspace);
    std::vector<PrivateMark> list = own.marks;
    int highest = std::max(marks.highestNumber, highestPrivateMarkNumber(list));
    const Composition bare = withoutPrivateMarks(song);
    std::set<std::string> seen;
    for (const auto& b : branches.value()) {
        if (!b.head) continue;
        auto r = present.revision(*b.head);
        if (!r.ok()) return r.error();
        if (!r.value()) return unreadableSong();
        if (!seen.insert(r.value()->scoreHash).second) continue;
        const StoredMarks stored = marksOfScore(present, r.value()->scoreHash);
        if (stored.fault) return *stored.fault;
        if (!stored.marks.any()) continue;
        if (isAgents(*r.value()) && stored.marks.state == PrivateState::Unreadable && removed.unreadableLists.count(sha256Hex(stored.raw))) continue;
        auto bytes = present.blobs().get(r.value()->scoreHash);
        if (!bytes.ok()) {
            if (auto fault = ioFault(bytes.error())) return *fault;
            return unreadableSong();
        }
        auto j = Json::parse(bytes.value(), Json::ownTextLimits(kMaxBlobBytes));
        auto head = j.ok() ? compositionFromJson(j.value()) : Result<Composition>::fail("private.unreadable", "damaged song");
        if (!head.ok()) return unreadableSong();
        KeepPrivateMarks options;
        options.otherVersion = true;
        options.usedNumbers = highest;
        options.at = at;
        if (isAgents(*r.value())) options.removed = marks.removed;
        Composition here = bare;
        keepPrivateMarks(head.value(), here, options);
        const PrivateMarks found = privateMarksOf(here);
        if (found.state == PrivateState::Unreadable) {
            Composition out = song;
            out.metadata[kPrivateMarksKey] = here.metadata.at(kPrivateMarksKey);
            return R(std::move(out));
        }
        for (PrivateMark m : found.marks) {
            if (holds(list, m)) continue;
            // The same mark with another place, or a number that the program gave twice: both hold.
            if (std::any_of(list.begin(), list.end(), [&](const PrivateMark& x) { return x.id == m.id; })) {
                m.id = "pm" + std::to_string(highest + 1);
                m.by = "program";
            }
            highest = std::max(highest, highestPrivateMarkNumber({m}));
            list.push_back(std::move(m));
        }
    }
    Composition out = song;
    if (!setPrivateMarks(out, std::move(list)).ok()) return unreadableSong();
    if (out.metadata == song.metadata) return R(std::nullopt);
    return R(std::move(out));
}

// MG-5354: where a send of a song is recorded, and what the notice says about it.
namespace {
namespace fs = std::filesystem;

const char* const kOwnRecord = "this song's own record";
const char* const kCliRecord = "the record of Claude Code calls";
const char* const kApiRecord = "the record of Claude API calls";
const char* const kCliStartSchema = "mg.studio_cli_start/1";  // written by the studio's Claude Code route

std::string toTheSecond(std::string at) {  // the records keep the time with and without a fraction
    if (const auto dot = at.find('.'); dot != std::string::npos && at.ends_with('Z')) at.replace(dot, std::string::npos, "Z");
    return at;
}
std::string named(const std::string& ai, const std::string& model) { return ai + (model.empty() ? "" : " " + model); }

// The exchanges and the booked requests of the song's own store. False when a part of them can't be read.
bool addOwnRecord(StoreReader& reader, std::vector<EarlierSend>& out) {
    auto rows = reader.providerAuditEntries(1000000);
    auto periods = reader.sessionBudgets();
    std::set<std::string> known;  // booked requests that an exchange names
    if (rows.ok())
        for (const auto& r : rows.value()) {
            if (r.attempt) known.insert(r.attempt->str());
            if (r.mock || r.outcome == AuditOutcome::Refused) continue;
            out.push_back({toTheSecond(formatUtc(r.createdAt)), named(r.providerName.empty() ? r.providerProfile : r.providerName, r.model)});
        }
    if (!rows.ok() || !periods.ok()) return false;
    // A booked request that was given to the network and has no exchange: the program may have stopped before the answer was recorded.
    for (const auto& period : periods.value()) {
        auto booked = reader.providerAttempts(period.id);
        if (!booked.ok()) return false;
        for (const auto& a : booked.value()) {
            const std::string kind = a.providerProfile.starts_with("cli-") ? a.providerProfile.substr(4) : a.providerProfile.substr(0, a.providerProfile.find(':'));
            const bool standIn = kind == "mock" || kind == "replay";
            if (standIn || !a.dispatched || a.state == AttemptState::FailedUnsent || known.count(a.id.str()) != 0) continue;
            const bool open = a.state == AttemptState::Dispatched || a.state == AttemptState::Uncertain;
            out.push_back({toTheSecond(formatUtc(a.createdAt)), named(a.providerProfile, a.model), open});
        }
    }
    return true;
}

// The lines of base/parts.../name; nothing for a missing folder or file, nullopt when something is there that can't be read.
std::optional<std::vector<RecordLine>> linesUnder(fs::path at, const std::vector<std::string>& parts, const char* name) {
    std::error_code ec;
    for (std::size_t i = 0; i <= parts.size(); ++i) {
        if (i > 0) at /= pathFromUtf8(parts[i - 1]);
        const bool there = fs::exists(at, ec);
        if (ec) return std::nullopt;
        if (!there) return std::vector<RecordLine>{};
        if (!fs::is_directory(at, ec)) return std::nullopt;
    }
    auto lines = readRecordLines(at / name);
    if (!lines.ok()) return std::nullopt;
    return std::move(lines).take();
}

struct CliStarts {
    std::vector<Json> starts;
    std::set<std::string> notStarted;
    std::set<std::string> songs;  // the songs that the calls of a New song window went into
    std::size_t damaged = 0;
};
CliStarts startsIn(const std::vector<RecordLine>& lines) {
    CliStarts s;
    for (const RecordLine& line : lines) {
        const auto j = Json::parse(line.text);
        const std::string event = j.ok() && j.value().isObject() && j.value()["schema"].asString() == kCliStartSchema ? j.value()["event"].asString() : std::string();
        if (event == "start") s.starts.push_back(j.value());
        else if (event == "not_started") s.notStarted.insert(j.value()["id"].asString());
        else if (event == "song_stored") s.songs.insert(j.value()["song"].asString());
        else if (event != "told") ++s.damaged;  // "told" (MG-5228) ends a notice only: the call may still have been sent
    }
    return s;
}

// The calls recorded in one folder of Claude Code. False when a file can't be read.
bool addCliCalls(const fs::path& base, const std::vector<std::string>& parts, EarlierSends& all) {
    const auto calls = linesUnder(base, parts, "calls.jsonl");
    std::set<std::string> ended;
    if (calls)
        for (const RecordLine& line : *calls) {
            const auto j = Json::parse(line.text);
            if (!j.ok() || !j.value().isObject()) {
                ++all.damagedLines;  // MG-4774: one damaged line doesn't hide the others, and it is told
                continue;
            }
            if (j.value()["start_id"].isString()) ended.insert(j.value()["start_id"].asString());
            if (!j.value()["mock"].asBool(false)) all.sends.push_back({toTheSecond(j.value()["started_at"].asString()), named("Claude Code", j.value()["model"].asString())});
        }
    const auto started = linesUnder(base, parts, "started.jsonl");
    if (started) {
        const CliStarts s = startsIn(*started);
        all.damagedLines += s.damaged;
        for (const Json& j : s.starts) {
            const std::string id = j["id"].asString();
            // Without the call records an ended call can't be told from a cut-off one; that place is named instead.
            if (!calls || j["mock"].asBool(false) || ended.count(id) != 0 || s.notStarted.count(id) != 0) continue;
            all.sends.push_back({toTheSecond(j["at"].asString()), named("Claude Code", j["model"].asString()), true});
        }
    }
    return calls && started;
}

// The calls in the studio's data folder: those of this song, and those of a New song window that this song was stored from.
bool addStudioCliCalls(const fs::path& base, const std::string& song, EarlierSends& all) {
    bool whole = addCliCalls(base, {"projects", song, "provider", "claude-cli"}, all);
    const fs::path projects = base / "projects";
    std::error_code ec;
    if (!fs::is_directory(projects, ec)) return whole;  // missing; anything else was found unreadable above
    fs::directory_iterator it(projects, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        const std::string other = pathToUtf8(it->path().filename());
        if (other == song) continue;
        const std::vector<std::string> parts{"projects", other, "provider", "claude-cli"};
        const auto lines = linesUnder(base, parts, "started.jsonl");
        if (!lines) {
            whole = false;
            continue;
        }
        const CliStarts s = startsIn(*lines);
        if (s.songs.count(song) != 0) {
            whole = addCliCalls(base, parts, all) && whole;
        } else if (s.songs.empty() && std::all_of(s.starts.begin(), s.starts.end(), [](const Json& j) { return j["no_stored_song"].asBool(false); })) {
            all.damagedLines += s.damaged;  // the calls of a New song window: a damaged line may be the one that names this song
        }
    }
    return whole && !ec;
}

bool addStudioApiCalls(const fs::path& base, const std::string& song, EarlierSends& all) {
    const auto read = ai::apiroute::songSends(base, song);
    for (const auto& s : read.sends) all.sends.push_back({toTheSecond(formatUtc(UtcTime{s.at})), named("Claude API", s.model), !s.ended});
    all.damagedLines += read.damagedLines;
    return !read.unreadable;
}
}  // namespace

EarlierSends earlierSends(WorkspaceStore& store, const std::string& folder, const std::string& dataFolder) {
    EarlierSends all;
    std::string song;
    bool own = false;
    if (auto reader = store.read(); reader.ok()) {
        if (auto info = reader.value()->workspace(); info.ok() && info.value()) song = info.value()->id.str();
        own = addOwnRecord(*reader.value(), all.sends) && !song.empty();
    }
    bool cli = folder.empty() || addCliCalls(pathFromUtf8(folder), {"provider", "claude-cli"}, all);
    bool api = false;
    if (dataFolder.empty() || song.empty()) {
        cli = false;  // where to look isn't known
    } else {
        cli = addStudioCliCalls(pathFromUtf8(dataFolder) / "claude-cli", song, all) && cli;
        api = addStudioApiCalls(pathFromUtf8(dataFolder) / "claude-api", song, all);
    }
    if (!own) all.unread.push_back(kOwnRecord);
    if (!cli) all.unread.push_back(kCliRecord);
    if (!api) all.unread.push_back(kApiRecord);
    std::stable_sort(all.sends.begin(), all.sends.end(), [](const EarlierSend& a, const EarlierSend& b) { return a.at < b.at; });
    return all;
}

// Owner wording (MG-5354, draft): the cut-off sends, the places that can't be read, the song without a folder, the studios with --profile.
std::string privateMarkNotice(const EarlierSends& all) {
    std::string text = "AI features and connected assistants of MidiGenesis no longer get this part. For now they don't get the rest of this song either. "
                       "The file isn't encrypted: an assistant that can read your files can still read it. What was sent earlier can't be called back.";
    const auto& sends = all.sends;
    constexpr std::size_t kShown = 5;
    for (std::size_t i = 0; i < std::min(sends.size(), kShown); ++i) {
        const auto& s = sends[sends.size() - 1 - i];
        text += std::string(i ? "; " : " Sent earlier: ") + s.at + " to " + s.to + (s.cutOff ? " (cut off, may have been sent)" : "");
    }
    if (sends.size() > kShown) text += "; and " + std::to_string(sends.size() - kShown) + " more";
    if (!sends.empty()) text += ".";
    if (all.damagedLines > 0)
        text += (all.damagedLines == 1 ? std::string(" 1 line") : " " + std::to_string(all.damagedLines) + " lines") +
                " of the record of earlier sends can't be read, so sends may be missing here.";
    if (!all.unread.empty()) {
        text += " MidiGenesis can't read ";
        for (std::size_t i = 0; i < all.unread.size(); ++i) text += std::string(i == 0 ? "" : i + 1 == all.unread.size() ? " and " : ", ") + all.unread[i];
        text += ", so sends may be missing here.";
    }
    if (all.noFolder) text += " This song has no song folder, so sends of it aren't recorded under its name.";
    if (all.noFolder && all.lastLocal)
        text += " Requests to a model on this computer are recorded for all such songs together; the last one: " + all.lastLocal->at + " to " + all.lastLocal->to + ".";
    if (all.otherStudios) text += " The records of a studio that was started with --profile aren't read here, so sends may be missing here.";
    if (sends.empty() && all.damagedLines == 0 && all.unread.empty() && !all.noFolder && !all.otherStudios) text += " No earlier send of this song is recorded.";
    return text;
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
    if (change.add.has_value() + !change.remove.empty() + change.settle + change.openCopy != 1)
        return R::fail("private.bad_mark", "one step sets, removes, settles or opens");
    if (change.openCopy) return R::fail("private.no_mark", "a song without a song folder is no restored copy; there is nothing to open");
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

Result<bool> WorkspaceService::takePrivateMarksOf(WorkspaceStore& original, const Actor& caller) {
    using R = Result<bool>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    auto from = original.read();
    if (!from.ok()) return from.error();
    auto info = from.value()->workspace();
    if (!info.ok()) return info.error();
    if (!info.value() || info.value()->id != info_.id) return R(false);
    const PresentPrivateMarks theirs = ws::presentPrivateMarks(*from.value(), info_.id);
    if (theirs.fault) return *theirs.fault;
    // Another copy has the same identity, but not the marks that the original got later: its marks are taken, and it is no proof.
    const Removals history = removalsOf(*from.value(), info_.id);
    if (history.fault) return *history.fault;
    const bool isOriginal = history.newestCopy.empty();
    // A damaged history proves nothing, also when the person opened that song: a mark or a restore may be missing in it.
    const Error damaged{"private.unreadable", "a history record of the original song is damaged"};
    if (!theirs.marks.any()) return history.damaged ? R(damaged) : R(isOriginal);
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto branches = allBranches(w);
    if (!branches.ok()) return branches.error();
    bool any = false, unread = false;
    for (const auto& b : branches.value()) {
        if (!b.head) continue;
        auto r = w.revision(*b.head);
        if (!r.ok()) return r.error();
        if (!r.value() || isAgents(*r.value())) continue;  // a draft of a role keeps its version; the marks of the other branches cover it
        auto env = envelopeAt(w, *r.value());
        if (!env.ok()) return env.error();
        auto marked = withMarksThatFollow(*from.value(), info_.id, env->score, formatUtc(now()));
        if (!marked.ok()) return marked.error();
        const PrivateMarks now_ = privateMarksOf(marked.value() ? *marked.value() : env->score);
        any = any || now_.any();
        unread = unread || now_.state == PrivateState::Unreadable;
        if (!marked.value()) continue;
        ChangeRequest req;
        req.branch = b.id.str();
        req.baseToken = RevisionToken{r.value()->sequence, r.value()->envelopeHash}.str();
        req.proposed = std::move(env).take();
        req.proposed.score = std::move(*marked.value());
        req.kind = ChangeKind::LockChange;
        req.reason = "kept the private marks";
        if (auto c = writeCommit(w, req, caller, StepKind::PrivateMarks); !c.ok()) return c.error();
    }
    // What the original doesn't know itself can't be taken over: it may be a closed copy, or damaged in a place that no branch shows.
    if (!any || (theirs.marks.state == PrivateState::Unreadable && !unread))
        return R::fail("private.unreadable", "the private marks of the original song can't be read");
    if (auto s = w.commit(); !s.ok()) return s.error();
    return history.damaged ? R(damaged) : R(isOriginal);
}

Status WorkspaceService::openRestoredCopy() {
    auto evtId = ids_->next<IdKind::Event>();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    const Removals known = removalsOf(w, info_.id);
    if (!known.readable) return known.fault.value_or(Error{"private.unreadable", "the events of this song can't be read"});
    if (std::find(known.openCopies.begin(), known.openCopies.end(), known.newestCopy) != known.openCopies.end()) {
        Json copies = Json::array();
        copies.push(Json(known.newestCopy));
        Json j = Json::object();
        j["restored"] = copies;
        if (auto s = w.appendEvent(EventRecord{evtId.value(), kPrivateMarksFollowedEvent, info_.id.str(), j.dump(), now()}); !s.ok()) return s.error();
        if (auto s = w.commit(); !s.ok()) return s.error();
    }
    if (known.openCopies.size() > 1 || (known.openCopies.size() == 1 && known.openCopies.front() != known.newestCopy))
        return Status::fail("private.unreadable", "this is a copy of a copy whose own private marks were never settled");
    return okStatus();
}

Result<OriginalMarks> takeMarksOfOriginal(const std::string& restoredDatabase, const std::string& source, WorkspaceStore* openSong, const StoreOpener& open) {
    auto store = open(restoredDatabase, false);
    if (!store.ok()) return store.error();
    auto song = WorkspaceService::open(*store.value());
    if (!song.ok()) return song.error();
    bool found = false;
    if (openSong) {
        auto taken = song->takePrivateMarksOf(*openSong, Actor::user());
        if (!taken.ok()) return taken.error();
        found = taken.value();
    }
    std::error_code ec;
    fs::path at = fs::absolute(pathFromUtf8(source), ec);
    for (int up = 0; !ec && up < 3 && at.has_parent_path() && at.parent_path() != at; ++up) {  // <song>/backups/<backup>
        at = at.parent_path();
        std::error_code none;
        const fs::path beside = at / pathFromUtf8(restoredDatabase).filename();
        const auto kind = fs::status(beside, none).type();
        if (kind == fs::file_type::none || kind == fs::file_type::unknown)  // something may be there: in doubt the copy stays closed
            return Error{"private.unreadable", "it can't be told whether the original song lies beside the copy"};
        if (kind != fs::file_type::regular) continue;
        auto original = open(pathToUtf8(beside), true);
        if (!original.ok()) return original.error();
        auto taken = song->takePrivateMarksOf(*original.value(), Actor::user());
        if (!taken.ok()) return taken.error();
        found = found || taken.value();
        break;
    }
    if (!found) return OriginalMarks::NotFound;  // nobody knows its marks: only the person opens it
    // The last step: a stop before it leaves the copy closed.
    if (auto s = song->openRestoredCopy(); !s.ok()) return s.error();
    return OriginalMarks::Taken;
}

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
    if (!adds && caller.nonInteractive && caller.driver != CliDriver::Person) return R::fail("private.not_a_person", kOnlyThePerson);
    if (adds + !change.remove.empty() + change.settle + change.openCopy != 1) return R::fail("private.bad_mark", "one step sets, removes, settles or opens");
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
    if (change.openCopy) {  // every restore of this copy, also one that was never opened before it was copied again
        const Removals known = removalsOf(w, info_.id);
        if (known.fault) return *known.fault;
        const auto opened = [&] {
            tx.value().reset();  // after the commit: the marks are read once the write has ended
            PrivateMarksChanged now_;
            now_.present = presentPrivateMarks().marks;
            return now_;
        };
        if (!known.readable) {  // a damaged record: it stays, and the opening lies beside it
            if (auto s = w.putViewPreference(kDamagedOpenScope, kDamagedOpenKey, formatUtc(now()), now()); !s.ok()) return s.error();
            if (known.openCopies.empty()) {
                if (auto s = w.commit(); !s.ok()) return s.error();
                return opened();
            }
        }
        if (known.openCopies.empty()) return R::fail("private.no_mark", "this song isn't a restored copy that is closed to AI; there is nothing to open");
        Json copies = Json::array();
        for (const auto& c : known.openCopies) copies.push(Json(c));
        Json j = Json::object();
        j["restored"] = copies;
        j["actor"] = Json(caller.label());
        j["driver"] = Json(std::string(cliDriverName(caller.driver)));
        j["interactive"] = Json(!caller.nonInteractive);
        if (auto s = w.appendEvent(EventRecord{evtId.value(), kPrivateMarksFollowedEvent, info_.id.str(), j.dump(), now()}); !s.ok()) return s.error();
        if (auto s = w.commit(); !s.ok()) return s.error();
        return opened();
    }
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
    auto branches = allBranches(w);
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
    // A closed copy keeps its own marks beside the new one, so that removing that one later doesn't open them. Only a mark that lost its place goes.
    const bool keepsOwn = change.settle && present.marks.personOpens();
    PrivateMarksChanged out;
    std::vector<std::string> lists;
    std::vector<CommitResult> stored;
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
            std::vector<PrivateMark> list = keepsOwn ? now_.marks : std::vector<PrivateMark>{};
            std::erase_if(list, [](const PrivateMark& m) { return !m.lost.empty(); });
            list.push_back(mark);
            if (auto s = setPrivateMarks(song, std::move(list)); !s.ok()) return s.error();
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
        auto c = writeCommit(w, req, caller, StepKind::PrivateMarks);
        if (!c.ok()) {
            if (c.error().code == "ws.service.noop") continue;
            return c.error();
        }
        if (&o == chosen) out.version = c.value();
        stored.push_back(c.value());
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
            for (const auto& m : present.marks.marks) {
                if (!keepsOwn || !m.lost.empty()) gone.push(Json(m.id));
            }
        else
            for (const auto& m : change.remove) gone.push(Json(m));
        j["marks"] = gone;
        Json l = Json::array();
        for (const auto& h : lists) l.push(Json(h));
        j["lists"] = l;
        if (change.settle) {
            Json copies = Json::array();
            for (const auto& c : removalsOf(w, info_.id).openCopies) copies.push(Json(c));
            j["restored"] = copies;
        }
        j["highest"] = Json(static_cast<std::int64_t>(highest));
        if (auto s = w.appendEvent(EventRecord{evtId.value(), kPrivateMarksRemovedEvent, info_.id.str(), j.dump(), t}); !s.ok()) return s.error();
    }
    if (auto s = w.commit(); !s.ok()) return s.error();
    tx.value().reset();  // the marks are read after the write ends: a read beside the open write saw none (test_private_copies)
    for (const auto& c : stored) noteStored(c);  // MG-1835
    out.mark = mark.id;
    out.present = presentPrivateMarks().marks;
    return out;
}

}  // namespace mg::ws
