// MG-1693 Qt-free check: the context length in the call identity record (schema 2). Contract:
// specs/1693-mg-1693-studio-window-musician-persist-part-1-of-3-part-6/contracts/call-identity-v2.md.
// Mock providers only (isMock true, no network, 0 real sends):
//   local route with a known context length (8192, source settings), local route without one (unavailable with
//   a reason), cloud route (unavailable, cloud reason); each stored and read back; a planted schema 1 line reads with
//   "not recorded by schema 1"; damaged schema 2 lines are bad lines; the comparison names runtime.context_length.
// Usage: context_length_check <scratch dir>. Prints "context_length_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>

#include "midigenesis/ai/call_identity.h"
#include "midigenesis/ai/provider.h"

using namespace mg;
using namespace mg::ai;
namespace fs = std::filesystem;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

class MockRoute final : public ModelProvider {
public:
    explicit MockRoute(ProviderCapabilities caps) : caps_(caps) {}
    std::string name() const override { return "context-length-mock"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return caps_; }
    void cancel() override {}
    void resetCancel() override {}
    StructuredResponse send(const StructuredRequest&) override {
        ++sends;
        StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        r.stopReason = StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }
    int sends = 0;

private:
    ProviderCapabilities caps_;
};

StructuredRequest request() {
    StructuredRequest r;
    r.model = "mock-model";
    ChatTurn t;
    t.role = "user";
    t.text = "a short song";
    r.turns = {t};
    r.maxTokens = 600;
    return r;
}

// One call through the recording wrapper; returns the stored record as read back from the log.
std::optional<CallIdentityRecord> recordedCall(const fs::path& file, ProviderCapabilities caps, SamplerSettings sampler, RuntimeIdentity runtime) {
    CallIdentityLog log(file);
    MockRoute inner(caps);
    IdentityRecordingProvider p(inner, log, fixedSettingsResolver(sampler, runtime));
    if (!p.send(request()).ok || inner.sends != 1) return std::nullopt;
    auto all = log.readAll();
    if (!all.ok() || all.value().records.size() != 1 || !all.value().badLines.empty()) return std::nullopt;
    return all.value().records.front();
}
}  // namespace

MG_TEST_MAIN_ARGS(context_length_check, int argc, char** argv) {
    if (argc != 2) {
        std::printf("usage: context_length_check <scratch dir>\n");
        return 2;
    }
    const fs::path dir = argv[1];
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);

    ProviderCapabilities local;
    local.kind = ProviderKind::LocalCompatible;
    ProviderCapabilities cloud = claudeCapabilities();

    const auto known = recordedCall(dir / "local-known.jsonl", local, compatibleSampler(0.7, 0.9), localRuntime(8192));
    check(known && known->contextLength.known && known->contextLength.value == "8192" && known->contextLength.source == "settings",
          "local route, known: 8192 from settings");
    const auto unknown = recordedCall(dir / "local-unknown.jsonl", local, compatibleSampler(0.7, 0.9), localRuntime(0));
    check(unknown && !unknown->contextLength.known && unknown->contextLength.reason == kContextNotReportedReason && unknown->contextLength.value.empty(),
          "local route, unknown: unavailable with a reason, no number");
    const auto cl = recordedCall(dir / "cloud.jsonl", cloud, claudeSampler(), cloudRuntime());
    check(cl && !cl->contextLength.known && cl->contextLength.reason == kCloudRuntimeReason, "cloud route: unavailable, cloud reason");
    if (known) {
        std::ifstream in(dir / "local-known.jsonl", std::ios::binary);
        std::string line;
        std::getline(in, line);
        check(line.find(kCallIdentitySchema) != std::string::npos && line.find("\"context_length\"") != std::string::npos,
              "written as schema 2 with the field present");
    }
    if (known && unknown) {
        const auto d = differingIdentityFields(*known, *unknown);
        check(d.size() == 1 && d.front() == "runtime.context_length", "comparison names runtime.context_length");
    }

    // A schema 1 log (MG-1228) and damaged schema 2 lines.
    {
        CallIdentityRecord r = known.value_or(CallIdentityRecord{});
        r.call = 1;
        Json v1 = callIdentityToJson(r);
        v1["schema"] = kCallIdentitySchemaV1;
        Json rt = v1["runtime"];
        Json rt1 = Json::object();
        for (const char* k : {"weights_sha256", "runtime_name", "runtime_version"}) rt1[k] = rt[k];
        v1["runtime"] = rt1;
        auto bad = [&](const char* state, const char* value, const char* source) {
            Json j = callIdentityToJson(r);
            Json f = Json::object();
            f["state"] = state;
            if (value) f["value"] = value;
            if (source) f["source"] = source;
            Json rr = j["runtime"];
            rr["context_length"] = f;
            j["runtime"] = rr;
            return j.dump();
        };
        Json missing = callIdentityToJson(r);
        Json rm = Json::object();
        for (const char* k : {"weights_sha256", "runtime_name", "runtime_version"}) rm[k] = missing["runtime"][k];
        missing["runtime"] = rm;
        const fs::path p = dir / "mixed.jsonl";
        {
            std::ofstream out(p, std::ios::binary);
            out << v1.dump() << "\n"                               // line 1: schema 1, reads
                << missing.dump() << "\n"                          // line 2: schema 2 without the field
                << bad("known", "0", "settings") << "\n"           // line 3: not positive
                << bad("known", "abc", "settings") << "\n"         // line 4: not a number
                << bad("known", "8192", "server") << "\n"          // line 5: wrong source
                << bad("known", "4096", "settings") << "\n";       // line 6: good
        }
        CallIdentityLog log(p);
        auto all = log.readAll();
        check(all.ok() && all.value().records.size() == 2 && all.value().badLines.size() == 4, "2 good records, 4 bad lines");
        if (all.ok() && all.value().records.size() == 2) {
            const auto& s1 = all.value().records[0].contextLength;
            check(!s1.known && s1.reason == kSchema1ContextReason, "schema 1 record reads with 'not recorded by schema 1'");
            check(all.value().records[1].contextLength.value == "4096", "schema 2 record keeps its value");
        }
        if (all.ok()) {
            std::size_t want = 2;
            for (const auto& b : all.value().badLines) check(b.line == want++, "bad line numbers 2..5");
        }
    }

    if (failures) {
        std::printf("context_length_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("local known: context_length 8192 (settings); local unknown: unavailable (%s); cloud: unavailable (%s); "
                "schema 1 record: unavailable (%s); real sends 0 (mock providers)\n",
                kContextNotReportedReason, kCloudRuntimeReason, kSchema1ContextReason);
    std::printf("context_length_check: OK\n");
    return 0;
}
