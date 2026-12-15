// Chore C39 (lead, 2026-12-07): `mg_ledger repath` and the repin matching shared by the frozen-spec checks (repath.h).
#include "repath.h"

#include "archive.h"
#include "clock.h"
#include "output.h"
#include "process.h"
#include "pyfmt.h"
#include "text.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <set>

namespace mgledger {

// The experiment registration (owner 2026-12-07: "dont touch the experiment regrestration"): the frozen entry hashes,
// the experiment entries they hash (scripts/experiments/freeze.py EXPERIMENTS), and the deviation logs whose rows
// register pre-run decisions. Tracked *frozen.json files and the paths they name are added per revision.
const std::vector<std::string> kRegistrationFixed = {
    "scripts/experiments/frozen.json",
    "scripts/experiments/multiplicity_registry.json",
    "docs/lab/round6/experiments-r6.md",
    "docs/lab/engineering/rounds/round6/claim-table-rules.md",
    "docs/lab/paper/v2/deviation-log.md",
    "docs/lab/paper/deviations.md",
};

namespace {

// Name parts that always mark a registration file, wherever it lives.
const char* const kRegistrationWords[] = {"frozen.json", "deviation-log", "deviations.md", "experiments-r6.md",
                                          "multiplicity_registry", "claim-table-rules"};

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

const std::string* strField(const Value& o, const char* k) {
    if (!o.isObject()) return nullptr;
    const Value* v = o.find(k);
    return v && v->isString() ? &v->text : nullptr;
}

std::vector<std::string> lsTree(const fs::path& repo, const std::string& rev) {
    ProcessResult r = runGit(repo, {"-c", "core.quotepath=false", "ls-tree", "-r", "--name-only", rev});
    std::vector<std::string> out;
    if (r.rc != 0) return out;
    size_t a = 0;
    while (a < r.out.size()) {
        size_t b = r.out.find('\n', a);
        if (b == std::string::npos) b = r.out.size();
        std::string line = r.out.substr(a, b - a);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) out.push_back(line);
        a = b + 1;
    }
    return out;
}

void collectStrings(const Value& v, std::vector<std::string>& out) {
    if (v.isString()) {
        out.push_back(v.text);
    } else if (v.isArray()) {
        for (const auto& x : v.arr) collectStrings(x, out);
    } else if (v.isObject()) {
        for (const auto& m : v.obj) {
            out.push_back(m.key);
            collectStrings(m.value, out);
        }
    }
}

}  // namespace

bool hasRepins(const Value& led) {
    const Value* r = led.isObject() ? led.find("path_repins") : nullptr;
    return r && r->isArray() && !r->arr.empty();
}

std::string repathRefusal(const std::string& s, const std::vector<std::string>& registration) {
    if (s.empty()) return "the path is empty";
    for (char c : s)
        if (c == '\n' || c == '\r' || c == '\t' || c == '\0') return "the path contains a control character";
    if (s.find('/') == std::string::npos) return "'" + s + "' is not a repository path (no '/')";
    const std::string ls = lower(s);
    for (const char* w : kRegistrationWords)
        if (ls.find(w) != std::string::npos)
            return "'" + s + "' names experiment registration (" + w + "); owner rule: the registration is never touched";
    for (const auto& p : registration) {
        const std::string lp = lower(p);
        if (ls == lp) return "'" + s + "' is the registration file " + p;
        if (ls.find(lp) != std::string::npos) return "'" + s + "' contains the registration file " + p;
        if (lp.find(ls) != std::string::npos)
            return "'" + s + "' is part of the registration file path " + p + " (the substitution would rewrite it)";
    }
    return "";
}

bool isRegistrationFile(const std::string& path, const std::vector<std::string>& registration) {
    const std::string lp = lower(path);
    for (const char* w : kRegistrationWords)
        if (lp.find(w) != std::string::npos) return true;
    for (const auto& p : registration)
        if (lp == lower(p)) return true;
    return false;
}

std::vector<std::string> repinProblems(const Value& led, const std::vector<std::string>& registration) {
    std::vector<std::string> out;
    const Value* r = led.isObject() ? led.find("path_repins") : nullptr;
    if (!r) return out;
    if (!r->isArray()) {
        out.push_back("path_repins: not a list");
        return out;
    }
    std::set<std::string> tos;
    for (size_t i = 0; i < r->arr.size(); ++i) {
        const Value& e = r->arr[i];
        const std::string at = "path_repins[" + std::to_string(i) + "]: ";
        const std::string *from = strField(e, "from"), *to = strField(e, "to"), *note = strField(e, "note"),
                          *utc = strField(e, "utc");
        if (!from || !to || !note || !utc || note->empty() || utc->empty()) {
            out.push_back(at + "needs non-empty string fields from, to, note and utc");
            continue;
        }
        if (*from == *to) out.push_back(at + "from equals to");
        for (const std::string* s : {from, to}) {
            std::string why = repathRefusal(*s, registration);
            if (!why.empty()) out.push_back(at + why);
        }
        if (!tos.insert(*to).second) out.push_back(at + "a second substitution to '" + *to + "'");
    }
    return out;
}

std::vector<PathRepin> recordedRepins(const Value& led, const std::vector<std::string>& registration) {
    std::vector<PathRepin> out;
    const Value* r = led.isObject() ? led.find("path_repins") : nullptr;
    if (!r || !r->isArray()) return out;
    std::set<std::pair<std::string, std::string>> seen;
    for (const Value& e : r->arr) {
        const std::string *from = strField(e, "from"), *to = strField(e, "to"), *note = strField(e, "note");
        if (!from || !to || !note || note->empty() || *from == *to) continue;
        if (!seen.insert({*from, *to}).second) continue;  // the same pair from two ledgers counts once
        if (!repathRefusal(*from, registration).empty() || !repathRefusal(*to, registration).empty()) continue;
        out.push_back({*from, *to});
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const PathRepin& a, const PathRepin& b) { return a.to.size() > b.to.size(); });
    return out;
}

bool isNameChar(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
}

size_t findBounded(const std::string& text, const std::string& needle, size_t from) {
    for (size_t p; (p = text.find(needle, from)) != std::string::npos; from = p + 1) {
        const size_t e = p + needle.size();
        if (e >= text.size() || !isNameChar(text[e])) return p;
    }
    return std::string::npos;
}

std::string reverseRepins(std::string text, const std::vector<PathRepin>& repins) {
    for (const auto& r : repins) {
        std::string out;
        size_t a = 0;
        for (size_t p; (p = findBounded(text, r.to, a)) != std::string::npos; a = p + r.to.size()) {
            out.append(text, a, p - a);
            out += r.from;
        }
        out.append(text, a, std::string::npos);
        text = std::move(out);
    }
    return text;
}

std::vector<std::optional<std::string>> blobBytes(const fs::path& repo, const std::vector<std::string>& specs) {
    std::vector<std::optional<std::string>> res(specs.size());
    if (specs.empty()) return res;
    std::string in;
    for (const auto& s : specs) in += s + "\n";
    ProcessResult r = runGit(repo, {"cat-file", "--batch"}, in);
    if (r.rc != 0) return res;
    const std::string& o = r.out;
    size_t pos = 0;
    for (size_t i = 0; i < specs.size() && pos < o.size(); ++i) {
        size_t nl = o.find('\n', pos);
        if (nl == std::string::npos) break;
        std::string header = o.substr(pos, nl - pos);
        pos = nl + 1;
        // "<id> <type> <size>" followed by <size> bytes and "\n", or "<spec> missing" / "<spec> ambiguous"
        size_t s2 = header.rfind(' ');
        size_t s1 = s2 == std::string::npos || s2 == 0 ? std::string::npos : header.rfind(' ', s2 - 1);
        if (s1 == std::string::npos) continue;
        const std::string type = header.substr(s1 + 1, s2 - s1 - 1), size = header.substr(s2 + 1);
        if (size.empty() || !std::all_of(size.begin(), size.end(), [](char c) { return c >= '0' && c <= '9'; }))
            continue;
        const size_t n = static_cast<size_t>(std::stoull(size));
        if (pos + n > o.size()) break;
        if (type == "blob") res[i] = o.substr(pos, n);
        pos += n + 1;
    }
    return res;
}

std::vector<std::string> registrationPaths(const fs::path& repo, const std::string& rev) {
    std::set<std::string> reg(kRegistrationFixed.begin(), kRegistrationFixed.end());
    const std::vector<std::string> tracked = lsTree(repo, rev);
    const std::set<std::string> trackedSet(tracked.begin(), tracked.end());
    std::vector<std::string> frozen;
    for (const auto& p : tracked)
        if (p.size() >= 11 && lower(p).compare(p.size() - 11, 11, "frozen.json") == 0) frozen.push_back(p);
    std::vector<std::string> specs;
    for (const auto& p : frozen) specs.push_back(rev + ":" + p);
    const auto blobs = blobBytes(repo, specs);
    for (size_t i = 0; i < frozen.size(); ++i) {
        reg.insert(frozen[i]);
        if (!blobs[i]) continue;
        Value doc;
        try {
            doc = parse(*blobs[i]);
        } catch (const std::exception&) {
            continue;  // an unreadable registration file still protects itself
        }
        std::vector<std::string> strs;
        collectStrings(doc, strs);
        for (const auto& s : strs) {
            // a value may carry a comment after the path ("docs/x.md (E17 rows ...)"): its first word counts too
            const std::string first = s.substr(0, s.find(' '));
            for (const std::string* c : {&s, &first})
                if (trackedSet.count(*c)) reg.insert(*c);
        }
    }
    return {reg.begin(), reg.end()};
}

std::vector<bool> repathAccepts(const fs::path& repo, const Value& led, const std::string& regRev,
                                const std::vector<RepathItem>& items) {
    std::vector<bool> ok(items.size(), false);
    if (items.empty() || !hasRepins(led)) return ok;
    const std::vector<std::string> reg = registrationPaths(repo, regRev);
    const std::vector<PathRepin> repins = recordedRepins(led, reg);
    if (repins.empty()) return ok;
    std::vector<std::string> specs;
    for (const auto& it : items) {
        specs.push_back(it.gatedSpec);
        specs.push_back(it.currentSpec);
    }
    const auto blobs = blobBytes(repo, specs);
    for (size_t i = 0; i < items.size(); ++i) {
        const auto &gated = blobs[2 * i], &cur = blobs[2 * i + 1];
        if (!gated || !cur || isRegistrationFile(items[i].path, reg)) continue;
        ok[i] = reverseRepins(*cur, repins) == *gated;
    }
    return ok;
}

namespace {

// ERE for `needle` followed by a non-name character or the line end (the reversal's boundary rule)
std::string boundedPattern(const std::string& needle) {
    std::string re;
    for (char c : needle) {
        if (std::string(".[]()*+?{}|^$\\").find(c) != std::string::npos) re.push_back('\\');
        re.push_back(c);
    }
    return re + "([^A-Za-z0-9_-]|$)";
}

// The first `<rev>:<path>` of a gated spec file (any passed feature's spec folder at its source_revision) holding
// `to` under the boundary rule; "" when none; nullopt when git could not answer (the caller refuses).
std::optional<std::string> toInGatedSpecs(const fs::path& root, const Value& led, const std::string& to) {
    std::map<std::string, std::vector<std::string>> specsByRev;
    // owner decision 97: an archived row still guards its gated spec folder, read through its full row at
    // archived_from (its spec_path); the registration path list is untouched
    const std::vector<Value> feats = resolvedFeatures(led, root);
    for (const Value& f : feats) {
        const std::string *st = strField(f, "state"), *rev = strField(f, "source_revision"),
                          *sp = strField(f, "spec_path");
        if (!st || *st != "pass" || !rev || rev->empty() || !sp || sp->empty() || pathFromUtf8(*sp).is_absolute())
            continue;
        if (!std::all_of(rev->begin(), rev->end(), [](char c) { return std::isxdigit(static_cast<unsigned char>(c)); }))
            continue;  // only commit ids reach the git command line
        specsByRev[*rev].push_back(*sp + "/");
    }
    {  // revisions not in this clone have no gated blobs here (the frozen checks report them as NO-REVISION)
        std::vector<std::string> revs;
        std::string in;
        for (const auto& kv : specsByRev) {
            revs.push_back(kv.first);
            in += kv.first + "^{commit}\n";
        }
        if (!revs.empty()) {
            ProcessResult r = runGit(root, {"cat-file", "--batch-check"}, in);
            if (r.rc != 0) return std::nullopt;
            size_t a = 0, i = 0;
            while (a < r.out.size() && i < revs.size()) {
                size_t b = r.out.find('\n', a);
                if (b == std::string::npos) b = r.out.size();
                const std::string line = r.out.substr(a, b - a);
                if (line.find(" commit ") == std::string::npos) specsByRev.erase(revs[i]);
                a = b + 1;
                ++i;
            }
        }
    }
    const std::string pattern = boundedPattern(to);
    // chunks of revisions with their own spec paths, kept well under the 8191-character Windows command line
    std::vector<std::pair<std::vector<std::string>, std::vector<std::string>>> chunks(1);
    size_t len = 0;
    for (const auto& [rev, sps] : specsByRev) {
        size_t add = rev.size() + 3;
        for (const auto& s : sps) add += s.size() + 3;
        if (len + add > 5000 && !chunks.back().first.empty()) {
            chunks.emplace_back();
            len = 0;
        }
        chunks.back().first.push_back(rev);
        for (const auto& s : sps) chunks.back().second.push_back(s);
        len += add;
    }
    for (const auto& [revs, sps] : chunks) {
        if (revs.empty()) continue;
        std::vector<std::string> args = {"-c", "core.quotepath=false", "grep", "-l", "-E", "-e", pattern};
        args.insert(args.end(), revs.begin(), revs.end());
        args.push_back("--");
        args.insert(args.end(), sps.begin(), sps.end());
        ProcessResult r = runGit(root, args);
        if (r.rc != 0 && r.rc != 1) return std::nullopt;
        size_t a = 0;
        while (a < r.out.size()) {
            size_t b = r.out.find('\n', a);
            if (b == std::string::npos) b = r.out.size();
            std::string line = r.out.substr(a, b - a);
            a = b + 1;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            for (const auto& rev : revs) {  // "<rev>:<path>"; the path must be one of that revision's spec folders
                if (line.compare(0, rev.size() + 1, rev + ":") != 0) continue;
                const std::string path = line.substr(rev.size() + 1);
                for (const auto& s : specsByRev[rev])
                    if (path.compare(0, s.size(), s) == 0) return line;
            }
        }
    }
    return std::string();
}

}  // namespace

int cmdRegistrationUnchanged(const Paths& P, const std::string& base, const std::string& head) {
    std::string baseSha, headSha;
    for (const auto& [ref, out] : {std::pair<const std::string*, std::string*>{&base, &baseSha}, {&head, &headSha}}) {
        ProcessResult r = runGit(P.root, {"rev-parse", "--verify", "--quiet", *ref + "^{commit}"});
        std::string s = r.out;
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
        if (r.rc != 0 || s.empty()) {
            std::fprintf(stderr, "mg_ledger: registration-unchanged: unknown revision %s\n", ref->c_str());
            return 2;
        }
        *out = s;
    }
    // the files registered at the base: each must be byte-identical (same blob, or absent at both) at the head
    const std::vector<std::string> reg = registrationPaths(P.root, baseSha);
    std::vector<std::string> specs;
    for (const auto& p : reg) {
        specs.push_back(baseSha + ":" + p);
        specs.push_back(headSha + ":" + p);
    }
    const auto blobs = blobBytes(P.root, specs);
    size_t bad = 0, present = 0;
    for (size_t i = 0; i < reg.size(); ++i) {
        const auto &b = blobs[2 * i], &h = blobs[2 * i + 1];
        if (b) ++present;
        if (b == h) continue;
        ++bad;
        printLine("REGISTRATION-CHANGED " + reg[i] + " (" + (!b ? "added" : !h ? "removed" : "changed") + " since " +
                  baseSha.substr(0, 10) + ")");
    }
    if (bad) {
        printLine("FAIL registration changed: " + std::to_string(bad) + " of " + std::to_string(reg.size()) +
                  " registration path(s) differ between " + baseSha.substr(0, 10) + " and " + headSha.substr(0, 10));
        return 1;
    }
    printLine("OK registration unchanged: " + std::to_string(present) + " registration file(s) byte-identical between " +
              baseSha.substr(0, 10) + " and " + headSha.substr(0, 10));
    return 0;
}

int cmdRepath(const Paths& P, const RepathArgs& a) {
    LoadedLedger L = loadLedger(P.ledger);
    const std::string note = u32ToWtf8(pyStrip(wtf8ToU32(a.note)));
    if (note.empty()) {
        printLine("REFUSED repath: --note must not be empty (give the dated owner decision and reason)");
        return 1;
    }
    if (a.from == a.to) {
        printLine("REFUSED repath: --from and --to are the same");
        return 1;
    }
    const std::vector<std::string> reg = registrationPaths(P.root, "HEAD");
    const std::pair<const char*, const std::string*> sides[] = {{"--from", &a.from}, {"--to", &a.to}};
    for (const auto& [flag, s] : sides) {
        std::string why = repathRefusal(*s, reg);
        if (!why.empty()) {
            printLine(std::string("REFUSED repath ") + flag + ": " + why);
            return 1;
        }
    }
    if (!L.doc.isObject()) throw PythonError("AttributeError: the ledger is not an object");
    Value* list = L.doc.find("path_repins");
    if (list && !list->isArray()) {
        printLine("REFUSED repath: the ledger's path_repins is not a list");
        return 1;
    }
    if (list)
        for (const Value& e : list->arr) {
            const std::string *from = strField(e, "from"), *to = strField(e, "to");
            if (from && to && *from == a.from && *to == a.to) {
                printLine("repath " + a.from + " -> " + a.to + ": already recorded, ledger unchanged");
                return 0;
            }
            if (to && *to == a.to) {
                printLine("REFUSED repath: '" + a.to + "' is already the target of '" + (from ? *from : "?") +
                          "' (a reversal would be ambiguous)");
                return 1;
            }
        }
    // the reversal must be unambiguous: NEW may not already stand in any gated spec file at its gated revision
    const std::optional<std::string> hit = toInGatedSpecs(P.root, L.doc, a.to);
    if (!hit) {
        printLine("REFUSED repath: cannot search the gated spec files (git grep failed)");
        return 1;
    }
    if (!hit->empty()) {
        printLine("REFUSED repath --to: '" + a.to + "' already occurs in the gated spec file " + *hit +
                  " (the reversal would be ambiguous)");
        return 1;
    }
    Value e;
    e.kind = Value::Kind::Object;
    e.set("from", Value::str(a.from));
    e.set("to", Value::str(a.to));
    e.set("note", Value::str(note));
    e.set("utc", Value::str(nowIso()));
    if (!list) {
        Value arr;
        arr.kind = Value::Kind::Array;
        L.doc.set("path_repins", std::move(arr));
        list = L.doc.find("path_repins");
    }
    list->arr.push_back(std::move(e));
    saveLedger(P.ledger, L.doc, L.crlf, nowIso());
    printLine("repath recorded: " + a.from + " -> " + a.to + " (" + std::to_string(list->arr.size()) +
              " substitution(s) in path_repins)");
    return 0;
}

}  // namespace mgledger
