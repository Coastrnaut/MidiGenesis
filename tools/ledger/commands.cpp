// Ports of the writing and change-judging commands of scripts/ledger.py (MG-838). Function and variable names
// follow ledger.py (cmd_record, cmd_set, cmd_wording, cmd_lint, lint_transitions, cmd_extend, plan_extend,
// round_records, id_map_notes, proposal_notes, build_record, build_manifest, _id_problems) and premerge_check.py
// (frozen_findings, resolve, blob_ids, wording_ok, note_names) so the two can be read side by side.
#include "commands.h"
#include "mgid.h"

#include "archive.h"

#include "canon.h"
#include "clock.h"
#include "output.h"
#include "premerge.h"
#include "process.h"
#include "pyfmt.h"
#include "repath.h"
#include "sha256.h"
#include "text.h"
#include "validate.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <system_error>

namespace mgledger {

namespace {

const std::set<std::string> STATES = {"pending", "in_progress", "pass", "blocked", "failed"};
const char* const WORDING_DOCS[] = {"spec.md", "plan.md"};

Value emptyArray() {
    Value v;
    v.kind = Value::Kind::Array;
    return v;
}

Value emptyObject() {
    Value v;
    v.kind = Value::Kind::Object;
    return v;
}

std::string strip(const std::string& s) {
    return u32ToWtf8(pyStrip(wtf8ToU32(s)));
}

bool truthyOpt(const Value* v) {
    return v && pyTruthy(*v);
}

bool eqOpt(const Value* a, const Value* b) {
    Value none;
    return pyEq(a ? *a : none, b ? *b : none);
}

std::string strOpt(const Value* v) {
    return v ? pyStr(*v) : std::string("None");
}

bool isStr(const Value* v, const char* s) {
    return v && v->isString() && v->text == s;
}

// d[key] for assignment targets that must exist (KeyError otherwise)
Value& itemMut(Value& v, std::string_view key) {
    if (!v.isObject()) throw PythonError("TypeError: object is not subscriptable by str");
    Value* p = v.find(key);
    if (!p) throw PythonError("KeyError: '" + std::string(key) + "'");
    return *p;
}

// `item in container`
bool pyContains(const Value& container, const Value& item) {
    switch (container.kind) {
    case Value::Kind::Array:
        for (const auto& x : container.arr)
            if (pyEq(x, item)) return true;
        return false;
    case Value::Kind::Object: {
        std::string k = pyHashKey(item);
        for (const auto& m : container.obj)
            if (pyHashKey(Value::str(m.key)) == k) return true;
        return false;
    }
    case Value::Kind::String:
        if (!item.isString()) throw PythonError("TypeError: 'in <string>' requires string as left operand");
        return container.text.find(item.text) != std::string::npos;
    default: throw PythonError("TypeError: argument of type is not iterable");
    }
}

// int(x or 0)
long long pyIntOr0(const Value* v) {
    if (!truthyOpt(v)) return 0;
    switch (v->kind) {
    case Value::Kind::Bool: return v->b ? 1 : 0;
    case Value::Kind::Int: return std::strtoll(v->text.c_str(), nullptr, 10);
    case Value::Kind::Float:
        if (std::isnan(v->f) || std::isinf(v->f)) throw PythonError("ValueError: cannot convert float to integer");
        return static_cast<long long>(std::trunc(v->f));
    case Value::Kind::String: return pyIntOfString(v->text);
    default: throw PythonError("TypeError: int() argument must be a string or a number");
    }
}

// find(d, fid): SystemExit("unknown feature ...") on stderr, exit 1
Value& findFeature(Value& d, const std::string& fid) {
    Value& feats = itemMut(d, "features");
    if (!feats.isArray()) throw PythonError("TypeError: features is not a list");
    Value want = Value::str(fid);
    for (Value& f : feats.arr)
        if (pyEq(pyItem(f, "id"), want)) return f;
    throw PythonError("unknown feature " + fid);
}

Value& notesSetdefault(Value& f) {
    if (!f.find("notes")) f.set("notes", emptyArray());
    Value& n = *f.find("notes");
    if (!n.isArray()) throw PythonError("AttributeError: notes has no append");
    return n;
}

// Python's Path(s).is_absolute() for a str value; TypeError for other values
bool specPathAbsolute(const Value& sp) {
    return pathFromUtf8(pyRequireStr(sp, "spec_path")).is_absolute();
}

// bound_start(f)
std::optional<std::string> boundStart(const Value& f, const fs::path& root) {
    const Value* spv = pyGet(f, "spec_path");
    if (!truthyOpt(spv)) return std::nullopt;
    if (specPathAbsolute(*spv)) return std::nullopt;
    auto bytes = readFileBytes(root / pathFromUtf8(spv->text) / "started.json");
    std::error_code ec;
    if (!bytes || fs::is_directory(root / pathFromUtf8(spv->text) / "started.json", ec)) return std::nullopt;
    if (!decodeUtf8Strict(*bytes)) return std::nullopt;
    Value j;
    try {
        j = parse(universalNewlines(*bytes));
    } catch (const ParseError&) {
        return std::nullopt;
    }
    if (!j.isObject()) return std::nullopt;
    const Value* v = j.find("started_utc");
    if (!v || !v->isString() || v->text.empty()) return std::nullopt;
    return v->text;
}

// fill_started(f)
void fillStarted(Value& f, const fs::path& root) {
    if (!truthyOpt(pyGet(f, "started_utc"))) {
        auto v = boundStart(f, root);
        if (v) f.set("started_utc", Value::str(*v));
    }
}

// _fnum / premerge num: the number of a canonical MG id (tools/ledger/mgid.h), -1 otherwise. MG-1001 (four-digit
// chore QA note b): a leading zero or five or more digits is not an id (it was read as a number before).
long long fnum(const Value* fid) {
    if (!truthyOpt(fid)) return -1;
    if (!fid->isString()) throw PythonError("TypeError: expected string");
    return ledgerIdNumber(fid->text);
}

std::string mg(long long n) {
    std::string t = std::to_string(n);
    if (t.size() < 3) t = std::string(3 - t.size(), '0') + t;
    return "MG-" + t;
}

std::string joinStr(const std::vector<std::string>& v, const std::string& sep) {
    std::string s;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) s += sep;
        s += v[i];
    }
    return s;
}

// read_text(encoding="utf-8") + json.loads: nullopt plus Python's error text on OSError/ValueError
std::optional<Value> readJson(const fs::path& p, const std::string& shown, std::string& err, bool sig = false) {
    std::error_code ec;
    auto bytes = readFileBytes(p);
    if (!bytes || fs::is_directory(p, ec)) {
        err = "[Errno 2] No such file or directory: " + pyReprString(shown);
        return std::nullopt;
    }
    std::string b = *bytes;
    if (sig && b.size() >= 3 && b.compare(0, 3, "\xEF\xBB\xBF") == 0) b.erase(0, 3);
    if (!decodeUtf8Strict(b)) {
        err = "'utf-8' codec can't decode the file";
        return std::nullopt;
    }
    try {
        return parse(universalNewlines(b));
    } catch (const ParseError& e) {
        err = e.what();
        return std::nullopt;
    }
}

// Chore CR-01 (gate waiver, EBR-007): the one exclusion a gate may carry. A manifest step command with `-E` must match
// the manifest's "waiver" block; the block must match its committed waiver file (sha256, exactly one plain test name, the
// gate's feature) and the run's test-release inventory, and --tests must not name the waived test. Returns the refusal
// text, or "" when the manifest is acceptable. Manifests without a waiver and without `-E` (all older ones) are unchanged.
std::string waiverProblem(const Paths& P, const Value& m, const fs::path& manifestDir,
                          const std::optional<std::string>& tests) {
    auto str = [](const Value* v) { return v && v->isString() ? v->text : std::string(); };
    auto plainName = [](const std::string& n) {
        if (n.empty()) return false;
        for (char c : n)
            if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.')) return false;
        return true;
    };
    auto escaped = [](const std::string& n) {
        std::string r;
        for (char c : n) {
            if (c == '.') r += '\\';
            r += c;
        }
        return r;
    };
    const Value* w = pyGet(m, "waiver");
    const std::string test = w && w->isObject() ? str(pyGet(*w, "test")) : std::string();
    if (const Value* steps = pyGet(m, "steps"); steps && steps->isArray()) {
        for (const Value& st : steps->arr) {
            const std::string cmd = str(pyGet(st, "command"));
            const std::string name = str(pyGet(st, "name"));
            size_t at = cmd.find(" -E ");
            if (at == std::string::npos) continue;
            if (!w) return "step " + name + " excludes tests (-E) but the manifest has no waiver";
            size_t b = at + 4, e = cmd.find(' ', b);
            std::string arg = cmd.substr(b, e == std::string::npos ? std::string::npos : e - b);
            if (arg != "^" + escaped(test) + "$")
                return "step " + name + " excludes '" + arg + "', not exactly the waived test " + test;
            if (cmd.find(" -E ", b) != std::string::npos) return "step " + name + " has more than one exclusion";
        }
    }
    if (!w) return {};
    if (!w->isObject()) return "the manifest waiver is not an object";
    if (!plainName(test)) return "the waived test '" + test + "' is not one plain test name (no wildcard or regex)";
    const std::string rel = str(pyGet(*w, "file"));
    if (rel.empty() || rel.find("..") != std::string::npos)
        return "the waiver file path '" + rel + "' is not a repository path";
    const fs::path wf = P.root / pathFromUtf8(rel);
    std::optional<std::string> sha = sha256File(wf);
    if (!sha) return "the waiver file " + rel + " is missing";
    if (*sha != str(pyGet(*w, "file_sha256")))
        return "the waiver file " + rel + " does not match the manifest's file_sha256";
    std::string err;
    std::optional<Value> wv = readJson(wf, rel, err, true);
    if (!wv || !wv->isObject()) return "the waiver file " + rel + " is not a JSON object";
    const Value* names = pyGet(*wv, "tests");
    if (!names || !names->isArray() || names->arr.size() != 1)
        return "the waiver file " + rel + " must name exactly one test";
    const std::string named = names->arr[0].isString() ? names->arr[0].text : std::string();
    if (!plainName(named)) return "the waiver file names '" + named + "', not one plain test name";
    if (named != test) return "the manifest excludes " + test + " but the waiver file names " + named;
    if (str(pyGet(*wv, "gate_feature")) != str(pyGet(m, "feature")))
        return "the waiver file is for gate " + str(pyGet(*wv, "gate_feature")) + ", not this gate's " +
               str(pyGet(m, "feature"));
    if (str(pyGet(*wv, "owner_words")).empty()) return "the waiver file has no owner_words";
    const fs::path inv = manifestDir / "test-release-inventory.txt";
    std::optional<std::string> invSha = sha256File(inv);
    if (!invSha || *invSha != str(pyGet(*w, "inventory_sha256")))
        return "the run's test-release inventory is missing or does not match the manifest's inventory_sha256";
    auto bytes = readFileBytes(inv);
    std::string lines = "\n" + universalNewlines(bytes ? *bytes : std::string());
    if (lines.find("\n" + test + "\n") == std::string::npos)
        return "the waived test " + test + " is not in the run's ctest inventory";
    if (tests && (tests->find(test) != std::string::npos || tests->find(escaped(test)) != std::string::npos))
        return "--tests names the waived test " + test + "; a waived test is never evidence";
    return {};
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------- record

int cmdRecord(const Paths& P, const RecordArgs& a) {
    LoadedLedger L = loadLedger(P.ledger);
    Value& f = findFeature(L.doc, a.id);
    if (isArchivedRow(f)) {  // owner decision 97
        printLine("REFUSED " + a.id + ": archived pass row; a passed feature is not recorded again (restore the full "
                  "row with `mg_ledger restore " + a.id + "` and reopen it, or use a new MG id)");
        return 1;
    }
    std::string err;
    std::optional<Value> mo = readJson(pathFromUtf8(a.manifest), a.manifest, err, true);
    if (!mo) throw PythonError("cannot read the manifest: " + err);
    const Value& m = *mo;
    {
        std::error_code wec;
        fs::path dir = fs::absolute(pathFromUtf8(a.manifest), wec).parent_path();
        std::string why = waiverProblem(P, m, dir, a.tests);
        if (!why.empty()) {
            printLine("REFUSED " + a.id + ": " + why);
            return 1;
        }
    }
    if (a.replace) {
        f.set("checks", emptyArray());
        f.set("evidence", emptyArray());
    }
    f.set("source_revision", pyItem(m, "source_revision"));
    const Value& steps = pyItem(m, "steps");
    std::vector<Value> stepList = pyIter(steps);
    for (const Value& s : stepList) {
        Value kept = emptyArray();
        for (const Value& c : pyIter(itemMut(f, "checks"))) {
            bool drop = pyEq(pyItem(c, "name"), pyItem(s, "name")) && eqOpt(pyGet(c, "run_id"), &pyItem(m, "run_id"));
            if (!drop) kept.arr.push_back(c);
        }
        Value check = emptyObject();
        check.set("name", pyItem(s, "name"));
        check.set("command", pyItem(s, "command"));
        check.set("exit_code", pyItem(s, "exit_code"));
        check.set("log", pyItem(s, "log"));
        check.set("log_sha256", pyItem(s, "log_sha256"));
        const Value* kind = pyGet(m, "kind");
        check.set("kind", kind ? *kind : Value::str("native-windows"));
        check.set("run_id", pyItem(m, "run_id"));
        check.set("tests", a.tests ? Value::str(*a.tests) : Value::null());
        kept.arr.push_back(std::move(check));
        f.set("checks", std::move(kept));
    }
    // rel = str(Path(a.manifest).resolve().relative_to(ROOT)).replace("\\", "/")
    std::error_code ec;
    fs::path mp = fs::weakly_canonical(fs::absolute(pathFromUtf8(a.manifest), ec), ec);
    fs::path root = fs::weakly_canonical(P.root, ec);
    auto mi = mp.begin();
    for (auto ri = root.begin(); ri != root.end(); ++ri, ++mi) {
        if (ri->empty()) continue;  // a trailing separator element
        if (mi == mp.end() || *mi != *ri)
            throw PythonError("ValueError: the manifest is not in the subpath of the repository root");
    }
    std::vector<std::string> parts;
    for (; mi != mp.end(); ++mi)
        if (!mi->empty()) parts.push_back(pathToUtf8(*mi));
    std::string rel = parts.empty() ? std::string(".") : joinStr(parts, "/");
    Value& ev = itemMut(f, "evidence");
    if (!pyContains(ev, Value::str(rel))) {
        if (!ev.isArray()) throw PythonError("AttributeError: evidence has no append");
        ev.arr.push_back(Value::str(rel));
    }
    // f["attempts"] = f.get("attempts", 0) + 1
    const Value* at = pyGet(f, "attempts");
    Value na;
    if (!at) {
        na = Value::integer(1);
    } else if (at->kind == Value::Kind::Int || at->kind == Value::Kind::Bool) {
        long long x = at->kind == Value::Kind::Bool ? (at->b ? 1 : 0) : std::strtoll(at->text.c_str(), nullptr, 10);
        na = Value::integer(x + 1);
    } else if (at->kind == Value::Kind::Float) {
        na.kind = Value::Kind::Float;
        na.f = at->f + 1.0;
    } else {
        throw PythonError("TypeError: attempts + 1");
    }
    f.set("attempts", std::move(na));
    fillStarted(f, P.root);
    const std::string now = nowIso();
    f.set("updated_utc", Value::str(now));
    saveLedger(P.ledger, L.doc, L.crlf, nowIso());
    printLine("recorded " + std::to_string(stepList.size()) + " checks for " + a.id);
    return 0;
}

// ------------------------------------------------------------------------------------------------------------- set

int cmdSet(const Paths& P, const SetArgs& a) {
    LoadedLedger L = loadLedger(P.ledger);
    Value& f = findFeature(L.doc, a.id);
    if (!STATES.count(a.state)) throw PythonError("invalid state " + a.state);
    if (isArchivedRow(f)) {
        // owner decision 97: reopening an archived row restores its full row from archived_from first; any other change
        // to it is refused (the stub stays as verified)
        if (a.state == "pass" || strip(a.reopenOwner.value_or("")).empty()) {
            printLine("REFUSED " + a.id + ": archived pass row; only a reopen (--reopen-owner \"<reason>\") restores and "
                      "changes it");
            return 1;
        }
        if (std::string why = restoreArchivedRow(P.root, L.doc, a.id); !why.empty()) {
            printLine("REFUSED " + a.id + ": cannot restore the full row: " + why);
            return 1;
        }
        printLine(a.id + ": full row restored from archived_from");
    }
    Value old = pyItem(f, "state");
    if (pyEq(old, Value::str("pass")) && a.state != "pass") {
        std::string reason = strip(a.reopenOwner.value_or(""));
        if (reason.empty()) {
            printLine("REFUSED " + a.id + ": is pass; a passed feature is never reopened. Use a new MG ID or the next "
                      "round for further work (owner override: --reopen-owner \"<reason>\")");
            return 1;
        }
        notesSetdefault(f).arr.push_back(
            Value::str("owner reopen " + nowIso() + " (pass -> " + a.state + "): " + reason));
    }
    // MG-1001 (R8F01-AC03): a retired feature keeps its original state; it is never newly passed
    if (a.state == "pass" && !pyEq(old, Value::str("pass"))) {
        if (const Value* r = pyGet(f, "retired")) {
            printLine("REFUSED " + a.id + ": retired features are never newly passed (" +
                      (r->isString() ? r->text : std::string()) + ")");
            return 1;
        }
    }
    f.set("state", Value::str(a.state));
    if (a.blocker) f.set("blocker", Value::str(*a.blocker));
    if (a.next) f.set("next_action", Value::str(*a.next));
    if (a.divergence) f.set("divergence", Value::str(*a.divergence));
    if (a.note && !a.note->empty()) notesSetdefault(f).arr.push_back(Value::str(*a.note));
    fillStarted(f, P.root);
    if (a.state == "in_progress" && !truthyOpt(pyGet(f, "started_utc"))) f.set("started_utc", Value::str(nowIso()));
    f.set("updated_utc", Value::str(nowIso()));
    std::vector<std::string> errs;
    const std::string prefix = a.id + ":";
    for (auto& e : validateLedger(L.doc, P))
        if (e.compare(0, prefix.size(), prefix) == 0) errs.push_back(e);
    if (!errs.empty()) {
        for (const auto& e : errs) printArgs({"REFUSED", e});
        return 1;
    }
    saveLedger(P.ledger, L.doc, L.crlf, nowIso());
    printLine(a.id + ": " + pyStr(old) + " -> " + a.state);
    return 0;
}

// chore ledger-batch-amend: `note --from-tsv FILE [--apply]` (rows parsed in backlog.cpp). Each row does what `set ID
// <its current state> --note NOTE` does (note appended, started_utc filled from the bind when empty, updated_utc set),
// with one ledger load and one write. Unknown ids, empty notes and validator problems of the noted ids refuse the
// whole batch with nothing written. The state and every other field are left alone.
int cmdNoteBatch(const Paths& P, const std::vector<std::pair<std::string, std::string>>& rows, bool apply) {
    LoadedLedger L = loadLedger(P.ledger);
    Value& feats = itemMut(L.doc, "features");
    if (!feats.isArray()) throw PythonError("TypeError: features is not a list");
    std::map<std::string, size_t> at;
    for (size_t i = 0; i < feats.arr.size(); ++i) {
        const Value* id = feats.arr[i].find("id");
        if (id && id->isString()) at.emplace(id->text, i);
    }
    std::vector<std::string> errs;
    for (size_t r = 0; r < rows.size(); ++r) {
        const auto& [id, note] = rows[r];
        const std::string where = "row " + std::to_string(r + 1) + " (" + id + ")";
        if (!at.count(id)) errs.push_back(where + ": " + id + " is not in the ledger");
        if (note.empty()) errs.push_back(where + ": the note is empty");
        // owner decision 97: an archived row stays as verified; notes go on its full row after `mg_ledger restore`
        if (at.count(id) && isArchivedRow(feats.arr[at.at(id)]))
            errs.push_back(where + ": " + id + " is an archived pass row (restore it first: mg_ledger restore " + id + ")");
    }
    std::vector<std::string> shown;
    if (errs.empty()) {
        for (const auto& [id, note] : rows) {
            Value& f = feats.arr[at.at(id)];
            const std::string state = pyStr(pyItem(f, "state"));
            notesSetdefault(f).arr.push_back(Value::str(note));
            fillStarted(f, P.root);
            if (state == "in_progress" && !truthyOpt(pyGet(f, "started_utc"))) f.set("started_utc", Value::str(nowIso()));
            f.set("updated_utc", Value::str(nowIso()));
            shown.push_back(id + "\t" + state);
        }
        // the same validator for the dry run and --apply (MG-3434), so a dry run reports what --apply would refuse
        std::set<std::string> ids;
        for (const auto& row : rows) ids.insert(row.first + ":");
        for (auto& e : validateLedger(L.doc, P))
            for (const auto& pre : ids)
                if (e.compare(0, pre.size(), pre) == 0) {
                    errs.push_back("validator: " + e);
                    break;
                }
    }
    if (!errs.empty()) {
        for (const auto& e : errs) printLine("REFUSED " + e);
        printLine("note refused (" + std::to_string(errs.size()) + " problem(s)); nothing written");
        return 1;
    }
    for (const auto& s : shown) printLine(s);
    if (!apply) {
        printLine("dry run: " + std::to_string(rows.size()) + " note(s); nothing written; add --apply to write them");
        return 0;
    }
    saveLedger(P.ledger, L.doc, L.crlf, nowIso());
    printLine("noted " + std::to_string(rows.size()) + " row(s); states unchanged");
    return 0;
}

// --------------------------------------------------------------------------------------------------------- wording

int cmdWording(const Paths& P, const WordingArgs& a) {
    LoadedLedger L = loadLedger(P.ledger);
    Value& f = findFeature(L.doc, a.id);
    const std::string note = strip(a.note);
    if (note.empty()) throw PythonError("wording: --note must not be empty");
    if (isArchivedRow(f)) {  // owner decision 97: an archived row has no spec folder to compare
        printLine("REFUSED " + a.id + ": archived pass row; its spec is read at its source_revision, not edited");
        return 1;
    }
    const Value* rev = pyGet(f, "source_revision");
    const Value* spv = pyGet(f, "spec_path");
    if (!truthyOpt(rev)) {
        printLine("REFUSED " + a.id + ": no gated revision (source_revision) to compare against");
        return 1;
    }
    if (!truthyOpt(spv) || specPathAbsolute(*spv)) {
        printLine("REFUSED " + a.id + ": no repository-relative spec_path");
        return 1;
    }
    if (!rev->isString()) throw PythonError("TypeError: source_revision is not a str (not reproduced)");
    const std::string sp = spv->text;
    const Value revV = *rev;
    std::string change = idSetChangeAt(P.root, sp, revV.text);
    if (!change.empty()) {
        printLine("REFUSED " + a.id + ": " + change +
                  "; a requirement change is not wording: re-gate (or use a new MG ID)");
        return 1;
    }
    Value blobs = emptyObject();
    for (const char* doc : WORDING_DOCS) {
        auto b = docBlobAt(P.root, sp + "/" + doc);
        blobs.set(doc, b ? Value::str(*b) : Value::null());
    }
    Value wn = emptyObject();
    wn.set("note", Value::str(note));
    wn.set("source_revision", revV);
    wn.set("blobs", std::move(blobs));
    wn.set("utc", Value::str(nowIso()));
    f.set("wording_note", std::move(wn));
    f.set("updated_utc", Value::str(nowIso()));
    saveLedger(P.ledger, L.doc, L.crlf, nowIso());
    printLine(a.id + ": wording note recorded for spec.md/plan.md at gated revision " + pySliceTo(revV.text, 10));
    return 0;
}

// ------------------------------------------------------------------------------------------------------------ lint

namespace {

// MG-840: the frozen-spec helpers below are shared with `mg_ledger premerge` (premerge.h); unchanged behaviour.
using Finding = PremergeFinding;
using UsageError = PremergeUsageError;

}  // namespace

// premerge_check.git(): stdout decoded as UTF-8 with errors="replace" (universal newlines), not stripped
std::string premergeGit(const fs::path& root, const std::vector<std::string>& args,
                        const std::optional<std::string>& in) {
    ProcessResult r = runGit(root, args, in);
    if (r.rc != 0) {
        std::string what;
        for (size_t i = 0; i < args.size() && i < 3; ++i) what += (i ? " " : "") + args[i];
        throw UsageError("git " + what + " failed");
    }
    return u32ToWtf8(decodeUtf8Replace(universalNewlines(r.out)));
}

// premerge_check.resolve()
std::string premergeResolve(const fs::path& root, const std::string& ref) {
    auto [rc, out] = gitRunLocale(root, {"rev-parse", "--verify", "--quiet", ref + "^{commit}"});
    if (rc != 0 || out.empty()) throw UsageError("unknown revision " + ref);
    return out;
}

namespace {

std::string gitUtf8(const fs::path& root, const std::vector<std::string>& args,
                    const std::optional<std::string>& in = std::nullopt) {
    return premergeGit(root, args, in);
}

std::string resolveRev(const fs::path& root, const std::string& ref) { return premergeResolve(root, ref); }

// premerge_check.blob_ids() for one spec (default batch-check format: "<id> <type> <size>" or "<spec> missing")
std::optional<std::string> blobId(const fs::path& root, const std::string& spec) {
    std::string out = gitUtf8(root, {"cat-file", "--batch-check"}, spec + "\n");
    size_t nl = out.find('\n');
    std::string line = out.substr(0, nl);
    std::vector<std::u32string> parts = pySplitWs(wtf8ToU32(line));
    if (parts.size() == 3 && parts[1] == U"blob") return u32ToWtf8(parts[0]);
    return std::nullopt;
}

}  // namespace

// premerge_check.wording_ok()
bool premergeWordingOk(const Value& f, const std::string& rel, const std::optional<std::string>& blob) {
    const Value* note = pyGet(f, "wording_note");
    Value empty = emptyObject();
    const Value& n = truthyOpt(note) ? *note : empty;
    if (!(rel == "spec.md" || rel == "plan.md")) return false;
    if (!eqOpt(pyGet(n, "source_revision"), pyGet(f, "source_revision"))) return false;
    if (!blob) return false;
    const Value* blobs = pyGet(n, "blobs");
    const Value& b = truthyOpt(blobs) ? *blobs : empty;
    Value bv = Value::str(*blob);
    return eqOpt(pyGet(b, rel), &bv);
}

namespace {

bool wordingOk(const Value& f, const std::string& rel, const std::optional<std::string>& blob) {
    return premergeWordingOk(f, rel, blob);
}

bool isAmendment(const std::string& rel) {
    // ^amendments/\d{3}\.md$
    const std::string pre = "amendments/";
    if (rel.size() != pre.size() + 6 || rel.compare(0, pre.size(), pre) != 0) return false;
    for (size_t i = pre.size(); i < pre.size() + 3; ++i)
        if (!isPyDigit(static_cast<unsigned char>(rel[i]))) return false;
    return rel.compare(pre.size() + 3, 3, ".md") == 0;
}

}  // namespace

// premerge_check.frozen_findings(repo, rev, led, frm, all_) (lint: rev "HEAD", all_ False)
std::vector<PremergeFinding> premergeFrozenFindings(const fs::path& root, const std::string& rev, const Value& led,
                                                    long long frm, bool all) {
    const std::string sha = resolveRev(root, rev);
    std::vector<Finding> out;
    // chore C39: changed files that a recorded repath may explain, checked in one batch after the loop
    const bool repins = hasRepins(led);
    std::vector<size_t> repathAt;
    std::vector<RepathItem> repathItems;
    for (const Value& f : pyIter(pyItem(led, "features"))) {
        if (!isStr(pyGet(f, "state"), "pass")) continue;
        if (isArchivedRow(f)) continue;  // owner decision 97: no spec folder to freeze; read at its revision
        if (!all && fnum(&pyItem(f, "id")) < frm) continue;
        const Value& id = pyItem(f, "id");
        const Value* spv = pyGet(f, "spec_path");
        const Value* src = pyGet(f, "source_revision");
        const std::string fid = pyStr(id);
        if (!truthyOpt(src) || !truthyOpt(spv)) {
            out.push_back({"NO-REVISION", fid, truthyOpt(spv) ? pyStr(*spv) : "-",
                           "pass without source_revision or spec_path"});
            continue;
        }
        const std::string sp = pyStr(*spv);
        if (!src->isString()) throw PythonError("TypeError: source_revision is not a str (not reproduced)");
        std::string srcSha;
        try {
            srcSha = resolveRev(root, src->text);
        } catch (const UsageError&) {
            out.push_back({"NO-REVISION", fid, sp, "gated revision " + pySliceTo(src->text, 10) + " not found"});
            continue;
        }
        if (!spv->isString()) throw PythonError("TypeError: spec_path is not a str");
        std::string diff = gitUtf8(root, {"diff", "--name-status", "--no-renames", srcSha, sha, "--", sp + "/"});
        const size_t spLen = wtf8ToU32(sp).size();
        size_t a = 0;
        while (a < diff.size()) {
            size_t b = diff.find('\n', a);
            if (b == std::string::npos) b = diff.size();
            std::string line = diff.substr(a, b - a);
            a = b + 1;
            if (pyStrip(wtf8ToU32(line)).empty()) continue;
            size_t tab = line.find('\t');
            if (tab == std::string::npos) throw PythonError("ValueError: not enough values to unpack");
            std::string status = line.substr(0, tab), path = line.substr(tab + 1);
            std::string rel = pySliceFrom(path, spLen + 1);
            if (isAmendment(rel) && status == "A") {
                bool named = false;
                const Value* notes = pyGet(f, "notes");
                if (truthyOpt(notes))
                    for (const Value& n : pyIter(*notes))
                        if (pyStr(n).find(rel) != std::string::npos) named = true;
                if (!named) out.push_back({"AMENDMENT-UNREFERENCED", fid, path, "amendment not named in the ledger notes"});
                continue;
            }
            if ((rel == "spec.md" || rel == "plan.md") && status == "M") {
                if (wordingOk(f, rel, blobId(root, sha + ":" + path))) continue;
            }
            if (status.empty()) throw PythonError("IndexError: string index out of range");
            std::string what = status[0] == 'A' ? "added" : status[0] == 'M' ? "changed" : status[0] == 'D' ? "removed" : status;
            if (repins && status == "M") {
                repathAt.push_back(out.size());
                repathItems.push_back({srcSha + ":" + path, sha + ":" + path, path});
            }
            out.push_back({"FROZEN-DRIFT", fid, path, what + " after gated revision " + pySliceTo(src->text, 10)});
        }
    }
    if (!repathItems.empty()) {
        const std::vector<bool> ok = repathAccepts(root, led, sha, repathItems);
        std::vector<bool> drop(out.size(), false);
        for (size_t i = 0; i < ok.size(); ++i) drop[repathAt[i]] = ok[i];
        std::vector<Finding> kept;
        for (size_t i = 0; i < out.size(); ++i)
            if (!drop[i]) kept.push_back(std::move(out[i]));
        out = std::move(kept);
    }
    return out;
}

namespace {

// lint_transitions(before, after, frm)
std::vector<Finding> lintTransitions(const Value& before, const Value& after, long long frm, const fs::path& root) {
    std::map<std::string, const Value*> old;
    const std::vector<Value> beforeFeatures = pyIter(pyItem(before, "features"));  // `old` points into it
    for (const Value& f : beforeFeatures) old[pyHashKey(pyItem(f, "id"))] = &f;
    std::vector<Finding> out;
    for (const Value& f : pyIter(pyItem(after, "features"))) {
        const Value& fidV = pyItem(f, "id");
        auto it = old.find(pyHashKey(fidV));
        const Value* b = it == old.end() ? nullptr : it->second;
        const std::string fid = pyStr(fidV);
        if (b) {
            if (isStr(pyGet(*b, "state"), "pass") && !isStr(pyGet(f, "state"), "pass")) {
                const Value* fn = pyGet(f, "notes");
                const Value* bn = pyGet(*b, "notes");
                Value emptyL = emptyArray();
                const Value& bnotes = truthyOpt(bn) ? *bn : emptyL;
                bool reason = false;
                if (truthyOpt(fn))
                    for (const Value& n : pyIter(*fn))
                        if (!pyContains(bnotes, n) && !pyStrip(wtf8ToU32(pyStr(n))).empty()) reason = true;
                if (!reason)
                    out.push_back({"REOPEN-NO-REASON", fid, "pass -> " + strOpt(pyGet(f, "state")),
                                   "no new notes entry gives a reason"});
            }
            if (pyIntOr0(pyGet(f, "attempts")) > pyIntOr0(pyGet(*b, "attempts"))) {
                std::set<std::string> runsB;
                const Value* bc = pyGet(*b, "checks");
                if (truthyOpt(bc))
                    for (const Value& c : pyIter(*bc)) {
                        const Value* r = pyGet(c, "run_id");
                        runsB.insert(pyHashKey(r ? *r : Value{}));
                    }
                bool newRun = false;
                const Value* fc = pyGet(f, "checks");
                if (truthyOpt(fc))
                    for (const Value& c : pyIter(*fc)) {
                        const Value* r = pyGet(c, "run_id");
                        if (truthyOpt(r) && !runsB.count(pyHashKey(*r))) {
                            newRun = true;
                            break;
                        }
                    }
                if (!newRun)
                    out.push_back({"ATTEMPT-NO-GATE", fid,
                                   "attempts " + strOpt(pyGet(*b, "attempts")) + " -> " + strOpt(pyGet(f, "attempts")),
                                   "no check with a new gate run_id"});
            }
        }
        const Value* bs = b ? pyGet(*b, "state") : nullptr;
        bool leftPending = !b || !bs || bs->isNull() || isStr(bs, "pending");
        const Value* fs_ = pyGet(f, "state");
        bool fPending = !fs_ || fs_->isNull() || isStr(fs_, "pending");
        if (fnum(&fidV) >= frm && leftPending && !fPending && !truthyOpt(pyGet(f, "started_utc")) &&
            !boundStart(f, root)) {
            const Value* spv = pyGet(f, "spec_path");
            out.push_back({"NO-START", fid, truthyOpt(spv) ? pyStr(*spv) : "-",
                           "started_utc missing in the record and started.json"});
        }
    }
    return out;
}

bool isListFeatures(const Value& d) {
    const Value* f = pyGet(d, "features");
    return f && f->isArray();
}

}  // namespace

int cmdLint(const Paths& P, const LintArgs& a) {
    Value after, before;
    try {
        try {
            after = loadLedger(P.ledger).doc;
        } catch (const PythonError& e) {
            throw UsageError(e.what());
        }
        if (a.before) {
            std::string err;
            auto v = readJson(pathFromUtf8(*a.before), *a.before, err);
            if (!v) throw UsageError(err);
            before = std::move(*v);
        } else {
            std::pair<int, std::string> r;
            try {
                r = gitRunLocale(P.root, {"show", a.base + ":.autonomy/ledger.json"});
            } catch (const PythonError& e) {
                throw UsageError(e.what());
            }
            if (r.first != 0) throw UsageError("cannot read " + a.base + ":.autonomy/ledger.json");
            try {
                before = parse(r.second);
            } catch (const ParseError& e) {
                throw UsageError(e.what());
            }
        }
        if (!isListFeatures(before) || !isListFeatures(after)) throw UsageError("ledger without a features list");
    } catch (const UsageError& e) {
        std::fprintf(stderr, "lint: ERROR unreadable ledger: %s\n", e.what());
        return 2;
    }
    std::vector<Finding> findings = lintTransitions(before, after, a.from, P.root);
    if (!a.noFrozen) {
        try {
            // MG_LEDGER_FROZEN_REV (tests only): read the spec folders at this commit instead of HEAD, so a test on a
            // pinned ledger does not depend on later commits (MG-870 follow-up).
            const char* fr = std::getenv("MG_LEDGER_FROZEN_REV");  // NOLINT(concurrency-mt-unsafe): read once
            const std::string frozenRev = (fr && *fr) ? std::string(fr) : std::string("HEAD");
            auto fz = premergeFrozenFindings(P.root, frozenRev, after, a.from, false);
            findings.insert(findings.end(), fz.begin(), fz.end());
        } catch (const UsageError& e) {
            std::fprintf(stderr, "lint: ERROR %s\n", e.what());
            return 2;
        }
    }
    for (const auto& x : findings) printLine(x.code + " " + x.id + " " + x.path + " (" + x.detail + ")");
    printLine(std::string("ledger lint: ") + (findings.empty() ? "OK" : "FAIL") + " (" +
              std::to_string(findings.size()) + " finding(s))");
    return findings.empty() ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------------------- extend

namespace {

// REAL_GATES of ledger.py (the sub-gate scope of a new record)
const std::map<std::string, std::string>& realGates() {
    static const std::map<std::string, std::string> g = {
        {"MG-063", "real local Qwen run"}, {"MG-070", "real Text2midi inference"},
        {"MG-071", "real MIDI-LLM inference"}, {"MG-072", "real MIDI-GPT inference"},
        {"MG-073", "real anticipatory model inference"}, {"MG-074", "real Magenta audio preview"},
        {"MG-075", "installed native backend benchmark"}, {"MG-092", "real rendered audio comparison"},
        {"MG-093", "human blind listening"}, {"MG-098", "approved SoundFont + FluidSynth"},
        {"MG-099", "real audio device smoke"}, {"MG-104", "observed DAW imports"},
        {"MG-119", "manual accessibility review"}, {"MG-123", "clean Windows VM launch"},
        {"MG-127", "human listening review"}, {"MG-128", "real model hybrid run"},
        {"MG-129", "real overnight campaign"}, {"MG-130", "real VisualCore/projectM integration"},
        {"MG-135", "clean machine install"}, {"MG-142", "real CI and MusicXML validation"},
        {"MG-181", "real Claude and local Qwen run"}, {"MG-201", "real Claude MCP client session"},
        {"MG-285", "human blind listening"}, {"MG-286", "real model and human comparison"},
        {"MG-287", "human metric validation"}, {"MG-294", "real speaker and approved instrument validation"},
        {"MG-295", "actual DAW import"}, {"MG-296", "real VisualCore/projectM integration"},
        {"MG-298", "real authorized Claude smoke"}, {"MG-299", "clean Windows VM"},
        {"MG-302", "native actual GUI screenshot inventory"}, {"MG-314", "native measured task baseline"},
        {"MG-351", "optional actual hardware power-cut validation; simulated tests separate"},
        {"MG-375", "approved real Claude/Qwen full-song run"}, {"MG-429", "native GPU and remote desktop evidence"},
        {"MG-431", "native visual/interaction smoke"}, {"MG-496", "approved real Claude/Qwen smoke if needed"},
        {"MG-521", "actual MIDI input device"}, {"MG-523", "actual MIDI output device"},
        {"MG-526", "actual speaker/DAW validation as available"}, {"MG-540", "owner Narrator walkthrough"},
        {"MG-541", "owner accessibility walkthrough"}, {"MG-567", "clean machine transfer if available"},
        {"MG-569", "owner feedback/listening, optional"}, {"MG-571", "owner release approvals and real validation"},
        {"MG-579", "clean Windows VM and distribution rights"},
        {"MG-607", "approved real Claude and local Qwen connect run within the owner spend cap"},
        {"MG-608", "owner Narrator checks"}, {"MG-609", "owner visual review of native screenshots"},
        {"MG-642", "approved real Claude and local Qwen song and album production run within a new owner spend cap"},
    };
    return g;
}

const char* const NEXT_ACTION_NEW = "bind feature and execute actual SpecKit workflow";
const char* const ROUND6_PROPOSAL_KEYS[] = {"speckit_prompts", "paper_claims", "theme", "experiments",
                                            "evidence_expected", "files", "kind", "cost"};

// RoundCfg: commands.h (MG-840: shared with the round bootstrap dry run)

std::optional<RoundCfg> roundCfg(long long r, const Paths& P) {
    if (r == 4)
        return RoundCfg{4, 582, 610, 581, "autocreator.md",
                        "docs/lab/engineering/rounds/archive/autocreator-round3.md",
                        "docs/lab/engineering/rounds/round4/ledger-append.json",
                        "docs/lab/engineering/rounds/round4/round4-plan.md",
                        "midigenesis.round4.ledger_append_provenance", "", "mg_ledger validate",
                        "Round 4 (AI-first studio) owner authorized 2026-12-01; the 581 prior records are preserved "
                        "exactly as data (digest baseline_records_sha256 at baseline_revision); 29 new records "
                        "appended pending by `ledger.py extend --round 4`; never re-append.",
                        "", {"MG-611"}};
    if (r == 5)
        return RoundCfg{5, 612, 643, 611, "autocreator.md",
                        "docs/lab/engineering/rounds/archive/autocreator-round4.md",
                        "docs/lab/engineering/rounds/round5/ledger-append.json",
                        "docs/lab/engineering/rounds/round5/round5-plan.md",
                        "midigenesis.round5.ledger_append_provenance", "round4", "mg_ledger validate",
                        "Round 5 (full songs and albums with Claude and Qwen) owner approved 2026-12-03; the 611 "
                        "prior records (Round 4 owner amendment MG-611 included) are preserved exactly as data "
                        "(digest baseline_records_sha256 at baseline_revision); 32 new records appended pending by "
                        "`ledger.py extend --round 5`; never re-append.",
                        "", {}};
    if (r == 6) {
        std::vector<std::string> am;
        for (const auto& a : round6Amendments(P))
            for (const auto& i : a.ids)
                if (std::find(am.begin(), am.end(), i) == am.end()) am.push_back(i);
        return RoundCfg{6, 644, 827, 643, "docs/lab/engineering/autocreator.md",
                        "docs/lab/engineering/rounds/archive/autocreator-round5.md",
                        "docs/lab/engineering/rounds/round6/ledger-append.json", "docs/lab/round6/round6-plan.md",
                        "midigenesis.round6.ledger_append_provenance", "round5", "ctest --preset windows-msvc-release -R governance.round6_migration",
                        "Round 6 owner started after MG-643; the 643 prior records are preserved exactly as data "
                        "(digest baseline_records_sha256 at baseline_revision); 184 new records appended pending by "
                        "`ledger.py extend --round 6` with MG ids assigned in the proposal's mg_order; never "
                        "re-append.",
                        "docs/lab/engineering/rounds/round6/id-map.json", am};
    }
    if (r == 8) {
        // Four-digit chore 2026-12-09 (owner "Authorize the chore (Recommended)", round8-master-plan.md 12.1 item 1).
        // Round 8 takes every plan entry from MG-1000 up (four-digit ids, mgid.h); the prior records are the plan
        // entries below MG-1000, MG-001..MG-993 today (Round 6, its amendments and Round 7). MG-994..MG-999 stay
        // reserved by Round 7: a later Round 7 amendment may still take them (they then count as prior records), the
        // Round 8 path never allocates them. Nothing is appended by this declaration; `extend --round 8` stays a lead
        // step on the isolated branch.
        long long baseline = 0, last = mgid::kFourDigitFirst - 1;
        for (const auto& f : parseSpec(P)) {
            const auto n = mgid::number(f.id);
            if (!n) continue;
            if (*n < mgid::kFourDigitFirst) ++baseline;
            else if (*n <= mgid::kFourDigitPlanLast) last = std::max(last, *n);  // MG-3434: later ids are backlog
        }
        const long long count = last - mgid::kFourDigitFirst + 1;
        return RoundCfg{8, mgid::kFourDigitFirst, last, baseline,
                        "docs/lab/engineering/rounds/round8/round8-plan.md",
                        "docs/lab/engineering/autocreator.md",
                        "docs/lab/engineering/rounds/round8/ledger-append.json",
                        "docs/lab/engineering/rounds/round8/round8-master-plan.md",
                        "midigenesis.round8.ledger_append_provenance", "round6", "mg_ledger validate",
                        "Round 8 (owner OD-R8-14/15/16) with four-digit MG ids from MG-1000; the " +
                            std::to_string(baseline) +
                            " prior records are preserved exactly as data (digest baseline_records_sha256 at "
                            "baseline_revision); MG-994..MG-999 stay reserved by Round 7 and are never allocated by "
                            "Round 8; " + std::to_string(count) +
                            " new records appended pending by `mg_ledger extend --round 8`; never re-append.",
                        "", {}};
    }
    return std::nullopt;
}

// _strip_period(str(s).strip())
std::string stripPeriod(const std::string& s) {
    std::string t = strip(s);
    if (!t.empty() && t.back() == '.') t.pop_back();
    return t;
}

// build_record(e)
Value buildRecord(const PlanFeature& e) {
    Value r = emptyObject();
    r.set("id", Value::str(e.id));
    r.set("name", Value::str(e.name));
    r.set("phase", e.phase ? Value::str(*e.phase) : Value::null());
    Value preds = emptyArray();
    for (const auto& p : e.predecessors) preds.arr.push_back(Value::str(p));
    r.set("predecessors", std::move(preds));
    r.set("slug", e.hasPredecessors ? Value::str(e.slug) : Value::null());
    std::string n = e.id.substr(3);
    long long num = pyIntOfString(n);
    std::string nn = std::to_string(num);
    if (nn.size() < 3) nn = std::string(3 - nn.size(), '0') + nn;
    r.set("spec_path", Value::str("specs/" + nn + "-" + (e.hasPredecessors ? e.slug : std::string("None"))));
    r.set("scope", Value::str(stripPeriod(e.hasPredecessors ? e.scope : "")));
    r.set("acceptance", Value::str(stripPeriod(e.hasPredecessors ? e.acceptance : "")));
    r.set("state", Value::str("pending"));
    r.set("attempts", Value::integer(0));
    r.set("source_revision", Value::null());
    r.set("started_utc", Value::null());
    r.set("updated_utc", Value::null());
    r.set("checks", emptyArray());
    r.set("evidence", emptyArray());
    r.set("blocker", Value::null());
    r.set("divergence", Value::null());
    r.set("notes", emptyArray());
    Value rv = emptyObject();
    auto g = realGates().find(e.id);
    if (g != realGates().end()) {
        rv.set("state", Value::str("pending"));
        rv.set("scope", Value::str(g->second));
        rv.set("evidence", emptyArray());
        rv.set("note", Value::null());
    } else {
        rv.set("state", Value::str("not_applicable"));
    }
    r.set("real_validation", std::move(rv));
    r.set("next_action", Value::str(NEXT_ACTION_NEW));
    return r;
}

// _id_problems(got, expected, label)
std::vector<std::string> idProblems(const std::vector<std::string>& got, const std::vector<std::string>& expected,
                                    const std::string& label) {
    if (got == expected) return {};
    std::vector<std::string> errs;
    std::vector<std::pair<std::string, int>> seen;
    for (const auto& i : got) {
        auto it = std::find_if(seen.begin(), seen.end(), [&](const auto& p) { return p.first == i; });
        if (it == seen.end()) seen.emplace_back(i, 1);
        else ++it->second;
    }
    auto inSeen = [&](const std::string& i) {
        return std::any_of(seen.begin(), seen.end(), [&](const auto& p) { return p.first == i; });
    };
    for (const auto& i : expected)
        if (!inSeen(i)) errs.push_back(i + " missing from " + label);
    for (const auto& [i, n] : seen)
        if (n > 1) errs.push_back(i + " duplicate in " + label + " (" + std::to_string(n) + " times)");
    for (const auto& [i, n] : seen)
        if (std::find(expected.begin(), expected.end(), i) == expected.end()) {
            if (expected.empty()) throw PythonError("IndexError: list index out of range");
            errs.push_back(i + " unexpected in " + label + " (expected " + expected.front() + ".." + expected.back() + ")");
        }
    if (errs.empty()) {
        size_t k = 0;
        while (k < got.size() && k < expected.size() && got[k] == expected[k]) ++k;
        errs.push_back(got[k] + " out of order in " + label + " at position " + std::to_string(k + 1) + " (expected " +
                       expected[k] + ")");
    }
    return errs;
}

// proposal_notes(entry)
std::vector<std::string> proposalNotes(const Value& e) {
    std::vector<std::string> out = {"R6 id: " + pyItem(e, "r6").text};
    for (const char* k : ROUND6_PROPOSAL_KEYS) {
        const Value* v = e.find(k);
        if (!v) continue;
        out.push_back(std::string("R6 proposal ") + k + ": " + (v->isString() ? v->text : dumpCompact(*v, false, false)));
    }
    return out;
}

// id_map_notes(cfg, ids)
std::pair<std::map<std::string, std::vector<std::string>>, std::vector<std::string>>
idMapNotes(const RoundCfg& cfg, const std::vector<std::string>& ids, const Paths& P) {
    // The Round 6 id map is the resolved one (MG_ID_MAP_PATH or the default), so a pinned case reads the proposal notes
    // from the same id map as the plan entries (followups1206b: the working tree's MG-728 path edit leaked into the
    // pinned extend cases 13 and 17).
    fs::path p = cfg.idMap == "docs/lab/engineering/rounds/round6/id-map.json" ? P.idMap : pathFromUtf8(cfg.idMap);
    if (!p.is_absolute()) p = P.root / p;
    std::string err;
    auto m = readJson(p, pathToUtf8(p), err);
    if (!m) return {{}, {"id map " + cfg.idMap + " unreadable (" + err + ")"}};
    std::map<std::string, std::vector<std::string>> by;
    const Value* feats = pyGet(*m, "features");
    if (truthyOpt(feats)) {
        for (const Value& e : pyIter(*feats)) {
            if (!e.isObject()) continue;
            const Value* mgv = e.find("mg");
            if (mgv && (mgv->isArray() || mgv->isObject())) throw PythonError("TypeError: unhashable type");
            if (mgv && mgv->isString() && by.count(mgv->text))
                return {{}, {mgv->text + " appears twice in the Round " + std::to_string(cfg.round) + " id map"}};
            const Value* r6 = e.find("r6");
            if (mgv && mgv->isString() && r6 && r6->isString()) by[mgv->text] = proposalNotes(e);
        }
    }
    std::vector<std::string> errs;
    for (const auto& i : ids)
        if (!by.count(i)) errs.push_back(i + " is not in the Round " + std::to_string(cfg.round) + " id map");
    return {by, errs};
}

// MG-1001 (four-digit chore QA note b): canonical MG ids only (mgid.h), no leading zero, at most four digits.
bool mgIdAtLeast3(const std::string& s) { return mgid::isCanonical(s); }

// round_records(plan, prior_ids, cfg)
std::pair<std::vector<Value>, std::vector<std::string>> roundRecords(const std::vector<PlanFeature>& plan,
                                                                     const std::vector<Value>& priorIds,
                                                                     const RoundCfg& cfg, const Paths& P) {
    std::vector<std::string> errs;
    const size_t n = static_cast<size_t>(cfg.baseline);
    bool same = std::min(n, plan.size()) == priorIds.size();
    for (size_t i = 0; same && i < priorIds.size(); ++i) same = pyEq(priorIds[i], Value::str(plan[i].id));
    if (!same) errs.push_back("plan MG-001.." + mg(cfg.baseline) + " differ from the prior ledger IDs");
    const long long skipN = static_cast<long long>(cfg.amendments.size());
    std::vector<const PlanFeature*> entries;
    for (size_t i = n; i < plan.size(); ++i) {
        const auto& e = plan[i];
        if (std::find(cfg.amendments.begin(), cfg.amendments.end(), e.id) != cfg.amendments.end()) continue;
        if (mgIdAtLeast3(e.id) && pyIntOfString(e.id.substr(3)) > cfg.last + skipN) continue;
        entries.push_back(&e);
    }
    std::vector<std::string> got, expected;
    for (auto* e : entries) got.push_back(e->id);
    for (long long i = cfg.first; i <= cfg.last; ++i) expected.push_back(mg(i));
    if (cfg.round >= 8) {  // four-digit chore 2026-12-09: rounds from 8 on (rounds 4-6 unchanged)
        if (expected.empty()) {
            errs.push_back("the plan has no Round " + std::to_string(cfg.round) + " entry (" + mg(cfg.first) +
                           " and up)");
            return {{}, errs};
        }
        // a reserved id in the plan that is not a prior record (or that sits among the new entries) is refused
        std::set<std::string> prior;
        for (const auto& v : priorIds)
            if (v.isString()) prior.insert(v.text);
        std::set<std::string> said;
        auto refuse = [&](const std::string& id) {
            if (said.insert(id).second)
                errs.push_back(id + " is reserved by Round 7 (MG-994..MG-999); Round " + std::to_string(cfg.round) +
                               " never allocates it");
        };
        for (const auto& e : plan) {
            const auto num = mgid::number(e.id);
            if (num && mgid::isReserved(*num) && !prior.count(e.id)) refuse(e.id);
        }
        for (auto* e : entries) {
            const auto num = mgid::number(e->id);
            if (num && mgid::isReserved(*num)) refuse(e->id);
        }
    }
    auto ip = idProblems(got, expected, "the Round " + std::to_string(cfg.round) + " plan");
    errs.insert(errs.end(), ip.begin(), ip.end());
    std::set<std::string> known;
    for (const auto& v : priorIds) known.insert(pyHashKey(v));
    for (auto* e : entries) {
        if (!e->hasPredecessors) errs.push_back(e->id + " has no dependency line in the plan");
        for (const auto& p : e->predecessors)
            if (!known.count("S" + p))
                errs.push_back(e->id + ": predecessor " + p + " is unknown or not earlier in the plan");
        known.insert("S" + e->id);
    }
    std::map<std::string, std::vector<std::string>> notes;
    if (errs.empty() && !cfg.idMap.empty()) std::tie(notes, errs) = idMapNotes(cfg, got, P);
    if (!errs.empty()) return {{}, errs};
    std::vector<Value> records;
    for (auto* e : entries) {
        Value r = buildRecord(*e);
        Value nl = emptyArray();
        auto it = notes.find(e->id);
        if (it != notes.end())
            for (const auto& s : it->second) nl.arr.push_back(Value::str(s));
        r.set("notes", std::move(nl));
        records.push_back(std::move(r));
    }
    return {records, {}};
}

// build_manifest(records, cfg)
Value buildManifest(const std::vector<Value>& records, const RoundCfg& cfg) {
    Value m = emptyObject();
    m.set("format", Value::str(cfg.format));
    m.set("historical_count", Value::integer(cfg.baseline));
    m.set("new_count", Value::integer(static_cast<long long>(records.size())));
    m.set("cumulative_count", Value::integer(cfg.baseline + static_cast<long long>(records.size())));
    m.set("plan", Value::str(cfg.plan));
    m.set("owner_plan", Value::str(cfg.ownerPlan));
    m.set("warning", Value::str((cfg.round >= 8 ? std::string("Applied once by the lead with `mg_ledger extend --round ")
                                                : std::string("Applied once by the lead with `python scripts/ledger.py "
                                                              "extend --round ")) +
                                std::to_string(cfg.round) +
                                "`; never re-append. Historical entries are authoritative in .autonomy/ledger.json."));
    if (cfg.round >= 8) {  // four-digit chore 2026-12-09 (rounds 4-6 manifests unchanged)
        m.set("first_id", Value::str(mg(cfg.first)));
        m.set("reserved_ids", Value::str(mg(mgid::kReservedFirst) + ".." + mg(mgid::kReservedLast)));
    }
    Value f = emptyArray();
    f.arr = records;
    m.set("features", std::move(f));
    return m;
}

std::vector<Value> mgRange(long long from, long long to) {
    std::vector<Value> v;
    for (long long i = from; i <= to; ++i) v.push_back(Value::str(mg(i)));
    return v;
}

bool listEq(const std::vector<Value>& a, const std::vector<Value>& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (!pyEq(a[i], b[i])) return false;
    return true;
}

// plan_extend(d, plan, manifest, baseline_rev, cfg)
std::pair<std::optional<Value>, std::vector<std::string>> planExtend(const Value& d,
                                                                     const std::vector<PlanFeature>& plan,
                                                                     const Value& manifest,
                                                                     const std::string& baselineRev,
                                                                     const RoundCfg& cfg, const Paths& P) {
    const std::string key = "round" + std::to_string(cfg.round);
    const long long n = cfg.baseline;
    const std::string R = std::to_string(cfg.round);
    if (d.find(key))
        return {std::nullopt, {key + " already declared; the Round " + R + " records were appended already "
                                     "(never re-append)"}};
    std::vector<std::string> errs;
    std::vector<Value> ids;
    const Value* fv = pyGet(d, "features");
    if (fv)
        for (const Value& f : pyIter(*fv)) {
            const Value* id = pyGet(f, "id");
            ids.push_back(id ? *id : Value{});
        }
    std::vector<std::string> later;
    for (const auto& i : ids)
        if (i.isString() && mgIdAtLeast3(i.text) && pyIntOfString(i.text.substr(3)) >= cfg.first) later.push_back(i.text);
    if (!later.empty())
        errs.push_back(later.size() == 1 ? later[0] + " already in the ledger"
                                         : later.front() + ".." + later.back() + " already in the ledger (" +
                                               std::to_string(later.size()) + " records)");
    if (cfg.round >= 8) {  // four-digit chore 2026-12-09: a reserved plan id the ledger lacks is never Round 8's
        std::set<std::string> have;
        for (const auto& i : ids)
            if (i.isString()) have.insert(i.text);
        for (const auto& e : plan) {
            const auto num = mgid::number(e.id);
            if (num && mgid::isReserved(*num) && !have.count(e.id))
                errs.push_back(e.id + " is reserved by Round 7 (MG-994..MG-999); Round " + R + " never allocates it");
        }
    }
    if (later.empty() && !listEq(ids, mgRange(1, n)))
        errs.push_back("prior ledger is not MG-001.." + mg(n) + " in order (" + std::to_string(ids.size()) + " records)");
    if (!cfg.requiresRound.empty()) {
        const Value* rq = pyGet(d, cfg.requiresRound);
        if (!rq || !rq->isObject()) {
            errs.push_back(cfg.requiresRound + " is not declared; the prior round must be appended first");
        } else if (later.empty()) {
            auto am = round6Amendments(P);
            auto dt = declaredTotal(d, am);
            if (!dt || *dt != n)
                errs.push_back("the ledger declares " + (dt ? std::to_string(*dt) : std::string("None")) +
                               " records, expected " + std::to_string(n) + " before Round " + R);
        }
    }
    if (!errs.empty()) return {std::nullopt, errs};
    auto [records, rerrs] = roundRecords(plan, ids, cfg, P);
    if (!rerrs.empty()) return {std::nullopt, rerrs};
    Value want = buildManifest(records, cfg);
    for (const char* k : {"format", "historical_count", "new_count", "cumulative_count"}) {
        const Value* have = pyGet(manifest, k);
        if (!eqOpt(have, want.find(k)))
            errs.push_back(std::string("manifest ") + k + ": " + (have ? pyRepr(*have) : std::string("None")) +
                           ", expected " + pyRepr(*want.find(k)));
    }
    const Value* mfv = pyGet(manifest, "features");
    std::vector<Value> mf = truthyOpt(mfv) ? pyIter(*mfv) : std::vector<Value>{};
    std::vector<Value> mids, rids;
    for (const auto& f : mf) {
        const Value* id = pyGet(f, "id");
        mids.push_back(id ? *id : Value{});
    }
    for (const auto& r : records) rids.push_back(*r.find("id"));
    if (!listEq(mids, rids)) {
        errs.push_back("manifest records are not " + mg(cfg.first) + ".." + mg(cfg.last) + " in order");
    } else {
        for (size_t i = 0; i < mf.size(); ++i) {
            const Value& m = mf[i];
            const Value& r = records[i];
            if (canon(m) == canon(r)) continue;
            std::set<std::string> keys;
            for (const auto& x : m.obj) keys.insert(x.key);
            for (const auto& x : r.obj) keys.insert(x.key);
            std::vector<std::string> diff;
            Value none;
            for (const auto& k : keys) {
                const Value* a = m.find(k);
                const Value* b = r.find(k);
                if (canon(a ? *a : none) != canon(b ? *b : none)) diff.push_back(k);
            }
            errs.push_back(r.find("id")->text + " differs from manifest (" + joinStr(diff, ", ") + ")");
        }
    }
    if (!errs.empty()) return {std::nullopt, errs};
    const Value& feats = pyItem(d, "features");
    std::vector<std::string> before;
    for (const auto& f : feats.arr) before.push_back(canon(f));
    Value out = d;
    Value& of = itemMut(out, "features");
    for (const auto& r : records) of.arr.push_back(r);
    const std::string featCanon = canon(feats);
    if (featCanon.find("\xED\xA0") != std::string::npos || featCanon.find("\xED\xB0") != std::string::npos)
        throw PythonError("UnicodeEncodeError: surrogates not allowed");
    Value blk = emptyObject();
    blk.set("baseline_revision", Value::str(baselineRev));
    blk.set("baseline_count", Value::integer(n));
    blk.set("new_count", Value::integer(static_cast<long long>(records.size())));
    blk.set("baseline_records_sha256", Value::str(sha256Hex(featCanon)));
    blk.set("plan", Value::str(cfg.plan));
    blk.set("historical_plan", Value::str(cfg.historicalPlan));
    blk.set("append_manifest", Value::str(cfg.manifest));
    blk.set("owner_plan", Value::str(cfg.ownerPlan));
    blk.set("scope_note", Value::str(cfg.scopeNote));
    if (cfg.round >= 8) {  // four-digit chore 2026-12-09: ids no longer follow the count (MG-994..MG-999 skipped)
        blk.set("first_id", Value::str(mg(cfg.first)));
        blk.set("reserved_ids", Value::str(mg(mgid::kReservedFirst) + ".." + mg(mgid::kReservedLast)));
    }
    out.set(key, std::move(blk));
    for (const auto& e : validateLedger(out, P)) errs.push_back("validator: " + e);
    const Value& nf = *out.find("features");
    for (size_t i = 0; i < nf.arr.size() && i < before.size(); ++i)
        if (canon(nf.arr[i]) != before[i]) errs.push_back(pyStr(pyItem(nf.arr[i], "id")) + ": prior record would change");
    if (!errs.empty()) return {std::nullopt, errs};
    return {out, {}};
}

}  // namespace

// MG-840: the extend machinery for `mg_ledger round bootstrap dry-run` and `amend-round6` (thin wrappers,
// behaviour unchanged)
std::pair<std::vector<Value>, std::vector<std::string>> extendRoundRecords(const std::vector<PlanFeature>& plan,
                                                                           const std::vector<Value>& priorIds,
                                                                           const RoundCfg& cfg, const Paths& P) {
    return roundRecords(plan, priorIds, cfg, P);
}

// CR-19 (living backlog, `mg_ledger allocate`): the four-digit append configuration (thin wrapper, behaviour unchanged)
std::optional<RoundCfg> extendRoundCfg(long long round, const Paths& P) { return roundCfg(round, P); }

Value extendBuildManifest(const std::vector<Value>& records, const RoundCfg& cfg) {
    return buildManifest(records, cfg);
}

std::pair<std::optional<Value>, std::vector<std::string>> extendPlan(const Value& d, const std::vector<PlanFeature>& plan,
                                                                     const Value& manifest,
                                                                     const std::string& baselineRev,
                                                                     const RoundCfg& cfg, const Paths& P) {
    return planExtend(d, plan, manifest, baselineRev, cfg, P);
}

Value buildPlanRecord(const PlanFeature& e) {
    return buildRecord(e);
}

std::pair<std::map<std::string, std::vector<std::string>>, std::vector<std::string>>
roundIdMapNotes(const RoundCfg& cfg, const std::vector<std::string>& ids, const Paths& P) {
    return idMapNotes(cfg, ids, P);
}

std::optional<Value> readJsonFile(const fs::path& p, const std::string& shown, std::string& err) {
    return readJson(p, shown, err);
}

int cmdExtend(const Paths& P, const ExtendArgs& a) {
    auto cfgOpt = roundCfg(a.round, P);
    if (!cfgOpt) {
        std::fprintf(stderr, "extend: only --round 4, 5, 6 or 8 is supported (got %lld)\n", a.round);
        return 2;
    }
    const RoundCfg& cfg = *cfgOpt;
    // owner decision 97: extend compares full historical records; an archived ledger is refused before any work
    if (const auto bytes = readIfPresent(P.ledger)) {
        bool archived = false;
        try {
            archived = hasArchivedRows(parse(*bytes));
        } catch (const std::exception&) {
            // an unreadable ledger is reported by extend itself, as before
        }
        if (archived) {
            printLine("REFUSED extend: the ledger holds archived rows; extend reads full records (restore them first)");
            return 1;
        }
    }
    const std::string manShown = (a.manifest && !a.manifest->empty())
                                     ? pyPathStr(*a.manifest)
                                     : pyPathStr(pathToUtf8(P.root) + "/" + cfg.manifest);
    const fs::path manPath = (a.manifest && !a.manifest->empty()) ? pathFromUtf8(*a.manifest) : P.root / pathFromUtf8(cfg.manifest);
    const std::vector<PlanFeature> plan = parseSpec(P);
    if (a.writeManifest || a.checkManifest) {
        std::vector<Value> prior = mgRange(1, cfg.baseline);
        auto [records, errs] = roundRecords(plan, prior, cfg, P);
        for (const auto& e : errs) printArgs({"REFUSED", e});
        if (!errs.empty()) return 1;
        Value man = buildManifest(records, cfg);
        const std::string text = dumpIndent2(man) + "\n";
        if (a.writeManifest) {
            std::error_code ec;
            fs::create_directories(manPath.parent_path(), ec);
            if (!writeFileBytes(manPath, text)) throw PythonError("OSError: cannot write the manifest");
            printLine("wrote " + manShown + " (" + std::to_string(records.size()) + " records)");
            return 0;
        }
        std::string err;
        auto cur = readJson(manPath, manShown, err);
        if (!cur) {
            printLine("STALE " + manShown + ": unreadable (" + err + ")");
            return 1;
        }
        if (canon(*cur) != canon(man)) {
            printLine("STALE " + manShown + " differs from the plan; run `mg_ledger extend --round " +
                      std::to_string(cfg.round) + " --write-manifest`");
            return 1;
        }
        printLine("manifest up to date (" + std::to_string(records.size()) + " records)");
        return 0;
    }
    std::vector<std::string> errs;
    std::string err;
    Value manifest = emptyObject();
    if (auto m = readJson(manPath, manShown, err)) manifest = std::move(*m);
    else errs.push_back("manifest " + manShown + " unreadable (" + err + ")");
    auto [rc, rev] = gitRunLocale(P.root, {"rev-parse", "--verify", "--quiet", a.baselineRev + "^{commit}"});
    if (rc != 0 || rev.empty()) errs.push_back("baseline revision " + a.baselineRev + " not found");
    LoadedLedger L = loadLedger(P.ledger);
    // uncommitted_change(LEDGER, current, committed): only for the repository ledger
    std::error_code ec;
    if (fs::weakly_canonical(P.ledger, ec) == fs::weakly_canonical(P.root / ".autonomy" / "ledger.json", ec)) {
        ProcessResult shown = runGit(P.root, {"show", "HEAD:.autonomy/ledger.json"});
        auto cur = readFileBytes(P.ledger);
        bool changed = true;
        if (shown.rc == 0 && cur) {
            std::string c = shown.out, out;
            for (size_t i = 0; i < c.size(); ++i) {
                if (c[i] == '\r' && i + 1 < c.size() && c[i + 1] == '\n') continue;
                out.push_back(c[i]);
            }
            changed = decodeUtf8Replace(out) != decodeUtf8Replace(universalNewlines(*cur));
        }
        if (changed)
            errs.push_back("repository ledger has uncommitted changes; commit it first so the baseline revision "
                           "reproduces it");
    }
    std::optional<Value> out;
    if (errs.empty()) std::tie(out, errs) = planExtend(L.doc, plan, manifest, rev, cfg, P);
    if (!errs.empty()) {
        for (const auto& e : errs) printArgs({"REFUSED", e});
        printLine("extend refused (" + std::to_string(errs.size()) + " problem(s)); nothing written");
        return 1;
    }
    const Value& nf = *out->find("features");
    const size_t newCount = nf.arr.size() - static_cast<size_t>(cfg.baseline);
    const std::string span = pyStr(pyItem(nf.arr[static_cast<size_t>(cfg.baseline)], "id")) + ".." +
                             pyStr(pyItem(nf.arr.back(), "id"));
    if (a.dryRun) {
        printLine("dry run: would append " + std::to_string(newCount) + " records (" + span + "); nothing written");
        if (cfg.round >= 8)  // four-digit chore 2026-12-09: the declaration that the append would add, baseline digest included
            printLine("dry run: round" + std::to_string(cfg.round) + " declaration " +
                      dumpCompact(*out->find("round" + std::to_string(cfg.round)), false, false));
        return 0;
    }
    saveLedger(P.ledger, *out, L.crlf, nowIso());
    printLine("extended round " + std::to_string(cfg.round) + ": " + std::to_string(newCount) + " records appended (" +
              span + "); " + std::to_string(cfg.baseline) + " prior records unchanged");
    printLine(std::string("next: mg_ledger evidence; mg_ledger owner-review --write; ") +
              cfg.audit);  // MG-867: the audit command itself (round 3-5 audits retired)
    return 0;
}

// ------------------------------------------------------------------------------- current, real, summary (MG-870)
// MG-870 (MG-869b): the last ledger.py commands with a caller, ported when scripts/ledger.py was deleted. Same
// behaviour as cmd_current, cmd_real and cmd_summary (messages, refusals, exit codes).

int cmdCurrent(const Paths& P, const std::string& id) {
    LoadedLedger L = loadLedger(P.ledger);
    findFeature(L.doc, id);
    L.doc.set("current", Value::str(id));
    saveLedger(P.ledger, L.doc, L.crlf, nowIso());
    return 0;
}

int cmdReal(const Paths& P, const RealArgs& a) {
    LoadedLedger L = loadLedger(P.ledger);
    Value& f = findFeature(L.doc, a.id);
    if (isArchivedRow(f)) {  // owner decision 97
        printLine("REFUSED " + a.id + ": archived pass row; restore the full row first (mg_ledger restore " + a.id + ")");
        return 1;
    }
    Value* rv = f.find("real_validation");
    if (!rv) throw PythonError("KeyError: 'real_validation'");
    if (!rv->isObject()) throw PythonError("TypeError: real_validation is not a dict");
    const Value* st = rv->find("state");
    if (st && pyEq(*st, Value::str("not_applicable"))) throw PythonError(a.id + " has no real-validation sub-gate");
    rv->set("state", Value::str(a.state));
    if (a.note && !a.note->empty()) rv->set("note", Value::str(*a.note));
    if (a.evidence && !a.evidence->empty()) {
        std::error_code ec;
        fs::path ev = fs::weakly_canonical(fs::absolute(pathFromUtf8(*a.evidence), ec), ec);
        fs::path root = fs::weakly_canonical(fs::absolute(P.root, ec), ec);
        fs::path rel = ev.lexically_relative(root);
        const std::string relText = pathToUtf8(rel);
        if (rel.empty() || relText == ".." || relText.rfind("..", 0) == 0)
            throw PythonError("ValueError: " + *a.evidence + " is not in the subpath of the repository root");
        std::string relPosix = relText;
        std::replace(relPosix.begin(), relPosix.end(), '\\', '/');
        auto digest = sha256File(ev);
        if (!digest) throw PythonError("FileNotFoundError: " + *a.evidence);
        Value* evs = rv->find("evidence");
        if (!evs || !evs->isArray()) throw PythonError("KeyError: 'evidence'");
        Value kept = emptyArray();
        for (const Value& e : evs->arr) {
            const Value* p = e.isObject() ? e.find("path") : nullptr;
            if (p && pyEq(*p, Value::str(relPosix))) continue;
            kept.arr.push_back(e);
        }
        Value entry = emptyObject();
        entry.set("kind", Value::str(a.kind));
        entry.set("path", Value::str(relPosix));
        entry.set("sha256", Value::str(*digest));
        kept.arr.push_back(std::move(entry));
        rv->set("evidence", std::move(kept));
    }
    std::vector<std::string> errs;
    const std::string prefix = a.id + ":";
    for (auto& e : validateLedger(L.doc, P))
        if (e.compare(0, prefix.size(), prefix) == 0) errs.push_back(e);
    if (!errs.empty()) {
        for (const auto& e : errs) printLine("REFUSED " + e);
        return 1;
    }
    saveLedger(P.ledger, L.doc, L.crlf, nowIso());
    return 0;
}

namespace {
// json.dumps(counts, sort_keys=True) of a str -> int dict
std::string countsJson(const std::map<std::string, long long>& counts) {
    std::string s = "{";
    bool first = true;
    for (const auto& [k, n] : counts) {
        s += (first ? "" : ", ") + dumpCompact(Value::str(k), false, true) + ": " + std::to_string(n);
        first = false;
    }
    return s + "}";
}
std::string stateKey(const Value* v) {
    if (!v) throw PythonError("KeyError: 'state'");
    if (!v->isString()) throw PythonError("TypeError: '<' not supported between a state and a str");
    return v->text;
}
}  // namespace

int cmdSummary(const Paths& P) {
    LoadedLedger L = loadLedger(P.ledger);
    const Value& feats = pyItem(L.doc, "features");
    if (!feats.isArray()) throw PythonError("TypeError: features is not a list");
    std::map<std::string, long long> counts, real;
    for (const Value& f : feats.arr) ++counts[stateKey(pyGet(f, "state"))];
    for (const Value& f : feats.arr) {
        const Value* rv = pyGet(f, "real_validation");
        if (!rv) throw PythonError("KeyError: 'real_validation'");
        ++real[stateKey(pyGet(*rv, "state"))];
    }
    printArgs({"current:", pyStr(pyItem(L.doc, "current"))});
    const std::vector<PlanFeature> plan = parseSpec(P);
    std::vector<std::string> planned;
    for (size_t i = feats.arr.size(); i < plan.size(); ++i) planned.push_back(plan[i].id);
    if (!planned.empty()) {
        std::set<std::string> amended;
        for (const auto& a : round6Amendments(P))
            for (const auto& i : a.ids) amended.insert(i);
        const bool allAmended =
            std::all_of(planned.begin(), planned.end(), [&](const std::string& i) { return amended.count(i) > 0; });
        printLine("planned, not appended: " + planned.front() + ".." + planned.back() + " (" +
                  std::to_string(planned.size()) + "); the lead appends them with " +
                  (allAmended ? "`amend-round6`" : "`extend`"));
    }
    printArgs({"states:", countsJson(counts)});
    printArgs({"real-validation:", countsJson(real)});
    return 0;
}


// ------------------------------------------------------------------------------------------- MG-1001 id helpers

long long ledgerIdNumber(const std::string& id) {
    const auto n = mgid::number(id);
    return n ? *n : -1;
}

std::vector<std::string> laterIdOrdering(const std::string& scope) {
    static const std::string kMarker = "Later-id ordering (kept out of the Dependency line):";
    std::vector<std::string> out;
    const size_t at = scope.find(kMarker);
    if (at == std::string::npos) return out;
    size_t i = at + kMarker.size();
    // a list of ids separated by ", " (or " and "), ended by the first other text
    while (true) {
        while (i < scope.size() && (scope[i] == ' ' || scope[i] == ',')) ++i;
        if (scope.compare(i, 4, "and ") == 0) i += 4;
        if (scope.compare(i, 3, "MG-") != 0) break;
        size_t e = i + 3;
        while (e < scope.size() && scope[e] >= '0' && scope[e] <= '9') ++e;
        const std::string id = scope.substr(i, e - i);
        if (!mgid::isCanonical(id)) break;
        out.push_back(id);
        i = e;
    }
    return out;
}


bool laterIdSoft(const std::string& scope, const std::string& pred) {
    return scope.find(pred + " (soft") != std::string::npos;
}

std::vector<LaterIdEdge> laterIdEdges(const Value& features) {
    std::map<std::string, std::vector<std::string>> graph;  // feature -> features it waits on
    std::vector<LaterIdEdge> edges;
    if (!features.isArray()) return edges;
    for (const Value& f : features.arr) {
        const Value* id = f.isObject() ? f.find("id") : nullptr;
        if (!id || !id->isString()) continue;
        auto& g = graph[id->text];
        if (const Value* p = f.find("predecessors"); p && p->isArray())
            for (const Value& x : p->arr)
                if (x.isString()) g.push_back(x.text);
        const Value* sc = f.find("scope");
        if (!sc || !sc->isString()) continue;
        for (const auto& to : laterIdOrdering(sc->text)) edges.push_back({id->text, to, laterIdSoft(sc->text, to), true});
    }
    for (const auto& e : edges)
        if (!e.soft) graph[e.from].push_back(e.to);
    auto reaches = [&](const std::string& from, const std::string& target) {
        std::set<std::string> seen;
        std::vector<std::string> todo{from};
        while (!todo.empty()) {
            std::string u = todo.back();
            todo.pop_back();
            if (u == target) return true;
            if (!seen.insert(u).second) continue;
            if (auto it = graph.find(u); it != graph.end())
                for (const auto& v : it->second) todo.push_back(v);
        }
        return false;
    };
    // a soft ordering edge whose predecessor already waits on the feature is not enforced (it would deadlock both);
    // every other soft edge is enforced like a hard one
    for (auto& e : edges) {
        if (!e.soft) continue;
        if (reaches(e.to, e.from)) e.enforced = false;
        else graph[e.from].push_back(e.to);
    }
    return edges;
}

bool laterIdCycle(const Value& features, const std::string& from, const std::string& to) {
    std::map<std::string, std::vector<std::string>> graph;
    for (const Value& f : features.arr) {
        const Value* id = f.isObject() ? f.find("id") : nullptr;
        if (!id || !id->isString()) continue;
        if (const Value* p = f.find("predecessors"); p && p->isArray())
            for (const Value& x : p->arr)
                if (x.isString()) graph[id->text].push_back(x.text);
    }
    for (const auto& e : laterIdEdges(features))
        if (e.enforced) graph[e.from].push_back(e.to);
    std::set<std::string> seen;
    std::vector<std::string> todo{to};
    while (!todo.empty()) {
        std::string u = todo.back();
        todo.pop_back();
        if (u == from) return true;
        if (!seen.insert(u).second) continue;
        if (auto it = graph.find(u); it != graph.end())
            for (const auto& v : it->second) todo.push_back(v);
    }
    return false;
}

}  // namespace mgledger
