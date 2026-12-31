// MG-986 core.r7_campaign_identity: the campaign runner (src/evolution/campaign.cpp) moved onto the platform seam
// (include/midigenesis/core/platform.h) must leave its Windows outputs byte-identical. Runs the dev fixture
// tests/fixtures/campaign_small.json into a fresh work dir and compares SHA-256 values with pins taken from the
// unchanged base build (main edd176914, before campaign.cpp changed): campaign.json, each job's best.mid, each job's
// result.json without `wallSeconds`, and checkpoint.json without `sessions`, `integritySha256` and each completed
// entry's `wallSeconds` (timing fields vary by run; projections use the canonical Json::dump()). The pins are Windows
// values; on another platform the hashes are printed and compared only when MG_R7_IDENTITY_PINS_ALL_PLATFORMS is set
// (Linux note identity is MG-985's test). Also checks the report's CPU time source names the platform source.
// Usage: r7_campaign_identity_check <fixture dir> <work dir>.
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <system_error>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/campaign.h"

namespace {
using namespace mg;
namespace fs = std::filesystem;

// Pins from the unchanged base build (Windows x64 MSVC Release, main edd176914).
const std::map<std::string, std::string>& pins() {
    static const std::map<std::string, std::string> p = {
        // PINS-BEGIN
        {"campaign.json", "d5f7e4cb554806f56de7503cdbf1d13db27bddfcef54f83fcca0bec239c21529"},
        {"checkpoint.json~timing", "1d47e67b3c940f96c052e18b779f238af006985443cb0043e13f561d2e7ed00c"},
        {"jobs/ambient-1/best.mid", "7cabe7a8f3f0803b028683b6658e1fbd21caae13dfd15b10bf15afd899bccbdb"},
        {"jobs/ambient-1/result.json~timing", "bd9e4f3d7e409d412a04951792b248a9923f43684859d2812b179d4943b858f2"},
        {"jobs/jazz-1/best.mid", "db13f09ed97b8d1b954f52858a860033fc8e96b7d480613e977ff887f4a18d67"},
        {"jobs/jazz-1/result.json~timing", "20ae1ae2bec8780089f53dee4076a5ecd4f242c3529c3e9a233664760566c720"},
        {"jobs/synthwave-1/best.mid", "7534b793a6a5dedbc012f71ef10d146713e5c21b700d16e952d34783f2626c2e"},
        {"jobs/synthwave-1/result.json~timing", "1e197675220d7782956b75e3cae191646bb570b674ee3b45918f78c149b18244"},
        {"jobs/techno-1/best.mid", "08a2670a1adeff0e84225337077a101f1df7363ac3defab4249b9bbe332d5c71"},
        {"jobs/techno-1/result.json~timing", "ce0ed03aaac42097bbb79c79d7b4bc4d57cc494cb99d928f4867baf433c3d46a"},
        // PINS-END
    };
    return p;
}

bool readBytes(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

bool readJson(const fs::path& p, Json& out) {
    std::string text;
    if (!readBytes(p, text)) return false;
    auto j = Json::parse(text);
    if (!j) return false;
    out = j.value();
    return true;
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_campaign_identity_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: r7_campaign_identity_check <fixture dir> <work dir>\n");
        return 2;
    }
    const fs::path fixture = fs::path(argv[1]) / "campaign_small.json";
    const fs::path work = fs::path(argv[2]);
    std::error_code ec;
    fs::remove_all(work, ec);

    Json cfgJson;
    if (!readJson(fixture, cfgJson)) {
        std::fprintf(stderr, "cannot read %s\n", fixture.string().c_str());
        return 1;
    }
    auto cfg = evo::campaignFromJson(cfgJson);
    if (!cfg) {
        std::fprintf(stderr, "fixture invalid: %s\n", cfg.error().message.c_str());
        return 1;
    }
    // MG-5404: the pins are from before the rule number for early first notes. The folder already holds the campaign without a number, as
    // the base build stored it, so the run goes on by the old rule and must give the same ten outputs.
    fs::create_directories(work, ec);
    if (cfg.value().earlyNotes || !writeTextAtomic(pathToUtf8(work / "campaign.json"), evo::campaignToJson(cfg.value()).dump(1), false).ok()) {
        std::fprintf(stderr, "cannot store the campaign without a rule number\n");
        return 1;
    }
    auto rep = evo::runCampaign(cfg.value(), pathToUtf8(work));
    if (!rep) {
        std::fprintf(stderr, "campaign failed: %s\n", rep.error().message.c_str());
        return 1;
    }
    if (rep.value().status != "complete" || rep.value().jobsCompleted != 4) {
        std::fprintf(stderr, "campaign incomplete: %s %d\n", rep.value().status.c_str(), rep.value().jobsCompleted);
        return 1;
    }
    const std::string wantSource = platform::kWindows ? "GetProcessTimes" : "getrusage";
    if (rep.value().session.cpuTimeSource != wantSource) {
        std::fprintf(stderr, "cpuTimeSource '%s' != '%s'\n", rep.value().session.cpuTimeSource.c_str(), wantSource.c_str());
        return 1;
    }

    std::map<std::string, std::string> got;
    std::string bytes;
    if (!readBytes(work / "campaign.json", bytes)) return 1;
    got["campaign.json"] = sha256Hex(bytes);
    for (const auto& job : cfg.value().jobs) {
        if (!readBytes(work / "jobs" / job.id / "best.mid", bytes)) {
            std::fprintf(stderr, "missing best.mid of %s\n", job.id.c_str());
            return 1;
        }
        got["jobs/" + job.id + "/best.mid"] = sha256Hex(bytes);
        Json r;
        if (!readJson(work / "jobs" / job.id / "result.json", r) || !r.isObject()) return 1;
        r.mutObject().erase("wallSeconds");
        got["jobs/" + job.id + "/result.json~timing"] = sha256Hex(r.dump());
    }
    Json cp;
    if (!readJson(work / "checkpoint.json", cp) || !cp.isObject()) return 1;
    cp.mutObject().erase("sessions");
    cp.mutObject().erase("integritySha256");
    for (auto& e : cp["completed"].mutArray())
        if (e.isObject()) e.mutObject().erase("wallSeconds");
    got["checkpoint.json~timing"] = sha256Hex(cp.dump());

    for (const auto& [label, sha] : got) std::printf("PIN %s %s\n", label.c_str(), sha.c_str());
    const bool compare = platform::kWindows || std::getenv("MG_R7_IDENTITY_PINS_ALL_PLATFORMS") != nullptr;
    if (!compare) {
        std::printf("r7_campaign_identity_check: OK (pins are Windows values; hashes printed, not compared on %s)\n",
                    std::string(platform::kPlatformName).c_str());
        return 0;
    }
    if (pins().size() != 10 || got.size() != 10) {
        std::fprintf(stderr, "pins not recorded (%zu pins, %zu outputs)\n", pins().size(), got.size());
        return 1;
    }
    int bad = 0;
    for (const auto& [label, sha] : got) {
        auto it = pins().find(label);
        if (it == pins().end() || it->second != sha) {
            std::fprintf(stderr, "DIFFERS %s: got %s, pinned %s\n", label.c_str(), sha.c_str(),
                         it == pins().end() ? "(none)" : it->second.c_str());
            ++bad;
        }
    }
    if (bad) return 1;
    fs::remove_all(work, ec);
    std::printf("r7_campaign_identity_check: OK (10 pins equal)\n");
    return 0;
}
