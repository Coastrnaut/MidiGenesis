// MG-970: see hb_evidence.h.
#include "hb_evidence.h"

#include "files.h"

#include <cstdio>
#include <system_error>

namespace hb {

std::optional<std::string> option(int argc, char** argv, const std::string& name) {
    const std::string eq = name + "=";
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == name && i + 1 < argc) return std::string(argv[i + 1]);
        if (a.compare(0, eq.size(), eq) == 0) return a.substr(eq.size());
    }
    return std::nullopt;
}

bool flag(int argc, char** argv, const std::string& name) {
    for (int i = 1; i < argc; ++i)
        if (name == argv[i]) return true;
    return false;
}

Bins parseBins(int argc, char** argv) {
    Bins b;
    auto take = [&](const char* name, fs::path& into, bool required) {
        auto v = option(argc, argv, name);
        if (v) {
            into = fs::path(*v);
        } else if (required && b.error.empty()) {
            b.error = std::string("missing option ") + name;
        }
    };
    take("--midigenesis", b.midigenesis, false);
    take("--studio-core", b.studioCore, false);
    take("--mg-evidence", b.mgEvidence, true);
    take("--python", b.python, false);
    take("--source", b.source, true);
    return b;
}

std::string EvidenceRun::str(const std::string& key) const {
    if (!hasDoc) return std::string();
    return text(doc.find(key));
}

std::string tail(const std::string& s, std::size_t n) { return s.size() <= n ? s : s.substr(s.size() - n); }

std::string EvidenceRun::brief() const {
    return "exit " + std::to_string(r.exitCode) + (r.timedOut ? " (timed out)" : "") + " stdout [" + tail(r.out, 300) +
           "] stderr [" + tail(r.err, 300) + "]";
}

std::vector<std::string> evidenceCommand(const Bins& bins, std::vector<std::string> args, const fs::path& root) {
    const bool runAll = !args.empty() && args[0] == "run-all";
    if (!root.empty()) {
        args.push_back("--root");
        args.push_back(root.string());
    }
    if (runAll) {
        args.push_back("--python");
        args.push_back(bins.python.string());
        args.push_back("--runner");
        args.push_back((bins.source / "scripts" / "experiments" / "run_experiment.py").string());
    }
    args.insert(args.begin(), bins.mgEvidence.string());
    return args;
}

EvidenceRun runJson(const mgh::RunSpec& spec) {
    EvidenceRun e;
    e.r = mgh::run(spec);
    const auto first = e.r.out.find_first_not_of(" \t\r\n");
    if (first != std::string::npos) {
        try {
            e.doc = mgh::parseJson(e.r.out);
            e.hasDoc = true;
        } catch (const std::exception&) {
            e.hasDoc = false;
        }
    }
    return e;
}

EvidenceRun runEvidence(const Bins& bins, std::vector<std::string> args, const fs::path& root, const fs::path& cwd,
                        double timeoutSeconds) {
    auto cmd = evidenceCommand(bins, std::move(args), root);
    mgh::RunSpec spec;
    spec.program = cmd.front();
    spec.args.assign(cmd.begin() + 1, cmd.end());
    spec.workingDir = cwd.string();
    spec.timeoutSeconds = timeoutSeconds;
    return runJson(spec);
}

std::string readText(const fs::path& p) {
    try {
        return mgh::readBytes(p);
    } catch (const std::exception&) {
        return std::string();
    }
}

std::optional<std::string> contentRoot(const fs::path& runFolder) {
    const fs::path m = runFolder / "bundle-manifest.json";
    std::error_code ec;
    if (!fs::is_regular_file(m, ec)) return std::nullopt;
    try {
        const auto doc = mgh::parseJson(mgh::readBytes(m));
        const auto* v = doc.find("content_root");
        if (!v || v->kind != mgh::JsonValue::Kind::String) return std::nullopt;
        return v->text;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

const mgh::JsonValue* member(const mgh::JsonValue& v, const std::string& key) { return v.find(key); }

std::string text(const mgh::JsonValue* v) {
    if (!v) return std::string();
    switch (v->kind) {
        case mgh::JsonValue::Kind::String:
        case mgh::JsonValue::Kind::Number:
            return v->text;
        case mgh::JsonValue::Kind::Bool:
            return v->boolean ? "true" : "false";
        case mgh::JsonValue::Kind::Null:
            return std::string();
        default:
            return mgh::canonical(*v);
    }
}

std::vector<std::string> strings(const mgh::JsonValue* v) {
    std::vector<std::string> out;
    if (!v || v->kind != mgh::JsonValue::Kind::Array) return out;
    for (const auto& i : v->items)
        if (i.kind == mgh::JsonValue::Kind::String) out.push_back(i.text);
    return out;
}

mgh::JsonValue jstring(const std::string& s) {
    mgh::JsonValue v;
    v.kind = mgh::JsonValue::Kind::String;
    v.text = s;
    return v;
}

mgh::JsonValue jnumber(const std::string& spelling) {
    mgh::JsonValue v;
    v.kind = mgh::JsonValue::Kind::Number;
    v.text = spelling;
    return v;
}

mgh::JsonValue jarray(const std::vector<std::string>& items) {
    mgh::JsonValue v;
    v.kind = mgh::JsonValue::Kind::Array;
    for (const auto& s : items) v.items.push_back(jstring(s));
    return v;
}

mgh::JsonValue jobject() {
    mgh::JsonValue v;
    v.kind = mgh::JsonValue::Kind::Object;
    return v;
}

namespace {

std::string pyString(const std::string& s, bool ascii) {
    std::string o = "\"";
    for (std::size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        switch (c) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            case '\b': o += "\\b"; break;
            case '\f': o += "\\f"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\u%04x", c);
                    o += buf;
                } else if (c < 0x80 || !ascii) {
                    o += static_cast<char>(c);
                } else {
                    // UTF-8 sequence -> \uXXXX (surrogate pairs above the BMP), as ensure_ascii does.
                    unsigned cp = 0;
                    int extra = 0;
                    if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; extra = 1; }
                    else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; extra = 2; }
                    else { cp = c & 0x07; extra = 3; }
                    for (int k = 0; k < extra && i + 1 < s.size(); ++k) {
                        ++i;
                        cp = (cp << 6) | (static_cast<unsigned char>(s[i]) & 0x3F);
                    }
                    char buf[16];
                    if (cp >= 0x10000) {
                        cp -= 0x10000;
                        std::snprintf(buf, sizeof buf, "\\u%04x\\u%04x", 0xD800 + (cp >> 10), 0xDC00 + (cp & 0x3FF));
                    } else {
                        std::snprintf(buf, sizeof buf, "\\u%04x", cp);
                    }
                    o += buf;
                }
        }
    }
    return o + "\"";
}

void dumpTo(const mgh::JsonValue& v, int depth, std::string& o, bool ascii) {
    const std::string pad(static_cast<std::size_t>(depth + 1) * 2, ' ');
    const std::string end(static_cast<std::size_t>(depth) * 2, ' ');
    switch (v.kind) {
        case mgh::JsonValue::Kind::Null: o += "null"; break;
        case mgh::JsonValue::Kind::Bool: o += v.boolean ? "true" : "false"; break;
        case mgh::JsonValue::Kind::Number: o += v.text; break;
        case mgh::JsonValue::Kind::String: o += pyString(v.text, ascii); break;
        case mgh::JsonValue::Kind::Array:
            if (v.items.empty()) {
                o += "[]";
                break;
            }
            o += "[\n";
            for (std::size_t i = 0; i < v.items.size(); ++i) {
                o += pad;
                dumpTo(v.items[i], depth + 1, o, ascii);
                o += i + 1 < v.items.size() ? ",\n" : "\n";
            }
            o += end + "]";
            break;
        case mgh::JsonValue::Kind::Object: {
            if (v.members.empty()) {
                o += "{}";
                break;
            }
            o += "{\n";
            std::size_t i = 0;
            for (const auto& [k, m] : v.members) {
                o += pad + pyString(k, ascii) + ": ";
                dumpTo(m, depth + 1, o, ascii);
                o += ++i < v.members.size() ? ",\n" : "\n";
            }
            o += end + "}";
            break;
        }
    }
}

}  // namespace

std::string pyDumps(const mgh::JsonValue& v, bool ensureAscii) {
    std::string o;
    dumpTo(v, 0, o, ensureAscii);
    return o;
}

std::map<std::string, std::string> byId(const mgh::JsonValue& doc, const std::string& field) {
    std::map<std::string, std::string> m;
    const auto* es = doc.find("entries");
    if (!es || es->kind != mgh::JsonValue::Kind::Array) return m;
    for (const auto& e : es->items) m[text(e.find("id"))] = text(e.find(field));
    return m;
}

std::string show(const std::map<std::string, std::string>& m) {
    std::string s = "{";
    for (const auto& [k, v] : m) s += (s.size() > 1 ? ", " : "") + k + ": " + v;
    return s + "}";
}

std::map<std::string, std::string> snapshot(const fs::path& folder) {
    std::map<std::string, std::string> m;
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return m;
    for (auto it = fs::recursive_directory_iterator(folder, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
        if (it->is_regular_file(ec)) m[fs::relative(it->path(), folder, ec).generic_string()] = readText(it->path());
    }
    return m;
}

std::map<std::string, std::string> digest(const fs::path& folder) {
    auto m = snapshot(folder);
    for (auto& [k, v] : m) v = mgh::sha256Hex(v);
    return m;
}

}  // namespace hb
