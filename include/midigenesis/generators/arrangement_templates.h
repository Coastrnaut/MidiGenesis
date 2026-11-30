#pragma once
// MG-251 arrangement template catalog (Qt-free): the 8 historical MG-060 form templates followed by new templates
// with metre, nominal tempo, declared duration window, sections (bars, energy, roles) and aliases. Templates are
// generic, widely taught form conventions; none reproduces the structure of a specific song or recording.
#include <string>
#include <vector>

#include "midigenesis/generators/generators.h"

namespace mg::gen {

struct TemplateSection {
    std::string label;             // unique within the template, [a-z0-9_]+
    std::string type;              // label without trailing digits
    int bars = 0;                  // 1..2048
    double energy = 0.5;           // 0..1
    std::vector<TrackRole> roles;  // roles that play in this section; empty = all roles (historical templates)
};

struct ArrangementTemplate {
    std::string id, name, family;
    std::vector<std::string> aliases;
    int meterNumerator = 4, meterDenominator = 4;
    double tempo = 120;                     // nominal quarter-note BPM
    double minMinutes = 0, maxMinutes = 0;  // declared duration window; 0/0 = not declared (historical)
    std::vector<TemplateSection> sections;
    std::string description, sources;
    bool historical = false;
};

// Historical templates first (formTemplates() order, unchanged sections), then the new templates.
const std::vector<ArrangementTemplate>& arrangementTemplates();
// Re-validates every catalog rule (fields, names, bars, windows); gen.bad_template on the first violation.
Status validateArrangementCatalog();
// Field rules for one template (id, metre 2..15 over 4/8, tempo 40..200, 1..64 sections, bars, energy, roles,
// aliases and a 1..20-minute window containing the nominal duration for non-historical templates).
Status validateArrangementTemplate(const ArrangementTemplate& t);
// Lookup by id or alias; gen.unknown_form on a miss.
Result<ArrangementTemplate> findArrangementTemplate(const std::string& nameOrAlias);
// "label:bars:energy:ROLES,..." with role letters D B K C P S A G L W R X; gen.bad_template on malformed input.
Result<std::vector<TemplateSection>> parseTemplateSections(const std::string& spec);
std::vector<FormSection> templateFormSections(const ArrangementTemplate& t);
double templateBeats(const ArrangementTemplate& t);                   // quarter-note beats
double templateMinutes(const ArrangementTemplate& t, double tempo);  // at the given quarter-note BPM
// Structural distance in [0, 1]: mean of section-type edit distance, capped |log2| beat ratio, metre mismatch
// and doubled mean |energy difference| over 64 normalised-time samples (capped at 1).
double templateDistance(const ArrangementTemplate& a, const ArrangementTemplate& b);
bool templateSectionHasRole(const TemplateSection& s, TrackRole r);

}  // namespace mg::gen
