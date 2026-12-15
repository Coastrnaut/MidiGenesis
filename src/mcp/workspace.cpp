// MG-185 MCP workspace sessions (see header).
#include "midigenesis/mcp/workspace.h"

#include <algorithm>
#include <cstdio>
#include <cwctype>
#include <fstream>
#include <random>
#include <set>
#include <sstream>
#include <system_error>

#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/lock_check.h"

namespace fs = std::filesystem;

namespace mg::mcp {

namespace {

// Component-wise "child is inside (or equal to) parent", case-insensitive on Windows.
bool within(const fs::path& parent, const fs::path& child) {
    auto p = parent.begin(), c = child.begin();
    for (; p != parent.end(); ++p, ++c) {
        if (c == child.end()) return false;
        if (p->empty()) continue;
#ifdef _WIN32
        std::wstring a = p->wstring(), b = c->wstring();
        std::transform(a.begin(), a.end(), a.begin(), ::towlower);
        std::transform(b.begin(), b.end(), b.begin(), ::towlower);
        if (a != b) return false;
#else
        if (*p != *c) return false;
#endif
    }
    return true;
}

bool isUnc(const fs::path& p) {
    const std::wstring s = p.wstring();
    return s.size() >= 2 && (s[0] == L'\\' || s[0] == L'/') && (s[1] == L'\\' || s[1] == L'/');
}

std::string displayName(const fs::path& root, const fs::path& file) {
    std::error_code ec;
    fs::path rel = fs::relative(file, root, ec);
    const auto u8 = (ec || rel.empty() ? file.filename() : rel).generic_u8string();
    return std::string(u8.begin(), u8.end());
}

}  // namespace

Result<std::unique_ptr<WorkspaceSessions>> WorkspaceSessions::create(const WorkspaceConfig& config) {
    std::unique_ptr<WorkspaceSessions> w(new WorkspaceSessions());
    w->limits_ = config.limits;
    for (const auto& r : config.roots) {
        std::error_code ec;
        if (r.empty() || !r.is_absolute()) return Error{"mcp.workspace.bad_root", "workspace roots must be absolute paths"};
        if (isUnc(r)) return Error{"mcp.workspace.bad_root", "network (UNC) roots are not allowed"};
        fs::path c = fs::canonical(r, ec);
        if (ec || !fs::is_directory(c, ec)) return Error{"mcp.workspace.bad_root", "workspace root does not exist or is not a directory"};
        if (isUnc(c)) return Error{"mcp.workspace.bad_root", "network (UNC) roots are not allowed"};
        if (c == c.root_path()) return Error{"mcp.workspace.bad_root", "a whole drive cannot be a workspace root"};
        bool dup = false;
        for (const auto& existing : w->roots_) dup = dup || (within(existing, c) && within(c, existing));
        if (!dup) w->roots_.push_back(c);
    }
    return Result<std::unique_ptr<WorkspaceSessions>>(std::move(w));
}

std::string WorkspaceSessions::newId(const char* prefix) {
    static thread_local std::random_device rd;  // MSVC: rand_s, a cryptographically secure source
    std::string id = prefix;
    char hex[9];
    for (int i = 0; i < 4; ++i) {
        std::snprintf(hex, sizeof hex, "%08x", static_cast<unsigned>(rd()));
        id += hex;
    }
    return id;
}

bool WorkspaceSessions::insideRoots(const fs::path& file) const {
    std::error_code ec;
    fs::path c = fs::canonical(file, ec);
    if (ec) return false;
    for (const auto& r : roots_)
        if (within(r, c)) return true;
    return false;
}

Result<std::string> WorkspaceSessions::openSession() {
    if (sessions_.size() >= limits_.maxSessions) return Error{"mcp.workspace.too_many_sessions", "too many open sessions; close one first"};
    std::string id;
    do id = newId("s_");
    while (sessions_.count(id));
    Session s;
    s.id = id;
    sessions_.emplace(id, std::move(s));
    return id;
}

Status WorkspaceSessions::closeSession(const std::string& sessionId) {
    if (!sessions_.erase(sessionId)) return Status::fail("mcp.workspace.unknown_session", "unknown or closed session");
    return okStatus();
}

Session* WorkspaceSessions::session(const std::string& sessionId) {
    auto it = sessions_.find(sessionId);
    return it == sessions_.end() ? nullptr : &it->second;
}

Result<std::vector<const ProjectEntry*>> WorkspaceSessions::listProjects(const std::string& sessionId) {
    Session* s = session(sessionId);
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    std::map<fs::path, std::string> byFile;
    for (const auto& [id, e] : s->projects) byFile[e.file] = id;
    std::vector<const ProjectEntry*> out;
    for (std::size_t ri = 0; ri < roots_.size(); ++ri) {
        const fs::path& root = roots_[ri];
        std::error_code ec;
        fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
        for (; !ec && it != end; it.increment(ec)) {
            if (it.depth() >= limits_.maxDepth) it.disable_recursion_pending();
            std::error_code e2;
            const auto st = it->symlink_status(e2);
            if (e2 || fs::is_symlink(st)) {
                if (fs::is_directory(it->status(e2))) it.disable_recursion_pending();
                continue;  // links are never followed or listed
            }
            if (!fs::is_regular_file(st) || it->path().extension() != ".mgl") continue;
            fs::path c = fs::canonical(it->path(), e2);
            if (e2 || !within(root, c)) continue;  // junction or other escape
            auto known = byFile.find(c);
            std::string id;
            if (known != byFile.end()) {
                id = known->second;
            } else {
                if (s->projects.size() >= limits_.maxListedProjects) break;
                do id = newId("p_");
                while (s->projects.count(id));
                ProjectEntry pe;
                pe.id = id;
                pe.rootId = "r" + std::to_string(ri + 1);
                pe.name = displayName(root, c);
                pe.file = c;
                s->projects.emplace(id, std::move(pe));
                byFile[c] = id;
            }
            out.push_back(&s->projects.at(id));
            if (out.size() >= limits_.maxListedProjects) break;
        }
    }
    std::sort(out.begin(), out.end(), [](const ProjectEntry* a, const ProjectEntry* b) {
        return a->rootId != b->rootId ? a->rootId < b->rootId : a->name < b->name;
    });
    return out;
}

Result<const OpenProject*> WorkspaceSessions::openProject(const std::string& sessionId, const std::string& projectId) {
    Session* s = session(sessionId);
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    auto pe = s->projects.find(projectId);
    if (pe == s->projects.end()) return Error{"mcp.workspace.unknown_project", "unknown project id in this session; list projects first"};
    if (auto o = s->open.find(projectId); o != s->open.end()) return &o->second;
    if (s->open.size() >= limits_.maxOpenProjects) return Error{"mcp.workspace.too_many_projects", "too many open projects in this session"};
    // Re-check containment at open time (the file may have been replaced by a link since it was listed).
    std::error_code ec;
    const auto st = fs::symlink_status(pe->second.file, ec);
    if (ec || fs::is_symlink(st) || !fs::is_regular_file(st) || !insideRoots(pe->second.file))
        return Error{"mcp.workspace.unavailable", "project is no longer available inside the workspace roots"};
    const auto size = fs::file_size(pe->second.file, ec);
    if (ec || size > limits_.maxProjectBytes) return Error{"mcp.workspace.too_large", "project file exceeds 1 MiB"};
    std::ifstream f(pe->second.file, std::ios::binary);
    if (!f) return Error{"mcp.workspace.unavailable", "project could not be read"};
    std::ostringstream ss;
    ss << f.rdbuf();
    const std::string text = ss.str();
    if (text.size() > limits_.maxProjectBytes) return Error{"mcp.workspace.too_large", "project file exceeds 1 MiB"};
    auto parsed = mgl::parseAny(text);
    if (!parsed.ok()) return Error{"mcp.workspace.invalid_plan", "project is not a valid MGL plan (" + (parsed.diagnostics.empty() ? std::string("parse error") : parsed.diagnostics.front().code) + ")"};
    mgl::CompileOptions co;
    co.limits.maxNotes = limits_.maxCompiledNotes;
    auto compiled = mgl::compile(*parsed.document, co);
    if (!compiled.ok()) {
        std::string code = "compile error";
        for (const auto& d : compiled.diagnostics)
            if (d.severity == mgl::Severity::Error) { code = d.code; break; }
        return Error{"mcp.workspace.invalid_plan", "project does not compile (" + code + ")"};
    }
    OpenProject op;
    op.project.plan = std::move(*parsed.document);
    op.project.score = std::move(*compiled.composition);
    op.revision = mgl::revisionOf(op.project);
    auto [it, ok] = s->open.emplace(projectId, std::move(op));
    (void)ok;
    return &it->second;
}

edit::CandidateRecord sessionCandidateRecord(const Composition& before, const Composition& after, const std::string& baseRevision,
                                             const std::string& tool, const std::string& parentRecordId) {
    edit::CandidateRecord r;
    if (!parentRecordId.empty()) r.details.parentIds = {parentRecordId};
    r.details.tool = tool;
    r.baseToken = baseRevision;
    r.baseHash = edit::canonicalEventHash(before);
    r.resultHash = edit::canonicalEventHash(after);
    std::set<StableId> tracks;
    for (const auto& t : before.tracks) tracks.insert(t.id);
    for (const auto& t : after.tracks) tracks.insert(t.id);
    r.scope.tracks.assign(tracks.begin(), tracks.end());
    r.scope.begin = 0;
    r.scope.end = std::max(before.endTick(), after.endTick()) + 1;
    std::set<StableId> added, removed;
    auto find = [](const Composition& c, StableId id) -> const Track* {
        for (const auto& t : c.tracks)
            if (t.id == id) return &t;
        return nullptr;
    };
    for (StableId id : r.scope.tracks) {
        const Track* a = find(before, id);
        const Track* b = find(after, id);
        const std::vector<Note> none;
        const auto& an = a ? a->notes : none;
        const auto& bn = b ? b->notes : none;
        for (const auto& n : bn)
            if (std::find(an.begin(), an.end(), n) == an.end()) added.insert(n.id);
        for (const auto& n : an)
            if (std::find(bn.begin(), bn.end(), n) == bn.end()) removed.insert(n.id);
    }
    r.added.assign(added.begin(), added.end());
    r.removed.assign(removed.begin(), removed.end());
    r.id = edit::recordHash(r);
    return r;
}

Result<const Candidate*> WorkspaceSessions::createCandidate(const std::string& sessionId, const std::string& projectId,
                                                            const mgl::Transaction& tx, const std::string& fromCandidate) {
    Session* s = session(sessionId);
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    auto op = s->open.find(projectId);
    if (op == s->open.end()) return Error{"mcp.workspace.not_open", "open the project in this session first"};
    if (s->candidates.size() >= limits_.maxCandidates) return Error{"mcp.workspace.too_many_candidates", "candidate storage is full; discard candidates first"};
    mgl::Project work = op->second.project;
    if (!fromCandidate.empty()) {
        auto c = s->candidates.find(fromCandidate);
        if (c == s->candidates.end() || c->second.projectId != projectId)
            return Error{"mcp.workspace.unknown_candidate", "unknown candidate id for this project in this session"};
        work = c->second.project;
    }
    const Composition before = work.score;
    auto receipt = mgl::applyTransaction(work, tx);
    if (!receipt.ok) {
        std::string msg = "transaction refused";
        for (const auto& d : receipt.diagnostics)
            if (d.severity == mgl::Severity::Error) { msg = d.code + ": " + d.message; break; }
        return Error{"mcp.workspace.transaction_refused", msg};
    }
    // MG-3558: no tool stores a candidate that changes locked material.
    if (const auto st = orch::checkLocksBeforeSaving(before, work.score); !st.ok())
        return Error{"mcp.workspace.transaction_refused", st.error().code + ": " + st.error().message};
    Candidate c;
    do c.id = newId("c_");
    while (s->candidates.count(c.id));
    c.projectId = projectId;
    c.baseRevision = receipt.beforeRevision;
    c.revision = receipt.afterRevision;
    c.diff = receipt.diff;
    c.project = std::move(work);
    c.parentCandidateId = fromCandidate;
    c.transactionJson = mgl::transactionToJson(tx).dump();
    c.replay = c.transactionJson;
    c.notes = receipt.diagnostics;
    c.record = sessionCandidateRecord(before, c.project.score, c.baseRevision, "transaction",
                                      fromCandidate.empty() ? std::string() : s->candidates.at(fromCandidate).record.id);
    auto [it, ok] = s->candidates.emplace(c.id, std::move(c));
    (void)ok;
    return &it->second;
}

Status WorkspaceSessions::discardCandidate(const std::string& sessionId, const std::string& candidateId) {
    Session* s = session(sessionId);
    if (!s) return Status::fail("mcp.workspace.unknown_session", "unknown or closed session");
    if (!s->candidates.erase(candidateId)) return Status::fail("mcp.workspace.unknown_candidate", "unknown candidate id in this session");
    return okStatus();
}

Status WorkspaceSessions::restrictSession(const std::string& sessionId, const std::vector<std::string>& capabilities) {
    Session* s = session(sessionId);
    if (!s) return Status::fail("mcp.workspace.unknown_session", "unknown or closed session");
    std::set<std::string, std::less<>> r{"audit.read", "workspace.session"};
    for (const auto& c : capabilities) {
        if (std::find(capabilitySet().begin(), capabilitySet().end(), c) == capabilitySet().end())
            return Status::fail("mcp.permission.unknown_capability", "unknown capability");
        r.insert(c);
    }
    s->restriction = std::move(r);
    return okStatus();
}

Result<UndoReceipt> WorkspaceSessions::undoCandidate(const std::string& sessionId, const std::string& candidateId,
                                                     const std::string& expectedRevision) {
    Session* s = session(sessionId);
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    auto it = s->candidates.find(candidateId);
    if (it == s->candidates.end()) return Error{"mcp.workspace.unknown_candidate", "unknown candidate id in this session"};
    if (it->second.revision != expectedRevision)
        return Error{"mcp.edit.stale_revision", "the candidate's revision is not the expected revision; nothing was undone"};
    for (const auto& [id, other] : s->candidates) {
        (void)id;
        if (other.parentCandidateId == candidateId)
            return Error{"mcp.edit.has_descendants", "other candidates were derived from this candidate; undo them first"};
    }
    UndoReceipt r;
    r.parentCandidateId = it->second.parentCandidateId;
    r.restoredRevision = it->second.baseRevision;
    s->candidates.erase(it);
    return r;
}

Result<const ProjectEntry*> WorkspaceSessions::createSessionProject(const std::string& sessionId, const std::string& title) {
    Session* s = session(sessionId);
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    if (s->open.size() >= limits_.maxOpenProjects) return Error{"mcp.workspace.too_many_projects", "too many open projects in this session"};
    ProjectEntry pe;
    do pe.id = newId("p_");
    while (s->projects.count(pe.id));
    pe.rootId = "session";
    std::string t;
    for (char ch : title)  // printable ASCII only, bounded
        if (ch >= 0x20 && ch < 0x7F && t.size() < 64) t += ch;
    pe.name = "session/" + (t.empty() ? std::string("untitled") : t);
    OpenProject op;
    op.revision = mgl::revisionOf(op.project);
    const std::string id = pe.id;
    s->open.emplace(id, std::move(op));
    auto [it, ok] = s->projects.emplace(id, std::move(pe));
    (void)ok;
    return &it->second;
}

Result<const Candidate*> WorkspaceSessions::storeCandidate(const std::string& sessionId, const std::string& projectId, mgl::Project result,
                                                           const std::string& fromCandidate, std::string origin, std::string replay) {
    Session* s = session(sessionId);
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    auto op = s->open.find(projectId);
    if (op == s->open.end()) return Error{"mcp.workspace.not_open", "open the project in this session first"};
    if (s->candidates.size() >= limits_.maxCandidates) return Error{"mcp.workspace.too_many_candidates", "candidate storage is full; discard candidates first"};
    const mgl::Project* base = &op->second.project;
    std::string baseRevision = op->second.revision;
    if (!fromCandidate.empty()) {
        auto c = s->candidates.find(fromCandidate);
        if (c == s->candidates.end() || c->second.projectId != projectId)
            return Error{"mcp.workspace.unknown_candidate", "unknown candidate id for this project in this session"};
        base = &c->second.project;
        baseRevision = c->second.revision;
    }
    Candidate c;
    do c.id = newId("c_");
    while (s->candidates.count(c.id));
    c.projectId = projectId;
    c.baseRevision = baseRevision;
    c.diff = mgl::diffProjects(*base, result);
    c.revision = mgl::revisionOf(result);
    c.project = std::move(result);
    c.parentCandidateId = fromCandidate;
    c.origin = std::move(origin);
    c.replay = std::move(replay);
    c.record = sessionCandidateRecord(base->score, c.project.score, baseRevision, c.origin,
                                      fromCandidate.empty() ? std::string() : s->candidates.at(fromCandidate).record.id);
    auto [it, ok] = s->candidates.emplace(c.id, std::move(c));
    (void)ok;
    return &it->second;
}

}  // namespace mg::mcp
