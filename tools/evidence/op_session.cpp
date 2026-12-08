// The operator's options, environment and session (MG-956/957; port of scripts/experiments/studio.py parse_options,
// split_op_options, Session and the chain writer Session.append). See op.h.
#include "op.h"

#include "canonjson.h"
#include "experiments.h"
#include "proc.h"
#include "run.h"

#include "midigenesis/core/platform.h"

#include <algorithm>
#include <fstream>
#include <regex>

namespace mgevidence::op {

int exitOf(const std::string& key) {
    if (key == "ok") return kExitOk;
    if (key == "usage") return kExitUsage;
    if (key == "io") return kExitIo;
    if (key == "validation") return kExitValidation;
    if (key == "refused") return kExitRefused;
    return kExitInternal;
}

// ---- options -------------------------------------------------------------------------------------------------------
std::string Opts::get(const std::string& name) const {
    const auto it = values.find(name);
    return it == values.end() ? std::string() : it->second;
}

std::vector<std::string> Opts::list(const std::string& name) const {
    const auto it = lists.find(name);
    return it == lists.end() ? std::vector<std::string>{} : it->second;
}

namespace {
bool startsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }
}  // namespace

std::pair<Opts, std::vector<std::string>> parseOptions(const std::vector<std::string>& tokens, const Allowed& allowed) {
    Opts opts;
    std::vector<std::string> positional;
    std::size_t i = 0;
    while (i < tokens.size()) {
        const std::string& t = tokens[i];
        if (!startsWith(t, "--")) {
            positional.push_back(t);
            ++i;
            continue;
        }
        const std::string name = t.substr(2);
        const auto kind = allowed.find(name);
        if (kind == allowed.end()) throw OpError("usage", "op.usage.unknown_option", "unknown option --" + name);
        if (kind->second == Kind::Flag) {
            opts.flags.insert(name);
            ++i;
            continue;
        }
        if (i + 1 >= tokens.size()) throw OpError("usage", "op.usage.missing_value", "--" + name + " needs a value");
        if (kind->second == Kind::List) opts.lists[name].push_back(tokens[i + 1]);
        else opts.values[name] = tokens[i + 1];
        i += 2;
    }
    return {opts, positional};
}

std::pair<Opts, std::vector<std::string>> splitOpOptions(const std::vector<std::string>& tokens, const Allowed& allowed) {
    Opts opts;
    std::vector<std::string> rest;
    std::size_t i = 0;
    while (i < tokens.size()) {
        const std::string& t = tokens[i];
        const auto kind = startsWith(t, "--") ? allowed.find(t.substr(2)) : allowed.end();
        if (kind != allowed.end()) {
            const std::string& name = kind->first;
            if (i + 1 >= tokens.size()) throw OpError("usage", "op.usage.missing_value", "--" + name + " needs a value");
            if (kind->second == Kind::List) opts.lists[name].push_back(tokens[i + 1]);
            else opts.values[name] = tokens[i + 1];
            i += 2;
        } else {
            rest.push_back(t);
            ++i;
        }
    }
    return {opts, rest};
}

Allowed commonOptions() { return {{"session", Kind::Value}, {"sessions", Kind::Value}, {"root", Kind::Value}}; }

Allowed verbOptions(const std::string& verb) {
    Allowed a = commonOptions();
    if (verb == "plan") {
        a["clock"] = Kind::Value;
        a["dev-bin"] = Kind::Value;
    } else if (verb == "run") {
        a["clock"] = Kind::Value;
        a["bin-root"] = Kind::Value;
    } else if (verb == "verify") {
        a["chain"] = Kind::Flag;
        a["schema"] = Kind::Flag;
    } else if (verb == "replay") {
        a["bin"] = Kind::Value;
        a["fresh"] = Kind::Value;
        a["cross-build"] = Kind::Flag;
    }
    return a;
}

Allowed studioOptions() {
    Allowed a = commonOptions();
    a["bin"] = Kind::Value;
    a["program"] = Kind::Value;
    a["expect"] = Kind::List;
    return a;
}

// ---- environment ---------------------------------------------------------------------------------------------------
fs::path repo() {
    static const fs::path found = [] {
        std::error_code ec;
        fs::path dir = programDir();
        if (!dir.empty()) {
            dir = run::resolvePath(dir);
            for (fs::path d = dir; !d.empty(); d = d.parent_path()) {
                if (fs::is_regular_file(d / "scripts" / "experiments" / "studio.py", ec)) return d;
                if (d == d.parent_path()) break;
            }
        }
        return run::resolvePath(fs::current_path(ec));
    }();
    return found;
}

std::string python() {
    const auto v = mg::platform::getEnv("MG_EVIDENCE_PYTHON");
    return run::onPath(v && !v->empty() ? *v : std::string("python"));
}

fs::path home() {
    if constexpr (mg::platform::kWindows) {
        if (const auto p = mg::platform::getEnv("USERPROFILE"); p && !p->empty()) return pathFromUtf8(*p);
        const auto drive = mg::platform::getEnv("HOMEDRIVE").value_or(""), path = mg::platform::getEnv("HOMEPATH").value_or("");
        return pathFromUtf8(drive + path);
    } else {
        return pathFromUtf8(mg::platform::getEnv("HOME").value_or(""));
    }
}

std::string exe(const std::string& name) { return name + std::string(mg::platform::kExecutableSuffix); }

std::string canonical(const mg::Json& v) { return dumps(v, Form::CompactAscii); }

bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

mg::Json fileSha(const fs::path& p) {
    if (!isFile(p)) return mg::Json();
    const auto h = fileSha256(p);
    return h ? mg::Json(*h) : mg::Json();
}

bool writeText(const fs::path& p, const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        if (c == '\n') out += mg::platform::kTextNewline;
        else out.push_back(c);
    }
    return writeBytes(p, out);
}

std::optional<mg::Json> jsonOut(std::string_view data) {
    auto doc = parseJson(data);
    if (!doc || !doc->isObject()) return std::nullopt;
    return doc;
}

std::vector<std::string> splitLinesText(const std::string& text) {
    std::vector<std::string> lines;
    std::string cur;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '\n' || c == '\r') {
            lines.push_back(cur);
            cur.clear();
            if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') ++i;
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}

// ---- session -------------------------------------------------------------------------------------------------------
namespace {

std::string slashed(const std::string& s) {
    std::string v = s;
    std::replace(v.begin(), v.end(), '\\', '/');
    return v;
}

std::string pathStr(const fs::path& p) { return slashed(run::nativeString(p)); }

std::vector<std::string> skillsSorted() {
    std::vector<fs::path> found;
    std::error_code ec;
    const fs::path base = repo() / ".claude" / "skills";
    for (fs::directory_iterator it(base, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string n = pathToUtf8(it->path().filename());
        std::string low = n;
        if constexpr (mg::platform::kCaseInsensitiveFileNames)
            std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (low.rfind("r6-", 0) == 0 && isFile(it->path() / "SKILL.md")) found.push_back(it->path() / "SKILL.md");
    }
    std::vector<std::string> rel;
    for (const auto& p : found) rel.push_back(pathToUtf8(p.lexically_relative(repo())));
    std::sort(rel.begin(), rel.end(), [](const std::string& a, const std::string& b) {
        auto norm = [](std::string s) {
            if constexpr (mg::platform::kCaseInsensitiveFileNames)
                std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            std::vector<std::string> parts;
            std::size_t start = 0;
            while (true) {
                const auto k = s.find('/', start);
                parts.push_back(s.substr(start, k - start));
                if (k == std::string::npos) break;
                start = k + 1;
            }
            return parts;
        };
        return norm(a) < norm(b);
    });
    return rel;
}

mg::Json skillHashes() {
    mg::Json list = mg::Json::array();
    for (const auto& rel : skillsSorted()) {
        mg::Json o = mg::Json::object();
        o["path"] = rel;
        o["sha256"] = fileSha(repo() / pathFromUtf8(rel));
        list.push(o);
    }
    return list;
}

}  // namespace

Session::Session(const Opts& opts, bool need, bool create) {
    name = opts.get("session");
    if (name.empty()) throw OpError("usage", "op.usage.missing_session", "--session NAME is required");
    static const std::regex sessionName("^[A-Za-z0-9._-]{1,64}$");
    if (!std::regex_match(name, sessionName))
        throw OpError("validation", "op.validation.session", "field session: 1-64 letters, digits, '.', '_' or '-'");
    root = run::resolvePath(opts.get("root").empty() ? repo() : pathFromUtf8(opts.get("root")));
    sessions = run::resolvePath(opts.get("sessions").empty() ? root / "out" / "r6-operator" : pathFromUtf8(opts.get("sessions")));
    dir = sessions / pathFromUtf8(name);
    scratch = dir / "scratch";
    transcript = dir / "transcript.jsonl";
    if (exists()) {
        const auto text = readBytes(dir / "session.json");
        auto doc = text ? parseJson(*text) : std::nullopt;
        if (!doc) throw std::runtime_error("session.json of " + name + " is not JSON");
        local = *doc;
    }
    if (create && exists())
        throw OpError("refused", "op.refused.session_exists", "session " + name + " exists; its plan is fixed");
    if (need && !create && !exists()) throw OpError("io", "op.io.no_session", "session " + name + " does not exist");
}

bool Session::exists() const { return isFile(transcript); }

Anchors Session::anchors(const std::optional<fs::path>& bin) const {
    Anchors a = {{"{scratch}", scratch}, {"{sessions}", sessions}, {"{root}", root}, {"{repo}", repo()}, {"{home}", home()}};
    std::optional<fs::path> b = bin;
    if (!b && local["bin"].isString() && !local["bin"].asString().empty()) b = pathFromUtf8(local["bin"].asString());
    if (b && !b->empty()) a.insert(a.begin() + 1, {"{bin}", run::resolvePath(*b)});
    return a;
}

std::string Session::anchor(const std::string& value, const std::optional<fs::path>& bin) const {
    const std::string v = slashed(value);
    if (v == slashed(python())) return "{python}";
    for (const auto& [token, path] : anchors(bin)) {
        const std::string p = pathStr(path);
        if (v == p || startsWith(v, p + "/")) return token + v.substr(p.size());
    }
    return value;
}

std::string Session::expand(const std::string& value, const std::optional<fs::path>& bin,
                            const std::optional<fs::path>& scratchOverride) const {
    if (value == "{python}") return python();
    for (auto [token, path] : anchors(bin)) {
        if (token == "{scratch}" && scratchOverride) path = *scratchOverride;
        if (startsWith(value, token)) return pathStr(path) + value.substr(token.size());
    }
    return value;
}

std::vector<mg::Json> Session::records() const {
    const auto text = readBytes(transcript);
    if (!text) throw std::runtime_error("cannot read " + pathToUtf8(transcript));
    std::vector<mg::Json> recs;
    for (const auto& line : splitLinesText(*text)) {
        if (line.find_first_not_of(" \t\f\v") == std::string::npos) continue;
        auto rec = parseJson(line);
        if (!rec) throw std::runtime_error("a transcript line of " + name + " is not JSON");
        recs.push_back(*rec);
    }
    return recs;
}

void Session::append(const std::vector<mg::Json>& recs) {
    const std::vector<mg::Json> old = exists() ? records() : std::vector<mg::Json>{};
    long long seq = static_cast<long long>(old.size());
    std::string prev = kZero;
    if (!old.empty() && old.back()["sha256"].isString() && !old.back()["sha256"].asString().empty())
        prev = old.back()["sha256"].asString();
    std::string lines;
    for (const auto& r : recs) {
        mg::Json rec = r;
        rec["seq"] = mg::Json(static_cast<std::int64_t>(++seq));
        rec["prev_sha256"] = prev;
        rec.mutObject().erase("sha256");
        prev = sha256(canonical(rec));
        rec["sha256"] = prev;
        lines += canonical(rec) + "\n";
    }
    std::error_code ec;
    fs::create_directories(dir, ec);
    {
        std::ofstream f(transcript, std::ios::binary | std::ios::app);
        f << lines;
        if (!f) throw std::runtime_error("cannot append to " + pathToUtf8(transcript));
    }
    if (!writeBytes(dir / "chain-head.txt", prev)) throw std::runtime_error("cannot write chain-head.txt");
}

void Session::create(mg::Json header, const std::vector<mg::Json>& pending, const mg::Json& localDoc) {
    std::error_code ec;
    fs::create_directories(dir, ec);
    std::string doc = dumps(localDoc, Form::Pretty);  // json.dumps(local, indent=2, sort_keys=True): no final LF
    doc.pop_back();
    if (!writeText(dir / "session.json", doc)) throw std::runtime_error("cannot write session.json");
    local = localDoc;
    header["kind"] = "header";
    header["schema"] = kTranscriptSchema;
    header["session"] = name;
    header["wrapper_version"] = kWrapperVersion;
    header["operator_guide_sha256"] = fileSha(repo() / kGuide);
    header["skills"] = skillHashes();
    std::vector<mg::Json> recs = {header};
    recs.insert(recs.end(), pending.begin(), pending.end());
    append(recs);
}

}  // namespace mgevidence::op
