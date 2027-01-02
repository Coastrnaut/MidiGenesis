// midigenesis_ws (MG-332). See ws_cli.h and specs/332-mg-332-cli-bridge/contracts/ws-cli.md.
#include "ws_cli.h"
#include "ws_cli_test_hook.h"

#include <algorithm>
#include <atomic>
#include <vector>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <istream>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <ostream>
#include <set>
#include <sstream>
#include <string_view>
#include <random>
#include <chrono>
#include <thread>
#include <tuple>

#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/workspace/damage_context.h"
#include "midigenesis/workspace/platform_transcript_cipher.h"
#include "midigenesis/workspace_qt/write_check.h"
#include "write_guard.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/help_request.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/key_text.h"
#include "midigenesis/core/option_number.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/written_folder.h"
#include "midigenesis/export/export_planned.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/orchestration/run_timeline.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/orchestration/run_trace.h"
#include "midigenesis/theory/theory.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_check.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/archive_open_report.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/health.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/song_folder_check.h"
#include "midigenesis/composer/quickstart.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/library_index.h"
#include "midigenesis/workspace/made_from.h"
#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/midi_reimport.h"
#include "midigenesis/workspace/reference_licence.h"
#include "midigenesis/workspace/rescue_note.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/take_history.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "option_table.h"
#include "studio_host.h"
#include "studio_request_read.h"
#include "factory_detach.h"
#include "factory_host.h"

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
    std::map<std::string, std::vector<std::string>> all;  // every value of a repeatable option (--root)
    bool has(const std::string& k) const { return opts.count(k) > 0; }
    std::string get(const std::string& k, const std::string& d = {}) const {
        auto it = opts.find(k);
        return it == opts.end() ? d : it->second;
    }
};

// MG-4870: a whole-number option, its whole text or a usage refusal.
Result<std::uint64_t> wholeOption(const Args& a, const std::string& name, std::uint64_t lowest = 0,
                                  std::uint64_t highest = std::numeric_limits<std::uint64_t>::max()) {
    auto n = readWhole("--" + name, a.get(name), lowest, highest);
    if (!n.ok()) return Error{"ws.cli.usage", n.error().message};
    return n;
}

// RP-178 F6-01/F6-02 (+F2-03): one option table per command (the usage lines name them). An unknown option, or a
// value option without a value ("--out" at the end, "--title --json"), is refused with exit 2 before anything is
// opened or written, naming the option and the near match when there is one.
using OptionTable = mg::cli::OptionTable;

const OptionTable* optionTableFor(const std::string& sub, const std::string& verb) {
    static const std::map<std::string, OptionTable> commands = {
        {"info", {{}, {"trace", "json"}}},
        {"history", {{"branch", "limit"}, {"json"}}},
        {"candidates", {{"branch"}, {"json"}}},  // MG-4186
        {"candidate", {{"id", "from", "branch", "note", "out"}, {"overwrite", "json"}}},  // MG-4145
        {"take-history", {{"task"}, {"json"}}},  // MG-2470
        {"validate", {{}, {"json"}}},
        {"export", {{"out", "branch", "revision", "format", "ports"}, {"overwrite", "json", "compact"}}},
        {"create", {{"title"}, {"json"}}},
        {"backup", {{"label", "into"}, {"json"}}},
        {"restore", {{"into"}, {"json"}}},
        {"check-archive", {{}, {"json"}}},
        {"command", {{"request", "min-free-mb"}, {"json", "allow-lock-override"}}},
        {"import", {{"into", "journal", "format", "title", "seed", "min-free-mb", "role-reading"}, {"lenient", "estimate", "json", "no-guard-pad-bass"}}},
        {"reimport", {{"branch", "min-free-mb"}, {"json", "mark-private"}}},
        {"reference", {{"branch", "base", "reference", "licence", "declared-by", "url", "date", "min-free-mb"}, {"add", "json"}}},
        {"health", {{"min-free-mb"}, {"json"}}},
        {"compose", {{"brief", "preset", "seed", "tempo", "key", "form", "title", "rounds", "time-limit", "min-free-mb"}, {"json", "progress"}}},
        {"merge", {{"from", "into", "base", "min-free-mb", "track", "bars", "answers"}, {"apply", "json", "accept-semantic"}}},  // MG-2974: accept-semantic as in studio branch merge (MG-745)
        {"promote", {{"candidate", "hash", "into", "base", "min-free-mb"}, {"apply", "json"}}},
    };
    static const std::map<std::string, OptionTable> library = {
        {"rebuild", {{"index", "root", "depth"}, {"json"}, {"root"}}},  // MG-1646: --root is repeatable
        {"list", {{"index", "recent"}, {"json"}}},
        {"resolve", {{"index", "root", "depth"}, {"json"}, {"root"}}},
        {"opened", {{"index"}, {"json"}}},
        {"forget", {{"index"}, {"json"}}},
    };
    static const std::map<std::string, OptionTable> album = {
        {"show", {{}, {"json"}}},
        {"set", {{"file", "base", "made-from", "reason", "min-free-mb"}, {"json"}}},
        {"add-track", {{"mgl", "id", "title", "slot", "seed", "base", "min-free-mb"}, {"json", "no-guard-pad-bass"}}},
        {"sequence", {{"base", "reason", "min-free-mb"}, {"apply", "json"}}},
        {"check", {{}, {"json", "motifs"}}},
        {"metrics", {{}, {"json"}}},
        {"history", {{}, {"json"}}},
        {"export", {{"out"}, {"overwrite", "json"}}},
    };
    const std::map<std::string, OptionTable>& m = sub == "library" ? library : sub == "album" ? album : commands;
    const std::string& key = (sub == "library" || sub == "album") ? verb : sub;
    auto it = m.find(key);
    return it == m.end() ? nullptr : &it->second;
}

// Parses with the command's table; `error` is set (and nothing else is trusted) when the command line is refused.
Args parseArgs(const std::vector<std::string>& a, std::size_t from, const OptionTable& table, const std::string& command, std::string& error,
               bool& help) {
    const auto p = mg::cli::parseOptions(a, from, table, command);
    Args out;
    out.positional = p.positional;
    out.opts = p.values;
    out.all = p.all;
    error = p.error;
    help = p.help;
    return out;
}

struct Ctx {
    std::ostream& out;
    std::ostream& err;
    bool json = false;
    std::string dir;  // MG-4114: the command's first argument (the song directory for song commands)
};

Result<std::unique_ptr<SqliteWorkspaceStore>> openReadOnly(const std::string& dir);

// MG-4114: a stored-object damage message names the newest version using the object, its date, names and the part. The
// song is opened read-only; when it cannot be opened (the first argument is not a song) the message stays as it is.
std::string namedDamage(const Ctx& c, const Error& e) {
    if (!isDamageCode(e.code) || c.dir.empty() || !firstContentHash(e.message)) return e.message;
    auto store = openReadOnly(c.dir);
    if (!store.ok()) return e.message;
    return withDamageContext(*store.value(), e.code, e.message);
}

int refuse(Ctx& c, const Error& e, int code = -1) {
    const int exit = code >= 0 ? code : exitCodeFor(e.code);
    const std::string message = namedDamage(c, e);
    if (c.json) {
        Json j = Json::object();
        j["ok"] = false;
        Json er = Json::object();
        er["code"] = e.code;
        er["message"] = message;
        j["error"] = er;
        c.out << j.dump(1) << "\n";
    } else {
        c.err << "error: " << e.code << ": " << message << "\n";
    }
    return exit;
}

int usage(std::ostream& o) {
    o << "midigenesis_ws " MIDIGENESIS_VERSION " - song workspace command line\n"
         "Works without a network, with two exceptions: factory can start Claude Code; studio critique run and studio critique s5a can ask a\n"
         "model server on this computer.\n"
         "usage:\n"
         "  midigenesis_ws --version\n"
         "  midigenesis_ws create DIR --title TEXT [--json]\n"
         "  midigenesis_ws info DIR [--trace] [--json]\n"
         "  midigenesis_ws history DIR [--branch NAME|ID] [--limit N] [--json]\n"
         "  midigenesis_ws candidates DIR [--branch NAME|ID] [--json]\n"
         "  midigenesis_ws candidate export DIR --id ID --out SCORE.json [--branch NAME|ID] [--overwrite] [--json]   (writes a\n"
         "      kept candidate's notes as a score file, to edit and keep as its child)\n"
         "  midigenesis_ws candidate edit DIR --id ID --from SCORE.json [--branch NAME|ID] [--note TEXT] [--json]   (keeps the\n"
         "      score as a child of a kept candidate; scope and locks are checked against it; the song is not changed)\n"
         "  midigenesis_ws take-history DIR [--task ID] [--json]   (every request of one AI task and its retries; without --task: the tasks)\n"
         "  midigenesis_ws validate DIR [--json]\n"
         "  midigenesis_ws export DIR --out FILE [--branch NAME|ID | --revision ID] [--format mid|mgproj|json] [--ports N] [--overwrite] [--json]\n"
         "                 (with --format the file name must end with that format's extension: .mid or .midi, .mgproj, .json;\n"
         "                 --ports: a song from several MIDI ports as FILE-port1.mid, FILE-port2.mid and so on)\n"
         "  midigenesis_ws export DIR --out FILE.mgarchive [--format archive] [--compact] [--overwrite] [--json]   (the whole song in one file; --compact: DEFLATE entries, MG-3851)\n"
         "  midigenesis_ws backup DIR [--label TEXT] [--into FOLDER] [--json]   (a checked copy in DIR/backups, or in FOLDER)\n"
         "  midigenesis_ws restore BACKUP_FOLDER|FILE.mgarchive --into NEWDIR [--json]   (makes a new song; never replaces one)\n"
         "  midigenesis_ws check-archive FILE.mgarchive [--json]   (is it the whole song, here? restores a temporary copy)\n"
         "  midigenesis_ws command DIR --request FILE|- [--min-free-mb N] [--allow-lock-override]   (mg.workspace.command/1 request;\n"
         "                 response on stdout; a change that clears a lock is refused without --allow-lock-override)\n"
         "  midigenesis_ws import [SOURCE] --into DIR [--journal FILE] [--format mgproj|midi|mgl|songtext] [--title TEXT] [--seed N] [--no-guard-pad-bass] [--role-reading program_v1|program_v2] [--min-free-mb N] [--json]\n"
         "                 [--lenient]   (read a damaged MIDI file as far as possible and list what was lost)\n"
         "                 [--estimate]  (guess sections and chords of a MIDI file that has none; the chords are marked as estimated)\n"
         "  midigenesis_ws reimport DIR FILE.mid [--branch NAME|ID] [--mark-private] [--min-free-mb N] [--json]   (a MIDI file edited in a DAW, as a new\n"
         "                 version of this song; the version before it stays in the history; --mark-private: a song with private\n"
         "                 parts becomes private as a whole, because the file can't say which notes they are)\n"
         "  midigenesis_ws library rebuild|list|resolve|opened|forget ... --index FILE   (see docs/cli/README.md)\n"
         "  midigenesis_ws health DIR [--min-free-mb N] [--json]\n"
         "  midigenesis_ws album show|set|add-track|sequence|check|metrics|history|export DIR ...   (MG-629; `album` alone lists the options)\n"
         "  midigenesis_ws reference DIR [--branch NAME|ID] [--json]   (MG-1637: the song's reference licence declarations)\n"
         "  midigenesis_ws reference DIR --add --reference TEXT --licence TEXT --declared-by NAME --url URL --date YYYY-MM-DD\n"
         "                           --base TOKEN [--branch NAME|ID] [--min-free-mb N] [--json]   (one new version by the person)\n"
         "  midigenesis_ws compose DIR [--brief TEXT|BRIEF.json] [--preset ID] [--seed N] [--tempo BPM] [--key NOTE:scale] [--form F] [--title TEXT] [--rounds 0..3]\n"
         "                 [--time-limit SECONDS] [--progress] [--min-free-mb N] [--json]   (full song + critique/revision rounds offline, as draft branches; main unchanged)\n"
         "  midigenesis_ws merge DIR --from SOURCE --into BRANCH [--track ID | --bars FROM-TO] [--answers KEY=CHOICE,...]\n"
         "                       [--base TOKEN --apply [--accept-semantic]] [--min-free-mb N] [--json]\n"
         "  midigenesis_ws promote DIR --candidate REV --hash HASH --into BRANCH [--base TOKEN --apply] [--min-free-mb N] [--json]\n"
         "                 (MG-654: preview without --apply; --apply commits as you against the reviewed target token)\n"
         "  midigenesis_ws studio <command> (--project DIR | --input FILE) [--json] [--dry-run] [--clock UTC] [--seed N] ...\n"
         "                 (mg.studio.cli/1 command family: info, snapshot, do; run `midigenesis_ws studio --help`)\n"
         "exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation, 6 export, 7 refused (in use, stale, locked, read-only, busy, existing target), 9 time limit reached (compose --time-limit)\n";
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
    o.leaveFolderAsItIs = true;  // ruling 619: a command that only reads writes nothing in the song folder (MG-2278 way)
    if (readOnlyOpenHookForTest()) readOnlyOpenHookForTest()(o);
    auto s = openSongFile(dbPathOf(dir), o);
    if (!s.ok()) {
        Error e = s.error();
        if (songFileNotReadable(e.code)) return e;  // MG-4859: it says already that nothing was changed
        e.message += " (opened read-only without the project lock; nothing was changed)";
        return e;
    }
    return s;
}

// MG-4909: what the read-only open of `validate` and `health` found. An older format is checked as it is: nothing is
// upgraded or written. When another window upgrades the song between the opens or during the check, it is opened once more.
struct SongForCheck {
    std::unique_ptr<SqliteWorkspaceStore> store;           // this program's format
    std::optional<SqliteWorkspaceStore::OlderFormat> older;  // else an older format, with what is damaged in it
    Error error;                                           // else why neither
};

SongForCheck openForCheck(const std::string& dir) {
    SongForCheck out;
    for (int attempt = 0; attempt < 2; ++attempt) {
        auto store = openReadOnly(dir);
        if (store.ok()) {
            out.store = std::move(store).take();
            return out;
        }
        out.error = store.error();
        if (out.error.code != "ws.store.read_only") return out;
        SqliteOptions o;
        o.readOnly = true;
        o.integrityCheckOnly = true;
        if (readOnlyOpenHookForTest()) readOnlyOpenHookForTest()(o);
        auto asItIs = SqliteWorkspaceStore::open(dbPathOf(dir), o);
        if (!asItIs.ok()) {
            out.error = asItIs.error();
            return out;
        }
        if (!asItIs.value()->schemaPending()) continue;  // upgraded meanwhile
        auto older = asItIs.value()->olderFormat();
        if (older.ok()) {
            out.older = std::move(older).take();
            return out;
        }
        out.error = older.error();
        if (out.error.code != "ws.store.invalid") return out;  // else upgraded meanwhile
    }
    out.error = {"ws.store.busy", "another window changed the song while it was read"};
    return out;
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
// MG-2538: the last session ended without closing the song (its record says so and no process holds the lock) or it left
// unfinished composer tasks. `drafts`: the active drafts written since the session that ended early started.
struct EndedEarly {
    bool interrupted = false;
    std::string reason;
    std::vector<std::string> drafts;
};

Result<EndedEarly> endedEarly(WorkspaceService& svc, const LockProbe& probe) {
    EndedEarly out;
    if (probe.held) return out;
    if (probe.holder && !probe.holder->released) {
        out.reason = "the previous session ended without closing the workspace";
        auto written = orch::draftsSince(svc, probe.holder->startedAt);
        if (!written.ok()) return written.error();
        out.drafts = std::move(written).take();
    }
    if (auto saved = latestDrafts(svc, "main"); saved.ok())
        if (auto text = saved->get(kSessionDraftKey))
            if (auto rec = parseSessionRecord(*text); rec.ok())
                if (const auto a = sessionAttention(rec.value()); a.needed) out.reason += (out.reason.empty() ? "" : "; ") + a.reason;
    out.interrupted = !out.reason.empty();
    return out;
}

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
    auto early = endedEarly(svc.value(), probe.value());
    if (!early.ok()) return refuse(c, early.error());
    std::optional<orch::RunTrace> trace;
    if (a.has("trace")) {
        auto t = orch::runTrace(*store.value());
        if (!t.ok()) return refuse(c, t.error());
        trace = std::move(t).take();
    }
    const WorkspaceRecord& w = svc->info();
    // MG-4128: the provider the song was made with (this command does not read the studio's provider settings).
    const composer::SongProviderNotice provider = composer::songProviderNotice(svc.value(), "main", nullptr);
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
        j["interrupted"] = early->interrupted;
        j["interrupted_reason"] = early->reason;
        Json drafts = Json::array();
        for (const auto& d : early->drafts) drafts.push(Json(d));
        j["incomplete_branches"] = drafts;
        j["recorded_provider"] = composer::songProviderNoticeJson(provider);
        if (trace) j["trace"] = orch::runTraceJson(*trace);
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
    if (early->interrupted) {
        c.out << "stopped   " << early->reason << "\n";
        for (const auto& d : early->drafts) c.out << "  unfinished draft " << d << "\n";
    }
    if (!provider.message.empty()) c.out << "provider  " << provider.message << "\n";
    if (trace) c.out << orch::runTraceText(*trace);
    return kExitOk;
}

// ---------------- history ----------------
int cmdHistory(Ctx& c, const Args& a) {
    if (a.positional.size() != 1) return usage(c.err);
    std::size_t limit = 20;
    if (a.has("limit")) {
        const auto n = wholeOption(a, "limit", 1, 1000);
        if (!n.ok()) return refuse(c, n.error(), kExitUsage);
        limit = static_cast<std::size_t>(n.value());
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

// The history check (MG-4050) is ws::historyProblems (damage_context.h), shared with the studio host.

// ---------------- candidates (MG-4186) ----------------
// The branch's kept candidates (number, id, state, source, tool), then each damaged kept record (number, id, code, words).
// Read-only; exit 0 when the list was read.
int cmdCandidates(Ctx& c, const Args& a) {
    if (a.positional.size() != 1) return usage(c.err);
    auto store = openReadOnly(a.positional[0]);
    if (!store.ok()) return refuse(c, store.error());
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return refuse(c, svc.error());
    const std::string branch = a.get("branch", "main");
    auto flow = orch::CandidateFlow::open(svc.value(), branch);
    if (!flow.ok()) return refuse(c, flow.error());
    const auto kept = flow->list();
    const auto& damaged = flow->damaged();
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["branch"] = branch;
        Json cs = Json::array();
        for (const auto& k : kept) {
            Json e = Json::object();
            e["number"] = Json(static_cast<std::int64_t>(flow->keptNumber(k.record.id)));
            e["id"] = k.record.id;
            e["state"] = std::string(orch::candidateStateName(k.state));
            e["source"] = std::string(orch::candidateSourceName(k.source));
            e["tool"] = k.record.details.tool;
            if (!k.record.details.parentIds.empty()) e["parent"] = k.record.details.parentIds.front();  // MG-4145
            cs.push(e);
        }
        j["candidates"] = cs;
        Json ds = Json::array();
        for (const auto& d : damaged) {
            Json e = Json::object();
            e["number"] = Json(static_cast<std::int64_t>(d.number));
            e["id"] = d.id;
            e["code"] = d.code;
            e["reason"] = d.reason;
            ds.push(e);
        }
        j["damaged"] = ds;
        c.out << j.dump(1) << "\n";
        return kExitOk;
    }
    for (const auto& k : kept) {
        const int n = flow->keptNumber(k.record.id);
        c.out << (n ? "kept candidate " + std::to_string(n) : std::string("old candidate")) << ": " << k.record.id.substr(0, 12) << "  "
              << orch::candidateStateName(k.state) << "  " << orch::candidateSourceName(k.source) << "  " << k.record.details.tool;
        if (!k.record.details.parentIds.empty()) c.out << "  child of " << k.record.details.parentIds.front().substr(0, 12);  // MG-4145
        c.out << "\n";
    }
    for (const auto& d : damaged) c.out << "damaged: kept candidate " << d.number << ": " << d.code << ": " << d.reason << "\n";
    c.out << kept.size() << " kept candidate(s)";
    if (!damaged.empty()) c.out << ", " << damaged.size() << " cannot be read (they stay stored and cannot be applied)";
    c.out << "; nothing was changed\n";
    return kExitOk;
}

// MG-2470: every request of one AI task, its retries and the one candidate they led to; without --task the tasks that
// made requests. Read-only: nothing is sent, written or decided here.
int cmdTakeHistory(Ctx& c, const Args& a) {
    if (a.positional.size() != 1) return usage(c.err);
    auto store = openReadOnly(a.positional[0]);
    if (!store.ok()) return refuse(c, store.error());
    if (!a.has("task")) {
        auto tasks = tasksWithTakes(*store.value());
        if (!tasks.ok()) return refuse(c, tasks.error());
        if (c.json) {
            Json list = Json::array();
            for (const auto& t : tasks.value())
                list.push(Json(JsonObject{{"task", Json(t.task.str())}, {"role", Json(t.role)}, {"takes", Json(static_cast<std::uint64_t>(t.takes))}}));
            c.out << Json(JsonObject{{"schema", Json(kTakeHistorySchema)}, {"ok", Json(true)}, {"tasks", list}}).dump(1) << "\n";
            return kExitOk;
        }
        if (tasks->empty()) c.out << "no AI task of this song has made a request\n";
        for (const auto& t : tasks.value()) c.out << t.task.str() << " " << t.role << " takes=" << t.takes << "\n";
        return kExitOk;
    }
    auto id = TaskId::parse(a.get("task"));
    if (!id.ok()) return refuse(c, id.error());
    auto h = readTakeHistory(*store.value(), id.value());
    if (!h.ok()) return refuse(c, h.error());
    if (c.json) {
        Json j = takeHistoryToJson(h.value());
        j["ok"] = true;
        c.out << j.dump(1) << "\n";
        return kExitOk;
    }
    if (h->chains.empty()) c.out << "this task has made no request\n";
    auto orDash = [](const std::string& s) { return s.empty() ? std::string("-") : s; };
    int n = 0;
    for (const auto& chain : h->chains) {
        ++n;
        for (const auto& t : chain.takes)
            c.out << "chain " << n << " take " << t.take << " " << t.attempt.str() << " " << outcomeName(t.outcome) << " class=" << orDash(t.failureClass)
                  << " decision=" << orDash(t.decision) << " counted=" << (t.countedMicros ? std::to_string(*t.countedMicros) : "unknown")
                  << " retry_of=" << (t.retryOf ? t.retryOf->str() : "-") << " by=" << orDash(t.retriedBy) << "\n";
        if (!chain.problem.empty()) c.out << "chain " << n << " " << chain.problem << ": no candidate is named; its records do not agree\n";
        else if (chain.candidate)
            c.out << "chain " << n << " candidate " << chain.candidate->str() << " proposal "
                  << (chain.proposal ? proposalStatusName(*chain.proposal) : std::string_view(kTakeNotRecorded)) << "\n";
        else c.out << "chain " << n << " no candidate\n";
    }
    if (h->truncated > 0) c.out << h->truncated << " later chains are not shown\n";
    return kExitOk;
}

// ---------------- validate ----------------
int cmdValidate(Ctx& c, const Args& a) {
    if (a.positional.size() != 1) return usage(c.err);
    SongForCheck song = openForCheck(a.positional[0]);
    std::vector<std::string> problems;
    if (song.store) {
        auto found = song.store->songProblems();  // MG-5015: every damage named, also when it stops a check
        if (found.ok()) {
            problems = std::move(found).take();
        } else {  // not readable now, which says nothing about damage
            song.error = found.error();
            song.store.reset();
        }
    }
    const auto& store = song.store;
    if (!store) {
        // A missing directory or database is an I/O error; an existing database the engine cannot open is damaged.
        const std::string& code = song.error.code;
        if (!song.older && (code == "ws.cli.not_found" || code == "ws.cli.not_workspace" || code == "ws.schema.newer")) return refuse(c, song.error);
        if (songFileNotReadable(code)) return refuse(c, song.error);  // MG-4859: the song was not looked at
        const bool unchecked = !song.older && songCouldNotBeRead(code);
        // MG-4909: an older format is not damage; what is damaged in such a file is named.
        const auto& older = song.older;
        const std::vector<std::string> found = older ? older->problems : std::vector<std::string>{code + ": " + song.error.message};
        if (c.json) {
            Json j = Json::object();
            j["ok"] = found.empty();
            j["branches"] = 0;
            j["versionsChecked"] = 0;
            Json ps = Json::array();
            for (const auto& p : found) ps.push(p);
            j["problems"] = ps;
            Json chain = Json::object();
            chain["status"] = "not_checked";
            j["auditChain"] = chain;
            if (found.empty()) j["olderFormat"] = olderFormatJson(older->schema);
            if (unchecked) j["couldNotCheck"] = true;
            c.out << j.dump(1) << "\n";
        } else if (found.empty()) {
            c.out << olderFormatText(older->schema) << "\n" << olderFormatChecked() << "\nnothing was changed\n";
        } else if (unchecked) {
            c.out << "the song could not be checked: " << found.front()
                  << "\nnothing was changed. Close other programs that use the song, check that you may read its folder, and run validate again\n";
        } else {
            for (const auto& p : found) c.out << "problem: " << p << "\n";
            c.out << (older ? "the song file is damaged; " : "the workspace database could not be opened for checking; ")
                  << "nothing was changed. Keep it as it is and "
                     "recover into a new workspace: midigenesis_ws restore BACKUP_FOLDER|FILE.mgarchive --into NEWDIR, or in the "
                     "studio File > Restore Backup as New Workspace (backups are in this workspace's backups folder) or "
                     "File > Import Portable Archive as New Workspace"
                  << (older ? olderExportAdvice(found) : std::string()) << "\n";
        }
        if (found.empty()) return kExitOk;  // 0: nothing is wrong and nothing needs doing; --json says olderFormat
        return kExitValidation;
    }
    // MG-1718: the provider audit hash chain (read-only; never repaired here).
    AuditChainReport chain;
    Result<AuditBuilds> builds = AuditBuilds{};
    Result<std::vector<ProviderAuditRecord>> audits = std::vector<ProviderAuditRecord>{};
    {
        auto reader = store->read();  // released at once: the checks after this one open their own transaction
        if (reader.ok()) builds = auditBuilds(*reader.value());  // MG-2609
        audits = reader.ok() ? reader.value()->providerAuditEntries(static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))
                             : Result<std::vector<ProviderAuditRecord>>(reader.error());
    }
    if (!audits.ok()) {
        chain.status = "unreadable";
        problems.push_back(audits.error().code + ": " + audits.error().message);
    } else {
        AuditBuilds none;  // MG-4643: the build records are witnesses; none could be read
        none.damaged = 1;
        chain = verifyAuditChain(audits.value(), builds.ok() ? builds.value() : none);
        if (chain.status == "broken")
            problems.push_back("audit_chain_broken: provider audit row " + std::to_string(chain.brokenAt) + ": " + chain.reason);
    }
    std::map<std::string, std::uint64_t> rowsPerBuild;  // MG-2609
    std::uint64_t rowsWithoutBuild = 0;
    if (audits.ok()) {
        if (!builds.ok()) problems.push_back(builds.error().code + ": " + builds.error().message);
        else if (builds->damaged) problems.push_back("audit_build_damaged: " + std::to_string(builds->damaged) + " audit build record(s) cannot be read");
        for (const auto& row : audits.value()) {
            const Toolchain* t = nullptr;
            if (builds.ok())
                if (auto it = builds->byRow.find(row.seq); it != builds->byRow.end()) t = &it->second;
            if (t) ++rowsPerBuild[t->engineVersion + " " + t->sourceCommit];
            else ++rowsWithoutBuild;
        }
    }
    std::size_t branchCount = 0, versions = 0;
    auto svc = WorkspaceService::open(*store);
    if (!svc.ok()) {
        problems.push_back(unreadableHistory(svc.error()));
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
    if (svc.ok())  // MG-4050: damage in the history graph and the commit records
        for (auto& p : historyProblems(svc.value())) problems.push_back(std::move(p));
    nameDamageLines(*store, problems);  // MG-4114
    const bool clean = problems.empty();
    if (c.json) {
        Json j = Json::object();
        j["ok"] = clean;
        j["branches"] = Json(static_cast<std::uint64_t>(branchCount));
        j["versionsChecked"] = Json(static_cast<std::uint64_t>(versions));
        Json ac = Json::object();
        ac["status"] = chain.status;
        ac["chained"] = Json(static_cast<std::uint64_t>(chain.chained));
        ac["unchained"] = Json(static_cast<std::uint64_t>(chain.unchained));
        if (chain.status == "broken") {
            ac["brokenAt"] = Json(static_cast<std::int64_t>(chain.brokenAt));
            ac["reason"] = chain.reason;
        }
        Json perBuild = Json::array();
        for (const auto& [name, rows] : rowsPerBuild) {
            Json b = Json::object();
            b["build"] = name;
            b["rows"] = Json(rows);
            perBuild.push(b);
        }
        ac["builds"] = perBuild;  // MG-2609
        ac["withoutBuild"] = Json(rowsWithoutBuild);
        j["auditChain"] = ac;
        Json ps = Json::array();
        for (const auto& p : problems) ps.push(p);
        j["problems"] = ps;
        c.out << j.dump(1) << "\n";
    } else {
        c.out << "checked " << branchCount << " branches and " << versions << " versions\n";
        if (chain.status == "broken")
            c.out << "audit chain: broken at row " << chain.brokenAt << " (" << chain.reason << ")\n";
        else if (chain.status == "intact")
            c.out << "audit chain: intact, " << chain.chained << " chained rows, " << chain.unchained << " unchained rows\n";
        else if (chain.status == "unchecked")  // MG-4643
            c.out << "audit chain: unchecked, " << chain.unchained << (chain.unchained == 1 ? " row" : " rows") << " from an older version\n";
        else if (chain.status == "incomplete")
            c.out << "audit chain: not fully checked, because the build records of AI exchanges can't all be read\n";
        else
            c.out << "audit chain: " << chain.status << "\n";
        for (const auto& [name, rows] : rowsPerBuild) c.out << "audit rows written by " << name << ": " << rows << "\n";
        if (rowsWithoutBuild) c.out << "audit rows without a recorded build: " << rowsWithoutBuild << "\n";
        if (clean) c.out << "no problems found\n";
        for (const auto& p : problems) c.out << "problem: " << p << "\n";
        if (!clean)
            c.out << "nothing was changed; keep this workspace as it is and export an intact version (midigenesis_ws export DIR "
                     "--revision ID --out FILE), or recover into a new workspace (midigenesis_ws restore BACKUP_FOLDER --into "
                     "NEWDIR, or in the studio File > Restore Backup as New Workspace; backups are in this workspace's backups "
                     "folder)\n";
    }
    return clean ? kExitOk : kExitValidation;
}

// ---------------- export ----------------
// One way: `target` is `dir` or lies inside it (import and restore, which never replace a folder, and the first export
// check). MG-4721: the shared mg::isInsideDir with the case rule of mg::overlapsDir (links resolved, case ignored on
// Windows and wherever the drive ignores it or cannot tell).
// MG-4870: names that differ are asked by the folders themselves (a network path, a mapped drive); a place that cannot be examined counts as inside.
SameFile placeIn(const fs::path& target, const fs::path& dir) { return mg::compareInside(target, dir, mg::overlapCaseRule(target, dir)); }
bool insideDir(const fs::path& target, const fs::path& dir) { return placeIn(target, dir) != SameFile::No; }
Error insideError(const std::string& target, const std::string& dir, const std::string& inside) {
    return {"ws.cli.inside_workspace", placeText(placeIn(pathFromUtf8(target), pathFromUtf8(dir)), pathFromUtf8(target), inside)};
}

// MG-4721: an export target that holds the workspace (DIR lies inside it) is refused like one inside it.
bool holdsDir(const fs::path& target, const fs::path& dir) { return mg::overlapsDir(target, dir) && !insideDir(target, dir); }

// MG-4721 (FR-002, J4721b N1): the same two relations by folder identity, so a second path to the workspace, to a folder
// above it or to a folder inside it (a UNC or admin-share path, a mapped drive, a bind mount) is refused too.
bool insideById(const fs::path& target, const fs::path& dir) { return mg::detail::identityInside(target, dir); }
bool holdsById(const fs::path& target, const fs::path& dir) { return mg::detail::identityHolds(target, dir); }

// MG-4721 (FR-002, R7): the album target made absolute and normal, without a trailing separator, so every name derived
// from it sits beside it. Empty for the root of a drive (it names no folder).
// MG-4721 FR-013 (lead decision after Music's review): with --overwrite an existing album target is replaced only when it is
// an unchanged earlier export: every entry at any depth is a top-level file listed in its manifest.json (schema
// mg.album.export/1, each track's mgl and mid with their sha256) with a matching hash; manifest.json and a .DS_Store,
// Thumbs.db or desktop.ini are the only other entries. Returns the refusal text (owner wording), or empty when the folder may be replaced. The run's own temporary and
// set-aside folders sit beside the target, never inside it, so they never appear here.
// The files an album folder's manifest.json lists (file name -> sha256); nullopt when it has no readable manifest.
std::optional<std::map<std::string, std::string>> albumListedFiles(const fs::path& folder) {
    auto text = readText(pathToUtf8(folder / "manifest.json"), 64u * 1024u * 1024u);
    if (!text.ok()) return std::nullopt;
    auto parsed = Json::parse(text.value());
    if (!parsed.ok() || !parsed.value().isObject() || parsed.value()["schema"].asString() != "mg.album.export/1" ||
        !parsed.value()["tracks"].isArray())
        return std::nullopt;
    std::map<std::string, std::string> listed;
    for (const auto& tr : parsed.value()["tracks"].asArray()) {
        for (const char* kind : {"mgl", "mid"}) {
            const std::string name = tr[kind].asString();
            if (!name.empty()) listed[name] = tr[std::string(kind) + "_sha256"].asString();
        }
    }
    return listed;
}

std::string notAnUnchangedExport(const fs::path& target) {
    const std::string noManifest = "the target folder has no readable album manifest (manifest.json), so it is not an earlier export; an export "
                                   "replaces only an unchanged earlier export. Nothing was changed";
    const auto read = albumListedFiles(target);
    if (!read) return noManifest;
    const std::map<std::string, std::string>& listed = *read;  // file name -> sha256
    // MG-4915's shared rule (written_folder.h); `false`: a .DS_Store, Thumbs.db or desktop.ini does not count (J4721d).
    std::vector<std::string> offenders;
    for (const auto& n : mg::notAsWritten(target, listed, {"manifest.json"}, false)) {
        if (n.name == ".") return noManifest;  // the folder cannot be read
        offenders.push_back(n.name);
    }
    if (offenders.empty()) return {};
    std::sort(offenders.begin(), offenders.end());
    std::string names;
    for (std::size_t i = 0; i < offenders.size() && i < 3; ++i) names += (i ? ", '" : "'") + offenders[i] + "'";
    if (offenders.size() > 3) names += " and " + std::to_string(offenders.size() - 3) + " more";
    return "the target folder is not an unchanged album export: " + names +
           " are not files it wrote, or were changed since; an export replaces only an unchanged earlier export. Nothing was changed";
}

// MG-4721 FR-014: the test-only pause before the replace step (research R9), read only when MG_TEST_ALBUM_EXPORT_GATE is set:
// writes <file>.waiting, then waits up to 30 s for <file>.
// MG-4721 FR-015: the same pause just before the final removal of the set-aside copy (MG_TEST_ALBUM_EXPORT_REMOVE_GATE).
void testPause(const char* variable) {
    const char* gate = std::getenv(variable);
    if (gate == nullptr || *gate == '\0') return;
    const fs::path g = pathFromUtf8(gate);
    std::error_code ec;
    (void)writeTextAtomic(pathToUtf8(g) + ".waiting", "waiting\n", false);
    for (int i = 0; i < 300 && !fs::exists(g, ec); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

// MG-4458 FR-003 (research R1): one lock per parent folder, named like MG-1041's swap lock but its own prefix.
bool takeAlbumExportLock(std::unique_ptr<platform::NamedProcessLock>& lock, const fs::path& parent) {
    std::error_code ec;
    fs::path folder = fs::canonical(parent, ec);
    if (ec) folder = fs::absolute(parent, ec);
    const auto user = platform::getEnv(platform::kWindows ? "USERNAME" : "USER");
    lock = std::make_unique<platform::NamedProcessLock>("album-" + sha256Hex(pathToGenericUtf8(folder) + "\n" + user.value_or("")).substr(0, 32));
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!lock->acquire(false)) {
        if (lock->createFailed() || std::chrono::steady_clock::now() >= end) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    return true;
}

// MG-4458 FR-001 (research R2): folders beside T named exactly <T name>.mgold-<16 hex> or <T name>.mgtmp-<16 hex>, sorted.
// Outside reading finding 5b: the name in other letter case counts too where the drive ignores case (the FR-002 rule).
std::vector<fs::path> albumLeftovers(const fs::path& target) {
    std::vector<fs::path> found;
    const bool anyCase = mg::overlapCaseRule(target.parent_path(), target.parent_path()) == mg::CaseRule::Insensitive;
    const auto folded = [anyCase](std::string s) {
        if (anyCase)
            for (auto& ch : s)
                if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
        return s;
    };
    const std::string base = folded(pathToUtf8(target.filename()));
    std::error_code ec;
    for (fs::directory_iterator it(target.parent_path(), ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        const std::string head = folded(name.substr(0, std::min(name.size(), base.size())));
        for (const char* tag : {".mgold-", ".mgtmp-"}) {
            const std::string prefix = base + tag;
            if (name.size() != prefix.size() + 16 || head != base || name.compare(base.size(), prefix.size() - base.size(), tag) != 0) continue;
            if (std::all_of(name.begin() + static_cast<std::ptrdiff_t>(prefix.size()), name.end(),
                            [](char ch) { return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'); }))
                found.push_back(it->path());
        }
    }
    std::sort(found.begin(), found.end());
    return found;
}

fs::path albumTarget(const std::string& out) {
    std::error_code ec;
    fs::path p = fs::absolute(pathFromUtf8(out), ec);
    if (ec) p = pathFromUtf8(out);
    p = p.lexically_normal();
    while (p.has_relative_path() && p.filename().empty()) p = p.parent_path();
    return p.has_relative_path() ? p : fs::path{};
}

// MG-4721 FR-012: a symbolic link or (Windows) a junction, never followed (the platform seam decides).
bool isLinkOrJunction(const fs::path& p) {
    std::error_code ec;
    const fs::file_status st = fs::symlink_status(p, ec);
    return !ec && mg::platform::isLinkOrReparsePoint(st);
}

// MG-4721: 16 lower-case hex digits for a run-owned folder name.
std::string randomHex16() {
    std::random_device rd;
    char buf[17];
    std::snprintf(buf, sizeof buf, "%08x%08x", static_cast<unsigned>(rd()), static_cast<unsigned>(rd()));
    return std::string(buf, 16);
}

std::string lowerExt(const fs::path& p) {
    std::string e = pathToUtf8(p.extension());
    std::transform(e.begin(), e.end(), e.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return e;
}

// MG-1787: the one table of export formats and the file name extensions each writes; it guesses a format from a name and
// checks a name against --format.
struct FormatExtensions { const char* format; std::vector<std::string> extensions; };
const std::vector<FormatExtensions>& formatExtensions() {
    static const std::vector<FormatExtensions> table = {
        {"mid", {".mid", ".midi"}}, {"mgproj", {".mgproj"}}, {"json", {".json"}}, {"archive", {kArchiveExtension}}};
    return table;
}
std::string formatForExtension(const std::string& ext) {
    for (const auto& f : formatExtensions())
        if (std::find(f.extensions.begin(), f.extensions.end(), ext) != f.extensions.end()) return f.format;
    return "";
}
std::vector<std::string> extensionsOf(const std::string& format) {
    for (const auto& f : formatExtensions())
        if (format == f.format) return f.extensions;
    return {};
}

int exportWholeSong(Ctx& c, const std::string& dir, const fs::path& target, bool overwrite, bool compact);  // MG-1644, MG-3851

int cmdExport(Ctx& c, const Args& a) {
    if (a.positional.size() != 1 || !a.has("out")) return usage(c.err);
    if (a.has("branch") && a.has("revision")) return refuse(c, {"ws.cli.usage", "give either --branch or --revision, not both"}, kExitUsage);
    const std::string dir = a.positional[0];
    const fs::path target = pathFromUtf8(a.get("out"));
    std::string format = a.get("format");
    if (format.empty()) format = formatForExtension(lowerExt(target));
    if (format != "mid" && format != "mgproj" && format != "json" && format != "archive")
        return refuse(c, {"ws.cli.usage", "unknown export format; use --format mid, mgproj, json or archive (or a .mid, .mgproj, .json or "
                                          ".mgarchive file name)"},
                      kExitUsage);
    if (format == "archive" && (a.has("branch") || a.has("revision")))
        return refuse(c, {"ws.cli.usage", "an archive holds the whole song with every version; leave out --branch and --revision"}, kExitUsage);
    if (a.has("compact") && format != "archive")  // MG-3851
        return refuse(c, {"ws.cli.usage", "--compact applies only to a whole-song archive (.mgarchive)"}, kExitUsage);
    std::uint64_t ports = 1;  // MG-4868
    if (a.has("ports")) {
        if (format != "mid") return refuse(c, {"ws.cli.usage", "--ports is for a MIDI file (--format mid)"}, kExitUsage);
        auto n = wholeOption(a, "ports", 1, 32);
        if (!n.ok()) return refuse(c, n.error(), kExitUsage);
        ports = n.value();
    }
    if (format == "archive" && lowerExt(target) != kArchiveExtension)
        return refuse(c, {"ws.cli.usage", "the name of an archive must end with .mgarchive"}, kExitUsage);
    if (a.has("format")) {  // MG-1787: the name must end with one of the format's own extensions; checked before any disk access
        const std::string e = lowerExt(target);
        const auto exts = extensionsOf(format);
        if (std::find(exts.begin(), exts.end(), e) == exts.end()) {
            std::string list;
            for (std::size_t i = 0; i < exts.size(); ++i) list += (i == 0 ? "" : i + 1 == exts.size() ? " or " : ", ") + exts[i];
            return refuse(c, {"ws.cli.usage", "--format " + format + " writes " + list + "; the name '" + pathToUtf8(target.filename()) +
                                                  "' ends with " + (e.empty() ? std::string("no extension") : "'" + e + "'") +
                                                  ", so nothing was written; give a matching name or leave out --format"},
                          kExitUsage);
        }
    }
    std::error_code ec;
    if (insideDir(target, pathFromUtf8(dir)))
        return refuse(c, insideError(pathToUtf8(target), dir, "exports are copies and are never written inside the workspace directory; choose a path outside it"));
    if (insideById(target, pathFromUtf8(dir)))  // MG-4721 FR-006: inside through another path
        return refuse(c, {"ws.cli.inside_workspace",
                          "exports are copies and are never written inside the workspace directory; choose a path outside it"});
    if (holdsDir(target, pathFromUtf8(dir)) || holdsById(target, pathFromUtf8(dir)))  // MG-4721 FR-006 (owner wording)
        return refuse(c, {"ws.cli.inside_workspace", "the target holds the workspace; choose a path outside it. Nothing was written"});
    const auto exists = [&] { return refuse(c, {"ws.cli.exists", "the target file already exists and was not changed; pass --overwrite to replace it"}); };
    if (ports == 1 && fs::exists(target, ec) && !a.has("overwrite")) return exists();  // with more ports the names are known below
    const fs::path parent = fs::absolute(target, ec).parent_path();
    if (!fs::is_directory(parent, ec)) return refuse(c, {"ws.cli.io", "the target folder does not exist; create it first"});
    if (format == "archive") return exportWholeSong(c, dir, target, a.has("overwrite"), a.has("compact"));

    std::shared_ptr<WorkspaceStore> store;
    if (auto asItIs = openReadOnly(dir); asItIs.ok()) {
        store = std::move(asItIs).take();
    } else if (asItIs.error().code != "ws.store.read_only") {
        return refuse(c, asItIs.error());
    } else {  // MG-4961: an older format; a damaged song is not upgraded, but what it still holds can be taken out
        auto copy = openUpgradedCopy(dir);
        if (!copy.ok()) return refuse(c, copy.error());
        store = copy.value();
    }
    auto svc = WorkspaceService::open(*store);
    if (!svc.ok()) return refuse(c, svc.error());
    auto snap = a.has("revision") ? svc->snapshotAt(a.get("revision")) : svc->snapshot(a.get("branch", "main"));
    if (!snap.ok()) return refuse(c, snap.error());
    const PrivateMarks marks = svc->presentPrivateMarks().marks;  // MG-4340: an older version or a draft goes out with the present marks
    snap->envelope.score = withPresentPrivateMarks(std::move(snap->envelope.score), marks);
    const Composition& score = snap->envelope.score;

    // MG-4868: in one file, parts from different MIDI ports of the source file would share a channel, so such a song goes through
    // the channel plan of `midigenesis export`: one file per port, or a refusal. Parts that all come from one port need no plan.
    std::set<int> sourcePorts;
    for (const Track& t : score.tracks) sourcePorts.insert(t.sourcePort > 0 && t.channel == t.sourceChannel ? t.sourcePort : 0);
    std::vector<exporter::PlannedFile> portFiles;
    if (format == "mid" && sourcePorts.size() > 1) {
        exporter::PlannedExportOptions po;
        po.ports = static_cast<int>(ports);
        auto planned = exporter::exportMidiPlanned(score, pathToUtf8(target), po);
        if (!planned.ok()) {
            Error e = planned.error();
            po.ports = 32;
            if (const auto wide = exporter::exportMidiPlanned(score, pathToUtf8(target), po); wide.ok())
                e.message += "; --ports " + std::to_string(wide->plan.ports) + " writes one file for each port";
            return refuse(c, e, kExitExport);
        }
        portFiles = std::move(planned->files);
        std::vector<std::string> names;
        for (const auto& f : portFiles) {
            if (insideDir(pathFromUtf8(f.name), pathFromUtf8(dir)))
                return refuse(c, insideError(f.name, dir, "exports are copies and are never written inside the workspace directory; choose a path outside it"));
            names.push_back(f.name);
        }
        if (const auto there = existingFiles(names); !there.empty() && !a.has("overwrite")) {
            std::string list;
            for (const auto& n : there) list += (list.empty() ? "" : ", ") + pathToUtf8(pathFromUtf8(n).filename());
            return refuse(c, {"ws.cli.exists", "already there: " + list + "; nothing was written; pass --overwrite to replace"});
        }
    }
    if (portFiles.empty() && ports > 1 && fs::exists(target, ec) && !a.has("overwrite")) return exists();

    std::string bytes;
    std::uint64_t written = 0;  // bytes of all files
    midi::SmfExportReport midiReport;  // MG-830: rewrites and approximated keys of a .mid export (stderr and --json)
    if (format == "mgproj") {
        bytes = projectText(score);
        if (auto st = checkProjectText(bytes); !st.ok()) return refuse(c, st.error(), kExitExport);  // MG-4922
    } else if (format == "json") {
        bytes = toJson(score).dump();  // the canonical score bytes of the version (hash = its score hash)
    } else if (portFiles.empty()) {
        const auto smf = midi::writeSmf(midi::compositionToSmf(score, midi::SmfExportVersion::V3, &midiReport));
        bytes.assign(smf.begin(), smf.end());
    }
    if (bytes.empty() && portFiles.empty()) return refuse(c, {"ws.cli.export", "the export produced no data; nothing was written"}, kExitExport);
    // Temporary sibling + rename: an interrupted export never leaves a partial target (no .bak copy).
    if (portFiles.empty()) {
        if (auto s = writeTextAtomic(pathToUtf8(target), bytes, false); !s.ok())
            return refuse(c, {"ws.cli.io", s.error().message + "; the workspace was not changed"}, kExitIo);
        written = bytes.size();
        exporter::printMidiExportReport(c.err, pathToUtf8(target.filename()), midiReport);  // MG-830 (nothing when empty)
    } else {
        std::vector<FileToWrite> set;
        for (const auto& f : portFiles) {
            set.push_back({f.name, std::string(f.bytes.begin(), f.bytes.end())});
            written += f.bytes.size();
        }
        if (auto s = writeFilesTogether(set); !s.ok()) return refuse(c, {"ws.cli.io", s.error().message + "; the workspace was not changed"}, kExitIo);
        for (const auto& f : portFiles) exporter::printMidiExportReport(c.err, pathToUtf8(pathFromUtf8(f.name).filename()), f.midiReport);
    }
    const std::string note = privateFileNote(marks);
    if (!note.empty()) c.err << "private_parts: " << note << "\n";
    // MG-4292: each muted part written into the .mid file (this command has no --exclude-muted).
    const std::vector<std::string> muted = format == "mid" ? exporter::mutedPartLines(score, false, false) : std::vector<std::string>{};
    // MG-1624: what stays only in the workspace (on the error stream, so standard output is unchanged).
    const auto rescue = rescueNote(svc.value(), snap->revision.id);
    c.err << "not_kept: " << (rescue.ok() ? rescue->text : rescueNoteFailedText(rescue.error())) << "\n";
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["not_kept"] = rescueNoteResultJson(rescue);
        j["revision"] = snap->revision.id.str();
        j["scoreHash"] = snap->revision.scoreHash;
        j["format"] = format;
        j["bytes"] = Json(written);
        if (!portFiles.empty()) {  // MG-4868: one entry per port, each with its own report
            Json files = Json::array();
            for (const auto& f : portFiles) {
                Json one = Json::object();
                one["file"] = f.name;
                one["port"] = Json(static_cast<std::int64_t>(f.port + 1));
                one["bytes"] = Json(static_cast<std::uint64_t>(f.bytes.size()));
                one["export_report"] = exporter::midiExportReportJson(f.midiReport);
                files.push(std::move(one));
            }
            j["files"] = std::move(files);
        } else if (format == "mid") j["export_report"] = exporter::midiExportReportJson(midiReport);  // MG-830
        if (!note.empty()) j["private_parts"] = note;
        if (!muted.empty()) {
            Json m = Json::array();
            for (const auto& line : muted) m.push(line);
            j["muted_parts"] = m;
        }
        c.out << j.dump(1) << "\n";
    } else {
        for (const auto& line : muted) c.out << "muted_part: " << line << "\n";
        c.out << "exported version #" << snap->revision.sequence << " " << snap->revision.id.str() << " as " << format << " ("
              << written << " bytes)\n";
        for (const auto& f : portFiles)
            c.out << "port " << f.port + 1 << ": " << pathToUtf8(pathFromUtf8(f.name).filename()) << " (" << f.bytes.size() << " bytes)\n";
    }
    return kExitOk;
}

// ---------------- writable open (lock first) ----------------
// MG-5235: an opening that upgraded an older song says so in one line on `err`.
Result<OpenedWorkspace> openForWrite(const std::string& dir, std::ostream& err) {
    using R = Result<OpenedWorkspace>;
    auto opened = openWorkspaceDirectory(dir, kAppVersion);
    if (!opened.ok()) return opened.error();
    if (opened->readOnly) {
        std::string who = opened->diagnosis.holder ? holderText(*opened->diagnosis.holder) : std::string("another session");
        return R::fail("ws.cli.in_use", "the workspace is open in " + who +
                                            "; nothing was written. Close it there (or wait until it is closed) and run the command again");
    }
    if (const auto& copy = opened->store->migrationBackup()) err << songUpgradeLine(copy->manifest, copy->directory) << "\n";
    return opened;
}

// MG-878: write commands other than create and import never start a workspace. They refuse a missing folder or a
// folder without the workspace database file (kDatabaseFileName) before the writable open (which takes the lock
// and creates the database).
Result<OpenedWorkspace> openExistingForWrite(const std::string& dir, std::ostream& err) {
    using R = Result<OpenedWorkspace>;
    std::error_code ec;
    const fs::path p = pathFromUtf8(dir);
    if (!fs::is_directory(p, ec))
        return R::fail("ws.cli.not_found", "'" + dir + "' is not a song workspace directory; nothing was created (run create first for a new workspace)");
    if (!fs::is_regular_file(p / kDatabaseFileName, ec))
        return R::fail("ws.cli.not_workspace", "'" + dir + "' holds no song workspace; nothing was created (run create first for a new workspace)");
    if (auto song = requireSong(dir); !song.ok()) return R::fail("ws.cli.not_workspace", song.error().message);  // MG-4856: empty or unfinished
    return openForWrite(dir, err);
}

// ---------------- backup, whole-song archive, restore (MG-1644) ----------------
// What a copy of a song does not hold (ArchiveTranscripts::Excluded and BackupRequest::includeTranscripts = false).
constexpr const char* kLeftOutOfBackup = "stored AI transcripts";

// True when a folder above `target` is a song folder: a restored song never lies inside another one.
bool insideAnySong(const fs::path& target) {
    std::error_code ec;
    fs::path folder = fs::weakly_canonical(fs::absolute(target, ec), ec);
    while (folder.has_relative_path()) {
        folder = folder.parent_path();
        if (fs::exists(folder / kDatabaseFileName, ec)) return true;
    }
    return false;
}

// The checked copies of the studio (backup.h, archive.h, restore.h, archive_import.h) with their own exit codes: 7 the
// target exists, 5 damaged content, 3 not found or not writable, 2 a bad label; any other code as everywhere.
int refuseCopy(Ctx& c, const Error& e) {
    const auto endsWith = [&](std::string_view s) { return e.code.size() >= s.size() && e.code.compare(e.code.size() - s.size(), s.size(), s) == 0; };
    const auto startsWith = [&](std::string_view s) { return e.code.compare(0, s.size(), s) == 0; };
    int exit = -1;
    if (e.code == "ws.backup.label") exit = kExitUsage;
    else if (endsWith(".exists")) exit = kExitRefused;
    else if (endsWith(".io") || endsWith(".root") || endsWith(".target") || endsWith(".scratch") || e.code == kArchivePathTooLong ||
             e.code == kArchiveNoSafeName || e.code == "ws.archive.too_large")
        exit = kExitIo;
    else if (startsWith("ws.backup.") || startsWith("ws.archive.") || startsWith("ws.restore.") || startsWith("ws.migration.")) exit = kExitValidation;
    return refuse(c, e, exit);
}

int cmdBackup(Ctx& c, const Args& a) {
    if (a.positional.size() != 1) return usage(c.err);
    const std::string dir = a.positional[0];
    auto opened = openExistingForWrite(dir, c.err);
    if (!opened.ok()) return refuse(c, opened.error());
    BackupRequest request;
    request.root = a.get("into", pathToUtf8(pathFromUtf8(dir) / kBackupDirectoryName));
    request.reason = a.has("label") ? BackupReason::Named : BackupReason::Manual;
    request.label = a.get("label");
    auto info = createBackup(*opened->store, request, sqliteStoreOpener());
    if (!info.ok()) return refuseCopy(c, info.error());
    const BackupManifest& m = info->manifest;
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["backup"] = info->directory;
        j["label"] = m.label;
        j["leftOut"] = kLeftOutOfBackup;
        j["bytes"] = Json(m.fileBytes);
        j["sha256"] = m.fileSha256;
        j["historyLeftOut"] = info->historyLeftOut;  // MG-4084
        c.out << j.dump(1) << "\n";
    } else {
        c.out << "backup made and checked: " << info->directory << " (" << m.fileBytes << " bytes)\n"
              << "left out: " << kLeftOutOfBackup << "\n";
        if (info->historyLeftOut) c.out << kHistoryLeftOutNote << "\n";  // MG-4084
    }
    return kExitOk;
}

int exportWholeSong(Ctx& c, const std::string& dir, const fs::path& target, bool overwrite, bool compact) {
    auto opened = openExistingForWrite(dir, c.err);
    if (!opened.ok()) return refuse(c, opened.error());
    ArchiveRequest request;
    request.target = pathToUtf8(target);
    request.replace = overwrite;
    request.compact = compact;
    auto report = exportArchive(*opened->store, request, sqliteStoreOpener());
    if (!report.ok()) return refuseCopy(c, report.error());
    if (!report->folderNotFlushed.empty())
        c.err << "warning: the archive is complete, but its folder could not be saved to the disk yet (" << report->folderNotFlushed
              << "); after a power failure it may be missing\n";
    std::string note;  // MG-4340
    if (auto svc = WorkspaceService::open(*opened->store); svc.ok()) note = privateFileNote(svc->presentPrivateMarks().marks);
    if (!note.empty()) c.err << "private_parts: " << note << "\n";
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["format"] = "archive";
        if (!note.empty()) j["private_parts"] = note;
        if (compact) j["compact"] = true;
        j["leftOut"] = kArchiveLeftOut;
        if (!report->withoutCopy.empty()) j["withoutReadableCopy"] = headsWithoutCopyJson(report->withoutCopy);  // MG-4921
        j["bytes"] = Json(report->bytes);
        j["sha256"] = report->sha256;
        c.out << j.dump(1) << "\n";
    } else {
        c.out << "exported the whole song as " << (compact ? "a compact archive" : "an archive") << " and checked it (" << report->bytes << " bytes)\n"
              << "left out: " << kArchiveLeftOut << "\n";
        for (const auto& line : headsWithoutCopyLines(report->withoutCopy)) c.out << "left out: " << line << "\n";
    }
    return kExitOk;
}

int cmdRestore(Ctx& c, const Args& a) {
    if (a.positional.size() != 1 || !a.has("into")) return usage(c.err);
    const std::string source = a.positional[0];
    const fs::path from = pathFromUtf8(source);
    std::string into = a.get("into");
    while (into.size() > 1 && (into.back() == '/' || into.back() == static_cast<char>(fs::path::preferred_separator))) into.pop_back();
    std::error_code ec;
    if (!fs::exists(from, ec)) return refuse(c, {"ws.cli.not_found", "'" + source + "' does not exist; nothing was created"}, kExitIo);
    const bool folder = fs::is_directory(from, ec);
    if (folder ? !fs::exists(from / kBackupManifestFile, ec) : lowerExt(from) != kArchiveExtension)
        return refuse(c, {"ws.cli.usage", "'" + source + "' is neither a backup folder nor an .mgarchive file; the backups of a song are the "
                                          "folders inside its backups folder. Nothing was created"},
                      kExitUsage);
    if (folder && insideDir(pathFromUtf8(into), from))
        return refuse(c, insideError(into, source, "a song is never restored into its backup folder; choose a path outside it"), kExitRefused);

    if (!fs::exists(pathFromUtf8(into), ec) && insideAnySong(pathFromUtf8(into)))
        return refuse(c, {"ws.cli.inside_workspace", "a song is never restored inside the folder of a song; choose a path outside it"}, kExitRefused);

    RestoreReport report;
    if (folder) {
        auto restored = restoreCopyAsNewWorkspace(source, into, kDatabaseFileName, sqliteStoreOpener());
        if (!restored.ok()) return refuseCopy(c, restored.error());
        report = std::move(restored).take();
    } else {
        auto imported = importArchiveAsNewWorkspace(source, into, kDatabaseFileName, sqliteStoreOpener());
        if (!imported.ok()) return refuseCopy(c, imported.error());
        report = imported->restore;
    }
    // MG-4303 FR-012: the copy may be older than a private mark of the song it was made from.
    const auto marksTaken = takeMarksOfOriginal(dbPathOf(into), source, nullptr, sqliteStoreOpener());
    const auto closed = [&](const char* why, const std::string& code) {
        c.err << why << code << " " << kOpenCopyInWindow << "\n";
    };
    if (!marksTaken.ok()) closed(kMarksNotTaken, " (" + marksTaken.error().code + ")");
    else if (marksTaken.value() == OriginalMarks::NotFound) closed(kOriginalNotFound, "");
    // MG-2535: what the opened song lost (music) apart from what it cannot show here (transcripts). Read-only; a failure
    // here never undoes the restore and never changes the exit code.
    Result<ArchiveOpenReport> opened = Error{"ws.store.open", "not opened"};
    composer::SongProviderNotice provider;  // MG-4128
    {
        auto store = sqliteStoreOpener()(dbPathOf(into), true);
        if (!store.ok()) {
            opened = store.error();
        } else if (auto rd = store.value()->read(); !rd.ok()) {
            opened = rd.error();
        } else {
            // MG-4608: this platform's transcript cipher, so a transcript that opens here is not counted as protected; without
            // a usable cipher each one still counts as protected. The count decrypts in memory only and prints no text.
            const auto cipher = mg::ws::makePlatformTranscriptCipher();
            opened = buildArchiveOpenReport(*rd.value(), archiveTranscriptPolicy(report.manifest), cipher.get());
            if (opened.ok()) opened.value().exchangeRecordsLeftOut = exchangeRecordsLeftOut(report.manifest);  // MG-4207
        }
        if (store.ok())
            if (auto opened2 = WorkspaceService::open(*store.value()); opened2.ok())
                provider = composer::songProviderNotice(opened2.value(), "main", nullptr);
    }
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["workspace"] = report.manifest.snapshot.workspaceId;
        j["directory"] = into;
        j["versionsChecked"] = Json(static_cast<std::uint64_t>(report.versionsChecked));
        if (opened.ok()) j["archive_open_report"] = archiveOpenReportJson(opened.value());
        else j["archive_open_report"] = Json(std::string("not available (") + opened.error().code + ")");
        j["recorded_provider"] = composer::songProviderNoticeJson(provider);
        c.out << j.dump(1) << "\n";
    } else {
        c.out << "restored as a new song folder: " << into << " (" << report.versionsChecked << " versions checked)\n"
              << "the original song was not opened; the new folder is a copy with the same song identity\n";
        if (opened.ok())
            for (const auto& line : archiveOpenReportLines(opened.value())) c.out << line << "\n";
        else
            c.out << "archive-open report: not available (" << opened.error().code << ")\n";
        if (!provider.message.empty()) c.out << "provider  " << provider.message << "\n";
    }
    return kExitOk;
}

// ---------------- check-archive (MG-2645) ----------------
int cmdCheckArchive(Ctx& c, const Args& a) {
    if (a.positional.size() != 1) return usage(c.err);
    std::error_code ec;
    if (!fs::is_regular_file(pathFromUtf8(a.positional[0]), ec)) return refuse(c, {"ws.cli.not_found", "'" + a.positional[0] + "' is not a file"}, kExitIo);
    const fs::path temp = fs::temp_directory_path(ec);
    const auto id = processIdGenerator().next<IdKind::Workspace>();
    if (ec || !id.ok()) return refuse(c, {"ws.archive.scratch", "there is no temporary folder for the check"}, kExitIo);
    auto report = checkArchive(a.positional[0], pathToUtf8(temp / ("mgcheck-" + id.value().str())), sqliteStoreOpener());
    if (!report.ok()) return refuseCopy(c, report.error());
    const Json& r = report.value();
    const bool ok = r["ok"].asBool();
    if (c.json) {
        c.out << r.dump(1) << "\n";
        return ok ? kExitOk : kExitValidation;
    }
    // MG-4921: branches without plain files are named here; no music is lost.
    std::vector<std::string> without;
    if (r.contains("without_readable_copy"))
        for (const Json& name : r["without_readable_copy"].asArray()) without.push_back(name.asString());
    const auto& all = r["takes"].asArray();
    const bool none = !all.empty() && without.empty() && std::none_of(all.begin(), all.end(), [](const Json& t) { return t["readable_without_program"].asBool(); });
    if (!ok) c.out << "the archive does NOT pass\n";
    else if (none) c.out << "the archive holds the whole song, but it can only be read with this program\n";
    else if (without.empty()) c.out << "the archive is the whole song\n";
    else
        c.out << "the archive holds the whole song, but " << without.size() << (without.size() == 1 ? " branch" : " branches")
              << " can only be read with this program: " << branchNamesText(without) << "\n";
    for (const Json& p : r["problems"].asArray()) {
        c.out << "  problem";
        if (p["take"].isString()) c.out << " in the take '" << p["take"].asString() << "'";
        if (p["file"].isString()) c.out << ", file " << p["file"].asString();
        c.out << ": " << p["message"].asString() << "\n";
    }
    const Json& from = r["written_by"];
    c.out << "written on: " << (from["system"].isString() ? from["system"].asString() + " by " + from["toolchain"]["engineVersion"].asString() : std::string("not recorded"))
          << "; checked on: " << r["checked_by"]["system"].asString() << "\n";
    for (const Json& t : r["takes"].asArray()) {
        c.out << "take '" << t["branch"].asString() << "': " << t["notes"].asInt() << " notes, "
              << (t["readable_without_program"].asBool() ? "readable without this program" : "only readable with this program") << "\n";
        for (const Json& f : t["files"].asArray())
            for (const Json& e : f["events"].asArray())
                if (e["fate"].asString() != "carried")
                    c.out << "  " << fs::path(f["name"].asString()).extension().string() << " " << e["kind"].asString() << " "
                          << (e["fate"].asString() == "changed" ? "changed" : "left out") << " (" << e["song"].asInt() << " in the song, " << e["file"].asInt()
                          << " in the file): " << e["reason"].asString() << "\n";
    }
    c.out << "versions with the same music after a restore: " << r["versions"]["same"].asInt() << " of " << r["versions"]["compared"].asInt() << "\n";
    for (const Json& p : r["replay"].asArray())
        c.out << "made again from the kept plan in '" << p["branch"].asString() << "': " << p["reproduced"].asInt() << " the same, " << p["differs"].asInt()
              << " different, " << p["failed"].asInt() << " failed, " << p["not_replayable"].asInt() << " without a plan to repeat\n";
    c.out << "not shown by this check:\n";
    for (const Json& n : r["not_established"].asArray()) c.out << "  " << n.asString() << "\n";
    return ok ? kExitOk : kExitValidation;
}

// ---------------- create ----------------
int cmdCreate(Ctx& c, const Args& a) {
    if (a.positional.size() != 1 || !a.has("title")) return usage(c.err);
    const std::string dir = a.positional[0];
    const fs::path p = pathFromUtf8(dir);
    if (const std::string changed = nameTheSystemChanges(p); !changed.empty()) return refuse(c, {"ws.cli.name", changedNameText(changed)}, kExitRefused);  // MG-4869: exit 7 (contracts/lines.md)
    std::error_code ec;
    if (fs::exists(p, ec)) {
        if (!fs::is_directory(p, ec)) return refuse(c, {"ws.cli.exists", "the path exists and is not a directory; nothing was changed"});
        if (!fs::is_empty(p, ec))
            return refuse(c, {"ws.cli.exists", "the directory is not empty; a workspace is only created in a new or empty directory (nothing was changed)"});
    } else if (!fs::create_directories(p, ec) || ec) {
        return refuse(c, {"ws.cli.io", "cannot create the directory: " + ec.message()}, kExitIo);
    }
    auto opened = openForWrite(dir, c.err);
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

// ---------------- health (MG-335) ----------------
std::optional<std::uint64_t> freeBytesAt(const std::string& dir) {
    std::error_code ec;
    const auto info = fs::space(pathFromUtf8(dir), ec);
    if (ec) return std::nullopt;
    return static_cast<std::uint64_t>(info.available);  // the space available to this user (quotas included)
}

Result<std::uint64_t> minFreeFrom(const Args& a) {
    if (!a.has("min-free-mb")) return kDefaultMinFreeBytes;
    const auto mb = wholeOption(a, "min-free-mb", 0, 1ull << 30);
    if (!mb.ok()) return mb.error();
    return mb.value() * 1024ull * 1024ull;
}

// MG-4050: the write guard's facts and recheck (integrity plus the full history check; a refusal for damage names the
// first problem, the count and the ways out) live in ws::writeCheckFacts / ws::recheckWithFacts (write_check.h, MG-4384),
// so midigenesis_ws_mcp gives the same refusal.
using GuardFacts = WriteCheckFacts;
Status guardRecheck(HealthGuardedStore& guard, const GuardFacts& g) { return recheckWithFacts(guard, g); }
Status guardRecheck(HealthGuardedStore& guard, SqliteWorkspaceStore& store) { return recheckBeforeWrite(guard, store); }

// MG-4113, MG-4050: the facts for one `studio` command. It opens the song for one save, so it reads the current version of
// each branch and that version's commit record; the whole history is checked by health, backups and the studio window.
GuardFacts currentVersionFacts(SqliteWorkspaceStore& store) {
    GuardFacts g;
    auto scope = checkWriteScope(store);
    if (!scope.ok()) return g;
    g.problems = scope->problems;
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) return g;
    auto branches = svc->branches();
    if (!branches.ok()) return g;
    for (const auto& b : branches.value()) {
        if (!b.head) continue;
        auto meta = svc->revisionMetadata(b.head->str());
        if (!meta.ok() && meta.error().code == "ws.service.metadata") g.problems.push_back("history: ws.graph.commit_record " + b.head->str());
    }
    nameDamageLines(store, g.problems);  // MG-4114
    g.integrity = g.problems.empty() ? IntegrityState::Ok : IntegrityState::Problems;
    return g;
}

Result<std::unique_ptr<HealthGuardedStore>> guardedStore(SqliteWorkspaceStore& store, const std::string& dir, const Args& a) {
    auto minFree = minFreeFrom(a);
    if (!minFree.ok()) return minFree.error();
    return std::make_unique<HealthGuardedStore>(store, [dir] { return freeBytesAt(dir); }, minFree.value());
}

int cmdHealth(Ctx& c, const Args& a) {
    if (a.positional.size() != 1) return usage(c.err);
    const std::string dir = a.positional[0];
    auto minFree = minFreeFrom(a);
    if (!minFree.ok()) return refuse(c, minFree.error(), kExitUsage);
    HealthFacts facts;
    facts.minFreeBytes = minFree.value();
    facts.freeBytes = freeBytesAt(dir);
    const SongForCheck song = openForCheck(dir);
    const auto& store = song.store;
    if (song.older) {  // MG-4909: an older format is not damage
        facts.integrity = song.older->problems.empty() ? IntegrityState::Ok : IntegrityState::Problems;
        facts.problems = song.older->problems;
        facts.olderSchema = song.older->schema;
    } else if (!store) {
        const std::string& code = song.error.code;
        // A newer format is refused as validate refuses it.
        if (code == "ws.cli.not_found" || code == "ws.cli.not_workspace" || code == "ws.schema.newer") return refuse(c, song.error);
        if (songFileNotReadable(code)) return refuse(c, song.error);  // MG-4859
        // The file exists but cannot be opened: damaged, unless it only could not be read now.
        facts.integrity = songCouldNotBeRead(code) ? IntegrityState::Unknown : IntegrityState::Problems;
        facts.problems.push_back(code + ": " + song.error.message);
    }
    std::optional<WorkspaceService> svc;
    if (store) {
        auto p = store->songProblems();  // MG-5015
        if (!p.ok()) {
            facts.integrity = IntegrityState::Unknown;
            facts.problems.push_back(p.error().code + ": " + p.error().message);
        } else {
            facts.integrity = p->empty() ? IntegrityState::Ok : IntegrityState::Problems;
            facts.problems = p.value();
        }
        auto s = WorkspaceService::open(*store);
        if (s.ok()) {
            svc.emplace(std::move(s).take());
        } else {  // MG-4050 (reader W): a history that cannot be read at all is a problem, never "ok"
            facts.integrity = IntegrityState::Problems;
            facts.problems.push_back(unreadableHistory(s.error()));
        }
    }
    if (svc) {  // MG-4050: damage in the history stops saving like any other integrity problem
        auto history = historyProblems(*svc);
        if (!history.empty()) {
            facts.integrity = IntegrityState::Problems;
            facts.problems.insert(facts.problems.end(), history.begin(), history.end());
        }
    }
    if (store) nameDamageLines(*store, facts.problems);  // MG-4114
    auto probe = probeLock(dir);
    std::error_code ec;
    const fs::path db = pathFromUtf8(dir) / kDatabaseFileName;
    const auto perms = fs::status(db, ec).permissions();
    if (probe.ok() && probe->held) {
        facts.readOnly = ReadOnlyCause::HeldByOtherSession;
        facts.readOnlyDetail = probe->holder ? holderText(*probe->holder) : std::string();
    } else if (!ec && (perms & fs::perms::owner_write) == fs::perms::none) {
        facts.readOnly = ReadOnlyCause::FileNotWritable;
        facts.readOnlyDetail = "the database file is marked read-only";
    }
    const HealthReport r = assessHealth(svc ? &*svc : nullptr, facts);
    if (c.json) {
        c.out << healthToJson(r).dump(1) << "\n";
    } else {
        c.out << "integrity  " << integrityStateName(r.integrity) << "\n";
        for (const auto& p : r.problems) c.out << "  problem: " << p << "\n";
        if (r.lastCommit)
            c.out << "last save  #" << r.lastCommit->sequence << " " << r.lastCommit->id.str() << " by " << r.lastCommit->author << " at "
                  << formatUtc(r.lastCommit->at) << " on " << r.lastCommit->branch << "\n";
        c.out << "free space " << (r.freeBytes ? std::to_string(*r.freeBytes / (1024ull * 1024ull)) + " MiB" : std::string("unknown"))
              << " (margin " << r.minFreeBytes / (1024ull * 1024ull) << " MiB)\n";
        c.out << "read-only  " << readOnlyCauseName(r.readOnly) << "\n";
        c.out << "can save   " << (r.writesAllowed ? "yes" : "no") << "\n";
        for (const auto& i : r.issues) c.out << i.code << ": " << i.message << ". " << i.action << "\n";
        c.out << "nothing was changed by this check\n";
    }
    if (r.writesAllowed) return kExitOk;
    if (r.integrity != IntegrityState::Ok) return kExitValidation;
    return kExitRefused;
}

// ---------------- import (MG-333) ----------------
Json readJson(const LegacyRead& r, const CommitResult& cr) {
    Json j = Json::object();
    j["revision"] = cr.revision.str();
    j["sequence"] = Json(cr.sequence);
    j["scoreHash"] = r.scoreHash;
    j["format"] = std::string(legacyFormatName(r.format));
    j["fileName"] = r.fileName;
    j["sourceSha256"] = r.sourceSha256;
    return j;
}

bool sameOrInside(const fs::path& p, const fs::path& dir) {
    std::error_code ec;
    return insideDir(p, dir) || fs::equivalent(p, dir, ec);
}

// Removes what this import created: the whole directory when it did not exist before, else its (new) entries.
void removeCreated(const fs::path& dir, bool createdDir) {
    std::error_code ec;
    if (createdDir) {
        fs::remove_all(dir, ec);
        return;
    }
    for (const auto& e : fs::directory_iterator(dir, ec)) fs::remove_all(e.path(), ec);
}

int cmdImport(Ctx& c, const Args& a) {
    if (a.positional.size() > 1 || !a.has("into") || (a.positional.empty() && !a.has("journal"))) return usage(c.err);
    const std::string dir = a.get("into");
    const fs::path target = pathFromUtf8(dir);
    if (const std::string changed = nameTheSystemChanges(target); !changed.empty())
        return refuse(c, {"ws.cli.name", changedNameText(changed)}, kExitRefused);  // MG-4869: exit 7 (contracts/lines.md)
    std::uint64_t seed = 1;
    if (a.has("seed")) {
        const auto n = wholeOption(a, "seed");
        if (!n.ok()) return refuse(c, n.error(), kExitUsage);
        seed = n.value();
    }
    std::optional<LegacyFormat> format;
    if (!a.positional.empty()) {
        // MG-1607: a zip archive (any name) is refused with what to do, before any folder is made; a missing or shorter file
        // goes on to the errors of before.
        if (auto head = midi::readFileBytes(a.positional[0], 64u * 1024u * 1024u); head.ok() && head.value().size() >= 4 && head.value()[0] == 'P' &&
            head.value()[1] == 'K' && ((head.value()[2] == 3 && head.value()[3] == 4) || (head.value()[2] == 5 && head.value()[3] == 6)))
            return refuse(c, {"ws.import.zip", "'" + pathToUtf8(pathFromUtf8(a.positional[0]).filename()) +
                                                   "' is a zip archive, which is not imported; unzip it and import each .mid, .musicxml, .mgproj or .mgl file "
                                                   "(a .mgarchive opens with midigenesis_ws restore); nothing was created"},
                          kExitUsage);
        format = a.has("format") ? legacyFormatFromName(a.get("format")) : legacyFormatForPath(a.positional[0]);
        if (!format || *format == LegacyFormat::Journal)
            return refuse(c, {"ws.import.format", "cannot tell the source format; use --format mgproj, midi, mgl or songtext (journals go to --journal)"},
                          kExitUsage);
    }
    midi::OpenOptions open{a.has("lenient"), a.has("estimate"), true, true, true};  // MG-3556 release velocity; MG-2742 missing EOT kept, defaults named
    open.keepFileSounds = true;  // MG-4868
    if (a.has("role-reading")) {  // MG-4724: refused before the target is touched
        const auto reading = midi::parseRoleReading(a.get("role-reading"));
        if (!reading) return refuse(c, {"ws.cli.usage", "--role-reading must be program_v1 or program_v2"}, kExitUsage);
        open.roleReading = *reading;
    }
    if ((open.lenient || open.estimate) && format != LegacyFormat::Midi)
        return refuse(c, {"ws.import.midi_only", "--lenient and --estimate are for MIDI files"}, kExitUsage);
    std::vector<std::string> sources = a.positional;
    if (a.has("journal")) sources.push_back(a.get("journal"));
    for (const auto& s : sources)
        if (sameOrInside(pathFromUtf8(s), target))
            return refuse(c, insideError(s, pathToUtf8(target), "a source lies inside the target directory; import into a new directory elsewhere"));
    std::error_code ec;
    const bool existed = fs::exists(target, ec);
    if (existed && (!fs::is_directory(target, ec) || !fs::is_empty(target, ec)))
        return refuse(c, {"ws.cli.exists", "imports go only into a new or empty directory; nothing was changed"});

    auto minFreeArg = minFreeFrom(a);
    if (!minFreeArg.ok()) return refuse(c, minFreeArg.error(), kExitUsage);
    const std::uint64_t importMinFree = minFreeArg.value();

    // Read and validate every source before the target is touched.
    std::optional<LegacyRead> primary, journal;
    std::optional<std::string> journalWarning;  // MG-4054: a journal with no complete snapshot beside a primary source
    if (!a.positional.empty()) {
        auto r = readLegacy(a.positional[0], *format, seed, gen::EngineMode::Default, gen::EngineFamily::Declared, open,
                            !a.has("no-guard-pad-bass"));  // MG-1544: the notes of a plan are made here
        if (!r.ok()) return refuse(c, r.error());
        primary = std::move(r).take();
        // MG-1830: a header-only plan would make an empty song silently; refused before the journal and the target are touched.
        if (primary->planHasNoSections)
            return refuse(c, Error{"ws.import.plan", "the plan has no sections and was not imported (mgl.compile.no_sections): add "
                                                     "at least one SECTION line"});
    }
    if (a.has("journal")) {
        auto r = readLegacy(a.get("journal"), LegacyFormat::Journal, seed);
        // MG-4054 (MG-333 US4/3): beside a project, a journal that holds no complete snapshot is named and the project is
        // imported alone. A journal alone, or one that cannot be read (ws.import.read), is still refused.
        if (!r.ok() && primary && r.error().code == "ws.import.journal")
            journalWarning = pathToUtf8(pathFromUtf8(a.get("journal")).filename()) +
                             ": the journal holds no complete snapshot; only the project was imported";
        else if (!r.ok()) return refuse(c, r.error());
        else journal = std::move(r).take();
    }
    const LegacyRead& mainSrc = primary ? *primary : *journal;

    if (!existed && (!fs::create_directories(target, ec) || ec))
        return refuse(c, {"ws.cli.io", "cannot create the directory: " + ec.message()}, kExitIo);
    std::optional<Error> failure;
    std::string workspaceId;
    std::optional<ImportOutcome> outcome;
    {
        auto opened = openForWrite(dir, c.err);
        if (!opened.ok()) {
            failure = opened.error();
        } else {
            // MG-335: free-space gate on every import write (--min-free-mb was validated before the target was touched).
            HealthGuardedStore guard(*opened->store, [dir] { return freeBytesAt(dir); }, importMinFree);
            auto svc = WorkspaceService::create(guard, a.get("title", mainSrc.title.empty() ? std::string("Imported song") : mainSrc.title));
            if (!svc.ok()) {
                failure = svc.error();
            } else {
                workspaceId = svc->info().id.str();
                auto out = importLegacy(svc.value(), primary, journal, hostActor(Host::Cli));
                if (!out.ok()) failure = out.error();
                else outcome = out.value();
            }
        }
    }  // the store closes and the lock is released here
    if (failure) {
        removeCreated(target, !existed);
        Error e = *failure;
        e.message += "; the import was undone and the sources were not changed";
        return refuse(c, e);
    }
    std::vector<DroppedItem> dropped = primary ? primary->dropped : std::vector<DroppedItem>{};
    std::vector<std::string> warnings = primary ? primary->warnings : std::vector<std::string>{};
    if (journal) {
        dropped.insert(dropped.end(), journal->dropped.begin(), journal->dropped.end());
        warnings.insert(warnings.end(), journal->warnings.begin(), journal->warnings.end());
    }
    if (journalWarning) warnings.push_back(*journalWarning);
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["workspace"] = workspaceId;
        j["main"] = readJson(mainSrc, outcome->main);
        j["recovered"] = outcome->recovered ? readJson(*journal, *outcome->recovered) : Json();
        Json ds = Json::array();
        for (const auto& d : dropped) {
            Json x = Json::object();
            x["where"] = d.where;
            x["what"] = d.what;
            ds.push(x);
        }
        j["dropped"] = ds;
        Json ws = Json::array();
        for (const auto& w : warnings) ws.push(w);
        j["warnings"] = ws;
        Json mig = Json::object();  // MG-878: every import announces its migration
        mig["from_format"] = std::string(legacyFormatName(mainSrc.format));
        mig["from_version"] = mainSrc.sourceVersion.empty() ? Json() : Json(mainSrc.sourceVersion);
        mig["to_schema"] = Json(static_cast<std::uint64_t>(mg::ws::kSchemaVersion));
        mig["dropped"] = Json(static_cast<std::uint64_t>(dropped.size()));
        j["migration"] = mig;
        c.out << j.dump(1) << "\n";
    } else {
        c.out << "imported " << legacyFormatName(mainSrc.format) << " " << mainSrc.fileName << " as version #" << outcome->main.sequence
              << " of workspace " << workspaceId << "\n";
        if (outcome->recovered)
            c.out << "recovered journal snapshot stored on branch " << kRecoveredBranchName << " (compare it with main; nothing was merged)\n";
        for (const auto& d : dropped) c.out << "not imported: " << d.where << " - " << d.what << "\n";
        for (const auto& w : warnings) c.out << "warning: " << w << "\n";
        c.out << "migration: " << legacyFormatName(mainSrc.format) << " "
              << (mainSrc.sourceVersion.empty() ? std::string("version not recorded") : mainSrc.sourceVersion) << " -> workspace schema "
              << mg::ws::kSchemaVersion << "; "
              << (dropped.empty() ? std::string("nothing dropped") : std::to_string(dropped.size()) + " items dropped") << "\n";  // MG-878
        c.out << "the source files were not changed\n";
    }
    return kExitOk;
}

// ---------------- candidate export and edit (MG-4145) ----------------
// Whether a score file was written from the song where a kept candidate changed it, not from the candidate: it has none
// of the notes, controllers and bends the candidate added, and still has one it replaced. A candidate that only adds is
// told by the first half alone, one that only removes by all of what it removed. A child kept from such a file would
// silently drop the candidate's changes, so it is refused.
bool songNotesWhereCandidateChanged(const Composition& base, const Composition& result, const Composition& file) {
    using Key = std::tuple<StableId, int, Tick, Tick, int, int, int, int>;  // track, 0 note or 1 + control type, the event's values
    auto keys = [](const Composition& comp) {
        std::multiset<Key> k;
        for (const auto& t : comp.tracks) {
            for (const auto& n : t.notes)
                k.insert({t.id, 0, n.start, n.duration, n.pitch, n.velocity, static_cast<int>(n.articulation), n.releaseVelocity});
            for (const auto& e : t.controls) k.insert({t.id, 1 + static_cast<int>(e.type), e.tick, 0, e.a, e.b, 0, 0});
        }
        return k;
    };
    const auto b = keys(base), r = keys(result), f = keys(file);
    std::vector<Key> added, replaced;
    std::set_difference(r.begin(), r.end(), b.begin(), b.end(), std::back_inserter(added));
    std::set_difference(b.begin(), b.end(), r.begin(), r.end(), std::back_inserter(replaced));
    if (added.empty() && replaced.empty()) return false;
    // Two equal events count twice: the file has an added one only beyond the song's own, a replaced one beyond the candidate's.
    for (const auto& k : added)
        if (f.count(k) > b.count(k)) return false;
    if (replaced.empty()) return true;
    const auto has = [&](const Key& k) { return f.count(k) > r.count(k); };
    return added.empty() ? std::all_of(replaced.begin(), replaced.end(), has) : std::any_of(replaced.begin(), replaced.end(), has);
}

// `candidate export`: writes a kept candidate's notes as a score file (the bytes `export --format json` writes for a
// version), read-only. `candidate edit`: keeps a score file as a child of a kept candidate through the candidate flow
// (scope and locks checked against the parent by the candidate store); the parent and the song are not changed. The
// reimport write path: lock, guard, recheck.
int cmdCandidateExport(Ctx& c, const Args& a) {
    if (a.positional.size() != 2 || !a.has("id") || !a.has("out") || a.has("from") || a.has("note")) return usage(c.err);
    const std::string dir = a.positional[1];
    c.dir = dir;  // MG-4114: damage messages name the version
    const std::string id = a.get("id"), branch = a.get("branch", "main");
    const fs::path target = pathFromUtf8(a.get("out"));
    std::error_code ec;
    if (insideDir(target, pathFromUtf8(dir)))
        return refuse(c, insideError(pathToUtf8(target), dir, "exports are copies and are never written inside the workspace directory; choose a path outside it"));
    if (insideById(target, pathFromUtf8(dir)))  // MG-4721 FR-006: inside through another path
        return refuse(c, {"ws.cli.inside_workspace",
                          "exports are copies and are never written inside the workspace directory; choose a path outside it"});
    if (holdsDir(target, pathFromUtf8(dir)) || holdsById(target, pathFromUtf8(dir)))  // MG-4721 FR-006 (owner wording)
        return refuse(c, {"ws.cli.inside_workspace", "the target holds the workspace; choose a path outside it. Nothing was written"});
    if (fs::exists(target, ec) && !a.has("overwrite"))
        return refuse(c, {"ws.cli.exists", "the target file already exists and was not changed; pass --overwrite to replace it"});
    auto store = openReadOnly(dir);
    if (!store.ok()) return refuse(c, store.error());
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return refuse(c, svc.error());
    auto flow = orch::CandidateFlow::open(svc.value(), branch);
    if (!flow.ok()) return refuse(c, flow.error());
    for (const auto& d : flow->damaged())
        if (d.id == id)
            return refuse(c, {"candidate.unknown", "kept candidate " + std::to_string(d.number) + " cannot be read (" + d.code + "): " + d.reason +
                                                     "; nothing was written"});
    const Composition* notes = flow->resultOf(id);
    if (!notes) return refuse(c, {"candidate.unknown", "no kept candidate " + id + " on " + branch + "; nothing was written"});
    if (auto s = writeTextAtomic(pathToUtf8(target), toJson(*notes).dump(), false); !s.ok()) return refuse(c, s.error());
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["candidate"] = id;
        j["number"] = Json(static_cast<std::int64_t>(flow->keptNumber(id)));
        j["branch"] = branch;
        j["out"] = pathToUtf8(target);
        c.out << j.dump(1) << "\n";
    } else {
        c.out << "wrote the notes of kept candidate " << flow->keptNumber(id) << " (" << id << ") on " << branch << " to " << pathToUtf8(target)
              << "; edit them and keep them as its child with: midigenesis_ws candidate edit " << dir << " --id " << id << " --from "
              << pathToUtf8(target) << "\n";
    }
    return kExitOk;
}

int cmdCandidate(Ctx& c, const Args& a) {
    if (!a.positional.empty() && a.positional[0] == "export") return cmdCandidateExport(c, a);
    if (a.positional.size() != 2 || a.positional[0] != "edit" || !a.has("id") || !a.has("from") || a.has("out")) return usage(c.err);
    const std::string dir = a.positional[1];
    c.dir = dir;  // MG-4114: damage messages name the version
    const std::string parent = a.get("id"), branch = a.get("branch", "main");
    auto text = readText(a.get("from"), 64u * 1024u * 1024u);
    if (!text.ok()) return refuse(c, {"ws.cli.usage", "the score file cannot be read: " + text.error().message + "; nothing was kept"}, kExitUsage);
    auto parsed = Json::parse(text.value(), Json::ownTextLimits(kMaxBlobBytes));
    if (!parsed.ok()) return refuse(c, {"ws.cli.usage", "the score file is not JSON (write one with midigenesis_ws candidate export " + dir + " --id " + parent + " --out FILE); nothing was kept"}, kExitUsage);
    auto score = compositionFromJson(parsed.value());
    if (!score.ok()) return refuse(c, {"ws.cli.usage", "the score file is not a score (" + score.error().message + "); nothing was kept"}, kExitUsage);
    auto opened = openExistingForWrite(dir, c.err);
    if (!opened.ok()) return refuse(c, opened.error());
    auto g = guardedStore(*opened->store, dir, a);
    if (!g.ok()) return refuse(c, g.error(), kExitUsage);
    auto guard = std::move(g).take();
    if (auto refusal = guardRecheck(*guard, *opened->store); !refusal.ok()) return refuse(c, refusal.error());
    auto svc = WorkspaceService::open(*guard);
    if (!svc.ok()) return refuse(c, svc.error());
    auto flow = orch::CandidateFlow::open(svc.value(), branch);
    if (!flow.ok()) return refuse(c, flow.error());
    for (const auto& d : flow->damaged())
        if (d.id == parent)
            return refuse(c, {"candidate.unknown", "kept candidate " + std::to_string(d.number) + " cannot be read (" + d.code + "): " + d.reason +
                                                       "; nothing was kept"});
    if (const Composition *pb = flow->baseOf(parent), *pr = flow->resultOf(parent); pb && pr && songNotesWhereCandidateChanged(*pb, *pr, score.value()))
        return refuse(c, {"candidate.not_from_candidate",
                          "the score file holds the song's notes where kept candidate " + std::to_string(flow->keptNumber(parent)) +
                              " changed them, not the candidate's, so its changes would be lost; write the candidate's notes with "
                              "midigenesis_ws candidate export " + dir + " --id " + parent + " --out FILE, edit that file and keep it; nothing was kept"});
    edit::CandidateDetails details;
    details.tool = "person.edit";
    details.toolVersion = 1;
    details.parameters = {{"surface", "command line"}};
    details.seed = 0;
    auto kept = flow->keepEdit(parent, score.value(), std::move(details), orch::CandidateSource::Tool, a.get("note", ""));
    if (!kept.ok()) {
        Error e = kept.error();
        e.message += "; nothing was kept";
        return refuse(c, e);
    }
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["child"] = kept.value();
        j["parent"] = parent;
        j["branch"] = branch;
        c.out << j.dump(1) << "\n";
    } else {
        c.out << "kept candidate " << kept.value() << " as a child of " << parent << " on " << branch << "; the song was not changed\n";
    }
    return kExitOk;
}

// ---------------- reimport (MG-1392) ----------------
int cmdReimport(Ctx& c, const Args& a) {
    if (a.positional.size() != 2 || (a.has("branch") && a.get("branch").empty())) return usage(c.err);
    const std::string dir = a.positional[0], file = a.positional[1];
    if (sameOrInside(pathFromUtf8(file), pathFromUtf8(dir)))
        return refuse(c, insideError(file, dir, "the MIDI file lies inside the song's folder; save it elsewhere. Nothing was changed"));
    auto opened = openExistingForWrite(dir, c.err);
    if (!opened.ok()) return refuse(c, opened.error());
    auto g = guardedStore(*opened->store, dir, a);
    if (!g.ok()) return refuse(c, g.error(), kExitUsage);
    auto guard = std::move(g).take();
    if (auto refusal = guardRecheck(*guard, *opened->store); !refusal.ok()) return refuse(c, refusal.error());
    auto svc = WorkspaceService::open(*guard);
    if (!svc.ok()) return refuse(c, svc.error());
    auto r = reimportMidi(svc.value(), file, a.get("branch", "main"), hostActor(Host::Cli), a.has("mark-private"));
    if (!r.ok()) return refuse(c, r.error());
    const MidiReimport& v = r.value();
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["revision"] = v.commit.revision.str();
        j["sequence"] = Json(v.commit.sequence);
        j["branch"] = v.branch.name;
        j["previous_revision"] = v.previous.str();
        j["previous_sequence"] = Json(v.previousSequence);
        j["author"] = std::string(kImportAuthor);
        Json source = Json::object();
        source["file"] = v.source.fileName;
        source["sha256"] = v.source.sourceSha256;
        j["source"] = source;
        Json dropped = Json::array();
        for (const auto& d : v.source.dropped) {
            Json x = Json::object();
            x["where"] = d.where;
            x["what"] = d.what;
            dropped.push(x);
        }
        j["dropped"] = dropped;
        Json warnings = Json::array();
        for (const auto& w : v.source.warnings) warnings.push(w);
        j["warnings"] = warnings;
        Json leftOut = Json::array();
        for (const auto& name : v.leftOutTracks) leftOut.push(name);
        j["left_out_tracks"] = leftOut;
        c.out << j.dump(1) << "\n";
    } else {
        c.out << "imported " << v.kind << " " << v.source.fileName << " as version #" << v.commit.sequence << " on branch " << v.branch.name << " by "
              << kImportAuthor << " (version #" << v.previousSequence << " " << v.previous.str() << " is kept)\n";
        for (const auto& name : v.leftOutTracks) c.out << "not in the file: " << name << " (version #" << v.previousSequence << " keeps it)\n";
        for (const auto& d : v.source.dropped) c.out << "not imported: " << d.where << " - " << d.what << "\n";
        for (const auto& w : v.source.warnings) c.out << "warning: " << w << "\n";
    }
    return kExitOk;
}

// ---------------- reference licence declarations (MG-1637) ----------------
int licenceExit(const Error& e) {
    return e.code.rfind("ws.licence.", 0) == 0 && e.code != "ws.licence.not_permitted" ? kExitValidation : -1;
}

int cmdReference(Ctx& c, const Args& a) {
    if (a.positional.size() != 1 || (a.has("branch") && a.get("branch").empty())) return usage(c.err);
    const std::string dir = a.positional[0], branch = a.get("branch", "main");
    if (!a.has("add")) {
        for (const char* k : {"base", "reference", "licence", "declared-by", "url", "date"})
            if (a.has(k)) return refuse(c, {"ws.cli.usage", std::string("--") + k + " is used only with --add; nothing was written"}, kExitUsage);
        auto store = openReadOnly(dir);
        if (!store.ok()) return refuse(c, store.error());
        auto svc = WorkspaceService::open(*store.value());
        if (!svc.ok()) return refuse(c, svc.error());
        auto head = svc.value().snapshot(branch);
        if (!head.ok()) return refuse(c, head.error());
        auto list = licenceDeclarationsOf(head->envelope.score);
        if (!list.ok()) return refuse(c, list.error(), licenceExit(list.error()));
        if (c.json) {
            Json j = Json::object();
            j["ok"] = true;
            j["branch"] = head->branch.name;
            j["token"] = head->token.str();
            j["declarations"] = licenceDeclarationsJson(list.value());
            c.out << j.dump(1) << "\n";
        } else {
            c.out << list.value().size() << " reference licence declaration(s) on " << head->branch.name << "\n";
            int n = 0;
            for (const auto& d : list.value())
                c.out << ++n << ". " << d.reference << ": " << d.licence << ", declared by " << d.declaredBy << " on " << d.date << ", " << d.url << "\n";
        }
        return kExitOk;
    }
    for (const char* k : {"base", "reference", "licence", "declared-by", "url", "date"})
        if (!a.has(k))
            return refuse(c, {"ws.cli.usage", std::string("--add needs --base, --reference, --licence, --declared-by, --url and --date (missing --") + k + "); nothing was written"},
                          kExitUsage);
    const LicenceDeclaration d{a.get("reference"), a.get("licence"), a.get("declared-by"), a.get("url"), a.get("date")};
    auto opened = openExistingForWrite(dir, c.err);
    if (!opened.ok()) return refuse(c, opened.error());
    auto g = guardedStore(*opened->store, dir, a);
    if (!g.ok()) return refuse(c, g.error(), kExitUsage);
    auto guard = std::move(g).take();
    if (auto refusal = guardRecheck(*guard, *opened->store); !refusal.ok()) return refuse(c, refusal.error());
    auto svc = WorkspaceService::open(*guard);
    if (!svc.ok()) return refuse(c, svc.error());
    auto r = declareReferenceLicence(svc.value(), branch, a.get("base"), d, hostActor(Host::Cli));
    if (!r.ok()) return refuse(c, r.error(), licenceExit(r.error()));
    const auto head = svc.value().snapshot(branch);
    std::size_t count = 0;
    if (head.ok())
        if (auto list = licenceDeclarationsOf(head->envelope.score); list.ok()) count = list.value().size();
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["revision"] = r->revision.str();
        j["sequence"] = Json(r->sequence);
        j["token"] = r->token.str();
        j["declaration"] = licenceDeclarationJson(d);
        j["count"] = static_cast<std::int64_t>(count);
        c.out << j.dump(1) << "\n";
    } else {
        c.out << "recorded declaration " << count << " on " << (head.ok() ? head->branch.name : branch) << " as version #" << r->sequence << "\n"
              << "token: " << r->token.str() << "\n";
    }
    return kExitOk;
}

// ---------------- library (MG-334) ----------------
constexpr std::size_t kMaxScanDirectories = 10000;

std::string canonicalText(const fs::path& p) {
    std::error_code ec;
    fs::path c = fs::weakly_canonical(fs::absolute(p, ec), ec);
    return pathToUtf8(ec ? p : c);
}

// Read-only sighting of one workspace directory (MG-332 read path plus the non-writing lock probe).
// MG-4946: a song of an older format is a song like any other; it is read without the upgrade.
Result<WorkspaceSighting> sightSong(const std::string& dir) {
    Error why;
    for (int attempt = 0; attempt < 2; ++attempt) {
        auto store = openReadOnly(dir);
        if (store.ok()) {
            auto svc = WorkspaceService::open(*store.value());
            if (!svc.ok()) return svc.error();
            return sightWorkspace(svc.value(), canonicalText(pathFromUtf8(dir)));
        }
        why = store.error();
        if (why.code != "ws.store.read_only") return why;
        SqliteOptions o;
        o.readOnly = true;
        o.integrityCheckOnly = true;
        auto asItIs = SqliteWorkspaceStore::open(dbPathOf(dir), o);
        if (!asItIs.ok()) return asItIs.error();
        auto older = asItIs.value()->olderSong();
        if (older.ok()) {
            WorkspaceSighting s;
            s.path = canonicalText(pathFromUtf8(dir));
            s.id = older->id;
            s.title = older->title;
            s.headSequence = older->headSequence;
            s.versions = older->versions;
            s.branches = older->branches;
            s.lastCommit = older->lastCommit;
            return s;
        }
        if (older.error().code != "ws.store.invalid") return older.error();  // else upgraded meanwhile: once more
    }
    return why;
}

Result<WorkspaceSighting> sightAt(const std::string& dir) {
    auto s = sightSong(dir);
    if (!s.ok()) return s.error();
    auto probe = probeLock(dir);
    if (probe.ok() && !probe->held && probe->holder && !probe->holder->released) {
        const std::string crash = "the previous session ended without closing the workspace";
        s->interruptedReason = s->interrupted ? crash + "; " + s->interruptedReason : crash;
        s->interrupted = true;
    }
    return s;
}

bool isLinkOrJunction(const fs::directory_entry& e) {
    std::error_code ec;
    const auto st = e.symlink_status(ec);
    if (ec) return true;
    return mg::platform::isLinkOrReparsePoint(st);
}

// Breadth-first scan below `root`; workspaces are not descended into; links and junctions are never followed.
void scanRoot(const fs::path& root, int depth, std::vector<WorkspaceSighting>& seen, std::vector<UnreadableLocation>& bad) {
    std::vector<std::pair<fs::path, int>> queue = {{root, 0}};
    std::size_t visited = 0;
    for (std::size_t q = 0; q < queue.size() && visited < kMaxScanDirectories; ++q, ++visited) {
        const auto [dir, level] = queue[q];
        std::error_code ec;
        if (fs::is_regular_file(dir / kDatabaseFileName, ec)) {
            auto s = sightAt(pathToUtf8(dir));
            if (s.ok()) seen.push_back(s.value());
            else bad.push_back({canonicalText(dir), s.error().code + ": " + s.error().message});
            continue;
        }
        if (level >= depth) continue;
        for (const auto& e : fs::directory_iterator(dir, fs::directory_options::skip_permission_denied, ec)) {
            if (isLinkOrJunction(e)) continue;
            std::error_code ec2;
            if (e.is_directory(ec2)) queue.push_back({e.path(), level + 1});
        }
    }
}

Json entriesJson(const std::vector<LibraryEntry>& entries) {
    LibraryIndex tmp;
    tmp.entries = entries;
    return libraryToJson(tmp)["entries"];
}

void printEntry(std::ostream& o, const LibraryEntry& e) {
    o << e.title << "  [" << entryStateName(e.state) << "]  " << e.id.str() << "  versions " << e.versions << ", branches " << e.branches;
    if (e.lastOpened) o << ", opened " << formatUtc(*e.lastOpened);
    o << "\n    " << (e.path.empty() ? std::string("(several locations)") : e.path) << "\n";
    for (const auto& p : e.otherPaths) {
        o << "    copy: " << p;
        // MG-2214: each copy's own facts when the library kept them.
        for (const auto& l : e.locations)
            if (l.path == p) {
                o << "  versions " << l.versions << ", branches " << l.branches;
                if (l.interrupted) o << ", interrupted: " << l.interruptedReason;
            }
        o << "\n";
    }
    if (e.interrupted) o << "    interrupted: " << e.interruptedReason << "\n";
}

int cmdLibrary(Ctx& c, const std::vector<std::string>& args) {
    if (args.size() < 2) return usage(c.err);
    const std::string verb = args[1];
    const OptionTable* table = optionTableFor("library", verb);
    if (!table) return usage(c.err);
    std::string error;
    bool help = false;
    const Args a = parseArgs(args, 2, *table, "library " + verb, error, help);
    c.json = std::find(args.begin(), args.end(), "--json") != args.end();
    if (help) {
        usage(c.out);
        return kExitOk;
    }
    if (!error.empty()) return refuse(c, {"ws.cli.usage", error}, kExitUsage);
    if (!a.has("index")) return refuse(c, {"ws.cli.usage", "--index FILE is required (the library file; it can be rebuilt any time)"}, kExitUsage);
    const std::string indexPath = a.get("index");
    auto roots = [&]() {
        std::vector<std::string> r;
        auto it = a.all.find("root");
        if (it != a.all.end()) r = it->second;
        return r;
    };
    auto scanAll = [&](std::vector<WorkspaceSighting>& seen, std::vector<UnreadableLocation>& bad, std::vector<std::string>& absent, int depth) {
        for (const auto& r : roots()) {
            std::error_code ec;
            if (!fs::is_directory(pathFromUtf8(r), ec)) {
                absent.push_back(r);
                continue;
            }
            scanRoot(pathFromUtf8(r), depth, seen, bad);
        }
    };
    int depth = 4;
    if (a.has("depth")) {
        const auto n = wholeOption(a, "depth", 1, 8);
        if (!n.ok()) return refuse(c, n.error(), kExitUsage);
        depth = static_cast<int>(n.value());
    }

    if (verb == "rebuild") {
        if (roots().empty()) return refuse(c, {"ws.cli.usage", "give at least one --root folder to scan"}, kExitUsage);
        std::optional<LibraryIndex> previous;
        auto prev = loadLibrary(indexPath);
        if (prev.ok()) previous = prev.value();
        const bool damaged = !prev.ok() && prev.error().code == "ws.library.corrupt";
        std::vector<WorkspaceSighting> seen;
        std::vector<UnreadableLocation> bad;
        std::vector<std::string> absent;
        scanAll(seen, bad, absent, depth);
        if (absent.size() == roots().size()) return refuse(c, {"ws.cli.not_found", "none of the --root folders exists; the library was not changed"}, kExitIo);
        std::string keptCopy, previousNote;  // MG-1635
        if (damaged) {
            auto kept = keepDamagedLibrary(indexPath, utcNow());
            if (!kept.ok()) return refuse(c, kept.error(), kExitIo);
            keptCopy = kept.value();
            previousNote = "the previous library file was unreadable and was replaced; \"last opened\" times and songs outside the given "
                           "folders may be in the kept copy only";
        }
        LibraryIndex idx = rebuildLibrary(seen, bad, previous, utcNow());
        if (auto s = saveLibrary(indexPath, idx); !s.ok())
            return refuse(c, {"ws.cli.io", "cannot write the library file: " + s.error().message +
                                               (damaged ? "; the damaged library file was kept as " + keptCopy : std::string())},
                          kExitIo);
        std::size_t missing = 0, ambiguous = 0;
        for (const auto& e : idx.entries) {
            missing += e.state == EntryState::Missing;
            ambiguous += e.state == EntryState::Ambiguous;
        }
        if (c.json) {
            Json j = Json::object();
            j["ok"] = true;
            j["entries"] = Json(static_cast<std::uint64_t>(idx.entries.size()));
            j["missing"] = Json(static_cast<std::uint64_t>(missing));
            j["ambiguous"] = Json(static_cast<std::uint64_t>(ambiguous));
            j["unreadable"] = Json(static_cast<std::uint64_t>(bad.size()));
            Json ab = Json::array();
            for (const auto& r : absent) ab.push(r);
            j["absentRoots"] = ab;
            j["note"] = previousNote;
            j["keptCopy"] = keptCopy;  // empty when the previous file was in order or missing
            c.out << j.dump(1) << "\n";
        } else {
            c.out << "library rebuilt: " << idx.entries.size() << " songs (" << missing << " missing, " << ambiguous << " in several places), "
                  << bad.size() << " unreadable locations\n";
            for (const auto& r : absent) c.out << "folder not found: " << r << "\n";
            for (const auto& u : bad) c.out << "unreadable: " << u.path << " - " << u.error << "\n";
            if (damaged) c.out << previousNote << "\nthe damaged library file was kept as " << keptCopy << "\n";
            c.out << "no workspace was changed\n";
        }
        return kExitOk;
    }

    if (verb == "opened") {
        if (a.positional.size() != 1) return usage(c.err);
        // MG-2446: a folder picked by hand is checked first; anything but a song folder is refused with one sentence and
        // the library file is not touched (a missing folder exit 3, the other kinds exit 7).
        const SongFolderCheck picked = checkSongFolder(a.positional[0], kDatabaseFileName);
        if (picked.kind != FolderKind::Song)
            return refuse(c, {picked.code, picked.sentence}, picked.kind == FolderKind::Missing ? kExitIo : kExitRefused);
        LibraryIndex idx;
        auto prev = loadLibrary(indexPath);
        if (prev.ok()) idx = prev.value();
        else if (prev.error().code != "ws.library.missing") return refuse(c, prev.error());
        auto s = sightAt(a.positional[0]);
        if (!s.ok()) return refuse(c, s.error());
        recordOpened(idx, s.value(), utcNow());
        if (auto st = saveLibrary(indexPath, idx); !st.ok()) return refuse(c, {"ws.cli.io", "cannot write the library file: " + st.error().message}, kExitIo);
        if (c.json) {
            Json j = Json::object();
            j["ok"] = true;
            j["workspace"] = s->id.str();
            c.out << j.dump(1) << "\n";
        } else {
            c.out << "recorded opening of " << s->title << " (" << s->id.str() << ")\n";
        }
        return kExitOk;
    }

    auto loaded = loadLibrary(indexPath);
    if (!loaded.ok()) return refuse(c, loaded.error());
    LibraryIndex idx = loaded.value();

    if (verb == "list") {
        std::vector<LibraryEntry> shown = idx.entries;
        if (a.has("recent")) {
            const auto n = wholeOption(a, "recent");
            if (!n.ok()) return refuse(c, n.error(), kExitUsage);
            shown = recentEntries(idx, static_cast<std::size_t>(n.value()));
        }
        if (c.json) {
            Json j = Json::object();
            j["ok"] = true;
            j["entries"] = entriesJson(shown);
            Json us = Json::array();
            for (const auto& u : idx.unreadable) {
                Json x = Json::object();
                x["path"] = u.path;
                x["error"] = u.error;
                us.push(x);
            }
            j["unreadable"] = us;
            c.out << j.dump(1) << "\n";
        } else {
            for (const auto& e : shown) printEntry(c.out, e);
            if (shown.empty()) c.out << "no songs listed\n";
        }
        return kExitOk;
    }

    if (verb == "resolve" || verb == "forget") {
        if (a.positional.size() != 1) return usage(c.err);
        auto id = WorkspaceId::parse(a.positional[0]);
        if (!id.ok()) return refuse(c, {"ws.cli.usage", "not a workspace identity: " + id.error().message}, kExitUsage);
        if (verb == "forget") {
            if (!forgetEntry(idx, id.value())) return refuse(c, {"ws.cli.not_in_library", "that identity is not in the library"}, kExitRefused);
            if (auto st = saveLibrary(indexPath, idx); !st.ok()) return refuse(c, {"ws.cli.io", st.error().message}, kExitIo);
            if (c.json) c.out << "{\n \"ok\": true\n}\n";
            else c.out << "removed from the library; the workspace itself was not touched\n";
            return kExitOk;
        }
        std::vector<WorkspaceSighting> seen;
        std::vector<UnreadableLocation> bad;
        std::vector<std::string> absent;
        scanAll(seen, bad, absent, depth);
        IdAtPath at = [](const std::string& p) -> std::optional<WorkspaceId> {
            auto store = openReadOnly(p);
            if (!store.ok() && store.error().code == "ws.store.read_only") {  // MG-4946: older, and still this song
                auto older = sightSong(p);
                return older.ok() ? std::optional<WorkspaceId>(older->id) : std::nullopt;
            }
            if (!store.ok()) return std::nullopt;
            auto svc = WorkspaceService::open(*store.value());
            if (!svc.ok()) return std::nullopt;
            return svc->info().id;
        };
        const LibraryResolution r = resolveWorkspace(idx, id.value(), at, seen);
        if (r.kind == ResolveKind::Moved || r.kind == ResolveKind::Missing) {
            if (auto st = saveLibrary(indexPath, idx); !st.ok()) return refuse(c, {"ws.cli.io", st.error().message}, kExitIo);
        }
        if (c.json) {
            Json j = Json::object();
            j["ok"] = r.kind == ResolveKind::Found || r.kind == ResolveKind::Moved;
            j["kind"] = std::string(resolveKindName(r.kind));
            j["path"] = r.path;
            Json cs = Json::array();
            for (const auto& p : r.candidates) cs.push(p);
            j["candidates"] = cs;
            j["oldPathRejected"] = r.oldPathRejected;
            j["message"] = r.message;
            c.out << j.dump(1) << "\n";
        } else {
            c.out << resolveKindName(r.kind) << ": " << r.message << "\n";
            if (!r.path.empty()) c.out << r.path << "\n";
            for (const auto& p : r.candidates) c.out << "candidate: " << p << "\n";
        }
        return (r.kind == ResolveKind::Found || r.kind == ResolveKind::Moved) ? kExitOk : kExitRefused;
    }
    return usage(c.err);
}

// ---------------- album (MG-629) ----------------
Json albumRevisionJson(const AlbumRevision& r) {
    Json j = Json::object();
    j["number"] = static_cast<std::uint64_t>(r.number);
    j["token"] = r.token();
    j["hash"] = r.hash;
    j["base"] = r.base ? Json(*r.base) : Json();
    j["author"] = r.author;
    j["reason"] = r.reason;
    j["createdAt"] = formatUtc(r.createdAt);
    return j;
}

void printRevision(std::ostream& o, const AlbumRevision& r) {
    o << "album revision " << r.number << " (" << r.token() << ") by " << r.author << (r.reason.empty() ? "" : ": " + r.reason) << "\n";
}

void printArc(std::ostream& o, const album::ArcReport& r) {
    o << "arc template " << r.arcTemplate << ", energy margin " << r.margin << ": " << (r.pass ? "pass" : "fail") << " (" << r.violations
      << " violation(s), " << r.findings << " album finding(s), key flow " << r.keyFlow << ")\n";
    for (std::size_t i = 0; i < r.readings.size(); ++i) {
        const auto& x = r.readings[i];
        o << "  " << (i + 1) << ". " << x.trackId << " [" << (i < r.slots.size() ? r.slots[i] : std::string()) << "] " << x.key << ", "
          << x.tempo << " BPM, energy " << x.energy << " (" << (x.measured ? "measured" : "planned");
        if (x.planEnergy) o << "; plan " << *x.planEnergy;
        if (x.notesPerSecond) o << "; notes/s " << *x.notesPerSecond;
        if (x.meanVelocity) o << "; velocity " << *x.meanVelocity;
        o << ")\n";
    }
    for (const auto& rule : r.rules) o << "  " << album::outcomeName(rule.outcome) << "  " << rule.id << ": " << rule.detail << "\n";
    if (!r.orderNote.empty()) o << "note: " << r.orderNote << "\n";
}

// The workspace opened for one album command: read-only without the lock, or locked and health-guarded for writes.
struct AlbumSession {
    OpenedWorkspace opened;  // declared first: the store closes before the lock is released
    std::shared_ptr<WorkspaceStore> store;
    std::unique_ptr<HealthGuardedStore> guard;
    std::optional<WorkspaceService> service;
};

Result<std::unique_ptr<AlbumSession>> openAlbumSession(const std::string& dir, bool write, const Args& a, std::ostream& err) {
    auto s = std::make_unique<AlbumSession>();
    WorkspaceStore* target = nullptr;
    if (write) {
        auto o = openExistingForWrite(dir, err);
        if (!o.ok()) return o.error();
        s->opened = std::move(o).take();
        s->store = s->opened.store;
        auto g = guardedStore(*s->opened.store, dir, a);
        if (!g.ok()) return g.error();
        s->guard = std::move(g).take();
        if (auto refusal = guardRecheck(*s->guard, *s->opened.store); !refusal.ok()) return refusal.error();
        target = s->guard.get();
    } else {
        auto o = openReadOnly(dir);
        if (!o.ok()) return o.error();
        s->store = std::shared_ptr<WorkspaceStore>(std::move(o).take());
        target = s->store.get();
    }
    auto svc = WorkspaceService::open(*target);
    if (!svc.ok()) return svc.error();
    s->service.emplace(std::move(svc).take());
    return s;
}

int albumUsage(std::ostream& o) {
    o << "usage:\n"
         "  midigenesis_ws album show DIR [--json]\n"
         "  midigenesis_ws album set DIR --file ALBUM.json [--base TOKEN] [--made-from TOKEN] [--reason TEXT] [--json]\n"
         "  midigenesis_ws album add-track DIR --mgl FILE --id ID [--title T] [--slot S] [--seed N] [--no-guard-pad-bass] --base TOKEN [--json]\n"
         "  midigenesis_ws album sequence DIR [--apply --base TOKEN] [--json]\n"
         "  midigenesis_ws album check DIR [--motifs] [--json]\n"
         "  midigenesis_ws album metrics DIR [--json]\n"
         "  midigenesis_ws album history DIR [--json]\n"
         "  midigenesis_ws album export DIR --out FOLDER [--overwrite] [--json]\n";
    return kExitUsage;
}

void removeTree(const fs::path& p) {
    std::error_code ec;
    fs::remove_all(p, ec);
}

int cmdAlbum(Ctx& c, const std::vector<std::string>& args) {
    if (args.size() < 2) return albumUsage(c.err);
    const std::string verb = args[1];
    const OptionTable* table = optionTableFor("album", verb);
    if (!table) return albumUsage(c.err);
    std::string error;
    bool help = false;
    const Args a = parseArgs(args, 2, *table, "album " + verb, error, help);
    c.json = std::find(args.begin(), args.end(), "--json") != args.end();
    if (help) {
        albumUsage(c.out);
        return kExitOk;
    }
    if (!error.empty()) return refuse(c, {"ws.cli.usage", error}, kExitUsage);
    if (a.positional.size() != 1) return albumUsage(c.err);
    if (auto minFree = minFreeFrom(a); !minFree.ok()) return refuse(c, minFree.error(), kExitUsage);  // MG-4870
    const std::string dir = a.positional[0];
    c.dir = dir;  // MG-4114: a damage refusal names the version
    const bool write = verb == "set" || verb == "add-track" || (verb == "sequence" && a.has("apply"));
    if (verb != "show" && verb != "set" && verb != "add-track" && verb != "sequence" && verb != "check" && verb != "metrics" && verb != "history" &&
        verb != "export")
        return albumUsage(c.err);
    std::unique_ptr<platform::NamedProcessLock> exportLock;  // MG-4458: held to the end of the command
    std::vector<fs::path> leftovers;                         // MG-4458 FR-001
    std::string restored;                                    // MG-4458 FR-002
    std::uint64_t seed = 1;  // add-track; a bad number is refused before anything is opened (MG-4870)
    if (a.has("seed")) {
        const auto n = wholeOption(a, "seed");
        if (!n.ok()) return refuse(c, n.error(), kExitUsage);
        seed = n.value();
    }
    if (verb == "export") {  // refuse a bad target before opening anything
        if (!a.has("out")) return albumUsage(c.err);
        const fs::path target = albumTarget(a.get("out"));
        std::error_code ec;
        if (target.empty())  // MG-4721 FR-002 (owner wording)
            return refuse(c, {"ws.cli.usage", "the target must name a folder, not the root of a drive; nothing was changed"}, kExitUsage);
        if (insideDir(target, pathFromUtf8(dir)) || insideById(target, pathFromUtf8(dir)))
            return refuse(c, insideError(pathToUtf8(target), dir, "exports are copies and are never written inside the workspace directory; choose a folder outside it"));
        if (holdsDir(target, pathFromUtf8(dir)) || holdsById(target, pathFromUtf8(dir)))  // MG-4721 FR-001 (owner wording)
            return refuse(c, {"ws.cli.inside_workspace", "the target folder holds the workspace; an export never replaces the folder of the song it "
                                                         "exports, so choose a folder outside it. Nothing was changed"});
        if (!takeAlbumExportLock(exportLock, target.parent_path()))  // MG-4458 FR-003 (owner wording)
            return refuse(c, {"ws.cli.busy", "another album export to this folder is running; try again when it has finished. Nothing was changed"},
                          kExitRefused);  // the exit code of ws.cli.exists (7)
        leftovers = albumLeftovers(target);
        // Owner wording (MG-4458): named in every outcome, never removed; also when the put-back below is refused (finding 5a).
        const auto noteLeftovers = [&c](const std::vector<fs::path>& left) {
            if (left.empty()) return;
            std::string names;
            for (std::size_t i = 0; i < left.size() && i < 3; ++i) names += (i ? ", '" : "'") + pathToUtf8(left[i]) + "'";
            if (left.size() > 3) names += " and " + std::to_string(left.size() - 3) + " more";
            c.err << "note: folders left by an earlier export that did not finish are kept: " << names << "\n";
        };
        std::vector<fs::path> setAside;
        for (const auto& l : leftovers)
            if (pathToUtf8(l.filename()).find(".mgold-", pathToUtf8(target.filename()).size()) != std::string::npos) setAside.push_back(l);
        std::error_code probe;
        // MG-4721 FR-017 (Mac run at 723199c306): the copy goes back only when it holds every file its manifest.json lists;
        // a copy whose removal stopped part way (or a power cut) is kept where it is and named (owner wording).
        bool whole = false;
        if (fs::symlink_status(target, probe).type() == fs::file_type::not_found && setAside.size() == 1) {
            const std::string where = "note: the earlier album set aside as '" + pathToUtf8(setAside[0]) + "' is not put back: ";
            if (const auto listed = albumListedFiles(setAside[0]); !listed) {
                c.err << where << "it has no readable manifest.json, so it is not known to be whole; it is kept where it is\n";
            } else {
                std::size_t missing = 0;
                for (const auto& [name, sha] : *listed)
                    if (fs::symlink_status(setAside[0] / pathFromUtf8(name), probe).type() == fs::file_type::not_found) ++missing;
                if (missing != 0)
                    c.err << where << missing << " of the " << listed->size()
                          << " files its manifest.json lists are missing, so it is kept where it is\n";
                whole = missing == 0;
            }
        }
        if (whole && notAnUnchangedExport(setAside[0]).empty()) {  // MG-4458 FR-002: a stopped export's only old copy goes back first
            fs::rename(setAside[0], target, ec);
            if (ec) {  // owner wording (MG-4458)
                noteLeftovers(leftovers);
                return refuse(c, {"ws.cli.io", "the earlier album set aside as '" + pathToUtf8(setAside[0]) + "' could not be put back as '" +
                                                   pathToUtf8(target) + "': " + ec.message() + ". Nothing was changed"},
                              kExitIo);
            }
            restored = pathToUtf8(setAside[0]);
            leftovers.erase(std::find(leftovers.begin(), leftovers.end(), setAside[0]));
            c.err << "the earlier album '" << pathToUtf8(target) << "' was found set aside as '" << restored
                  << "' after a stopped export and is put back\n";  // owner wording (MG-4458)
        }
        noteLeftovers(leftovers);
        if (fs::exists(target, ec) && !a.has("overwrite"))
            return refuse(c, {"ws.cli.exists", "the target folder already exists and was not changed; pass --overwrite to replace it"});
        if (a.has("overwrite") && isLinkOrJunction(target))  // MG-4721 FR-012 (owner wording)
            return refuse(c, {"ws.cli.exists", "the target is a link; an export never replaces a link or the folder it points to, so choose a "
                                               "real folder or a new name. Nothing was changed"});
        if (fs::exists(target, ec) && !fs::is_directory(target, ec))
            return refuse(c, {"ws.cli.exists", "the target exists and is not a folder; nothing was changed"});
        if (fs::exists(target, ec))  // MG-4721 FR-013 (owner wording): only an unchanged earlier export is replaced
            if (const std::string why = notAnUnchangedExport(target); !why.empty()) return refuse(c, {"ws.cli.exists", why});
        if (!fs::is_directory(fs::absolute(target, ec).parent_path(), ec))
            return refuse(c, {"ws.cli.io", "the folder that should hold the export does not exist; create it first"}, kExitIo);
    }
    auto session = openAlbumSession(dir, write, a, c.err);
    if (!session.ok()) return refuse(c, session.error());
    WorkspaceService& svc = *session.value()->service;
    AlbumService albums(svc);
    const Actor person = hostActor(Host::Cli);

    auto head = albums.head();
    if (!head.ok()) return refuse(c, head.error());
    const std::optional<AlbumRevision>& current = head.value();
    auto needAlbum = [&]() -> std::optional<int> {
        if (current) return std::nullopt;
        return refuse(c, {"ws.album.none", "the workspace has no album yet; create one with `album set`"});
    };

    if (verb == "show") {
        Json j = Json::object();
        j["ok"] = true;
        j["album"] = current ? album::albumToJson(current->album) : Json();
        j["revision"] = current ? albumRevisionJson(*current) : Json();
        if (c.json) {
            c.out << j.dump(1) << "\n";
        } else if (!current) {
            c.out << "no album yet\n";
        } else {
            printRevision(c.out, *current);
            c.out << current->album.title << ": " << current->album.tracks.size() << " track(s)\n";
            // MG-4154 (reading b): the song's own values with the plan beside them when they differ; a plan is never shown
            // as the song's value.
            const auto entries = albums.planEntries(current->album);
            for (std::size_t i = 0; i < current->album.tracks.size(); ++i) {
                const auto& t = current->album.tracks[i];
                c.out << "  " << (i + 1) << ". " << t.id << " \"" << t.title << "\" [" << t.slot << "] " << album::trackValuesText(entries[i])
                      << (t.branch ? ", branch " + *t.branch : std::string()) << "\n";
            }
        }
        return kExitOk;
    }
    if (verb == "history") {
        auto h = albums.history();
        if (!h.ok()) return refuse(c, h.error());
        if (c.json) {
            Json j = Json::object();
            j["ok"] = true;
            Json list = Json::array();
            for (const auto& r : h.value()) list.push(albumRevisionJson(r));
            j["revisions"] = list;
            c.out << j.dump(1) << "\n";
        } else {
            for (const auto& r : h.value()) printRevision(c.out, r);
        }
        return kExitOk;
    }
    if (verb == "set") {
        if (!a.has("file")) return albumUsage(c.err);
        auto text = readText(a.get("file"), kMaxRequestBytes + 1);
        if (!text.ok()) return refuse(c, {"ws.cli.io", "cannot read the album file: " + text.error().message}, kExitIo);
        auto parsed = Json::parse(text.value());
        if (!parsed.ok()) return refuse(c, {"ws.album.parse", "the album file is not valid JSON: " + parsed.error().message}, kExitParse);
        auto next = album::albumFromJson(parsed.value());
        if (!next.ok()) return refuse(c, next.error());
        if (a.has("made-from") && (!current || a.get("base") == current->token())) {  // MG-4772; an old --base is refused by the commit
            const auto revisions = albums.history();
            if (!revisions.ok()) return refuse(c, revisions.error());
            if (const auto now = checkAlbumMadeFrom(revisions.value(), a.get("made-from")); !now.ok()) return refuse(c, now.error());
        }
        auto r = albums.commit(next.value(), a.get("base"), a.get("reason", current ? "edit album" : "create album"), person);
        if (!r.ok()) return refuse(c, r.error());
        if (c.json) {
            Json j = Json::object();
            j["ok"] = true;
            j["revision"] = albumRevisionJson(r.value());
            c.out << j.dump(1) << "\n";
        } else {
            printRevision(c.out, r.value());
        }
        return kExitOk;
    }
    if (verb == "add-track") {
        if (auto x = needAlbum()) return *x;
        if (!a.has("mgl") || !a.has("id") || !a.has("base")) return albumUsage(c.err);
        auto read = readLegacy(a.get("mgl"), LegacyFormat::Mgl, seed, gen::EngineMode::Default, gen::EngineFamily::Declared, {}, !a.has("no-guard-pad-bass"));  // MG-1544
        if (!read.ok()) return refuse(c, read.error());
        if (read->planHoldsKey) return refuse(c, {"ws.plan.key_text", keyIssueText("plan text")});  // MG-5023: the track is a version
        const RevisionEnvelope& env = read->envelope;
        album::Track t;
        t.id = a.get("id");
        t.title = a.get("title", read->title);
        t.slot = a.get("slot", "unassigned");
        if (env.plan && env.plan->key) t.key = album::albumKeyName(*env.plan->key);
        else return refuse(c, {"ws.album.key", "the plan has no KEY statement; add one so the album knows the track's key"});
        t.tempo = env.plan && !env.plan->tempos.empty() ? static_cast<int>(std::lround(env.plan->tempos.front().bpm)) : 120;
        t.energy = env.plan ? album::planEnergyOf(*env.plan).value_or(0.5) : 0.5;
        auto added = albums.addTrack(a.get("base"), t, env, "add track " + t.id + " from " + read->fileName, person);
        if (!added.ok()) return refuse(c, added.error());
        const std::vector<std::string> warnings = songWarnings(read.value());  // MG-4262
        if (c.json) {
            Json j = Json::object();
            j["ok"] = true;
            if (!warnings.empty()) {
                Json list = Json::array();
                for (const auto& w : warnings) list.push(Json(w));
                j["warnings"] = list;
            }
            gen::addEngineSwaps(j, read->engineSwaps);
            j["revision"] = albumRevisionJson(added->album);
            j["branch"] = added->branch.name;
            j["branchId"] = added->branch.id.str();
            j["songRevision"] = added->song.revision.str();
            for (const auto& tr : added->album.album.tracks)  // MG-4154: planned values beside the song's, and what differs
                if (tr.id == t.id) j["plan"] = album::planEntryToJson(album::planEntry(tr));
            c.out << j.dump(1) << "\n";
        } else {
            c.out << "added track " << t.id << " as branch " << added->branch.name << " (version " << added->song.revision.str() << ")\n";
            for (const auto& tr : added->album.album.tracks)
                if (tr.id == t.id) c.out << album::planEntryLine(album::planEntry(tr)) << "\n";
            printRevision(c.out, added->album);
            for (const auto& w : warnings) c.out << "warning: " << w << "\n";
        }
        return kExitOk;
    }
    if (auto x = needAlbum()) return *x;
    const album::Album& al = current->album;
    auto readings = albums.readings(al);
    if (!readings.ok()) return refuse(c, readings.error());

    if (verb == "sequence") {
        const album::SequenceResult s = album::sequenceAlbum(al, readings.value());
        Json j = Json::object();
        j["ok"] = true;
        j["sequence"] = album::sequenceToJson(al, s);
        j["applied"] = false;
        std::optional<AlbumRevision> applied;
        if (a.has("apply")) {
            if (!a.has("base")) return albumUsage(c.err);
            const album::Album next = album::applySequence(al, s);
            auto r = albums.commit(next, a.get("base"), a.get("reason", "sequence by " + album::orderProfileInForce(al)), person);
            if (!r.ok()) return refuse(c, r.error());
            applied = r.value();
            j["applied"] = true;
            j["revision"] = albumRevisionJson(r.value());
        }
        if (c.json) {
            c.out << j.dump(1) << "\n";
        } else {
            c.out << "sequence (" << s.method << ", " << s.evaluated << " order(s) evaluated):";
            for (auto i : s.order) c.out << " " << al.tracks[i].id;
            c.out << "\n";
            printArc(c.out, s.report);
            if (applied) printRevision(c.out, *applied);
            else c.out << "preview only; nothing was changed (apply with --apply --base " << current->token() << ")\n";
        }
        return kExitOk;
    }
    if (verb == "metrics") {  // MG-630: read-only cross-track metrics (guards/descriptors, not quality scores)
        auto inputs = albums.exportInputs(al);
        if (!inputs.ok()) return refuse(c, inputs.error());
        std::vector<const Composition*> scores;
        for (const auto& in : inputs.value()) scores.push_back(in.score ? &*in.score : nullptr);
        auto metrics = album::measureAlbum(al, readings.value(), scores);
        if (!metrics.ok()) return refuse(c, metrics.error());
        const album::AlbumMetrics& m = metrics.value();
        if (c.json) {
            Json j = Json::object();
            j["ok"] = true;
            j["revision"] = albumRevisionJson(*current);
            j["metrics"] = album::albumMetricsToJson(m);
            c.out << j.dump(1) << "\n";
            return kExitOk;
        }
        auto num = [](const std::optional<double>& v, int digits) {
            if (!v) return std::string("-");
            std::ostringstream o;
            o.setf(std::ios::fixed);
            o.precision(digits);
            o << *v;
            return o.str();
        };
        c.out << "album metrics (guards and descriptors, not quality scores); order:";
        for (const auto& id : m.order) c.out << " " << id;
        c.out << "\n";
        for (const auto& r : m.motifs) {
            c.out << "motif " << r.name << " (" << r.notes << " notes, " << r.status << "): in " << r.tracksWith << " track(s), "
                  << (r.recurring ? "recurring" : "not recurring") << "\n";
            for (const auto& t : r.tracks) {
                c.out << "  " << t.trackId << ": ";
                if (!t.searched) {
                    c.out << "no song version\n";
                    continue;
                }
                c.out << t.hits << " hit(s)";
                for (std::size_t f = 0; f < album::kMotifFormCount; ++f)
                    if (t.byForm[f]) c.out << ", " << album::motifFormName(static_cast<album::MotifForm>(f)) << " " << t.byForm[f];
                for (std::size_t q = 0; q < album::kRhythmMatchCount; ++q)
                    if (t.byRhythm[q]) c.out << ", rhythm " << album::rhythmMatchName(static_cast<album::RhythmMatch>(q)) << " " << t.byRhythm[q];
                c.out << "\n";
            }
        }
        for (const auto& cv : m.curves) {
            const int digits = cv.id == "tempo" ? 0 : (cv.id == "density" ? 2 : 3);
            c.out << cv.id << " (" << cv.units << "):";
            for (const auto& v : cv.values) c.out << " " << num(v, digits);
            c.out << " | " << (cv.directions.empty() ? "-" : cv.directions) << ", range " << num(cv.range, digits) << ", "
                  << cv.directionChanges << " direction change(s)\n";
        }
        return kExitOk;
    }
    // MG-4798: the check counts the order only under a chosen profile; the export keeps its report
    const album::ArcReport report = verb == "check" ? album::checkArcForPerson(al, readings.value()) : album::checkArc(al, readings.value());
    if (verb == "check") {
        std::optional<album::MotifRule> motifs;  // MG-2599: --motifs adds the album motif rule; without it nothing changes
        if (a.has("motifs")) {
            auto inputs = albums.exportInputs(al);
            if (!inputs.ok()) return refuse(c, inputs.error());
            std::vector<const Composition*> scores;
            for (const auto& in : inputs.value()) scores.push_back(in.score ? &*in.score : nullptr);
            auto metrics = album::measureAlbum(al, readings.value(), scores);
            if (!metrics.ok()) return refuse(c, metrics.error());
            motifs = album::checkMotifRule(metrics.value());
        }
        if (c.json) {
            Json j = Json::object();
            j["ok"] = true;
            j["revision"] = albumRevisionJson(*current);
            j["arc"] = album::arcReportToJson(report);
            if (motifs) j["motif_rule"] = album::motifRuleToJson(*motifs);
            c.out << j.dump(1) << "\n";
        } else {
            printArc(c.out, report);
            if (motifs) {
                c.out << "album motif rule: " << motifs->outcome << " (" << motifs->motifs << " motif(s) in the bible)\n";
                for (const auto& t : motifs->tracks) {
                    c.out << "  " << t.track << ": " << t.outcome;
                    for (const auto& n : t.motifs) c.out << " " << n;
                    c.out << "\n";
                }
            }
        }
        return kExitOk;
    }
    // export
    auto inputs = albums.exportInputs(al);
    if (!inputs.ok()) return refuse(c, inputs.error());
    auto bundle = album::exportBundle(al, current->token(), inputs.value(), report);
    if (!bundle.ok()) return refuse(c, bundle.error());
    const fs::path target = albumTarget(a.get("out"));  // MG-4721: normalized and checked above
    // Write a temporary sibling folder, then move it into place: the target never holds a partial album. MG-4721: only
    // folders this run created under fresh names (<T>.mgtmp-<16 hex>, <T>.mgold-<16 hex>) are ever removed; a folder that
    // existed before the run (an older .mgold or .mgtmpN included) is never removed or renamed, and the old target is put
    // back when the new album cannot be moved into place.
    std::error_code ec;
    const auto sibling = [&](const char* tag) { return target.parent_path() / pathFromUtf8(pathToUtf8(target.filename()) + tag + randomHex16()); };
    fs::path tmp;
    for (int i = 0; i < 8 && tmp.empty(); ++i) {
        const fs::path name = sibling(".mgtmp-");
        if (fs::create_directory(name, ec)) tmp = name;  // false without an error: the name is taken, try another
        else if (ec) return refuse(c, {"ws.cli.io", "cannot create a temporary export folder: " + ec.message()}, kExitIo);
    }
    if (tmp.empty())  // owner wording (MG-4721)
        return refuse(c, {"ws.cli.io", "no free name for a temporary export folder next to the target; nothing was changed"}, kExitIo);
    for (const auto& f : bundle.value()) {
        if (auto s = writeTextAtomic(pathToUtf8(tmp / pathFromUtf8(f.name)), f.bytes, false); !s.ok()) {
            removeTree(tmp);
            return refuse(c, {"ws.cli.io", s.error().message + "; nothing was exported"}, kExitIo);
        }
    }
    testPause("MG_TEST_ALBUM_EXPORT_GATE");
    fs::path old;
    if (fs::exists(target, ec) && !a.has("overwrite")) {  // MG-4721 FR-014: it appeared after the first check
        removeTree(tmp);
        return refuse(c, {"ws.cli.exists", "the target folder already exists and was not changed; pass --overwrite to replace it"});
    }
    const platform::PersonFileWait renamesWait;  // MG-4859 FR-004
    if (fs::exists(target, ec)) {
        if (const std::string why = notAnUnchangedExport(target); !why.empty()) {  // FR-013 again, just before T is set aside
            removeTree(tmp);
            return refuse(c, {"ws.cli.exists", why});
        }
        for (int i = 0; i < 8 && old.empty(); ++i) {
            const fs::path name = sibling(".mgold-");
            std::error_code probe;
            if (fs::symlink_status(name, probe).type() == fs::file_type::not_found) old = name;
        }
        if (old.empty()) {
            removeTree(tmp);
            return refuse(c, {"ws.cli.io", "cannot replace the existing folder: no free name to set it aside; nothing was changed"}, kExitIo);
        }
        if (isLinkOrJunction(target)) {  // MG-4721 FR-012 again, right before the rename (outside reading finding 2; owner wording)
            removeTree(tmp);
            return refuse(c, {"ws.cli.exists", "the target is a link; an export never replaces a link or the folder it points to, so choose a "
                                               "real folder or a new name. Nothing was changed"});
        }
        if (const auto moved = platform::renameFolder(target, old); !moved.ok()) {
            removeTree(tmp);
            return refuse(c, {"ws.cli.io", "cannot replace the existing folder: " + moved.error().message + "; nothing was changed"}, kExitIo);
        }
    }
    if (!old.empty()) testPause("MG_TEST_ALBUM_EXPORT_MOVE_GATE");  // MG-4458 FR-005: between the two moves
    if (!platform::renameFolder(tmp, target).ok()) {
        if (!old.empty()) {
            if (!platform::renameFolder(old, target).ok())  // owner wording (MG-4721): nothing is removed, both folders are named
                return refuse(c, {"ws.cli.io", "cannot move the export into place, and the old folder could not be put back: it is now '" +
                                                   pathToUtf8(old) + "' and the new album is in '" + pathToUtf8(tmp) + "'; nothing was deleted"},
                              kExitIo);
        }
        removeTree(tmp);
        return refuse(c, {"ws.cli.io", "cannot move the export into place; nothing was changed"}, kExitIo);
    }
    std::string oldKept;  // MG-4721 FR-005: a set-aside copy that could not be removed is named, never hidden
    std::vector<std::string> oldRemoved;
    if (!old.empty()) {
        testPause("MG_TEST_ALBUM_EXPORT_REMOVE_GATE");
        // FR-003 re-check (both ways, folder identity); S1: the FR-013 check once more on the set-aside copy itself (a file
        // added or changed after the second check keeps it whole); then FR-015: all or nothing through the platform seam.
        if (!mg::holdsByIdentity(old, pathFromUtf8(dir)) && notAnUnchangedExport(old).empty())
            oldRemoved = mg::platform::removeFolderWhole(old).removed;
        std::error_code probe;
        if (fs::symlink_status(old, probe).type() != fs::file_type::not_found) oldKept = pathToUtf8(old);
    }
    if (!oldKept.empty() && oldRemoved.empty())  // owner wording (MG-4721)
        c.err << "warning: the album is exported; the old folder could not be removed and is kept as '" << oldKept << "'\n";
    else if (!oldKept.empty()) {  // owner wording (MG-4721 J4721d): a part-removed copy is never called simply kept
        std::size_t keptCount = 0;
        std::error_code lec;
        for (fs::directory_iterator it(pathFromUtf8(oldKept), lec); !lec && it != fs::directory_iterator(); it.increment(lec)) ++keptCount;
        std::string names;
        for (std::size_t i = 0; i < oldRemoved.size() && i < 3; ++i) names += (i ? ", '" : "'") + oldRemoved[i] + "'";
        if (oldRemoved.size() > 3) names += " and " + std::to_string(oldRemoved.size() - 3) + " more";
        c.err << "warning: the album is exported; the old folder could not be removed whole and is kept as '" << oldKept << "': "
              << oldRemoved.size() << " of its files were removed (" << names << ") and " << keptCount << " are kept\n";
    }
    // MG-830: one export report block per .mid file of the album (stderr; nothing for a file without changes).
    for (const auto& f : bundle.value()) exporter::printMidiExportReport(c.err, f.name, f.midiReport);
    // MG-4292: each muted part of each track's song, in the words of `studio album export` (nothing in manifest.json).
    std::vector<std::string> muted;
    for (std::size_t i = 0; i < al.tracks.size() && i < inputs->size(); ++i)
        if (inputs.value()[i].score)
            for (const auto& line : exporter::mutedPartLines(*inputs.value()[i].score, false, false)) muted.push_back(al.tracks[i].id + ": " + line);
    if (c.json) {
        Json j = Json::object();
        j["ok"] = true;
        j["files"] = static_cast<std::uint64_t>(bundle->size());
        j["revision"] = current->token();
        j["pass"] = report.pass;
        if (!oldKept.empty()) j["old_folder_kept"] = oldKept;  // MG-4721
        if (!restored.empty()) j["restored_folder"] = restored;  // MG-4458
        if (!leftovers.empty()) {                               // MG-4458
            Json left = Json::array();
            for (const auto& l : leftovers) left.push(pathToUtf8(l));
            j["leftover_folders"] = left;
        }
        if (!oldKept.empty() && !oldRemoved.empty()) {        // MG-4721 J4721d: exactly which old files are gone
            Json gone = Json::array();
            for (const auto& n : oldRemoved) gone.push(n);
            j["old_files_removed"] = gone;
        }
        if (!muted.empty()) {
            Json m = Json::array();
            for (const auto& line : muted) m.push(line);
            j["muted_parts"] = m;
        }
        c.out << j.dump(1) << "\n";
    } else {
        for (const auto& line : muted) c.out << "muted_part: " << line << "\n";
        c.out << "exported " << al.tracks.size() << " track(s) and manifest.json from album revision " << current->number << "\n";
    }
    return kExitOk;
}

// ---------------- command (shared contract) ----------------
// ---------------- compose (research mismatch item 12) ----------------
// The MG-375 full-song workflow (offline variant: deterministic engines, no provider) and its MG-374 critique/revision
// rounds as a product verb. Every stage and every kept revision round is a candidate on its own draft branch; main is
// never written: the person reviews the final draft (export --branch) and approves it in the studio.
// MG-1399: --brief takes the text itself or a .json file holding an mg.composer.brief/1 record.
Result<composer::SongBrief> briefOption(const std::string& value) {
    composer::SongBrief b;
    if (!value.ends_with(".json")) {
        b.prompt = value;
        composer::markNewBrief(b);  // MG-3948: a typed text is a new request, read with the newest reading
        return b;
    }
    auto text = readText(value, composer::kMaxPromptBytes * 2);
    if (!text.ok()) return text.error();
    return composer::parseBrief(text.value());
}

// MG-3019: one line per stage event, e.g. "[4/5] orchestration: partly deferred, 12 of 60 parts, 48 deferred, 1.4 s".
std::string progressLine(const orch::StageProgress& p) {
    char seconds[32];
    std::snprintf(seconds, sizeof seconds, "%.1f s", p.seconds);
    std::string line = "[" + std::to_string(p.index) + "/" + std::to_string(p.count) + "] " + p.name + ": " + p.state + ", " +
                       std::to_string(p.written) + " of " + std::to_string(p.planned) + (p.name == "review" ? " rounds" : " parts");
    if (p.deferred > 0) line += ", " + std::to_string(p.deferred) + " deferred";
    if (p.notAccepted > 0) line += ", " + std::to_string(p.notAccepted) + " not accepted";
    return line + ", " + seconds;
}

Json progressJson(const std::vector<orch::StageProgress>& stages) {
    Json out = Json::array();
    for (const auto& p : stages) {
        Json j = Json::object();
        j["stage"] = p.name;
        j["index"] = p.index;
        j["of"] = p.count;
        j["state"] = p.state;
        j["planned"] = static_cast<std::int64_t>(p.planned);
        j["written"] = static_cast<std::int64_t>(p.written);
        j["deferred"] = static_cast<std::int64_t>(p.deferred);
        j["not_accepted"] = static_cast<std::int64_t>(p.notAccepted);
        j["seconds"] = p.seconds;
        out.push(std::move(j));
    }
    return out;
}

int cmdCompose(Ctx& c, const Args& a) {
    if (a.positional.size() != 1) return usage(c.err);
    orch::FullSongOptions o;
    o.variant = orch::WorkflowVariant::Offline;  // no provider: the product route is offline only
    o.workers = 1;
    o.salvageOnStageFailure = true;  // MG-1457: a stage that fails doesn't hide the drafts already written
    if (a.has("time-limit")) {  // MG-1631: whole seconds 1..604800, checked before anything is opened
        const std::string t = a.get("time-limit");
        const bool digits = !t.empty() && t.size() <= 6 && std::all_of(t.begin(), t.end(), [](char ch) { return ch >= '0' && ch <= '9'; });
        const long seconds = digits ? std::stol(t) : 0;
        if (seconds < 1 || seconds > 604800)
            return refuse(c, {"ws.cli.usage", "--time-limit takes whole seconds from 1 to 604800; nothing was written"}, kExitUsage);
        o.budget.maxWallMs = static_cast<std::int64_t>(seconds) * 1000;
    }
    // MG-4870: every number is read whole before the brief, the song or any file is opened.
    std::optional<std::uint64_t> seed;
    std::optional<double> tempo;
    if (a.has("seed")) {
        const auto n = wholeOption(a, "seed");
        if (!n.ok()) return refuse(c, n.error(), kExitUsage);
        seed = n.value();
    }
    if (a.has("tempo")) {
        const auto t = readNumber("--tempo", a.get("tempo"));
        if (!t.ok()) return refuse(c, {"ws.cli.usage", t.error().message}, kExitUsage);
        if (!(t.value() >= 40 && t.value() <= 200)) return refuse(c, {"ws.cli.usage", "--tempo must lie in 40..200 BPM (got '" + a.get("tempo") + "')"}, kExitUsage);  // the composer's limits
        tempo = t.value();
    }
    if (a.has("rounds")) {
        const auto n = wholeOption(a, "rounds", 0, static_cast<std::uint64_t>(orch::kMaxWorkflowCritiqueRounds));
        if (!n.ok()) return refuse(c, n.error(), kExitUsage);
        o.critiqueRounds = static_cast<int>(n.value());
    }
    gen::ComposeRequest req = orch::referenceStudyRequest();
    const bool custom = a.has("preset") || a.has("seed") || a.has("tempo") || a.has("key") || a.has("form") || a.has("title") || a.has("brief");
    // MG-1399: a song written from a brief has its own title; only the reference study itself keeps the reference title.
    std::string title = req.title, tempoNote;
    std::vector<std::string> unusedWords;  // MG-3110: words of the brief without effect on the song
    std::string readingNote;               // MG-3948 FR-007: an unmarked brief file whose readings differ
    std::string lengthNote;                // MG-4136: bar counts of the text not read as the song's length
    std::vector<std::string> requestNotes;  // MG-4134: the brief's refusals and corrections
    if (a.has("preset") && !gen::findPreset(a.get("preset")))
        return refuse(c, {"ws.cli.usage", "unknown preset '" + a.get("preset") + "' (see: midigenesis presets)"}, kExitUsage);
    if (a.has("brief")) {
        auto brief = briefOption(a.get("brief"));
        if (!brief.ok()) return refuse(c, brief.error(), kExitUsage);
        // --preset and --tempo win over the brief, but keep what else it states; the tempo also sets how many bars its length takes.
        if (tempo) brief.value().tempo = *tempo;
        auto request = composer::requestFromBrief(brief.value(), req.seed, a.has("preset") ? a.get("preset") : std::string(), &tempoNote);
        if (!request.ok()) return refuse(c, request.error(), kExitUsage);
        req = std::move(request).take();
        title = req.title;
        unusedWords = composer::unusedBriefWords(brief.value(), a.has("preset") ? a.get("preset") : std::string());
        readingNote = composer::readingNote(brief.value());
        lengthNote = composer::lengthNote(brief.value());  // MG-4136: the default length is said
        requestNotes = composer::requestNotes(brief.value());
    } else if (custom) {
        if (auto p = gen::findPreset(a.has("preset") ? a.get("preset") : req.preset); p.ok()) title = p.value().name + " song";
    }
    if (a.has("preset") && !a.has("brief")) {
        req.preset = a.get("preset");
        req.roles.clear();
        req.strategyOverride.clear();
        req.tempo.reset();
        req.key.reset();
        if (auto gp = gen::findGenreProfile(req.preset)) {
            const auto pr = gen::profileRequest(gp.value(), req.seed);
            req.meterNumerator = pr.meterNumerator;
            req.meterDenominator = pr.meterDenominator;
        } else {
            req.meterNumerator = 4;
            req.meterDenominator = 4;
        }
    }
    if (seed) req.seed = *seed;
    if (tempo) req.tempo = *tempo;
    if (a.has("key")) {
        const std::string k = a.get("key");
        const auto colon = k.find(':');
        auto tonic = theory::pitchClassFromName(k.substr(0, colon));
        if (!tonic.ok()) return refuse(c, {"ws.cli.usage", "--key must be NOTE[:scale], e.g. D:minor"}, kExitUsage);
        req.key = KeySignature{tonic.value(), colon == std::string::npos ? "major" : k.substr(colon + 1)};
    }
    if (a.has("form")) {
        req.form = a.get("form");
        req.sections.clear();
    }
    req.title = a.has("title") ? a.get("title") : title;
    if (custom) o.request = req;
    const std::string dir = a.positional[0];
    auto opened = openExistingForWrite(dir, c.err);
    if (!opened.ok()) return refuse(c, opened.error());
    auto g = guardedStore(*opened->store, dir, a);
    if (!g.ok()) return refuse(c, g.error(), kExitUsage);
    auto guard = std::move(g).take();
    if (auto refusal = guardRecheck(*guard, *opened->store); !refusal.ok()) return refuse(c, refusal.error());
    auto svc = WorkspaceService::open(*guard);
    if (!svc.ok()) return refuse(c, svc.error());
    auto mainBefore = svc->snapshot("main");
    if (!mainBefore.ok()) return refuse(c, mainBefore.error());
    std::vector<orch::StageProgress> progress;  // MG-3019: the last state of each stage
    if (a.has("progress"))
        o.onStage = [&c, &progress](const orch::StageProgress& p) {
            c.err << progressLine(p) << std::endl;  // flushed: the person reads it while the compose runs
            if (progress.empty() || progress.back().index != p.index) progress.push_back(p);
            else progress.back() = p;
        };
    std::atomic<bool> stop{false};  // MG-3028: Ctrl+C starts no further part
    const platform::StopKey key{stop, "Stopping: no further part starts. The part under way is finished; what is written stays in the drafts. Press Ctrl+C again to end at once.",
                                "Ending now. The finished parts stay in the drafts."};
    o.cancelRequested = [&stop] { return stop.load(); };
    auto r = orch::runFullSongWorkflow(svc.value(), o);
    if (!r.ok()) return refuse(c, r.error(), r.error().code.rfind("orch.fullsong.", 0) == 0 ? kExitValidation : -1);
    auto mainAfter = svc->snapshot("main");
    const bool mainUnchanged = mainAfter.ok() && mainAfter->revision.id == mainBefore->revision.id;
    const auto& rep = r.value();
    std::string review = rep.finalBranch, reviewHash = rep.finalHash;
    for (const auto& st : rep.stages)
        if (st.name == "review" && !st.draftBranch.empty()) {
            review = st.draftBranch;
            reviewHash = st.draftHash;
        }
    const bool complete = orch::songOutcome(rep) == orch::SongOutcome::Complete;  // MG-4432: a song with a hole is not done
    const bool cancelled = orch::composeCancelled(rep);  // MG-3028: maybe only the review was
    const orch::RunTimeline timeline = orch::runTimeline(rep.windows);  // MG-3034: shown only when a part was not accepted
    if (c.json) {
        Json j = Json::object();
        j["ok"] = complete && !cancelled && mainUnchanged;
        j["title"] = rep.title;
        orch::addSongOutcome(j, rep);
        orch::addComposeStop(j, rep);  // MG-3020, MG-3028
        j["report"] = rep.toJson();
        j["proposal"] = Json(JsonObject{{"branch", Json(review)}, {"hash", Json(reviewHash)}, {"composed_branch", Json(rep.finalBranch)}});
        j["main_unchanged"] = mainUnchanged;
        j["provider_calls"] = rep.calls;
        gen::addEngineSwaps(j, rep.engineSwaps);  // MG-4278
        if (!tempoNote.empty()) j["tempo_note"] = tempoNote;
        if (!readingNote.empty()) j["reading_note"] = readingNote;
        if (!lengthNote.empty()) j["length_note"] = lengthNote;
        if (!requestNotes.empty()) {
            j["request_notes"] = Json::array();
            for (const auto& n : requestNotes) j["request_notes"].push(Json(n));
        }
        if (!unusedWords.empty()) {
            j["unused_words"] = Json::array();
            for (const auto& w : unusedWords) j["unused_words"].push(Json(w));
        }
        j["next"] = "listen with: midigenesis_ws export DIR --branch " + review + " --out FILE.mid; approve the draft in the studio to make it main";
        if (a.has("progress")) j["progress"] = progressJson(progress);
        if (!timeline.entries.empty()) j["run_timeline"] = orch::runTimelineJson(timeline);  // MG-3034
        if (rep.stageFailure)  // MG-1457: as every refusal of this command; the kept drafts are in report.stage_failure
            j["error"] = Json(JsonObject{{"code", Json(rep.stageFailure->code)}, {"message", Json(rep.stageFailure->message)}});
        c.out << j.dump(1) << "\n";
    } else {
        std::vector<orch::RemainingWindow> listed;
        for (const auto* stopped : {&rep.cancelStop, &rep.timeStop}) {  // MG-1631, MG-3028: the message, then the remaining parts as their own list
            if (!*stopped) continue;
            const auto& ts = **stopped;
            listed.insert(listed.end(), ts.remaining.begin(), ts.remaining.end());
            c.out << (stopped == &rep.timeStop ? "time limit: " : "cancelled: ") << ts.message << "\n";
            std::string sections;
            for (int s : ts.completeSections) sections += (sections.empty() ? "" : ", ") + std::to_string(s + 1);
            c.out << "complete sections: " << (sections.empty() ? std::string("none") : sections);
            if (ts.lastCompleteSection) c.out << " (last complete: " << (*ts.lastCompleteSection + 1) << ")";
            c.out << "\nremaining parts (" << ts.remaining.size() << "):\n";
            for (const auto& part : ts.remaining)
                c.out << "  section " << (part.section + 1) << ", " << part.track << ", bars " << part.fromBar << "-" << part.toBar << " (" << part.stage << ")\n";
        }
        if (cancelled && !rep.cancelStop) c.out << "cancelled: " << rep.critiqueDetail << "\n";  // every part is written, only the review was cancelled
        if (rep.stageFailure) c.out << rep.stageFailure->text() << "\n";  // MG-1457
        else if (!complete && listed.empty()) c.out << orch::songOutcomeSentence(rep) << "\n";
        for (const auto& line : orch::composeDetailLines(rep, listed))  // MG-3020
            if (listed.empty() || line.rfind("section: ", 0) != 0) c.out << "  " << line << "\n";
        c.out << (complete && cancelled ? "whole song, review cancelled: \"" : complete ? "composed \"" : "NOT COMPLETE, only the written parts of \"") << rep.title << "\" offline: " << rep.tracks << " tracks, " << rep.bars << " bars, " << rep.notes << " notes in "
              << rep.stages.size() << " stages (critique stop: " << (rep.critiqueStop.empty() ? std::string("none") : rep.critiqueStop);
        if (!rep.critiqueStop.empty())  // MG-834 (RP-178 F5-09): how many rounds ran and why they stopped
            c.out << "; " << rep.roundsRun << " of " << o.critiqueRounds << " rounds ran; " << rep.critiqueDetail;
        c.out << ")\n";
        if (!tempoNote.empty()) c.out << "note: " << tempoNote << "\n";
        if (!readingNote.empty()) c.out << readingNote << "\n";
        if (!lengthNote.empty()) c.out << lengthNote << "\n";
        for (const auto& n : requestNotes) c.out << "note: " << n << "\n";
        if (!unusedWords.empty()) c.out << "note: " << composer::unusedWordsText(unusedWords) << "\n";
        c.out << gen::engineSwapLines(rep.engineSwaps);  // MG-4278
        if (!timeline.entries.empty()) c.out << orch::runTimelineLine(timeline) << "\n";  // MG-3034
        c.out << "proposal on draft branch " << review << " (" << reviewHash.substr(0, 12) << "); main "
              << (mainUnchanged ? "unchanged" : "CHANGED") << "; no provider was contacted\n"
              << "listen: midigenesis_ws export " << dir << " --branch " << review << " --out FILE.mid; approve it in the studio to make it main\n";
    }
    if (!mainUnchanged) return kExitValidation;
    if (rep.stageFailure)  // MG-1457: the exit code the failure has without its drafts
        return rep.stageFailure->code.rfind("orch.fullsong.", 0) == 0 ? kExitValidation : exitCodeFor(rep.stageFailure->code);
    if (cancelled) return kExitValidation;           // MG-3028: 5, as the second Ctrl+C
    if (rep.timeStop) return mg::exitcode::kBudget;  // MG-1631: 9 (budget) after a time stop
    return complete ? kExitOk : kExitValidation;     // MG-4432
}

// ---------------- merge / promote (MG-654, R6-025) ----------------
// The studio's "Merge from branch" (stageMerge + commitMerge) and "Promote candidate" (stagePromotion +
// commitPromotion) as scripted, explicit person actions: the target branch is always named (--into), a preview writes
// nothing, and --apply commits the staged envelope as the person on a DocumentBridge of the target against the token
// the person reviewed (--base), so the service's single compare-and-commit refuses a moved target (ws.service.stale) and
// locked material (ws.service.locked). Conflicts (locked material and plan changes included) are reported and refused.
// Contract: specs/654-mg-654-cli-and-mcp-promote-and-merge/contracts/cli-promote-merge.md.
// MG-4737: what a person should know about the song since the draft; nothing when the report has none.
void printChangedSinceDraft(std::ostream& o, const Json& r) {
    if (r.contains("changed_since_draft")) o << r["changed_since_draft"].asString() << "\n";
}

// Plain-text form of the shared action's report (merge_action.h).
void printStaged(std::ostream& o, const Json& r) {
    const Json& t = r["target"];
    o << "target " << t["branch"].asString() << " at " << t["revision"].asString() << " (token " << t["token"].asString() << ")\n"
      << "incoming " << r["incoming_revision"].asString() << ", common ancestor " << r["ancestor_revision"].asString() << "\n"
      << r["taken"].size() << " change(s) taken, " << r["conflicts"].size() << " conflict(s)\n";
    for (const auto& cf : r["conflicts"].asArray())
        o << "  conflict " << cf["kind"].asString() << " " << cf["identity"].asString() << ": " << cf["reason"].asString() << "\n";
    for (const auto& l : r["left_out"].asArray())  // MG-3563
        o << "  left out " << l["part"].asString() << ": " << l["reason"].asString() << "\n";
    for (const auto& x : r["answered"].asArray())  // MG-3564
        o << "  answered " << x.asString() << "\n";
    printChangedSinceDraft(o, r);
}

bool isRevisionToken(const std::string& t) { return RevisionToken::parse(t).ok(); }

int cmdMergeOrPromote(Ctx& c, const Args& a, bool promote) {
    const char* verb = promote ? "promote" : "merge";
    if (a.positional.size() != 1) return usage(c.err);
    if (!a.has("into") || a.get("into").empty())
        return refuse(c, {"ws.cli.usage", std::string(verb) + " needs --into BRANCH naming the target branch (never defaulted)"}, kExitUsage);
    if (promote ? (!a.has("candidate") || !a.has("hash")) : !a.has("from"))
        return refuse(c, {"ws.cli.usage", promote ? "promote needs --candidate REV and --hash HASH" : "merge needs --from SOURCE"}, kExitUsage);
    const bool apply = a.has("apply");
    if (apply && !a.has("base"))
        return refuse(c, {"ws.cli.usage", "--apply needs --base TOKEN, the target token you reviewed (from the preview); nothing was written"}, kExitUsage);
    if (apply && !isRevisionToken(a.get("base")))
        return refuse(c, {"ws.bridge.token", "--base is not a revision token; nothing was written"}, kExitUsage);
    const std::string dir = a.positional[0], into = a.get("into");

    OpenedWorkspace opened;  // declared first: the store closes before the lock is released
    std::shared_ptr<WorkspaceStore> store;
    std::unique_ptr<HealthGuardedStore> guard;
    WorkspaceStore* target = nullptr;
    if (apply) {
        auto o = openExistingForWrite(dir, c.err);
        if (!o.ok()) return refuse(c, o.error());
        opened = std::move(o).take();
        store = opened.store;
        auto g = guardedStore(*opened.store, dir, a);
        if (!g.ok()) return refuse(c, g.error(), kExitUsage);
        guard = std::move(g).take();
        if (auto refusal = guardRecheck(*guard, *opened.store); !refusal.ok()) return refuse(c, refusal.error());
        target = guard.get();
    } else {
        auto o = openReadOnly(dir);
        if (!o.ok()) return refuse(c, o.error());
        store = std::shared_ptr<WorkspaceStore>(std::move(o).take());
        target = store.get();
    }
    auto svc = WorkspaceService::open(*target);
    if (!svc.ok()) return refuse(c, svc.error());

    // MG-690: the one merge-and-promote action shared with the MCP song tools and the studio family.
    MergeActionRequest req;
    req.promote = promote;
    req.into = into;
    req.from = a.get("from");
    req.candidate = a.get("candidate");
    req.candidateHash = a.get("hash");
    req.apply = apply;
    req.baseToken = a.get("base");
    req.label = promote ? std::string("promote candidate") : "Merge from " + a.get("from");
    req.acceptSemantic = !promote && a.has("accept-semantic");  // MG-2974 fix: the explicit MG-745 approval, as `studio branch merge --accept-semantic`
    if (!promote) {  // MG-3564: the window's questions: --track, --bars, --answers
        if (!a.get("track").empty()) {
            const std::string t = a.get("track");
            if (t.size() > 18 || !std::all_of(t.begin(), t.end(), [](unsigned char ch) { return std::isdigit(ch) != 0; }) || std::stoull(t) == 0)
                return refuse(c, {"ws.cli.usage", "--track needs a track number"}, kExitUsage);
            req.track = static_cast<StableId>(std::stoull(t));
        }
        if (!a.get("bars").empty()) {
            auto bars = parseMergeBars(a.get("bars"));
            if (!bars.ok()) return refuse(c, {"ws.cli.usage", bars.error().message}, kExitUsage);
            req.bars = bars.value();
        }
        if (req.track && req.bars) return refuse(c, {"ws.cli.usage", "give --track or --bars, not both"}, kExitUsage);
        if (!a.get("answers").empty()) {
            auto answers = parseMergeAnswers(a.get("answers"));
            if (!answers.ok()) return refuse(c, {"ws.cli.usage", answers.error().message}, kExitUsage);
            req.answers = answers->named;
            req.answerRest = answers->rest;
        }
    }
    MergeActionOutcome act = runMergeAction(svc.value(), req);
    if (!act.report) return refuse(c, *act.error);  // staging failed: nothing to report
    Json report = *act.report;
    report["schema"] = Json("mg.ws.merge/1");
    if (act.error) {
        if (act.committed) return refuse(c, *act.error);  // stored, but the stored version could not be read back
        if (c.json) {
            report["ok"] = Json(false);
            Json er = Json::object();
            er["code"] = Json(act.error->code);
            er["message"] = Json(act.error->message);
            report["error"] = er;
            c.out << report.dump(1) << "\n";
            return exitCodeFor(act.error->code);
        }
        printStaged(c.out, report);
        return refuse(c, *act.error);
    }
    report["ok"] = Json(true);
    if (!apply) {
        if (c.json) c.out << report.dump(1) << "\n";
        else {
            printStaged(c.out, report);
            c.out << "preview only; nothing was written. Apply with: --base " << report["target"]["token"].asString() << " --apply\n";
        }
        return kExitOk;
    }
    if (c.json) c.out << report.dump(1) << "\n";
    else
        c.out << (promote ? "promoted candidate " : "merged ") << (promote ? report["candidate"]["revision"].asString() : a.get("from")) << " into "
              << into << " as version #" << act.committed->sequence << " " << act.committed->revision.str() << "\n";
    if (!c.json) printChangedSinceDraft(c.out, report);
    return kExitOk;
}

bool isWriteCommand(std::string_view name) {
    return name == "branch.create" || name == "change.commit" || name == "revision.restore" || name == "checkpoint.create";
}

int cmdCommand(Ctx& c, const Args& a, std::istream& in) {
    c.json = true;  // the response is always the contract document
    if (a.positional.size() != 1 || !a.has("request")) return usage(c.err);
    std::string text;
    const std::string src = a.get("request");
    if (src == "-") {
        // MG-2215: bounded in size and time; no store is opened before the request is read and checked.
        auto got = studio::readBoundedRequest(in, kMaxRequestBytes);
        if (got.outcome == studio::RequestReadOutcome::timeout)
            return refuse(c, {studio::kRequestTimeoutCode, studio::kRequestTimeoutMessage}, kExitParse);
        if (got.outcome == studio::RequestReadOutcome::oversize)
            return refuse(c, {"ws.command.size", "the request is larger than 1 MiB; nothing was executed"}, kExitParse);
        text = std::move(got.text);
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
    std::unique_ptr<HealthGuardedStore> guard;
    WorkspaceStore* target = nullptr;
    if (isWriteCommand(name)) {
        auto o = openExistingForWrite(dir, c.err);
        if (!o.ok()) return refuse(c, o.error());
        opened = std::move(o).take();
        store = opened.store;
        // MG-335: every write goes through the health guard (integrity checked at open, free space before each write).
        auto g = guardedStore(*opened.store, dir, a);
        if (!g.ok()) return refuse(c, g.error(), kExitUsage);
        guard = std::move(g).take();
        if (auto refusal = guardRecheck(*guard, *opened.store); !refusal.ok()) return refuse(c, refusal.error());
        target = guard.get();
    } else {
        auto o = openReadOnly(dir);
        if (!o.ok()) return refuse(c, o.error());
        store = std::shared_ptr<WorkspaceStore>(std::move(o).take());
        target = store.get();
    }
    auto svc = WorkspaceService::open(*target);
    if (!svc.ok()) return refuse(c, svc.error());
    // RP-179 C07-R3: a lock is cleared only with --allow-lock-override; the version records the override author of the real driver (MG-1226: person, script or agent session).
    Json response = executeCommand(svc.value(), req.value(), Actor::cli(a.has("allow-lock-override"), detectedCliDriver()));
    if (!response["ok"].asBool() && isDamageCode(response["error"]["code"].asString()))  // MG-4114: the words, as `refuse` adds them
        response["error"]["message"] =
            Json(withDamageContext(*store, response["error"]["code"].asString(), response["error"]["message"].asString()));
    c.out << response.dump(1) << "\n";
    if (response["ok"].asBool()) return kExitOk;
    return exitCodeFor(response["error"]["code"].asString());
}

}  // namespace

Status recheckForWrite(HealthGuardedStore& guard, SqliteWorkspaceStore& store) { return guardRecheck(guard, store); }

Status recheckForStudioWrite(HealthGuardedStore& guard, SqliteWorkspaceStore& store) {
    const GuardFacts g = currentVersionFacts(store);
    if (!g.problems.empty()) guard.setIntegrity(IntegrityState::Problems, g.problems);
    return guardRecheck(guard, g);
}

// MG-662: one exit-code table for midigenesis_ws and the studio family; the mapping lives in mg_studio_cli (the
// workspace codes keep the numbers they always had, except ws.schema.newer: 7 since MG-4909, 3 before).
int exitCodeFor(const std::string& code) { return studio::exitCodeFor(code); }

std::function<void(ws::SqliteOptions&)>& readOnlyOpenHookForTest() {
    static std::function<void(ws::SqliteOptions&)> hook;
    return hook;
}

namespace {
// MG-4144: asked before anything else, so help never does what the rest of the line says. True: the help was printed. An
// unknown command stays a wrong call. `studio` asks the same question for its own pages.
bool printedHelp(const std::vector<std::string>& args, std::ostream& out) {
    std::vector<std::string> names;  // the command and, for library and album, its verb
    for (const auto& w : args)
        if (w != "--help" && w != "-h" && names.size() < 2) names.push_back(w);
    names.resize(2);
    const OptionTable* table = optionTableFor(names[0], names[1]);
    std::vector<std::string> words = args;
    if (!mg::takeHelp(words, 0, [&](const std::string& option) { return table && table->valued.count(option) > 0; })) return false;
    if (names[0] == "factory") {
        (void)mg::cli::runFactoryCommand({"--help"}, out, out, factoryHostRoutes(), factoryDetacher(), factoryUsageReader());
        return true;
    }
    if (names[0] == "album") {
        albumUsage(out);
        return true;
    }
    if (!table && !names[0].empty() && names[0] != "library" && names[0] != "help" && names[0] != "--version") return false;
    usage(out);
    return true;
}
}  // namespace

int run(const std::vector<std::string>& args, std::ostream& out, std::ostream& err, std::istream& in) {
    if (args.empty()) return usage(err);
    const auto command = std::find_if(args.begin(), args.end(), [](const std::string& w) { return w != "--help" && w != "-h"; });
    if (command != args.end() && *command == "studio") return studio::run(args, studioHost(), out, err, in);  // MG-662: Qt-free command family
    if (printedHelp(args, out)) return kExitOk;
    const std::string& sub = args.front();
    if (sub == "--version") {  // MG-645: --version --json prints the shared build provenance object
        if (args.size() == 1) {
            out << "midigenesis_ws " MIDIGENESIS_VERSION " " << mg::thisBuild().commitText() << "\n";  // MG-4111
            return kExitOk;
        }
        if (args.size() == 2 && args[1] == "--json") {
            out << mg::thisBuild().versionJsonLine() << "\n";
            return kExitOk;
        }
        err << "usage: midigenesis_ws --version [--json]\n";
        return kExitUsage;
    }
    if (sub == "help") {
        usage(out);
        return kExitOk;
    }
    // MG-4108: the clearing command needs the studio route, so the host handles it before the batch runner.
    if (sub == "factory" && args.size() >= 3 && args[1] == "usage" &&
        std::find(args.begin(), args.end(), std::string("--clear-suspected")) != args.end())
        return factoryClearSuspectedStop(args, out, err);
    if (sub == "factory")  // MG-3656: the song factory batch runner (mock and Claude Code CLI routes)
        return mg::cli::runFactoryCommand(std::vector<std::string>(args.begin() + 1, args.end()), out, err, factoryHostRoutes(),
                                         factoryDetacher(), factoryUsageReader());
    Ctx c{out, err, false};
    if (sub == "library" || sub == "album") {
        try {
            return sub == "library" ? cmdLibrary(c, args) : cmdAlbum(c, args);
        } catch (const std::exception& e) {
            return refuse(c, {"ws.cli.internal", std::string("unexpected failure: ") + e.what() + "; nothing further was written"}, kExitIo);
        }
    }
    const OptionTable* table = optionTableFor(sub, {});
    if (!table) {
        err << "error: unknown command '" << sub << "'\n";
        return usage(err);
    }
    std::string error;
    bool help = false;
    const Args a = parseArgs(args, 1, *table, sub, error, help);
    c.json = a.has("json") || (!error.empty() && std::find(args.begin(), args.end(), "--json") != args.end());
    if (help) {
        usage(out);
        return kExitOk;
    }
    if (!error.empty()) return refuse(c, {"ws.cli.usage", error}, kExitUsage);
    if (!a.positional.empty()) c.dir = a.positional[0];  // MG-4114
    if (auto minFree = minFreeFrom(a); !minFree.ok()) return refuse(c, minFree.error(), kExitUsage);  // MG-4870: before a song is opened for writing
    try {
        if (sub == "info") return cmdInfo(c, a);
        if (sub == "history") return cmdHistory(c, a);
        if (sub == "candidates") return cmdCandidates(c, a);
        if (sub == "candidate") return cmdCandidate(c, a);  // MG-4145
        if (sub == "take-history") return cmdTakeHistory(c, a);
        if (sub == "validate") return cmdValidate(c, a);
        if (sub == "export") return cmdExport(c, a);
        if (sub == "create") return cmdCreate(c, a);
        if (sub == "backup") return cmdBackup(c, a);
        if (sub == "restore") return cmdRestore(c, a);
        if (sub == "check-archive") return cmdCheckArchive(c, a);
        if (sub == "command") return cmdCommand(c, a, in);
        if (sub == "import") return cmdImport(c, a);
        if (sub == "reimport") return cmdReimport(c, a);
        if (sub == "reference") return cmdReference(c, a);  // MG-1637
        if (sub == "health") return cmdHealth(c, a);
        if (sub == "compose") return cmdCompose(c, a);
        if (sub == "merge") return cmdMergeOrPromote(c, a, false);
        if (sub == "promote") return cmdMergeOrPromote(c, a, true);
    } catch (const std::exception& e) {
        return refuse(c, {"ws.cli.internal", std::string("unexpected failure: ") + e.what() + "; nothing further was written"}, kExitIo);
    }
    err << "error: unknown command '" << sub << "'\n";
    return usage(err);
}

}  // namespace mg::wscli
