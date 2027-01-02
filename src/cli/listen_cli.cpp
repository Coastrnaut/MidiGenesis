// midigenesis listen (MG-632): the owner preference loop. `package` writes a blind, side-balanced A/B listening
// package (trial clips and a blank sheet in the listening folder, the answer key to a separate path outside it);
// `rank` joins a filled sheet with the key and prints the Bradley-Terry ranking weights, the consistency rate on
// repeated pairs and the provenance (synthetic-test ratings are never owner listening). Offline only: this command
// never contacts a model or the network and `rank` writes nothing.
// Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation.
#include <filesystem>
#include <iostream>
#include <map>
#include <string>

#include "midigenesis/analysis/preference_loop.h"
#include "midigenesis/core/option_number.h"
#include "midigenesis/core/project.h"
#include "command_usage.h"

using namespace mg;

void writeListenUsage(std::ostream& os) {
    os << "usage:\n"
                 "  midigenesis listen package --variants VARIANTS.json --out DIR --key KEY.json [--repeats N] [--seed N]\n"
                 "  midigenesis listen rank --key KEY.json --sheet SHEET.csv [--text]\n"
                 "  VARIANTS.json: {\"variants\":[{\"id\":\"v1\",\"clip\":\"v1.wav\"},...],\"pairs\":[[\"v1\",\"v2\"],...]}\n"
                 "  (clip paths relative to the VARIANTS.json folder; pairs optional, default all pairs).\n"
                 "  The key must lie outside DIR. Fill the sheet with A, B or = (or same) per trial and set provenance to\n"
                 "  owner-run when you filled it yourself; synthetic-test sheets are labelled fixtures, never owner listening.\n";
}

namespace {

int listenUsage() {
    writeListenUsage(std::cout);
    return 2;
}

int listenFail(int code, const Error& e) {
    std::cerr << "error: [" << e.code << "] " << e.message << "\n";
    return code;
}

int parseOpts(int argc, char** argv, std::map<std::string, std::string>& opts) {
    for (int i = 3; i < argc; ++i) {
        std::string s = argv[i];
        if (s.rfind("--", 0) != 0) return 2;
        std::string k = s.substr(2);
        if (i + 1 < argc && std::string(argv[i + 1]).rfind("--", 0) != 0) opts[k] = argv[++i];
        else opts[k] = "true";
    }
    return 0;
}

int cmdPackage(std::map<std::string, std::string>& opts) {
    for (const auto& [k, v] : opts)
        if (k != "variants" && k != "out" && k != "key" && k != "repeats" && k != "seed") return listenUsage();
    if (!opts.count("variants") || !opts.count("out") || !opts.count("key")) return listenUsage();
    pref::LoopDesign d;
    if (opts.count("repeats")) {  // MG-4870: a number is read whole, before any file
        const auto n = readWhole("--repeats", opts["repeats"]);
        if (!n.ok()) return listenFail(2, n.error());
        d.repeats = static_cast<std::size_t>(n.value());
    }
    if (opts.count("seed")) {
        const auto n = readWhole("--seed", opts["seed"]);
        if (!n.ok()) return listenFail(2, n.error());
        d.seed = n.value();
    }
    auto text = readText(opts["variants"], pref::kMaxLoopTextBytes);
    if (!text.ok()) return listenFail(3, text.error());
    auto j = Json::parse(text.value());
    if (!j.ok() || !j.value().isObject() || !j.value()["variants"].isArray())
        return listenFail(4, Error{"pref.loop.variants", "VARIANTS.json must be an object with a \"variants\" array"});
    const std::filesystem::path base = std::filesystem::path(opts["variants"]).parent_path();
    for (const auto& v : j.value()["variants"].asArray()) {
        if (!v.isObject() || !v["id"].isString() || !v["clip"].isString())
            return listenFail(4, Error{"pref.loop.variants", "every variant needs a string id and clip"});
        std::filesystem::path clip = v["clip"].asString();
        if (clip.is_relative()) clip = base / clip;
        d.variants.push_back({v["id"].asString(), clip.string()});
    }
    if (j.value().contains("pairs")) {
        if (!j.value()["pairs"].isArray()) return listenFail(4, Error{"pref.loop.pairs", "\"pairs\" must be an array of [a, b]"});
        for (const auto& p : j.value()["pairs"].asArray()) {
            if (!p.isArray() || p.size() != 2 || !p.asArray()[0].isString() || !p.asArray()[1].isString())
                return listenFail(4, Error{"pref.loop.pairs", "every pair is [a, b] with two variant ids"});
            d.pairs.push_back({p.asArray()[0].asString(), p.asArray()[1].asString()});
        }
    }
    auto p = pref::planListeningPackage(d);
    if (!p.ok()) return listenFail(5, p.error());
    if (auto s = pref::writeListeningPackage(p.value(), opts["out"], opts["key"]); !s.ok())
        return listenFail(s.error().code == "pref.loop.io" ? 3 : s.error().code == "pref.loop.same_file" ? 2 : 5, s.error());
    std::size_t repeats = 0;
    for (const auto& t : p.value().trials)
        if (t.repeatOf != 0) ++repeats;
    std::cout << "package " << p.value().id << " trials=" << p.value().trials.size() << " repeats=" << repeats
              << " max_side_imbalance=" << p.value().maxSideImbalance << " folder=" << opts["out"] << " key=" << opts["key"] << "\n"
              << "note: keep the key away from the listener; the folder holds only the trial clips and " << pref::kLoopSheetName << "\n";
    return 0;
}

int cmdRank(std::map<std::string, std::string>& opts) {
    for (const auto& [k, v] : opts)
        if (k != "key" && k != "sheet" && k != "text") return listenUsage();
    if (!opts.count("key") || !opts.count("sheet")) return listenUsage();
    auto keyText = readText(opts["key"], pref::kMaxLoopTextBytes);
    if (!keyText.ok()) return listenFail(3, keyText.error());
    auto key = pref::parseLoopKey(keyText.value());
    if (!key.ok()) return listenFail(4, key.error());
    auto sheetText = readText(opts["sheet"], pref::kMaxLoopTextBytes);
    if (!sheetText.ok()) return listenFail(3, sheetText.error());
    auto sheet = pref::parseListeningSheet(key.value(), sheetText.value());
    if (!sheet.ok()) return listenFail(sheet.error().code == "pref.loop.provenance" ? 5 : 4, sheet.error());
    auto r = pref::rankListeningSheet(key.value(), sheet.value());
    if (!r.ok()) return listenFail(5, r.error());
    if (opts.count("text")) std::cout << pref::loopResultText(r.value());
    else std::cout << pref::loopResultJson(r.value()).dump() << "\n";
    return 0;
}

}  // namespace

int runListenCommand(int argc, char** argv) {
    if (argc < 3) return listenUsage();
    const std::string sub = argv[2];
    std::map<std::string, std::string> opts;
    if (parseOpts(argc, argv, opts) != 0) return listenUsage();
    if (sub == "package") return cmdPackage(opts);
    if (sub == "rank") return cmdRank(opts);
    return listenUsage();
}
