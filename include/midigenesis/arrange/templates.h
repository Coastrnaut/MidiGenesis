#pragma once
// MG-442 arrangement templates: browse the existing MG-251 template catalog (read only) and adapt the open song to a
// template as a draft alternative. Qt-free, part of mg_core (module `arrange`). Contract:
// specs/442-mg-442-arrangement-templates/contracts/template-adapt.md.
//
// adaptToTemplate() is a pure function of one song and one template: it re-arranges the song's own material into the
// template's sections and never generates notes. Ownership is by onset bar (as MG-437): a note, controller event or chord
// belongs to the first song section (in start-bar order) whose bars contain its start. Each template section takes its
// material from a source section (same type, cycling through the song's sections of that type; otherwise the closest
// energy target, earliest on ties; the whole song when the song has no sections), repeating the source bars from the
// target's first bar and cutting at the target's end (items crossing the end are shortened). Program changes at tick 0
// are track setup and stay at tick 0. The song's bars must all have one length (template.meter_varies).
//
// Locks fail closed with the workspace's own rule: lockViolations lists every lock the alternative would break
// (orch::lockViolations plus any change of the lock summary); a non-empty list makes the adaptation unstorable
// (template.locked). The open song is never changed; storing is template_alternative.h.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/arrangement_templates.h"

namespace mg::arrange {

struct TemplateSummary {
    std::string id, name, family;
    std::vector<std::string> aliases;
    int meterNumerator = 4, meterDenominator = 4;
    double tempo = 120;
    std::size_t sectionCount = 0;
    int bars = 0;
    double minutes = 0;  // at the template's nominal tempo
    bool historical = false;
};

std::vector<TemplateSummary> templateSummaries();  // catalog order, every template once
// Case-insensitive substring match on id, name, any alias or family; `family` (exact, case-insensitive) restricts
// further when not empty.
std::vector<TemplateSummary> filterTemplates(std::string_view text, std::string_view family = {});
std::vector<std::string> templateFamilies();  // sorted, unique
std::string templateSummaryLine(const TemplateSummary& s);
std::string templateDetailText(const gen::ArrangementTemplate& t);  // sections in order with bars, energy, roles

struct TemplateAdaptOptions {
    bool applyRoles = true;  // silence tracks whose role a template section does not list
};

struct SectionMapping {
    std::string label, type;  // the template section
    int startBar = 0, bars = 0;
    double energy = 0.5;
    int source = -1;          // index into Composition::sections of the song; -1 = whole song
    std::string sourceLabel;
    int sourceBars = 0;
    std::string match;        // "type" | "energy" | "whole"
    int repeats = 0;          // placements of the source bars (ceil(bars / sourceBars))
    int cutBars = 0;          // repeats * sourceBars - bars
    std::vector<std::string> silentTracks;
};

// MG-2394 (extends MG-244): what the alternative keeps from the song, as the preview's second line states it.
struct KeptFeatures {
    std::string preset = "none";  // song metadata "preset"; "none" when absent or empty
    std::string key;              // key at bar 1: sharp tonic name + " " + scale name ("D minor")
    int tempoBpm = 120;           // nearest whole BPM of the tempo at tick 0
    int meterNumerator = 4, meterDenominator = 4;
    int tracks = 0;               // tracks of the song; each keeps its instrument
};

struct TemplateAdaptation {
    std::string templateId, templateName;
    std::string baseFingerprint;  // tl::songFingerprint of the input song
    std::vector<SectionMapping> sections;
    int totalBars = 0;
    double minutes = 0;  // with the placed tempo map (MG-1585: tempo changes travel with their sections)
    int notesPlaced = 0, controlsPlaced = 0, chordsPlaced = 0;
    std::vector<std::string> notices;
    std::vector<std::string> lockViolations;  // "track:X", "note:N", "chord:I", "section:L"
    KeptFeatures kept;                        // MG-2394
    Composition result;
    std::string text() const;        // readable multi-line preview for the panel and screen readers
    std::string branchStem() const;  // "template/<id>"
};

// Errors: template.unknown (lookup), template.invalid (template fails validateArrangementTemplate),
// template.meter_varies (bars of the song differ in length).
Result<TemplateAdaptation> adaptToTemplate(const Composition& song, const gen::ArrangementTemplate& t,
                                           const TemplateAdaptOptions& options = {});
Result<TemplateAdaptation> adaptToTemplate(const Composition& song, std::string_view idOrAlias,
                                           const TemplateAdaptOptions& options = {});
// template.stale_preview when tl::songFingerprint(song) != a.baseFingerprint; template.locked when the adaptation
// would break a lock (the message lists up to 20 items, then a count).
Status checkAdaptationStorable(const Composition& song, const TemplateAdaptation& a);

}  // namespace mg::arrange
