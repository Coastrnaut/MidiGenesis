// MG-1196 (research ruling 165 part 2b): the OpenAI-compatible request body the full-song runner builds for its S5a
// call is byte-identical before and after the S5a helpers moved into the prompt kit. "Before" is the runner's helper
// source at commit 3190b5597, kept verbatim in tests/fixtures/orchestration/s5a/reference_3190b5597.inc; "after" is
// the prompt kit the runner now calls. Both requests are assembled the runner's way (system text, one user turn, the
// S5a output limit, the local reasoning default) and serialized by the local provider's own body builder. A byte check
// only: no server, no model, no connection, and no reply is ever produced or counted as a model result.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/qt/llm.h"

namespace frozen {
using namespace mg;
namespace orch = mg::orch;
#include "../fixtures/orchestration/s5a/reference_3190b5597.inc"
}  // namespace frozen

namespace {

namespace fs = std::filesystem;

std::string readLf(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string s = ss.str();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());  // the same bytes on every checkout
    return s;
}

// The runner's S5a request (simple(), then model, output limit and the local reasoning default).
mg::ai::StructuredRequest s5aRequest(const std::string& system, const std::string& user) {
    mg::ai::StructuredRequest r;
    r.model = "qwen/qwen3.8-27b";
    r.system = system;
    r.turns.push_back(mg::ai::ChatTurn{"user", user, {}, {}});
    r.maxTokens = mg::orch::kS5aMaxOutputTokens;
    r.reasoning = mg::orch::kDefaultPlanReasoning;
    return r;
}

QByteArray body(const mg::ai::StructuredRequest& r) { return mg::qt::buildChatCompletionsBody(r, QString::fromStdString(r.model), 0.7, 0.9); }

}  // namespace

class TestS5aRequestBody : public QObject {
    Q_OBJECT
private slots:
    void bodiesByteIdentical() {
        std::vector<fs::path> files;
        for (const auto& e : fs::directory_iterator(fs::path(MG_FIXTURE_DIR) / "mgl" / "genres"))
            if (e.path().extension() == ".mgl") files.push_back(e.path());
        std::sort(files.begin(), files.end());
        QCOMPARE(static_cast<int>(files.size()), 5);
        for (const auto& f : files) {
            const std::string plan = readLf(f);
            // before: the 3190b5597 helpers through the S4 facts record, as the runner used them
            const auto comp = frozen::compilePlan(plan, 1);
            QVERIFY(comp.score.has_value());
            mg::Json s4 = mg::Json::object();
            s4["facts"] = frozen::factsJson(frozen::measure(*comp.score, 200.0));
            const auto oldFacts = frozen::factsFromS4(mg::Json::parse(s4.dump()).value());
            const std::string oldUser = "Plan:\n" + frozen::bounded(plan, frozen::kPlanBound) + "\nFacts:\n" + frozen::factsText(oldFacts);
            const QByteArray before = body(s5aRequest(frozen::kS5aSystem, oldUser));
            // after: the prompt kit
            const auto facts = mg::orch::s5aFactsOfPlan(plan, 1, mg::orch::kS5aDefaultTargetSeconds);
            const QByteArray after = body(s5aRequest(mg::orch::kS5aSystem, mg::orch::s5aUserText(mg::orch::boundedText(plan, mg::orch::kS5aPlanBound), facts)));
            QVERIFY2(before == after, f.filename().string().c_str());
            QVERIFY(!facts.empty());
            QVERIFY(before.contains("\"max_tokens\":4096"));
            std::printf("s5a request body %s sha256 %s (%d bytes)\n", f.filename().string().c_str(),
                        mg::sha256Hex(after.toStdString()).c_str(), static_cast<int>(after.size()));
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_s5a_request_body, TestS5aRequestBody)
#include "test_s5a_request_body.moc"
