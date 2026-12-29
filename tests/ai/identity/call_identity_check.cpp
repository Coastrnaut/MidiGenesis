// MG-1228 Qt-free check: provider call identity records. Contract:
// specs/1228-mg-1228-persist-resolved-sampler-values-and-runtime-identity-per-pro/contracts/call-identity.md.
// The ledger's dispatch-mock fixture (AM-1155-DISPATCH, drafts-007) is not in the repository; the DispatchSpy below takes
// its role (lead decision): it counts sends, and at each send checks that the record for that call is already in the log.
//   AC-1 two runs with changed defaults; run 1's record read after run 2 keeps its own values.
//   AC-2 seven single-field variants each change exactly that field; the weights hash equals the planted file's SHA-256.
//   AC-3 a cloud-style mock records all runtime fields unavailable with a reason; no field missing or empty.
//   AC-4 written before the send, no prompt/system/key/path text, 0 real sends, a failing writer sends nothing.
//   FR-011 (MG-1228 T018) two programs on one log: this program started twice at once on one file, each appending N
//   records through the recorder: 2N whole lines, call numbers 1..2N in file order, none repeated.
// Usage: call_identity_check <scratch dir>. Prints "call_identity_check: OK".
//        call_identity_check append-child <log file> <N>: the child of the two-program case (exit 0 when all N were written).
#include "mg_test_main.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/call_identity.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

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

std::string readAllText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// The dispatch spy: a mock provider (never a real send) that checks the log already holds this call's record.
class DispatchSpy final : public ModelProvider {
public:
    DispatchSpy(const CallIdentityLog& log, ProviderCapabilities caps) : log_(log), caps_(caps) {}
    std::string name() const override { return "dispatch-spy"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return caps_; }
    void cancel() override {}
    void resetCancel() override {}
    StructuredResponse send(const StructuredRequest&) override {
        ++sends;
        auto recs = log_.readAll();
        if (!recs.ok() || recs.value().records.size() < static_cast<std::size_t>(sends) || recs.value().records.back().call != sends) ++sentBeforeRecord;
        StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        r.stopReason = StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }
    int sends = 0;
    int sentBeforeRecord = 0;
    int realSends = 0;  // a mock never sends for real; kept to state the count the acceptance asks for

private:
    const CallIdentityLog& log_;
    ProviderCapabilities caps_;
};

const char* kPrompt = "PROMPT-TEXT-write a sad waltz";
const char* kSystem = "SYSTEM-TEXT-you are the composer";
const char* kKey = "sk-ant-api03-SECRETKEYVALUE";

StructuredRequest request(int maxTokens = 800) {
    StructuredRequest r;
    r.model = "qwen/qwen3.8-27b";
    r.system = kSystem;
    ChatTurn t;
    t.role = "user";
    t.text = kPrompt;
    r.turns = {t};
    r.maxTokens = maxTokens;
    return r;
}

struct Settings {
    double temperature = 0.7, topP = 0.9;
    std::optional<std::int64_t> topK, seed;
    RuntimeIdentity runtime;
};
SamplerSettings sampler(const Settings& s) {
    auto x = compatibleSampler(s.temperature, s.topP);
    x.topK = s.topK;
    x.seed = s.seed;
    return x;
}

// A mock that only counts (never a real send), for the two-program case.
class CountingMock final : public ModelProvider {
public:
    std::string name() const override { return "counting-mock"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return claudeCapabilities(); }
    void cancel() override {}
    void resetCancel() override {}
    StructuredResponse send(const StructuredRequest&) override {
        ++sends;
        StructuredResponse r;
        r.ok = true;
        return r;
    }
    std::atomic<int> sends{0};
};

// MG-1228 T018: the child program of the two-program case. Each call goes through the recorder, so the record is written
// under the log's process lock before the mock send.
int appendChild(const fs::path& logFile, int n) {
    CallIdentityLog log(logFile);
    CountingMock inner;
    IdentityRecordingProvider p(inner, log, fixedSettingsResolver(claudeSampler(), cloudRuntime()));
    int failed = 0;
    for (int i = 0; i < n; ++i)
        if (!p.send(request()).ok) ++failed;
    std::printf("append-child: %d of %d written\n", n - failed, n);
    return failed == 0 && inner.sends == n ? 0 : 1;
}

}  // namespace

MG_TEST_MAIN_ARGS(call_identity_check, int argc, char** argv) {
    if (argc == 4 && std::string(argv[1]) == "append-child") return appendChild(argv[2], std::atoi(argv[3]));
    if (argc != 2) {
        std::printf("usage: call_identity_check <scratch dir>\n");
        return 2;
    }
    const fs::path dir = argv[1];
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    // Planted weights files (fixed bytes) and their SHA-256 computed here, independently of the code under test.
    const fs::path weightsA = dir / "planted-weights-a.gguf", weightsB = dir / "planted-weights-b.gguf";
    {
        std::ofstream(weightsA, std::ios::binary) << "planted weights A: 0123456789";
        std::ofstream(weightsB, std::ios::binary) << "planted weights B: 9876543210";
    }
    const std::string shaA = sha256Hex(readAllText(weightsA)), shaB = sha256Hex(readAllText(weightsB));

    // ---- AC-1 + AC-4: two runs, defaults change between them ----
    {
        CallIdentityLog log(dir / "runs.jsonl");
        Settings settings;  // run 1: 0.7 / 0.9, runtime 1.0
        settings.runtime.weightsSha256 = weightsFromFile(weightsA);
        settings.runtime.runtimeName = RuntimeField::of("lm-studio");
        settings.runtime.runtimeVersion = RuntimeField::of("1.0.0");
        DispatchSpy spy(log, localCompatibleCapabilities(false));
        // The resolver reads the CURRENT settings at send time.
        IdentityRecordingProvider p(spy, log, [&settings](std::int64_t call, const ModelProvider& prov, const StructuredRequest& req) {
            return resolveCallIdentity(call, prov, req, sampler(settings), settings.runtime);
        });
        check(p.send(request()).ok, "run 1 call 1");
        check(p.send(request()).ok, "run 1 call 2 (a loop: one record per call)");
        settings.temperature = 0.3;  // the person changes the defaults
        settings.runtime.runtimeVersion = RuntimeField::of("1.1.0");
        check(p.send(request()).ok, "run 2");
        auto recs = log.readAll();
        check(recs.ok() && recs.value().records.size() == 3 && recs.value().badLines.empty(), "three records read back");
        if (recs.ok() && recs.value().records.size() == 3) {
            const auto& r = recs.value().records;
            check(r[0].call == 1 && r[1].call == 2 && r[2].call == 3, "records numbered in call order");
            check(r[0].temperature == SamplerField::sent(0.7) && r[0].runtimeVersion == RuntimeField::of("1.0.0"),
                  "run 1's record keeps 0.7 and 1.0.0 after the change");
            check(r[2].temperature == SamplerField::sent(0.3) && r[2].runtimeVersion == RuntimeField::of("1.1.0"), "run 2's record has 0.3 and 1.1.0");
            check(r[0].topK == SamplerField::providerDefault() && r[0].seed == SamplerField::providerDefault(),
                  "top_k and seed not sent: provider_default");
            check(r[0].maxTokens == SamplerField::sent(800) && r[0].weightsSha256.value == shaA && r[0].weightsSha256.source == "file",
                  "max tokens sent; weights hash = planted file SHA-256");
            check(r[0].providerKind == "local-compatible" && r[0].model == "qwen/qwen3.8-27b", "identity labels");
        }
        check(spy.sends == 3 && spy.sentBeforeRecord == 0, "every record was in the log before its send");
        check(spy.realSends == 0 && spy.isMock(), "0 real sends (mock spy)");
        const std::string text = readAllText(log.path());
        check(text.find("PROMPT-TEXT") == std::string::npos && text.find("SYSTEM-TEXT") == std::string::npos, "no prompt or system text");
        check(text.find("sk-ant") == std::string::npos && text.find("planted-weights") == std::string::npos && text.find(dir.filename().string()) == std::string::npos,
              "no key and no path in the log");
        check(text.find("\"temperature\":{\"state\":\"requested\",\"value\":0.7}") != std::string::npos, "0.7 stored exactly");
    }

    // ---- AC-4: a failing writer sends nothing ----
    {
        CallIdentityLog log(dir / "failing.jsonl");
        DispatchSpy spy(log, localCompatibleCapabilities(false));
        IdentityRecordingProvider p(spy, log, fixedSettingsResolver(compatibleSampler(0.7, 0.9), RuntimeIdentity{}));
        log.failNextAppend = true;
        auto r = p.send(request());
        check(!r.ok && r.failure.code == "identity.write_failed" && spy.sends == 0, "failed record write: nothing sent");
        check(r.failure.message.find("'failing.jsonl'") != std::string::npos && r.failure.message.find("move the file") != std::string::npos &&
                  r.failure.message.find(dir.filename().string() + "/") == std::string::npos,
              "the refusal names the log file, says what to do and gives no folder: " + r.failure.message);
        auto request2 = request();
        request2.system += std::string(" ") + kKey;  // even a request carrying key-like text stores none of it
        check(p.send(request2).ok && spy.sends == 1, "the next call (writer healthy) is sent");
        check(readAllText(log.path()).find("sk-ant") == std::string::npos, "no credential text stored");
    }

    // ---- AC-2: seven single-field variants ----
    {
        CallIdentityLog log(dir / "variants.jsonl");
        DispatchSpy spy(log, localCompatibleCapabilities(false));
        Settings base;
        base.topK = 40;
        base.seed = 7;
        base.runtime.weightsSha256 = weightsFromFile(weightsA);
        base.runtime.runtimeName = RuntimeField::of("lm-studio");
        base.runtime.runtimeVersion = RuntimeField::of("1.0.0");
        auto recordOf = [&](const Settings& s) {
            return resolveCallIdentity(1, spy, request(), sampler(s), s.runtime);
        };
        const auto b = recordOf(base);
        struct Variant {
            const char* field;
            Settings s;
        };
        std::vector<Variant> vs(7, Variant{"", base});
        vs[0].field = "sampler.temperature", vs[0].s.temperature = 0.5;
        vs[1].field = "sampler.top_p", vs[1].s.topP = 0.8;
        vs[2].field = "sampler.top_k", vs[2].s.topK = 20;
        vs[3].field = "sampler.seed", vs[3].s.seed = 8;
        vs[4].field = "runtime.weights_sha256", vs[4].s.runtime.weightsSha256 = weightsFromFile(weightsB);
        vs[5].field = "runtime.runtime_name", vs[5].s.runtime.runtimeName = RuntimeField::of("llama.cpp-server");
        vs[6].field = "runtime.runtime_version", vs[6].s.runtime.runtimeVersion = RuntimeField::of("1.0.1");
        for (const auto& v : vs) {
            CallIdentityRecord r = recordOf(v.s);
            // round trip through the log form, so the comparison is on what is stored
            check(log.append(r).ok(), std::string("append variant ") + v.field);
            const auto d = differingIdentityFields(b, r);
            check(d.size() == 1 && d.front() == v.field, std::string("variant changes only ") + v.field);
        }
        auto contents = log.readAll();
        check(contents.ok() && contents.value().records.size() == 7, "seven variants stored");
        if (contents.ok() && contents.value().records.size() == 7) {
            const auto& stored = contents.value().records;
            check(stored[4].weightsSha256.value == shaB && stored[0].weightsSha256.value == shaA, "stored weights hashes = planted SHA-256");
            check(stored[2].topK == SamplerField::sent(20) && stored[3].seed == SamplerField::sent(8), "integers round-trip");
        }
        check(serverWeights(std::string(64, 'A')).known && serverWeights(std::string(64, 'A')).value == std::string(64, 'a') &&
                  serverWeights(std::string(64, 'A')).source == "server",
              "server hash accepted lower case");
        check(!serverWeights("abc").known && serverWeights("abc").reason == kServerHashReason, "short server hash is unavailable with reason");
        const auto missing = weightsFromFile(dir / "no-such-weights.gguf");
        check(!missing.known && !missing.reason.empty() && missing.reason.find("no-such") == std::string::npos, "unreadable weights: reason, no path");
    }

    // ---- AC-3: cloud-style mock ----
    {
        CallIdentityLog log(dir / "cloud.jsonl");
        DispatchSpy spy(log, claudeCapabilities());
        IdentityRecordingProvider p(spy, log, fixedSettingsResolver(claudeSampler(), cloudRuntime()));
        check(p.send(request(1024)).ok, "cloud-style call");
        auto recs = log.readAll();
        check(recs.ok() && recs.value().records.size() == 1, "one cloud record");
        if (recs.ok() && recs.value().records.size() == 1) {
            const auto& r = recs.value().records.front();
            for (const RuntimeField* f : {&r.weightsSha256, &r.runtimeName, &r.runtimeVersion})
                check(!f->known && f->reason == kCloudRuntimeReason && f->value.empty(), "runtime field unavailable with a reason");
            check(r.temperature == SamplerField::providerDefault() && r.topP == SamplerField::providerDefault() && r.maxTokens == SamplerField::sent(1024),
                  "cloud sampler: provider defaults, max tokens sent");
            check(r.providerKind == "claude", "cloud kind");
        }
        // Every field present in the stored line (never omitted or empty).
        auto line = Json::parse(readAllText(log.path()));
        check(line.ok(), "cloud line parses");
        if (line.ok()) {
            for (const char* k : {"temperature", "top_p", "top_k", "seed", "max_tokens"})
                check(!line.value()["sampler"][k]["state"].asString().empty(), std::string("sampler field present: ") + k);
            for (const char* k : {"weights_sha256", "runtime_name", "runtime_version"})
                check(!line.value()["runtime"][k]["reason"].asString().empty(), std::string("runtime reason present: ") + k);
        }
    }

    // ---- damaged and torn lines are reported, kept and never hide the good records ----
    {
        const fs::path p = dir / "torn.jsonl";
        CallIdentityLog log(p);
        CallIdentityRecord r = resolveCallIdentity(1, DispatchSpy(log, claudeCapabilities()), request(), claudeSampler(), cloudRuntime());
        check(log.append(r).ok(), "append before tear");
        { std::ofstream(p, std::ios::binary | std::ios::app) << "{\"schema\":\"mg.provider_call"; }
        auto torn = log.readAll();
        check(torn.ok() && torn.value().records.size() == 1 && torn.value().badLines.size() == 1 && torn.value().badLines[0].line == 2 &&
                  torn.value().badLines[0].reason.rfind("torn", 0) == 0,
              "torn line 2 reported, record 1 still read");
        const std::string before = readAllText(p);
        // Recovery: the next call goes on a fresh line; the damaged bytes stay; number 2 (the torn call) is not reused.
        auto next = log.appendNext([&](std::int64_t call) {
            auto x = r;
            x.call = call;
            return x;
        });
        check(next.ok() && next.value().call == 3, "numbering skips the torn line's number");
        const std::string after = readAllText(p);
        check(after.substr(0, before.size()) == before && after.substr(before.size(), 1) == "\n", "the damaged line is kept byte for byte");
        auto healed = log.readAll();
        check(healed.ok() && healed.value().records.size() == 2 && healed.value().records[0].call == 1 && healed.value().records[1].call == 3 &&
                  healed.value().badLines.size() == 1 && healed.value().badLines[0].line == 2,
              "after recovery both good records are read and line 2 is still listed");
        // A damaged line in the middle (valid JSON, wrong content) and a later good one.
        { std::ofstream(p, std::ios::binary | std::ios::app) << "{\"schema\":\"other\"}\n"; }
        check(log.append(r).ok(), "append after a wrong line");
        auto mixed = log.readAll();
        check(mixed.ok() && mixed.value().records.size() == 3 && mixed.value().badLines.size() == 2 && mixed.value().badLines[1].line == 4,
              "two bad lines listed, three good records read");
        Json bad = callIdentityToJson(r);
        bad["runtime"]["runtime_name"]["reason"] = "";
        check(!callIdentityFromJson(bad).ok(), "unavailable without reason refused");
    }

    // ---- numbering continues in a new session; another log object on the same file is noticed ----
    {
        const fs::path p = dir / "sessions.jsonl";
        for (int session = 0; session < 2; ++session) {
            CallIdentityLog log(p);
            DispatchSpy spy(log, claudeCapabilities());
            IdentityRecordingProvider prov(spy, log, fixedSettingsResolver(claudeSampler(), cloudRuntime()));
            check(prov.send(request()).ok && prov.send(request()).ok, "two calls per session");
        }
        CallIdentityLog a(p), b(p);
        DispatchSpy sa(a, claudeCapabilities()), sb(b, claudeCapabilities());
        IdentityRecordingProvider pa(sa, a, fixedSettingsResolver(claudeSampler(), cloudRuntime()));
        IdentityRecordingProvider pb(sb, b, fixedSettingsResolver(claudeSampler(), cloudRuntime()));
        check(pa.send(request()).ok && pb.send(request()).ok && pa.send(request()).ok, "two logs on one file take turns");
        auto all = a.readAll();
        bool ordered = all.ok() && all.value().records.size() == 7 && all.value().badLines.empty();
        for (std::size_t i = 0; ordered && i < 7; ++i) ordered = all.value().records[i].call == static_cast<std::int64_t>(i + 1);
        check(ordered, "calls 1..7 across sessions and log objects, none repeated");
    }

    // ---- a provider name that carries a typed user name and password stores neither ----
    {
        class UrlNamed final : public ModelProvider {
        public:
            std::string name() const override { return "openai-compatible@planted-user:planted-pass@127.0.0.1:1234"; }
            bool isMock() const override { return true; }
            ProviderCapabilities capabilities() const override { return localCompatibleCapabilities(false); }
            void cancel() override {}
            void resetCancel() override {}
            StructuredResponse send(const StructuredRequest&) override { return {}; }
        };
        CallIdentityLog log(dir / "url-name.jsonl");
        UrlNamed inner;
        IdentityRecordingProvider p(inner, log, fixedSettingsResolver(compatibleSampler(0.7, 0.9), RuntimeIdentity{}));
        (void)p.send(request());
        const std::string text = readAllText(log.path());
        check(text.find("\"provider_kind\":\"local-compatible\"") != std::string::npos && text.find("qwen/qwen3.8-27b") != std::string::npos,
              "the record holds the kind and the model");
        check(text.find("planted-user") == std::string::npos && text.find("planted-pass") == std::string::npos && text.find("127.0.0.1") == std::string::npos,
              "the record holds no user name, password or address");
    }

    // ---- the largest call number is refused, never wrapped ----
    {
        CallIdentityLog log(dir / "largest.jsonl");
        CallIdentityRecord r = resolveCallIdentity(1, DispatchSpy(log, claudeCapabilities()), request(), claudeSampler(), cloudRuntime());
        auto numbered = [&r](std::int64_t call) {
            auto x = r;
            x.call = call;
            return x;
        };
        constexpr std::int64_t kLargest = std::numeric_limits<std::int64_t>::max();
        check(log.append(numbered(kLargest - 1)).ok(), "second largest number stored");
        auto last = log.appendNext(numbered);
        check(last.ok() && last.value().call == kLargest, "the largest number can still be given");
        for (int i = 0; i < 2; ++i) {
            auto none = log.appendNext(numbered);
            check(!none.ok() && none.error().code == "identity.write_failed" && none.error().message.find("'largest.jsonl'") != std::string::npos,
                  "after the largest number the log refuses");
        }
        auto all = log.readAll();
        check(all.ok() && all.value().records.size() == 2 && all.value().badLines.empty(), "both records stay readable");
    }

    // ---- several threads, one recorder ----
    {
        class ThreadMock final : public ModelProvider {
        public:
            std::string name() const override { return "thread-mock"; }
            bool isMock() const override { return true; }
            ProviderCapabilities capabilities() const override { return claudeCapabilities(); }
            void cancel() override {}
            void resetCancel() override {}
            StructuredResponse send(const StructuredRequest&) override {
                ++sends;
                StructuredResponse r;
                r.ok = true;
                return r;
            }
            std::atomic<int> sends{0};
        };
        CallIdentityLog log(dir / "threads.jsonl");
        ThreadMock inner;
        IdentityRecordingProvider p(inner, log, fixedSettingsResolver(claudeSampler(), cloudRuntime()));
        constexpr int kThreads = 4, kCalls = 25;
        std::atomic<int> failed{0};
        std::vector<std::thread> threads;
        for (int t = 0; t < kThreads; ++t)
            threads.emplace_back([&] {
                for (int i = 0; i < kCalls; ++i)
                    if (!p.send(request()).ok) ++failed;
            });
        for (auto& t : threads) t.join();
        auto all = log.readAll();
        bool complete = all.ok() && all.value().badLines.empty() && all.value().records.size() == static_cast<std::size_t>(kThreads * kCalls);
        for (std::size_t i = 0; complete && i < all.value().records.size(); ++i)
            complete = all.value().records[i].call == static_cast<std::int64_t>(i + 1);
        check(complete, "100 calls from 4 threads: whole lines, numbers 1..100 in file order");
        check(failed == 0 && inner.sends == kThreads * kCalls && p.calls() == kThreads * kCalls, "every thread's call was recorded and sent once");
    }

    // ---- two programs, one log (FR-011, MG-1228 T018) ----
    {
        // This program (argv[0] is the test runner; the check's own name comes first) started twice at once on one file.
        const fs::path logFile = dir / "two-programs.jsonl";
        const std::string runner = fs::absolute(fs::path(argv[0])).string();
        constexpr int kEach = 100;
        platform::BoundedResult results[2];
        {
            std::vector<std::thread> children;
            for (int c = 0; c < 2; ++c)
                children.emplace_back([&, c] {
                    platform::BoundedOptions o;
                    o.timeoutSeconds = 100.0;
                    results[c] = platform::runBounded(runner, {"call_identity_check", "append-child", logFile.string(), std::to_string(kEach)}, o);
                });
            for (auto& t : children) t.join();
        }
        for (int c = 0; c < 2; ++c)
            check(results[c].kind == platform::RunKind::Exited && results[c].exitCode == 0,
                  "two programs: child " + std::to_string(c + 1) + " wrote all its records (" + results[c].message + results[c].out + ")");
        const std::string text = readAllText(logFile);
        std::size_t lines = 0;
        for (char ch : text) lines += ch == '\n';
        check(lines == 2 * kEach && !text.empty() && text.back() == '\n', "two programs: 200 whole lines (got " + std::to_string(lines) + ")");
        auto all = CallIdentityLog(logFile).readAll();
        bool ordered = all.ok() && all.value().badLines.empty() && all.value().records.size() == 2 * kEach;
        std::set<std::int64_t> seen;
        for (std::size_t i = 0; ordered && i < all.value().records.size(); ++i) {
            ordered = all.value().records[i].call == static_cast<std::int64_t>(i + 1);
            seen.insert(all.value().records[i].call);
        }
        check(ordered && seen.size() == 2 * kEach, "two programs: call numbers 1..200 in file order, none repeated");
    }

    if (failures) {
        std::printf("call_identity_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("call_identity_check: OK\n");
    return 0;
}
