// MG-1365 FR-003 (CAP-0079 AC-2) backlog.cap_0079.ac02_process_free_text_locally_before_clo (Qt-free): the sentence is read
// locally before the interpreter send. prepareBrief fills the local share (explicit fields found by the local reading out of
// all brief fields, and the sentence length) and leaves the interpreter text as it was; sendBrief writes one
// mg.local_share/1 line (counts only, no words of the sentence) beside the run's send records before the send, and refuses
// a brief send without the local reading (proof_e.no_local_read) with nothing sent or written. A sentence the local reading
// cannot take gives share 0, not a refusal. Scripted transport only; no provider, no network.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/brief.h"
#include "midigenesis/orchestration/sentence_song.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::printf("local_share_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

using namespace mg;
namespace br = mg::ai::brief;
namespace se = mg::orch::sentence;
namespace cp = mg::orch::chartpatch;

namespace {
const std::string kBackend = "captured replies (mock)";
struct Events {
    std::vector<std::string> kinds, payloads;
};
Events read(ws::WorkspaceStore& store) {
    Events out;
    auto rd = std::move(store.read()).take();
    for (const auto& e : rd->events(100000).value()) {
        out.kinds.push_back(e.kind);
        out.payloads.push_back(e.payload);
    }
    return out;
}
int count(const Events& e, const std::string& kind) {
    int n = 0;
    for (const auto& k : e.kinds) n += k == kind;
    return n;
}
}  // namespace

MG_TEST_MAIN(local_share_check) {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "Local share");
    CHECK(svc.ok());
    const std::string sentence = "funk at 104 bpm in E minor with a slap bass";
    const int total = static_cast<int>(br::briefFields().size());
    auto local = br::localBrief(sentence);
    CHECK(local.ok());
    const int expl = static_cast<int>(local.value().explicitFields.size());
    CHECK(expl > 0 && expl < total);

    // 1. prepareBrief: the share, and the interpreter text unchanged.
    se::Run run = se::startRun(svc.value(), kBackend, true, ws::Actor::user()).value();
    auto p = se::prepareBrief(svc.value(), run, sentence);
    CHECK(p.ok() && p.value().localShare);
    CHECK(p.value().text == br::interpreterText(sentence));
    CHECK(p.value().localShare->explicitFields == expl && p.value().localShare->totalFields == total);
    CHECK(p.value().localShare->sentenceChars == sentence.size());

    // 2. sendBrief: the line is durable before the send, once, with counts only.
    int linesAtSend = -1, sentAtSend = -1;
    std::vector<std::string> requests;
    se::Transport t = [&](const std::string& request) {
        const Events e = read(store);
        linesAtSend = count(e, se::kLocalShareEvent);
        sentAtSend = count(e, cp::kRepairSentEvent);
        requests.push_back(request);
        return cp::Dispatch{cp::DispatchStatus::Failed, {}};
    };
    (void)se::sendBrief(svc.value(), run, p.value(), kBackend, t);
    CHECK(requests.size() == 1 && linesAtSend == 1 && sentAtSend == 1);
    const Events after = read(store);
    CHECK(count(after, se::kLocalShareEvent) == 1);
    std::string line;
    for (std::size_t i = 0; i < after.kinds.size(); ++i)
        if (after.kinds[i] == se::kLocalShareEvent) line = after.payloads[i];
    auto j = Json::parse(line);
    CHECK(j.ok() && j.value()["schema"].asString() == se::kLocalShareSchema);
    CHECK(j.value()["explicit_fields"].asInt() == expl && j.value()["total_fields"].asInt() == total);
    CHECK(j.value()["sentence_chars"].asInt() == static_cast<std::int64_t>(sentence.size()));
    const double share = j.value()["share"].asDouble();
    CHECK(share > 0.0 && share < 1.0 && std::abs(share - double(expl) / total) < 0.001);
    for (const char* word : {"funk", "slap", "bass", "minor"}) CHECK(line.find(word) == std::string::npos);  // no words

    // 3. Nothing readable: share 0, still sent once.
    ws::MemoryWorkspaceStore store2;
    auto svc2 = ws::WorkspaceService::create(store2, "Nothing readable");
    CHECK(svc2.ok());
    se::Run r2 = se::startRun(svc2.value(), kBackend, true, ws::Actor::user()).value();
    auto p2 = se::prepareBrief(svc2.value(), r2, "something nice for a quiet evening");
    CHECK(p2.ok() && p2.value().localShare && p2.value().localShare->explicitFields == 0 && p2.value().localShare->share == 0.0);
    int sends2 = 0;
    (void)se::sendBrief(svc2.value(), r2, p2.value(), kBackend, [&](const std::string&) {
        ++sends2;
        return cp::Dispatch{cp::DispatchStatus::Failed, {}};
    });
    CHECK(sends2 == 1 && count(read(store2), se::kLocalShareEvent) == 1);

    // 4. A brief send without the local reading is refused: nothing sent, nothing written.
    ws::MemoryWorkspaceStore store3;
    auto svc3 = ws::WorkspaceService::create(store3, "No local read");
    CHECK(svc3.ok());
    se::Run r3 = se::startRun(svc3.value(), kBackend, true, ws::Actor::user()).value();
    auto p3 = se::prepareBrief(svc3.value(), r3, sentence);
    CHECK(p3.ok());
    se::PreparedSend bare = p3.value();
    bare.localShare.reset();
    const std::size_t before = read(store3).kinds.size();
    int sends3 = 0;
    auto refused = se::sendBrief(svc3.value(), r3, bare, kBackend, [&](const std::string&) {
        ++sends3;
        return cp::Dispatch{cp::DispatchStatus::Failed, {}};
    });
    CHECK(!refused.ok() && refused.error().code == "proof_e.no_local_read");
    CHECK(sends3 == 0 && read(store3).kinds.size() == before);

    std::printf("local_share_check: OK (%d of %d brief fields read locally, share %.3f, line before the send)\n", expl, total, share);
    return 0;
}
