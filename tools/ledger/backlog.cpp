// CR-19 (living backlog, steer.md section 4): `mg_ledger backlog` (a read-only view of the open features) and
// `mg_ledger allocate` (the next free MG id; dry run by default). See backlog.h for the command forms.
// Standard C++20 only (portable rule, owner 2026-12-04); no Qt, no mg_core.
#include "backlog.h"

#include "archive.h"
#include "clock.h"
#include "commands.h"
#include "json.h"
#include "mgid.h"
#include "pyfmt.h"
#include "start_labels.h"
#include "text.h"
#include "validate.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace mgledger {

namespace {

const std::string kEmDash = "\xE2\x80\x94";  // U+2014, the plan heading separator
const char* const kBacklogPlanRel = "docs/lab/engineering/backlog/plan.md";
const char* const kBacklogNote =
    "MG-3434, owner decision 2026-12-12 via the PM ('Commit now, retire after'): one consolidated backlog. Records from "
    "first_id on are backlog records allocated by `mg_ledger allocate`; no append manifest lists them.";
const char* const kBacklogPlanHeader =
    "# Backlog plan entries\n\n"
    "Plan entries of the features allocated with `mg_ledger allocate --apply`, one per id, in id order. The ledger "
    "parser and `mg_ledger bind` read them after the earlier plans. Allocated entries are never edited or removed; "
    "later work gets a new id or an `amendments/NNN.md` file.\n\n";

// Raw UTF-8 to stdout (the view carries ledger text as is, whatever the console code page).
void out(const std::string& s) {
    std::fwrite(s.data(), 1, s.size(), stdout);
    std::fputc('\n', stdout);
}

int usageError(const std::string& cmd, const std::string& why) {
    std::fprintf(stderr, "mg_ledger %s: %s\n", cmd.c_str(), why.c_str());
    return 2;
}

struct Args {
    std::map<std::string, std::string> opts;
    std::set<std::string> flags;
};

// --opt VALUE, --opt=VALUE and flags; no positionals.
std::optional<Args> parseArgs(const std::vector<std::string>& rest, const std::set<std::string>& valueOpts,
                              const std::set<std::string>& flagOpts, std::string& why) {
    Args a;
    for (size_t i = 0; i < rest.size(); ++i) {
        std::string name = rest[i], val;
        const size_t eq = name.find('=');
        const bool hasEq = name.rfind("--", 0) == 0 && eq != std::string::npos;
        if (hasEq) {
            val = name.substr(eq + 1);
            name = name.substr(0, eq);
        }
        if (valueOpts.count(name)) {
            if (!hasEq) {
                if (i + 1 >= rest.size()) {
                    why = "argument " + name + ": expected one argument";
                    return std::nullopt;
                }
                val = rest[++i];
            }
            a.opts[name] = val;
        } else if (flagOpts.count(name) && !hasEq) {
            a.flags.insert(name);
        } else {
            why = "unrecognized argument " + rest[i];
            return std::nullopt;
        }
    }
    return a;
}

std::string str(const Value* v) { return v && v->isString() ? v->text : std::string(); }

std::string trimmed(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t')) ++b;
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t')) --e;
    return s.substr(b, e - b);
}

// "Group G20 (Wave 4)" -> "G20"
std::string groupLabel(const std::string& scope) {
    for (size_t p = scope.find("Group G"); p != std::string::npos; p = scope.find("Group G", p + 1)) {
        size_t e = p + 7;
        while (e < scope.size() && scope[e] >= '0' && scope[e] <= '9') ++e;
        if (e == p + 7) continue;
        while (e < scope.size() && scope[e] >= 'a' && scope[e] <= 'z') ++e;
        return scope.substr(p + 6, e - (p + 6));
    }
    return {};
}

// "Start: after research's T6 verdict. Files: ..." -> "after research's T6 verdict"
std::string startLabel(const std::string& scope) {
    const size_t p = scope.find("Start: ");
    if (p == std::string::npos) return {};
    const size_t b = p + 7;
    size_t e = scope.find(". ", b);
    std::string s = scope.substr(b, e == std::string::npos ? std::string::npos : e - b);
    while (!s.empty() && (s.back() == '.' || s.back() == ' ')) s.pop_back();
    return s;
}

std::string orDash(const std::string& s) { return s.empty() ? std::string("-") : s; }

// Tabs and line ends inside a field would break the row.
std::string cell(std::string s) {
    for (char& c : s)
        if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    return orDash(s);
}

const Value& featuresOf(const Value& doc) {
    const Value* f = doc.find("features");
    if (!f || !f->isArray()) throw PythonError("TypeError: features is not a list");
    return *f;
}

// The next free id after `highest`: highest + 1, past the reserved MG-994..MG-999.
long long nextAfter(long long highest) {
    long long n = highest + 1;
    if (mgid::isReserved(n)) n = mgid::kReservedLast + 1;
    return n;
}

long long highestId(const Value& feats, const std::vector<PlanFeature>& plan) {
    long long hi = 0;
    for (const Value& f : feats.arr)
        if (auto n = mgid::number(str(f.find("id")))) hi = std::max(hi, *n);
    for (const auto& e : plan)
        if (auto n = mgid::number(e.id)) hi = std::max(hi, *n);
    return hi;
}

std::string relShown(const Paths& P, const fs::path& p) {
    std::error_code ec;
    fs::path r = fs::relative(p, P.root, ec);
    std::string s = (ec || r.empty() || r.native().rfind(fs::path("..").native(), 0) == 0) ? pathToUtf8(p)
                                                                                             : pathToUtf8(r);
    std::replace(s.begin(), s.end(), '\\', '/');
    return s;
}

// ---- one allocate entry, shared by `allocate --apply` and `allocate --from-tsv` (chore ledger-batch-amend)
struct EntryIn {
    std::string name, slug, deps, scope, acceptance, phase;
    std::optional<std::string> note;  // checked when set
};

struct EntryOut {
    std::string name, scope, acceptance, phase, slug, depLine;
};

// The argument checks of `allocate` for the entry of `id`; problems go to errs in the order the single command
// reports them. `have` holds the ids of the ledger records the deps may name.
EntryOut checkEntry(const std::string& id, const EntryIn& in, const std::set<std::string>& have,
                    std::vector<std::string>& errs) {
    auto oneLine = [&](const char* k, const std::string& v) {
        if (trimmed(v).empty()) errs.push_back(std::string(k) + " is empty");
        if (v.find('\n') != std::string::npos || v.find('\r') != std::string::npos)
            errs.push_back(std::string(k) + " must be one line");
        if (v.find("**") != std::string::npos) errs.push_back(std::string(k) + " must not contain **");
    };
    auto noPeriod = [](std::string s) {
        s = trimmed(s);
        while (!s.empty() && s.back() == '.') s.pop_back();
        return trimmed(s);
    };
    EntryOut e;
    e.name = trimmed(in.name);
    e.scope = noPeriod(in.scope);
    e.acceptance = noPeriod(in.acceptance);
    e.phase = trimmed(in.phase);
    oneLine("--name", e.name);
    oneLine("--scope", e.scope);
    oneLine("--acceptance", e.acceptance);
    oneLine("--phase", e.phase);
    if (e.name.find(" " + kEmDash + " ") != std::string::npos) errs.push_back("--name must not contain \" \xE2\x80\x94 \"");
    if (in.note) oneLine("--note", *in.note);
    // slug: [a-z0-9-]+, prefixed with the id ("mg-1143-") when it is not already
    e.slug = trimmed(in.slug);
    std::string lowerId = id;
    std::transform(lowerId.begin(), lowerId.end(), lowerId.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? char(c - 'A' + 'a') : c; });
    if (e.slug.rfind(lowerId + "-", 0) != 0) e.slug = lowerId + "-" + e.slug;
    if (e.slug.size() <= lowerId.size() + 1 ||
        !std::all_of(e.slug.begin(), e.slug.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'; }))
        errs.push_back("--slug must be lower-case letters, digits and '-' (got " + e.slug + ")");
    // deps: "none" or ids of existing ledger records, comma separated
    std::vector<std::string> deps;
    const std::string depText = trimmed(in.deps);
    if (depText != "none") {
        size_t s = 0;
        for (;;) {
            const size_t c = depText.find(',', s);
            const std::string d = trimmed(depText.substr(s, c == std::string::npos ? std::string::npos : c - s));
            if (!mgid::isCanonical(d)) errs.push_back("--deps: " + (d.empty() ? std::string("empty id") : d) + " is not an MG id");
            else if (!have.count(d)) errs.push_back("--deps: " + d + " is not in the ledger");
            else if (std::find(deps.begin(), deps.end(), d) != deps.end()) errs.push_back("--deps: " + d + " named twice");
            else deps.push_back(d);
            if (c == std::string::npos) break;
            s = c + 1;
        }
    }
    for (const auto& d : deps) e.depLine += (e.depLine.empty() ? "" : ", ") + d;
    if (e.depLine.empty()) e.depLine = "none";
    return e;
}

// The last "### Phase — " heading of the plan text ("" when there is none).
std::string lastPhaseOf(const std::string& plan) {
    std::string lastPhase;
    const std::string tag = "### Phase " + kEmDash + " ";
    for (size_t p = plan.find(tag); p != std::string::npos; p = plan.find(tag, p + 1)) {
        if (p != 0 && plan[p - 1] != '\n') continue;
        size_t e = plan.find('\n', p);
        lastPhase = trimmed(plan.substr(p + tag.size(), e == std::string::npos ? std::string::npos : e - p - tag.size()));
        if (!lastPhase.empty() && lastPhase.back() == '\r') lastPhase.pop_back();
    }
    return lastPhase;
}

// The plan text of the entry (a phase heading first when the phase changes).
std::string entryText(const std::string& id, const EntryOut& e, const std::string& lastPhase) {
    std::string entry;
    if (lastPhase != e.phase) entry += "### Phase " + kEmDash + " " + e.phase + "\n\n";
    entry += "#### " + id + " " + kEmDash + " " + e.name + "\n\n**Dependency:** " + e.depLine + ". **Spec slug:** " +
             e.slug + ". **Scope:** " + e.scope + ". **Acceptance:** " + e.acceptance + ".\n";
    return entry;
}

// The bytes appended to the plan for the entry: a blank line before it, in the plan's line ending form.
std::string appendText(const std::string& planBytes, const std::string& entry, bool crlf) {
    std::string lead;
    if (planBytes.empty() || (planBytes.size() >= 2 && planBytes.compare(planBytes.size() - 2, 2, "\n\n") == 0) ||
        (planBytes.size() >= 4 && planBytes.compare(planBytes.size() - 4, 4, "\r\n\r\n") == 0))
        lead = "";
    else if (planBytes.back() == '\n')
        lead = "\n";
    else
        lead = "\n\n";
    std::string add = lead + entry;
    if (crlf) {
        std::string t;
        for (char c : add) {
            if (c == '\n') t += "\r\n";
            else t.push_back(c);
        }
        add = t;
    }
    return add;
}

// The validator problems of `after` that `before` did not have (multiset difference), as refusal lines.
std::vector<std::string> addedViolations(const std::vector<std::string>& before, const std::vector<std::string>& after) {
    std::multiset<std::string> old(before.begin(), before.end());
    std::vector<std::string> added;
    for (const auto& e : after) {
        auto it = old.find(e);
        if (it != old.end()) old.erase(it);
        else added.push_back("validator: " + e);
    }
    return added;
}

// Tab-separated rows of a batch file: blank lines and lines starting with '#' are skipped, a CR before the LF dropped.
// Each row keeps its 1-based line number. Nothing is returned, with the reason in `why`, when the file cannot be read or
// is not valid UTF-8 (a Windows-1252 dash would otherwise be stored damaged).
std::optional<std::vector<std::pair<size_t, std::vector<std::string>>>> readTsv(const fs::path& p, std::string& why) {
    const auto bytes = readFileBytes(p);
    if (!bytes) {
        why = "cannot read " + pathToUtf8(p);
        return std::nullopt;
    }
    std::vector<std::pair<size_t, std::vector<std::string>>> rows;
    size_t b = 0, lineNo = 0;
    while (b < bytes->size()) {
        size_t e = bytes->find('\n', b);
        if (e == std::string::npos) e = bytes->size();
        std::string line = bytes->substr(b, e - b);
        b = e + 1;
        ++lineNo;
        if (!decodeUtf8Strict(line)) {
            why = pathToUtf8(p) + " line " + std::to_string(lineNo) +
                  " is not valid UTF-8; save the file as UTF-8 and retry; nothing written";
            return std::nullopt;
        }
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trimmed(line).empty() || line[0] == '#') continue;
        std::vector<std::string> f;
        size_t s = 0;
        for (;;) {
            const size_t t = line.find('\t', s);
            f.push_back(line.substr(s, t == std::string::npos ? std::string::npos : t - s));
            if (t == std::string::npos) break;
            s = t + 1;
        }
        rows.emplace_back(lineNo, std::move(f));
    }
    return rows;
}

}  // namespace

namespace {

const char* const kViewRel = "tests/resources/generated/engineering/backlog/backlog.md";

struct Row {
    std::string id, state, preds, open, group, start, name;
};

struct View {
    std::vector<Row> rows;
    std::map<std::string, long long> counts;
    size_t total = 0;
};

View collect(const Value& doc, const std::optional<std::string>& stateOpt) {
    const Value& feats = featuresOf(doc);
    View v;
    v.total = feats.arr.size();
    std::map<std::string, std::string> stateOf;
    for (const Value& f : feats.arr) stateOf[str(f.find("id"))] = str(f.find("state"));
    std::vector<const Value*> sel;
    for (const Value& f : feats.arr) {
        const std::string st = str(f.find("state"));
        if (stateOpt ? st == *stateOpt : st != "pass") sel.push_back(&f);
    }
    std::stable_sort(sel.begin(), sel.end(), [](const Value* x, const Value* y) {
        return mgid::number(str(x->find("id"))).value_or(1LL << 40) < mgid::number(str(y->find("id"))).value_or(1LL << 40);
    });
    for (const Value* f : sel) {
        Row r;
        if (const Value* pv = f->find("predecessors"); pv && pv->isArray())
            for (const Value& p : pv->arr) {
                const std::string id = str(&p);
                r.preds += (r.preds.empty() ? "" : ",") + id;
                auto it = stateOf.find(id);
                if (it == stateOf.end() || it->second != "pass") r.open += (r.open.empty() ? "" : ",") + id;
            }
        const std::string scope = str(f->find("scope"));
        r.id = str(f->find("id"));
        r.state = str(f->find("state"));
        r.group = groupLabel(scope);
        r.start = startLabel(scope);
        r.name = str(f->find("name"));
        ++v.counts[r.state];
        v.rows.push_back(std::move(r));
    }
    return v;
}

std::string countsText(const View& v) {
    std::string by;
    for (const auto& [k, n] : v.counts) by += (by.empty() ? "" : ", ") + k + " " + std::to_string(n);
    return by;
}

// Markdown table cell: one line, pipes escaped, "-" when empty.
std::string mdCell(std::string s) {
    std::string t;
    for (char c : cell(std::move(s))) {
        if (c == '|') t += "\\|";
        else t.push_back(c);
    }
    return t;
}

std::string spaced(const std::string& list) {
    std::string t;
    for (char c : list) {
        t.push_back(c);
        if (c == ',') t.push_back(' ');
    }
    return t;
}

// The generated page (LF line ends, no time stamp, so it changes only when the ledger's open features do).
std::string renderView(const View& v) {
    std::string t;
    t += "# Backlog\n\n";
    t += "Generated by `mg_ledger backlog --write` from `.autonomy/ledger.json`, the only status record. Do not edit "
         "it by hand: CTest `governance.backlog_view` (`mg_ledger backlog --check`) fails when it differs from the "
         "ledger. Proposals that have no MG id yet stay in the unallocated section of "
         "`docs/lab/engineering/backlog.md`; new ids come only from `mg_ledger allocate`.\n\n";
    t += "**Open features:** " + std::to_string(v.rows.size()) + " of " + std::to_string(v.total) +
         (v.counts.empty() ? "" : " (" + countsText(v) + ")") + ".\n\n";
    t += "Open predecessors are the predecessors that have not passed. Group and start labels come from each "
         "feature's scope text (\"Group Gnn\", \"Start: ...\").\n\n";
    t += "| ID | State | Predecessors | Open predecessors | Group | Start | Name |\n";
    t += "|---|---|---|---|---|---|---|\n";
    for (const Row& r : v.rows)
        t += "| " + mdCell(r.id) + " | " + mdCell(r.state) + " | " + mdCell(spaced(r.preds)) + " | " +
             mdCell(spaced(r.open)) + " | " + mdCell(r.group) + " | " + mdCell(r.start) + " | " + mdCell(r.name) +
             " |\n";
    return t;
}

std::string lfOnly(const std::string& s) {
    std::string t;
    t.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i)
        if (!(s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n')) t.push_back(s[i]);
    return t;
}

// MG-1143 (CR-08): sort key of an id: the number after "MG-", then the suffix ("MG-869b" after "MG-869").
std::pair<long long, std::string> idKey(const std::string& id) {
    if (id.rfind("MG-", 0) != 0) return {1LL << 40, id};
    size_t e = 3;
    long long n = 0;
    while (e < id.size() && id[e] >= '0' && id[e] <= '9') n = n * 10 + (id[e++] - '0');
    if (e == 3) return {1LL << 40, id};
    return {n, id.substr(e)};
}

// MG-1143 (CR-08): graph closure as premerge sees it (MG-1001): an open id is graph-closed when every predecessor has
// passed and every enforced later-id edge from it points at a passed feature (soft edges that are not enforced are
// ignored). Returns the first open predecessor, or "" when the id is graph-closed.
std::string firstOpenPredecessor(const Value& f, const std::map<std::string, std::string>& stateOf,
                                 const std::vector<LaterIdEdge>& edges) {
    auto passed = [&](const std::string& id) {
        auto it = stateOf.find(id);
        return it != stateOf.end() && it->second == "pass";
    };
    const std::string id = str(f.find("id"));
    if (const Value* pv = f.find("predecessors"); pv && pv->isArray())
        for (const Value& p : pv->arr)
            if (!passed(str(&p))) return str(&p);
    for (const auto& e : edges)
        if (e.enforced && e.from == id && !passed(e.to)) return e.to;
    return {};
}

std::string jsonStr(const std::string& s) {
    std::string t = "\"";
    for (unsigned char c : s) {
        if (c == '"') t += "\\\"";
        else if (c == '\\') t += "\\\\";
        else if (c < 0x20) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\u%04x", c);
            t += buf;
        } else t.push_back(static_cast<char>(c));
    }
    return t + "\"";
}

// MG-1143 (CR-08): `backlog --recordable [--open-labels LIST] [--json]`; see backlog.h.
int recordable(const Paths& P, const Args& a) {
    const auto& vocab = startLabelVocabulary();
    std::set<std::string> open{"PRE"};
    if (a.opts.count("--open-labels")) {
        open.clear();
        const std::string list = a.opts.at("--open-labels");
        size_t b = 0;
        for (;;) {
            const size_t c = list.find(',', b);
            const std::string v = list.substr(b, c == std::string::npos ? std::string::npos : c - b);
            if (std::find(vocab.begin(), vocab.end(), v) == vocab.end())
                return usageError("backlog", "--open-labels: unknown label '" + v + "' (one of PRE, WIN, X06, T6, AFTER-PAID-WINDOW)");
            open.insert(v);
            if (c == std::string::npos) break;
            b = c + 1;
        }
    }
    LoadedLedger L = loadLedger(P.ledger);
    const Value& feats = featuresOf(L.doc);
    std::map<std::string, StartLabel> labels;
    std::string err;
    if (!readStartLabels(P.root / pathFromUtf8(kStartLabelsRel), feats, labels, err)) {
        std::fprintf(stderr, "%s\n", err.c_str());
        return 1;
    }
    std::map<std::string, std::string> stateOf;
    for (const Value& f : feats.arr) stateOf[str(f.find("id"))] = str(f.find("state"));
    const auto edges = laterIdEdges(feats);
    struct Held { std::string id, label, reason; };
    struct GraphOpen { std::string id, pred; };
    std::vector<std::string> rec;
    std::vector<Held> held;
    std::vector<GraphOpen> graphOpen;
    std::vector<const Value*> sel;
    for (const Value& f : feats.arr)
        if (str(f.find("state")) != "pass") sel.push_back(&f);
    std::stable_sort(sel.begin(), sel.end(),
                     [](const Value* x, const Value* y) { return idKey(str(x->find("id"))) < idKey(str(y->find("id"))); });
    for (const Value* f : sel) {
        const std::string id = str(f->find("id"));
        if (std::string pred = firstOpenPredecessor(*f, stateOf, edges); !pred.empty()) {
            graphOpen.push_back({id, pred});
            continue;
        }
        auto it = labels.find(id);
        if (it == labels.end()) held.push_back({id, "unlabelled", "-"});
        else if (open.count(it->second.label)) rec.push_back(id);
        else held.push_back({id, it->second.label, it->second.reason});
    }
    std::vector<std::string> openList;
    for (const auto& v : vocab)
        if (open.count(v)) openList.push_back(v);
    std::string t;
    if (a.flags.count("--json")) {
        auto arr = [](const std::vector<std::string>& items) {
            if (items.empty()) return std::string("[]");
            std::string s = "[\n";
            for (size_t i = 0; i < items.size(); ++i) s += "    " + items[i] + (i + 1 < items.size() ? ",\n" : "\n");
            return s + "  ]";
        };
        std::vector<std::string> o, r, h, g;
        for (const auto& v : openList) o.push_back(jsonStr(v));
        for (const auto& v : rec) r.push_back(jsonStr(v));
        for (const auto& x : held)
            h.push_back("{\"id\": " + jsonStr(x.id) + ", \"label\": " + jsonStr(x.label) + ", \"reason\": " +
                        jsonStr(x.reason) + "}");
        for (const auto& x : graphOpen)
            g.push_back("{\"id\": " + jsonStr(x.id) + ", \"open_predecessor\": " + jsonStr(x.pred) + "}");
        t = "{\n  \"open_labels\": " + arr(o) + ",\n  \"recordable\": " + arr(r) + ",\n  \"held\": " + arr(h) +
            ",\n  \"graph_open\": " + arr(g) + "\n}";
    } else {
        std::string joined;
        for (const auto& v : openList) joined += (joined.empty() ? "" : ",") + v;
        t = "open labels: " + joined + "\nrecordable:";
        for (const auto& v : rec) t += "\n" + v;
        t += "\nheld:";
        for (const auto& x : held) t += "\n" + x.id + "\t" + cell(x.label) + "\t" + cell(x.reason);
        t += "\ngraph open:";
        for (const auto& x : graphOpen) t += "\n" + x.id + "\t" + x.pred;
    }
    out(t);
    std::fflush(stdout);
    return 0;
}

}  // namespace

int cmdBacklog(const Paths& P, const std::vector<std::string>& rest) {
    std::string why;
    auto a = parseArgs(rest, {"--state", "--out", "--open-labels"}, {"--write", "--check", "--recordable", "--json"}, why);
    if (!a) return usageError("backlog", why);
    if (a->flags.count("--recordable")) {
        if (a->flags.count("--write") || a->flags.count("--check") || a->opts.count("--state") || a->opts.count("--out"))
            return usageError("backlog", "--recordable excludes --state, --write, --check and --out");
        return recordable(P, *a);
    }
    if (a->opts.count("--open-labels") || a->flags.count("--json"))
        return usageError("backlog", "--open-labels and --json need --recordable");
    const bool write = a->flags.count("--write") > 0, check = a->flags.count("--check") > 0;
    if (write && check) return usageError("backlog", "--write and --check exclude each other");
    const auto stateOpt = a->opts.count("--state") ? std::optional<std::string>(a->opts.at("--state")) : std::nullopt;
    if ((write || check) && stateOpt) return usageError("backlog", "--state lists only; the page holds every open feature");
    if (a->opts.count("--out") && !write && !check) return usageError("backlog", "--out needs --write or --check");
    LoadedLedger L = loadLedger(P.ledger);
    if (write || check) {
        const fs::path page = a->opts.count("--out") ? pathFromUtf8(a->opts.at("--out")) : P.root / pathFromUtf8(kViewRel);
        const std::string text = renderView(collect(L.doc, std::nullopt));
        if (write) {
            std::error_code ec;
            fs::create_directories(page.parent_path(), ec);
            if (!writeFileBytes(page, text)) throw PythonError("OSError: cannot write " + pathToUtf8(page));
            out("wrote " + relShown(P, page));
            std::fflush(stdout);
            return 0;
        }
        const auto cur = readFileBytes(page);
        if (!cur || lfOnly(*cur) != text) {
            out("STALE " + relShown(P, page) + " differs from the ledger; run mg_ledger backlog --write");
            std::fflush(stdout);
            return 1;
        }
        out("backlog view up to date");
        std::fflush(stdout);
        return 0;
    }
    const View v = collect(L.doc, stateOpt);
    out("id\tstate\tpredecessors\topen_predecessors\tgroup\tstart\tname");
    for (const Row& r : v.rows)
        out(cell(r.id) + "\t" + cell(r.state) + "\t" + cell(r.preds) + "\t" + cell(r.open) + "\t" + cell(r.group) +
            "\t" + cell(r.start) + "\t" + cell(r.name));
    const std::string by = countsText(v);
    out("# " + std::to_string(v.rows.size()) + (stateOpt ? " features in state " + *stateOpt : " open features") +
        " of " + std::to_string(v.total) + (by.empty() ? "" : " (" + by + ")") + "; source " + relShown(P, P.ledger));
    std::fflush(stdout);
    return 0;
}

namespace {

int refuseRows(const char* cmd, const std::vector<std::string>& errs) {
    for (const auto& e : errs) out("REFUSED " + e);
    out(std::string(cmd) + " refused (" + std::to_string(errs.size()) + " problem(s)); nothing written");
    std::fflush(stdout);
    return 1;
}

// MG-3434 (one consolidated backlog): the problem with the ledger's backlog block, "" when it is absent or well formed.
std::string backlogBlockProblem(const Value& doc) {
    const Value* bl = doc.find("backlog");
    if (!bl) return {};
    const Value* fi = bl->isObject() ? bl->find("first_id") : nullptr;
    const Value* c = bl->isObject() ? bl->find("count") : nullptr;
    if (!bl->isObject() || !fi || !fi->isString() || !mgid::isCanonical(fi->text) || !c ||
        c->kind != Value::Kind::Int || c->text.rfind("-", 0) == 0)
        return "the ledger's backlog block is malformed (first_id must be an MG id, count an integer >= 0)";
    return {};
}

// MG-3434: the ledger with one new pending record per (id, note) and the backlog count raised (the block is created at
// the first id). `problems` holds every reason to refuse it, the validator's new problems included.
struct NewRecords {
    Value doc;
    std::string count;
    std::vector<std::string> problems;
};

// Builds the records from their entries in `newPlan`, the plan text that would be written. Writes nothing, so the dry run
// and --apply share it.
NewRecords makeRecords(const Paths& P, const LoadedLedger& L, const std::string& newPlan,
                       const std::vector<std::pair<std::string, std::string>>& idNotes) {
    NewRecords r;
    Paths after = P;
    after.backlogPlanText = newPlan;
    std::map<std::string, const PlanFeature*> byId;
    const std::vector<PlanFeature> plan = parseSpec(after);
    for (const auto& e : plan) byId.emplace(e.id, &e);
    r.doc = L.doc;
    Value& feats = *r.doc.find("features");
    for (const auto& [id, note] : idNotes) {
        auto it = byId.find(id);
        if (it == byId.end() || !it->second->hasPredecessors) {
            r.problems.push_back("the plan entry for " + id + " did not parse");
            return r;
        }
        Value rec = buildPlanRecord(*it->second);
        rec.set("updated_utc", Value::str(nowIso()));
        Value notes;
        notes.kind = Value::Kind::Array;
        notes.arr.push_back(Value::str(note));
        rec.set("notes", std::move(notes));
        feats.arr.push_back(std::move(rec));
    }
    if (!r.doc.find("backlog")) {
        Value b;
        b.kind = Value::Kind::Object;
        b.set("first_id", Value::str(idNotes.front().first));
        b.set("count", Value::integer(0));
        b.set("plan", Value::str(kBacklogPlanRel));
        b.set("note", Value::str(kBacklogNote));
        r.doc.set("backlog", std::move(b));
    }
    Value* b = r.doc.find("backlog");
    const long long count = std::stoll(b->find("count")->text) + static_cast<long long>(idNotes.size());
    b->set("count", Value::integer(count));
    r.count = std::to_string(count);
    r.problems = addedViolations(validateLedger(L.doc, P), validateLedger(r.doc, after));
    return r;
}

// MG-3434: writes the plan, then the ledger; no append declaration and no append manifest. The plan is read again just
// before every attempt to replace it: when another program changed it since this run read it, nothing is written. When
// the ledger save fails, the plan gets its old bytes back, but only while it still holds what this run wrote. Test
// switches (testSwitch): MG_PLAN_TEST_RACE_FROM copies a file over the plan first, standing in for that other program;
// MG_LEDGER_TEST_FAULT before-plan and after-plan end the process there, standing in for a crash. Returns the exit code.
int writeBacklogEntries(const Paths& P, const LoadedLedger& L, const fs::path& planFile, bool planExisted,
                        const std::string& planBytes, const std::string& newPlan, NewRecords& made) {
    const std::string planShown = relShown(P, planFile);
    const std::string race = testSwitch("MG_PLAN_TEST_RACE_FROM", planFile);
    const std::string fault = testSwitch("MG_LEDGER_TEST_FAULT", P.ledger);
    if (!race.empty()) {
        const auto b = readFileBytes(pathFromUtf8(race));
        if (!b || !writeFileBytes(planFile, *b)) throw PythonError("OSError: MG_PLAN_TEST_RACE_FROM copy failed");
    }
    std::error_code fec;
    const std::optional<std::string> planRead = planExisted ? std::optional<std::string>(planBytes) : std::nullopt;
    try {
        writeFileAtomic(planFile, newPlan, [&] {
            if (readIfPresent(planFile) != planRead)
                throw PythonError("stale plan: " + planShown + " changed since this run read it; reload and retry");
            if (fault == "before-plan") std::_Exit(3);
        });
    } catch (const PythonError& e) {  // this run has not touched the plan
        return refuseRows("allocate", {e.what()});
    }
    if (fault == "after-plan") std::_Exit(3);
    try {
        saveLedger(P.ledger, made.doc, L.crlf, nowIso());
        return 0;
    } catch (...) {
        const std::exception_ptr failure = std::current_exception();
        const auto now = readFileBytes(planFile);
        if (!now || *now != newPlan) {
            std::fprintf(stderr, "mg_ledger allocate: %s was changed by another run; left as it is\n", planShown.c_str());
        } else {
            try {
                if (planExisted) {
                    writeFileAtomic(planFile, planBytes, [&] {
                        if (readIfPresent(planFile) != newPlan) throw PythonError("another run changed it; left as it is");
                    });
                } else {
                    fs::remove(planFile, fec);
                }
            } catch (const PythonError& e) {
                std::fprintf(stderr, "mg_ledger allocate: %s could not be put back (%s); run mg_ledger validate for the "
                                     "repair\n", planShown.c_str(), e.what());
            }
        }
        std::rethrow_exception(failure);
    }
}

// Appends one note to the record's notes, which are created when they are missing.
void appendNote(Value& rec, const std::string& note) {
    Value* notes = rec.find("notes");
    if (!notes || !notes->isArray()) {
        Value n;
        n.kind = Value::Kind::Array;
        rec.set("notes", std::move(n));
        notes = rec.find("notes");
    }
    notes->arr.push_back(Value::str(note));
}

// The reason why `path` cannot be the spec_path of `id`, judged by its text alone; "" when the form is right.
std::string specPathFormProblem(const std::string& path, const std::string& id) {
    const std::string prefix = "specs/";
    if (path.empty()) return "the new spec_path is empty";
    if (path.find('\\') != std::string::npos) return "the new spec_path must use / and not a backslash";
    if (path[0] == '/' || path.find(':') != std::string::npos)
        return "the new spec_path must be relative to the repository, not absolute (got " + path + ")";
    if (path.find("..") != std::string::npos) return "the new spec_path must not contain .. (got " + path + ")";
    const std::string name = path.rfind(prefix, 0) == 0 ? path.substr(prefix.size()) : std::string();
    if (name.empty() || name.find('/') != std::string::npos)
        return "the new spec_path must have the form specs/<name> (got " + path + ")";
    if (!mgid::isCanonical(id) || name.rfind(id.substr(3) + "-", 0) != 0)
        return "the folder name must start with the number of " + id + " and a hyphen (got " + name + ")";
    return {};
}

// The reasons why the folder `path` (form checked) cannot hold the spec of a feature. `folders` holds the names in
// specs/ as they are written on disk, because Windows would also find a name with other upper and lower case.
std::vector<std::string> specFolderProblems(const Paths& P, const std::set<std::string>& folders, const std::string& path) {
    if (!folders.count(path.substr(path.find('/') + 1))) return {"the folder " + path + " does not exist"};
    std::vector<std::string> problems;
    std::error_code ec;
    for (const char* doc : {"spec.md", "plan.md", "tasks.md", "checklists/requirements.md"})  // as validate asks of a pass
        if (!fs::is_regular_file(P.root / pathFromUtf8(path) / pathFromUtf8(doc), ec))
            problems.push_back("the folder " + path + " lacks " + doc);
    return problems;
}

// `allocate --from-tsv FILE [--apply]` (chore ledger-batch-amend): the rows of FILE (key, name, slug, deps, scope,
// acceptance, note[, phase]) get the ids, plan entries and records that the same rows given one by one to
// `allocate --apply` would give, with one ledger load and one write. All or nothing.
int allocateBatch(const Paths& P, const fs::path& tsv, bool apply) {
    std::string readWhy;
    const auto rows = readTsv(tsv, readWhy);
    if (!rows) return usageError("allocate", readWhy);
    if (rows->empty()) return usageError("allocate", pathToUtf8(tsv) + " has no rows");
    LoadedLedger L = loadLedger(P.ledger);
    settlePlanAndLedger(P, L);
    const Value& feats = featuresOf(L.doc);
    std::vector<std::string> errs;
    if (std::string bad = backlogBlockProblem(L.doc); !bad.empty()) errs.push_back(bad);
    const fs::path planFile = backlogPlanFile(P);
    std::error_code fec;
    const bool planExisted = fs::is_regular_file(planFile, fec);
    const auto planBytes = planExisted ? readFileBytes(planFile) : std::optional<std::string>(std::string(kBacklogPlanHeader));
    if (!planBytes) throw PythonError("OSError: cannot read " + pathToUtf8(planFile));
    const bool crlf = planBytes->find("\r\n") != std::string::npos;

    std::set<std::string> have;
    for (const Value& f : feats.arr) have.insert(str(f.find("id")));
    const std::vector<PlanFeature> planNow = parseSpec(P);
    if (std::string bad = planIdsWithoutRecord(L.doc, planNow, P); !bad.empty()) return refuseRows("allocate", {bad});
    long long next = nextAfter(highestId(feats, planNow));
    std::string plan = *planBytes, lastPhase = lastPhaseOf(*planBytes);
    struct Done { std::string key, id, slug, note; };
    std::vector<Done> done;
    std::set<std::string> keys;
    for (const auto& [lineNo, f] : *rows) {
        const std::string where = "line " + std::to_string(lineNo) + (f.empty() ? "" : " (" + f[0] + ")");
        if (f.size() != 7 && f.size() != 8) {
            errs.push_back(where + ": " + std::to_string(f.size()) +
                           " fields; expected key, name, slug, deps, scope, acceptance, note[, phase]");
            continue;
        }
        if (!keys.insert(f[0]).second) errs.push_back(where + ": key named twice");
        if (next > mgid::kMaxId) {
            errs.push_back(where + ": no free four-digit id left");
            continue;
        }
        const std::string id = mgid::format(next);
        std::vector<std::string> rowErrs;
        EntryIn in{f[1], f[2], f[3], f[4], f[5], f.size() == 8 ? f[7] : std::string("Backlog"), f[6]};
        const EntryOut ent = checkEntry(id, in, have, rowErrs);
        for (const auto& e : rowErrs) errs.push_back(where + ": " + e);
        const std::string entry = entryText(id, ent, lastPhase);
        plan += appendText(plan, entry, crlf);
        lastPhase = ent.phase;
        have.insert(id);
        done.push_back({f[0], id, ent.slug, trimmed(f[6])});
        next = nextAfter(next);
    }
    if (!errs.empty()) return refuseRows("allocate", errs);
    std::vector<std::pair<std::string, std::string>> idNotes;
    for (const auto& d : done) idNotes.emplace_back(d.id, d.note);
    NewRecords made = makeRecords(P, L, plan, idNotes);
    if (!made.problems.empty()) return refuseRows("allocate", made.problems);
    for (const auto& d : done) out(d.key + "\t" + d.id);
    const std::string span = done.front().id + ".." + done.back().id;
    if (!apply) {
        out("dry run: " + std::to_string(done.size()) + " entries " + span + " would be appended to " +
            relShown(P, planFile) + "; nothing written; add --apply to write them");
        std::fflush(stdout);
        return 0;
    }

    // ---- apply: plan and records once
    if (int rc = writeBacklogEntries(P, L, planFile, planExisted, *planBytes, plan, made); rc != 0) return rc;
    out("allocated " + std::to_string(done.size()) + " entries " + span + ": plan entries in " + relShown(P, planFile) +
        ", pending records in " + relShown(P, P.ledger) + "; backlog count " + made.count);
    out("next: mg_ledger validate; mg_ledger evidence; mg_ledger owner-review --write; mg_ledger backlog --write");
    std::fflush(stdout);
    return 0;
}

}  // namespace

// `amend-acceptance --from-tsv FILE [--apply]` (chore ledger-batch-amend); see backlog.h.
int cmdAmendAcceptance(const Paths& P, const std::vector<std::string>& rest) {
    std::string why;
    auto a = parseArgs(rest, {"--from-tsv"}, {"--apply"}, why);
    if (!a) return usageError("amend-acceptance", why);
    if (!a->opts.count("--from-tsv")) return usageError("amend-acceptance", "the following arguments are required: --from-tsv");
    const bool apply = a->flags.count("--apply") > 0;
    const auto rows = readTsv(pathFromUtf8(a->opts.at("--from-tsv")), why);
    if (!rows) return usageError("amend-acceptance", why);
    if (rows->empty()) return usageError("amend-acceptance", a->opts.at("--from-tsv") + " has no rows");
    LoadedLedger L = loadLedger(P.ledger);
    Value doc = L.doc;
    Value* feats = doc.find("features");
    if (!feats || !feats->isArray()) throw PythonError("TypeError: features is not a list");
    std::map<std::string, size_t> at;
    for (size_t i = 0; i < feats->arr.size(); ++i) at.emplace(str(feats->arr[i].find("id")), i);
    std::vector<std::string> errs;
    auto oneLine = [](const std::string& v) {
        return !trimmed(v).empty() && v.find('\n') == std::string::npos && v.find('\r') == std::string::npos &&
               v.find("**") == std::string::npos;
    };
    std::vector<std::string> shown;
    for (const auto& [lineNo, f] : *rows) {
        const std::string where = "line " + std::to_string(lineNo) + (f.empty() ? "" : " (" + f[0] + ")");
        if (f.size() != 4) {
            errs.push_back(where + ": " + std::to_string(f.size()) + " fields; expected mg_id, mode, ac_text, note");
            continue;
        }
        const std::string id = trimmed(f[0]), mode = trimmed(f[1]);
        std::string text = trimmed(f[2]);
        while (!text.empty() && text.back() == '.') text.pop_back();
        text = trimmed(text);
        const std::string note = trimmed(f[3]);
        size_t before = errs.size();
        auto it = at.find(id);
        if (it == at.end()) errs.push_back(where + ": " + id + " is not in the ledger");
        if (mode != "add" && mode != "replace") errs.push_back(where + ": mode must be add or replace (got " + mode + ")");
        if (!oneLine(text)) errs.push_back(where + ": ac_text must be one non-empty line without **");
        if (!oneLine(note)) errs.push_back(where + ": note must be one non-empty line without **");
        if (it == at.end()) continue;
        Value& rec = feats->arr[it->second];
        const Value* ev = rec.find("evidence");
        const Value* sr = rec.find("source_revision");
        if (str(rec.find("state")) == "pass")
            errs.push_back(where + ": " + id + " has passed; a change to a passed feature is a new id (cycle-time rule 8)");
        else if ((ev && ev->isArray() && !ev->arr.empty()) || (sr && !sr->isNull()))
            errs.push_back(where + ": " + id + " is recorded on a gate; a change to a recorded feature is a new id "
                           "(cycle-time rule 8)");
        if (errs.size() != before) continue;
        const std::string cur = str(rec.find("acceptance"));
        rec.set("acceptance", Value::str(mode == "replace" || trimmed(cur).empty() ? text : cur + " | " + text));
        appendNote(rec, note);
        shown.push_back(id + "\t" + mode);
    }
    if (!errs.empty()) return refuseRows("amend-acceptance", errs);
    // the same validator for the dry run and --apply, so a dry run reports what --apply would refuse
    if (auto added = addedViolations(validateLedger(L.doc, P), validateLedger(doc, P)); !added.empty())
        return refuseRows("amend-acceptance", added);
    for (const auto& s : shown) out(s);
    if (!apply) {
        out("dry run: " + std::to_string(shown.size()) + " row(s) would amend " + relShown(P, P.ledger) +
            "; nothing written; add --apply to write them");
        std::fflush(stdout);
        return 0;
    }
    saveLedger(P.ledger, doc, L.crlf, nowIso());
    out("amended " + std::to_string(shown.size()) + " row(s) in " + relShown(P, P.ledger) +
        " (acceptance and notes only)");
    out("next: mg_ledger validate; mg_ledger evidence; mg_ledger owner-review --write; mg_ledger backlog --write");
    std::fflush(stdout);
    return 0;
}

// `note --from-tsv FILE [--apply]` (chore ledger-batch-amend); see backlog.h.
int cmdNote(const Paths& P, const std::vector<std::string>& rest) {
    std::string why;
    auto a = parseArgs(rest, {"--from-tsv"}, {"--apply"}, why);
    if (!a) return usageError("note", why);
    if (!a->opts.count("--from-tsv")) return usageError("note", "the following arguments are required: --from-tsv");
    const auto rows = readTsv(pathFromUtf8(a->opts.at("--from-tsv")), why);
    if (!rows) return usageError("note", why);
    if (rows->empty()) return usageError("note", a->opts.at("--from-tsv") + " has no rows");
    std::vector<std::pair<std::string, std::string>> pairs;
    std::vector<std::string> errs;
    for (const auto& [lineNo, f] : *rows) {
        if (f.size() != 2)
            errs.push_back("line " + std::to_string(lineNo) + ": " + std::to_string(f.size()) + " fields; expected id, note");
        else
            pairs.emplace_back(trimmed(f[0]), f[1]);
    }
    if (!errs.empty()) return refuseRows("note", errs);
    return cmdNoteBatch(P, pairs, a->flags.count("--apply") > 0);
}

// `respec --from-tsv FILE [--apply]`; see backlog.h.
int cmdRespec(const Paths& P, const std::vector<std::string>& rest) {
    std::string why;
    auto a = parseArgs(rest, {"--from-tsv"}, {"--apply"}, why);
    if (!a) return usageError("respec", why);
    if (!a->opts.count("--from-tsv")) return usageError("respec", "the following arguments are required: --from-tsv");
    const bool apply = a->flags.count("--apply") > 0;
    const auto rows = readTsv(pathFromUtf8(a->opts.at("--from-tsv")), why);
    if (!rows) return usageError("respec", why);
    if (rows->empty()) return usageError("respec", a->opts.at("--from-tsv") + " has no rows");
    LoadedLedger L = loadLedger(P.ledger);
    Value doc = L.doc;
    Value* feats = doc.find("features");
    if (!feats || !feats->isArray()) throw PythonError("TypeError: features is not a list");
    std::map<std::string, size_t> at;
    for (size_t i = 0; i < feats->arr.size(); ++i) at.emplace(str(feats->arr[i].find("id")), i);
    std::map<std::string, std::set<std::string>> owners;  // spec_path -> ids, archived features included
    for (const Value& f : resolvedFeatures(L.doc, P.root))
        if (const std::string sp = str(f.find("spec_path")); !sp.empty()) owners[sp].insert(str(f.find("id")));
    std::set<std::string> folders;
    std::error_code ec;
    for (fs::directory_iterator it(P.root / "specs", ec), end; !ec && it != end; it.increment(ec))
        folders.insert(pathToUtf8(it->path().filename()));

    std::vector<std::string> errs, shown;
    std::set<std::string> seen;
    for (const auto& [lineNo, f] : *rows) {
        const std::string where = "line " + std::to_string(lineNo) + " (" + f[0] + "): ";
        if (f.size() != 3) {
            errs.push_back(where + std::to_string(f.size()) + " fields; expected id, new spec_path, note");
            continue;
        }
        const std::string id = trimmed(f[0]), path = trimmed(f[1]), note = trimmed(f[2]);
        const size_t before = errs.size();
        if (!seen.insert(id).second) {
            errs.push_back(where + id + " is named twice");
            continue;
        }
        const auto it = at.find(id);
        if (it == at.end()) {
            errs.push_back(where + id + " is not in the ledger");
            continue;
        }
        Value& rec = feats->arr[it->second];
        const std::string old = str(rec.find("spec_path"));
        if (isArchivedRow(rec))
            errs.push_back(where + id + " is an archived pass row; a passed feature never changes its folder");
        else if (str(rec.find("state")) == "pass")
            errs.push_back(where + id + " has passed; a passed feature never changes its folder");
        if (note.empty()) errs.push_back(where + "the note is empty");
        if (const std::string bad = specPathFormProblem(path, id); !bad.empty()) {
            errs.push_back(where + bad);
        } else if (path == old) {
            errs.push_back(where + "nothing to change; the spec_path of " + id + " is already " + path);
        } else {
            for (const auto& bad2 : specFolderProblems(P, folders, path)) errs.push_back(where + bad2);
            if (const auto o = owners.find(path); o != owners.end())
                for (const auto& other : o->second)
                    if (other != id) errs.push_back(where + path + " is already the spec_path of " + other);
        }
        if (errs.size() != before) continue;
        rec.set("spec_path", Value::str(path));
        appendNote(rec, note + " (spec_path changed from " + orDash(old) + " to " + path + ")");
        shown.push_back(id + "\t" + orDash(old) + "\t" + path);
    }
    if (!errs.empty()) return refuseRows("respec", errs);
    // the same validator for the dry run and --apply, so a dry run reports what --apply would refuse
    if (auto added = addedViolations(validateLedger(L.doc, P), validateLedger(doc, P)); !added.empty())
        return refuseRows("respec", added);
    for (const auto& s : shown) out(s);
    if (!apply) {
        out("dry run: " + std::to_string(shown.size()) + " row(s) would get a new spec_path in " + relShown(P, P.ledger) +
            "; nothing written; add --apply to write them");
        std::fflush(stdout);
        return 0;
    }
    saveLedger(P.ledger, doc, L.crlf, nowIso());
    out("changed the spec_path of " + std::to_string(shown.size()) + " row(s) in " + relShown(P, P.ledger) +
        " (spec_path and notes only)");
    out("next: mg_ledger validate; mg_ledger evidence; mg_ledger owner-review --write; mg_ledger backlog --write");
    std::fflush(stdout);
    return 0;
}

int cmdAllocate(const Paths& P, const std::vector<std::string>& rest) {
    std::string why;
    auto a = parseArgs(rest,
                       {"--count", "--name", "--slug", "--deps", "--scope", "--acceptance", "--note", "--phase",
                        "--from-tsv"},
                       {"--apply", "--dry-run"}, why);
    if (!a) return usageError("allocate", why);  // MG-3434: --manifest is gone (allocate writes no append manifest)
    if (a->opts.count("--from-tsv")) {  // chore ledger-batch-amend: many entries, one load and one write
        for (const char* k : {"--count", "--name", "--slug", "--deps", "--scope", "--acceptance", "--note", "--phase"})
            if (a->opts.count(k)) return usageError("allocate", std::string("--from-tsv excludes ") + k);
        if (a->flags.count("--dry-run")) return usageError("allocate", "--from-tsv is a dry run without --apply");
        return allocateBatch(P, pathFromUtf8(a->opts.at("--from-tsv")), a->flags.count("--apply") > 0);
    }
    auto opt = [&](const char* k) -> std::optional<std::string> {
        auto it = a->opts.find(k);
        return it == a->opts.end() ? std::nullopt : std::optional<std::string>(it->second);
    };
    const bool apply = a->flags.count("--apply") > 0;
    if (apply && a->flags.count("--dry-run")) return usageError("allocate", "--apply and --dry-run exclude each other");
    long long count = 1;
    if (auto c = opt("--count")) {
        try {
            count = pyIntOfString(*c);
        } catch (const PythonError&) {
            return usageError("allocate", "argument --count: invalid int value");
        }
        if (count < 1 || count > 50) return usageError("allocate", "argument --count: 1..50");
        if (apply && count != 1) return usageError("allocate", "--apply allocates exactly one id");
    }
    const std::vector<const char*> entryOpts = {"--name", "--slug", "--deps", "--scope", "--acceptance"};
    const bool anyEntry = std::any_of(entryOpts.begin(), entryOpts.end(), [&](const char* k) { return opt(k).has_value(); });
    if (apply || anyEntry) {
        std::string missing;
        for (const char* k : entryOpts)
            if (!opt(k)) missing += std::string(missing.empty() ? "" : ", ") + k;
        if (apply && !opt("--note")) missing += std::string(missing.empty() ? "" : ", ") + "--note";
        if (!missing.empty()) return usageError("allocate", "the following arguments are required: " + missing);
    }

    LoadedLedger L = loadLedger(P.ledger);
    settlePlanAndLedger(P, L);
    const Value& feats = featuresOf(L.doc);
    const std::vector<PlanFeature> planBefore = parseSpec(P);
    if (std::string bad = planIdsWithoutRecord(L.doc, planBefore, P); !bad.empty()) return refuseRows("allocate", {bad});
    const long long first = nextAfter(highestId(feats, planBefore));
    if (first + count - 1 > mgid::kMaxId) {
        out("allocate refused: no free four-digit id left");
        return 1;
    }
    const std::string id = mgid::format(first);

    if (!apply && !anyEntry) {
        out(count == 1 ? "next free id: " + id
                       : "next free ids: " + id + ".." + mgid::format(first + count - 1) + " (" +
                             std::to_string(count) + ")");
        out("dry run: nothing written; `mg_ledger allocate --apply --name T --slug S --deps LIST --scope T "
            "--acceptance T --note T` appends the plan entry and the pending ledger record for " + id);
        std::fflush(stdout);
        return 0;
    }

    // ---- the entry: checked the same way for the dry run and --apply
    std::vector<std::string> errs;
    std::set<std::string> have;
    for (const Value& f : feats.arr) have.insert(str(f.find("id")));
    EntryIn in{*opt("--name"), *opt("--slug"), *opt("--deps"), *opt("--scope"), *opt("--acceptance"),
               opt("--phase").value_or("Backlog"), apply ? opt("--note") : std::nullopt};
    const EntryOut ent = checkEntry(id, in, have, errs);
    const std::string& slug = ent.slug;
    if (std::string bad = backlogBlockProblem(L.doc); !bad.empty()) errs.push_back(bad);
    if (!errs.empty()) {
        for (const auto& e : errs) out("REFUSED " + e);
        out("allocate refused (" + std::to_string(errs.size()) + " problem(s)); nothing written");
        return 1;
    }

    // the backlog plan (read by parseSpec and bind after the four-digit plan), or the MG_PLAN_PATH plan
    const fs::path planFile = backlogPlanFile(P);
    std::error_code fec;
    const bool planExisted = fs::is_regular_file(planFile, fec);
    const auto planBytes = planExisted ? readFileBytes(planFile) : std::optional<std::string>(std::string(kBacklogPlanHeader));
    if (!planBytes) throw PythonError("OSError: cannot read " + pathToUtf8(planFile));
    const bool crlf = planBytes->find("\r\n") != std::string::npos;
    const std::string entry = entryText(id, ent, lastPhaseOf(*planBytes));
    const std::string newPlan = *planBytes + appendText(*planBytes, entry, crlf);
    NewRecords made = makeRecords(P, L, newPlan, {{id, trimmed(opt("--note").value_or(""))}});
    if (!made.problems.empty()) return refuseRows("allocate", made.problems);

    if (!apply) {
        out("dry run: " + id + " would be appended to " + relShown(P, planFile) + " as:");
        out(entry);
        out("dry run: nothing written; add --apply (and --note) to append the plan entry and the pending ledger record");
        std::fflush(stdout);
        return 0;
    }

    // ---- apply: plan entry and record (MG-3434: no append declaration, no append manifest)
    if (int rc = writeBacklogEntries(P, L, planFile, planExisted, *planBytes, newPlan, made); rc != 0) return rc;
    out("allocated " + id + " (" + slug + "): plan entry in " + relShown(P, planFile) + ", pending record in " +
        relShown(P, P.ledger) + "; backlog count " + made.count);
    out("next: mg_ledger validate; mg_ledger evidence; mg_ledger owner-review --write; mg_ledger backlog --write; "
        "mg_ledger bind " + id);
    std::fflush(stdout);
    return 0;
}

}  // namespace mgledger
