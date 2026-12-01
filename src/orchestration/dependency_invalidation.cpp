// Dependency invalidation (MG-364). See include/midigenesis/orchestration/dependency_invalidation.h.
#include "midigenesis/orchestration/dependency_invalidation.h"

#include <algorithm>
#include <map>
#include <tuple>

#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/footprint.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

namespace {

int barOf(const Composition& c, Tick t) { return c.timeMap.tickToBar(t).bar + 1; }

Json idsJson(bool all, const std::vector<std::string>& ids) {
    if (all) return Json("all");
    Json a = Json::array();
    for (const auto& i : ids) a.push(Json(i));
    return a;
}
bool idsFrom(const Json& j, bool& all, std::vector<std::string>& ids) {
    all = false;
    ids.clear();
    if (j.isString() && j.asString() == "all") {
        all = true;
        return true;
    }
    if (!j.isArray() || j.size() > kMaxReadIds) return false;
    for (const auto& x : j.asArray()) {
        if (!x.isString() || x.asString().empty()) return false;
        ids.push_back(x.asString());
    }
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    return true;
}

std::string barsText(const std::set<int>& bars) {
    std::string s = "bars";
    std::size_t n = 0;
    for (int b : bars) {
        if (n++ == 16) {
            s += " ...";
            break;
        }
        s += " " + std::to_string(b);
    }
    return s;
}

bool lockTouches(const LockChange& l, const ReadRegion& region) {
    if (l.bars.empty()) return true;  // a whole track (every bar)
    for (int b : l.bars)
        if (region.contains(b)) return true;
    return false;
}

std::set<int> sectionBars(const Section& s) {
    std::set<int> out;
    for (int b = s.startBar + 1; b <= s.startBar + s.bars; ++b) out.insert(b);
    return out;
}

Json reasonsJson(const std::vector<StaleReason>& rs) {
    Json a = Json::array();
    for (const auto& r : rs) {
        Json j = Json::object();
        j["kind"] = Json(r.kind);
        j["detail"] = Json(r.detail);
        a.push(std::move(j));
    }
    return a;
}

Result<std::vector<StaleLabel>> labelsFrom(ws::StoreReader& rd, const ws::TaskId& task) {
    using L = Result<std::vector<StaleLabel>>;
    auto events = rd.events(kMaxCandidateEventsScanned);
    if (!events.ok()) return events.error();
    std::vector<StaleLabel> out;
    const std::string subject = task.str();
    const auto& evs = events.value();
    for (auto it = evs.rbegin(); it != evs.rend(); ++it) {
        const bool isTask = it->kind == kTaskStaleEvent, isCand = it->kind == kCandidateStaleEvent;
        if ((!isTask && !isCand) || it->subject.value_or("") != subject) continue;
        auto p = Json::parse(it->payload);
        if (!p.ok() || p.value()["schema"].asString() != kStaleSchema) return L::fail("orch.stale.json", "a stale label is malformed");
        auto rev = ws::RevisionId::parse(p.value()["causingRevision"].asString());
        if (!rev.ok()) return L::fail("orch.stale.json", "a stale label names no revision");
        StaleLabel l;
        l.kind = isTask ? InvalidationSubject::Kind::Task : InvalidationSubject::Kind::Candidate;
        l.task = task;
        l.record = p.value()["record"].asString();
        l.causingRevision = rev.value();
        for (const auto& r : p.value()["reasons"].asArray()) l.reasons.push_back(StaleReason{r["kind"].asString(), r["detail"].asString()});
        out.push_back(std::move(l));
    }
    return out;
}

}  // namespace

ReadSet defaultReadSet(std::string_view kind, const ReadRegion& region) {
    ReadSet r;
    r.region = region;
    r.allConstraints = true;
    if (kind == "harmony") {
        r.plan = true;
        r.locks = true;
    } else if (kind == "motif") {
        r.plan = true;
        r.harmony = true;
        r.locks = true;
    } else if (kind == "bass" || kind == "rhythm" || kind == "orchestration" || kind == "expression") {
        r.harmony = true;
        r.allMotifs = true;
        r.locks = true;
        r.notes = true;
    } else {  // form, review and unknown kinds read everything
        r.plan = true;
        r.harmony = true;
        r.allMotifs = true;
        r.locks = true;
        r.notes = true;
    }
    return r;
}

ReadSet readSetFor(const SessionTaskView& task) {
    if (auto j = Json::parse(task.record.readSet); j.ok() && j.value().isObject())
        if (auto r = readSetFromJson(j.value()); r.ok()) return r.value();
    const ReadRegion region = task.region.song ? ReadRegion::wholeSong() : ReadRegion::bars(task.region.fromBar, task.region.toBar);
    return defaultReadSet(taskKindName(task.kind), region);
}

Json readSetToJson(const ReadSet& r) {
    Json region = Json::object();
    region["song"] = Json(r.region.song);
    if (!r.region.song) {
        region["from"] = Json(r.region.fromBar);
        region["to"] = Json(r.region.toBar);
    }
    Json j = Json::object();
    j["schema"] = Json(kReadSetSchema);
    j["region"] = region;
    j["plan"] = Json(r.plan);
    j["constraints"] = idsJson(r.allConstraints, r.constraints);
    j["harmony"] = Json(r.harmony);
    j["locks"] = Json(r.locks);
    j["motifs"] = idsJson(r.allMotifs, r.motifs);
    j["notes"] = r.notes ? (r.noteTracks.empty() ? Json("all") : idsJson(false, r.noteTracks)) : Json();
    Json cells = Json::array();
    for (const auto& [t, b] : r.noteCells) {
        Json c = Json::object();
        c["track"] = Json(t);
        c["bar"] = Json(b);
        cells.push(std::move(c));
    }
    j["cells"] = cells;
    return j;
}

Result<ReadSet> readSetFromJson(const Json& j) {
    using R = Result<ReadSet>;
    auto bad = [](const char* what) { return R::fail("orch.reads.json", std::string("malformed read set: ") + what); };
    if (!j.isObject() || j["schema"].asString() != kReadSetSchema) return bad("schema");
    ReadSet r;
    const auto& region = j["region"];
    if (!region.isObject() || !region["song"].isBool()) return bad("region");
    r.region.song = region["song"].asBool();
    if (!r.region.song) {
        if (!region["from"].isInt() || !region["to"].isInt()) return bad("region bars");
        r.region.fromBar = static_cast<int>(region["from"].asInt());
        r.region.toBar = static_cast<int>(region["to"].asInt());
        if (r.region.fromBar < 1 || r.region.toBar < r.region.fromBar) return bad("region bars");
    }
    for (const char* k : {"plan", "harmony", "locks"})
        if (!j[k].isBool()) return bad(k);
    r.plan = j["plan"].asBool();
    r.harmony = j["harmony"].asBool();
    r.locks = j["locks"].asBool();
    if (!idsFrom(j["constraints"], r.allConstraints, r.constraints)) return bad("constraints");
    if (!idsFrom(j["motifs"], r.allMotifs, r.motifs)) return bad("motifs");
    const auto& notes = j["notes"];
    if (!notes.isNull()) {
        bool all = false;
        if (!idsFrom(notes, all, r.noteTracks)) return bad("notes");
        r.notes = true;
        if (all) r.noteTracks.clear();
    }
    if (j.contains("cells")) {
        if (!j["cells"].isArray()) return bad("cells");
        for (const auto& c : j["cells"].asArray()) {
            if (!c["track"].isString() || !c["bar"].isInt()) return bad("cells");
            r.noteCells.insert({c["track"].asString(), static_cast<int>(c["bar"].asInt())});
        }
    }
    return r;
}

UpstreamChange upstreamChange(const ws::RevisionEnvelope& before, const ws::RevisionEnvelope& after) {
    UpstreamChange ch;
    mgl::Project a, b;
    a.score = before.score;
    b.score = after.score;
    const Footprint fp = footprintBetween(a, b);
    ch.chordBars = fp.chordBars;
    ch.noteCells = fp.cells;
    for (const auto& t : fp.tracks) {  // track properties or controls changed: every bar of that track
        for (int bar = 1; bar <= std::max(before.score.totalBars(), after.score.totalBars()); ++bar) ch.noteCells.insert({t, bar});
    }
    // Motifs (score motif definitions): added, removed or changed.
    std::map<std::string, const MotifDef*> mb, ma;
    for (const auto& m : before.score.motifs) mb[m.id] = &m;
    for (const auto& m : after.score.motifs) ma[m.id] = &m;
    for (const auto& [id, m] : mb)
        if (!ma.count(id) || !(*ma[id] == *m)) ch.motifs.insert(id);
    for (const auto& [id, m] : ma)
        if (!mb.count(id)) ch.motifs.insert(id);
    // Locks: compare the lock summaries; locate each changed item by track and bars in both versions.
    const auto lb = lockSummaryOf(before.score), la = lockSummaryOf(after.score);
    auto symDiff = [](auto x, auto y) {
        std::sort(x.begin(), x.end());
        std::sort(y.begin(), y.end());
        decltype(x) out;
        std::set_symmetric_difference(x.begin(), x.end(), y.begin(), y.end(), std::back_inserter(out));
        return out;
    };
    for (const auto& t : symDiff(lb.tracks, la.tracks)) ch.locks.push_back(LockChange{"track:" + t, t, {}});
    for (StableId id : symDiff(lb.notes, la.notes)) {
        LockChange l{"note:" + std::to_string(id), "", {}};
        for (const Composition* c : {&before.score, &after.score})
            for (const auto& t : c->tracks)
                for (const auto& n : t.notes)
                    if (n.id == id) {
                        l.track = t.name;
                        l.bars.insert(barOf(*c, n.start));
                    }
        if (l.bars.empty()) l.bars.insert(1);
        ch.locks.push_back(std::move(l));
    }
    for (std::size_t i : symDiff(lb.chords, la.chords)) {
        LockChange l{"chord:" + std::to_string(i), "", {}};
        for (const Composition* c : {&before.score, &after.score})
            if (i < c->chords.size()) l.bars.insert(barOf(*c, c->chords[i].start));
        if (l.bars.empty()) l.bars.insert(1);
        ch.locks.push_back(std::move(l));
    }
    for (const auto& label : symDiff(lb.sections, la.sections)) {
        LockChange l{"section:" + label, "", {}};
        for (const Composition* c : {&before.score, &after.score})
            for (const auto& s : c->sections)
                if (s.label == label) {
                    auto bars = sectionBars(s);
                    l.bars.insert(bars.begin(), bars.end());
                }
        if (l.bars.empty()) l.bars.insert(1);
        ch.locks.push_back(std::move(l));
    }
    // Sections (form) and the plan.
    if (before.score.sections != after.score.sections || before.planState != after.planState || before.plan.has_value() != after.plan.has_value())
        ch.plan = true;
    if (!ch.plan && before.plan && after.plan && mgl::toJson(*before.plan).dump() != mgl::toJson(*after.plan).dump()) ch.plan = true;
    // Constraints by id.
    std::map<std::string, const IntentConstraint*> cb, ca;
    for (const auto& c : before.constraints) cb[c.id] = &c;
    for (const auto& c : after.constraints) ca[c.id] = &c;
    for (const auto& [id, c] : cb)
        if (!ca.count(id) || !(*ca[id] == *c)) ch.constraints.insert(id);
    for (const auto& [id, c] : ca)
        if (!cb.count(id)) ch.constraints.insert(id);
    return ch;
}

std::vector<StaleReason> staleReasons(const ReadSet& r, const UpstreamChange& ch) {
    std::vector<StaleReason> out;
    if (r.plan && ch.plan) out.push_back({"plan", "plan"});
    for (const auto& c : ch.constraints)
        if (r.allConstraints || std::binary_search(r.constraints.begin(), r.constraints.end(), c) ||
            std::find(r.constraints.begin(), r.constraints.end(), c) != r.constraints.end())
            out.push_back({"constraint", c});
    if (r.harmony) {
        std::set<int> bars;
        for (int b : ch.chordBars)
            if (r.region.contains(b)) bars.insert(b);
        if (!bars.empty()) out.push_back({"harmony", barsText(bars)});
    }
    for (const auto& m : ch.motifs)
        if (r.allMotifs || std::find(r.motifs.begin(), r.motifs.end(), m) != r.motifs.end()) out.push_back({"motif", m});
    if (r.locks)
        for (const auto& l : ch.locks)
            if (lockTouches(l, r.region)) out.push_back({"lock", l.item});
    std::set<std::pair<std::string, int>> cells;
    for (const auto& cell : ch.noteCells) {
        const bool regionRead = r.notes && r.region.contains(cell.second) &&
                                (r.noteTracks.empty() || std::find(r.noteTracks.begin(), r.noteTracks.end(), cell.first) != r.noteTracks.end());
        if (regionRead || r.noteCells.count(cell)) cells.insert(cell);
    }
    std::size_t n = 0;
    for (const auto& [t, b] : cells) {
        if (n++ == 32) break;
        out.push_back({"notes", t + "@" + std::to_string(b)});
    }
    return out;
}

std::size_t InvalidationReport::staleCount() const {
    return static_cast<std::size_t>(std::count_if(verdicts.begin(), verdicts.end(), [](const auto& v) { return v.stale; }));
}
std::size_t InvalidationReport::retainedCount() const {
    return static_cast<std::size_t>(std::count_if(verdicts.begin(), verdicts.end(), [](const auto& v) { return !v.stale && !v.skipped; }));
}

InvalidationReport evaluateInvalidation(const std::vector<InvalidationSubject>& subjects, const UpstreamChange& change) {
    InvalidationReport rep;
    for (const auto& s : subjects) {
        InvalidationVerdict v;
        v.subject = s;
        if (s.kind == InvalidationSubject::Kind::Task && s.final) {
            v.skipped = true;
        } else {
            v.reasons = staleReasons(s.reads, change);
            v.stale = !v.reasons.empty();
        }
        rep.verdicts.push_back(std::move(v));
    }
    return rep;
}

ReadSet candidateReads(const ReadSet& taskReads, const CandidateRecord& record) {
    ReadSet r = taskReads;
    for (const auto& d : record.evaluation.footprint) {
        const auto at = d.rfind('@');
        if (at == std::string::npos || at == 0 || d.rfind("chord@", 0) == 0 || d.rfind("plan", 0) == 0) continue;
        try {
            r.noteCells.insert({d.substr(0, at), std::stoi(d.substr(at + 1))});
        } catch (...) {
        }
    }
    return r;
}

Result<std::size_t> recordStaleLabels(ws::WorkspaceStore& store, ws::IdGenerator& ids, const ws::RevisionId& causing,
                                      const InvalidationReport& report, ws::UtcTime at) {
    if (causing.isNull()) return Result<std::size_t>::fail("orch.stale.revision", "a stale label names the causing revision");
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    std::size_t written = 0;
    std::map<std::string, std::vector<StaleLabel>> existing;
    for (const auto& v : report.verdicts) {
        if (!v.stale) continue;
        const auto& s = v.subject;
        if (s.task.isNull()) return Result<std::size_t>::fail("orch.stale.task", "a stale subject names its task");
        auto it = existing.find(s.task.str());
        if (it == existing.end()) {
            auto labels = labelsFrom(*tx.value(), s.task);
            if (!labels.ok()) return labels.error();
            it = existing.emplace(s.task.str(), std::move(labels).take()).first;
        }
        const bool dup = std::any_of(it->second.begin(), it->second.end(), [&](const StaleLabel& l) {
            return l.kind == s.kind && l.causingRevision == causing && (s.kind == InvalidationSubject::Kind::Task || l.record == s.record);
        });
        if (dup) continue;
        Json p = Json::object();
        p["schema"] = Json(kStaleSchema);
        p["subject"] = Json(s.kind == InvalidationSubject::Kind::Task ? "task" : "candidate");
        if (s.kind == InvalidationSubject::Kind::Candidate) p["record"] = Json(s.record);
        p["causingRevision"] = Json(causing.str());
        p["reasons"] = reasonsJson(v.reasons);
        auto eid = ids.next<ws::IdKind::Event>();
        if (!eid.ok()) return eid.error();
        const char* kind = s.kind == InvalidationSubject::Kind::Task ? kTaskStaleEvent : kCandidateStaleEvent;
        if (auto st = tx.value()->appendEvent(ws::EventRecord{eid.value(), kind, s.task.str(), p.dump(), at}); !st.ok()) return st.error();
        it->second.push_back(StaleLabel{s.kind, s.task, s.record, causing, v.reasons});
        ++written;
    }
    if (written == 0) return std::size_t{0};  // nothing to commit; the transaction rolls back
    if (auto st = tx.value()->commit(); !st.ok()) return st.error();
    return written;
}

Result<std::vector<StaleLabel>> staleLabels(ws::WorkspaceStore& store, const ws::TaskId& task) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    return labelsFrom(*rd.value(), task);
}

Result<std::vector<StoredCandidate>> offerableCandidates(ws::WorkspaceService& service, const ws::TaskId& task) {
    auto all = listCandidates(service, task);
    if (!all.ok()) return all.error();
    auto labels = staleLabels(service.store(), task);
    if (!labels.ok()) return labels.error();
    std::vector<StoredCandidate> out;
    for (auto& c : all.value()) {
        const bool stale = std::any_of(labels.value().begin(), labels.value().end(), [&](const StaleLabel& l) {
            return l.kind == InvalidationSubject::Kind::Candidate && l.record == c.recordHash;
        });
        if (!stale) out.push_back(std::move(c));
    }
    return out;
}

Result<InvalidationReport> invalidateTaskCandidates(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::TaskId& task,
                                                    const ReadSet& reads, const ws::Snapshot& newHead, ws::UtcTime at) {
    auto list = listCandidates(service, task);
    if (!list.ok()) return list.error();
    InvalidationReport report;
    for (const auto& c : list.value()) {
        auto base = service.snapshotAt(c.record.baseRevision.str());
        if (!base.ok()) return base.error();
        InvalidationSubject s;
        s.kind = InvalidationSubject::Kind::Candidate;
        s.task = task;
        s.record = c.recordHash;
        s.reads = candidateReads(reads, c.record);
        auto one = evaluateInvalidation({s}, upstreamChange(base.value().envelope, newHead.envelope));
        report.verdicts.push_back(std::move(one.verdicts.front()));
    }
    auto written = recordStaleLabels(service.store(), ids, newHead.revision.id, report, at);
    if (!written.ok()) return written.error();
    return report;
}

}  // namespace mg::orch
