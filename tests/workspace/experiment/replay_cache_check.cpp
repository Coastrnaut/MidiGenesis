// MG-3631 (F22): the replay cache (core.replay_cache). Cold, warm and resumed runs of one plan through the MG-3629
// controller agree; every material key field forces a miss; damaged, renamed and mismatching entries are quarantined
// and never promoted; a key without its context is refused; the 001 wrong source never hits while a MIDI-only result
// is shared; a failed write keeps the original; failed and partial records stay distinguishable. Synthetic, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/experiment_controller.h"
#include "midigenesis/workspace/experiment_io.h"
#include "midigenesis/workspace/replay_cache.h"

#define CHECK(x) do { if (!(x)) { std::printf("replay_cache_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
namespace fs = std::filesystem;
using namespace mg;
using namespace mg::exper;

std::string hx(const std::string& s) { return sha256Hex(s); }

ReplayKey baseKey() {
    ReplayKey k;
    k.sourceSha = hx("source-installed-001");
    k.referenceMidiSha = hx("reference-midi");
    k.planSha = hx("plan");
    k.settingsSha = hx("settings");
    k.protectionSha = hx("protections");
    k.toolchainSha = hx("toolchain");
    k.reader = "Review34";
    k.parentSha = hx("parent");
    k.hostDigests["daw"] = hx("none");
    return k;
}

std::string bytes(const fs::path& f) {
    auto r = platform::readLimited(f, 1u << 24);
    return r.ok() ? r.value() : "<missing>";
}

class Counting final : public Executor {
public:
    std::map<std::string, int> calls;
    Observation evaluate(const Plan&, const Node& n) override {
        ++calls[n.id];
        Observation o;
        o.scored = true;
        o.chart = 0.85 + 0.001 * static_cast<double>(n.id.size());
        o.midi = 0.84;
        o.chartDelta = 0.001;
        o.midiDelta = -0.001;
        o.predicates = {"scored", "loss"};
        o.sourceSha = hx("s-" + n.id);
        o.midiSha = hx("m-" + n.id);
        return o;
    }
};

}  // namespace

MG_TEST_MAIN_ARGS(replay_cache_check, int argc, char** argv) {
    if (argc < 2) return 2;
    const fs::path root = fs::path(argv[1]) / "replay";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);

    // ---- every material field forces a miss
    {
        ReplayCache cache(root / "keys");
        const ReplayKey k = baseKey();
        Json result = Json::object();
        result["chart"] = 0.88;
        CHECK(cache.store(k, "complete", result).ok());
        CHECK(cache.lookup(k).hit);
        auto variants = std::vector<std::function<void(ReplayKey&)>>{
            [](ReplayKey& x) { x.sourceSha = hx("other source"); },
            [](ReplayKey& x) { x.referenceMidiSha = hx("other ref"); },
            [](ReplayKey& x) { x.planSha = hx("other plan"); },
            [](ReplayKey& x) { x.settingsSha = hx("other settings"); },
            [](ReplayKey& x) { x.protectionSha = hx("other protections"); },
            [](ReplayKey& x) { x.toolchainSha = hx("drifted toolchain"); },
            [](ReplayKey& x) { x.reader = "Review33"; },
            [](ReplayKey& x) { x.parentSha = hx("stale parent"); },
            [](ReplayKey& x) { x.hostDigests["daw"] = hx("reaper 7.1"); },
        };
        for (auto& v : variants) {
            ReplayKey changed = k;
            v(changed);
            const Lookup l = cache.lookup(changed);
            CHECK(!l.hit && l.status == "miss");
        }
        // Complete entries are immutable.
        Json other = Json::object();
        other["chart"] = 0.99;
        auto conflict = cache.store(k, "complete", other);
        CHECK(!conflict.ok() && conflict.error().code == "cache.conflict");
        CHECK(cache.lookup(k).result["chart"].asDouble() == 0.88);
        // Lost context: a key without its protection policy is refused and never a hit.
        ReplayKey lost = k;
        lost.protectionSha.clear();
        CHECK(!lost.digest().ok() && lost.digest().error().code == "cache.incomplete_key");
        CHECK(!cache.lookup(lost).hit);
        CHECK(!cache.store(lost, "complete", result).ok());
    }
    // ---- damaged memory, a renamed entry and a mismatching entry are quarantined and never promoted
    {
        ReplayCache cache(root / "damage");
        ReplayKey a = baseKey();
        ReplayKey b = baseKey();
        b.sourceSha = hx("source-b");
        Json ra = Json::object();
        ra["chart"] = 0.70;
        Json rb = Json::object();
        rb["chart"] = 0.95;
        CHECK(cache.store(a, "complete", ra).ok());
        CHECK(cache.store(b, "complete", rb).ok());
        const fs::path fa = root / "damage" / "entries" / (a.digest().value() + ".json");
        const fs::path fb = root / "damage" / "entries" / (b.digest().value() + ".json");
        // Renamed: b's entry placed under a's name.
        fs::copy_file(fb, fa, fs::copy_options::overwrite_existing, ec);
        Lookup l = cache.lookup(a);
        CHECK(!l.hit && l.status == "quarantined");
        CHECK(!fs::exists(fa, ec));
        CHECK(cache.lookup(b).hit);
        // Damaged: one byte flipped in the result.
        std::string text = bytes(fb);
        const auto pos = text.find("0.95");
        CHECK(pos != std::string::npos);
        text[pos + 3] = '6';
        CHECK(platform::saveAtomic(fb, text).ok());
        l = cache.lookup(b);
        CHECK(!l.hit && l.status == "quarantined" && l.reason == "entry digest does not verify");
        CHECK(cache.quarantined() == 2);
        // Never promoted: the next lookup is a plain miss and nothing under quarantine is read.
        CHECK(cache.lookup(b).status == "miss");
        CHECK(fs::exists(root / "damage" / "quarantine", ec));
    }
    // ---- failed and partial records; a later complete result keeps the failure record
    {
        ReplayCache cache(root / "failed");
        const ReplayKey k = baseKey();
        CHECK(cache.store(k, "partial", Json(), "timed out after 90 s").ok());
        Lookup l = cache.lookup(k);
        CHECK(!l.hit && l.status == "partial" && l.error == "timed out after 90 s");
        CHECK(cache.store(k, "failed", Json(), "worker crashed").ok());
        CHECK(cache.lookup(k).status == "failed");
        Json r = Json::object();
        r["chart"] = 0.8;
        CHECK(cache.store(k, "complete", r).ok());
        CHECK(cache.lookup(k).hit);
        CHECK(fs::exists(root / "failed" / "failed" / (k.digest().value() + ".1.json"), ec));
        CHECK(fs::exists(root / "failed" / "failed" / (k.digest().value() + ".2.json"), ec));
    }
    // ---- a transient failed write keeps the original and names the file and the step
    {
        ReplayCache cache(root / "write");
        const ReplayKey k = baseKey();
        CHECK(cache.store(k, "failed", Json(), "first").ok());
        const fs::path f = root / "write" / "entries" / (k.digest().value() + ".json");
        const std::string before = bytes(f);
        CacheOptions bad;
        bad.failWriteAt = platform::SaveStep::Write;
        cache.setOptions(bad);
        Json r = Json::object();
        r["chart"] = 0.8;
        auto w = cache.store(k, "complete", r);
        CHECK(!w.ok() && w.error().code == "cache.write" && w.error().message.find("io.write") != std::string::npos);
        CHECK(bytes(f) == before);
    }
    // ---- 001: two sources, identical credited MIDI. The MIDI-only result is shared; the comparison never is.
    {
        ReplayCache cache(root / "identity");
        ReplayKey installed = baseKey();
        installed.sourceSha = hx("9c684696 installed source");
        ReplayKey choice4 = installed;
        choice4.sourceSha = hx("6bde9ebe private choice 4");
        Json r = Json::object();
        r["strict"] = true;
        CHECK(cache.store(choice4, "complete", r).ok());
        CHECK(!cache.lookup(installed).hit);  // the wrong source with the right MIDI and score
        ReplayKey midiOnly;
        midiOnly.layer = "midi";
        midiOnly.candidateMidiSha = hx("f2d8f880 credited midi");
        midiOnly.referenceMidiSha = installed.referenceMidiSha;
        midiOnly.settingsSha = installed.settingsSha;
        midiOnly.toolchainSha = installed.toolchainSha;
        midiOnly.reader = installed.reader;
        Json m = Json::object();
        m["midi"] = 0.846;
        CHECK(cache.store(midiOnly, "complete", m).ok());
        ReplayKey again = midiOnly;  // the other source's export asks for the same MIDI-only calculation
        CHECK(cache.lookup(again).hit);
        ReplayKey mixed = midiOnly;
        mixed.sourceSha = installed.sourceSha;
        CHECK(!mixed.digest().ok() && mixed.digest().error().code == "cache.layer");
    }
    // ---- cold, warm and resumed runs through the controller agree
    {
        Json steps = Json::array();
        for (const char* id : {"a", "b", "c", "d"}) {
            Json s = Json::object();
            s["id"] = id;
            s["input_sha256"] = hx(std::string("in-") + id);
            steps.push(s);
        }
        Json pj = Json::object();
        pj["schema"] = "mg.experiment.controller/1";
        pj["title"] = "124";
        pj["question"] = "cache agreement";
        pj["parent"]["source_sha256"] = hx("p-src");
        pj["parent"]["midi_sha256"] = hx("p-mid");
        pj["steps"] = steps;
        const Plan p = parsePlan(pj).value();
        Counting inner;
        ReplayCache cache(root / "runs" / "cache");
        CachingExecutor exec(inner, cache, [](const Plan& plan, const Node& n) {
            ReplayKey k = baseKey();
            k.planSha = plan.digest;
            k.sourceSha = hx("candidate-" + n.inputDigest);
            return k;
        });
        Controller cold(root / "runs" / "cold", exec, RunOptions{});
        CHECK(cold.run(p).ok());
        CHECK(inner.calls.size() == 4 && cache.hits() == 0);
        Controller warm(root / "runs" / "warm", exec, RunOptions{});
        auto rw = warm.run(p);
        CHECK(rw.ok() && cache.hits() == 4);
        for (const auto& [id, n] : inner.calls) CHECK(n == 1);
        RunOptions stopEarly;
        stopEarly.stopAfterEvaluations = 2;
        Controller r1(root / "runs" / "resumed", exec, stopEarly);
        CHECK(r1.run(p).value().state == "paused");
        Controller r2(root / "runs" / "resumed", exec, RunOptions{});
        CHECK(r2.run(p).ok());
        const std::string coldBytes = bytes(root / "runs" / "cold" / "result.json");
        CHECK(coldBytes == bytes(root / "runs" / "warm" / "result.json"));
        CHECK(coldBytes == bytes(root / "runs" / "resumed" / "result.json"));
        for (const auto& [id, n] : inner.calls) CHECK(n == 1);
    }
    std::printf("replay_cache_check: OK\n");
    return 0;
}
