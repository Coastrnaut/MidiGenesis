// MG-1254 Qt-free check: optional grammar-constrained MGL decoding. Contract:
// specs/1254-mg-1254-optional-grammar-constrained-mgl-decoding-for-the-local-mode/contracts/grammar-decoding.md.
//   AC-1 option on + a mock backend advertising grammar support: the sent request carries the generated MGL grammar
//        and the record says on.
//   AC-2 option off (default): the request is untouched (same audit digest, no grammar) for every backend; no shipped
//        capability factory advertises support, so the live body builders never see a grammar.
//   AC-3 a backend without support gets no grammar, the record says unsupported with the announcement, and the same
//        backend receives the send (no switch).
// Prints "grammar_decoding_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/grammar_decoding.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/grammar_export.h"

using namespace mg;
using namespace mg::ai;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

class MockBackend final : public ModelProvider {
public:
    MockBackend(std::string name, bool grammar) : name_(std::move(name)) {
        caps_ = localCompatibleCapabilities(false);
        caps_.grammarConstrained = grammar;
    }
    std::string name() const override { return name_; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return caps_; }
    void cancel() override {}
    void resetCancel() override {}
    StructuredResponse send(const StructuredRequest& req) override {
        requests.push_back(req);
        StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        r.stopReason = StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }
    std::vector<StructuredRequest> requests;

private:
    std::string name_;
    ProviderCapabilities caps_;
};

StructuredRequest baseRequest() {
    StructuredRequest r;
    r.model = "qwen/qwen3.8-27b";
    r.system = "Write MGL only.";
    ChatTurn t;
    t.role = "user";
    t.text = "A short waltz in D minor.";
    r.turns = {t};
    r.maxTokens = 900;
    return r;
}

// Runs one call the way a run would: apply the option, then send to the SAME provider.
GrammarDecodingRecord run(ModelProvider& p, StructuredRequest req, GrammarOption opt) {
    const auto rec = applyGrammarOption(req, p.capabilities(), opt);
    p.send(req);
    return rec;
}
}  // namespace

MG_TEST_MAIN(grammar_decoding_check) {
    const std::string ebnf = mgl::mglGrammarEbnf();
    const std::string ebnfSha = sha256Hex(ebnf);
    const std::string plainHash = requestHash(baseRequest());

    // ---- AC-1 ----
    {
        MockBackend backend("mock-grammar", true);
        const auto rec = run(backend, baseRequest(), GrammarOption{true});
        check(backend.requests.size() == 1, "AC-1 one send");
        if (backend.requests.size() == 1) {
            const auto& sent = backend.requests.front();
            check(sent.grammar.has_value(), "AC-1 grammar attached");
            if (sent.grammar) {
                check(sent.grammar->text == ebnf, "AC-1 grammar text equals the MG-724 export");
                check(sent.grammar->id == "midigenesis.mgl.grammar.v1" && sent.grammar->format == "iso-14977-ebnf", "AC-1 id and format");
                check(sent.grammar->sha256 == ebnfSha, "AC-1 sha256 of the text");
            }
            check(requestHash(sent) != plainHash, "AC-1 a constrained request has its own digest");
        }
        check(rec.constrained == GrammarConstrained::On && rec.grammarId == mgl::kMglGrammarId && rec.grammarSha256 == ebnfSha, "AC-1 record on");
        const Json j = grammarRecordToJson(rec);
        check(j["schema"].asString() == "mg.grammar_decoding/1" && j["constrained"].asString() == "on", "AC-1 record JSON");
        check(j.dump().find("document") == std::string::npos && !j.contains("announcement"), "AC-1 record holds no grammar text, no announcement");
    }

    // ---- AC-2 ----
    {
        check(!GrammarOption{}.enabled, "AC-2 option off by default");
        for (bool support : {true, false}) {
            MockBackend backend("mock", support);
            const auto rec = run(backend, baseRequest(), GrammarOption{});
            const auto& sent = backend.requests.front();
            check(!sent.grammar && requestHash(sent) == plainHash, "AC-2 untouched request, same digest (support=" + std::to_string(support) + ")");
            check(rec.constrained == GrammarConstrained::Off && grammarRecordToJson(rec).dump() == "{\"constrained\":\"off\",\"schema\":\"mg.grammar_decoding/1\"}",
                  "AC-2 record off");
        }
        check(!offlineCapabilities().grammarConstrained && !localCompatibleCapabilities(false).grammarConstrained &&
                  !localCompatibleCapabilities(true).grammarConstrained && !claudeCapabilities().grammarConstrained,
              "AC-2 no shipped backend advertises grammar support");
        check(!baseRequest().grammar.has_value(), "AC-2 a request carries no grammar by default");
    }

    // ---- AC-3 ----
    {
        MockBackend backend("mock-plain", false);
        const auto rec = run(backend, baseRequest(), GrammarOption{true});
        check(backend.requests.size() == 1 && !backend.requests.front().grammar, "AC-3 no grammar sent, same backend got the call");
        check(requestHash(backend.requests.front()) == plainHash, "AC-3 unchanged digest");
        check(rec.constrained == GrammarConstrained::Unsupported && rec.announcement == kGrammarUnsupportedAnnouncement, "AC-3 record unsupported");
        const Json j = grammarRecordToJson(rec);
        check(j["announcement"].asString() == kGrammarUnsupportedAnnouncement && !j.contains("grammar_id"), "AC-3 record JSON");
        for (const auto& caps : {claudeCapabilities(), offlineCapabilities()}) {
            StructuredRequest r = baseRequest();
            check(applyGrammarOption(r, caps, GrammarOption{true}).constrained == GrammarConstrained::Unsupported && !r.grammar,
                  "AC-3 Claude and offline are unsupported");
        }
        // An existing grammar is never replaced.
        StructuredRequest own = baseRequest();
        own.grammar = StructuredRequest::Grammar{"other.grammar", "iso-14977-ebnf", "x = 'a' ;", sha256Hex(std::string("x = 'a' ;"))};
        MockBackend g("mock-grammar", true);
        const auto r2 = applyGrammarOption(own, g.capabilities(), GrammarOption{true});
        check(own.grammar->id == "other.grammar" && r2.grammarId == "other.grammar", "existing grammar left as is");
    }

    if (failures) {
        std::printf("grammar_decoding_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("grammar_decoding_check: OK\n");
    return 0;
}
