// MG-4131: see include/midigenesis/orchestration/refused_answer.h.
#include "midigenesis/orchestration/refused_answer.h"

#include <algorithm>
#include <string_view>
#include <utility>

#include "midigenesis/ai/sent_names.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/theory/theory.h"

namespace mg::orch {

namespace {

constexpr const char* kUnknownTrack = "a track that this song does not have";
constexpr std::size_t kMaxNameBytes = 60;        // of a track name in a sentence
constexpr std::size_t kMaxRecordBytes = 16384;   // an event of the workspace is not larger

std::string shortName(const std::string& name) {
    if (name.size() <= kMaxNameBytes) return name;
    std::size_t end = kMaxNameBytes;
    while (end > 0 && (static_cast<unsigned char>(name[end]) & 0xC0) == 0x80) --end;  // not inside a UTF-8 character
    return name.substr(0, end) + "...";
}

std::string pitchText(int pitch) {
    return pitch < 0 || pitch > 127 ? "pitch " + std::to_string(pitch) : theory::midiPitchName(pitch) + " (" + std::to_string(pitch) + ")";
}

struct Found {
    const Track* track = nullptr;
    const Note* note = nullptr;
};
Found noteWithId(const Composition& song, StableId id) {
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) return {&t, &n};
    return {};
}

const Track* trackOf(const Composition& song, const ai::SentTrackNames& names, const std::string& name) {
    const auto found = names.tracksNamed(name);
    return found.empty() ? nullptr : &song.tracks[found.front()];
}

std::string place(const Composition& song, const std::string& track, std::optional<Tick> at) {
    if (!at || *at < 0 || *at > kMaxPatchTick) return track;
    const MusicalPosition p = song.timeMap.positionAt(*at);
    return track + ", bar " + std::to_string(p.bar + 1) + ", beat " + std::to_string(p.beat + 1);
}

// The number behind one of the two spellings of a path: "/patch/add/3/pitch" and "/add/3".
std::optional<std::size_t> entry(const std::string& path, const std::string& kind) {
    if (auto n = issueEntryNumber(path, "/patch/" + kind + "/")) return n;
    return issueEntryNumber(path, "/" + kind + "/");
}

// Track, bar and beat of the note that an issue is about; "" when the issue is not about one note.
std::string issuePlace(const Composition& song, const ai::SentTrackNames& names, const NotePatch& patch, const IngestIssue& issue) {
    if (auto i = entry(issue.path, "add"); i && *i < patch.add.size()) {
        const NoteAdd& a = patch.add[*i];
        const Track* t = trackOf(song, names, a.track);
        return place(song, t ? shortName(t->name) : kUnknownTrack, a.start);
    }
    StableId id = 0;
    std::optional<Tick> moved;
    if (auto i = entry(issue.path, "modify"); i && *i < patch.modify.size()) {
        id = patch.modify[*i].id;
        moved = patch.modify[*i].start;
    } else if (auto r = entry(issue.path, "remove"); r && *r < patch.remove.size()) {
        id = patch.remove[*r];
    }
    const Found f = noteWithId(song, id);
    return f.note ? place(song, shortName(f.track->name), moved ? *moved : f.note->start) : std::string();
}

std::vector<std::string> noteLines(const Composition& song, const NotePatch& patch) {
    const ai::SentTrackNames names(song);
    std::vector<std::string> out;
    const auto full = [&out] { return out.size() >= kMaxRefusedNoteLines; };
    for (const auto& a : patch.add) {
        if (full()) return out;
        const Track* t = trackOf(song, names, a.track);
        out.push_back("add " + place(song, t ? shortName(t->name) : kUnknownTrack, a.start) + ": " + pitchText(a.pitch) + ", " +
                      std::to_string(a.duration) + " ticks, velocity " + std::to_string(a.velocity));
    }
    for (const auto& m : patch.modify) {
        if (full()) return out;
        const Found f = noteWithId(song, m.id);
        if (!f.note) {
            out.push_back("change a note that this song does not have");
            continue;
        }
        std::string line = "change " + place(song, shortName(f.track->name), f.note->start) + ", " + pitchText(f.note->pitch) + ":";
        if (m.pitch) line += " to " + pitchText(*m.pitch);
        if (m.start) line += " moved to " + place(song, "tick " + std::to_string(*m.start), m.start);
        if (m.duration) line += " " + std::to_string(*m.duration) + " ticks long";
        if (m.velocity) line += " velocity " + std::to_string(*m.velocity);
        out.push_back(std::move(line));
    }
    for (StableId id : patch.remove) {
        if (full()) return out;
        const Found f = noteWithId(song, id);
        out.push_back(f.note ? "remove " + place(song, shortName(f.track->name), f.note->start) + ": " + pitchText(f.note->pitch)
                             : std::string("remove a note that this song does not have"));
    }
    return out;
}

Json texts(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

std::vector<std::string> textsFrom(const Json& j) {
    std::vector<std::string> out;
    if (j.isArray())
        for (const auto& s : j.asArray()) out.push_back(s.asString());
    return out;
}

}  // namespace

std::vector<std::string> refusalReasons(const Composition& song, const NotePatch* patch, const std::vector<IngestIssue>& issues) {
    if (issues.empty()) return {"the answer changes no note"};
    const ai::SentTrackNames names(song);
    std::vector<std::string> out;
    for (const auto& i : issues) {
        if (out.size() >= kMaxRefusalReasons) break;
        std::string what = i.message;
        if (i.code == "ingest.instrument_range") std::replace(what.begin(), what.end(), '_', ' ');  // "drop c guitar"
        std::string where = patch ? issuePlace(song, names, *patch, i) : std::string();
        if (where.empty() && i.at) where = place(song, "in the song", i.at);
        std::string line = where.empty() ? what : where + ": " + what;
        if (std::find(out.begin(), out.end(), line) == out.end()) out.push_back(std::move(line));  // two notes of one beat: said once
    }
    return out;
}

std::string refusalText(const std::vector<std::string>& reasons) {
    std::string t;
    for (std::size_t i = 0; i < reasons.size() && i < kShownRefusalReasons; ++i) t += (i ? "; " : "") + reasons[i];
    if (reasons.size() > kShownRefusalReasons) t += "; and " + std::to_string(reasons.size() - kShownRefusalReasons) + " more";
    return t;
}

std::string RefusedAnswer::text() const {
    std::string t = title + " - " + ws::formatUtc(at) + " - " + refusalText(reasons);
    if (!notes) return t + " - no notes could be read" + (mock ? " (mock)" : "");
    const std::size_t n = notes->size();
    return t + " - " + std::to_string(n) + (n == 1 ? " note change kept" : " note changes kept") + (mock ? " (mock)" : "");
}

RefusedAnswer describeRefusedAnswer(const Composition& song, const Json& answer, const std::vector<IngestIssue>& issues) {
    RefusedAnswer out;
    out.code = issues.empty() ? "ingest.refused" : issues.front().code;
    if (auto patch = notePatchFromJson(answer["patch"]); patch.ok()) out.notes = std::move(patch).take();
    out.reasons = refusalReasons(song, out.notes ? &*out.notes : nullptr, issues);
    out.more = issues.size() > out.reasons.size() ? issues.size() - out.reasons.size() : 0;
    if (!out.notes) return out;
    out.lines = noteLines(song, *out.notes);
    const ai::SentTrackNames names(song);
    for (auto& a : out.notes->add) {
        const Track* t = trackOf(song, names, a.track);
        a.track = t ? t->name : std::string();
    }
    return out;
}

Status keepRefusedAnswer(ws::WorkspaceService& song, ws::IdGenerator& ids, const RefusedAnswer& r, ws::UtcTime at) {
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    auto tx = song.store().write();
    if (!tx.ok()) return tx.error();
    Json j = Json::object();
    j["schema"] = Json(kRefusedAnswerSchema);
    j["of"] = Json(r.of);
    j["title"] = Json(r.title);
    j["code"] = Json(r.code);
    j["reasons"] = texts(r.reasons);
    j["more"] = Json(static_cast<std::int64_t>(r.more));
    j["model"] = Json(r.model);
    j["mock"] = Json(r.mock);
    j["notes"] = Json(nullptr);
    if (r.notes) {  // up to 512 changes: larger than an event may be, so the event holds the hash of their content
        const std::string bytes = notePatchToJson(*r.notes).dump();
        auto put = tx.value()->writeBlobs().put(ws::BlobKind::Patch, bytes);
        if (!put.ok()) return put.error();
        j["notes"] = Json(put.value().ref.hash);
    }
    // The words are a help for reading; the notes themselves are complete. They are shortened rather than not kept.
    std::vector<std::string> lines = r.lines;
    j["lines"] = texts(lines);
    while (!lines.empty() && j.dump().size() > kMaxRecordBytes) {
        lines.pop_back();
        j["lines"] = texts(lines);
    }
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kRefusedAnswerEvent, r.task.str(), j.dump(), at}); !s.ok()) return s;
    return tx.value()->commit();
}

Result<RefusedAnswerList> refusedAnswers(ws::WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto evs = rd.value()->events(kMaxCandidateEventsScanned);
    if (!evs.ok()) return evs.error();
    RefusedAnswerList out;
    for (const auto& e : evs.value()) {
        if (e.kind != kRefusedAnswerEvent) continue;
        auto j = Json::parse(e.payload);
        auto task = ws::TaskId::parse(e.subject.value_or(""));
        if (!j.ok() || !j.value().isObject() || !task.ok()) {
            ++out.unreadable;
            continue;
        }
        const Json& p = j.value();
        RefusedAnswer r;
        r.id = e.id.str();
        r.of = p["of"].asString();
        r.task = task.value();
        r.title = p["title"].asString();
        r.code = p["code"].asString();
        r.reasons = textsFrom(p["reasons"]);
        r.more = static_cast<std::size_t>(std::max<std::int64_t>(0, p["more"].asInt(0)));
        r.lines = textsFrom(p["lines"]);
        r.model = p["model"].asString();
        r.mock = p["mock"].asBool();
        r.at = e.createdAt;
        if (p["notes"].isString()) {
            auto bytes = rd.value()->blobs().get(p["notes"].asString(), ws::BlobKind::Patch);
            auto notes = bytes.ok() ? Json::parse(bytes.value(), Json::ownTextLimits(ws::kMaxBlobBytes)) : Result<Json>(bytes.error());
            auto patch = notes.ok() ? notePatchFromJson(notes.value()) : Result<NotePatch>(notes.error());
            if (patch.ok()) r.notes = std::move(patch).take();
            else ++out.unreadable;
        }
        out.answers.push_back(std::move(r));
    }
    return out;
}

std::string refusedAnswerPlace(int answers, int withNotes) {
    if (answers <= 0) return {};
    const std::string where = "AI activity, Refused AI answers";
    if (withNotes <= 0)
        return (answers == 1 ? "The reason is kept: " : "The reasons are kept: ") + where + "; no notes could be read. Nothing was sent again.";
    return (answers == 1 ? std::string("The answer is kept: ") : std::to_string(answers) + " refused answers are kept: ") + where + ". Nothing was sent again.";
}

}  // namespace mg::orch
