# Contract: arrangement template API (`midigenesis/generators/arrangement_templates.h`, Qt-free)

```cpp
namespace mg::gen {
struct TemplateSection { std::string label, type; int bars; double energy; std::vector<TrackRole> roles; };
struct ArrangementTemplate {
    std::string id, name, family;
    std::vector<std::string> aliases;
    int meterNumerator = 4, meterDenominator = 4;
    double tempo = 120;                     // nominal quarter-note BPM
    double minMinutes = 0, maxMinutes = 0;  // declared window (0/0 for historical: not declared)
    std::vector<TemplateSection> sections;
    std::string description, sources;
    bool historical = false;
};
const std::vector<ArrangementTemplate>& arrangementTemplates();             // 8 historical then >= 100 new
Status validateArrangementCatalog();                                        // gen.bad_template on any violation
Status validateArrangementTemplate(const ArrangementTemplate& t);           // per-template rules (T019)
Result<ArrangementTemplate> findArrangementTemplate(const std::string& nameOrAlias);  // gen.unknown_form
Result<std::vector<TemplateSection>> parseTemplateSections(const std::string& spec);  // gen.bad_template
std::vector<FormSection> templateFormSections(const ArrangementTemplate& t);
double templateBeats(const ArrangementTemplate& t);                         // quarter-note beats
double templateMinutes(const ArrangementTemplate& t, double tempo);
double templateDistance(const ArrangementTemplate& a, const ArrangementTemplate& b);
bool templateSectionHasRole(const TemplateSection& s, TrackRole r);         // empty roles = all
}
```

Song engine: `ComposeRequest::form` (and preset forms) accept a new template id or alias; its explicit energies
are used and tracks are silent in sections whose role list excludes their role. Historical names keep MG-060
behaviour.
