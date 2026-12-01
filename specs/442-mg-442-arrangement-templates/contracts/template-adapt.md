# Contract: arrangement templates (MG-442)

`include/midigenesis/arrange/templates.h` (namespace `mg::arrange`, mg_core, no Qt):

```cpp
struct TemplateSummary { std::string id, name, family; std::vector<std::string> aliases; int meterNumerator, meterDenominator;
                         double tempo; std::size_t sectionCount; int bars; double minutes; bool historical; };
std::vector<TemplateSummary> templateSummaries();                                     // catalog order
std::vector<TemplateSummary> filterTemplates(std::string_view text, std::string_view family = {});  // case-insensitive
std::vector<std::string> templateFamilies();                                          // sorted, unique
std::string templateDetailText(const gen::ArrangementTemplate& t);                   // sections in order

struct TemplateAdaptOptions { bool applyRoles = true; };
struct SectionMapping { std::string label, type; int startBar, bars; double energy; int source /* -1 whole song */;
                        std::string sourceLabel; int sourceBars; std::string match /* type|energy|whole */;
                        int repeats, cutBars; std::vector<std::string> silentTracks; };
struct TemplateAdaptation { std::string templateId, templateName, baseFingerprint; std::vector<SectionMapping> sections;
                            int totalBars; double minutes; std::vector<std::string> notices, lockViolations;
                            Composition result; std::string text() const; std::string branchStem() const; };
// template.unknown, template.invalid, template.meter_varies
Result<TemplateAdaptation> adaptToTemplate(const Composition& song, const gen::ArrangementTemplate& t, const TemplateAdaptOptions& o = {});
Result<TemplateAdaptation> adaptToTemplate(const Composition& song, std::string_view idOrAlias, const TemplateAdaptOptions& o = {});
// template.stale_preview when songFingerprint(song) != a.baseFingerprint; template.locked when lockViolations non-empty
Status checkAdaptationStorable(const Composition& song, const TemplateAdaptation& a);
```

`include/midigenesis/arrange/template_alternative.h`:

```cpp
struct StoredAlternative { std::string branch; ws::RevisionId revision; std::string token; };
// Refusals before anything is stored: template.stale_preview (head score differs from the adapted base, or
// head.token != expectedToken), template.locked, ws.service.read_only, ws.envelope.*. Then createBranch(Alternative,
// user) at head.revision named "template/<id>-<head sequence>" (-2, -3 ... when taken) and commit(kind manual_edit,
// actor user, reason "Arrangement template <id>").
Result<StoredAlternative> saveTemplateAlternative(ws::WorkspaceService& s, const ws::Snapshot& head, std::string_view expectedToken,
                                                  const TemplateAdaptation& a);
// template.no_path, template.file_exists (path exists or names openSongPath), template.stale_preview, template.locked, io errors.
Status writeTemplateAlternativeFile(const std::string& path, const std::string& openSongPath, const Composition& song,
                                    const TemplateAdaptation& a);
```

Qt `ArrangementTemplatePanel(StudioDocument*)`: object names `templatePanel`, `templateFilter`, `templateFamily`,
`templateList`, `templateDetail`, `templateApplyRoles`, `templatePreview`, `templateCreate`, `templateStatus`.
`createAlternative(const QString& legacyPath = {})`: attached -> saveTemplateAlternative on the document's workspace
service at the bridge head; legacy -> asks for a path (or uses `legacyPath` in tests) and writes the file.
