// Qt-free canonical revision envelope check (MG-320): links only mg_core and runs in every preset.
// Usage: workspace_envelope_core_check [dump-dir]   (with a directory, the component blobs of the golden envelope are
// written as <kind>-<hash>.bin for the independent hash oracle tests/scripts/test_workspace_envelope.cpp, MG-967).
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/plan_bridge.h"  // MG-4053: kPlanMirrorKey

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

// Pinned golden content hash of goldenEnvelope(); a change means the canonical form changed (version it explicitly).
constexpr const char* kGoldenEnvelopeHash = "ff55cfec856d8408e1ac49bf0d55eb4cb6a94eca07356fc1b89f0f1185672bca";

const char* kPlan = "MGL 1\nCOMPOSITION \"Envelope check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G | F | C }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

mg::Composition goldenScore() {
    mg::Composition c;
    c.title = "Golden";
    c.seed = 11;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    t.channel = 0;
    t.program = 81;
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + 2 * i;
        n.velocity = 90;
        n.locked = (i == 1);
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::vector<mg::orch::IntentConstraint> constraints() {
    mg::orch::IntentConstraint a{"tempo_band", mg::orch::ConstraintKind::Tempo, "96-104", true, "user", "keep it relaxed"};
    mg::orch::IntentConstraint b{"genre", mg::orch::ConstraintKind::Genre, "ambient", false, "user", ""};
    return {a, b};  // deliberately unsorted
}

RevisionEnvelope goldenEnvelope() { return envelopeFromScore(goldenScore(), constraints()).value(); }

std::map<std::string, std::string> storeOf(const EncodedEnvelope& enc) {
    std::map<std::string, std::string> m;
    for (const auto& b : enc.all()) m[b.hash] = b.bytes;
    return m;
}

BlobLookup lookupIn(const std::map<std::string, std::string>& m) {
    return [&m](const std::string& h) -> std::optional<std::string> {
        auto it = m.find(h);
        if (it == m.end()) return std::nullopt;
        return it->second;
    };
}

int checkHashingBasics() {
    // FIPS 180-4 sanity vector for the core SHA-256 used by contentHash.
    CHECK(mg::sha256Hex(std::string("abc")) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(contentHash(BlobKind::Score, "{}") == mg::sha256Hex(std::string("mgblob1 score 2", 15) + std::string(1, '\0') + "{}"));
    CHECK(contentHash(BlobKind::Score, "{}") != contentHash(BlobKind::Plan, "{}"));  // kinds never alias
    CHECK(isContentHash(contentHash(BlobKind::Envelope, "")));
    CHECK(!isContentHash("ABC"));
    for (int k = 0; k <= static_cast<int>(BlobKind::Draft); ++k)
        CHECK(blobKindFromName(blobKindName(static_cast<BlobKind>(k))) == static_cast<BlobKind>(k));
    return 0;
}

int checkCanonicalAndDecode(const char* dumpDir) {
    const RevisionEnvelope e = goldenEnvelope();
    CHECK(e.constraints.front().id == "genre");  // sorted
    auto enc = encodeEnvelope(e);
    CHECK(enc.ok());
    auto enc2 = encodeEnvelope(goldenEnvelope());
    CHECK(enc2.ok() && enc2->envelope.bytes == enc->envelope.bytes);  // deterministic
    std::printf("golden envelope hash: %s\n", enc->contentHash().c_str());
    CHECK(enc->contentHash() == kGoldenEnvelopeHash);
    for (const auto& b : enc->all()) CHECK(contentHash(b.kind, b.bytes) == b.hash);
    CHECK(!enc->plan.has_value());

    const auto store = storeOf(enc.value());
    auto dec = decodeEnvelope(enc->envelope.bytes, lookupIn(store));
    CHECK(dec.ok());
    CHECK(envelopeHash(dec.value()) == enc->contentHash());  // canonical fixpoint
    CHECK(mg::toJson(dec->score).dump() == mg::toJson(e.score).dump());

    // Corruption, missing component and non-canonical envelope bytes are refused.
    auto bad = store;
    bad[enc->score.hash] = enc->score.bytes + " ";
    CHECK(decodeEnvelope(enc->envelope.bytes, lookupIn(bad)).error().code == "ws.envelope.corrupt");
    auto missing = store;
    missing.erase(enc->locks.hash);
    CHECK(decodeEnvelope(enc->envelope.bytes, lookupIn(missing)).error().code == "ws.envelope.missing");
    CHECK(decodeEnvelope(" " + enc->envelope.bytes, lookupIn(store)).error().code == "ws.envelope.noncanonical");
    CHECK(decodeEnvelope("{}", lookupIn(store)).error().code == "ws.envelope.format");

    if (dumpDir) {
        std::filesystem::create_directories(dumpDir);
        for (const auto& b : enc->all()) {
            std::ofstream f(std::filesystem::path(dumpDir) / (std::string(blobKindName(b.kind)) + "-" + b.hash + ".bin"), std::ios::binary);
            f.write(b.bytes.data(), static_cast<std::streamsize>(b.bytes.size()));
        }
    }
    return 0;
}

int checkInvariantsCoverComponents() {
    const RevisionEnvelope base = goldenEnvelope();
    const std::string h0 = envelopeHash(base);
    auto enc0 = encodeEnvelope(base).value();

    // Score change (velocity) -> score and envelope hashes change, others stay.
    RevisionEnvelope v = base;
    v.score.tracks[0].notes[0].velocity = 91;
    auto encV = encodeEnvelope(v).value();
    CHECK(encV.score.hash != enc0.score.hash && encV.contentHash() != h0);
    CHECK(encV.constraints.hash == enc0.constraints.hash && encV.locks.hash == enc0.locks.hash);
    // Stable IDs: renumbering a note or changing nextId changes the hash.
    RevisionEnvelope ids = base;
    ids.score.nextId += 1;
    CHECK(envelopeHash(ids) != h0);
    // Constraints: order-insensitive input, value-sensitive content.
    auto reordered = withConstraints(base, {constraints()[1], constraints()[0]});
    CHECK(reordered.ok() && envelopeHash(reordered.value()) == h0);
    auto cs = constraints();
    cs[0].value = "90-100";
    auto changed = withConstraints(base, cs);
    CHECK(changed.ok() && envelopeHash(changed.value()) != h0);
    // Locks: locking another note changes the lock component.
    RevisionEnvelope lk = base;
    lk.score.tracks[0].notes[2].locked = true;
    lk.locks = mg::orch::lockSummaryOf(lk.score);
    auto encL = encodeEnvelope(lk).value();
    CHECK(encL.locks.hash != enc0.locks.hash && encL.contentHash() != h0);

    // Invariant violations.
    RevisionEnvelope stale = lk;
    stale.locks = base.locks;
    CHECK(validateEnvelope(stale).error().code == "ws.envelope.locks");
    RevisionEnvelope dup = base;
    dup.score.tracks[0].notes[1].id = dup.score.tracks[0].notes[0].id;
    dup.locks = mg::orch::lockSummaryOf(dup.score);
    CHECK(validateEnvelope(dup).error().code == "ws.envelope.ids");
    RevisionEnvelope unsorted = base;
    std::swap(unsorted.constraints[0], unsorted.constraints[1]);
    CHECK(validateEnvelope(unsorted).error().code == "ws.envelope.constraints");
    RevisionEnvelope det = base;
    det.planState = PlanState::Detached;
    CHECK(validateEnvelope(det).error().code == "ws.envelope.plan_state");
    RevisionEnvelope reasonOnly = base;
    reasonOnly.detachReason = "why";
    CHECK(validateEnvelope(reasonOnly).error().code == "ws.envelope.detach_reason");
    CHECK(!encodeEnvelope(dup).ok());

    // Revision tokens: same content at different sequences never compare equal (no ABA).
    const auto t5 = tokenFor(base, 5), t6 = tokenFor(base, 6);
    CHECK(t5.contentHash == t6.contentHash && !(t5 == t6));
    auto parsed = RevisionToken::parse(t5.str());
    CHECK(parsed.ok() && parsed.value() == t5);
    for (const char* badTok : {"w1-0-x", "w2-5-", "w1--abc", "w1-05-", "w1-5"})
        CHECK(!RevisionToken::parse(badTok).ok());
    CHECK(!RevisionToken::parse("w1-05-" + h0).ok());
    CHECK(!RevisionToken::parse("w1-0-" + h0).ok());
    return 0;
}

int checkPlanStatesWithoutRecompilation() {
    namespace wb = mg::orch::wb;
    auto loaded = wb::loadPlan(kPlan, 3);
    CHECK(loaded.ok());
    auto ps = wb::planState(*loaded.composition);
    CHECK(ps.project.has_value());
    const mg::mgl::Project project = *ps.project;
    auto attached = envelopeFromProject(project);
    CHECK(attached.ok() && attached->planState == PlanState::Attached);
    auto encA = encodeEnvelope(attached.value()).value();
    CHECK(encA.plan.has_value());
    auto decA = decodeEnvelope(encA.envelope.bytes, lookupIn(storeOf(encA)));
    CHECK(decA.ok() && decA->planState == PlanState::Attached && mg::mgl::sameAst(*decA->plan, project.plan));

    // Manual edit: kept exactly apart from the score's plan text (MG-4053: removed on detach, as a studio edit does),
    // plan becomes detached with the reason, nothing recompiled.
    mg::Composition edited = attached->score;
    auto& note = edited.tracks.front().notes.front();
    note.velocity = note.velocity == 127 ? 1 : note.velocity + 1;
    note.pitch = note.pitch + 1;  // a change the plan's motif cannot express
    auto det = applyManualEdit(attached.value(), edited, "hand-tuned first note");
    CHECK(det.ok());
    CHECK(det->planState == PlanState::Detached && det->detachReason == "hand-tuned first note");
    CHECK(edited.metadata.count(kPlanMirrorKey) && !det->score.metadata.count(kPlanMirrorKey));
    mg::Composition editedWithoutMirror = edited;
    editedWithoutMirror.metadata.erase(kPlanMirrorKey);
    CHECK(mg::toJson(det->score).dump() == mg::toJson(editedWithoutMirror).dump());  // everything else unchanged
    CHECK(det->plan && mg::mgl::sameAst(*det->plan, project.plan));  // kept for reference
    auto encD = encodeEnvelope(det.value()).value();
    CHECK(encD.plan && encD.plan->hash == encA.plan->hash && encD.score.hash != encA.score.hash);
    auto decD = decodeEnvelope(encD.envelope.bytes, lookupIn(storeOf(encD)));
    CHECK(decD.ok() && mg::toJson(decD->score).dump() == mg::toJson(editedWithoutMirror).dump());
    // A second edit keeps it detached and keeps the original reason.
    auto det2 = applyManualEdit(det.value(), det->score, "ignored");
    CHECK(det2.ok() && det2->detachReason == "hand-tuned first note");

    // Edits of locked material are refused.
    mg::Composition lockedBase = attached->score;
    lockedBase.tracks.front().notes.front().locked = true;
    auto lockedEnv = envelopeFromScore(lockedBase).value();
    mg::Composition touch = lockedBase;
    touch.tracks.front().notes.front().pitch += 2;
    CHECK(applyManualEdit(lockedEnv, touch, "x").error().code == "ws.envelope.locked");

    // Explicit re-attachment with a caller-compiled project.
    auto re = attachPlan(det.value(), project);
    CHECK(re.ok() && re->planState == PlanState::Attached && re->detachReason.empty());
    CHECK(envelopeHash(re.value()) == envelopeHash(attached.value()));
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(workspace_envelope_core_check, int argc, char** argv) {
    if (checkHashingBasics()) return 1;
    if (checkCanonicalAndDecode(argc > 1 ? argv[1] : nullptr)) return 1;
    if (checkInvariantsCoverComponents()) return 1;
    if (checkPlanStatesWithoutRecompilation()) return 1;
    std::printf("workspace_envelope_check: OK\n");
    return 0;
}
