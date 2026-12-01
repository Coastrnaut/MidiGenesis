// midigenesis_ws (MG-332). See ws_cli.h and specs/332-mg-332-cli-bridge/contracts/ws-cli.md.
#include "ws_cli.h"

#include <algorithm>
#include <filesystem>
#include <istream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <ostream>
#include <set>
#include <string_view>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace mg::wscli {

namespace fs = std::filesystem;
using namespace mg::ws;

namespace {

static_assert(kExitRefused == 7 && kExitUsage == 2, "exit codes are part of the CLI contract");
static_assert(kMaxRequestBytes == 1048576, "request bound is 1 MiB");

const char* kAppVersion = "midigenesis_ws " MIDIGENESIS_VERSION;

struct Args {
    std::vector<std::string> positional;
    std::map<std::string, std::string> opts;
    bool has(const std::string& k) const { return opts.count(k) > 0; }
    std::string get(const std::string& k, const std::string& d = {}) const {
        auto it = opts.find(k);
        return it == opts.end() ? d : it->second;
    }
};

// Flags that never take a value.
const std::set<std::string> kFlags = {"json", "overwrite", "help", "version"};

Args parseArgs(const std::vector<std::string>& a, std::size_t from) {
    Args out;
    for (std::size_t i = from; i < a.size(); ++i) {
        const std::string& s = a[i];
        if (s.size() > 2 && s.rfind("--", 0) == 0) {
            std::string k = s.substr(2);
            if (!kFlags.count(k) && i + 1 < a.size()) out.opts[k] = a[++i];
            else out.opts[k] = "true";
        } else {
            out.positional.push_back(s);
        }
    }
    return out;
}

struct Ctx {
    std::ostream& out;
    std::ostream& err;
    bool json = false;
};

int refuse(Ctx& c, const Error& e, int code = -1) {
    const int exit = code >= 0 ? code : exitCodeFor(e.code);
    if (c.json) {
        Json j = Json::object();
        j["ok"] = false;
        Json er = Json::object();
        er["code"] = e.code;
        er["message"] = e.message;
        j["error"] = er;
        c.out << j.dump(1) << "\n";
    } else {
        c.err << "error: " << e.code << ": " << e.message << "\n";
    }
    return exit;
}

int usage(std::ostream& o) {
    o << "midigenesis_ws " MIDIGENESIS_VERSION " - song workspace command line (offline; the legacy midigenesis CLI is unchanged)\n"
         "usage:\n"
         "  midigenesis_ws --version\n"
         "  midigenesis_ws create DIR --title TEXT [--json]\n"
         "  midigenesis_ws info DIR [--json]\n"
         "  midigenesis_ws history DIR [--branch NAME|ID] [--limit N] [--json]\n"
         "  midigenesis_ws validate DIR [--json]\n"
         "  midigenesis_ws export DIR --out FILE [--branch NAME|ID | --revision ID] [--format mid|mgproj|json] [--overwrite] [--json]\n"
         "  midigenesis_ws command DIR --request FILE|-   (mg.workspace.command/1 request; response on stdout)\n"
         "exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation, 6 export, 7 refused (in use, stale, locked, read-only, busy, existing target)\n";
    return kExitUsage;
}

std::string dbPathOf(const std::string& dir) { return pathToUtf8(pathFromUtf8(dir) / kDatabaseFileName); }

// Read-only open without the project lock: never migrates, never writes.
Result<std::unique_ptr<SqliteWorkspaceStore>> openReadOnly(const std::string& dir) {
    using R = Result<std::unique_ptr<SqliteWorkspaceStore>>;
    std::error_code ec;
    const fs::path p = pathFromUtf8(dir);
    if (!fs::is_directory(p, ec)) return R::fail("ws.cli.not_found", "'" + dir + "' is not a directory; pass a song workspace directory");
    if (!fs::is_regular_file(p / kDatabaseFileName, ec))
        return R::fail("ws.cli.not_workspace", "'" + dir + "' holds no song workspace; nothing was created (use create for a new one)");
    SqliteOptions o;
    o.readOnly = true;
    auto s = SqliteWorkspaceStore::open(dbPathOf(dir), o);
    if (!s.ok()) {
        Error e = s.error();
        e.message += " (opened read-only without the project lock; nothing was changed)";
        return e;
    }
    return s;
}

std::string holderText(const LockHolder& h) { return h.app + " " + h.appVersion + ", started " + formatUtc(h.startedAt); }

Json holderJson(const std::optional<LockHolder>& h) {
    if (!h) return Json();
    Json j = Json::object();
    j["app"] = h->app;
    j["appVersion"] = h->appVersion;
    j["startedAt"] = formatUtc(h->startedAt);
    return j;
}

// ---------------- info ----------------
int cmdInfo(Ctx& c, const Args& a) {
    if (a.positional.size() != 1) return usage(c.err);
    const std::string dir = a.positional[0];
    auto store = openReadOnly(dir);
    if (!store.ok()) return refuse(c, store.error());
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return refuse(c, svc.error());
    auto probe = probeLock(dir);
    if (!probe.ok()) return refuse(c, probe.error());
    auto branches = svc->branches();
    if (!branches.ok()) return refuse(c, branches.error());

    std::optional<RevisionRecord> latest;
    std::string latestBranch;
    for (const auto& b : branches.value()) {
        if (!b.head) continue;
        auto snap = svc->snapshotAt(b.head->str());
        if (!snap.ok()) return refuse(c, snap.error());
        if (!latest || snap->revision.sequence > latest->sequence) {
            latest = snap->revision;
            latestBranch = b.name;
        }
    }
    const WorkspaceRecord& w = svc->info();
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        Json wj = Json::object();
        wj["id"] = w.id.str();
        wj["title"] = w.title;
        wj["schemaVersion"] = w.schemaVersion;
        wj["appVersion"] = w.appVersion;
        wj["createdAt"] = formatUtc(w.createdAt);
        j["workspace"] = wj;
        Json bs = Json::array();
        for (const auto& b : branches.value()) bs.push(branchToJson(b));
        j["branches"] = bs;
        if (latest) {
            Json l = Json::object();
            l["sequence"] = Json(latest->sequence);
            l["id"] = latest->id.str();
            l["author"] = latest->author;
            l["createdAt"] = formatUtc(latest->createdAt);
            l["branch"] = latestBranch;
            j["latest"] = l;
        } else {
            j["latest"] = Json();
        }
        j["inUse"] = probe->held;
        j["holder"] = probe->held ? holderJson(probe->holder) : Json();
        c.out << j.dump(1) << "\n";
        return kExitOk;
    }
    c.out << "workspace " << w.id.str() << "\n"
          << "title     " << w.title << "\n"
          << "schema    " << w.schemaVersion << " (written by " << w.appVersion << ", created " << formatUtc(w.createdAt) << ")\n";
    c.out << "branches  " << branches->size() << "\n";
    for (const auto& b : branches.value())
        c.out << "  " << b.name << " [" << branchKindName(b.kind) << "]" << (b.archived ? " archived" : "") << " head "
              << (b.head ? b.head->str() : std::string("-")) << "\n";
    if (latest)
        c.out << "latest    #" << latest->sequence << " " << latest->id.str() << " by " << latest->author << " at "
              << formatUtc(latest->createdAt) << " on " << latestBranch << "\n";
    if (probe->held)
        c.out << "in use    yes: " << (probe->holder ? holderText(*probe->holder) : std::string("another session"))
              << " is editing; this command only read it\n";
    else
        c.out << "in use    no\n";
    return kExitOk;
}

// ---------------- history ----------------
int cmdHistory(Ctx& c, const Args& a) {
    if (a.positional.size() != 1) return usage(c.err);
    std::size_t limit = 20;
    if (a.has("limit")) {
        try {
            limit = static_cast<std::size_t>(std::stoull(a.get("limit")));
        } catch (...) {
            return refuse(c, {"ws.cli.usage", "--limit must be a number from 1 to 1000"}, kExitUsage);
        }
    }
    auto store = openReadOnly(a.positional[0]);
    if (!store.ok()) return refuse(c, store.error());
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return refuse(c, svc.error());
    const std::string branch = a.get("branch", "main");
    auto h = svc->history(branch, limit);
    if (!h.ok()) return refuse(c, h.error());
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["branch"] = branch;
        Json rs = Json::array();
        for (const auto& r : h.value()) rs.push(revisionToJson(r.record, r.token));
        j["revisions"] = rs;
        c.out << j.dump(1) << "\n";
        return kExitOk;
    }
    for (const auto& r : h.value())
        c.out << "#" << r.record.sequence << " " << r.record.id.str() << " " << formatUtc(r.record.createdAt) << " " << r.record.author
              << (r.record.reason.empty() ? std::string() : " - " + r.record.reason) << "\n";
    return kExitOk;
}

// ---------------- validate ----------------
int cmdValidate(Ctx& c, const Args& a) {
    if (a.positional.size() != 1) return usage(c.err);
    auto store = openReadOnly(a.positional[0]);
    if (!store.ok()) {
        // A missing directory or database is an I/O error; an existing database the engine cannot open is damaged.
        const std::string& code = store.error().code;
        if (code == "ws.cli.not_found" || code == "ws.cli.not_workspace" || code == "ws.schema.newer") return refuse(c, store.error());
        const std::string problem = code + ": " + store.error().message;
        if (c.json) {
            Json j = Json::object();
            j["ok"] = false;
            j["branches"] = 0;
            j["versionsChecked"] = 0;
            Json ps = Json::array();
            ps.push(problem);
            j["problems"] = ps;
            c.out << j.dump(1) << "\n";
        } else {
            c.out << "problem: " << problem << "\n"
                  << "the workspace database could not be opened for checking; nothing was changed. Keep it as it is and "
                     "restore a backup or archive into a new workspace\n";
        }
        return kExitValidation;
    }
    std::vector<std::string> problems;
    auto integrity = store.value()->integrityProblems();
    if (!integrity.ok()) problems.push_back(integrity.error().code + ": " + integrity.error().message);
    else problems = integrity.value();
    std::size_t branchCount = 0, versions = 0;
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) {
        problems.push_back(svc.error().code + ": " + svc.error().message);
    } else {
        auto branches = svc->branches();
        if (!branches.ok()) {
            problems.push_back(branches.error().code + ": " + branches.error().message);
        } else {
            branchCount = branches->size();
            std::set<std::string> seen;
            for (const auto& b : branches.value()) {
                auto h = svc->history(b.id.str(), kMaxHistoryLimit);
                if (!h.ok()) {
                    problems.push_back("branch " + b.name + ": " + h.error().code + ": " + h.error().message);
                    continue;
                }
                for (const auto& r : h.value()) {
                    if (!seen.insert(r.record.id.str()).second) continue;
                    ++versions;
                    auto s = svc->snapshotAt(r.record.id.str());
                    if (!s.ok()) problems.push_back("version " + r.record.id.str() + ": " + s.error().code + ": " + s.error().message);
                }
            }
        }
    }
    const bool clean = problems.empty();
    if (c.json) {
        Json j = Json::object();
        j["ok"] = clean;
        j["branches"] = Json(static_cast<std::uint64_t>(branchCount));
        j["versionsChecked"] = Json(static_cast<std::uint64_t>(versions));
        Json ps = Json::array();
        for (const auto& p : problems) ps.push(p);
        j["problems"] = ps;
        c.out << j.dump(1) << "\n";
    } else {
        c.out << "checked " << branchCount << " branches and " << versions << " versions\n";
        if (clean) c.out << "no problems found\n";
        for (const auto& p : problems) c.out << "problem: " << p << "\n";
        if (!clean)
            c.out << "nothing was changed; keep this workspace as it is, export from an intact version or restore a backup into a new workspace\n";
    }
    return clean ? kExitOk : kExitValidation;
}

// ---------------- export ----------------
bool insideDir(const fs::path& target, const fs::path& dir) {
    std::error_code ec;
    const fs::path t = fs::weakly_canonical(fs::absolute(target, ec), ec);
    const fs::path d = fs::weakly_canonical(fs::absolute(dir, ec), ec);
    auto ti = t.begin();
    for (auto di = d.begin(); di != d.end(); ++di, ++ti) {
        if (di->empty()) continue;
        if (ti == t.end()) return false;
        std::wstring a = di->wstring(), b = ti->wstring();
        std::transform(a.begin(), a.end(), a.begin(), ::towlower);
        std::transform(b.begin(), b.end(), b.begin(), ::towlower);
        if (a != b) return false;
    }
    return true;
}

std::string lowerExt(const fs::path& p) {
    std::string e = pathToUtf8(p.extension());
    std::transform(e.begin(), e.end(), e.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return e;
}

int cmdExport(Ctx& c, const Args& a) {
    if (a.positional.size() != 1 || !a.has("out")) return usage(c.err);
    if (a.has("branch") && a.has("revision")) return refuse(c, {"ws.cli.usage", "give either --branch or --revision, not both"}, kExitUsage);
    const std::string dir = a.positional[0];
    const fs::path target = pathFromUtf8(a.get("out"));
    std::string format = a.get("format");
    if (format.empty()) {
        const std::string e = lowerExt(target);
        format = (e == ".mid" || e == ".midi") ? "mid" : e == ".mgproj" ? "mgproj" : e == ".json" ? "json" : "";
    }
    if (format != "mid" && format != "mgproj" && format != "json")
        return refuse(c, {"ws.cli.usage", "unknown export format; use --format mid, mgproj or json (or a .mid, .mgproj or .json file name)"},
                      kExitUsage);
    std::error_code ec;
    if (insideDir(target, pathFromUtf8(dir)))
        return refuse(c, {"ws.cli.inside_workspace",
                          "exports are copies and are never written inside the workspace directory; choose a path outside it"});
    if (fs::exists(target, ec) && !a.has("overwrite"))
        return refuse(c, {"ws.cli.exists", "the target file already exists and was not changed; pass --overwrite to replace it"});
    const fs::path parent = fs::absolute(target, ec).parent_path();
    if (!fs::is_directory(parent, ec)) return refuse(c, {"ws.cli.io", "the target folder does not exist; create it first"});

    auto store = openReadOnly(dir);
    if (!store.ok()) return refuse(c, store.error());
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return refuse(c, svc.error());
    auto snap = a.has("revision") ? svc->snapshotAt(a.get("revision")) : svc->snapshot(a.get("branch", "main"));
    if (!snap.ok()) return refuse(c, snap.error());
    const Composition& score = snap->envelope.score;

    std::string bytes;
    if (format == "mgproj") {
        bytes = projectText(score);
    } else if (format == "json") {
        bytes = toJson(score).dump();  // the canonical score bytes of the version (hash = its score hash)
    } else {
        const auto smf = midi::writeSmf(midi::compositionToSmf(score));
        bytes.assign(smf.begin(), smf.end());
    }
    if (bytes.empty()) return refuse(c, {"ws.cli.export", "the export produced no data; nothing was written"}, kExitExport);
    // Temporary sibling + rename: an interrupted export never leaves a partial target (no .bak copy).
    if (auto s = writeTextAtomic(pathToUtf8(target), bytes, false); !s.ok())
        return refuse(c, {"ws.cli.io", s.error().message + "; the workspace was not changed"}, kExitIo);
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["revision"] = snap->revision.id.str();
        j["scoreHash"] = snap->revision.scoreHash;
        j["format"] = format;
        j["bytes"] = Json(static_cast<std::uint64_t>(bytes.size()));
        c.out << j.dump(1) << "\n";
    } else {
        c.out << "exported version #" << snap->revision.sequence << " " << snap->revision.id.str() << " as " << format << " ("
              << bytes.size() << " bytes)\n";
    }
    return kExitOk;
}

// ---------------- writable open (lock first) ----------------
Result<OpenedWorkspace> openForWrite(const std::string& dir) {
    using R = Result<OpenedWorkspace>;
    auto opened = openWorkspaceDirectory(dir, kAppVersion);
    if (!opened.ok()) return opened.error();
    if (opened->readOnly) {
        std::string who = opened->diagnosis.holder ? holderText(*opened->diagnosis.holder) : std::string("another session");
        return R::fail("ws.cli.in_use", "the workspace is open in " + who +
                                            "; nothing was written. Close it there (or wait until it is closed) and run the command again");
    }
    return opened;
}

// ---------------- create ----------------
int cmdCreate(Ctx& c, const Args& a) {
    if (a.positional.size() != 1 || !a.has("title")) return usage(c.err);
    const std::string dir = a.positional[0];
    const fs::path p = pathFromUtf8(dir);
    std::error_code ec;
    if (fs::exists(p, ec)) {
        if (!fs::is_directory(p, ec)) return refuse(c, {"ws.cli.exists", "the path exists and is not a directory; nothing was changed"});
        if (!fs::is_empty(p, ec))
            return refuse(c, {"ws.cli.exists", "the directory is not empty; a workspace is only created in a new or empty directory (nothing was changed)"});
    } else if (!fs::create_directories(p, ec) || ec) {
        return refuse(c, {"ws.cli.io", "cannot create the directory: " + ec.message()}, kExitIo);
    }
    auto opened = openForWrite(dir);
    if (!opened.ok()) return refuse(c, opened.error());
    auto svc = WorkspaceService::create(*opened->store, a.get("title"));
    if (!svc.ok()) return refuse(c, svc.error());
    const std::string id = svc->info().id.str();  // the store closes, then the lock is released, when `opened` ends
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["workspace"] = id;
        c.out << j.dump(1) << "\n";
    } else {
        c.out << "created workspace " << id << "\n";
    }
    return kExitOk;
}

// ---------------- command (shared contract) ----------------
bool isWriteCommand(std::string_view name) {
    return name == "branch.create" || name == "change.commit" || name == "revision.restore" || name == "checkpoint.create";
}

int cmdCommand(Ctx& c, const Args& a, std::istream& in) {
    c.json = true;  // the response is always the contract document
    if (a.positional.size() != 1 || !a.has("request")) return usage(c.err);
    std::string text;
    const std::string src = a.get("request");
    if (src == "-") {
        text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    } else {
        auto t = readText(src, kMaxRequestBytes + 1);
        if (!t.ok()) return refuse(c, {"ws.cli.io", "cannot read the request file: " + t.error().message}, kExitIo);
        text = t.value();
    }
    if (text.size() > kMaxRequestBytes) return refuse(c, {"ws.command.size", "the request is larger than 1 MiB; nothing was executed"}, kExitParse);
    auto req = Json::parse(text);
    if (!req.ok()) return refuse(c, {"ws.command.parse", "the request is not valid JSON: " + req.error().message}, kExitParse);
    const std::string name = req.value()["command"].asString();
    const std::string dir = a.positional[0];

    OpenedWorkspace opened;  // declared first: the store closes before the lock is released
    std::shared_ptr<WorkspaceStore> store;
    if (isWriteCommand(name)) {
        auto o = openForWrite(dir);
        if (!o.ok()) return refuse(c, o.error());
        opened = std::move(o).take();
        store = opened.store;
    } else {
        auto o = openReadOnly(dir);
        if (!o.ok()) return refuse(c, o.error());
        store = std::shared_ptr<WorkspaceStore>(std::move(o).take());
    }
    auto svc = WorkspaceService::open(*store);
    if (!svc.ok()) return refuse(c, svc.error());
    const Json response = executeCommand(svc.value(), req.value(), hostActor(Host::Cli));
    c.out << response.dump(1) << "\n";
    if (response["ok"].asBool()) return kExitOk;
    return exitCodeFor(response["error"]["code"].asString());
}

}  // namespace

int exitCodeFor(const std::string& code) {
    static const std::set<std::string> refused = {"ws.service.stale",    "ws.service.locked",  "ws.service.not_permitted", "ws.service.read_only",
                                                  "ws.service.noop",     "ws.service.exists",  "ws.store.read_only",       "ws.store.busy",
                                                  "ws.cli.in_use",       "ws.cli.exists",      "ws.cli.inside_workspace",  "ws.service.merge"};
    static const std::set<std::string> usageCodes = {"ws.cli.usage", "ws.service.branch", "ws.service.revision", "ws.service.limit",
                                                     "ws.service.name", "ws.service.text"};
    if (refused.count(code)) return kExitRefused;
    if (usageCodes.count(code)) return kExitUsage;
    if (code.rfind("ws.command.", 0) == 0) return kExitParse;
    if (code.rfind("ws.blob.", 0) == 0 || code.rfind("ws.envelope.", 0) == 0 || code == "ws.store.corrupt") return kExitValidation;
    if (code == "ws.cli.export") return kExitExport;
    return kExitIo;
}

int run(const std::vector<std::string>& args, std::ostream& out, std::ostream& err, std::istream& in) {
    if (args.empty()) return usage(err);
    const std::string& sub = args[0];
    if (sub == "--version") {
        out << "midigenesis_ws " MIDIGENESIS_VERSION "\n";
        return kExitOk;
    }
    if (sub == "--help" || sub == "help") {
        usage(out);
        return kExitOk;
    }
    const Args a = parseArgs(args, 1);
    Ctx c{out, err, a.has("json")};
    try {
        if (sub == "info") return cmdInfo(c, a);
        if (sub == "history") return cmdHistory(c, a);
        if (sub == "validate") return cmdValidate(c, a);
        if (sub == "export") return cmdExport(c, a);
        if (sub == "create") return cmdCreate(c, a);
        if (sub == "command") return cmdCommand(c, a, in);
    } catch (const std::exception& e) {
        return refuse(c, {"ws.cli.internal", std::string("unexpected failure: ") + e.what() + "; nothing further was written"}, kExitIo);
    }
    err << "error: unknown command '" << sub << "'\n";
    return usage(err);
}

}  // namespace mg::wscli
