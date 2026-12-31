// MG-4172: `studio analyze form-review`: the MG-214 form review of the head of a branch (orch::analyseForm, offline,
// unchanged). Result {schema "mg.form_review/1", branch, revision, review, text}; `review` is formReviewToJson of the
// library's review, with the song's own intent constraints (as the form specialist role reads the song). Reads only.
// MG-2376: `--open-end SECTION` adds `open_end`: the form specialist's `open` device on that section (its last bar plays V,
// a half cadence) as a proposed plan; nothing is stored. Its refusals keep their codes orch.form.bad_request and
// orch.form.infeasible (exit 5) and orch.form.locked (exit 7).
// A song with no sections fails with orch.form.no_sections (exit 5). Contract:
// specs/4172-mg-4172-form-review-reachable/contracts/form-review.md. MG-920's `analyze form-score` is a different
// analysis (notes-only SMF segmentation) and is unchanged.
#include <string>
#include <utility>

#include "studio_core.h"

#include "midigenesis/core/private_marks.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/form_specialist.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/private_present.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

// The reading aid of the contract: one line per section, the scheme, the climax, one line per finding.
std::string textOf(const Json& review) {
    std::string t;
    for (const auto& s : review["sections"].asArray()) {
        t += s["label"].asString() + "  bar " + std::to_string(s["bar"].asInt()) + ", " + std::to_string(s["bars"].asInt()) + " bars: " +
             s["role"].asString();
        const std::string role = s["role"].asString();
        if ((role == "return" || role == "development") && !s["reference"].asString().empty()) t += " of " + s["reference"].asString();
        t += "\n";
    }
    t += "scheme: " + review["scheme"].asString() + "\n";
    const std::string climax = review["climax"].asString();
    t += "climax: " + (climax.empty() ? std::string("none") : climax) + "\n";
    for (const auto& f : review["findings"].asArray())
        t += f["severity"].asString() + " " + f["code"].asString() + " bar " + std::to_string(f["bar"].asInt()) + " " + f["section"].asString() +
             ": " + f["explanation"].asString() + "\n";
    return t;
}

R cmdFormReview(Invocation& inv) {
    const std::string branch = inv.branch();
    auto snap = inv.service.snapshot(branch);
    if (!snap.ok()) return R(snap.error());
    const auto& env = snap->envelope;
    mgl::Project project{env.plan.value_or(mgl::Document{}), env.score};
    // A default role context has no provider: the review consults none and sends nothing (FR-005).
    const auto song = orch::buildSnapshot(std::move(project), env.constraints, snap->revision.sequence, 0);
    const orch::FormReview review = orch::analyseForm(song);
    if (!review.error.empty())
        return R::fail(review.error, review.error == "orch.form.no_sections" ? "the song has no sections; the form review needs at least one"
                                                                             : "the form review could not be made");
    Json j = Json::object();
    j["schema"] = Json("mg.form_review/1");
    j["branch"] = Json(branch);
    j["revision"] = Json(snap->revision.id.str());
    j["review"] = orch::formReviewToJson(review);
    std::string text = textOf(j["review"]);
    if (inv.params["open_end"].isString()) {  // MG-2376
        orch::FormRequest request;
        request.device = "open";
        request.section = inv.params["open_end"].asString();
        const auto found = orch::proposeForm(song, request);
        if (!found.ok()) return R::fail(found.error.code, found.error.message);
        const auto& candidate = found.candidates.front();
        const auto plan = mgl::formatText(*candidate.plan);
        if (!plan.ok()) return R::fail("orch.form.infeasible", "the changed plan can't be written as MGL text");
        Json open = Json::object();
        open["section"] = Json(request.section);
        open["strategy"] = Json(candidate.strategy);
        open["confirmed"] = Json(candidate.confirmed);
        open["rationale"] = Json(candidate.rationale);
        open["plan_mgl"] = Json(inv.service.presentPrivateMarks().marks.any() ? withPrivateLine(*plan.text) : *plan.text);  // MG-4340
        j["open_end"] = open;
        text += "open end of " + request.section + ": its last bar plays V, a half cadence. Nothing was stored; plan_mgl in the --json answer is the changed plan.\n";
    }
    j["text"] = Json(text);
    return j;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

CatalogInfo formReviewCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": [], "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is reviewed (default main)"},
        "open_end": {"type": "string", "minLength": 1, "maxLength": 256, "description": "MG-2376: also propose an open end for this section: its last bar plays V (a half cadence) instead of closing on the tonic; nothing is stored"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "branch", "revision", "review", "text"], "properties": {
        "schema": {"type": "string", "enum": ["mg.form_review/1"]},
        "branch": {"type": "string"},
        "revision": {"type": "string", "description": "the reviewed version"},
        "review": {"type": "object", "description": "the MG-214 form review unchanged: sections (label, 1-based bar, bars, energy, density, similarities, role, reference, letter, exact_return), scheme, climax, constraints, findings, metrics, summary, commentary, provenance, error"},
        "open_end": {"type": "object", "description": "MG-2376, only with --open-end: section, strategy (half_cadence), confirmed (the changed plan was realised: the section no longer ends on the tonic and nothing outside it changed), rationale and plan_mgl, the changed plan as MGL text; not stored"},
        "text": {"type": "string", "description": "reading aid: one line per section, the scheme, the climax and one line per finding"}}})js");
    c.sideEffect = "read";
    c.baseRevision = "optional";
    // An example song file: a new empty song workspace has no sections and is refused with orch.form.no_sections (exit 5).
    c.examples = {{{"studio", "analyze", "form-review", "--input", "{song}", "--json"}, 0,
                   "the form review of the head of main: sections with first bar and bars, roles, scheme, climax and findings"}};
    return c;
}

}  // namespace

void addAnalyzeFormReviewCommand(Registry& r) {
    CommandRow row{"analyze form-review",
                   "the MG-214 form review of a branch head: sections with first bar and bars, roles, scheme, climax and findings (offline, read only)",
                   nullptr, false, {0, 1, 2, 3, 5, 7}, cmdFormReview};
    row.catalog = formReviewCatalog();
    row.printsText = true;
    row.refusesHoldout = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
