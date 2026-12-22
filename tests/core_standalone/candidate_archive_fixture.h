// MG-3853: shared fixture of the candidate archive view (Qt-free, used by core.candidate_archive_view and the offscreen
// candidate browser test). A song with a short bass line and an empty lead track; candidates add a 16-note lead line
// each (the MG-2012 lines); storeNotDraftRecord stores a copy of a record whose branch is the main branch (a record no
// product path writes), so the archive leaves it out with not_draft.
#pragma once

#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/utc_time.h"
#include "session_mode_fixture.h"

namespace mgtest {

inline mg::Composition archiveSong() {
    mg::Composition c = modeSong();
    mg::Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = mg::TrackRole::Lead;
    c.tracks.push_back(lead);
    return c;
}

inline std::vector<int> archiveLine(unsigned seed, int n = 16) {
    std::vector<int> out;
    unsigned x = seed;
    int p = 67;
    for (int i = 0; i < n; ++i) {
        x = x * 1103515245u + 12345u;
        p += static_cast<int>((x >> 16) % 9) - 4;
        if (p < 60) p += 7;
        if (p > 81) p -= 7;
        out.push_back(p);
    }
    return out;
}

// Stores one candidate adding `pitches` to the lead track (its own task and draft branch); returns the record hash.
inline mg::Result<std::string> storeArchiveLine(mg::ws::WorkspaceService& song, mg::ws::IdGenerator& ids, const std::vector<int>& pitches, int at) {
    using namespace mg;
    using namespace mg::orch;
    auto base = song.snapshot("main");
    if (!base.ok()) return base.error();
    auto task = ids.next<ws::IdKind::Task>();
    if (!task.ok()) return task.error();
    NotePatch p;
    const Tick step = kModeBar / 4;
    for (std::size_t i = 0; i < pitches.size(); ++i) p.add.push_back(NoteAdd{"Lead", pitches[i], static_cast<Tick>(i) * step, step / 2, 90});
    auto r = checkNotePatch(base.value().envelope.score, IngestScope::bars("melody_specialist", 1, 20, {"Lead"}), p);
    if (r.outcome != IngestOutcome::Accepted) return Error{"test.ingest", "candidate " + std::to_string(at)};
    auto s = storeIngestedCandidate(song, ids, task.value(), CandidateProvenance{"melody_specialist", "fixture", "scripted-fixture", true},
                                    base.value(), r, ws::UtcTime{1700000005000 + at});
    if (!s.ok()) return s.error();
    return s.value().recordHash;
}

// The six MG-2012 lines in order: A, A up a fourth (a copy), B, B with one more note (a near copy), C, D.
inline std::vector<std::vector<int>> archiveLines() {
    const auto a = archiveLine(1), b = archiveLine(2), c = archiveLine(3), d = archiveLine(4);
    auto a2 = a;
    for (int& p : a2) p += 5;
    auto b2 = b;
    b2.push_back(b.back() + 2);
    return {a, a2, b, b2, c, d};
}

// A copy of `from` (patch and candidate version kept, so the record still loads) whose branch is "main" and whose task
// is new, stored the way the candidate store stores records (patch blob, record blob, candidate.stored event).
inline mg::Result<std::string> storeNotDraftRecord(mg::ws::WorkspaceService& song, mg::ws::IdGenerator& ids, const std::string& from) {
    using namespace mg;
    using namespace mg::orch;
    auto loaded = loadCandidate(song, from);
    if (!loaded.ok()) return loaded.error();
    CandidateRecord rec = loaded.value().record;
    auto task = ids.next<ws::IdKind::Task>();
    if (!task.ok()) return task.error();
    rec.task = task.value();
    rec.candidateBranch = "main";
    rec.createdAt = ws::UtcTime{rec.createdAt.ms + 1};
    const std::string patchBytes = notePatchToJson(loaded.value().patch).dump();
    const std::string recordBytes = candidateRecordToJson(rec).dump();
    const std::string recordHash = ws::contentHash(ws::BlobKind::Candidate, recordBytes);
    Json payload = Json::object();
    payload["schema"] = Json(kCandidateEventSchema);
    payload["record"] = Json(recordHash);
    payload["candidateRevision"] = Json(rec.candidateRevision.str());
    payload["resultHash"] = Json(rec.resultHash);
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    auto tx = song.store().write();
    if (!tx.ok()) return tx.error();
    if (auto p = tx.value()->writeBlobs().put(ws::BlobKind::Patch, patchBytes); !p.ok()) return p.error();
    if (auto p = tx.value()->writeBlobs().put(ws::BlobKind::Candidate, recordBytes); !p.ok()) return p.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kCandidateStoredEvent, rec.task.str(), payload.dump(), rec.createdAt}); !s.ok())
        return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return recordHash;
}

}  // namespace mgtest
