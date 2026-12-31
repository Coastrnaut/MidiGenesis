// MG-442 storing a template adaptation as a draft alternative (see include/midigenesis/arrange/template_alternative.h).
// Qt-free; uses the workspace service's own transactions and saveProject for the legacy file.
#include "midigenesis/core/private_marks.h"
#include "midigenesis/arrange/template_alternative.h"

#include <filesystem>
#include <set>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/workspace/document_bridge.h"

namespace mg::arrange {

namespace {

Result<std::string> freeName(ws::WorkspaceService& service, const std::string& stem, std::uint64_t sequence) {
    auto all = service.branches();
    if (!all.ok()) return all.error();
    std::set<std::string> taken;
    for (const auto& b : all.value()) taken.insert(b.name);
    const std::string base = stem + "-" + std::to_string(sequence);
    if (!taken.count(base)) return base;
    for (int n = 2; n < 10000; ++n) {
        std::string name = base + "-" + std::to_string(n);
        if (!taken.count(name)) return name;
    }
    return Result<std::string>::fail("template.name", "too many alternatives of this template on this version");
}

}  // namespace

Result<StoredAlternative> saveTemplateAlternative(ws::WorkspaceService& service, const ws::Snapshot& head,
                                                  std::string_view expectedToken, const TemplateAdaptation& a) {
    using R = Result<StoredAlternative>;
    if (service.readOnly())
        return R::fail("ws.service.read_only", "the workspace is open read-only (another instance holds it); nothing was stored");
    if (head.token.str() != expectedToken)
        return R::fail("template.stale_preview", "the song changed since this preview was made; preview again");
    if (auto s = checkAdaptationStorable(head.envelope.score, a); !s.ok()) return s.error();
    const std::string reason = "Arrangement template " + a.templateId;
    auto env = ws::envelopeWithScore(head.envelope, a.result, reason);
    if (!env.ok()) return env.error();
    if (auto enc = ws::encodeEnvelope(env.value()); !enc.ok()) return enc.error();
    // Same rule the commit applies, checked before a branch exists so a refusal leaves nothing behind.
    if (orch::lockSummaryToJson(head.envelope.locks).dump() != orch::lockSummaryToJson(env->locks).dump() ||
        !orch::lockViolations(head.envelope.score, env->score).empty() ||
        !orch::heardOtherwiseKeys(head.envelope.score, env->score).empty())  // MG-3561
        return R::fail("template.locked", "the alternative would change locked material; unlock it first or choose another template");
    auto name = freeName(service, a.branchStem(), head.revision.sequence);
    if (!name.ok()) return name.error();
    const auto person = ws::Actor::user();
    auto branch = service.createBranch(name.value(), ws::BranchKind::Alternative, head.revision.id.str(), person);
    if (!branch.ok()) return branch.error();
    auto start = service.snapshot(branch->name);  // `head`, or a version of its own that adds private marks (MG-4303)
    if (!start.ok()) return start.error();
    ws::ChangeRequest req;
    req.branch = branch->name;
    req.baseToken = start->token.str();
    req.proposed = std::move(env).take();
    req.kind = ws::ChangeKind::ManualEdit;
    req.reason = reason;
    req.scope = "arrangement template alternative";
    auto c = service.commit(req, person);
    if (!c.ok()) return c.error();
    return StoredAlternative{branch->name, c->revision, c->token.str()};
}

Status writeTemplateAlternativeFile(const std::string& path, const std::string& openSongPath, const Composition& song,
                                    const TemplateAdaptation& a) {
    if (path.empty()) return Status::fail("template.no_path", "choose a file name for the alternative");
    std::error_code ec;
    const auto target = pathFromUtf8(path);
    const std::string there = "'" + path + "' already exists; the alternative is never written over a file";
    if (std::filesystem::exists(target, ec)) return Status::fail("template.file_exists", there);
    if (const auto why = fileClash(path, {openSongPath}, there); !why.empty()) return Status::fail("template.file_exists", why);  // MG-4870
    if (auto s = checkAdaptationStorable(song, a); !s.ok()) return s;
    if (!hasPrivateMarks(song)) return saveProject(path, a.result);
    Composition other = withoutPrivateMarks(a.result);  // MG-4340: another song, made from one with private parts
    markWholeSongPrivate(other);
    return saveProject(path, other);
}

}  // namespace mg::arrange
