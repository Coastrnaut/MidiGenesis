// MG-1140 S7: `mg_evidence listening-check --packet DIR --key-dir DIR [--json]` (b5 section 12, runbook step 8).
// Read-only: renders nothing, writes nothing. Verifies the listener folder against the key folder written by
// `studio listen packet` and scans every listener file name and byte for key and provenance values (FR-020, FR-021).
// Findings name the listener file and the field kind only, never the value. Contract:
// specs/1140-mg-1140-listening-packet/contracts/listening-check.md.
#include "commands.h"
#include "files.h"

#include "midigenesis/analysis/listening_draw.h"
#include "midigenesis/analysis/preference_loop.h"

#include <algorithm>
#include <map>
#include <set>

namespace mgevidence {

namespace {

using mg::Json;
namespace L = mg::analysis::listen;

constexpr std::uint64_t kWavBytes = 7938044;
constexpr const char* kLabel = "exploratory listening; round8 build, not main";

struct Findings {
    std::vector<std::pair<std::string, std::string>> list;  // code, detail
    void add(const std::string& code, const std::string& detail) { list.emplace_back(code, detail); }
};

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>((c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
    return s;
}

std::uint32_t le32(const std::string& b, std::size_t at) {
    return static_cast<std::uint32_t>(static_cast<unsigned char>(b[at])) | static_cast<std::uint32_t>(static_cast<unsigned char>(b[at + 1])) << 8 |
           static_cast<std::uint32_t>(static_cast<unsigned char>(b[at + 2])) << 16 | static_cast<std::uint32_t>(static_cast<unsigned char>(b[at + 3])) << 24;
}
std::uint16_t le16(const std::string& b, std::size_t at) {
    return static_cast<std::uint16_t>(static_cast<unsigned char>(b[at]) | static_cast<unsigned char>(b[at + 1]) << 8);
}

bool wavFormatOk(const std::string& b) {
    return b.size() == kWavBytes && b.compare(0, 4, "RIFF") == 0 && le32(b, 4) == kWavBytes - 8 && b.compare(8, 8, "WAVEfmt ") == 0 &&
           le32(b, 16) == 16 && le16(b, 20) == 1 && le16(b, 22) == 2 && le32(b, 24) == 44100 && le16(b, 34) == 16 &&
           b.compare(36, 4, "data") == 0 && le32(b, 40) == kWavBytes - 44;
}

std::string baseName(const std::string& p) {
    const auto s = p.find_last_of("/\\");
    return s == std::string::npos ? p : p.substr(s + 1);
}

Outcome runCheck(const Args& a) {
    const std::string packet = a.value("packet").value_or(""), keyDir = a.value("key-dir").value_or("");
    if (packet.empty() || keyDir.empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "give --packet and --key-dir");
    Findings f;
    if (lower(packet).find("holdout") != std::string::npos || lower(keyDir).find("holdout") != std::string::npos) {
        f.add("listen.check.forbidden_path", "a given path names a forbidden folder");
        throw EvidenceError(kExitValidation, "listen.check.forbidden_path", "listen.check.forbidden_path: a given path names a forbidden folder");
    }
    if (mg::pref::pathInsideFolder(keyDir, packet) || mg::pref::pathInsideFolder(packet, keyDir))
        throw EvidenceError(kExitValidation, "listen.check.key_inside", "listen.check.key_inside: the key folder and the packet folder overlap");
    const fs::path pk = pathFromUtf8(packet), kd = pathFromUtf8(keyDir);
    const auto keyBytes = readBytes(kd / "key.json");
    if (!keyBytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read key.json in the key folder");
    auto kj = Json::parse(*keyBytes);
    if (!kj || kj.value()["schema"].asString() != "mg.listen.key/1")
        throw EvidenceError(kExitValidation, "listen.check.mapping", "listen.check.mapping: key.json is not an mg.listen.key/1 key");
    const Json& key = kj.value();
    const Json& h = key["header"];

    // Expected listener files and the draw recomputed from the key.
    L::DrawResult d;
    std::set<std::string> expected = {"README.txt", "sheet.csv", "partA.m3u8", "partB.m3u8", "packet-manifest.json"};
    std::map<std::string, std::string> wavSha;  // name -> sha256 recorded in the key
    std::set<std::string> codes;
    int oOnA = 0, oOnB = 0;
    std::map<std::string, int> perBrief;
    for (const auto& t : key["part_a"].asArray()) {
        L::PartATrial tr;
        tr.trial = t["trial"].asString();
        tr.code = t["code"].asString();
        tr.file_a = t["file_a"].asString();
        tr.file_b = t["file_b"].asString();
        tr.side_a.sha256 = t["side_a"]["sha256"].asString();
        tr.side_b.sha256 = t["side_b"]["sha256"].asString();
        d.part_a.push_back(tr);
        expected.insert(tr.file_a);
        expected.insert(tr.file_b);
        wavSha[tr.file_a] = t["side_a"]["record"]["wav_sha256"].asString();
        wavSha[tr.file_b] = t["side_b"]["record"]["wav_sha256"].asString();
        if (!codes.insert(tr.code).second) f.add("listen.check.codes", tr.trial + " repeats a code");
        if (tr.file_a != tr.trial + "_" + tr.code + "_A.wav" || tr.file_b != tr.trial + "_" + tr.code + "_B.wav")
            f.add("listen.check.codes", tr.trial + " file names do not carry its code");
        (t["o_side"].asString() == "A" ? oOnA : oOnB)++;
        if (++perBrief[t["brief_id"].asString()] > 1) f.add("listen.check.brief", tr.trial + " repeats a brief");
    }
    std::set<std::string> lanesCovered;
    for (const auto& b : key["part_b"].asArray()) {
        L::PartBItem it;
        it.item = b["item"].asString();
        it.code = b["code"].asString();
        it.filename = b["filename"].asString();
        it.sha256 = b["sha256"].asString();
        d.part_b.push_back(it);
        expected.insert(it.filename);
        wavSha[it.filename] = b["record"]["wav_sha256"].asString();
        if (!codes.insert(it.code).second) f.add("listen.check.codes", it.item + " repeats a code");
        if (it.filename != it.item + "_" + it.code + ".wav") f.add("listen.check.codes", it.item + " file name does not carry its code");
        lanesCovered.insert(b["lane"].asString());
    }
    for (const auto& c : codes) {
        bool ok = c.size() == 6;
        for (char ch : c) ok = ok && L::kCodeAlphabet.find(ch) != std::string_view::npos;
        if (!ok) f.add("listen.check.codes", "a code is not 6 characters of the alphabet");
    }
    if (std::abs(oOnA - oOnB) > 1) f.add("listen.check.balance", "part A sides differ by more than 1");
    const auto poolSize = static_cast<std::size_t>(h["pool_size"].asInt());
    if (d.part_b.size() < poolSize)
        for (const auto& l : h["lanes_present"].asArray())
            if (!lanesCovered.count(l.asString())) f.add("listen.check.lanes", "a present lane has no part B item");
    if (L::mappingSha256(L::mappingLines(d)) != h["mapping_sha256"].asString())
        f.add("listen.check.mapping", "mapping_sha256 recomputed from the key differs from the key header");

    // File set, format and hashes.
    std::vector<std::pair<std::string, std::string>> files;  // name, bytes
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(pk, ec)) {
        const std::string name = pathToUtf8(e.path().filename());
        if (!e.is_regular_file()) {
            f.add("listen.check.files", name + " is not a regular file");
            continue;
        }
        auto b = readBytes(e.path());
        files.emplace_back(name, b ? *b : std::string());
    }
    if (ec) throw EvidenceError(kExitIo, "evidence.io.read", "cannot list the packet folder");
    std::sort(files.begin(), files.end());
    std::set<std::string> present;
    for (const auto& [n, b] : files) present.insert(n);
    for (const auto& n : present)
        if (!expected.count(n)) f.add("listen.check.files", n + " is not a packet file");
    for (const auto& n : expected)
        if (!present.count(n)) f.add("listen.check.files", n + " is missing");
    std::map<std::string, std::string> manifestSha;
    std::string manifestBytes;
    for (const auto& [n, b] : files)
        if (n == "packet-manifest.json") manifestBytes = b;
    if (auto mj = Json::parse(manifestBytes); mj)
        for (const auto& e : mj.value()["files"].asArray())
            if (e.contains("sha256")) manifestSha[e["name"].asString()] = e["sha256"].asString();
    for (const auto& [n, b] : files) {
        if (n.size() < 4 || n.substr(n.size() - 4) != ".wav") continue;
        if (!wavFormatOk(b)) f.add("listen.check.format", n + " is not a 1,984,500-frame 44100 Hz stereo 16-bit WAV");
        const std::string s = sha256(b);
        if (manifestSha[n] != s || wavSha[n] != s) f.add("listen.check.hash", n + " differs from its manifest or key sha256");
    }

    // Provenance.
    std::string branch, commit, binSha;
    const auto provBytes = readBytes(kd / "provenance.json");
    auto pj = provBytes ? Json::parse(*provBytes) : mg::Result<Json>::fail("x", "x");
    if (!pj || pj.value()["label"].asString() != kLabel || pj.value()["packet_manifest_sha256"].asString() != sha256(manifestBytes) ||
        pj.value()["key_sha256"].asString() != sha256(*keyBytes)) {
        f.add("listen.check.provenance", "provenance.json is missing, unlabelled or does not pin this manifest and key");
    } else {
        branch = pj.value()["build_branch"].asString();
        commit = pj.value()["build_commit"].asString();
        binSha = pj.value()["bin_manifest_sha256"].asString();
    }

    // Leak scan (FR-021): kind -> values.
    std::vector<std::pair<std::string, std::string>> targets;
    auto target = [&](const std::string& kind, const std::string& v) {
        if (!v.empty()) targets.emplace_back(kind, v);
    };
    for (const auto& t : key["part_a"].asArray()) {
        target("brief", t["brief_id"].asString());
        target("seed_label", t["seed_label"].asString());
        for (const char* side : {"side_a", "side_b"}) {
            target("arm", t[side]["arm"].asString());
            target("source_path", t[side]["source_path"].asString());
            target("source_path", baseName(t[side]["source_path"].asString()));
            target("source_sha256", t[side]["sha256"].asString());
            target("section_label", t[side]["record"]["section_label"].asString());
        }
    }
    for (const auto& b : key["part_b"].asArray()) {
        target("lane", b["lane"].asString());
        target("build", b["build"].asString());
        target("source_path", b["source_path"].asString());
        target("source_path", baseName(b["source_path"].asString()));
        target("source_sha256", b["sha256"].asString());
        target("section_label", b["record"]["section_label"].asString());
    }
    for (const auto& l : h["lanes"].asArray()) {
        target("lane", l["name"].asString());
        if (l["build"].asString() != "unknown") target("build", l["build"].asString());
    }
    target("build_branch", branch);
    target("build_commit", commit);
    for (std::size_t k = 7; k <= 12 && k < commit.size(); ++k) target("build_commit", commit.substr(0, k));
    target("bin_manifest_sha256", binSha);
    target("version", h["renderer"]["version"].asString());
    target("version", h["renderer"]["name"].asString());
    std::set<std::string> notScannable;
    std::set<std::string> leaks;
    for (const auto& [kind, v] : targets) {
        if (v.size() < 4) {
            notScannable.insert(kind);
            continue;
        }
        for (const auto& [n, b] : files)
            if (n.find(v) != std::string::npos || b.find(v) != std::string::npos) leaks.insert(n + " (" + kind + ")");
    }
    for (const auto& l : leaks) f.add("listen.check.leak", l);

    Json result = Json::object();
    result["schema"] = "mg.evidence.listening_check/1";
    result["packet_files"] = static_cast<std::int64_t>(files.size());
    result["targets"] = static_cast<std::int64_t>(targets.size());
    Json ns = Json::array();
    for (const auto& k : notScannable) ns.push(k);
    result["not_scannable"] = ns;
    result["leaks"] = static_cast<std::int64_t>(leaks.size());
    if (!f.list.empty()) {
        std::string msg;
        for (const auto& [c, detail] : f.list) msg += (msg.empty() ? "" : "; ") + c + ": " + detail;
        throw EvidenceError(kExitValidation, f.list.front().first, msg);
    }
    Outcome o = Outcome::ok(result);
    o.text = "listening-check: OK " + std::to_string(files.size()) + " files, 0 leaks\n";
    return o;
}

}  // namespace

Command listeningCheckCommand() {
    Command c;
    c.name = "listening-check";
    c.summary = "read-only check of a blind listening packet against its key folder, with the leak scan (MG-1140)";
    c.schema = "mg.evidence.listening_check/1";
    c.usage = "--packet DIR --key-dir DIR";
    c.valueOptions = {"packet", "key-dir"};
    c.run = runCheck;
    return c;
}

}  // namespace mgevidence
