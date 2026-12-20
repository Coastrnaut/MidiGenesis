// distribution (CTest governance.distribution, MG-856; was scripts/distribution_check.py, MG-299): distribution
// claim register, notices and package check.
//   mg_repo_check distribution [--root DIR] [--manifest PACKAGE_MANIFEST.json | --package DIR] [--sbom SBOM.spdx.json]
//                              [--report OUT.json]
//   mg_repo_check distribution --self-test | --plant DIR
// Reads docs/licenses/{dependencies.json, THIRD_PARTY_NOTICES.md} and docs/lab/engineering/licenses-review/
// {distribution-claims.json, packaging-review.md} and refuses unresolved claims, verified claims without evidence,
// owner decisions that disagree with the packaging review, dependencies without a claim, notices that lack a claim's
// term, the LGPL relinking/source section or the OD-1 written-offer section (or one of their statements), and notices
// with an e-mail address. With a package (--manifest from check-package, or --package DIR) it also refuses bundled
// optional assets, missing or empty license texts, stale packaged notices and shipped component families absent from
// the notices, and it refuses the package while any claim has lost evidence or cites an evidence file that is not on
// this machine; with --sbom every package file must be in the SBOM with the same SHA-256 and a concluded license.
// Lost evidence (2026-12-12): a claim whose evidence file is lost has the status evidence-lost, names the file under
// 'lost_evidence' with the date 'lost_on', and says under 'prove_again' what would prove it. No claim may cite a lost file
// as evidence; new evidence gets a new path. Without a package such claims are only reported. DC-01 to DC-04 also cite
// LICENSE and the licence review register; those two do not show what is in a package, so they prove nothing alone.
// MG-1738 (CAP-0271 AC-2): a claim whose dependencies name FluidSynth or SoundFonts lists 'licence_sources' (kind, origin,
// file, sha256 of the file as reviewed); at least one is primary (the project's own licence file or page, or the author's own
// statement) and none is a third-party summary (a packager's or website's digest of the licence).
// Exit 0: no problems (open decisions, holds and pending human validation are reported). Exit 1: problems. Exit 2:
// unreadable input or usage error. Offline; license facts only, not legal advice.
#include <cctype>
#include <functional>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "checks/release_util.h"

namespace mg::repo_check {
namespace {

namespace fs = std::filesystem;
using rel::ReleaseCase;

const fs::path kLic = fs::path("docs") / "licenses";
const fs::path kLicRev = fs::path("docs") / "lab" / "engineering" / "licenses-review";
const std::string kSchema = "midigenesis.distribution-claims";
const std::vector<std::string> kStatuses = {"verified", "not-shipped", "open-owner-decision", "pending-human-validation",
                                            "on-hold", "evidence-lost"};
// The ten evidence files lost for good (no backup, owner 2026-12-12). They are never valid evidence again.
const std::vector<std::string> kLostFiles = {
    ".autonomy/evidence/MG-299/owner-decisions/od2-crt-provenance.log",
    ".autonomy/evidence/MG-299/owner-decisions/od3-qt-attribution-coverage.log",
    ".autonomy/evidence/MG-299/owner-decisions/owner-decisions-2026-11-30.md",
    ".autonomy/evidence/MG-299/staged-package/check_package.log",
    ".autonomy/evidence/MG-299/staged-package/distribution-check.log",
    ".autonomy/evidence/MG-299/staged-package/package-manifest.json",
    ".autonomy/evidence/MG-299/staged-package/sbom.log",
    ".autonomy/evidence/MG-579/packaging-follow-up/od3-qt-attribution.log",
    ".autonomy/evidence/MG-579/packaging-follow-up/owner-decisions-2026-12-01.md",
    ".autonomy/evidence/MG-579/packaging-follow-up/package-check.log",
};
// The claims about the files of a package, and the cited files that cannot prove them alone.
const std::set<std::string> kPackageClaims = {"DC-01", "DC-02", "DC-03", "DC-04"};
const std::set<std::string> kNoPackageProof = {"LICENSE", "docs/lab/engineering/licenses-review/review-register.md"};
const std::vector<std::string> kDepSections = {"runtime", "optional_not_bundled", "external_services"};

// Headings without the ^...$ anchors: each is matched against one whole line (re.M | re.I in the former tool).
const std::string kLgplHeading = R"(##+ Qt and FFmpeg \(LGPL\): relinking and corresponding source[ \t]*)";
const std::string kOfferHeading = R"(##+ Written offer for corresponding source \(Qt and FFmpeg\)[ \t]*)";
// (statement, pattern): each must occur inside the LGPL section (case-insensitive).
const std::vector<std::pair<std::string, std::string>> kLgplStatements = {
    {"dynamic linking", R"(dynamically linked)"},
    {"unmodified libraries", R"(unmodified)"},
    {"replaceable DLLs", R"(replace the Qt and FFmpeg DLLs)"},
    {"relinking", R"(relink)"},
    {"Qt version", R"(Qt 6\.\d+\.\d+)"},
    {"FFmpeg version", R"(FFmpeg n\d+\.\d+(\.\d+)?)"},
    {"license texts location", R"(share/midigenesis/licenses)"},
    {"Qt source location", R"(https://download\.qt\.io)"},
    {"FFmpeg source location", R"(https://ffmpeg\.org)"},
    {"corresponding-source mechanism status", R"(corresponding-source mechanism)"},
};
const std::string kSourceDecision = "OD-1";
const std::string kWrittenOfferClaim = R"(written offer (is|has been|are) (included|provided|enclosed|attached))";
// Owner decision OD-1 (2026-11-30): corresponding source through a written offer, with every element below.
const std::vector<std::pair<std::string, std::string>> kOfferElements = {
    {"offer duration", R"(at least three years)"},
    {"measured from the last distribution", R"(last distribut\w+ of (the|this) binary)"},
    {"any third party", R"(any third party)"},
    {"complete corresponding source", R"(complete corresponding source)"},
    {"exact Qt version", R"(Qt 6\.\d+\.\d+)"},
    {"exact FFmpeg version", R"(FFmpeg n\d+\.\d+(\.\d+)?)"},
    {"cost limit", R"(cost of physically performing)"},
    {"request channel", R"(https://github\.com/Coastrnaut/MidiGenesis)"},
    {"request by issue", R"(\bissue\b)"},
};
const std::string kEmail = R"([A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,})";

const std::vector<std::string> kRequiredTexts = {
    "share/midigenesis/LICENSE",
    "share/midigenesis/THIRD_PARTY_NOTICES.md",
    "share/midigenesis/licenses/Qt-LICENSE-LGPL3-GPL3.txt",
    "share/midigenesis/licenses/FFmpeg-LGPL-2.1-or-later.txt",
    "share/midigenesis/licenses/Qt-third-party-attributions.html",
    "share/midigenesis/licenses/GNU-FDL-1.3.txt",
};
const std::string kPackagedNotices = "share/midigenesis/THIRD_PARTY_NOTICES.md";
// Shipped component families (basename glob) and the term the notices must contain for them.
const std::vector<std::pair<std::string, std::string>> kFamilies = {
    {"qt6*.dll", "Qt"},         {"avcodec-*.dll", "FFmpeg"},       {"avformat-*.dll", "FFmpeg"},
    {"avutil-*.dll", "FFmpeg"}, {"swresample-*.dll", "FFmpeg"},    {"swscale-*.dll", "FFmpeg"},
    {"qsqlite*.dll", "SQLite"}, {"vcruntime140*.dll", "Visual C++"}, {"msvcp140*.dll", "Visual C++"},
    {"concrt140*.dll", "Visual C++"},
};

struct InputError {
    std::string what;
};

std::regex icase(const std::string& p) { return std::regex(p, std::regex::ECMAScript | std::regex::icase); }
bool searchI(const std::string& text, const std::string& pattern) { return std::regex_search(text, icase(pattern)); }

// f"{value}" of an optional field (None when missing).
std::string S(const py::Value& obj, std::string_view key) { return obj.isObj() ? rel::fmt(obj.find(key)) : "None"; }
bool isStr(const py::Value& v, std::string_view s) { return v.isStr() && v.str() == s; }
py::Value field(const py::Value& obj, std::string_view key, py::Value def = py::Value()) {
    return obj.isObj() ? obj.get(key, std::move(def)) : def;
}
std::vector<py::Value> list(const py::Value& v) { return v.isArr() ? v.items() : std::vector<py::Value>{}; }
std::string key(const py::Value& v) { return py::dumps(v); }  // identity for set/dict membership

std::optional<py::Value> readJson(const fs::path& p, const std::string& what, const std::string& shown) {
    const auto t = py::readText(p);
    if (!t) throw InputError{"cannot read " + what + " " + shown + ": file not readable"};
    std::string err;
    auto v = py::loads(*t, &err);
    if (!v) throw InputError{"cannot read " + what + " " + shown + ": " + err};
    return v;
}
std::string readTextOrThrow(const fs::path& p, const std::string& what, const std::string& shown) {
    const auto t = py::readText(p);
    if (!t) throw InputError{"cannot read " + what + " " + shown + ": file not readable"};
    return *t;
}

// Whole-word, case-insensitive: 'SQLite' is not satisfied by 'qsqlite', 'Qt' not by 'Qt6Core'.
bool mentions(const std::string& text, const std::string& term) {
    const auto alnum = [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
    };
    for (std::size_t p = rel::findIcase(text, term); p != std::string::npos; p = rel::findIcase(text, term, p + 1)) {
        const bool before = p > 0 && alnum(text[p - 1]);
        const std::size_t e = p + term.size();
        const bool after = e < text.size() && alnum(text[e]);
        if (!before && !after) return true;
    }
    return false;
}

// First line matching the heading: [line start, line end) or nullopt.
std::optional<std::pair<std::size_t, std::size_t>> headingLine(const std::string& text, const std::string& heading) {
    const std::regex re = icase(heading);
    std::size_t start = 0;
    while (start <= text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        if (std::regex_match(text.begin() + static_cast<std::ptrdiff_t>(start), text.begin() + static_cast<std::ptrdiff_t>(end), re))
            return std::make_pair(start, end);
        if (end == text.size()) break;
        start = end + 1;
    }
    return std::nullopt;
}

std::optional<std::string> section(const std::string& text, const std::string& heading) {
    const auto m = headingLine(text, heading);
    if (!m) return std::nullopt;
    const std::size_t end = text.find("\n## ", m->second);
    return end == std::string::npos ? text.substr(m->second) : text.substr(m->second, end - m->second);
}

std::optional<std::vector<std::string>> reviewDecisions(const std::string& review, const std::string& heading = "Open owner decisions") {
    const auto body = section(review, "## " + heading + "[ \\t]*");
    if (!body) return std::nullopt;
    std::vector<std::string> out;
    std::size_t p = 0;
    while (p <= body->size()) {
        if (body->compare(p, 7, "- **OD-") == 0) {
            std::size_t e = p + 7;
            while (e < body->size() && (*body)[e] >= '0' && (*body)[e] <= '9') ++e;
            if (e > p + 7 && body->compare(e, 2, "**") == 0) out.push_back(body->substr(p + 4, e - p - 4));
        }
        const std::size_t nl = body->find('\n', p);
        if (nl == std::string::npos) break;
        p = nl + 1;
    }
    return out;
}

bool fullDigits(std::string_view s, std::size_t from) {
    if (s.size() <= from) return false;
    for (std::size_t i = from; i < s.size(); ++i)
        if (s[i] < '0' || s[i] > '9') return false;
    return true;
}
bool isIdLike(const std::string& s, std::string_view prefix) { return s.rfind(prefix, 0) == 0 && fullDigits(s, prefix.size()); }
bool isDate(const std::string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (std::size_t i : {0u, 1u, 2u, 3u, 5u, 6u, 8u, 9u})
        if (s[i] < '0' || s[i] > '9') return false;
    return true;
}

std::string join(const std::vector<std::string>& v, const std::string& sep) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) out += (i ? sep : "") + v[i];
    return out;
}

bool hasText(const py::Value& v) { return v.isStr() && !py::strip(v.str()).empty(); }

// Every evidence file known to be lost: the fixed list plus the files the claims name.
std::set<std::string> lostFiles(const std::vector<py::Value>& claims) {
    std::set<std::string> out(kLostFiles.begin(), kLostFiles.end());
    for (const auto& c : claims)
        for (const auto& p : list(field(c, "lost_evidence"))) out.insert(py::str(p));
    return out;
}

void checkLostEvidence(const fs::path& root, const std::vector<py::Value>& claims, std::vector<std::string>& problems) {
    const std::set<std::string> lost = lostFiles(claims);
    for (const auto& c : claims) {
        const std::string cid = S(c, "id");
        const py::Value status = field(c, "status");
        for (const auto& ev : list(field(c, "evidence")))
            if (lost.count(py::str(ev))) problems.push_back("claim " + cid + ": cites a lost evidence file: " + py::str(ev));
        const py::Value named = field(c, "lost_evidence");
        if (list(named).empty()) {
            if (isStr(status, "evidence-lost")) problems.push_back("claim " + cid + ": evidence-lost claim must name its 'lost_evidence' files");
            if (named.truthy()) problems.push_back("claim " + cid + ": 'lost_evidence' must be a list of paths");
            continue;
        }
        if (!isStr(status, "evidence-lost") && !isStr(status, "on-hold"))
            problems.push_back("claim " + cid + ": a claim with lost evidence must be evidence-lost (or on-hold), not " + S(c, "status"));
        if (!isDate(py::str(field(c, "lost_on")))) problems.push_back("claim " + cid + ": 'lost_on' (YYYY-MM-DD) is missing");
        if (!hasText(field(c, "prove_again"))) problems.push_back("claim " + cid + ": 'prove_again' must say what would prove the claim");
        for (const auto& p : list(named)) {
            std::error_code ec;
            if (fs::exists(root / pathFromUtf8(py::str(p)), ec)) problems.push_back("claim " + cid + ": file named as lost exists: " + py::str(p));
        }
    }
}

// A verified claim about the package needs at least one cited file that is there and can prove it.
void checkPackageClaims(const fs::path& root, const std::vector<py::Value>& claims, std::vector<std::string>& problems) {
    for (const auto& c : claims) {
        if (!kPackageClaims.count(S(c, "id")) || !isStr(field(c, "status"), "verified")) continue;
        bool proven = false;
        for (const auto& ev : list(field(c, "evidence"))) {
            std::error_code ec;
            const std::string path = py::str(ev);
            if (!kNoPackageProof.count(path) && fs::is_regular_file(root / pathFromUtf8(path), ec)) proven = true;
        }
        if (!proven) problems.push_back("claim " + S(c, "id") + ": verified, but no cited file that is there shows what the package holds");
    }
}

// A package is checked before a release: every claim must then rest on evidence that is really there.
void checkReleaseEvidence(const fs::path& root, const std::vector<py::Value>& claims, std::vector<std::string>& problems) {
    for (const auto& c : claims) {
        const std::string cid = S(c, "id");
        if (isStr(field(c, "status"), "evidence-lost") || field(c, "lost_evidence").truthy())
            problems.push_back("claim " + cid + ": evidence lost, prove again before any release: " + S(c, "prove_again"));
        for (const auto& ev : list(field(c, "evidence")))
            if (localEvidenceAbsent(root, py::str(ev)))
                problems.push_back("claim " + cid + ": evidence is not on this machine: " + py::str(ev));
    }
}

// MG-1738: primary licence sources of the FluidSynth and SoundFont claims.
const std::set<std::string> kLicenceSourceScope = {"FluidSynth", "SoundFonts"};
const std::set<std::string> kPrimaryLicenceKinds = {"project-licence-file", "project-licence-page", "upstream-author-statement"};

bool lowerHex64(const std::string& s) {
    if (s.size() != 64) return false;
    for (char ch : s)
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) return false;
    return true;
}

void checkLicenceSources(const py::Value& c, const std::string& cid, std::vector<std::string>& problems) {
    bool inScope = false;
    for (const auto& d : list(field(c, "dependencies", py::Value::array())))
        if (d.isStr() && kLicenceSourceScope.count(d.str())) inScope = true;
    if (!inScope) return;
    bool primary = false;
    const std::vector<py::Value> sources = list(field(c, "licence_sources"));
    for (std::size_t i = 0; i < sources.size(); ++i) {
        const py::Value& src = sources[i];
        const std::string n = std::to_string(i + 1);
        const std::string kind = field(src, "kind").isStr() ? field(src, "kind").str() : std::string();
        if (kind == "third-party-summary")
            problems.push_back("claim " + cid + ": licence source " + n + " is a third-party summary, not a primary licence source");
        else if (!kPrimaryLicenceKinds.count(kind))
            problems.push_back("claim " + cid + ": licence source " + n + " has an unknown licence source kind '" + kind + "'");
        else
            primary = true;
        for (const char* f : {"origin", "file"})
            if (!hasText(field(src, f))) problems.push_back("claim " + cid + ": licence source " + n + " needs a non-empty '" + f + "'");
        const py::Value sha = field(src, "sha256");
        if (!(sha.isStr() && lowerHex64(sha.str())))
            problems.push_back("claim " + cid + ": licence source " + n + " sha256 must be 64 lowercase hex characters");
    }
    if (!primary)
        problems.push_back("claim " + cid +
                           ": no primary licence source (licence_sources needs a project-licence-file, project-licence-page or "
                           "upstream-author-statement)");
}

std::vector<py::Value> checkRegister(const fs::path& root, const py::Value& data, const py::Value& deps, const std::string& notices,
                                     const std::string& review, std::vector<std::string>& problems) {
    const py::Value version = field(data, "version");
    if (!isStr(field(data, "schema"), kSchema) || !(version.isNumber() && version.real() == 1.0))
        problems.push_back("distribution-claims.json: schema must be " + kSchema + " version 1");
    const py::Value claimsV = field(data, "claims");
    if (!claimsV.isArr() || claimsV.items().empty()) {
        problems.push_back("distribution-claims.json: claims must be a non-empty list");
        return {};
    }
    const std::vector<py::Value>& claims = claimsV.items();
    std::set<std::string> seen, covered;
    for (const auto& c : claims) {
        const py::Value cidV = field(c, "id", rel::str("?"));
        const std::string cid = py::str(cidV);
        if (!isIdLike(cid, "DC-")) problems.push_back("claim id '" + cid + "' must look like DC-NN");
        if (seen.count(key(cidV))) problems.push_back("duplicate claim id " + cid);
        seen.insert(key(cidV));
        for (const char* f : {"component", "claim"}) {
            const py::Value v = field(c, f);
            if (!(v.isStr() && !py::strip(v.str()).empty()))
                problems.push_back("claim " + cid + ": '" + f + "' must be a non-empty string");
        }
        const py::Value status = field(c, "status");
        const std::string st = S(c, "status");
        if (!(status.isStr() && std::find(kStatuses.begin(), kStatuses.end(), status.str()) != kStatuses.end()))
            problems.push_back("claim " + cid + ": status '" + st + "' is not one of " + join(kStatuses, ", ") + " (unresolved claim)");
        const py::Value evidence = field(c, "evidence", py::Value::array());
        if (isStr(status, "verified") && !evidence.truthy()) problems.push_back("claim " + cid + ": verified claim without evidence");
        for (const auto& ev : list(evidence)) {
            std::error_code ec;
            if (!fs::is_regular_file(root / pathFromUtf8(py::str(ev)), ec) && !localEvidenceAbsent(root, py::str(ev)))
                problems.push_back("claim " + cid + ": evidence not found: " + py::str(ev));
        }
        if (isStr(status, "not-shipped") && !field(c, "service").truthy() && !field(c, "forbidden_patterns").truthy())
            problems.push_back("claim " + cid + ": not-shipped claim needs forbidden_patterns (or service: true)");
        if ((isStr(status, "open-owner-decision") || isStr(status, "on-hold")) &&
            !isIdLike(py::str(field(c, "owner_decision", rel::str(""))), "OD-"))
            problems.push_back("claim " + cid + ": " + st + " claim needs owner_decision OD-n");
        if (field(c, "owner_decision").truthy() && !isStr(status, "open-owner-decision") && !isDate(py::str(field(c, "decided", rel::str("")))))
            problems.push_back("claim " + cid + ": owner decision " + S(c, "owner_decision") +
                               " is taken but 'decided' (YYYY-MM-DD) is missing");
        if (isStr(status, "on-hold")) {
            const py::Value rv = field(c, "revisit");
            if (!(rv.isStr() && !py::strip(rv.str()).empty()))
                problems.push_back("claim " + cid + ": on-hold claim needs a non-empty 'revisit' condition");
        }
        if (field(c, "human_validation").truthy() && !isStr(status, "pending-human-validation") && !isStr(status, "verified"))
            problems.push_back("claim " + cid + ": a human validation claim must be pending-human-validation or verified with evidence");
        for (const auto& term : list(field(c, "notice_terms", py::Value::array())))
            if (!mentions(notices, py::str(term)))
                problems.push_back("claim " + cid + ": notice term '" + py::str(term) + "' not found in THIRD_PARTY_NOTICES.md");
        for (const auto& d : list(field(c, "dependencies", py::Value::array()))) covered.insert(key(d));
        checkLicenceSources(c, cid, problems);
    }
    checkLostEvidence(root, claims, problems);
    checkPackageClaims(root, claims, problems);
    std::set<std::string> known;
    for (const auto& sec : kDepSections)
        for (const auto& d : list(field(deps, sec, py::Value::array()))) {
            const py::Value name = field(d, "name");
            known.insert(key(name));
            if (!covered.count(key(name))) {
                problems.push_back("dependency '" + S(d, "name") + "' (" + sec + ") has no distribution claim");
            } else if (sec == "runtime") {
                bool any = false;
                for (const auto& c : claims) {
                    bool in = false;
                    for (const auto& x : list(field(c, "dependencies", py::Value::array()))) in = in || key(x) == key(name);
                    if (in && field(c, "notice_terms").truthy()) any = true;
                }
                if (!any) problems.push_back("runtime dependency '" + S(d, "name") + "' has no claim with notice_terms (FR-009)");
            }
        }
    for (const auto& c : claims)
        for (const auto& name : list(field(c, "dependencies", py::Value::array())))
            if (!known.count(key(name))) problems.push_back("claim " + S(c, "id") + ": names unknown dependency '" + py::str(name) + "'");

    // Insertion-ordered dicts {owner_decision: claim id} as in the former tool.
    struct Entry {
        std::string k;
        py::Value od;
        std::string cid;
    };
    const auto ordered = [&](const std::function<bool(const py::Value&)>& pick) {
        std::vector<Entry> out;
        for (const auto& c : claims) {
            if (!pick(c)) continue;
            const py::Value od = field(c, "owner_decision");
            auto it = std::find_if(out.begin(), out.end(), [&](const Entry& e) { return e.k == key(od); });
            if (it != out.end()) it->cid = S(c, "id");
            else out.push_back({key(od), od, S(c, "id")});
        }
        return out;
    };
    const auto inList = [](const py::Value& od, const std::vector<std::string>& l) {
        return od.isStr() && std::find(l.begin(), l.end(), od.str()) != l.end();
    };
    const auto inEntries = [](const std::string& s, const std::vector<Entry>& es) {
        return std::any_of(es.begin(), es.end(), [&](const Entry& e) { return e.od.isStr() && e.od.str() == s; });
    };
    auto listed = reviewDecisions(review);
    const auto openIds = ordered([](const py::Value& c) { return isStr(field(c, "status"), "open-owner-decision"); });
    if (!listed) {
        problems.push_back("packaging-review.md: section '## Open owner decisions' not found");
        listed = std::vector<std::string>{};
    }
    for (const auto& e : openIds)
        if (e.od.truthy() && !inList(e.od, *listed))
            problems.push_back("owner decision " + py::str(e.od) + " (claim " + e.cid +
                               ") is not listed under '## Open owner decisions' in packaging-review.md");
    for (const auto& od : *listed)
        if (!inEntries(od, openIds)) problems.push_back("packaging-review.md lists " + od + ", which has no open-owner-decision claim");
    const auto taken = ordered([](const py::Value& c) {
        return field(c, "owner_decision").truthy() && !isStr(field(c, "status"), "open-owner-decision");
    });
    auto decided = reviewDecisions(review, "Decided owner decisions");
    if (!decided) {
        if (!taken.empty()) problems.push_back("packaging-review.md: section '## Decided owner decisions' not found");
        decided = std::vector<std::string>{};
    }
    for (const auto& e : taken)
        if (!inList(e.od, *decided))
            problems.push_back("owner decision " + py::str(e.od) + " (claim " + e.cid +
                               ") is taken but not listed under '## Decided owner decisions' in packaging-review.md");
    for (const auto& od : *decided)
        if (!inEntries(od, taken)) problems.push_back("packaging-review.md lists " + od + " as decided, but no claim records it as taken");
    return claims;
}

void checkNotices(const std::string& notices, const std::vector<py::Value>& claims, std::vector<std::string>& problems) {
    if (const auto body = section(notices, kLgplHeading); !body) {
        problems.push_back("THIRD_PARTY_NOTICES.md: LGPL section 'Qt and FFmpeg (LGPL): relinking and corresponding source' not found");
    } else {
        for (const auto& [k, pattern] : kLgplStatements)
            if (!searchI(*body, pattern)) problems.push_back("THIRD_PARTY_NOTICES.md: LGPL section lacks the statement: " + k);
    }
    const bool sourceOpen = std::any_of(claims.begin(), claims.end(), [](const py::Value& c) {
        return isStr(field(c, "status"), "open-owner-decision") && isStr(field(c, "owner_decision"), kSourceDecision);
    });
    const auto offer = section(notices, kOfferHeading);
    if (sourceOpen) {
        if (searchI(notices, kWrittenOfferClaim) || offer)
            problems.push_back("THIRD_PARTY_NOTICES.md claims a written offer is provided while " + kSourceDecision + " is open");
    } else if (!offer) {
        problems.push_back("THIRD_PARTY_NOTICES.md: written offer section 'Written offer for corresponding source (Qt and FFmpeg)' "
                           "not found (" + kSourceDecision + " decided: written offer)");
    } else {
        for (const auto& [k, pattern] : kOfferElements)
            if (!searchI(*offer, pattern)) problems.push_back("THIRD_PARTY_NOTICES.md: written offer lacks the element: " + k);
    }
    if (std::regex_search(notices, std::regex(kEmail)))
        problems.push_back("THIRD_PARTY_NOTICES.md contains an e-mail address; requests go through the GitHub repository");
}

std::vector<std::pair<std::string, std::string>> forbiddenPatterns(const std::vector<py::Value>& claims) {
    std::vector<std::pair<std::string, std::string>> out;
    for (const auto& c : claims)
        if (isStr(field(c, "status"), "not-shipped"))
            for (const auto& p : list(field(c, "forbidden_patterns", py::Value::array())))
                out.emplace_back(py::lowerAscii(py::str(p)), S(c, "id"));
    return out;
}

std::string baseName(const std::string& p) {
    const std::size_t s = p.rfind('/');
    return s == std::string::npos ? p : p.substr(s + 1);
}

std::vector<py::Value> packageFromDir(const fs::path& pkg, const std::vector<std::pair<std::string, std::string>>& patterns) {
    auto rels = rel::walkRel(pkg);
    rel::sortPathOrder(rels);
    std::vector<py::Value> files;
    for (const auto& r : rels) {
        const fs::path p = pkg / pathFromUtf8(r);
        const std::string name = py::lowerAscii(baseName(r));
        // Never read a file that is itself refused (it may be a key file); its content is irrelevant.
        const bool refused = std::any_of(patterns.begin(), patterns.end(), [&](const auto& pc) { return rel::fnmatchcase(name, pc.first); });
        std::error_code ec;
        const auto size = fs::file_size(p, ec);
        auto f = py::Value::object();
        f.set("path", rel::str(r));
        f.set("bytes", rel::num(ec ? 0 : static_cast<long long>(size)));
        f.set("sha256", refused ? py::Value() : rel::str(rel::sha256File(p).value_or("")));
        files.push_back(f);
    }
    return files;
}

void checkPackage(const std::vector<py::Value>& files, const fs::path& root, const std::vector<py::Value>& claims, const std::string& notices,
                  std::vector<std::string>& problems) {
    const auto patterns = forbiddenPatterns(claims);
    std::map<std::string, const py::Value*> byPath;
    for (const auto& f : files) byPath[py::str(field(f, "path"))] = &f;
    for (const auto& f : files) {
        const std::string path = py::str(field(f, "path"));
        const std::string name = py::lowerAscii(baseName(path));
        for (const auto& [pat, cid] : patterns)
            if (rel::fnmatchcase(name, pat)) {
                problems.push_back("bundled optional/not-shipped asset " + path + " (claim " + cid + ", pattern " + pat + ")");
                break;
            }
    }
    for (const auto& r : kRequiredTexts) {
        const auto it = byPath.find(r);
        if (it == byPath.end()) problems.push_back("missing license text " + r);
        else if (!field(*it->second, "bytes").truthy()) problems.push_back("empty license text " + r);
    }
    if (const auto it = byPath.find(kPackagedNotices); it != byPath.end()) {
        const py::Value sha = field(*it->second, "sha256");
        if (sha.truthy() && key(sha) != key(rel::str(rel::sha256File(root / kLic / "THIRD_PARTY_NOTICES.md").value_or(""))))
            problems.push_back(kPackagedNotices + " differs from docs/licenses/THIRD_PARTY_NOTICES.md (stale notices)");
    }
    std::set<std::pair<std::string, std::string>> missing;
    for (const auto& f : files) {
        const std::string path = py::str(field(f, "path"));
        const std::string name = py::lowerAscii(baseName(path));
        for (const auto& [pat, term] : kFamilies)
            if (rel::fnmatchcase(name, pat) && !mentions(notices, term)) missing.emplace(term, path);
    }
    for (const auto& [term, path] : missing)
        problems.push_back("shipped " + path + " belongs to '" + term + "', which THIRD_PARTY_NOTICES.md does not mention");
}

void checkSbom(const std::vector<py::Value>& files, const py::Value& sbom, std::vector<std::string>& problems) {
    std::map<std::string, std::pair<py::Value, py::Value>> entries;
    for (const auto& f : list(field(sbom, "files", py::Value::array()))) {
        const py::Value nameV = field(f, "fileName", rel::str(""));
        const std::string name = py::str(nameV);
        if (name.rfind("./package/", 0) != 0) continue;
        py::Value sha;
        for (const auto& c : list(field(f, "checksums", py::Value::array())))
            if (isStr(field(c, "algorithm"), "SHA256")) {
                sha = field(c, "checksumValue");
                break;
            }
        entries[name.substr(10)] = {sha, field(f, "licenseConcluded")};
    }
    std::set<std::string> paths;
    for (const auto& f : files) {
        const std::string r = py::str(field(f, "path"));
        paths.insert(r);
        const auto it = entries.find(r);
        if (it == entries.end()) {
            problems.push_back("package file " + r + " is not in the SBOM");
            continue;
        }
        const auto& [sha, lic] = it->second;
        if (!lic.truthy() || isStr(lic, "NOASSERTION")) problems.push_back("SBOM concludes NOASSERTION for " + r);
        const py::Value want = field(f, "sha256");
        if (want.truthy() && key(sha) != key(want)) problems.push_back("SBOM SHA-256 for " + r + " differs from the package");
    }
    for (const auto& [r, v] : entries)
        if (!paths.count(r)) problems.push_back("SBOM lists " + r + ", which is not in the package");
}

std::string argValue(const std::vector<std::string>& args, const std::string& name, bool& present) {
    for (std::size_t i = 0; i < args.size(); ++i)
        if (args[i] == name) {
            present = true;
            return i + 1 < args.size() ? args[i + 1] : "";
        }
    return "";
}

int distribution(const Context& ctx) {
    bool hasManifest = false, hasPackage = false, hasSbom = false, hasReport = false;
    const std::string manifestArg = argValue(ctx.args, "--manifest", hasManifest);
    const std::string packageArg = argValue(ctx.args, "--package", hasPackage);
    const std::string sbomArg = argValue(ctx.args, "--sbom", hasSbom);
    const std::string reportArg = argValue(ctx.args, "--report", hasReport);
    if (hasManifest && hasPackage) {
        std::cout << "error: argument --package: not allowed with argument --manifest\n";
        return kExitError;
    }
    if (hasSbom && !(hasManifest || hasPackage)) {
        std::cout << "error: --sbom needs --manifest or --package\n";
        return kExitError;
    }
    const fs::path& root = ctx.root;
    const auto shown = [&](const fs::path& p) { return rel::pyPathStr(utf8(p)); };
    std::vector<std::string> problems;
    std::vector<py::Value> claims;
    std::optional<std::vector<py::Value>> files;
    try {
        const auto data = readJson(root / kLicRev / "distribution-claims.json", "claim register", shown(root / kLicRev / "distribution-claims.json"));
        const auto deps = readJson(root / kLic / "dependencies.json", "dependency manifest", shown(root / kLic / "dependencies.json"));
        const std::string notices = readTextOrThrow(root / kLic / "THIRD_PARTY_NOTICES.md", "notices", shown(root / kLic / "THIRD_PARTY_NOTICES.md"));
        const std::string review =
            readTextOrThrow(root / kLicRev / "packaging-review.md", "packaging review", shown(root / kLicRev / "packaging-review.md"));
        claims = checkRegister(root, *data, *deps, notices, review, problems);
        checkNotices(notices, claims, problems);
        if (hasManifest) {
            const auto man = readJson(rel::argPath(manifestArg), "package manifest", rel::pyPathStr(manifestArg));
            const py::Value fl = field(*man, "files");
            if (!fl.isArr()) throw InputError{"package manifest " + rel::pyPathStr(manifestArg) + " has no files list"};
            files = fl.items();
        } else if (hasPackage) {
            std::error_code ec;
            if (!fs::is_directory(rel::argPath(packageArg), ec)) throw InputError{"package directory not found: " + rel::pyPathStr(packageArg)};
            files = packageFromDir(rel::argPath(packageArg), forbiddenPatterns(claims));
        }
        if (files) {
            checkPackage(*files, root, claims, notices, problems);
            checkReleaseEvidence(root, claims, problems);
            if (hasSbom) checkSbom(*files, *readJson(rel::argPath(sbomArg), "SBOM", rel::pyPathStr(sbomArg)), problems);
        }
    } catch (const InputError& e) {
        std::cout << "error: " << e.what << "\n";
        return kExitError;
    }
    auto counts = py::Value::object();
    std::vector<std::string> countText;
    for (const auto& s : kStatuses) {
        long long n = 0;
        for (const auto& c : claims) n += isStr(field(c, "status"), s) ? 1 : 0;
        counts.set(s, rel::num(n));
        countText.push_back(s + " " + std::to_string(n));
    }
    auto decisions = py::Value::array(), pending = py::Value::array(), holds = py::Value::array();
    auto lost = py::Value::array();
    for (const auto& c : claims) {
        if (field(c, "lost_evidence").truthy()) {
            auto d = py::Value::object();
            d.set("claim", field(c, "id"));
            d.set("component", field(c, "component"));
            d.set("lost_on", field(c, "lost_on"));
            d.set("prove_again", field(c, "prove_again"));
            lost.push(d);
        }
        if (isStr(field(c, "status"), "open-owner-decision")) {
            auto d = py::Value::object();
            d.set("id", field(c, "owner_decision"));
            d.set("claim", field(c, "id"));
            d.set("component", field(c, "component"));
            decisions.push(d);
        }
        if (isStr(field(c, "status"), "pending-human-validation")) {
            auto d = py::Value::object();
            d.set("claim", field(c, "id"));
            d.set("component", field(c, "component"));
            pending.push(d);
        }
        if (isStr(field(c, "status"), "on-hold")) {
            auto d = py::Value::object();
            d.set("id", field(c, "owner_decision"));
            d.set("claim", field(c, "id"));
            d.set("component", field(c, "component"));
            d.set("decided", field(c, "decided"));
            d.set("revisit", field(c, "revisit"));
            holds.push(d);
        }
    }
    for (const auto& p : problems) std::cout << "FAIL: " << p << "\n";
    std::cout << "claims: " << claims.size() << " (" << join(countText, ", ") << "); package files: "
              << (files ? std::to_string(files->size()) : std::string("n/a")) << "; problems: " << problems.size() << "\n";
    const auto f = [](const py::Value& v) { return rel::fmt(&v); };
    std::cout << "OPEN OWNER DECISIONS (distribution stays on hold until decided):\n";
    for (const auto& d : decisions.items()) std::cout << "  " << f(d["id"]) << " (" << f(d["claim"]) << "): " << f(d["component"]) << "\n";
    std::cout << "OWNER HOLDS (decided: nothing is published until revisited):\n";
    for (const auto& h : holds.items())
        std::cout << "  " << f(h["id"]) << " (" << f(h["claim"]) << ", decided " << f(h["decided"]) << "): " << f(h["component"])
                  << "; revisit: " << f(h["revisit"]) << "\n";
    std::cout << "PENDING HUMAN VALIDATION (never reported as passed without evidence):\n";
    for (const auto& p : pending.items()) std::cout << "  " << f(p["claim"]) << ": " << f(p["component"]) << "\n";
    std::cout << "EVIDENCE LOST (prove again before any release; a package is refused until then):\n";
    for (const auto& l : lost.items())
        std::cout << "  " << f(l["claim"]) << " (lost " << f(l["lost_on"]) << "): " << f(l["component"]) << "; prove again: " << f(l["prove_again"])
                  << "\n";
    if (hasReport) {
        auto rep = py::Value::object();
        rep.set("schema", rel::str("midigenesis.distribution-report"));
        rep.set("version", rel::num(1));
        rep.set("status_counts", counts);
        rep.set("open_owner_decisions", decisions);
        rep.set("owner_holds", holds);
        rep.set("pending_human_validation", pending);
        rep.set("evidence_lost", lost);
        rep.set("package_files", files ? rel::num(static_cast<long long>(files->size())) : py::Value());
        auto pr = py::Value::array();
        for (const auto& p : problems) pr.push(rel::str(p));
        rep.set("problems", pr);
        rel::writeTextPlatform(rel::argPath(reportArg), py::dumps(rep, 2) + "\n");
    }
    return problems.empty() ? kExitOk : kExitDefects;
}

// ---------------------------------------------------------------------------------------------- planted cases
// The former tests/scripts/test_distribution_check.py: a fixture root with copies of the four license documents and
// every evidence file they cite, then one defect per case.
const std::set<std::string> kReviewDocs = {"distribution-claims.json", "packaging-review.md"};
const std::vector<std::string> kDocs = {"distribution-claims.json", "dependencies.json", "THIRD_PARTY_NOTICES.md", "packaging-review.md"};
const std::vector<std::string> kPackageFiles = {
    "bin/midigenesis.exe",
    "bin/midigenesis_studio.exe",
    "bin/Qt6Core.dll",
    "bin/Qt6Widgets.dll",
    "bin/avcodec-61.dll",
    "bin/swscale-8.dll",
    "bin/vcruntime140.dll",
    "bin/msvcp140.dll",
    "plugins/platforms/qwindows.dll",
    "plugins/sqldrivers/qsqlite.dll",
    "share/midigenesis/LICENSE",
    "share/midigenesis/README.md",
    "share/midigenesis/licenses/Qt-LICENSE-LGPL3-GPL3.txt",
    "share/midigenesis/licenses/FFmpeg-LGPL-2.1-or-later.txt",
    "share/midigenesis/licenses/Qt-third-party-attributions.html",
    "share/midigenesis/licenses/GNU-FDL-1.3.txt",
};

fs::path docPath(const fs::path& dir, const std::string& name) { return dir / (kReviewDocs.count(name) ? kLicRev : kLic) / name; }
std::string docText(const fs::path& dir, const std::string& name) { return py::readText(docPath(dir, name)).value_or(""); }
void writeDoc(const fs::path& dir, const std::string& name, const std::string& text) { py::writeText(docPath(dir, name), text); }
py::Value claimsOf(const fs::path& dir) { return py::loads(docText(dir, "distribution-claims.json")).value_or(py::Value::object()); }
void writeClaims(const fs::path& dir, const py::Value& d) { writeDoc(dir, "distribution-claims.json", py::dumps(d, 2)); }

void fixture(const fs::path& dir, const fs::path& repo) {
    for (const auto& n : kDocs) gov::copyFile(docPath(repo, n), docPath(dir, n));
    const auto claims = py::loads(py::readText(repo / kLicRev / "distribution-claims.json").value_or("{}")).value_or(py::Value::object());
    for (const auto& c : list(field(claims, "claims")))
        for (const auto& ev : list(field(c, "evidence", py::Value::array()))) {
            std::error_code ec;
            const fs::path src = repo / pathFromUtf8(py::str(ev));
            if (fs::is_regular_file(src, ec)) gov::copyFile(src, dir / pathFromUtf8(py::str(ev)));
        }
}

py::Value* claimWhere(py::Value& d, const std::function<bool(const py::Value&)>& pick) {
    for (auto& c : d["claims"].items())
        if (pick(c)) return &c;
    return nullptr;
}
py::Value* firstVerified(py::Value& d) {
    return claimWhere(d, [](const py::Value& c) { return isStr(field(c, "status"), "verified"); });
}

// The fixture as it will be once every claim is proven again: no lost evidence, and every cited file is there.
void proveAgain(const fs::path& dir) {
    py::Value d = claimsOf(dir);
    for (auto& c : d["claims"].items()) {
        if (isStr(field(c, "status"), "evidence-lost")) {
            c.set("status", rel::str("verified"));
            auto ev = list(field(c, "evidence"));
            ev.push_back(rel::str(".autonomy/evidence/planted/proof.log"));
            c.set("evidence", py::Value::array(ev));
        }
        for (const char* k : {"lost_evidence", "lost_on", "prove_again"})
            if (c.contains(k)) c.erase(k);
        for (const auto& ev : list(field(c, "evidence"))) {
            std::error_code ec;
            const fs::path p = dir / pathFromUtf8(py::str(ev));
            if (!fs::exists(p, ec)) py::writeText(p, "planted evidence\n");
        }
    }
    writeClaims(dir, d);
}

// The first verified claim of a proven fixture loses its evidence file.
const std::string kPlantedLost = ".autonomy/evidence/MG-000/lost.log";
py::Value* loseEvidence(py::Value& d) {
    py::Value* c = firstVerified(d);
    c->set("status", rel::str("evidence-lost"));
    c->set("evidence", py::Value::array());
    c->set("lost_evidence", py::Value::array({rel::str(kPlantedLost)}));
    c->set("lost_on", rel::str("2026-12-12"));
    c->set("prove_again", rel::str("run the planted check again"));
    return c;
}

fs::path package(const fs::path& dir, const std::vector<std::string>& extra = {}, const std::vector<std::string>& drop = {},
                 const std::vector<std::string>& empty = {}) {
    proveAgain(dir);
    const fs::path pkg = dir / "pkg";
    auto all = kPackageFiles;
    all.insert(all.end(), extra.begin(), extra.end());
    for (const auto& r : all) {
        if (std::find(drop.begin(), drop.end(), r) != drop.end()) continue;
        const bool e = std::find(empty.begin(), empty.end(), r) != empty.end();
        py::writeText(pkg / pathFromUtf8(r), e ? std::string() : "synthetic " + r);
    }
    gov::copyFile(docPath(dir, "THIRD_PARTY_NOTICES.md"), pkg / "share/midigenesis/THIRD_PARTY_NOTICES.md");
    return pkg;
}

std::vector<py::Value> manifest(const fs::path& dir, const fs::path& pkg) {
    auto rels = rel::walkRel(pkg);
    rel::sortPathOrder(rels);
    std::vector<py::Value> entries;
    for (const auto& r : rels) {
        const std::string bytes = rel::readBytes(pkg / pathFromUtf8(r)).value_or("");
        auto e = py::Value::object();
        e.set("path", rel::str(r));
        e.set("bytes", rel::num(static_cast<long long>(bytes.size())));
        e.set("sha256", rel::str(rel::sha256Hex(bytes)));
        entries.push_back(e);
    }
    auto m = py::Value::object();
    m.set("schema", rel::str("midigenesis.package-manifest"));
    m.set("version", rel::num(1));
    m.set("files", py::Value::array(entries));
    py::writeText(dir / "manifest.json", py::dumps(m));
    return entries;
}

void sbomFile(const fs::path& dir, const std::vector<py::Value>& entries, const std::function<void(std::vector<py::Value>&)>& mutate = {}) {
    std::vector<py::Value> files;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        auto f = py::Value::object();
        f.set("SPDXID", rel::str("SPDXRef-File-" + std::to_string(i)));
        f.set("fileName", rel::str("./package/" + entries[i]["path"].str()));
        auto c = py::Value::object();
        c.set("algorithm", rel::str("SHA256"));
        c.set("checksumValue", entries[i]["sha256"]);
        f.set("checksums", py::Value::array({c}));
        f.set("licenseConcluded", rel::str("MIT"));
        files.push_back(f);
    }
    auto src = py::Value::object();
    src.set("SPDXID", rel::str("SPDXRef-File-src"));
    src.set("fileName", rel::str("./src/core/project.cpp"));
    auto c = py::Value::object();
    c.set("algorithm", rel::str("SHA256"));
    c.set("checksumValue", rel::str(std::string(64, '0')));
    src.set("checksums", py::Value::array({c}));
    src.set("licenseConcluded", rel::str("MIT"));
    files.push_back(src);
    if (mutate) mutate(files);
    auto doc = py::Value::object();
    doc.set("spdxVersion", rel::str("SPDX-2.3"));
    doc.set("files", py::Value::array(files));
    py::writeText(dir / "sbom.spdx.json", py::dumps(doc));
}

// Moves owner decision `od` from the review's decided list back to its open list.
void reopen(const fs::path& dir, const std::string& od) {
    const std::string text = docText(dir, "packaging-review.md");
    const std::string mark = "## Decided owner decisions";
    const std::size_t cut = text.find(mark);
    if (cut == std::string::npos) return;
    std::string head = text.substr(0, cut), decided = text.substr(cut + mark.size());
    const std::string prefix = "- **" + od + "**";
    for (std::size_t p = 0; p < decided.size();) {
        if ((p == 0 || decided[p - 1] == '\n') && decided.compare(p, prefix.size(), prefix) == 0) {
            const std::size_t e = decided.find('\n', p);
            if (e != std::string::npos) {
                std::size_t q = e + 1;
                while (decided.compare(q, 2, "  ") == 0) {
                    const std::size_t n = decided.find('\n', q);
                    if (n == std::string::npos) break;
                    q = n + 1;
                }
                decided.erase(p, q - p);
                break;
            }
        }
        const std::size_t nl = decided.find('\n', p);
        if (nl == std::string::npos) break;
        p = nl + 1;
    }
    const std::string open = "## Open owner decisions\n";
    if (const std::size_t at = head.find(open); at != std::string::npos)
        head.replace(at, open.size(), open + "\n- **" + od + "** reopened\n");
    writeDoc(dir, "packaging-review.md", head + mark + decided);
}

// Since OD-3 was decided (2026-12-01) no decision is open in the live register: reopen one in the fixture.
py::Value* openDecision(py::Value& d, const fs::path& dir, const std::string& od = "OD-3") {
    py::Value* c = claimWhere(d, [&](const py::Value& x) { return isStr(field(x, "owner_decision"), od); });
    if (!c) return nullptr;
    c->set("status", rel::str("open-owner-decision"));
    c->erase("decided");
    reopen(dir, od);
    return c;
}

// re.sub(pattern, repl, text, flags=re.I) for the ECMAScript-compatible patterns of the statement tables.
std::string subI(const std::string& text, const std::string& pattern, const std::string& repl) {
    return std::regex_replace(text, icase(pattern), repl);
}

// The body of the section under `heading` replaced by fn(body).
std::string editSection(const std::string& t, const std::string& heading, const std::function<std::string(const std::string&)>& fn) {
    const auto m = headingLine(t, heading);
    if (!m) return t;
    std::size_t end = t.find("\n## ", m->second);
    if (end == std::string::npos) end = t.size();
    return t.substr(0, m->second) + fn(t.substr(m->second, end - m->second)) + t.substr(end);
}

using Mutation = std::function<void(py::Value& d, const fs::path& dir)>;
using Edit = std::function<std::string(const std::string&)>;

const std::vector<std::string> kRoot = {"--root", "{dir}"};
std::vector<std::string> withRoot(std::vector<std::string> extra) {
    std::vector<std::string> a = kRoot;
    a.insert(a.end(), extra.begin(), extra.end());
    return a;
}

ReleaseCase registerCase(const std::string& name, Mutation fn, const std::string& needle) {
    return {"register_" + name,
            [fn](const fs::path& dir, const fs::path& repo) {
                fixture(dir, repo);
                proveAgain(dir);
                py::Value d = claimsOf(dir);
                fn(d, dir);
                writeClaims(dir, d);
            },
            kRoot, 1, {needle}};
}

ReleaseCase noticesCase(const std::string& name, Edit fn, const std::string& needle) {
    return {"notices_" + name,
            [fn](const fs::path& dir, const fs::path& repo) {
                fixture(dir, repo);
                writeDoc(dir, "THIRD_PARTY_NOTICES.md", fn(docText(dir, "THIRD_PARTY_NOTICES.md")));
            },
            kRoot, 1, {needle}};
}

std::string slug(const std::string& s) {
    std::string out;
    for (char c : s) out += std::isalnum(static_cast<unsigned char>(c)) ? static_cast<char>(std::tolower(static_cast<unsigned char>(c))) : '_';
    return out;
}

void appendDep(const fs::path& dir, const std::string& sec, py::Value entry) {
    auto deps = py::loads(docText(dir, "dependencies.json")).value_or(py::Value::object());
    deps[sec].push(std::move(entry));
    writeDoc(dir, "dependencies.json", py::dumps(deps));
}
py::Value obj(std::initializer_list<std::pair<const char*, const char*>> kv) {
    auto o = py::Value::object();
    for (const auto& [k, v] : kv) o.set(k, rel::str(v));
    return o;
}

std::vector<ReleaseCase> cases() {
    std::vector<ReleaseCase> v;
    // LiveRepository
    v.push_back({"live_committed_documents", [](const fs::path&, const fs::path&) {}, {}, 0,
                 {"problems: 0", "OPEN OWNER DECISIONS", "pending-human-validation", "OWNER HOLDS"}, {"FAIL"}});
    v.push_back({"live_report_file", &fixture, withRoot({"--report", "{dir}/report.json"}), 0, {"problems: 0"}, {},
                 [](const fs::path& dir) -> std::string {
                     const auto rep = py::loads(py::readText(dir / "report.json").value_or(""));
                     if (!rep) return "no report";
                     if (!isStr(field(*rep, "schema"), "midigenesis.distribution-report")) return "schema";
                     if (!list(field(*rep, "problems")).empty()) return "problems not empty";
                     if (!list(field(*rep, "open_owner_decisions")).empty()) return "open decisions not empty";
                     if (list(field(*rep, "owner_holds")).empty()) return "no owner holds";
                     long long sum = 0;
                     const py::Value counts = field(*rep, "status_counts", py::Value::object());
                     for (const auto& x : counts.values()) sum += x.integer();
                     return sum == static_cast<long long>(list(field(claimsOf(dir), "claims")).size()) ? "" : "status counts";
                 }});
    // Register
    const auto status = [](const std::string& s) { return [s](py::Value& d, const fs::path&) { d["claims"].at(0).set("status", rel::str(s)); }; };
    v.push_back(registerCase("unresolved_status", status("unresolved"), "status 'unresolved'"));
    v.push_back(registerCase("unknown_status", status("cleared"), "status 'cleared'"));
    v.push_back(registerCase("duplicate_id", [](py::Value& d, const fs::path&) { d["claims"].at(1).set("id", d["claims"].at(0)["id"]); },
                             "duplicate claim id"));
    v.push_back(registerCase("verified_without_existing_evidence",
                             [](py::Value& d, const fs::path&) {
                                 firstVerified(d)->set("evidence", py::Value::array({rel::str("docs/does-not-exist.log")}));
                             },
                             "evidence not found"));
    v.push_back(registerCase("verified_without_any_evidence",
                             [](py::Value& d, const fs::path&) { firstVerified(d)->set("evidence", py::Value::array()); },
                             "verified claim without evidence"));
    // Lost evidence
    v.push_back(registerCase("evidence_lost_without_files", [](py::Value& d, const fs::path&) { loseEvidence(d)->erase("lost_evidence"); },
                             "must name its 'lost_evidence' files"));
    v.push_back(registerCase("evidence_lost_without_date", [](py::Value& d, const fs::path&) { loseEvidence(d)->erase("lost_on"); }, "'lost_on'"));
    v.push_back(registerCase("evidence_lost_without_proof_plan", [](py::Value& d, const fs::path&) { loseEvidence(d)->erase("prove_again"); },
                             "'prove_again'"));
    v.push_back(registerCase("verified_claim_with_lost_evidence",
                             [](py::Value& d, const fs::path&) {
                                 py::Value* c = loseEvidence(d);
                                 c->set("status", rel::str("verified"));
                                 c->set("evidence", py::Value::array({rel::str("docs/licenses/dependencies.json")}));
                             },
                             "must be evidence-lost (or on-hold), not verified"));
    v.push_back(registerCase("package_claim_verified_by_the_review_register",
                             [](py::Value& d, const fs::path&) {
                                 claimWhere(d, [](const py::Value& c) { return S(c, "id") == "DC-02"; })
                                     ->set("evidence", py::Value::array({rel::str("docs/lab/engineering/licenses-review/review-register.md")}));
                             },
                             "claim DC-02: verified, but no cited file that is there"));
    for (std::size_t i = 0; i < kLostFiles.size(); ++i)
        v.push_back(registerCase("verified_by_lost_file_" + std::to_string(i + 1),
                                 [i](py::Value& d, const fs::path&) {
                                     firstVerified(d)->set("evidence", py::Value::array({rel::str(kLostFiles[i])}));
                                 },
                                 "cites a lost evidence file: " + kLostFiles[i]));
    v.push_back(registerCase("lost_file_cited_by_another_claim",
                             [](py::Value& d, const fs::path&) {
                                 loseEvidence(d);
                                 firstVerified(d)->set("evidence", py::Value::array({rel::str(kPlantedLost)}));
                             },
                             "cites a lost evidence file: " + kPlantedLost));
    v.push_back(registerCase("file_named_as_lost_exists",
                             [](py::Value& d, const fs::path& dir) {
                                 loseEvidence(d);
                                 py::writeText(dir / pathFromUtf8(kPlantedLost), "found\n");
                             },
                             "file named as lost exists: " + kPlantedLost));
    v.push_back({"register_evidence_lost_is_reported",
                 [](const fs::path& dir, const fs::path& repo) {
                     fixture(dir, repo);
                     proveAgain(dir);
                     py::Value d = claimsOf(dir);
                     loseEvidence(d);
                     writeClaims(dir, d);
                 },
                 kRoot, 0, {"problems: 0", "evidence-lost 1", "(lost 2026-12-12)", "prove again: run the planted check again"}, {"FAIL"}});
    v.push_back(registerCase("not_shipped_without_patterns",
                             [](py::Value& d, const fs::path&) {
                                 claimWhere(d, [](const py::Value& c) {
                                     return isStr(field(c, "status"), "not-shipped") && !field(c, "service").truthy();
                                 })->set("forbidden_patterns", py::Value::array());
                             },
                             "forbidden_patterns"));
    v.push_back(registerCase("open_decision_not_listed_in_review",
                             [](py::Value& d, const fs::path& dir) { openDecision(d, dir)->set("owner_decision", rel::str("OD-99")); }, "OD-99"));
    v.push_back(registerCase("open_decision_without_identifier",
                             [](py::Value& d, const fs::path& dir) { openDecision(d, dir)->erase("owner_decision"); }, "owner_decision"));
    v.push_back(registerCase("review_lists_decision_without_open_claim",
                             [](py::Value&, const fs::path& dir) {
                                 std::string t = docText(dir, "packaging-review.md");
                                 const std::string open = "## Open owner decisions\n";
                                 if (const auto at = t.find(open); at != std::string::npos)
                                     t.replace(at, open.size(), open + "\n- **OD-77** orphan decision\n");
                                 writeDoc(dir, "packaging-review.md", t);
                             },
                             "OD-77"));
    const auto onHold = [](py::Value& d) { return claimWhere(d, [](const py::Value& c) { return isStr(field(c, "status"), "on-hold"); }); };
    // MG-1738: the SoundFont claim's licence sources (a third-party summary, none, a bad hash, an unknown kind).
    const auto soundFonts = [](py::Value& d) {
        return claimWhere(d, [](const py::Value& c) {
            for (const auto& dep : list(field(c, "dependencies", py::Value::array())))
                if (isStr(dep, "SoundFonts")) return true;
            return false;
        });
    };
    const auto firstSource = [soundFonts](py::Value& d) -> py::Value& { return (*soundFonts(d))["licence_sources"].at(0); };
    v.push_back(registerCase("licence_source_third_party_summary",
                             [firstSource](py::Value& d, const fs::path&) { firstSource(d).set("kind", rel::str("third-party-summary")); },
                             "is a third-party summary, not a primary licence source"));
    v.push_back(registerCase("licence_sources_missing", [soundFonts](py::Value& d, const fs::path&) { soundFonts(d)->erase("licence_sources"); },
                             "no primary licence source"));
    v.push_back(registerCase("licence_source_bad_sha256",
                             [firstSource](py::Value& d, const fs::path&) { firstSource(d).set("sha256", rel::str("2F92D4")); },
                             "sha256 must be 64 lowercase hex characters"));
    v.push_back(registerCase("licence_source_unknown_kind",
                             [firstSource](py::Value& d, const fs::path&) { firstSource(d).set("kind", rel::str("blog-post")); },
                             "unknown licence source kind 'blog-post'"));
    v.push_back(registerCase("on_hold_without_revisit", [onHold](py::Value& d, const fs::path&) { onHold(d)->erase("revisit"); }, "revisit"));
    v.push_back(registerCase("on_hold_without_owner_decision", [onHold](py::Value& d, const fs::path&) { onHold(d)->erase("owner_decision"); },
                             "owner_decision"));
    v.push_back(registerCase("decided_owner_decision_without_date",
                             [](py::Value& d, const fs::path&) {
                                 claimWhere(d, [](const py::Value& c) {
                                     return field(c, "owner_decision").truthy() && !isStr(field(c, "status"), "open-owner-decision");
                                 })->erase("decided");
                             },
                             "decided"));
    v.push_back(registerCase("decided_owner_decision_not_listed_in_review",
                             [](py::Value&, const fs::path& dir) {
                                 // reopen() without re-listing: drop OD-2 from the decided list only.
                                 reopen(dir, "OD-2");
                                 std::string t = docText(dir, "packaging-review.md");
                                 const std::string added = "\n- **OD-2** reopened\n";
                                 if (const auto at = t.find(added); at != std::string::npos) t.erase(at, added.size());
                                 writeDoc(dir, "packaging-review.md", t);
                             },
                             "OD-2"));
    v.push_back(registerCase("review_lists_open_decision_as_decided",
                             [](py::Value& d, const fs::path& dir) {
                                 openDecision(d, dir);
                                 std::string t = docText(dir, "packaging-review.md");
                                 const std::string dec = "## Decided owner decisions\n";
                                 if (const auto at = t.find(dec); at != std::string::npos)
                                     t.replace(at, dec.size(), dec + "\n- **OD-3** wrongly decided\n");
                                 writeDoc(dir, "packaging-review.md", t);
                             },
                             "OD-3"));
    v.push_back(registerCase("uncovered_runtime_dependency",
                             [](py::Value&, const fs::path& dir) {
                                 appendDep(dir, "runtime", obj({{"name", "Unreviewed Library"}, {"license", "unknown"}}));
                             },
                             "Unreviewed Library"));
    v.push_back(registerCase("runtime_dependency_without_notice_term",
                             [](py::Value& d, const fs::path& dir) {
                                 appendDep(dir, "runtime", obj({{"name", "Quiet Runtime"}, {"license", "MIT"}}));
                                 auto c = obj({{"id", "DC-90"},
                                               {"component", "Quiet Runtime"},
                                               {"claim", "shipped quietly"},
                                               {"status", "open-owner-decision"},
                                               {"owner_decision", "OD-1"}});
                                 c.set("dependencies", py::Value::array({rel::str("Quiet Runtime")}));
                                 d["claims"].push(c);
                             },
                             "Quiet Runtime"));
    v.push_back(registerCase("uncovered_optional_dependency",
                             [](py::Value&, const fs::path& dir) {
                                 appendDep(dir, "optional_not_bundled", obj({{"name", "Mystery Plugin"}, {"status", "?"}}));
                             },
                             "Mystery Plugin"));
    v.push_back(registerCase("uncovered_external_service",
                             [](py::Value&, const fs::path& dir) { appendDep(dir, "external_services", obj({{"name", "Some Cloud API"}})); },
                             "Some Cloud API"));
    const auto human = [](py::Value& d) { return claimWhere(d, [](const py::Value& c) { return field(c, "human_validation").truthy(); }); };
    v.push_back(registerCase("clean_install_verified_without_evidence",
                             [human](py::Value& d, const fs::path&) {
                                 py::Value* c = human(d);
                                 c->set("status", rel::str("verified"));
                                 c->set("evidence", py::Value::array());
                             },
                             "verified claim without evidence"));
    v.push_back(registerCase("clean_install_with_other_status",
                             [human](py::Value& d, const fs::path&) { human(d)->set("status", rel::str("not-shipped")); }, "human validation"));
    v.push_back(registerCase("notice_term_missing",
                             [](py::Value& d, const fs::path&) {
                                 py::Value& c = d["claims"].at(0);
                                 if (!c.contains("notice_terms")) c.set("notice_terms", py::Value::array());
                                 c["notice_terms"].push(rel::str("Nonexistent Component 42"));
                             },
                             "Nonexistent Component 42"));
    v.push_back(registerCase("wrong_schema", [](py::Value& d, const fs::path&) { d.set("schema", rel::str("other")); }, "schema"));
    // Notices
    v.push_back(noticesCase("lgpl_heading_missing",
                            [](const std::string& t) {
                                std::string out = t;
                                while (const auto m = headingLine(out, kLgplHeading))
                                    out.replace(m->first, m->second - m->first, "## Something else");
                                return out;
                            },
                            "LGPL section"));
    for (const auto& [k, pattern] : kLgplStatements) {
        const std::string pat = pattern;
        v.push_back(noticesCase("lgpl_statement_" + slug(k),
                                [pat](const std::string& t) {
                                    return editSection(t, kLgplHeading, [&](const std::string& b) { return subI(b, pat, ""); });
                                },
                                k));
    }
    v.push_back({"notices_written_offer_claimed_while_decision_open",
                 [](const fs::path& dir, const fs::path& repo) {
                     fixture(dir, repo);
                     py::Value d = claimsOf(dir);
                     py::Value* c = claimWhere(d, [](const py::Value& x) { return isStr(field(x, "owner_decision"), kSourceDecision); });
                     c->set("status", rel::str("open-owner-decision"));
                     c->erase("evidence");
                     writeClaims(dir, d);
                     reopen(dir, kSourceDecision);
                 },
                 kRoot, 1, {"written offer"}});
    v.push_back(noticesCase("written_offer_section_required",
                            [](const std::string& t) {
                                const auto m = headingLine(t, kOfferHeading);
                                if (!m) return t;
                                std::size_t end = t.find("\n## ", m->second);
                                if (end == std::string::npos) end = t.size();
                                return t.substr(0, m->first) + t.substr(end);
                            },
                            "written offer"));
    for (const auto& [k, pattern] : kOfferElements) {
        const std::string pat = pattern;
        v.push_back(noticesCase("offer_element_" + slug(k),
                                [pat](const std::string& t) {
                                    return editSection(t, kOfferHeading, [&](const std::string& b) { return subI(b, pat, ""); });
                                },
                                k));
    }
    v.push_back(noticesCase("email_address_refused",
                            [](const std::string& t) { return t + "\nSend requests to " + std::string("requests") + "@" + "example.org.\n"; },
                            "e-mail address"));
    v.push_back(noticesCase("runtime_dependency_absent_from_notices",
                            [](const std::string& t) { return std::regex_replace(t, std::regex(R"(Visual C\+\+)"), "VCRT"); }, "Visual C++"));
    // Package
    v.push_back({"package_complete_tree_passes",
                 [](const fs::path& dir, const fs::path& repo) {
                     fixture(dir, repo);
                     package(dir);
                 },
                 withRoot({"--package", "{dir}/pkg"}), 0, {"problems: 0"}});
    v.push_back({"package_complete_manifest_and_sbom_pass",
                 [](const fs::path& dir, const fs::path& repo) {
                     fixture(dir, repo);
                     sbomFile(dir, manifest(dir, package(dir)));
                 },
                 withRoot({"--manifest", "{dir}/manifest.json", "--sbom", "{dir}/sbom.spdx.json"}), 0,
                 {"package files: " + std::to_string(kPackageFiles.size() + 1)}});
    v.push_back({"package_refused_while_evidence_is_lost",
                 [](const fs::path& dir, const fs::path& repo) {
                     fixture(dir, repo);
                     package(dir);
                     py::Value d = claimsOf(dir);
                     loseEvidence(d);
                     writeClaims(dir, d);
                 },
                 withRoot({"--package", "{dir}/pkg"}), 1,
                 {"evidence lost, prove again before any release: run the planted check again", "problems: 1"}});
    v.push_back({"package_refused_when_evidence_is_not_on_this_machine",
                 [](const fs::path& dir, const fs::path& repo) {
                     fixture(dir, repo);
                     manifest(dir, package(dir));
                     py::Value d = claimsOf(dir);
                     // Added beside the claim's other evidence, so that only the missing file is the problem (a
                     // package claim such as DC-01 still cites a file that shows what the package holds).
                     py::Value* c = firstVerified(d);
                     auto ev = list(field(*c, "evidence"));
                     ev.push_back(rel::str(".autonomy/evidence/MG-000/absent.log"));
                     c->set("evidence", py::Value::array(ev));
                     writeClaims(dir, d);
                 },
                 withRoot({"--manifest", "{dir}/manifest.json"}), 1,
                 {"evidence is not on this machine: .autonomy/evidence/MG-000/absent.log", "problems: 1"}});
    for (const char* r : {"bin/libfluidsynth-3.dll", "bin/SDL3.dll", "bin/sndfile.dll", "bin/projectM-4.dll", "bin/glew32.dll",
                          "share/presets/idle.milk", "bin/soundfonts/FluidR3_GM.sf2", "bin/models/qwen.gguf", "deep/nested/LIBFLUIDSYNTH-3.DLL",
                          "bin/claude-api.txt"}) {
        const std::string rr(r);
        v.push_back({"package_bundled_" + slug(rr),
                     [rr](const fs::path& dir, const fs::path& repo) {
                         fixture(dir, repo);
                         package(dir, {rr});
                     },
                     withRoot({"--package", "{dir}/pkg"}), 1, {"bundled"}});
    }
    v.push_back({"package_bundled_asset_in_manifest",
                 [](const fs::path& dir, const fs::path& repo) {
                     fixture(dir, repo);
                     manifest(dir, package(dir, {"bin/glew32.dll"}));
                 },
                 withRoot({"--manifest", "{dir}/manifest.json"}), 1, {"glew32.dll"}});
    v.push_back({"package_missing_license_text",
                 [](const fs::path& dir, const fs::path& repo) {
                     fixture(dir, repo);
                     package(dir, {}, {"share/midigenesis/licenses/GNU-FDL-1.3.txt"});
                 },
                 withRoot({"--package", "{dir}/pkg"}), 1, {"GNU-FDL-1.3.txt"}});
    v.push_back({"package_empty_license_text",
                 [](const fs::path& dir, const fs::path& repo) {
                     fixture(dir, repo);
                     package(dir, {}, {}, {"share/midigenesis/licenses/Qt-LICENSE-LGPL3-GPL3.txt"});
                 },
                 withRoot({"--package", "{dir}/pkg"}), 1, {"empty"}});
    v.push_back({"package_stale_notices",
                 [](const fs::path& dir, const fs::path& repo) {
                     fixture(dir, repo);
                     py::writeText(package(dir) / "share/midigenesis/THIRD_PARTY_NOTICES.md", "old notices\n");
                 },
                 withRoot({"--package", "{dir}/pkg"}), 1, {"differs from"}});
    v.push_back({"package_shipped_family_absent_from_notices",
                 [](const fs::path& dir, const fs::path& repo) {
                     fixture(dir, repo);
                     const fs::path pkg = package(dir);
                     // Every whole-word mention goes (row, license, sqlite.org); the 'qsqlite' driver name must not count.
                     std::string t = docText(dir, "THIRD_PARTY_NOTICES.md"), out;
                     for (std::size_t p = 0; p < t.size();) {
                         const bool letterBefore = p > 0 && std::isalpha(static_cast<unsigned char>(t[p - 1]));
                         if (!letterBefore && py::lowerAscii(t.substr(p, 6)) == "sqlite") {
                             out += "SQL-engine";
                             p += 6;
                         } else {
                             out += t[p++];
                         }
                     }
                     writeDoc(dir, "THIRD_PARTY_NOTICES.md", out);
                     gov::copyFile(docPath(dir, "THIRD_PARTY_NOTICES.md"), pkg / "share/midigenesis/THIRD_PARTY_NOTICES.md");
                 },
                 withRoot({"--package", "{dir}/pkg"}), 1, {"SQLite"}, {},
                 [](const fs::path& dir) -> std::string {
                     return docText(dir, "THIRD_PARTY_NOTICES.md").find("qsqlite") != std::string::npos ? "" : "qsqlite gone from the notices";
                 }});
    const auto sbomCase = [](const std::string& name, std::function<void(std::vector<py::Value>&)> mutate, const std::string& needle) {
        return ReleaseCase{"package_sbom_" + name,
                           [mutate](const fs::path& dir, const fs::path& repo) {
                               fixture(dir, repo);
                               sbomFile(dir, manifest(dir, package(dir)), mutate);
                           },
                           withRoot({"--manifest", "{dir}/manifest.json", "--sbom", "{dir}/sbom.spdx.json"}), 1, {needle}};
    };
    v.push_back(sbomCase("missing_file", [](std::vector<py::Value>& f) { f.erase(f.begin()); }, "not in the SBOM"));
    v.push_back(sbomCase("noassertion", [](std::vector<py::Value>& f) { f[0].set("licenseConcluded", rel::str("NOASSERTION")); }, "NOASSERTION"));
    v.push_back(sbomCase("hash_mismatch",
                         [](std::vector<py::Value>& f) {
                             f[0].set("checksums", py::Value::array({obj({{"algorithm", "SHA256"}, {"checksumValue", std::string(64, 'f').c_str()}})}));
                         },
                         "SHA-256"));
    v.push_back({"package_sbom_requires_package", &fixture, withRoot({"--sbom", "{dir}/x.json"}), 2, {"--sbom needs"}});
    v.push_back({"package_unreadable_manifest",
                 [](const fs::path& dir, const fs::path& repo) {
                     fixture(dir, repo);
                     py::writeText(dir / "bad.json", "{not json");
                 },
                 withRoot({"--manifest", "{dir}/bad.json"}), 2, {"error: cannot read package manifest"}});
    return v;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) return rel::plantCases(cases(), *dir, ctx.root, "distribution");
    return distribution(ctx);
}

void selfTest(Cases& c, const Context& ctx) {
    // Live register facts (owner decisions 2026-11-30 and OD-3 2026-12-01).
    const auto data = py::loads(py::readText(ctx.root / kLicRev / "distribution-claims.json").value_or("{}")).value_or(py::Value::object());
    bool humanSeen = false, humanPending = true;
    std::map<std::string, py::Value> byOd;
    for (const auto& cl : list(field(data, "claims"))) {
        if (field(cl, "human_validation").truthy()) {
            humanSeen = true;
            humanPending = humanPending && isStr(field(cl, "status"), "pending-human-validation");
        }
        if (field(cl, "owner_decision").truthy()) byOd[py::str(field(cl, "owner_decision"))] = cl;
    }
    c.expect("live_clean_install_claim_is_pending", humanSeen && humanPending);
    const auto st = [&](const std::string& od) { return byOd.count(od) ? S(byOd[od], "status") : std::string("missing"); };
    const auto dec = [&](const std::string& od) { return byOd.count(od) ? S(byOd[od], "decided") : std::string("missing"); };
    // A taken decision's claim is verified, or its evidence is lost and it waits for new proof (2026-12-12).
    const auto settled = [&](const std::string& od) { return st(od) == "verified" || st(od) == "evidence-lost"; };
    c.expect("live_owner_decisions_applied",
             settled("OD-1") && st("OD-4") == "on-hold" && settled("OD-3") && dec("OD-3") == "2026-12-01" && settled("OD-2") && settled("OD-5") && dec("OD-1") == "2026-11-30" && dec("OD-2") == "2026-11-30" &&
                 dec("OD-4") == "2026-11-30" && dec("OD-5") == "2026-11-30");
    Context live;
    live.root = ctx.root;
    const auto o = runCaptured(&run, live);
    const std::string all = gov::joinLines(o.lines);
    const std::size_t holds = all.find("OWNER HOLDS");
    c.expect("live_od4_listed_under_owner_holds", holds != std::string::npos && all.find("OD-4", holds) != std::string::npos, all);
    c.expect("live_committed_offer_has_no_email_address",
             [&] {
                 const std::string t = py::readText(ctx.root / kLic / "THIRD_PARTY_NOTICES.md").value_or("");
                 return !std::regex_search(t, std::regex(kEmail)) && t.find("https://github.com/Coastrnaut/MidiGenesis") != std::string::npos;
             }());
    c.expect("helper_mentions_whole_word", mentions("uses SQLite.", "sqlite") && !mentions("qsqlite.dll", "SQLite") && !mentions("Qt6Core", "Qt"));
    rel::runCases(c, cases(), ctx.root, &run);
}

}  // namespace

MG_REPO_CHECK(distribution, "distribution", "MG-299 distribution claims, notices, package and SBOM agreement (release hold)", run, selfTest);

}  // namespace mg::repo_check
