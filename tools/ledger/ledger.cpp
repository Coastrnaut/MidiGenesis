// Ledger library (MG-837). See ledger.h. Every rule follows scripts/ledger.py; comments name the function.
#include "ledger.h"
#include "mgid.h"

#include "pyfmt.h"
#include "sha256.h"
#include "text.h"

#include "midigenesis/core/platform.h"
#include "midigenesis/core/checked_replace.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <set>
#include <system_error>
#include <thread>

namespace mgledger {

fs::path pathFromUtf8(const std::string& s) {
    return fs::path(std::u8string(s.begin(), s.end()));
}

std::string pathToUtf8(const fs::path& p) {
    std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}

namespace {

std::optional<std::string> env(const char* name) {
    const char* v = std::getenv(name);  // NOLINT(concurrency-mt-unsafe): read once at start
    if (!v) return std::nullopt;
    return std::string(v);
}

long long toLL(const Value& v) {
    if (v.kind == Value::Kind::Bool) return v.b ? 1 : 0;
    long long x = std::strtoll(v.text.c_str(), nullptr, 10);
    return x;
}

bool isIntLike(const Value& v) {
    return v.kind == Value::Kind::Int || v.kind == Value::Kind::Bool;  // isinstance(x, int): bool is an int
}

// Python str.splitlines boundaries after universal newlines: \n \v \f \x1c \x1d \x1e U+0085 U+2028 U+2029
std::vector<std::string> splitLines(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    size_t i = 0;
    auto flush = [&] {
        out.push_back(cur);
        cur.clear();
    };
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c == '\n' || c == 0x0B || c == 0x0C || c == 0x1C || c == 0x1D || c == 0x1E) {
            flush();
            ++i;
            continue;
        }
        if (c == 0xC2 && i + 1 < s.size() && static_cast<unsigned char>(s[i + 1]) == 0x85) {
            flush();
            i += 2;
            continue;
        }
        if (c == 0xE2 && i + 2 < s.size() && static_cast<unsigned char>(s[i + 1]) == 0x80 &&
            (static_cast<unsigned char>(s[i + 2]) == 0xA8 || static_cast<unsigned char>(s[i + 2]) == 0xA9)) {
            flush();
            i += 3;
            continue;
        }
        cur.push_back(s[i]);
        ++i;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::string stripUtf8(const std::string& s) {
    return u32ToWtf8(pyStrip(wtf8ToU32(s)));
}

bool startsWith(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && s.compare(0, p.size(), p) == 0;
}

bool isLowerSlugChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
}

const std::string kDash = "\xE2\x80\x94";  // U+2014 EM DASH

}  // namespace

std::optional<Paths> resolvePaths(const std::optional<fs::path>& rootOpt) {
    std::error_code ec;
    fs::path root;
    if (rootOpt) {
        root = fs::absolute(*rootOpt, ec);
    } else {
        fs::path cur = fs::current_path(ec);
        for (;;) {
            if (fs::exists(cur / ".git", ec)) {
                root = cur;
                break;
            }
            fs::path parent = cur.parent_path();
            if (parent.empty() || parent == cur) return std::nullopt;
            cur = parent;
        }
    }
    fs::path canon = fs::weakly_canonical(root, ec);
    if (!ec) root = canon;
    Paths p;
    p.root = root;
    auto l = env("MG_LEDGER_PATH");
    p.ledger = l ? pathFromUtf8(*l) : root / ".autonomy" / "ledger.json";
    auto s = env("MG_PLAN_PATH");
    p.spec = s ? pathFromUtf8(*s) : root / "docs" / "lab" / "engineering" / "autocreator.md";
    auto m = env("MG_ID_MAP_PATH");
    p.idMap = (m && !m->empty()) ? pathFromUtf8(*m)
                                 : root / "docs" / "lab" / "engineering" / "rounds" / "round6" / "id-map.json";
    return p;
}

// MG-1001 (R8F01-AC05): the SHA-256 of the bytes each ledger path had when it was last loaded or saved, so a save
// refuses a ledger another writer changed in between (stale concurrent allocation).
static std::map<std::string, std::string>& loadedLedgerHashes() {
    static std::map<std::string, std::string> m;
    return m;
}

static std::string ledgerKey(const fs::path& p) {
    std::error_code ec;
    const fs::path a = fs::weakly_canonical(fs::absolute(p, ec), ec);
    return pathToUtf8(a.empty() ? p : a);
}

// MG-4880: the old ledger a save set aside (`<ledger>.<pid>-<n>.old`, see writeLedgerFile), if one lies beside it.
std::optional<fs::path> setAsideLedger(const fs::path& ledger) {
    std::error_code ec;
    const std::string stem = pathToUtf8(ledger.filename()) + ".";
    for (fs::directory_iterator it(fs::absolute(ledger, ec).parent_path(), ec), end; !ec && it != end; it.increment(ec)) {
        const std::string n = pathToUtf8(it->path().filename());
        if (n.size() > stem.size() + 4 && n.rfind(stem, 0) == 0 && n.compare(n.size() - 4, 4, ".old") == 0) return it->path();
    }
    return std::nullopt;
}

LoadedLedger loadLedger(const fs::path& p) {
    auto bytes = readFileBytes(p);
    // MG-4880: a save in progress leaves the name empty for a moment: read again for about two seconds. A ledger that is
    // still missing beside a set-aside one is a stopped save, never an empty or new ledger.
    for (int tries = 0; !bytes && tries < 40 && setAsideLedger(p); ++tries) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        bytes = readFileBytes(p);
    }
    if (!bytes) {
        if (const auto old = setAsideLedger(p))
            throw PythonError("a save was stopped; the ledger is kept as " + pathToUtf8(*old) + "; to put it back, rename that file to " +
                              pathToUtf8(p) + " (no other run may be saving); nothing read");
        throw PythonError("FileNotFoundError: " + pathToUtf8(p));
    }
    loadedLedgerHashes()[ledgerKey(p)] = sha256Hex(*bytes);
    if (!decodeUtf8Strict(*bytes)) throw PythonError("UnicodeDecodeError: ledger is not UTF-8");
    LoadedLedger out;
    size_t nl = bytes->find('\n');
    out.crlf = nl != std::string::npos && nl > 0 && (*bytes)[nl - 1] == '\r';
    try {
        out.doc = parse(*bytes);
    } catch (const ParseError& e) {
        throw PythonError(std::string("JSONDecodeError: ") + e.what());
    }
    return out;
}

std::string serializeLedger(const Value& doc, bool crlf) {
    std::string s = dumpIndent2(doc) + "\n";
    if (!crlf) return s;
    std::string out;
    out.reserve(s.size() + s.size() / 16);
    for (char c : s) {
        if (c == '\n') out += "\r\n";
        else out.push_back(c);
    }
    return out;
}

std::optional<std::string> readIfPresent(const fs::path& p) {
    for (int tries = 0;; ++tries) {
        std::error_code ec;
        if (!fs::exists(p, ec) && !ec) return std::nullopt;
        if (auto bytes = readFileBytes(p)) return bytes;
        if (tries == 40) throw PythonError("OSError: cannot read " + pathToUtf8(p));
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

namespace {

std::string lowerAscii(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

bool isSha256Hex(const std::string& s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

// MG-1001 (R8F01-AC05): refuse the save when the ledger on disk is not the one this writer planned against: the
// SHA-256 named in MG_LEDGER_EXPECT_SHA256 (the hash a worktree planned an allocation or record from), or the bytes
// this process loaded. MG_LEDGER_TEST_RACE_FROM (tests only, testSwitch) copies a file over the ledger first, standing in
// for another writer that does not take the lock: before the first check, or, with MG_LEDGER_TEST_FAULT=late-race,
// before the last one; with MG_LEDGER_TEST_FAULT=after-check-race (MG-4880), right after the last check, in saveLedger.
// Nothing is written on a refusal.
void plantRace(const fs::path& ledger, bool last) {
    const std::string race = testSwitch("MG_LEDGER_TEST_RACE_FROM", ledger);
    const std::string fault = testSwitch("MG_LEDGER_TEST_FAULT", ledger);
    if (!race.empty() && fault != "after-check-race" && (fault == "late-race") == last) {
        auto b = readFileBytes(pathFromUtf8(race));
        if (!b || !writeFileBytes(ledger, *b)) throw PythonError("OSError: MG_LEDGER_TEST_RACE_FROM copy failed");
    }
}

// `file`: the file to hash (MG-4880: the set-aside old ledger; empty = no ledger was there); `ledger`: its name.
void refuseStale(const fs::path& file, const fs::path& ledger) {
    const auto onDisk = file.empty() ? std::nullopt : readIfPresent(file);
    const std::string found = onDisk ? sha256Hex(*onDisk) : std::string("absent");
    if (const char* want = std::getenv("MG_LEDGER_EXPECT_SHA256"); want && *want) {
        const std::string w = lowerAscii(want);
        if (!isSha256Hex(w)) throw PythonError("stale ledger: MG_LEDGER_EXPECT_SHA256 is not a SHA-256");
        if (w != found) throw PythonError("stale ledger: expected " + w + ", found " + found + "; reload and retry");
    }
    const auto it = loadedLedgerHashes().find(ledgerKey(ledger));
    if (it != loadedLedgerHashes().end() && it->second != found)
        throw PythonError("stale ledger: expected " + it->second + ", found " + found + "; reload and retry");
}

// MG-4880: a set-aside old ledger left by a stopped save (`<ledger>.<pid>-<n>.old`) is never repaired silently.
void refuseLeftover(const fs::path& ledger) {
    if (const auto old = setAsideLedger(ledger))
        throw PythonError("a stopped save left the old ledger as " + pathToUtf8(*old) +
                          "; compare it with the ledger, keep the right one under the ledger's name and remove the other; nothing written");
}

}  // namespace

void saveLedger(const fs::path& ledger, Value& doc, bool crlf, const std::string& now) {
    holdLedgerLock(ledger);
    refuseLeftover(ledger);
    plantRace(ledger, false);
    refuseStale(ledger, ledger);
    doc.set("updated_utc", Value::str(now));
    const std::string bytes = serializeLedger(doc, crlf);
    plantRace(ledger, true);
    writeLedgerFile(ledger, bytes, [&ledger](const fs::path& current) {
        refuseStale(current, ledger);
        const std::string fault = testSwitch("MG_LEDGER_TEST_FAULT", ledger);
        if (fault == "ledger-save") throw PythonError("OSError: cannot write " + pathToUtf8(ledger) + ": planted failure");
        if (fault == "stop-after-set-aside") std::_Exit(3);  // tests only: the save dies between its two steps
        if (fault == "after-check-race") {  // tests only: another writer puts its ledger in place right after the check
            const auto b = readFileBytes(pathFromUtf8(testSwitch("MG_LEDGER_TEST_RACE_FROM", ledger)));
            if (!b || !writeFileBytes(ledger, *b)) throw PythonError("OSError: MG_LEDGER_TEST_RACE_FROM copy failed");
        }
    });
    loadedLedgerHashes()[ledgerKey(ledger)] = sha256Hex(bytes);
}

std::string testSwitch(const char* name, const fs::path& target) {
    const std::optional<std::string> v = env(name);
    if (!v || v->empty()) return {};
    std::error_code ec;
    if (!fs::is_regular_file(fs::absolute(target, ec).parent_path() / "mg_ledger_test_copy", ec))
        throw PythonError(std::string(name) + " is a test switch and " + pathToUtf8(target) +
                          " is not a test copy (no mg_ledger_test_copy file beside it); unset it; nothing written");
    return *v;
}

void holdLedgerLock(const fs::path& ledger) {
    for (const char* name : {"MG_LEDGER_TEST_RACE_FROM", "MG_LEDGER_TEST_FAULT"}) (void)testSwitch(name, ledger);
    static std::map<std::string, std::unique_ptr<mg::platform::NamedProcessLock>> locks;
    const std::string key = ledgerKey(ledger);
    auto& lock = locks[key];
    if (!lock) lock = std::make_unique<mg::platform::NamedProcessLock>("mg-ledger-" + sha256Hex(key).substr(0, 32));
    if (testSwitch("MG_LEDGER_TEST_FAULT", ledger) != "no-lock" && lock->acquire(false)) return;
    // Not created at all: no other run holds it, so waiting would not help.
    if (testSwitch("MG_LEDGER_TEST_FAULT", ledger) == "no-lock" || lock->createFailed())
        throw PythonError("the system could not create the lock of " + pathToUtf8(ledger) +
                          " (no other run is holding it); nothing written");
    std::fprintf(stderr, "mg_ledger: another run is writing %s; waiting for it\n", pathToUtf8(ledger).c_str());
    const auto end = std::chrono::steady_clock::now() + std::chrono::minutes(10);
    while (!lock->acquire(false)) {
        if (lock->createFailed())
            throw PythonError("the system could not create the lock of " + pathToUtf8(ledger) + "; nothing written");
        if (std::chrono::steady_clock::now() > end)
            throw PythonError("the lock of " + pathToUtf8(ledger) +
                              " could not be taken within 10 minutes (another run still holds it); nothing written");
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

void writeFileAtomic(const fs::path& p, std::string_view bytes, const std::function<void()>& beforeReplace) {
    static unsigned counter = 0;
    fs::path tmp = p;
    tmp += "." + std::to_string(mg::platform::currentProcessId()) + "-" + std::to_string(++counter) + ".tmp";
    std::error_code ec;
    if (!writeFileBytes(tmp, bytes)) {
        fs::remove(tmp, ec);
        throw PythonError("OSError: cannot write " + pathToUtf8(tmp));
    }
    // Windows refuses the replace while another program has the file open, for example one that is reading it: try again
    // for about two seconds. That program may have changed the file, so recheck once open writers have closed.
    for (int tries = 0;; ++tries) {
        const mg::Status s = [&] {
            try {
                return mg::platform::checkedReplace(tmp, p, beforeReplace);
            } catch (...) {
                fs::remove(tmp, ec);
                throw;
            }
        }();
        if (s.ok()) return;
        if (s.error().code == "io.folder_flush") {  // replaced: the new file is in place, only its durability is not sure
            std::fprintf(stderr, "mg_ledger: %s: %s\n", pathToUtf8(p).c_str(), s.error().message.c_str());
            return;
        }
        if (s.error().code != "io.rename" || tries == 40) {
            fs::remove(tmp, ec);
            throw PythonError("OSError: cannot replace " + pathToUtf8(p) + ": " + s.error().message);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

void writeLedgerFile(const fs::path& p, std::string_view bytes, const std::function<void(const fs::path&)>& check) {
    static unsigned counter = 0;
    fs::path tmp = p;
    tmp += "." + std::to_string(mg::platform::currentProcessId()) + "-" + std::to_string(++counter) + ".tmp";
    std::error_code ec;
    if (!writeFileBytes(tmp, bytes)) {
        fs::remove(tmp, ec);
        throw PythonError("OSError: cannot write " + pathToUtf8(tmp));
    }
    for (int tries = 0;; ++tries) {
        const mg::Status s = [&] {
            try {
                return mg::platform::checkedPlace(tmp, p, check);
            } catch (...) {
                fs::remove(tmp, ec);
                throw;
            }
        }();
        if (s.ok()) return;
        if (s.error().code == "io.folder_flush") {  // in place, only its durability is not sure
            std::fprintf(stderr, "mg_ledger: %s: %s\n", pathToUtf8(p).c_str(), s.error().message.c_str());
            return;
        }
        if (s.error().code == "io.changed") {
            fs::remove(tmp, ec);
            throw PythonError("stale ledger: the ledger changed during the save; " + s.error().message + "; reload and retry");
        }
        if (s.error().code != "io.rename" || tries == 40) {
            fs::remove(tmp, ec);
            throw PythonError("OSError: cannot replace " + pathToUtf8(p) + ": " + s.error().message);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

std::string pyPathStr(const std::string& s) {
    const char sep = static_cast<char>(fs::path::preferred_separator);
    std::string in = s;
    for (char& c : in)
        if (c == '/' || c == '\\') c = (c == '\\' && sep == '/') ? c : sep;
    // split, drop "." and empty components (keeping a leading separator pair for UNC names)
    std::string lead;
    size_t i = 0;
    if (in.size() >= 2 && in[0] == sep && in[1] == sep && sep != '/') {
        lead = std::string(2, sep);
        i = 2;
    } else if (!in.empty() && in[0] == sep) {
        lead = std::string(1, sep);
        i = 1;
    }
    std::vector<std::string> parts;
    std::string cur;
    for (; i <= in.size(); ++i) {
        if (i == in.size() || in[i] == sep) {
            if (!cur.empty() && cur != ".") parts.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(in[i]);
        }
    }
    std::string out = lead;
    for (size_t k = 0; k < parts.size(); ++k) {
        if (k) out.push_back(sep);
        out += parts[k];
        // a drive "C:" keeps its root separator
        if (k == 0 && lead.empty() && parts[k].size() == 2 && parts[k][1] == ':' && sep != '/' && s.size() > 2 &&
            (s[2] == '/' || s[2] == '\\') && parts.size() == 1)
            out.push_back(sep);
    }
    if (out.empty()) out = ".";
    return out;
}

// --- parse_spec -------------------------------------------------------------------------------------------------

fs::path backlogPlanFile(const Paths& paths) {
    const fs::path lab = paths.root / "docs" / "lab" / "engineering";
    const bool activeDefault = paths.spec.lexically_normal() == (lab / "autocreator.md").lexically_normal();
    return activeDefault ? lab / "backlog" / "plan.md" : paths.spec;
}

std::string planIdsWithoutRecord(const Value& doc, const std::vector<PlanFeature>& plan, const Paths& paths) {
    const Value* feats = doc.find("features");
    if (!feats || !feats->isArray()) return {};
    long long first = mgid::kFourDigitPlanLast + 1;
    bool backlog = false;  // an older ledger whose plan entries are still to be appended is no problem
    if (const Value* b = doc.find("backlog"); b && b->isObject()) {
        backlog = true;
        if (const Value* fi = b->find("first_id"); fi && fi->isString())
            if (const auto n = mgid::number(fi->text)) first = *n;
    }
    std::set<std::string> have;
    for (const Value& f : feats->arr) {
        const Value* id = f.isObject() ? f.find("id") : nullptr;
        if (!id || !id->isString()) continue;
        have.insert(id->text);
        if (const auto n = mgid::number(id->text); n && *n >= first) backlog = true;
    }
    if (!backlog) return {};
    std::vector<long long> missing;
    for (const auto& e : plan)
        if (const auto n = mgid::number(e.id); n && *n >= first && !have.count(e.id)) missing.push_back(*n);
    if (missing.empty()) return {};
    std::string ids;  // runs of ids as FIRST..LAST
    for (size_t i = 0; i < missing.size();) {
        size_t j = i;
        while (j + 1 < missing.size() && missing[j + 1] == missing[j] + 1) ++j;
        ids += (ids.empty() ? "" : ", ") + mgid::format(missing[i]) + (j > i ? ".." + mgid::format(missing[j]) : "");
        i = j + 1;
    }
    return "plan ids without a ledger record: " + ids + " (" + std::to_string(missing.size()) +
           "; an allocate run stopped between the plan and the ledger, or a merge dropped the records); repair: (1) run "
           "mg_ledger validate again; (2) if it stays, look for a commit that has the records (git log --all --oneline -S " +
           mgid::format(missing.front()) + " -- .autonomy/ledger.json) and restore them from it; (3) only when no commit has "
           "them, delete these entries (each heading with its **Dependency:** line) from " +
           pathToUtf8(backlogPlanFile(paths)) + " and allocate them again";
}

void settlePlanAndLedger(const Paths& paths, LoadedLedger& loaded) {
    if (planIdsWithoutRecord(loaded.doc, parseSpec(paths), paths).empty()) return;
    holdLedgerLock(paths.ledger);
    loaded = loadLedger(paths.ledger);
}

std::vector<PlanFeature> parseSpec(const Paths& paths) {
    const fs::path archive = paths.root / "docs" / "lab" / "engineering" / "rounds" / "archive";
    std::vector<std::pair<fs::path, bool>> docs = {  // (path, required)
        {archive / "autocreator-round1.md", true}, {archive / "autocreator-round2.md", true},
        {archive / "autocreator-round3.md", false}, {archive / "autocreator-round4.md", false},
        {archive / "autocreator-round5.md", false}, {paths.spec, true}};
    // Round 8 allocation 2026-12-09 (lead brief, owner "Keep all 102"): MG-1000 and up live in round8-plan.md, read
    // after the active plan when that plan is the default autocreator.md (an MG_PLAN_PATH plan is read alone, as before).
    const fs::path activeDefault = paths.root / "docs" / "lab" / "engineering" / "autocreator.md";
    if (paths.spec.lexically_normal() == activeDefault.lexically_normal()) {
        docs.push_back({paths.root / "docs" / "lab" / "engineering" / "rounds" / "round8" / "round8-plan.md", false});
        // CR-19 (living backlog): entries allocated after the four-digit plan (`mg_ledger allocate --apply`)
        docs.push_back({backlogPlanFile(paths), false});
    }
    const fs::path replaced = paths.backlogPlanText ? backlogPlanFile(paths) : fs::path();
    std::string text;
    bool first = true;
    for (const auto& [p, required] : docs) {
        std::error_code ec;
        const bool given = paths.backlogPlanText && p == replaced;
        if (!given && !required && !fs::is_regular_file(p, ec)) continue;
        auto bytes = given ? paths.backlogPlanText : readFileBytes(p);
        if (!bytes || fs::is_directory(p, ec)) throw PythonError("FileNotFoundError: " + pathToUtf8(p));
        if (!decodeUtf8Strict(*bytes)) throw PythonError("UnicodeDecodeError: " + pathToUtf8(p));
        if (!first) text.push_back('\n');
        first = false;
        text += universalNewlines(*bytes);
    }
    std::vector<PlanFeature> feats;
    const std::string phase = "### Phase " + kDash + " ";
    const std::string head = "#### MG-";
    const std::string dep = "**Dependency:** ";
    const std::string slug = ". **Spec slug:** ";
    const std::string scope = ". **Scope:** ";
    const std::string accept = " **Acceptance:** ";
    std::optional<std::string> curPhase;
    for (const std::string& line : splitLines(text)) {
        if (startsWith(line, phase) && line.size() > phase.size()) {
            curPhase = stripUtf8(line.substr(phase.size()));
            continue;
        }
        if (startsWith(line, head)) {
            // ^#### (MG-(?:\d{3}|[1-9]\d{3})) — (.+)$ (four-digit chore 2026-12-09: canonical ids only, mgid.h; a
            // three-digit heading parses exactly as before)
            size_t i = head.size();
            if (const size_t nd = mgid::digitsAt(line, i)) {
                std::string rest = line.substr(i + nd);
                std::string sep = " " + kDash + " ";
                if (startsWith(rest, sep) && rest.size() > sep.size()) {
                    PlanFeature f;
                    f.id = line.substr(5, 3 + nd);
                    f.name = stripUtf8(rest.substr(sep.size()));
                    f.phase = curPhase;
                    feats.push_back(f);
                    continue;
                }
            }
        }
        if (startsWith(line, dep) && !feats.empty()) {
            // ^\*\*Dependency:\*\* ([^.]+)\. \*\*Spec slug:\*\* ([a-z0-9-]+)\. \*\*Scope:\*\* (.+?) \*\*Acceptance:\*\* (.+)$
            size_t g1 = dep.size();
            size_t dot = line.find('.', g1);
            if (dot == std::string::npos || dot == g1) continue;
            if (line.compare(dot, slug.size(), slug) != 0) continue;
            size_t s = dot + slug.size();
            size_t e = s;
            while (e < line.size() && isLowerSlugChar(line[e])) ++e;
            if (e == s || line.compare(e, scope.size(), scope) != 0) continue;
            size_t sc = e + scope.size();
            bool ok = false;
            size_t ap = std::string::npos;
            for (size_t p = line.find(accept, sc + 1); p != std::string::npos; p = line.find(accept, p + 1)) {
                if (p + accept.size() < line.size()) {
                    ok = true;
                    ap = p;
                    break;
                }
            }
            if (!ok) continue;
            std::string d = stripUtf8(line.substr(g1, dot - g1));
            PlanFeature& f = feats.back();
            f.hasPredecessors = true;
            f.slug = line.substr(s, e - s);
            f.scope = stripUtf8(line.substr(sc, ap - sc));
            f.acceptance = stripUtf8(line.substr(ap + accept.size()));
            f.predecessors.clear();
            if (d != "none") {
                size_t a = 0;
                for (;;) {
                    size_t c = d.find(',', a);
                    f.predecessors.push_back(stripUtf8(d.substr(a, c == std::string::npos ? std::string::npos : c - a)));
                    if (c == std::string::npos) break;
                    a = c + 1;
                }
            }
        }
    }
    return feats;
}

// --- Round 6 amendments ----------------------------------------------------------------------------------------

std::vector<std::string> spanIds(const std::string& span) {
    // SPAN_RE = ^MG-(\d{3,})\.\.MG-(\d{3,})$  ($ also matches before a final newline)
    std::string s = span;
    if (!s.empty() && s.back() == '\n') s.pop_back();
    auto digits = [&](size_t& i) {
        size_t st = i;
        while (i < s.size() && isPyDigit(static_cast<unsigned char>(s[i]))) ++i;
        return s.substr(st, i - st);
    };
    if (!startsWith(s, "MG-")) return {};
    size_t i = 3;
    std::string a = digits(i);
    if (a.size() < 3 || s.compare(i, 5, "..MG-") != 0) return {};
    i += 5;
    std::string b = digits(i);
    if (b.size() < 3 || i != s.size()) return {};
    long long x = std::strtoll(a.c_str(), nullptr, 10), y = std::strtoll(b.c_str(), nullptr, 10);
    if (x > y || y - x > 1000000) return {};
    std::vector<std::string> out;
    for (long long n = x; n <= y; ++n) {
        std::string t = std::to_string(n);
        if (t.size() < 3) t = std::string(3 - t.size(), '0') + t;
        out.push_back("MG-" + t);
    }
    return out;
}

std::vector<Amendment> round6Amendments(const Paths& paths) {
    Value idMap;  // {} when unreadable
    idMap.kind = Value::Kind::Object;
    if (auto bytes = readFileBytes(paths.idMap)) {
        if (decodeUtf8Strict(*bytes)) {
            try {
                idMap = parse(*bytes);
            } catch (const ParseError&) {
                idMap = Value{};
                idMap.kind = Value::Kind::Object;
            }
        }
    }
    std::vector<Amendment> out;
    if (!idMap.isObject()) return out;
    const Value* am = idMap.find("amendments");
    if (!am || !pyTruthy(*am)) return out;
    for (const Value& h : pyIter(*am)) {
        if (!h.isObject()) continue;
        const Value* name = h.find("name");
        if (!name || !name->isString()) continue;
        const Value* first = h.find("first");
        const Value* last = h.find("last");
        std::string span = (first ? pyStr(*first) : "None") + ".." + (last ? pyStr(*last) : "None");
        auto ids = spanIds(span);
        if (ids.empty()) continue;
        out.push_back(Amendment{name->text, ids});
    }
    return out;
}

namespace {

std::vector<std::string> declaredAmendmentIds(const Value& d, const std::vector<Amendment>& amendments) {
    std::map<std::string, const Amendment*> known;
    for (const auto& a : amendments) known[a.name] = &a;
    std::vector<std::string> out;
    const Value* r = d.find("round6_amendments");
    if (!r || !pyTruthy(*r)) return out;
    for (const Value& x : pyIter(*r)) {
        if (!x.isObject()) continue;
        const Value* idsV = x.find("ids");
        std::vector<std::string> ids = spanIds(idsV && pyTruthy(*idsV) ? pyStr(*idsV) : std::string());
        if (ids.empty()) {
            const Value* name = x.find("name");
            if (name) {
                if (name->isArray() || name->isObject()) throw PythonError("TypeError: unhashable type");
                if (name->isString()) {
                    auto it = known.find(name->text);
                    if (it != known.end()) ids = it->second->ids;
                }
            }
        }
        std::vector<std::string> add;
        for (const auto& i : ids)
            if (std::find(out.begin(), out.end(), i) == out.end()) add.push_back(i);
        out.insert(out.end(), add.begin(), add.end());
    }
    return out;
}

}  // namespace

std::optional<long long> declaredTotal(const Value& d, const std::vector<Amendment>& amendments) {
    // round_blocks(d)
    std::vector<std::pair<long long, const Value*>> blocks;
    for (const auto& m : d.obj) {
        const std::string& k = m.key;
        if (k.size() <= 5 || k.compare(0, 5, "round") != 0) continue;
        bool digits = true;
        for (size_t i = 5; i < k.size(); ++i)
            if (!isPyDigit(static_cast<unsigned char>(k[i]))) digits = false;
        if (!digits || !m.value.isObject()) continue;
        const Value* bc = m.value.find("baseline_count");
        const Value* nc = m.value.find("new_count");
        if (!bc || !nc || !isIntLike(*bc) || !isIntLike(*nc)) continue;
        blocks.emplace_back(std::strtoll(k.c_str() + 5, nullptr, 10), &m.value);
    }
    if (blocks.empty()) return std::nullopt;
    std::stable_sort(blocks.begin(), blocks.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (size_t i = 1; i < blocks.size(); ++i)
        if (blocks[i].first == blocks[i - 1].first) throw PythonError("TypeError: '<' not supported between dicts");
    long long n = blocks.back().first;
    long long total = 0;
    bool firstB = true;
    for (const auto& [num, b] : blocks) {
        long long t = toLL(*b->find("baseline_count")) + toLL(*b->find("new_count"));
        if (firstB || t > total) total = t;
        firstB = false;
    }
    std::set<std::string> ids;
    if (const Value* feats = d.find("features")) {
        for (const Value& f : pyIter(*feats)) {
            if (!f.isObject()) continue;
            const Value* id = f.find("id");
            ids.insert(pyHashKey(id ? *id : Value{}));
        }
    }
    // MG-3434: the consolidated backlog's records follow the last declared block's records
    if (const Value* bl = d.find("backlog"); bl && bl->isObject())
        if (const Value* c = bl->find("count"); c && isIntLike(*c)) total += toLL(*c);
    if (n == 4) {
        if (ids.count("SMG-611")) total += 1;
    } else if (n == 6) {
        std::vector<std::string> declared = declaredAmendmentIds(d, amendments);
        total += static_cast<long long>(declared.size());
        std::vector<std::string> all;  // ROUND6_AMENDMENTS keys (dict: unique, insertion order)
        for (const auto& a : amendments)
            for (const auto& i : a.ids)
                if (std::find(all.begin(), all.end(), i) == all.end()) all.push_back(i);
        for (const auto& a : all)
            if (ids.count("S" + a) && std::find(declared.begin(), declared.end(), a) == declared.end()) ++total;
    }
    return total;
}

}  // namespace mgledger
