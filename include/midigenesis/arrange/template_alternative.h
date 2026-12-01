#pragma once
// MG-442 storing an arrangement-template adaptation as a draft alternative without overwriting anything. Qt-free, part
// of mg_core (module `arrange`). Contract: specs/442-mg-442-arrangement-templates/contracts/template-adapt.md.
//
// Workspace: one new Alternative branch "template/<id>-<head sequence>" (-2, -3, ... when taken), created by the person
// at the head the adaptation was computed against, holding one manual_edit version by the person with the adapted
// song (ws::envelopeWithScore: constraints kept, an attached plan becomes a detached reference). The main branch and
// every other branch are untouched. All refusals are checked before the branch is created, so a refusal stores nothing.
// Legacy (no workspace): a new .mgproj at a path the person chose; an existing path or the open song's own file is
// refused, so no file is ever overwritten.
#include <string>
#include <string_view>

#include "midigenesis/arrange/templates.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::arrange {

inline constexpr const char* kTemplateBranchPrefix = "template/";

struct StoredAlternative {
    std::string branch;
    ws::RevisionId revision;
    std::string token;  // revision token of the stored version
};

// Errors: ws.service.read_only, template.stale_preview (head.token != expectedToken, or the head score is not the
// adapted song), template.locked, ws.envelope.*, ws.service.*, ws.store.*.
Result<StoredAlternative> saveTemplateAlternative(ws::WorkspaceService& service, const ws::Snapshot& head,
                                                  std::string_view expectedToken, const TemplateAdaptation& a);
// Errors: template.no_path (empty), template.file_exists (the path exists or equals openSongPath),
// template.stale_preview, template.locked, plus saveProject errors.
Status writeTemplateAlternativeFile(const std::string& path, const std::string& openSongPath, const Composition& song,
                                    const TemplateAdaptation& a);

}  // namespace mg::arrange
