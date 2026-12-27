#pragma once
// Form specialist role (MG-214). Contract: specs/214-mg-214-form-specialist/contracts/form-api.md.
// Measures how the sections of a piece relate: a transposition-invariant similarity of the pitched material of every
// pair of sections classifies each section as the opening theme, a return, a development, a contrast or empty, gives a
// letter scheme ("A B A' A") and names the climax (the single highest declared energy). Form-aware checks (no return,
// no contrast, no climax, early climax) and recurrence constraints (from the request or from a `form` intent
// constraint holding a letter scheme) are reported by section and first bar, as met, violated or unknown.
// Plans a theme return (a plan revision turning the reference material into an MGL theme played in both sections), a
// contrasting section (a registered strategy for the track role), a development (a registered MG-244 algorithmic-form
// strategy) and a climax (minimal section energy changes); every candidate is dry-run on a private copy, confirmed by
// the same measurement and kept only when nothing outside its allowed region changed and the MG-202 lock invariant
// holds. MG-2376 adds an open ending (`open`): a plan revision giving a non-final section its own copy of its harmony
// ending on V with a half-cadence goal, confirmed when the section's last realised chord is no longer the tonic and no
// note outside it changed. The form review JSON labels its registry values ("metrics_label"). Offline and deterministic; an enabled provider may add a short commentary over the symbolic findings only.
// Part of mg_core (ADR 0003).
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/theorist.h"

namespace mg::orch {

inline constexpr const char* kFormSpecialistRole = "form_specialist";
inline constexpr std::size_t kMaxFormCandidates = 8;
inline constexpr double kReturnMin = 0.8;
inline constexpr double kContrastMax = 0.3;
inline constexpr double kMinFormDistance = 0.1;

enum class FormDevice { Return, Contrast, Development, Climax, Open };
std::string formDeviceName(FormDevice d);  // return | contrast | development | climax | open
std::optional<FormDevice> formDeviceFromName(const std::string& name);

enum class FormConstraintKind { Return, Contrast, Development, Climax };
std::string formConstraintKindName(FormConstraintKind k);  // return | contrast | development | climax

struct FormConstraint {
    FormConstraintKind kind = FormConstraintKind::Return;
    std::string section;
    std::string reference;           // unused for Climax
    std::string status = "unknown";  // met | violated | unknown (set by analyseForm)
    double similarity = -1;          // measured (-1 = unknown or not applicable)
    std::string origin = "request";  // scheme | request
    std::string detail;
};

// Constraints of a letter scheme with one label per section (in order): whitespace-separated labels, or a run of
// letters each optionally followed by "'". Empty result and `error` set on a malformed scheme or a count mismatch.
std::vector<FormConstraint> formConstraintsFromScheme(const std::string& scheme, const std::vector<std::string>& sections, std::string* error = nullptr);

// Mean transposition-invariant similarity of the pitched (non-drum) tracks with notes in both sections, over the bars
// the sections share; nullopt when unknown (no such track or unknown section).
std::optional<double> formSectionSimilarity(const Composition& c, const std::string& a, const std::string& b);

struct FormSection {
    std::string label;
    int bar = 1;  // first bar, 1-based
    int bars = 0;
    double energy = 0.5;
    double density = 0;  // pitched notes per bar
    std::map<std::string, double> similarities;  // to earlier non-empty sections with a known value
    std::string role = "unknown";  // theme | return | development | contrast | empty | unknown
    std::string reference;         // for return and development
    std::string letter;            // scheme letter ("-" for empty, "?" for unknown)
    bool exactReturn = false;
};

struct FormFinding {
    std::string code;  // form.no_return | form.no_contrast | form.no_climax | form.early_climax | form.constraint | form.constraint_unknown
    FindingSeverity severity = FindingSeverity::Warning;
    int bar = 1;
    std::string section;
    std::vector<std::string> tracks;
    std::string explanation;
};

struct FormOptions {
    std::vector<FormConstraint> constraints;  // added after the scheme constraints
};

struct FormReview {
    std::vector<FormSection> sections;  // score order
    std::string scheme;                 // letters joined by spaces
    std::string climax;                 // "" when none is unique
    std::vector<FormConstraint> constraints;
    std::vector<FormFinding> findings;  // ordered by bar, code
    std::map<std::string, double> metrics;  // known form.* / longform.* registry values
    std::string summary, commentary;
    Provenance provenance;
    std::string error;  // orch.form.no_sections
};

FormReview analyseForm(const Snapshot& snapshot, const FormOptions& options = {}, const RoleContext& ctx = {});
Json formReviewToJson(const FormReview& review);

struct FormRequest {
    std::string device;     // return | contrast | development | climax | open
    std::string section;    // target section
    std::string reference;  // reference section (not used for climax)
    std::string track;      // not used for climax
    std::size_t candidates = 4;
    std::vector<std::string> strategies;  // optional explicit list (contrast, development)
};

struct FormCandidate {
    std::string id;
    std::string device;
    std::string strategy;  // contrast / development strategy; "theme" (return); "energy" (climax)
    std::uint64_t seed = 0;
    double similarity = -1;      // target vs reference after the dry run (-1 for climax)
    bool confirmed = false;      // always true for a returned candidate
    bool internalReturn = false;  // a bar of the target section recurs later in it
    std::map<std::string, double> metrics;
    double distanceToCurrent = 1;
    double score = 0;
    std::string rationale;
    ChangeKind kind = ChangeKind::Transaction;  // Transaction (contrast, development) or PlanRevision (return, climax)
    mgl::Transaction transaction;
    std::optional<mgl::Document> plan;
    std::string source = "offline";
};

struct FormError {
    std::string code;  // orch.form.*
    std::string message;
};

struct FormResult {
    std::vector<FormCandidate> candidates;  // score desc, then attempt order
    std::vector<std::string> dropped;
    FormError error;
    Provenance provenance;
    bool ok() const { return error.code.empty(); }
};

FormResult proposeForm(const Snapshot& snapshot, const FormRequest& request, const RoleContext& ctx = {});
ChangeRequest formProposal(const Snapshot& snapshot, const FormCandidate& candidate);

}  // namespace mg::orch
