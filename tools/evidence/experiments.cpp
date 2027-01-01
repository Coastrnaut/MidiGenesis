// See experiments.h.
#include "experiments.h"

#include "canonjson.h"
#include "cli.h"

#include <algorithm>
#include <regex>

namespace mgevidence {

std::optional<std::string> readTextLf(const fs::path& p) {
    auto b = readBytes(p);
    if (!b) return std::nullopt;
    return crlfToLf(*b);
}

std::vector<std::string> splitLf(const std::string& text) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const std::size_t nl = text.find('\n', start);
        if (nl == std::string::npos) {
            out.push_back(text.substr(start));
            return out;
        }
        out.push_back(text.substr(start, nl - start));
        start = nl + 1;
    }
}

std::map<std::string, std::string> entryTexts(const std::string& text) {
    static const std::regex head("## (E[0-9]+)[ \t\r\f\v]*");
    const auto lines = splitLf(text);
    std::map<std::string, std::string> out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::smatch m;
        if (!std::regex_match(lines[i], m, head)) continue;
        std::size_t j = i + 1;
        while (j < lines.size() && lines[j].rfind("## ", 0) != 0) ++j;
        std::string joined;
        for (std::size_t k = i; k < j; ++k) joined += (k > i ? "\n" : "") + lines[k];
        while (!joined.empty() && joined.back() == '\n') joined.pop_back();
        out[m[1].str()] = joined;
    }
    return out;
}

std::optional<mg::Json> readJson(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return std::nullopt;
    const auto b = readBytes(p);
    if (!b) return std::nullopt;
    std::string why;
    return parseJson(*b, &why);
}

std::optional<std::string> scriptsSha256(const fs::path& root) {
    const fs::path base = root / "scripts" / "experiments";
    std::error_code ec;
    if (!fs::is_directory(base, ec)) return std::nullopt;
    std::vector<fs::path> files;
    for (const auto& f : listAll(base)) {  // MG-5003
        if (!f.regular) continue;
        const fs::path rel = f.path.lexically_relative(root);
        bool cache = false;
        for (const auto& part : rel)
            if (pathToUtf8(part) == "__pycache__") cache = true;
        const std::string name = pathToUtf8(f.path.filename());
        if (cache || (name.size() >= 4 && name.compare(name.size() - 4, 4, ".pyc") == 0)) continue;
        files.push_back(f.path);
    }
    // Python sorts Path objects: on Windows by case-folded parts, elsewhere by parts.
    std::vector<std::pair<std::vector<std::string>, fs::path>> keyed;
    for (const auto& f : files) {
        std::vector<std::string> parts;
        for (const auto& part : f.lexically_relative(root)) {
            std::string s = pathToUtf8(part);
#if defined(_WIN32)
            for (char& c : s)
                if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
#endif
            parts.push_back(s);
        }
        keyed.emplace_back(std::move(parts), f);
    }
    std::sort(keyed.begin(), keyed.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::string lines;
    for (std::size_t i = 0; i < keyed.size(); ++i) {
        const auto h = fileSha256Lf(keyed[i].second);
        if (!h) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + relativeUtf8(keyed[i].second, root));
        if (i) lines += "\n";
        lines += *h + "  " + relativeUtf8(keyed[i].second, root);
    }
    return sha256(lines);
}

int entryNumber(const std::string& id) {
    try {
        return std::stoi(id.substr(1));
    } catch (const std::exception&) {
        return 0;
    }
}

std::string pyRepr(const mg::Json& v) {
    switch (v.type()) {
        case mg::Json::Type::Null: return "None";
        case mg::Json::Type::Bool: return v.asBool() ? "True" : "False";
        case mg::Json::Type::Int: return std::to_string(v.asInt());
        case mg::Json::Type::Double: return pyFloatRepr(v.asDouble());
        case mg::Json::Type::String: {
            const std::string s = v.asString();
            const char q = (s.find('\'') != std::string::npos && s.find('"') == std::string::npos) ? '"' : '\'';
            std::string out(1, q);
            for (char c : s) {
                if (c == '\\') out += "\\\\";
                else if (c == q) out += std::string("\\") + q;
                else if (c == '\n') out += "\\n";
                else if (c == '\t') out += "\\t";
                else out.push_back(c);
            }
            return out + q;
        }
        default: return dumps(v, Form::Compact);
    }
}

bool entryIdOk(const std::string& id) {
    static const std::regex re("E[0-9]+");
    return std::regex_match(id, re);
}

fs::path exePath(const fs::path& folder, const std::string& name) {
#if defined(_WIN32)
    return folder / (name + ".exe");
#else
    return folder / name;
#endif
}

}  // namespace mgevidence
