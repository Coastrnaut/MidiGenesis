// MG-3754 delivery-folder audit (include/midigenesis/export/delivery_audit.h).
#include "midigenesis/export/delivery_audit.h"

#include <algorithm>
#include <filesystem>
#include <map>
#include <set>
#include <sstream>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {
namespace fs = std::filesystem;
namespace {

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}

std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (std::size_t i = 0; i < v.size(); ++i) s += (i ? ";" : "") + v[i];
    return s;
}

std::string programText(const std::vector<int>& v) {
    std::vector<std::string> s;
    for (int p : v) s.push_back(p < 0 ? "-" : std::to_string(p));
    return join(s);
}

bool isHex64(const std::string& s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

std::string genericUtf8(const fs::path& p) {
    const auto u = p.generic_u8string();
    return std::string(u.begin(), u.end());
}

const char* const kKinds[] = {"missing", "sha_mismatch", "extra", "tracks_mismatch", "programs_mismatch"};

}  // namespace

std::size_t DeliveryAudit::count(const std::string& kind) const {
    return static_cast<std::size_t>(std::count_if(findings.begin(), findings.end(), [&](const auto& f) { return f.kind == kind; }));
}

std::string DeliveryAudit::text() const {
    std::string s;
    for (const auto& f : findings) s += f.kind + " " + f.file + (f.detail.empty() ? "" : ": " + f.detail) + "\n";
    s += "delivery-audit: files=" + std::to_string(files);
    for (const char* k : kKinds) s += std::string(" ") + k + "=" + std::to_string(count(k));
    return s + "\n";
}

Json DeliveryAudit::json() const {
    Json j = Json::object();
    j["schema"] = "mg.delivery.audit/1";
    j["files"] = static_cast<std::int64_t>(files);
    Json counts = Json::object();
    for (const char* k : kKinds) counts[k] = static_cast<std::int64_t>(count(k));
    j["counts"] = counts;
    Json list = Json::array();
    for (const auto& f : findings) {
        Json o = Json::object();
        o["kind"] = f.kind;
        o["file"] = f.file;
        o["detail"] = f.detail;
        list.push(o);
    }
    j["findings"] = list;
    return j;
}

Result<std::vector<DeliveryEntry>> parseDeliveryManifest(const std::string& text) {
    using R = Result<std::vector<DeliveryEntry>>;
    std::vector<DeliveryEntry> out;
    std::set<std::string> seen;
    std::istringstream in(text);
    std::string raw;
    int n = 0;
    auto bad = [&](const std::string& why) { return R::fail("delivery.manifest", "manifest line " + std::to_string(n) + ": " + why); };
    while (std::getline(in, raw)) {
        ++n;
        if (!raw.empty() && raw.back() == '\r') raw.pop_back();
        if (raw.empty() || raw[0] == '#') continue;
        if (n == 1 && raw.rfind("file\t", 0) == 0) continue;  // header
        const auto cols = split(raw, '\t');
        if (cols.size() < 2 || cols.size() > 4) return bad("expected FILE<TAB>SHA256[<TAB>TRACKS[<TAB>PROGRAMS]]");
        DeliveryEntry e;
        e.line = n;
        e.file = cols[0];
        if (e.file.empty() || e.file.find('\\') != std::string::npos || e.file[0] == '/' || e.file.find(':') != std::string::npos)
            return bad("the file must be a relative path with '/' separators: '" + e.file + "'");
        for (const auto& part : split(e.file, '/'))
            if (part.empty() || part == "." || part == "..") return bad("the file path leaves or names the folder: '" + e.file + "'");
        if (!seen.insert(e.file).second) return bad("'" + e.file + "' is listed twice");
        e.sha256 = cols[1];
        if (!isHex64(e.sha256)) return bad("the SHA-256 must be 64 lowercase hex digits");
        if (cols.size() >= 3) e.tracks = split(cols[2], ';');
        if (cols.size() == 4) {
            std::vector<int> progs;
            for (const auto& p : split(cols[3], ';')) {
                if (p == "-") { progs.push_back(-1); continue; }
                if (p.empty() || p.size() > 3 || !std::all_of(p.begin(), p.end(), [](char c) { return c >= '0' && c <= '9'; }) || std::stoi(p) > 127)
                    return bad("a program must be 0..127 or -: '" + p + "'");
                progs.push_back(std::stoi(p));
            }
            if (progs.size() != e.tracks->size()) return bad("PROGRAMS must have one value per track");
            e.programs = std::move(progs);
        }
        out.push_back(std::move(e));
    }
    return out;
}

Result<DeliveryAudit> auditDelivery(const std::string& dir, const std::vector<DeliveryEntry>& entries, const std::string& manifestPath) {
    using R = Result<DeliveryAudit>;
    const fs::path root = pathFromUtf8(dir);
    std::error_code ec;
    if (!fs::is_directory(root, ec)) return R::fail("delivery.io", "cannot read folder '" + dir + "'");
    // every regular file under the folder, as a relative '/' path
    std::set<std::string> present;
    for (fs::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code fec;
        if (!it->is_regular_file(fec)) continue;
        present.insert(genericUtf8(it->path().lexically_relative(root)));
    }
    if (ec) return R::fail("delivery.io", "cannot read folder '" + dir + "': " + ec.message());
    std::string manifestRel;
    if (!manifestPath.empty()) {
        std::error_code mec;
        const fs::path m = fs::weakly_canonical(pathFromUtf8(manifestPath), mec), r = fs::weakly_canonical(root, mec);
        if (!mec) {
            const auto rel = m.lexically_relative(r);
            if (!rel.empty() && rel.native()[0] != '.') manifestRel = genericUtf8(rel);
        }
    }

    DeliveryAudit a;
    a.files = entries.size();
    std::vector<DeliveryFinding> missing, perFile;
    std::set<std::string> listed;
    for (const auto& e : entries) {
        listed.insert(e.file);
        if (!present.count(e.file)) { missing.push_back({"missing", e.file, ""}); continue; }
        const std::string full = pathToUtf8(root / pathFromUtf8(e.file));
        auto sha = sha256File(full);
        if (!sha.ok()) return R::fail("delivery.io", "cannot read '" + e.file + "': " + sha.error().message);
        if (sha.value().first != e.sha256) perFile.push_back({"sha_mismatch", e.file, "expected " + e.sha256 + ", found " + sha.value().first});
        if (!e.tracks) continue;
        std::vector<std::string> names;
        std::vector<int> programs;
        bool midi = false;
        if (auto bytes = midi::readFileBytes(full); bytes.ok()) {
            if (auto smf = midi::readSmf(bytes.value()); smf.ok()) {
                midi = true;
                for (const auto& t : smf.value().tracks) {
                    std::optional<std::string> name;
                    int program = -1;
                    for (const auto& ev : t.events) {
                        if (!name && ev.isMeta() && ev.metaType == 0x03) name = std::string(ev.data.begin(), ev.data.end());
                        if (program < 0 && !ev.isMeta() && !ev.isSysEx() && ev.kind() == 0xC0 && !ev.data.empty()) program = ev.data[0];
                    }
                    if (!name) continue;
                    names.push_back(*name);
                    programs.push_back(program);
                }
            }
        }
        if (!midi) { perFile.push_back({"tracks_mismatch", e.file, "not a MIDI file"}); continue; }
        if (names != *e.tracks) perFile.push_back({"tracks_mismatch", e.file, "expected " + join(*e.tracks) + ", found " + join(names)});
        else if (e.programs && programs != *e.programs)
            perFile.push_back({"programs_mismatch", e.file, "expected " + programText(*e.programs) + ", found " + programText(programs)});
    }
    a.findings = std::move(missing);
    a.findings.insert(a.findings.end(), perFile.begin(), perFile.end());
    for (const auto& p : present)  // std::set: sorted by path
        if (!listed.count(p) && p != manifestRel) a.findings.push_back({"extra", p, ""});
    return a;
}

}  // namespace mg::exporter
