// Structured result ingestion (MG-362). See include/midigenesis/orchestration/result_ingestion.h.
#include "midigenesis/orchestration/result_ingestion.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/ai/sent_names.h"
#include "midigenesis/core/early_note.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace mg::orch {

namespace {

constexpr const char* kSchemaMsg = "the result does not match the mg.role.result/1 schema";

struct Issues {
    std::vector<IngestIssue> list;
    bool truncated = false;
    void add(std::string code, std::string path, std::string message, std::optional<Tick> at = std::nullopt) {
        if (list.size() >= kMaxIngestIssues) {
            if (!truncated) {
                truncated = true;
                list.back() = IngestIssue{"ingest.truncated", "", "more issues were found than are kept"};
            }
            return;
        }
        list.push_back(IngestIssue{std::move(code), std::move(path), std::move(message), at});
    }
    bool empty() const { return list.empty(); }
};

std::string idx(std::string_view base, std::size_t i) { return std::string(base) + "/" + std::to_string(i); }

// Keeps only path segments from the result vocabulary (model-chosen property names never reach an issue).
std::string safePath(const std::string& path, bool v2 = false) {
    static const std::set<std::string, std::less<>> vocab = {"schema", "summary", "findings", "patch", "add", "remove", "modify",
                                                              "track", "pitch", "start", "duration", "velocity", "id", "bar", "message"};
    static const std::set<std::string, std::less<>> claimVocab = {"claims", "text", "evidence"};  // MG-2216: /2 paths only
    if (path.empty()) return {};
    std::string out;
    std::size_t pos = 0;
    while (pos < path.size()) {
        if (path[pos] != '/') return "/*";
        const std::size_t next = path.find('/', pos + 1);
        const std::string seg = path.substr(pos + 1, next == std::string::npos ? std::string::npos : next - pos - 1);
        const bool digits = !seg.empty() && seg.size() <= 6 && std::all_of(seg.begin(), seg.end(), [](char c) { return c >= '0' && c <= '9'; });
        out += "/" + ((digits || vocab.count(seg) || (v2 && claimVocab.count(seg))) ? seg : std::string("*"));
        if (next == std::string::npos) break;
        pos = next;
    }
    return out;
}

// Replaces C0/C1 controls, DEL and bidirectional marks with a space and drops invalid UTF-8 bytes.
std::string cleanText(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            out += (c < 0x20 || c == 0x7F) ? ' ' : static_cast<char>(c);
            ++i;
            continue;
        }
        std::size_t len = (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 0;
        if (len == 0 || i + len > s.size()) {
            ++i;
            continue;
        }
        bool valid = true;
        for (std::size_t k = 1; k < len; ++k)
            if ((static_cast<unsigned char>(s[i + k]) & 0xC0) != 0x80) valid = false;
        if (!valid) {
            ++i;
            continue;
        }
        std::uint32_t cp = len == 2 ? (c & 0x1Fu) : len == 3 ? (c & 0x0Fu) : (c & 0x07u);
        for (std::size_t k = 1; k < len; ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3Fu);
        const bool control = cp >= 0x80 && cp <= 0x9F;
        const bool bidi = cp == 0x200E || cp == 0x200F || (cp >= 0x202A && cp <= 0x202E) || (cp >= 0x2066 && cp <= 0x2069);
        if (control || bidi)
            out += ' ';
        else
            out.append(s.substr(i, len));
        i += len;
    }
    return out;
}

int barOf(const Composition& c, Tick t) { return c.timeMap.tickToBar(t).bar + 1; }

struct Located {
    std::size_t track = 0, note = 0;
};

struct BaseIndex {
    std::map<StableId, Located> notes;
    explicit BaseIndex(const Composition& c) {
        for (std::size_t t = 0; t < c.tracks.size(); ++t) {
            for (std::size_t n = 0; n < c.tracks[t].notes.size(); ++n) notes[c.tracks[t].notes[n].id] = Located{t, n};
        }
    }
};

class ScopeCheck {
public:
    ScopeCheck(const Composition& base, const IngestScope& scope) : base_(base), scope_(scope) {
        songLimit_ = std::max(base.totalBars(), 1) + kWholeSongMarginBars;
        for (const auto& s : base.sections)
            if (s.locked) lockedSections_.push_back(&s);
    }
    bool trackInScope(std::string_view name) const {
        return scope_.tracks.empty() || std::find(scope_.tracks.begin(), scope_.tracks.end(), name) != scope_.tracks.end();
    }
    bool barInScope(int bar) const {
        if (scope_.wholeSong) return bar >= 1 && bar <= songLimit_;
        return bar >= scope_.fromBar && bar <= scope_.toBar;
    }
    // MG-5403: a note that was played a little early for the scope's first bar belongs to that bar.
    bool startsEarly(Tick start, Tick duration) const {
        return !scope_.wholeSong && scope_.earlyTicks > 0 && scope_.fromBar > 1 &&
               startsEarlyFor(start, start + duration, base_.timeMap.barToTick(scope_.fromBar - 1), scope_.earlyTicks);
    }
    // Span [start, start+duration) on `track`.
    void span(Issues& is, const std::string& path, const std::string& track, Tick start, Tick duration) const {
        if (!trackInScope(track)) is.add("ingest.scope", path, "the change touches a track outside the task scope");
        const int first = barOf(base_, start);
        const int last = barOf(base_, std::max<Tick>(start, start + duration - 1));
        if (!(barInScope(first) || startsEarly(start, duration)) || !barInScope(last)) is.add("ingest.scope", path, "the change touches bars outside the task scope");
        for (const Section* s : lockedSections_) {
            const int from = s->startBar + 1, to = s->startBar + s->bars;
            if (first <= to && last >= from) is.add("ingest.lock", path, "the change touches a locked section");
        }
    }
    void footprint(Issues& is, const Footprint& fp) const {
        if (fp.whole) is.add("ingest.scope", "/footprint", "the change replaces the whole song");
        if (!fp.tracks.empty()) is.add("ingest.scope", "/footprint", "the change alters track properties");
        if (!fp.planPaths.empty()) is.add("ingest.scope", "/footprint", "the change alters the plan, sections or constraints");
        for (int bar : fp.chordBars)
            if (!barInScope(bar)) is.add("ingest.scope", "/footprint", "the change alters chords outside the task scope");
        for (const auto& [track, bar] : fp.cells)
            if (!trackInScope(track) || !barInScope(bar)) {
                is.add("ingest.scope", "/footprint", "the footprint lies outside the task scope");
                break;
            }
    }

private:
    const Composition& base_;
    const IngestScope& scope_;
    int songLimit_ = 1;
    std::vector<const Section*> lockedSections_;
};

void checkRanges(Issues& is, const std::string& path, std::optional<int> pitch, std::optional<Tick> start, std::optional<Tick> duration,
                 std::optional<int> velocity) {
    if (pitch && (*pitch < 0 || *pitch > 127)) is.add("ingest.range", path + "/pitch", "pitch must be 0..127");
    if (velocity && (*velocity < 1 || *velocity > 127)) is.add("ingest.range", path + "/velocity", "velocity must be 1..127");
    if (start && (*start < 0 || *start > kMaxPatchTick)) is.add("ingest.range", path + "/start", "start must be a tick >= 0");
    if (duration && (*duration < 1 || *duration > kMaxPatchTick)) is.add("ingest.range", path + "/duration", "duration must be >= 1 tick");
}

// MG-5403: a footprint names the bar a note starts in. A changed note that starts early for the scope's first bar is counted there. A
// track where another note of the bar before changed too keeps its cell, also when a patch doesn't carry that change (articulation,
// motif, release velocity).
void countEarlyInFirstBar(const IngestScope& scope, const Composition& before, const Composition& after, Footprint& fp) {
    if (scope.wholeSong || scope.earlyTicks <= 0 || scope.fromBar <= 1) return;
    const Tick line = before.timeMap.barToTick(scope.fromBar - 1);
    std::set<std::string> others;
    const auto look = [&](const Composition& from, const Composition& to) {
        std::map<std::pair<std::string, StableId>, const Note*> there;
        for (const auto& t : to.tracks)
            for (const auto& n : t.notes) there[{t.name, n.id}] = &n;
        for (const auto& t : from.tracks)
            for (const auto& n : t.notes) {
                if (barOf(from, n.start) != scope.fromBar - 1 || startsEarlyFor(n.start, n.end(), line, scope.earlyTicks)) continue;
                const auto it = there.find({t.name, n.id});
                if (it == there.end() || !(*it->second == n)) others.insert(t.name);
            }
    };
    look(before, after);
    look(after, before);
    std::set<std::string> tracks;
    for (const auto& [track, bar] : fp.cells)
        if (bar == scope.fromBar - 1 && !others.count(track)) tracks.insert(track);
    for (const auto& track : tracks) {
        fp.cells.erase(std::pair<std::string, int>(track, scope.fromBar - 1));
        fp.cells.emplace(track, scope.fromBar);
    }
}

Footprint footprintOfScores(const Composition& before, const Composition& after) {
    mgl::Project a, b;
    a.score = before;
    b.score = after;
    return footprintBetween(a, b);
}

IngestResult quarantine(Issues is) {
    IngestResult r;
    r.outcome = IngestOutcome::Quarantined;
    r.issues = std::move(is.list);
    return r;
}

Json schemaInt() {
    Json j = Json::object();
    j["type"] = Json("integer");
    return j;
}
Json schemaString() {
    Json j = Json::object();
    j["type"] = Json("string");
    return j;
}
Json closedObject(Json props, std::vector<std::string> required) {
    Json j = Json::object();
    j["type"] = Json("object");
    j["properties"] = std::move(props);
    Json req = Json::array();
    for (auto& r : required) req.push(Json(r));
    j["required"] = req;
    j["additionalProperties"] = Json(false);
    return j;
}
Json arrayOf(Json items) {
    Json j = Json::object();
    j["type"] = Json("array");
    j["items"] = std::move(items);
    return j;
}

std::optional<std::int64_t> optInt(const Json& o, std::string_view key) {
    if (!o.contains(key)) return std::nullopt;
    return o[key].asInt();
}

}  // namespace

IngestScope ingestScopeOf(const TaskAssignment& a) {
    IngestScope s;
    s.role = a.role;
    s.wholeSong = a.scope.region.song;
    s.fromBar = a.scope.region.fromBar;
    s.toBar = a.scope.region.toBar;
    s.tracks = a.scope.tracks;
    if (!s.wholeSong) s.earlyTicks = kMaxEarlyTicks;  // MG-5404
    return s;
}

std::string_view ingestOutcomeName(IngestOutcome o) {
    switch (o) {
        case IngestOutcome::Accepted: return "accepted";
        case IngestOutcome::Summarized: return "summarized";
        case IngestOutcome::Quarantined: return "quarantined";
    }
    return "quarantined";
}

namespace {
// The issues in the order of the issue text, cut to `limit`.
std::vector<IngestIssue> issuesToTell(std::vector<IngestIssue> issues, std::size_t limit = kIssueLineLimit) {
    std::stable_sort(issues.begin(), issues.end(), [](const IngestIssue& a, const IngestIssue& b) {
        if (a.code != b.code) return a.code < b.code;
        if (a.path != b.path) return a.path < b.path;
        return a.message < b.message;
    });
    if (issues.size() > limit) issues.resize(limit);
    return issues;
}
std::string issueLine(const IngestIssue& i) { return i.code + " " + i.path + ": " + i.message; }
}  // namespace

std::optional<std::size_t> issueEntryNumber(const std::string& path, std::string_view prefix) {
    if (path.rfind(prefix, 0) != 0) return std::nullopt;
    std::size_t at = prefix.size(), n = 0;
    const std::size_t first = at;
    for (; at < path.size() && at - first < 6 && path[at] >= '0' && path[at] <= '9'; ++at) n = n * 10 + static_cast<std::size_t>(path[at] - '0');
    if (at == first || (at < path.size() && path[at] != '/')) return std::nullopt;
    return n;
}

// MG-1144 (D1): the issue text without positions.
std::vector<std::string> formatIngestIssueLines(const std::vector<IngestIssue>& issues) {
    std::vector<std::string> lines;
    for (const auto& i : issuesToTell(issues)) lines.push_back(issueLine(i));
    return lines;
}

namespace {
// MG-4717: the privacy layer replaces a name in text only from 3 characters on (ai::replaceTrackNames).
constexpr std::size_t kMinNamedChars = 3;
// Whether a track's sent name may be written into a line: its name is unique in the song, the sent name has at least 3
// characters and the track has no private part (MG-4303; marks that can't be read count as private).
bool mayName(const Composition& song, const ai::SentTrackNames& names, std::size_t i) {
    return names.tracksNamed(song.tracks[i].name).size() == 1 && names.at(i).size() >= kMinNamedChars &&
           !trackHasPrivatePart(privateMarksOf(song), song.tracks[i].id);
}

struct EntryPlace {
    std::string text;       // issuePosition's text
    bool complete = false;  // section, track, bar and beat are all in it
};
EntryPlace entryPlace(const Composition& song, const Json& draft, const IngestIssue& issue) {
    const Json& patch = draft["patch"];
    struct Kind {
        std::string_view path;
        const Json& entries;
        std::string words;
    };
    const Kind kinds[] = {{"/patch/add/", patch["add"], "added note "},
                          {"/patch/remove/", patch["remove"], "removed note "},
                          {"/patch/modify/", patch["modify"], "changed note "},
                          {"/findings/", draft["findings"], "finding "}};
    for (const Kind& kind : kinds) {
        const auto number = issueEntryNumber(issue.path, kind.path);
        if (!number) continue;
        if (!kind.entries.isArray() || *number >= kind.entries.size()) return {};
        const Json& entry = kind.entries.asArray()[*number];
        // the bar (from 0) and beat (from 0) of the entry's own start or bar
        std::optional<int> bar, beat;
        if (entry["start"].isInt() && entry["start"].asInt() >= 0 && entry["start"].asInt() <= kMaxPatchTick) {
            const MusicalPosition p = song.timeMap.positionAt(entry["start"].asInt());
            bar = p.bar;
            beat = p.beat;
        } else if (entry["bar"].isInt() && entry["bar"].asInt() >= 1 && entry["bar"].asInt() <= 1'000'000) {
            bar = static_cast<int>(entry["bar"].asInt()) - 1;
        }
        std::string out = "counted from 0: " + kind.words + std::to_string(*number);
        bool sectionKnown = false, trackKnown = false;
        if (bar)
            for (std::size_t s = 0; s < song.sections.size(); ++s)
                if (*bar >= song.sections[s].startBar && *bar < song.sections[s].startBar + song.sections[s].bars) {
                    out += ", section " + std::to_string(s);
                    sectionKnown = true;
                    break;
                }
        if (entry["track"].isString()) {
            const ai::SentTrackNames names(song);
            // MG-4717: a track with a private part, or whose sent name has under 3 characters, is left out like a non-unique one
            if (const auto found = names.tracksNamed(entry["track"].asString()); found.size() == 1 && mayName(song, names, found.front())) {
                out += "; track " + names.at(found.front());
                trackKnown = true;
            }
        }
        if (bar) out += "; counted from 1: bar " + std::to_string(*bar + 1);
        if (beat) out += ", beat " + std::to_string(*beat + 1);
        return {out, sectionKnown && trackKnown && beat.has_value()};
    }
    return {};
}
}  // namespace

std::string issuePosition(const Composition& song, const Json& draft, const IngestIssue& issue) { return entryPlace(song, draft, issue).text; }

std::vector<std::string> formatIssueLinesWithPositions(const Composition& song, const Json& draft, const std::vector<IngestIssue>& issues) {
    std::vector<std::string> lines;
    for (const auto& i : issuesToTell(issues)) {
        const std::string position = issuePosition(song, draft, i);
        lines.push_back(issueLine(i) + (position.empty() ? "" : " (" + position + ")"));
    }
    return lines;
}

std::string windowTrackWords(const Composition& base, const WindowPlace& window) {
    // Never the window's name string (MG-4717 FR-002): the id finds the track, else no track is named.
    if (window.trackId == 0) return "the window's track";
    for (std::size_t i = 0; i < base.tracks.size(); ++i) {
        if (base.tracks[i].id != window.trackId) continue;
        const ai::SentTrackNames names(base);
        return mayName(base, names, i) ? names.at(i) : "track at position " + std::to_string(i) + " (counted from 0)";
    }
    return "the window's track";
}

std::vector<std::string> formatRepairIssueLines(const Composition& song, const Json& draft, const std::vector<IngestIssue>& issues, const WindowPlace& window) {
    const std::string place = "the window: counted from 0: section " + std::to_string(window.section) + "; track " +
                              windowTrackWords(song, window) + "; counted from 1: bar " + std::to_string(window.fromBar) +
                              ", beat 1 to the end of bar " + std::to_string(window.toBar);
    if (issues.empty()) return {formatUnparsableDraftLine() + " (" + place + ")"};
    std::vector<std::string> lines;
    for (const auto& i : issuesToTell(issues, issues.size())) {
        const EntryPlace entry = entryPlace(song, draft, i);
        std::string where = entry.text;
        if (!entry.complete) where += (where.empty() ? "" : "; ") + place;
        lines.push_back(issueLine(i) + " (" + where + ")");
    }
    return lines;
}

std::string formatUnparsableDraftLine() { return "ingest.json: the draft is not valid JSON"; }

namespace {
// The canonical issue set, given out of order so that the sort is part of the hash.
const std::vector<IngestIssue>& canonicalIssues() {
    static const std::vector<IngestIssue> issues = {
        {"ingest.track", "/patch/add/1/track", "unknown track"},
        {"ingest.pitch", "/patch/add/0/pitch", "pitch outside 0..127"},
        {"ingest.pitch", "/patch/add/0/pitch", "a pitch outside the track range"},
    };
    return issues;
}
std::string linesSha256(const std::vector<std::string>& lines) {
    std::string joined;
    for (std::size_t i = 0; i < lines.size(); ++i) joined += (i ? "\n" : "") + lines[i];
    return sha256Hex(joined);
}
}  // namespace

std::string issueTextFormatSha256() { return linesSha256(formatIngestIssueLines(canonicalIssues())); }

namespace {
// One track, one 4/4 section and two notes: one the song can place fully and one on a track it does not have.
Composition canonicalSong() {
    Composition song;
    song.tracks.resize(1);
    song.tracks[0].name = "Piano";
    song.sections.resize(1);
    song.sections[0].bars = 4;
    return song;
}
Json canonicalDraft() {
    NotePatch patch;
    patch.add = {{"Piano", 200, 0, 480, 90}, {"no_such_track", 60, 2640, 480, 90}};
    Json draft = Json::object();
    draft["patch"] = notePatchToJson(patch);
    return draft;
}
}  // namespace

std::string issueTextWithPositionsSha256() { return linesSha256(formatIssueLinesWithPositions(canonicalSong(), canonicalDraft(), canonicalIssues())); }

std::string repairIssueTextSha256() {
    // the canonical issues, one about the whole answer, and an answer that is not JSON
    Composition song = canonicalSong();
    song.tracks[0].id = 1;
    const WindowPlace window{0, "Piano", 1, 4, 1};
    std::vector<IngestIssue> issues = canonicalIssues();
    issues.push_back({"ingest.schema", "/patch", "a patch has add, remove and modify arrays"});
    std::vector<std::string> lines = formatRepairIssueLines(song, canonicalDraft(), issues, window);
    for (auto& line : formatRepairIssueLines(song, Json(), {}, window)) lines.push_back(std::move(line));
    // MG-4717: a second track of the same name (named by its position) and a window whose track is not in the song
    Composition twice = song;
    twice.tracks.push_back(twice.tracks[0]);
    twice.tracks[1].id = 2;
    for (auto& line : formatRepairIssueLines(twice, canonicalDraft(), issues, {0, "Piano", 1, 4, 2})) lines.push_back(std::move(line));
    for (auto& line : formatRepairIssueLines(song, Json(), {}, {0, "Piano", 1, 4, 3})) lines.push_back(std::move(line));
    return linesSha256(lines);
}

namespace {
// The role result schema for one id; claims only for /2 (MG-2216). With withClaims false the bytes equal the /1 schema.
Json roleResultSchemaFor(const char* id, bool withClaims) {
    Json finding = Json::object();
    finding["track"] = schemaString();
    finding["bar"] = schemaInt();
    finding["message"] = schemaString();
    Json add = Json::object();
    add["track"] = schemaString();
    add["pitch"] = schemaInt();
    add["start"] = schemaInt();
    add["duration"] = schemaInt();
    add["velocity"] = schemaInt();
    Json modify = Json::object();
    modify["id"] = schemaInt();
    modify["pitch"] = schemaInt();
    modify["start"] = schemaInt();
    modify["duration"] = schemaInt();
    modify["velocity"] = schemaInt();
    Json patch = Json::object();
    patch["add"] = arrayOf(closedObject(add, {"track", "pitch", "start", "duration", "velocity"}));
    patch["remove"] = arrayOf(schemaInt());
    patch["modify"] = arrayOf(closedObject(modify, {"id"}));
    Json schemaConst = Json::object();
    schemaConst["type"] = Json("string");
    Json en = Json::array();
    en.push(Json(id));
    schemaConst["enum"] = en;
    Json props = Json::object();
    props["schema"] = schemaConst;
    props["summary"] = schemaString();
    props["findings"] = arrayOf(closedObject(finding, {"bar", "message"}));
    props["patch"] = closedObject(patch, {"add", "remove", "modify"});
    if (withClaims) {
        Json claim = Json::object();
        claim["text"] = schemaString();
        claim["evidence"] = schemaString();
        claim["bar"] = schemaInt();
        claim["track"] = schemaString();
        props["claims"] = arrayOf(closedObject(claim, {"text", "evidence"}));
    }
    return closedObject(props, {"schema", "summary", "findings", "patch"});
}
}  // namespace

Json roleResultSchema() { return roleResultSchemaFor(kRoleResultSchemaId, false); }
Json roleResultSchemaV2() { return roleResultSchemaFor(kRoleResultSchemaIdV2, true); }

Json notePatchToJson(const NotePatch& p) {
    Json add = Json::array();
    for (const auto& a : p.add) {
        Json j = Json::object();
        j["track"] = Json(a.track);
        j["pitch"] = Json(a.pitch);
        j["start"] = Json(static_cast<std::int64_t>(a.start));
        j["duration"] = Json(static_cast<std::int64_t>(a.duration));
        j["velocity"] = Json(a.velocity);
        add.push(std::move(j));
    }
    std::vector<StableId> rem = p.remove;
    std::sort(rem.begin(), rem.end());
    Json remove = Json::array();
    for (auto id : rem) remove.push(Json(static_cast<std::int64_t>(id)));
    std::vector<NoteModify> mods = p.modify;
    std::stable_sort(mods.begin(), mods.end(), [](const NoteModify& a, const NoteModify& b) { return a.id < b.id; });
    Json modify = Json::array();
    for (const auto& m : mods) {
        Json j = Json::object();
        j["id"] = Json(static_cast<std::int64_t>(m.id));
        if (m.pitch) j["pitch"] = Json(*m.pitch);
        if (m.start) j["start"] = Json(static_cast<std::int64_t>(*m.start));
        if (m.duration) j["duration"] = Json(static_cast<std::int64_t>(*m.duration));
        if (m.velocity) j["velocity"] = Json(*m.velocity);
        modify.push(std::move(j));
    }
    Json out = Json::object();
    out["add"] = add;
    out["modify"] = modify;
    out["remove"] = remove;
    return out;
}

std::string notePatchHash(const NotePatch& p) { return sha256Hex(notePatchToJson(p).dump()); }

Result<NotePatch> notePatchFromJson(const Json& j) {
    using R = Result<NotePatch>;
    if (!j.isObject() || !j["add"].isArray() || !j["remove"].isArray() || !j["modify"].isArray())
        return R::fail("ingest.schema", "a patch has add, remove and modify arrays");
    NotePatch p;
    for (const auto& a : j["add"].asArray()) {
        if (!a.isObject() || !a["track"].isString() || !a["pitch"].isInt() || !a["start"].isInt() || !a["duration"].isInt() ||
            !a["velocity"].isInt())
            return R::fail("ingest.schema", "an addition has track, pitch, start, duration and velocity");
        p.add.push_back(NoteAdd{a["track"].asString(), static_cast<int>(std::clamp<std::int64_t>(a["pitch"].asInt(), -1, 1000)),
                                a["start"].asInt(), a["duration"].asInt(),
                                static_cast<int>(std::clamp<std::int64_t>(a["velocity"].asInt(), -1, 1000))});
    }
    for (const auto& r : j["remove"].asArray()) {
        if (!r.isInt() || r.asInt() < 1) return R::fail("ingest.schema", "a removal is a note id >= 1");
        p.remove.push_back(static_cast<StableId>(r.asInt()));
    }
    for (const auto& m : j["modify"].asArray()) {
        if (!m.isObject() || !m["id"].isInt() || m["id"].asInt() < 1) return R::fail("ingest.schema", "a modification names a note id >= 1");
        for (const char* k : {"pitch", "start", "duration", "velocity"})
            if (m.contains(k) && !m[k].isInt()) return R::fail("ingest.schema", "modified fields are integers");
        NoteModify x;
        x.id = static_cast<StableId>(m["id"].asInt());
        if (auto v = optInt(m, "pitch")) x.pitch = static_cast<int>(std::clamp<std::int64_t>(*v, -1, 1000));
        if (auto v = optInt(m, "start")) x.start = *v;
        if (auto v = optInt(m, "duration")) x.duration = *v;
        if (auto v = optInt(m, "velocity")) x.velocity = static_cast<int>(std::clamp<std::int64_t>(*v, -1, 1000));
        p.modify.push_back(x);
    }
    return p;
}

namespace {
// MG-2166: a proposed pitch outside the catalogued range of the track's own program (drums and role-default ranges are
// never used to refuse). MG-4131: in this song, so with its low tuning. Fixed text: the instrument's catalogue name and numbers only.
void instrumentRange(Issues& is, const std::string& path, const Composition& song, const Track& t, int pitch) {
    if (pitch < 0 || pitch > 127) return;
    const auto range = theory::noteRangeInSong(song, t.role, t.program);
    if (!range) return;
    const auto& p = *range;
    if (pitch >= p.low && pitch <= p.high) return;
    is.add("ingest.instrument_range", path, "pitch " + std::to_string(pitch) + " (" + theory::midiPitchName(pitch) + ") is outside " + p.name +
                                                " " + theory::midiPitchName(p.low) + ".." + theory::midiPitchName(p.high) + " (" +
                                                std::to_string(p.low) + ".." + std::to_string(p.high) + ")");
}
}  // namespace

IngestResult checkNotePatch(const Composition& base, const IngestScope& scope, const NotePatch& patch) {
    Issues is;
    if (patch.size() > kMaxPatchOps) {
        is.add("ingest.oversized", "/patch", "the patch has more than 512 operations");
        return quarantine(std::move(is));
    }
    const BaseIndex index(base);
    const ScopeCheck sc(base, scope);
    const ai::SentTrackNames names(base);  // MG-3551: an answer names a track as it was sent or as it is in the song
    std::vector<std::size_t> addTo;        // the track of each addition
    std::set<StableId> touched;
    for (std::size_t i = 0; i < patch.add.size(); ++i) {
        const auto& a = patch.add[i];
        const std::string path = idx("/patch/add", i);
        const auto found = names.tracksNamed(a.track);
        addTo.push_back(found.empty() ? 0 : found.front());
        if (found.empty())
            is.add("ingest.track", path + "/track", "the track does not exist in the base version");
        else if (found.size() > 1)
            is.add("ingest.track", path + "/track", "the track name is ambiguous in the base version");
        checkRanges(is, path, a.pitch, a.start, a.duration, a.velocity);
        if (found.size() == 1) instrumentRange(is, path + "/pitch", base, base.tracks[found.front()], a.pitch);
        if (a.start >= 0 && a.duration >= 1 && a.start <= kMaxPatchTick && a.duration <= kMaxPatchTick)
            sc.span(is, path, found.empty() ? a.track : base.tracks[found.front()].name, a.start, a.duration);
    }
    for (std::size_t i = 0; i < patch.remove.size(); ++i) {
        const std::string path = idx("/patch/remove", i);
        auto it = index.notes.find(patch.remove[i]);
        if (it == index.notes.end()) {
            is.add("ingest.note", path, "the note id does not exist in the base version");
            continue;
        }
        if (!touched.insert(patch.remove[i]).second) is.add("ingest.duplicate", path, "the note id appears more than once");
        const auto& t = base.tracks[it->second.track];
        const auto& n = t.notes[it->second.note];
        sc.span(is, path, t.name, n.start, n.duration);
    }
    for (std::size_t i = 0; i < patch.modify.size(); ++i) {
        const auto& m = patch.modify[i];
        const std::string path = idx("/patch/modify", i);
        auto it = index.notes.find(m.id);
        if (it == index.notes.end()) {
            is.add("ingest.note", path + "/id", "the note id does not exist in the base version");
            continue;
        }
        if (!touched.insert(m.id).second) is.add("ingest.duplicate", path + "/id", "the note id appears more than once");
        if (!m.pitch && !m.start && !m.duration && !m.velocity) is.add("ingest.schema", path, "a modification changes at least one field");
        checkRanges(is, path, m.pitch, m.start, m.duration, m.velocity);
        const auto& t = base.tracks[it->second.track];
        const auto& n = t.notes[it->second.note];
        if (m.pitch) instrumentRange(is, path + "/pitch", base, t, *m.pitch);
        sc.span(is, path, t.name, n.start, n.duration);
        const Tick ns = m.start.value_or(n.start), nd = m.duration.value_or(n.duration);
        if (ns >= 0 && nd >= 1 && ns <= kMaxPatchTick && nd <= kMaxPatchTick) sc.span(is, path, t.name, ns, nd);
    }
    if (!is.empty()) return quarantine(std::move(is));

    Composition cand = base;
    const std::set<StableId> removed(patch.remove.begin(), patch.remove.end());
    std::map<StableId, const NoteModify*> mods;
    std::set<StableId> written;  // MG-2166: notes the patch adds, moves or gives another pitch (MG-4131: not only another loudness)
    for (const auto& m : patch.modify) {
        mods[m.id] = &m;
        const auto& at = index.notes.at(m.id);
        const Note& before = base.tracks[at.track].notes[at.note];
        if (m.pitch.value_or(before.pitch) != before.pitch || m.start.value_or(before.start) != before.start) written.insert(m.id);
    }
    for (auto& t : cand.tracks) {
        std::vector<Note> kept;
        kept.reserve(t.notes.size());
        for (auto n : t.notes) {
            if (removed.count(n.id)) continue;
            if (auto it = mods.find(n.id); it != mods.end()) {
                const NoteModify& m = *it->second;
                if (m.pitch) n.pitch = *m.pitch;
                if (m.start) n.start = *m.start;
                if (m.duration) n.duration = *m.duration;
                if (m.velocity) n.velocity = *m.velocity;
            }
            kept.push_back(n);
        }
        t.notes = std::move(kept);
    }
    for (std::size_t i = 0; i < patch.add.size(); ++i) {
        const auto& a = patch.add[i];
        Note n;
        n.id = cand.allocateId();
        n.pitch = a.pitch;
        n.start = a.start;
        n.duration = a.duration;
        n.velocity = a.velocity;
        cand.tracks[addTo[i]].notes.push_back(n);
        written.insert(n.id);
    }
    for (auto& t : cand.tracks) t.sortEvents();
    // MG-2166: a note written by the patch on top of an identical note (same track, start and pitch).
    for (const auto& t : cand.tracks) {
        std::map<std::pair<Tick, int>, std::vector<StableId>> at;
        for (const auto& n : t.notes) at[{n.start, n.pitch}].push_back(n.id);
        for (const auto& [key, ids] : at)
            if (ids.size() > 1 && std::any_of(ids.begin(), ids.end(), [&](StableId id) { return written.count(id) > 0; }))
                is.add("ingest.duplicate_note", "/patch",
                       "the change leaves two notes on " + t.name + " at tick " + std::to_string(key.first) + " with pitch " + std::to_string(key.second),
                       key.first);
    }
    if (!is.empty()) return quarantine(std::move(is));

    IngestResult r;
    r.footprint = footprintOfScores(base, cand);
    countEarlyInFirstBar(scope, base, cand, r.footprint);
    sc.footprint(is, r.footprint);
    for (const auto& v : lockViolations(base, cand)) is.add("ingest.lock", "lock:" + v, "the change alters locked material");
    if (!is.empty()) {
        auto q = quarantine(std::move(is));
        q.footprint = r.footprint;
        return q;
    }
    r.patch = patch;
    for (auto& a : r.patch.add) a.track = names.songName(a.track);
    std::sort(r.patch.remove.begin(), r.patch.remove.end());
    std::stable_sort(r.patch.modify.begin(), r.patch.modify.end(), [](const NoteModify& a, const NoteModify& b) { return a.id < b.id; });
    r.resultHash = notePatchHash(r.patch);
    r.outcome = patch.empty() ? IngestOutcome::Summarized : IngestOutcome::Accepted;
    if (!patch.empty()) r.candidate = std::move(cand);
    return r;
}

IngestResult ingestRoleResultJson(const Composition& base, const IngestScope& scope, const Json& value) {
    Issues is;
    // MG-2216: the schema value picks /2; anything else is checked against /1 exactly as before.
    const bool v2 = value.isObject() && value.contains("schema") && value["schema"].isString() &&
                    value["schema"].asString() == kRoleResultSchemaIdV2;
    if (auto v = ai::validateJsonSchema(value, v2 ? roleResultSchemaV2() : roleResultSchema())) {
        is.add("ingest.schema", safePath(v->path, v2), kSchemaMsg);
        return quarantine(std::move(is));
    }
    const std::string summary = value["summary"].asString();
    if (summary.size() > kMaxSummaryBytes) is.add("ingest.oversized", "/summary", "the summary is longer than 2000 bytes");
    const auto& fs = value["findings"].asArray();
    if (fs.size() > kMaxFindings) is.add("ingest.oversized", "/findings", "more than 64 findings");
    const ScopeCheck sc(base, scope);
    const ai::SentTrackNames names(base);
    std::vector<Finding> findings;
    for (std::size_t i = 0; i < fs.size() && i < kMaxFindings; ++i) {
        const auto& f = fs[i];
        const std::string path = idx("/findings", i);
        Finding x;
        x.bar = static_cast<int>(std::clamp<std::int64_t>(f["bar"].asInt(), -1, 1'000'000));
        x.message = f["message"].asString();
        x.track = f["track"].asString();
        if (x.message.empty() || x.message.size() > kMaxFindingBytes) is.add("ingest.finding", path + "/message", "a finding message has 1..500 bytes");
        if (x.track.size() > kMaxIngestTrackNameBytes) is.add("ingest.finding", path + "/track", "a finding track name has at most 64 bytes");
        if (!sc.barInScope(x.bar)) is.add("ingest.finding", path + "/bar", "the finding points outside the task scope");
        const auto found = names.tracksNamed(x.track);
        if (!x.track.empty() && (found.empty() || !sc.trackInScope(base.tracks[found.front()].name)))
            is.add("ingest.finding", path + "/track", "the finding names a track outside the task scope");
        x.message = cleanText(x.message);
        x.track = cleanText(x.track);
        findings.push_back(std::move(x));
    }
    std::vector<Claim> claims;  // MG-2216
    if (v2 && value.contains("claims")) {
        const auto& cs = value["claims"].asArray();
        if (cs.size() > kMaxClaims) is.add("ingest.oversized", "/claims", "more than 64 claims");
        for (std::size_t i = 0; i < cs.size() && i < kMaxClaims; ++i) {
            const auto& c = cs[i];
            const std::string path = idx("/claims", i);
            Claim x;
            x.text = c["text"].asString();
            x.evidence = c["evidence"].asString();
            if (c.contains("track")) x.track = c["track"].asString();
            if (c.contains("bar")) x.bar = static_cast<int>(std::clamp<std::int64_t>(c["bar"].asInt(), -1, 1'000'000));
            if (x.text.empty() || x.text.size() > kMaxFindingBytes) is.add("ingest.claim", path + "/text", "a claim text has 1..500 bytes");
            if (x.evidence.empty() || x.evidence.size() > kMaxFindingBytes)
                is.add("ingest.claim", path + "/evidence", "a claim evidence has 1..500 bytes");
            if (x.track.size() > kMaxIngestTrackNameBytes) is.add("ingest.claim", path + "/track", "a claim track name has at most 64 bytes");
            if (x.bar && !sc.barInScope(*x.bar)) is.add("ingest.claim", path + "/bar", "the claim points outside the task scope");
            const auto found = names.tracksNamed(x.track);
            if (!x.track.empty() && (found.empty() || !sc.trackInScope(base.tracks[found.front()].name)))
                is.add("ingest.claim", path + "/track", "the claim names a track outside the task scope");
            x.text = cleanText(x.text);
            x.evidence = cleanText(x.evidence);
            x.track = cleanText(x.track);
            claims.push_back(std::move(x));
        }
    }
    auto patch = notePatchFromJson(value["patch"]);
    if (!patch.ok()) is.add(patch.error().code, "/patch", patch.error().message);
    // MG-2534: a built-in role that does not propose changes is refused a note patch whatever tools it was offered.
    if (patch.ok() && !patch.value().empty() && !roleMayPropose(scope.role))
        is.add("ingest.role_action", "/patch", "this role does not propose changes");
    if (!is.empty()) return quarantine(std::move(is));
    IngestResult r = checkNotePatch(base, scope, patch.value());
    if (!r.ok()) return r;
    r.summary = cleanText(summary);
    r.findings = std::move(findings);
    r.claims = std::move(claims);
    return r;
}

IngestResult ingestRoleResult(const Composition& base, const IngestScope& scope, const ai::StructuredRequest& request,
                              const ai::StructuredResponse& response, const IngestOptions& options) {
    Issues is;
    if (!response.ok) {
        is.add("ingest.provider", response.failure.code, "the provider response is a failure");
        return quarantine(std::move(is));
    }
    if (response.stopReason != ai::StopReason::EndTurn && response.stopReason != ai::StopReason::None) {
        is.add("ingest.provider", ai::stopReasonName(response.stopReason), "the response did not end normally");
        return quarantine(std::move(is));
    }
    if (auto denial = ai::isolateResponse(request, response, options.isolation)) {
        is.add("ingest.isolation", denial->code, "the response failed response isolation");
        return quarantine(std::move(is));
    }
    if (!response.toolCalls.empty()) {
        is.add("ingest.tool_call", "/tool_calls", "a final role result carries no tool calls");
        return quarantine(std::move(is));
    }
    auto parsed = ai::parseStructuredReply(response.text, request.outputSchema.has_value(), options.structured);
    if (!parsed.ok()) {
        is.add("ingest.parse", parsed.error().code, "the response is not one well-formed JSON result");
        return quarantine(std::move(is));
    }
    return ingestRoleResultJson(base, scope, parsed.value());
}

ai::SemanticValidator roleResultValidator(Composition base, IngestScope scope) {
    return [base = std::move(base), scope = std::move(scope)](const Json& value) -> std::optional<std::string> {
        const IngestResult r = ingestRoleResultJson(base, scope, value);
        if (r.ok()) return std::nullopt;
        const auto& first = r.issues.front();
        return first.code + " " + first.path + ": " + first.message;
    };
}

NotePatch patchBetween(const Composition& base, const Composition& candidate) {
    struct Where {
        std::string track;
        const Note* note = nullptr;
    };
    std::map<StableId, Where> before, after;
    for (const auto& t : base.tracks)
        for (const auto& n : t.notes) before[n.id] = Where{t.name, &n};
    for (const auto& t : candidate.tracks)
        for (const auto& n : t.notes) after[n.id] = Where{t.name, &n};
    NotePatch p;
    for (const auto& t : candidate.tracks)
        for (const auto& n : t.notes) {
            auto it = before.find(n.id);
            if (it == before.end() || it->second.track != t.name) p.add.push_back(NoteAdd{t.name, n.pitch, n.start, n.duration, n.velocity});
        }
    for (const auto& [id, w] : before) {
        auto it = after.find(id);
        if (it == after.end() || it->second.track != w.track) {
            p.remove.push_back(id);
            continue;
        }
        const Note& a = *w.note;
        const Note& b = *it->second.note;
        NoteModify m;
        m.id = id;
        if (a.pitch != b.pitch) m.pitch = b.pitch;
        if (a.start != b.start) m.start = b.start;
        if (a.duration != b.duration) m.duration = b.duration;
        if (a.velocity != b.velocity) m.velocity = b.velocity;
        if (m.pitch || m.start || m.duration || m.velocity) p.modify.push_back(m);
    }
    return p;
}

ToolRunVerdict ingestToolRun(ws::WorkspaceService& song, const ws::Snapshot& base, const IngestScope& scope,
                             const std::vector<ai::ToolDefinition>& offered, const std::vector<ai::ChatTurn>& transcript,
                             const std::vector<StagedCandidateRef>& staged, const IngestOptions& options) {
    Issues is;
    ToolRunVerdict v;
    ai::StructuredRequest offeredRequest;
    offeredRequest.tools = offered;
    std::set<std::string> callIds, answered;
    std::size_t callNo = 0, resultNo = 0;
    for (const auto& turn : transcript) {
        if (!turn.toolCalls.empty()) {
            ai::StructuredResponse r;
            r.ok = true;
            r.text = turn.text;
            r.toolCalls = turn.toolCalls;
            r.stopReason = ai::StopReason::ToolUse;
            if (auto f = ai::validateToolCalls(turn.toolCalls)) is.add("ingest.tool_call", "tool:" + std::to_string(callNo), "malformed tool calls");
            if (auto d = ai::isolateResponse(offeredRequest, r, options.isolation))
                is.add("ingest.tool_call", "tool:" + std::to_string(callNo), "a tool call failed response isolation (" + d->code + ")");
            for (const auto& c : turn.toolCalls) {
                ++v.callsChecked;
                ++callNo;
                if (!callIds.insert(c.id).second) is.add("ingest.tool_call", "tool:" + std::to_string(callNo - 1), "a tool call id is reused");
            }
        }
        for (const auto& res : turn.toolResults) {
            ++v.resultsChecked;
            const std::string path = "result:" + std::to_string(resultNo++);
            if (!callIds.count(res.toolUseId) || !answered.insert(res.toolUseId).second)
                is.add("ingest.tool_result", path, "a tool result does not answer exactly one earlier tool call");
            ai::StructuredResponse r;
            r.ok = true;
            r.text = res.content;
            r.stopReason = ai::StopReason::EndTurn;
            if (auto d = ai::isolateResponse(ai::StructuredRequest{}, r, options.isolation))
                is.add("ingest.tool_result", path, "a tool result failed response isolation (" + d->code + ")");
        }
    }
    if (!transcript.empty() && !transcript.back().toolCalls.empty() && transcript.back().toolResults.empty())
        is.add("ingest.tool_call", "tool:" + std::to_string(callNo == 0 ? 0 : callNo - 1), "the run ended with unanswered tool calls");

    const std::string baseToken = base.token.str();
    std::vector<StagedCandidateCheck> checks;
    for (const auto& ref : staged) {
        StagedCandidateCheck c;
        c.ref = ref;
        const std::string path = "proposal:" + std::to_string(checks.size());
        auto rev = ws::RevisionId::parse(ref.revision);
        if (!rev.ok()) {
            is.add("ingest.proposal", path, "the staged candidate revision id is malformed");
            checks.push_back(std::move(c));
            continue;
        }
        auto env = ws::loadStoredCandidate(song, rev.value(), ref.hash);
        auto snap = song.snapshotAt(ref.revision);
        if (!env.ok() || !snap.ok()) {
            is.add("ingest.proposal", path, "the staged candidate cannot be loaded or its hash does not match");
            checks.push_back(std::move(c));
            continue;
        }
        bool ok = true;
        const auto& s = snap.value();
        if (s.branch.kind == ws::BranchKind::Main || s.branch.name != ref.branch) {
            is.add("ingest.proposal", path, "the staged candidate is not on its own draft branch");
            ok = false;
        }
        if (s.revision.parents.empty() || s.revision.parents.front() != base.revision.id || ref.baseToken != baseToken) {
            is.add("ingest.proposal", path, "the staged candidate was not prepared against the task base version");
            ok = false;
        }
        const Composition& cand = env.value().score;
        c.patch = patchBetween(base.envelope.score, cand);
        c.resultHash = notePatchHash(c.patch);
        c.footprint = footprintOfScores(base.envelope.score, cand);
        Issues local;
        IngestResult pr = checkNotePatch(base.envelope.score, scope, c.patch);
        for (auto& i : pr.issues) local.add(i.code, path + i.path, i.message);
        if (pr.issues.empty()) countEarlyInFirstBar(scope, base.envelope.score, cand, c.footprint);  // MG-5404
        ScopeCheck(base.envelope.score, scope).footprint(local, c.footprint);
        for (const auto& lv : lockViolations(base.envelope.score, cand)) local.add("ingest.lock", path + "/lock:" + lv, "the change alters locked material");
        for (const auto& lv : heardOtherwiseKeys(base.envelope.score, cand))  // MG-3561
            local.add("ingest.lock", path + "/lock:" + lv, "the change would let locked bars be heard with another tempo, metre, key or controller value");
        if (env.value().constraints != base.envelope.constraints) local.add("ingest.scope", path, "the candidate changes the song constraints");
        for (auto& i : local.list) is.add(i.code, i.path, i.message);
        c.valid = ok && local.empty();
        checks.push_back(std::move(c));
    }
    v.issues = std::move(is.list);
    if (v.issues.empty()) {
        v.outcome = checks.empty() ? IngestOutcome::Summarized : IngestOutcome::Accepted;
        v.staged = std::move(checks);
    } else {
        v.outcome = IngestOutcome::Quarantined;
        v.withheld = std::move(checks);
    }
    return v;
}

namespace {

Json issuesJson(const std::vector<IngestIssue>& issues) {
    Json a = Json::array();
    for (const auto& i : issues) {
        Json j = Json::object();
        j["code"] = Json(i.code);
        j["path"] = Json(i.path.size() > 200 ? i.path.substr(0, 200) : i.path);
        a.push(std::move(j));
    }
    return a;
}

Json footprintJson(const Footprint& fp) {
    Json a = Json::array();
    for (const auto& d : fp.describe()) {
        if (a.size() >= 256) break;
        a.push(Json(d.size() > 200 ? d.substr(0, 200) : d));
    }
    return a;
}

Status appendTaskEvent(ws::WorkspaceStore& store, ws::IdGenerator& ids, const ws::TaskId& task, const Json& payload, ws::UtcTime at) {
    if (task.isNull()) return Status::fail("ingest.task", "a task id is required");
    std::string text = payload.dump();
    if (text.size() > 16384) return Status::fail("ingest.event", "the outcome record exceeds 16 KiB");
    auto id = ids.next<ws::IdKind::Event>();
    if (!id.ok()) return id.error();
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    auto row = tx.value()->task(task);  // outcomes are recorded only on durable tasks (MG-359)
    if (!row.ok()) return row.error();
    if (!row.value()) return Status::fail("orch.session.not_found", "no task " + task.str());
    if (auto s = tx.value()->appendEvent(ws::EventRecord{id.value(), kTaskResultEventKind, task.str(), std::move(text), at}); !s.ok()) return s;
    return tx.value()->commit();
}

}  // namespace

Json ingestionEventPayload(const IngestResult& r) {
    Json p = Json::object();
    p["schema"] = Json(kTaskResultEventSchema);
    p["kind"] = Json("result");
    p["outcome"] = Json(std::string(ingestOutcomeName(r.outcome)));
    p["issueCount"] = Json(static_cast<std::int64_t>(r.issues.size()));
    p["issues"] = issuesJson(r.issues);
    p["resultHash"] = r.resultHash.empty() ? Json() : Json(r.resultHash);
    p["operations"] = Json(static_cast<std::int64_t>(r.patch.size()));
    p["findings"] = Json(static_cast<std::int64_t>(r.findings.size()));
    p["footprint"] = footprintJson(r.footprint);
    return p;
}

Json toolRunEventPayload(const ToolRunVerdict& v) {
    Json p = Json::object();
    p["schema"] = Json(kTaskResultEventSchema);
    p["kind"] = Json("tool_run");
    p["outcome"] = Json(std::string(ingestOutcomeName(v.outcome)));
    p["issueCount"] = Json(static_cast<std::int64_t>(v.issues.size()));
    p["issues"] = issuesJson(v.issues);
    p["calls"] = Json(static_cast<std::int64_t>(v.callsChecked));
    p["results"] = Json(static_cast<std::int64_t>(v.resultsChecked));
    auto refs = [](const std::vector<StagedCandidateCheck>& cs) {
        Json a = Json::array();
        for (const auto& c : cs) {
            Json j = Json::object();
            j["revision"] = Json(ws::RevisionId::parse(c.ref.revision).ok() ? c.ref.revision : std::string("invalid"));
            j["resultHash"] = c.resultHash.empty() ? Json() : Json(c.resultHash);
            a.push(std::move(j));
        }
        return a;
    };
    p["staged"] = refs(v.staged);
    p["withheld"] = refs(v.withheld);
    return p;
}

Status recordIngestion(ws::WorkspaceStore& store, ws::IdGenerator& ids, const ws::TaskId& task, const IngestResult& r, ws::UtcTime at) {
    return appendTaskEvent(store, ids, task, ingestionEventPayload(r), at);
}

Status recordToolRun(ws::WorkspaceStore& store, ws::IdGenerator& ids, const ws::TaskId& task, const ToolRunVerdict& v, ws::UtcTime at) {
    return appendTaskEvent(store, ids, task, toolRunEventPayload(v), at);
}

}  // namespace mg::orch
