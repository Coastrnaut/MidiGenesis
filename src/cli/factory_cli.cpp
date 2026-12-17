// midigenesis factory (MG-3653, owner decision 195): brief | pool | check-pool. Builds factory briefs from a typed
// request and a seed, writes seeded brief pools and checks them. Offline: no model call, no network.
// Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation. Contract: specs/3653-mg-3653-factory-brief/contracts/cli.md.
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/factory_brief.h"
#include "option_table.h"

using namespace mg;

namespace {

constexpr std::size_t kMaxFactoryFileBytes = 16u * 1024u * 1024u;

int factoryUsage() {
    std::cerr << "usage:\n"
                 "  midigenesis factory brief --profile ID --seed S [--title T] [--tempo N] [--metre A/B] [--swing N]\n"
                 "        [--scale \"TONIC MODE\"] [--family F] [--front L,L[,L,L]] [--grid \"...\"]\n"
                 "        [--hook \"LANE:NOTE/STEPS,...^TOP\"] [--form \"DENSITY:NAME=BARS,...\"] [--surprise T] [--ending T]\n"
                 "        [--out FILE.json]\n"
                 "  midigenesis factory pool --profile ID --count N --seed S --out POOL.json\n"
                 "  midigenesis factory check-pool POOL.json\n"
                 "  midigenesis factory import POOL.tsv --profile ID --out POOL.json\n";
    return 2;
}

int factoryFail(int code, const std::string& id, const std::string& msg) {
    std::cerr << "error: [" << id << "] " << msg << "\n";
    return code;
}

bool wholeNumber(const std::string& s, std::uint64_t& out) {
    if (s.empty() || s.size() > 20 || s.find_first_not_of("0123456789") != std::string::npos) return false;
    try {
        out = std::stoull(s);
    } catch (...) {
        return false;
    }
    return true;
}

bool smallInt(const std::string& s, int& out) {
    std::uint64_t v = 0;
    if (!wholeNumber(s, v) || v > 100000) return false;
    out = static_cast<int>(v);
    return true;
}

int writeNew(const std::string& path, const std::string& text) {
    std::error_code ec;
    if (std::filesystem::exists(path, ec)) return factoryFail(5, "factory.exists", path + " exists; it is never overwritten");
    auto st = midi::writeFileAtomic(path, std::vector<std::uint8_t>(text.begin(), text.end()));
    if (!st) return factoryFail(3, "cli.io", st.error().message);
    return 0;
}

int cmdBrief(const cli::ParsedOptions& o) {
    if (!o.values.count("profile") || !o.values.count("seed")) return factoryUsage();
    factory::BriefRequest q;
    q.profile = o.values.at("profile");
    if (!wholeNumber(o.values.at("seed"), q.seed)) return factoryFail(2, "cli.usage", "--seed must be an unsigned 64-bit number");
    auto get = [&](const char* k) -> std::optional<std::string> {
        auto it = o.values.find(k);
        return it == o.values.end() ? std::nullopt : std::optional<std::string>(it->second);
    };
    q.title = get("title");
    q.metre = get("metre");
    q.family = get("family");
    q.riffGrid = get("grid");
    q.surprise = get("surprise");
    q.ending = get("ending");
    for (const char* k : {"tempo", "swing"}) {
        if (auto v = get(k)) {
            int n = 0;
            if (!smallInt(*v, n)) return factoryFail(5, "factory.brief_range", std::string(k) + ": '" + *v + "' is not a whole number");
            (std::string(k) == "tempo" ? q.tempo : q.swing) = n;
        }
    }
    if (auto v = get("scale")) {
        const auto sp = v->find(' ');
        if (sp == std::string::npos) return factoryFail(5, "factory.brief_range", "scale: write \"TONIC MODE\"");
        q.tonic = v->substr(0, sp);
        q.mode = v->substr(sp + 1);
    }
    if (auto v = get("front")) {
        std::vector<std::string> lanes;
        std::stringstream ss(*v);
        for (std::string l; std::getline(ss, l, ',');) lanes.push_back(l);
        q.frontLanes = lanes;
    }
    if (auto v = get("hook")) {
        auto h = factory::parseHook(*v);
        if (!h) return factoryFail(5, h.error().code, h.error().message);
        q.hook = h.value();
    }
    if (auto v = get("form")) {
        auto f = factory::parseForm(*v);
        if (!f) return factoryFail(5, f.error().code, f.error().message);
        q.form = f.value();
    }
    auto b = factory::buildBrief(q);
    if (!b) return factoryFail(5, b.error().code, b.error().message);
    const std::string text = factory::briefToJson(b.value()).dump() + "\n";
    if (auto out = get("out")) {
        if (int rc = writeNew(*out, text)) return rc;
        std::cout << "brief: " << b.value().title << ", sha256 " << b.value().sha256 << ", " << *out << "\n";
        return 0;
    }
    std::cout << text;
    return 0;
}

int cmdPool(const cli::ParsedOptions& o) {
    for (const char* k : {"profile", "count", "seed", "out"})
        if (!o.values.count(k)) return factoryUsage();
    std::uint64_t seed = 0, count = 0;
    if (!wholeNumber(o.values.at("seed"), seed)) return factoryFail(2, "cli.usage", "--seed must be an unsigned 64-bit number");
    if (!wholeNumber(o.values.at("count"), count) || count < 1 || count > static_cast<std::uint64_t>(factory::kMaxPoolCount))
        return factoryFail(2, "cli.usage", "--count must be 1-1000");
    const std::string out = o.values.at("out");
    std::error_code ec;
    if (std::filesystem::exists(out, ec)) return factoryFail(5, "factory.exists", out + " exists; it is never overwritten");
    auto p = factory::makePool(o.values.at("profile"), static_cast<int>(count), seed);
    if (!p) return factoryFail(5, p.error().code, p.error().message);
    if (int rc = writeNew(out, factory::poolToJson(p.value()).dump(1) + "\n")) return rc;
    std::cout << "pool: " << p.value().briefs.size() << " briefs, sha256 " << p.value().sha256 << ", " << out << "\n";
    return 0;
}

bool readSmall(const std::string& path, std::string& text, int& rc) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        rc = factoryFail(3, "cli.io", "cannot read " + path);
        return false;
    }
    in.seekg(0, std::ios::end);
    const auto size = in.tellg();
    if (size < 0 || static_cast<std::size_t>(size) > kMaxFactoryFileBytes) {
        rc = factoryFail(3, "cli.io", path + " is over 16 MiB");
        return false;
    }
    in.seekg(0, std::ios::beg);
    std::ostringstream ss;
    ss << in.rdbuf();
    text = ss.str();
    return true;
}

int cmdImport(const cli::ParsedOptions& o) {
    if (o.positional.size() != 1 || !o.values.count("profile") || !o.values.count("out")) return factoryUsage();
    std::string text;
    int rc = 0;
    if (!readSmall(o.positional[0], text, rc)) return rc;
    const std::string out = o.values.at("out");
    std::error_code ec;
    if (std::filesystem::exists(out, ec)) return factoryFail(5, "factory.exists", out + " exists; it is never overwritten");
    auto p = factory::importPool(text, o.values.at("profile"));
    if (!p) return factoryFail(5, p.error().code, p.error().message);
    if (int w = writeNew(out, factory::poolToJson(p.value()).dump(1) + "\n")) return w;
    std::cout << "import: " << p.value().briefs.size() << " briefs, sha256 " << p.value().sha256 << ", " << out << "\n";
    return 0;
}

int cmdCheckPool(const cli::ParsedOptions& o) {
    if (o.positional.size() != 1) return factoryUsage();
    const std::string path = o.positional[0];
    std::ifstream in(path, std::ios::binary);
    if (!in) return factoryFail(3, "cli.io", "cannot read " + path);
    in.seekg(0, std::ios::end);
    const auto size = in.tellg();
    if (size < 0 || static_cast<std::size_t>(size) > kMaxFactoryFileBytes) return factoryFail(3, "cli.io", path + " is over 16 MiB");
    in.seekg(0, std::ios::beg);
    std::ostringstream ss;
    ss << in.rdbuf();
    auto j = Json::parse(ss.str());
    if (!j) return factoryFail(4, "cli.parse", path + ": " + j.error().message);
    const auto problems = factory::checkPool(j.value());
    for (const auto& p : problems) std::cout << "brief " << p.number << ": " << p.code << ": " << p.detail << "\n";
    const std::size_t n = j.value()["briefs"].isArray() ? j.value()["briefs"].size() : 0;
    std::cout << "check-pool: " << n << " briefs, " << problems.size() << " problems (" << factory::kNameGuardVersion << ")\n";
    return problems.empty() ? 0 : 5;
}

}  // namespace

int runFactoryCommand(int argc, char** argv) {
    if (argc < 3) return factoryUsage();
    const std::string sub = argv[2];
    std::vector<std::string> args(argv, argv + argc);
    cli::OptionTable t;
    if (sub == "brief")
        t.valued = {"profile", "seed", "title", "tempo", "metre", "swing", "scale", "family", "front", "grid", "hook", "form",
                    "surprise", "ending", "out"};
    else if (sub == "pool") t.valued = {"profile", "count", "seed", "out"};
    else if (sub == "check-pool") t.valued = {};
    else if (sub == "import") t.valued = {"profile", "out"};
    else return factoryUsage();
    const auto o = cli::parseOptions(args, 3, t, "factory " + sub);
    if (o.help) return factoryUsage();
    if (!o.error.empty()) return factoryFail(2, "cli.usage", o.error);
    if (sub == "brief") return o.positional.empty() ? cmdBrief(o) : factoryUsage();
    if (sub == "pool") return o.positional.empty() ? cmdPool(o) : factoryUsage();
    if (sub == "import") return cmdImport(o);
    return cmdCheckPool(o);
}
