// MG-1045 `kit packet --pairs FILE --seed N --out DIR --key-file FILE` (KIT-05, R8F37-AC03): the blind listening packet.
//
// Pairs file (mg.kit.pairs/1): {pairs: [{a: SIDE, b: SIDE, render_a?, render_b?}], build?, version?}, SIDE =
// {attempt_id, arm, file, sha256?, brief_id, render, seed?, build?, version?}; paths relative to the pairs file.
// Each pair's two sides must share brief id and render settings (else exit 7 evidence.kit.pair_unmatched); 1-200 pairs
// (else evidence.kit.range); the key must lie outside the listener folder (evidence.kit.key_inside_packet); the folder
// must be new or empty (evidence.kit.packet_exists). Everything is checked before anything is written.
//
// The order of each pair is drawn with mg.kit.order/1 (MG-1043 OrderGen seeded with the packet seed and the 0-based pair
// index, a Fisher-Yates shuffle of [a, b]); the first drawn side is labelled X. Copies are written with the product SMF
// writer after removing meta events 0x01-0x07 (text, copyright, track name, instrument, lyric, marker, cue point),
// sequencer-specific 0x7F and SysEx; notes, programs, controllers, tempo and metre stay. Operator renders, when given,
// are copied unchanged as pair-NN-X.<ext> / pair-NN-Y.<ext>; nothing is rendered. The listener folder holds the copies,
// index.csv (pair,file,bytes,sha256) and answers.csv (pair,choice,allowed; every choice blank). The key
// (mg.kit.packet_key/1) is written only at --key-file (not `--key`: the general secret-like argument check refuses
// any option named key). The packet never holds or invents a listener response.
//
// Leak scan (research R6): every arm id, attempt id, seed, build and version string of the key that is at least 4
// characters long is searched, case-sensitive and case-insensitive, in every file name and every byte of every file of
// the listener folder; shorter strings are listed `not_scannable`. Any hit: exit 5 evidence.kit.label_leak.
#include "../verify/verify.h"
#include "../run/run.h"

#include "canonjson.h"
#include "midigenesis/midi/smf.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <set>

namespace mgevidence::kit::ver {

namespace {

constexpr std::size_t kMaxPairs = 200;
const char* kChoices = "X|Y|tie|neither|not evaluated";

fs::path absNorm(const fs::path& p) {
    std::error_code ec;
    return fs::weakly_canonical(fs::absolute(p, ec), ec);
}

bool insideOrEqual(const fs::path& child, const fs::path& parent) {
    const std::string c = pathToUtf8(absNorm(child)), p = pathToUtf8(absNorm(parent));
    if (c == p) return true;
    return c.size() > p.size() && c.compare(0, p.size(), p) == 0 && (c[p.size()] == '/' || c[p.size()] == '\\');
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return s;
}

std::string pairName(std::size_t n, const std::string& label, const std::string& ext) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "pair-%02zu-", n);
    return std::string(buf) + label + ext;
}

struct Source {
    mg::Json side;
    fs::path file;
    std::string sha;
    std::string stripped;  // the listener copy
};

std::string stripCopy(const std::string& bytes, const std::string& what) {
    auto r = mg::midi::readSmf(std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
    if (!r.ok()) fail5("source_invalid", what + " is not a readable SMF: " + r.error().code);
    mg::midi::SmfFile f = r.value();
    for (auto& t : f.tracks)
        t.events.erase(std::remove_if(t.events.begin(), t.events.end(),
                                      [](const mg::midi::RawEvent& e) {
                                          return e.isSysEx() || (e.isMeta() && ((e.metaType >= 0x01 && e.metaType <= 0x07) || e.metaType == 0x7F));
                                      }),
                       t.events.end());
    const auto out = mg::midi::writeSmf(f);
    return std::string(out.begin(), out.end());
}

}  // namespace

Command packetCommand() {
    Command c;
    c.name = "kit packet";
    c.summary = "MG-1045: blind listening packet (neutral X/Y copies, blank answer form, key outside, leak scan)";
    c.schema = "mg.kit.packet/1";
    c.usage = "--pairs FILE --seed N --out DIR --key-file FILE";
    c.valueOptions = {"pairs", "seed", "out", "key-file"};
    c.run = [](const Args& a) {
        const fs::path pairsFile = pathFromUtf8(need(a, "pairs")), outDir = pathFromUtf8(need(a, "out")), keyFile = pathFromUtf8(need(a, "key-file"));
        const std::string seedText = need(a, "seed");
        if (seedText.empty() || seedText.size() > 19 || !std::all_of(seedText.begin(), seedText.end(), [](unsigned char ch) { return std::isdigit(ch); }))
            throw EvidenceError(kExitUsage, "evidence.usage", "--seed is a non-negative decimal integer");
        const std::uint64_t seed = std::stoull(seedText);
        if (insideOrEqual(keyFile, outDir))
            refuse7("key_inside_packet", "the key " + pathToUtf8(keyFile) + " is inside or equal to the listener folder " + pathToUtf8(outDir));
        const mg::Json doc = loadJson(pairsFile, "pairs file");
        if (doc["schema"].asString() != "mg.kit.pairs/1" || !doc["pairs"].isArray()) fail5("json_invalid", "a pairs file is mg.kit.pairs/1 with `pairs`");
        const auto& pairs = doc["pairs"].asArray();
        if (pairs.empty() || pairs.size() > kMaxPairs)
            refuse7("range", "a packet holds 1-200 pairs (" + std::to_string(pairs.size()) + " given)");
        std::error_code ec;
        if (fs::exists(outDir, ec) && !fs::is_empty(outDir, ec)) refuse7("packet_exists", pathToUtf8(outDir) + " exists and is not empty");
        const fs::path base = pairsFile.parent_path();

        // every check before any write
        std::vector<std::array<Source, 2>> src(pairs.size());
        for (std::size_t i = 0; i < pairs.size(); ++i) {
            const std::string pn = "pair " + std::to_string(i + 1);
            for (int s = 0; s < 2; ++s) {
                const mg::Json& side = pairs[i][s == 0 ? "a" : "b"];
                for (const char* k : {"attempt_id", "arm", "file", "brief_id"})
                    if (!side[k].isString() || side[k].asString().empty()) fail5("json_invalid", pn + ": side " + (s == 0 ? "a" : "b") + " needs `" + k + "`");
                Source& so = src[i][s];
                so.side = side;
                so.file = base / pathFromUtf8(side["file"].asString());
                const auto bytes = readBytes(so.file);
                if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", pn + ": cannot read " + pathToUtf8(so.file));
                so.sha = sha256(*bytes);
                if (side.contains("sha256") && side["sha256"].asString() != so.sha)
                    fail5("source_hash", pn + ": " + side["file"].asString() + " does not match its sha256");
                so.stripped = stripCopy(*bytes, pn + " " + side["file"].asString());
            }
            const mg::Json &sa = src[i][0].side, &sb = src[i][1].side;
            if (sa["brief_id"] != sb["brief_id"]) refuse7("pair_unmatched", pn + ": the two files are for different briefs");
            if (!(sa["render"] == sb["render"])) refuse7("pair_unmatched", pn + ": the two files have different render settings");
            for (const char* rk : {"render_a", "render_b"})
                if (pairs[i].contains(rk) && !fs::exists(base / pathFromUtf8(pairs[i][rk].asString()), ec))
                    throw EvidenceError(kExitIo, "evidence.io.read", pn + ": the render " + pairs[i][rk].asString() + " does not exist");
        }

        fs::create_directories(outDir, ec);
        std::string index = "pair,file,bytes,sha256\n", answers = "pair,choice,allowed\n";
        mg::Json keyPairs = mg::Json::array();
        std::set<std::string> strings;
        strings.insert(seedText);
        for (const char* k : {"build", "version"})
            if (doc[k].isString()) strings.insert(doc[k].asString());
        auto put = [&](std::size_t n, const std::string& name, const std::string& bytes) {
            if (!writeBytes(outDir / pathFromUtf8(name), bytes)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + name);
            index += std::to_string(n) + "," + name + "," + std::to_string(bytes.size()) + "," + sha256(bytes) + "\n";
        };
        for (std::size_t i = 0; i < pairs.size(); ++i) {
            const std::size_t n = i + 1;
            OrderGen g(seed, i);
            const auto order = armOrder(g, 2);
            mg::Json kp = mg::Json::object();
            kp["pair"] = static_cast<std::int64_t>(n);
            for (int k = 0; k < 2; ++k) {
                const std::string label = k == 0 ? "X" : "Y";
                const Source& so = src[i][order[k]];
                const std::string name = pairName(n, label, ".mid");
                put(n, name, so.stripped);
                mg::Json e = mg::Json::object();
                e["source"] = order[k] == 0 ? "a" : "b";
                for (const char* f : {"attempt_id", "arm", "brief_id", "seed", "build", "version"})
                    if (so.side.contains(f)) e[f] = so.side[f];
                e["source_file"] = so.side["file"];
                e["source_sha256"] = so.sha;
                e["packet_file"] = name;
                e["packet_sha256"] = sha256(so.stripped);
                const char* rk = order[k] == 0 ? "render_a" : "render_b";
                if (pairs[i].contains(rk)) {
                    const fs::path rp = base / pathFromUtf8(pairs[i][rk].asString());
                    const auto rb = readBytes(rp);
                    if (!rb) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read the render " + pathToUtf8(rp));
                    const std::string rname = pairName(n, label, pathToUtf8(rp.extension()));
                    put(n, rname, *rb);
                    e["render_file"] = rname;
                    e["render_sha256"] = sha256(*rb);
                }
                kp[label] = e;
                for (const char* f : {"attempt_id", "arm", "build", "version"})
                    if (so.side[f].isString()) strings.insert(so.side[f].asString());
                if (so.side["seed"].isInt()) strings.insert(std::to_string(so.side["seed"].asInt()));
                if (so.side["seed"].isString()) strings.insert(so.side["seed"].asString());
            }
            keyPairs.push(kp);
            answers += std::to_string(n) + ",," + kChoices + "\n";
        }
        if (!writeBytes(outDir / "index.csv", index) || !writeBytes(outDir / "answers.csv", answers))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the index or the answer form");
        mg::Json key = mg::Json::object();
        key["schema"] = "mg.kit.packet_key/1";
        key["seed"] = seedText;
        key["generator"] = "mg.kit.order/1";
        key["pairs"] = keyPairs;
        key["pairs_sha256"] = sha256(*readBytes(pairsFile));
        if (!writeBytes(keyFile, dumps(key, Form::PrettyUnicode) + "\n")) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the key");

        // leak scan of the listener folder
        mg::Json leaks = mg::Json::array(), notScannable = mg::Json::array(), scanned = mg::Json::array();
        std::vector<std::pair<std::string, std::string>> files;  // name, bytes
        for (auto it = fs::recursive_directory_iterator(outDir, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
            if (!it->is_regular_file(ec)) continue;
            std::string rel = pathToUtf8(fs::relative(it->path(), outDir, ec));
            std::replace(rel.begin(), rel.end(), '\\', '/');
            files.emplace_back(rel, readBytes(it->path()).value_or(""));
        }
        std::sort(files.begin(), files.end());
        for (const auto& s : strings) {
            if (s.size() < 4) {
                notScannable.push(s);
                continue;
            }
            scanned.push(s);
            const std::string ls = lower(s);
            for (const auto& [name, bytes] : files)
                for (const auto& [where, text] : {std::pair<std::string, const std::string*>{"name", &name}, {"bytes", &bytes}}) {
                    const bool exact = text->find(s) != std::string::npos;
                    if (!exact && lower(*text).find(ls) == std::string::npos) continue;
                    mg::Json l = mg::Json::object();
                    l["string"] = s;
                    l["file"] = name;
                    l["where"] = where;
                    l["case"] = exact ? "exact" : "folded";
                    leaks.push(l);
                }
        }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.packet/1";
        r["pairs"] = static_cast<std::int64_t>(pairs.size());
        r["files"] = static_cast<std::int64_t>(files.size());
        r["choices"] = kChoices;
        r["scanned_strings"] = static_cast<std::int64_t>(scanned.size());
        r["not_scannable"] = notScannable;
        r["leaks"] = leaks;
        r["key_sha256"] = sha256(*readBytes(keyFile));
        if (leaks.size() > 0)
            fail5("label_leak", std::to_string(leaks.size()) + " forbidden string hit(s) in the listener folder; first: '" + leaks.asArray()[0]["string"].asString() +
                                    "' in " + leaks.asArray()[0]["file"].asString() + " (" + leaks.asArray()[0]["where"].asString() + ")");
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::kit::ver
