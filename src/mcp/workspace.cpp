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

#include "midigenesis/ai/private_gate.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace fs = std::filesystem;

namespace mg::mcp {

namespace {
// MG-3757: proposals of every session song, counted with candidates against maxCandidates.
std::size_t proposalCount(const Session& s) {
    std::size_t n = 0;
    for (const auto& [id, song] : s.songs) {
        (void)id;
        n += song.proposals.size();
    }
    return n;
}

// MG-4283: names what an AI client can really do; no tool discards a proposal.
Error storageFull() {
    return Error{"mcp.workspace.too_many_candidates",
                 "storage for candidates and proposals is full; remove a candidate with candidate.discard or commit a proposal with "
                 "workspace.commit_song; a proposal cannot be discarded, it ends with the session"};
}

// MG-3953: song.propose names a discarded id as such for as long as the session remembers it.
void rememberDiscarded(Session& s, const std::string& candidateId) {
    if (s.discarded.size() >= kMaxDiscardedIds) s.discarded.erase(s.discarded.begin());
    s.discarded.push_back(candidateId);
}

// The title as part of a project name: printable ASCII only, bounded.
std::string plainTitle(const std::string& title) {
    std::string t;
    for (char ch : title)
        if (ch >= 0x20 && ch < 0x7F && t.size() < 64) t += ch;
    return t.empty() ? std::string("untitled") : t;
}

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
    w->offersSong_ = config.offersSong;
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

std::vector<std::string> WorkspaceSessions::sessionIds() const {
    std::vector<std::string> ids;
    for (const auto& entry : sessions_) ids.push_back(entry.first);
    return ids;
}

Session* WorkspaceSessions::session(const std::string& sessionId) {
    auto it = sessions_.find(sessionId);
    return it == sessions_.end() ? nullptr : &it->second;
}

namespace {
// MG-4339: the file was made from a song with private parts. A file that can't be read counts as one.
bool privateFile(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) return true;
    std::ostringstream text;
    text << in.rdbuf();
    return in.bad() || isPrivateText(text.str());
}
}  // namespace

bool WorkspaceSessions::holdsPrivateFile(const std::string& sessionId) {
    const Session* s = session(sessionId);
    if (!s) return false;
    for (const auto& [id, project] : s->open) {
        auto entry = s->projects.find(id);
        std::error_code ec;
        // A file that has gone can't have become private; what the session holds came from it before.
        if (entry != s->projects.end() && fs::exists(entry->second.file, ec) && privateFile(entry->second.file)) return true;
    }
    return false;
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
            if (privateFile(c)) continue;          // MG-4339: its name already says something about the song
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
    if (std::error_code gone; fs::exists(pe->second.file, gone) && privateFile(pe->second.file))
        return Error{ai::kPrivateRefusedCode, ai::kPrivateRefusedText};  // MG-4339
    if (s->open.size() + s->songs.size() >= limits_.maxOpenProjects) return Error{"mcp.workspace.too_many_projects", "too many open projects in this session"};
    if (auto offer = s->offered.extract(projectId); !offer.empty()) return &s->open.insert(std::move(offer)).position->second;  // MG-3953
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
    op.engineSwaps = mgl::engineSwaps(compiled);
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
    if (s->candidates.size() + proposalCount(*s) >= limits_.maxCandidates) return storageFull();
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
    c.padBassRepairs = receipt.padBassRepairs;
    c.engineSwaps = receipt.engineSwaps;
    c.record = sessionCandidateRecord(before, c.project.score, c.baseRevision, "transaction",
                                      fromCandidate.empty() ? std::string() : s->candidates.at(fromCandidate).record.id);
    auto [it, ok] = s->candidates.emplace(c.id, std::move(c));
    (void)ok;
    return &it->second;
}

Status WorkspaceSessions::discardCandidate(const std::string& sessionId, const std::string& candidateId) {
    Session* s = session(sessionId);
    if (!s) return Status::fail("mcp.workspace.unknown_session", "unknown or closed session");
    const auto it = s->candidates.find(candidateId);
    if (it == s->candidates.end()) return Status::fail("mcp.workspace.unknown_candidate", "unknown candidate id in this session");
    rememberDiscarded(*s, candidateId);
    s->candidates.erase(it);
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
    rememberDiscarded(*s, candidateId);
    s->candidates.erase(it);
    return r;
}

Result<const ProjectEntry*> WorkspaceSessions::createSessionProject(const std::string& sessionId, const std::string& title) {
    Session* s = session(sessionId);
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    if (s->open.size() + s->songs.size() >= limits_.maxOpenProjects) return Error{"mcp.workspace.too_many_projects", "too many open projects in this session"};
    ProjectEntry pe;
    do pe.id = newId("p_");
    while (s->projects.count(pe.id));
    pe.rootId = "session";
    pe.name = "session/" + plainTitle(title);
    OpenProject op;
    op.revision = mgl::revisionOf(op.project);
    const std::string id = pe.id;
    s->open.emplace(id, std::move(op));
    auto [it, ok] = s->projects.emplace(id, std::move(pe));
    (void)ok;
    return &it->second;
}

Result<const ProjectEntry*> WorkspaceSessions::offerSong(const std::string& sessionId, const std::string& token, const std::string& title,
                                                         mgl::Project project) {
    Session* s = session(sessionId);
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    for (const auto* held : {&s->offered, &s->open})
        for (const auto& [id, p] : *held)
            if (p.songToken == token) return &s->projects.at(id);
    ProjectEntry pe;
    if (!s->offered.empty()) {  // the one entry not opened yet follows the song under its id
        pe.id = s->offered.begin()->first;
    } else {
        do pe.id = newId("p_");
        while (s->projects.count(pe.id));
    }
    pe.rootId = kSongRootId;
    pe.name = "song/" + plainTitle(title);
    OpenProject op;
    op.project = std::move(project);
    op.revision = mgl::revisionOf(op.project);
    op.songToken = token;
    s->offered.insert_or_assign(pe.id, std::move(op));
    const std::string id = pe.id;
    return &s->projects.insert_or_assign(id, std::move(pe)).first->second;
}

bool WorkspaceSessions::heldByOtherSession(const std::string& sessionId, const std::string& candidateId) const {
    return std::any_of(sessions_.begin(), sessions_.end(), [&](const auto& s) { return s.first != sessionId && s.second.candidates.count(candidateId) != 0; });
}

Result<const Candidate*> WorkspaceSessions::storeCandidate(const std::string& sessionId, const std::string& projectId, mgl::Project result,
                                                           const std::string& fromCandidate, std::string origin, std::string replay) {
    Session* s = session(sessionId);
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    auto op = s->open.find(projectId);
    if (op == s->open.end()) return Error{"mcp.workspace.not_open", "open the project in this session first"};
    if (s->candidates.size() + proposalCount(*s) >= limits_.maxCandidates) return storageFull();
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

// ---------------- MG-3757: songs written by id ----------------
namespace {
ws::ProviderRef mcpProvider() { return ws::ProviderRef{"mcp-local-stdio", "host-assistant-unreported"}; }

Result<SongState> songStateOf(SessionSong& song) {
    auto head = song.service->snapshot(kSongBranch);
    if (!head.ok()) return head.error();
    SongState st;
    st.songId = song.id;
    st.title = song.title;
    st.revision = head->token.str();
    st.mgl = ws::planViewOf(head->envelope).planText;
    st.score = head->envelope.score;
    return st;
}

std::string firstError(const std::vector<mgl::Diagnostic>& ds, std::string fallback) {
    for (const auto& d : ds)
        if (d.severity == mgl::Severity::Error) return d.code;
    return fallback;
}
}  // namespace

Result<SongState> WorkspaceSessions::createSong(const std::string& sessionId, const std::string& title, const std::string& mgl, bool guardPadBass) {
    Session* s = session(sessionId);
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    if (title.empty() || title.size() > kMaxSongTitleBytes ||
        std::any_of(title.begin(), title.end(), [](char ch) { return static_cast<unsigned char>(ch) < 0x20 || ch == 0x7F; }))
        return Error{"mcp.workspace.bad_title", "the title must be 1..200 bytes without control characters"};
    if (s->open.size() + s->songs.size() >= limits_.maxOpenProjects)
        return Error{"mcp.workspace.too_many_projects", "too many open projects and songs in this session"};
    if (mgl.size() > limits_.maxProjectBytes) return Error{"mcp.workspace.too_large", "the plan exceeds 1 MiB"};
    auto parsed = mgl::parseAny(mgl);
    if (!parsed.ok()) return Error{"mcp.workspace.invalid_plan", "the plan is not valid MGL (" + firstError(parsed.diagnostics, "parse error") + ")"};
    mgl::CompileOptions co;
    co.guardPadBass = guardPadBass;  // MG-1544
    co.limits.maxNotes = limits_.maxCompiledNotes;
    auto compiled = mgl::compile(*parsed.document, co);
    if (!compiled.ok()) return Error{"mcp.workspace.invalid_plan", "the plan does not compile (" + firstError(compiled.diagnostics, "compile error") + ")"};
    SessionSong song;
    do song.id = newId("g_");
    while (s->songs.count(song.id));
    song.title = title;
    song.store = std::make_unique<ws::MemoryWorkspaceStore>();
    auto created = ws::WorkspaceService::create(*song.store, title);
    if (!created.ok()) return created.error();
    song.service = std::make_unique<ws::WorkspaceService>(std::move(created.value()));
    const ws::Actor agent = ws::hostActor(ws::Host::Mcp);
    if (auto b = song.service->createBranch(kSongBranch, ws::BranchKind::Draft, "main", agent); !b.ok()) return b.error();
    auto head = song.service->snapshot(kSongBranch);
    if (!head.ok()) return head.error();
    auto env = ws::compiledEnvelope(head->envelope, *parsed.document, std::move(*compiled.composition));
    if (!env.ok()) return env.error();
    ws::ChangeRequest req;
    req.branch = kSongBranch;
    req.baseToken = head->token.str();
    req.proposed = std::move(env.value());
    req.kind = ws::ChangeKind::AgentPatch;
    req.reason = "MCP workspace.create_song";
    req.provider = mcpProvider();
    if (auto committed = song.service->commit(req, agent); !committed.ok()) return committed.error();
    const std::string id = song.id;
    auto [it, ok] = s->songs.emplace(id, std::move(song));
    (void)ok;
    auto state = songStateOf(it->second);
    if (state.ok()) state.value().engineSwaps = mgl::engineSwaps(compiled);
    return state;
}

Result<SongState> WorkspaceSessions::openSong(const std::string& sessionId, const std::string& songId) {
    Session* s = session(sessionId);
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    auto it = s->songs.find(songId);
    if (it == s->songs.end()) return Error{"mcp.workspace.unknown_song", "unknown song id in this session"};
    return songStateOf(it->second);
}

Result<const SongProposal*> WorkspaceSessions::reviseSong(const std::string& sessionId, const std::string& songId,
                                                          const std::string& baseRevision, const mgl::Transaction& tx) {
    Session* s = session(sessionId);
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    auto it = s->songs.find(songId);
    if (it == s->songs.end()) return Error{"mcp.workspace.unknown_song", "unknown song id in this session"};
    if (s->candidates.size() + proposalCount(*s) >= limits_.maxCandidates)
        return storageFull();
    SessionSong& song = it->second;
    auto head = song.service->snapshot(kSongBranch);
    if (!head.ok()) return head.error();
    if (head->token.str() != baseRevision)
        return Error{"ws.service.stale", "the song changed since " + baseRevision + "; read it again and revise " + head->token.str()};
    if (!head->envelope.plan) return Error{"mcp.workspace.invalid_plan", "the song has no plan to revise"};
    mgl::Project work{*head->envelope.plan, head->envelope.score};
    const mgl::Project before = work;
    mgl::Transaction t = tx;
    t.baseRevision = mgl::revisionOf(work);  // the song revision above is the staleness check
    auto receipt = mgl::applyTransaction(work, t);
    if (!receipt.ok) {
        std::string msg = "transaction refused";
        for (const auto& d : receipt.diagnostics)
            if (d.severity == mgl::Severity::Error) { msg = d.code + ": " + d.message; break; }
        return Error{"mcp.workspace.transaction_refused", msg};
    }
    if (const auto st = orch::checkLocksBeforeSaving(before.score, work.score); !st.ok())
        return Error{"mcp.workspace.transaction_refused", st.error().code + ": " + st.error().message};
    auto env = ws::compiledEnvelope(head->envelope, work.plan, work.score);
    if (!env.ok()) return env.error();
    ws::ChangeRequest req;
    req.branch = kSongBranch;
    req.baseToken = baseRevision;
    req.proposed = env.value();
    req.kind = ws::ChangeKind::AgentPatch;
    req.reason = "MCP workspace.revise_song";
    req.provider = mcpProvider();
    if (auto staged = song.service->stage(req, ws::hostActor(ws::Host::Mcp)); !staged.ok()) return staged.error();
    SongProposal p;
    do p.id = newId("q_");
    while (song.proposals.count(p.id));
    p.baseToken = baseRevision;
    p.envelope = std::move(env.value());
    p.transactionJson = mgl::transactionToJson(tx).dump();
    p.diff = receipt.diff;
    p.engineSwaps = receipt.engineSwaps;
    auto [pit, ok] = song.proposals.emplace(p.id, std::move(p));
    (void)ok;
    return &pit->second;
}

Result<SongState> WorkspaceSessions::commitSong(const std::string& sessionId, const std::string& songId, const std::string& proposalId,
                                                const std::string& baseRevision) {
    Session* s = session(sessionId);
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    auto it = s->songs.find(songId);
    if (it == s->songs.end()) return Error{"mcp.workspace.unknown_song", "unknown song id in this session"};
    if (s->restriction)
        return Error{"mcp.workspace.propose_only", "this session is restricted to a role: it may propose changes but not commit them"};
    SessionSong& song = it->second;
    auto p = song.proposals.find(proposalId);
    if (p == song.proposals.end()) return Error{"mcp.workspace.unknown_proposal", "unknown proposal id for this song"};
    // MG-4670: a proposal prepared on an older version would replace the head with a song made before the head's
    // changes. Refuse it whatever token the caller names; nothing is written and the proposal is kept.
    {
        auto head = song.service->snapshot(kSongBranch);
        if (!head.ok()) return head.error();
        const std::string headToken = head.value().token.str();
        if (p->second.baseToken != headToken)
            // Owner wording (MG-4670 FR-002, draft).
            return Error{"ws.service.stale", "The song has changed since this change was prepared. Storing it would undo the newer changes, so nothing was "
                                             "stored. Read the song again and make the change on the current version (workspace.open_song, then "
                                             "workspace.revise_song). Change " + proposalId + ", made on " + p->second.baseToken + "; the song is at " + headToken + "."};
    }
    ws::ChangeRequest req;
    req.branch = kSongBranch;
    req.baseToken = baseRevision;
    req.proposed = p->second.envelope;
    req.kind = ws::ChangeKind::AgentPatch;
    req.reason = "MCP workspace.commit_song";
    req.provider = mcpProvider();
    if (auto committed = song.service->commit(req, ws::hostActor(ws::Host::Mcp)); !committed.ok()) return committed.error();
    auto swaps = std::move(p->second.engineSwaps);
    song.proposals.erase(p);
    auto state = songStateOf(song);
    if (state.ok()) state.value().engineSwaps = std::move(swaps);
    return state;
}

}  // namespace mg::mcp
