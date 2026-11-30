# Contract: form specialist API (MG-214)

Header `include/midigenesis/orchestration/form_specialist.h`, namespace `mg::orch`, mg_core (Qt-free).

```cpp
inline constexpr const char* kFormSpecialistRole = "form_specialist";
inline constexpr std::size_t kMaxFormCandidates = 8;
inline constexpr double kReturnMin = 0.8, kContrastMax = 0.3, kMinFormDistance = 0.1;

enum class FormDevice { Return, Contrast, Development, Climax };
std::string formDeviceName(FormDevice);                    // return | contrast | development | climax
std::optional<FormDevice> formDeviceFromName(const std::string&);

enum class FormConstraintKind { Return, Contrast, Development, Climax };
struct FormConstraint;  // kind, section, reference, status, similarity, origin, detail
std::vector<FormConstraint> formConstraintsFromScheme(const std::string& scheme, const std::vector<std::string>& sections,
                                                      std::string* error);

// Similarity of the pitched material of two sections (nullopt = unknown).
std::optional<double> formSectionSimilarity(const Composition& c, const std::string& a, const std::string& b);

FormReview analyseForm(const Snapshot&, const FormOptions& = {}, const RoleContext& = {});
Json formReviewToJson(const FormReview&);
FormResult proposeForm(const Snapshot&, const FormRequest&, const RoleContext& = {});
ChangeRequest formProposal(const Snapshot&, const FormCandidate&);
```

Errors: review `orch.form.no_sections`; proposals `orch.form.bad_request`, `orch.form.locked`, `orch.form.infeasible`.

Guarantees: deterministic per seed; at most 8 candidates and 4 x candidates attempts; every candidate dry-run on a
private copy with the MG-202 lock invariant; no note outside the allowed region changes; the device is confirmed by
the review's measurement; nothing is applied without MG-202 approval.
