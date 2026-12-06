// MG-751 (R6-173): offline repair turn. See include/midigenesis/mgl/repair_turn.h.
#include "midigenesis/mgl/repair_turn.h"

#include <cctype>

#include "midigenesis/mgl/fixits.h"

namespace mg::mgl {

namespace {

bool wordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

std::string firstQuoted(const std::string& msg) {
    const auto a = msg.find('\'');
    if (a == std::string::npos) return {};
    const auto b = msg.find('\'', a + 1);
    return b == std::string::npos ? std::string() : msg.substr(a + 1, b - a - 1);
}

std::size_t lineStartOf(std::string_view t, int line) {
    if (line <= 1) return 0;
    int l = 1;
    for (std::size_t i = 0; i < t.size(); ++i)
        if (t[i] == '\n' && ++l == line) return i + 1;
    return t.size();
}

}  // namespace

std::optional<RepairInfo> repairInfoFromName(std::string_view n) {
    if (n == "code") return RepairInfo::Code;
    if (n == "locator") return RepairInfo::Locator;
    if (n == "hint") return RepairInfo::Hint;
    if (n == "fix") return RepairInfo::Fix;
    return std::nullopt;
}

std::string repairInfoName(RepairInfo l) {
    switch (l) {
        case RepairInfo::Code: return "code";
        case RepairInfo::Locator: return "locator";
        case RepairInfo::Hint: return "hint";
        default: return "fix";
    }
}

Diagnostic reduceDiagnostic(const Diagnostic& d, RepairInfo level) {
    Diagnostic r;
    r.severity = d.severity;
    r.code = d.code;
    if (level >= RepairInfo::Locator) {
        r.location = d.location;
        r.path = d.path;
    }
    if (level >= RepairInfo::Hint) {
        r.message = d.message;
        r.hint = d.hint;
    }
    if (level >= RepairInfo::Fix) r.fixes = d.fixes;
    return r;
}

Json reducedDiagnosticJson(const Diagnostic& r, RepairInfo level) {
    Json j = Json::object();
    j["code"] = r.code;
    j["severity"] = severityName(r.severity);
    if (level >= RepairInfo::Locator) {
        j["line"] = Json(r.location.line);
        j["column"] = Json(r.location.column);
        j["path"] = r.path;
    }
    if (level >= RepairInfo::Hint) {
        j["message"] = r.message;
        j["hint"] = r.hint;
    }
    if (level >= RepairInfo::Fix) j["fixes"] = fixesToJson(r);
    return j;
}

std::string mechanicalRepair(std::string_view text, const Diagnostic& d, RepairInfo level) {
    const std::string src(text);
    if (level >= RepairInfo::Fix && !d.fixes.empty()) {
        auto r = applyFix(text, d.fixes.front());
        if (r.ok()) return r.value();
    }
    if (level >= RepairInfo::Hint) {
        const std::string word = firstQuoted(d.message);
        const std::string p = "did you mean ";
        if (!word.empty() && d.hint.rfind(p, 0) == 0 && d.hint.size() > p.size() + 1 && d.hint.back() == '?') {
            const std::string to = d.hint.substr(p.size(), d.hint.size() - p.size() - 1);
            for (auto at = src.find(word); at != std::string::npos; at = src.find(word, at + 1)) {
                const bool before = at == 0 || !wordChar(src[at - 1]);
                const bool after = at + word.size() >= src.size() || !wordChar(src[at + word.size()]);
                if (before && after) return src.substr(0, at) + to + src.substr(at + word.size());
            }
        }
    }
    if (level >= RepairInfo::Locator && d.location.line > 1 &&
        (d.code == "mgl.parse.duplicate_statement" || d.code == "mgl.sem.duplicate_name")) {
        const std::size_t s = lineStartOf(text, d.location.line);
        if (s < src.size()) {
            const auto e = src.find('\n', s);
            return src.substr(0, s) + (e == std::string::npos ? std::string() : src.substr(e + 1));
        }
    }
    if (d.code == "mgl.parse.missing_header") {
        const std::size_t at = src.rfind("\xEF\xBB\xBF", 0) == 0 ? 3 : 0;
        return src.substr(0, at) + "MGL 1\n" + src.substr(at);
    }
    if (d.code == "mgl.parse.unclosed_block") return src + (!src.empty() && src.back() == '\n' ? "}\n" : "\n}\n");
    return src;
}

std::string scoreRepair(std::size_t before, std::size_t after) {
    if (before == 0) return "not_applicable";
    if (after == 0) return "repaired";
    if (after < before) return "improved";
    if (after == before) return "unchanged";
    return "worse";
}

}  // namespace mg::mgl
