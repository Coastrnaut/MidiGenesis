// MG-1069 recipe lifecycle and promotion (contract: include/midigenesis/generators/recipe_lifecycle.h). Pure rules:
// no file I/O, no clock, no network. Check order (one planted defect gives one code): request shape, recipe, entry
// transition, version discipline, evidence presence and integrity, staleness, technical checks, pairs, retirement.
#include "midigenesis/generators/recipe_lifecycle.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <tuple>

#include "midigenesis/core/project.h"

namespace mg::gen {

namespace {

using RT = Result<DecisionOutcome>;

const std::set<std::string>& statuses() {
    static const std::set<std::string> s = {"candidate", "promoted", "demoted", "retired"};
    return s;
}

const std::set<std::string>& kinds() {
    static const std::set<std::string> s = {"candidate", "promote", "demote", "retire"};
    return s;
}

std::string statusOf(const std::string& kind) {
    if (kind == "candidate") return "candidate";
    if (kind == "promote") return "promoted";
    if (kind == "demote") return "demoted";
    return "retired";
}

bool isHex64(const std::string& s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!std::isxdigit(static_cast<unsigned char>(c)) || std::isupper(static_cast<unsigned char>(c))) return false;
    return true;
}

bool validReviewer(const std::string& s) {
    if (s.empty() || s.size() > 48) return false;
    for (char c : s)
        if (!(std::islower(static_cast<unsigned char>(c)) || std::isdigit(static_cast<unsigned char>(c)) || c == '_' || c == '.' || c == '-')) return false;
    return true;
}

bool validDate(const std::string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (std::size_t i : {0u, 1u, 2u, 3u, 5u, 6u, 8u, 9u})
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    const int m = std::stoi(s.substr(5, 2)), d = std::stoi(s.substr(8, 2));
    return m >= 1 && m <= 12 && d >= 1 && d <= 31;
}

Json strings(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

const Recipe* findRecipe(const RecipeCatalog& cat, const std::string& id) {
    for (const auto& r : cat.recipes())
        if (r.id == id) return &r;
    return nullptr;
}

std::vector<std::string> recipeRoleNames(const Recipe& r) {
    std::vector<std::string> out;
    for (const auto& x : r.roles) out.push_back(roleName(x.role));
    return out;
}

const LifecycleEntry* findEntry(const LifecycleTable& t, const std::string& recipe, int version, const std::string& useCase) {
    for (const auto& e : t.entries)
        if (e.recipe == recipe && e.version == version && e.useCase == useCase) return &e;
    return nullptr;
}

bool manifestNames(const Json& doc, const std::string& recipe, int version) {
    return doc["recipe"]["id"].asString() == recipe && doc["recipe"]["version"].asInt(-1) == version;
}

std::string seedOf(const Json& doc) { return doc["seed"].isString() ? doc["seed"].asString() : doc["seed"].dump(); }

// The document fields the evidence was composed with, compared role by role with the recipe (stale_evidence).
std::string evidenceMismatch(const Json& doc, const Recipe& r) {
    const Json& roles = doc["roles"];
    if (!roles.isArray() || roles.size() != r.roles.size()) return "the manifest's roles differ from the recipe's roles";
    for (std::size_t i = 0; i < r.roles.size(); ++i) {
        const Json& m = roles.asArray()[i];
        const RecipeRole& x = r.roles[i];
        const std::string role = roleName(x.role);
        if (m["role"].asString() != role) return "role " + std::to_string(i) + " is '" + m["role"].asString() + "', the recipe has '" + role + "'";
        if (m["strategy"].asString() != x.strategy)
            return "role " + role + " was composed with '" + m["strategy"].asString() + "', the recipe uses '" + x.strategy + "'";
        if (!x.instrument.empty() && m["instrument"].asString() != x.instrument)
            return "role " + role + " was composed on '" + m["instrument"].asString() + "', the recipe uses '" + x.instrument + "'";
        const bool hasRange = m["range"].isObject();
        if (hasRange != x.range.has_value() ||
            (hasRange && (m["range"]["low"].asInt(-1) != x.range->low || m["range"]["high"].asInt(-1) != x.range->high)))
            return "role " + role + " was composed with another range";
    }
    if (doc["form"].asString() != r.form) return "the manifest's form differs from the recipe's form";
    return {};
}

// Technical checks of one song against the recipe: every role's track present with notes, pitched notes in range.
void technicalChecks(const EvidenceSong& s, const Recipe& r, Json& failures) {
    for (const auto& x : r.roles) {
        const std::string role = roleName(x.role);
        auto it = s.tracks.find(role);
        Json f = Json::object();
        f["song"] = Json(s.midi);
        f["role"] = Json(role);
        if (it == s.tracks.end() || it->second.notes == 0) {
            f["check"] = Json("missing: no note track named '" + role + "'");
            failures.push(std::move(f));
            continue;
        }
        if (x.range && (it->second.lowest < x.range->low || it->second.highest > x.range->high)) {
            f["check"] = Json("range: notes " + std::to_string(it->second.lowest) + ".." + std::to_string(it->second.highest) + " outside " +
                              std::to_string(x.range->low) + ".." + std::to_string(x.range->high));
            failures.push(std::move(f));
        }
    }
}

Json songRecord(const EvidenceSong& s, const Recipe* r) {
    Json o = Json::object();
    o["manifest"] = Json(s.manifest);
    o["manifest_sha256"] = Json(s.manifestSha256);
    o["midi"] = Json(s.midi);
    o["midi_sha256"] = Json(s.midiSha256);
    o["seed"] = Json(seedOf(s.doc));
    Json roles = Json::array();
    if (r) {
        for (const auto& x : r->roles) {
            const std::string role = roleName(x.role);
            auto it = s.tracks.find(role);
            Json e = Json::object();
            e["role"] = Json(role);
            e["notes"] = Json(it == s.tracks.end() ? std::int64_t{0} : it->second.notes);
            e["lowest"] = it == s.tracks.end() || it->second.notes == 0 ? Json(nullptr) : Json(it->second.lowest);
            e["highest"] = it == s.tracks.end() || it->second.notes == 0 ? Json(nullptr) : Json(it->second.highest);
            const bool ok = it != s.tracks.end() && it->second.notes > 0 &&
                            (!x.range || (it->second.lowest >= x.range->low && it->second.highest <= x.range->high));
            e["ok"] = Json(ok);
            roles.push(std::move(e));
        }
    }
    o["roles"] = std::move(roles);
    return o;
}

std::int64_t totalNotes(const EvidenceSong& s) {
    std::int64_t n = 0;
    for (const auto& [k, v] : s.tracks) {
        (void)k;
        n += v.notes;
    }
    return n;
}

}  // namespace

std::string gradeLabel(const std::string& grade) {
    if (grade == "technical") return "technical checks only; not listening-validated";
    if (grade == "paired") return "paired technical comparison; not listening-validated";
    return {};
}

bool validUseCase(const std::string& id) {
    if (id.size() < 3 || id.size() > 48 || !std::islower(static_cast<unsigned char>(id[0]))) return false;
    for (char c : id)
        if (!(std::islower(static_cast<unsigned char>(c)) || std::isdigit(static_cast<unsigned char>(c)) || c == '_')) return false;
    return true;
}

std::string recipeDocumentSha256(const Recipe& r) { return sha256Hex(recipeToJson(r).dump()); }

std::vector<std::string> recipeStrategyVersions(const Recipe& r, const GeneratorRegistry& reg) {
    std::vector<std::string> out;
    for (const auto& x : r.roles) {
        auto info = reg.info(x.strategy);
        out.push_back(roleName(x.role) + "=" + x.strategy + "@" + (info.ok() ? std::to_string(info.value().version) : std::string("?")));
    }
    return out;
}

Json lifecycleEntryToJson(const LifecycleEntry& e) {
    Json o = Json::object();
    o["recipe"] = Json(e.recipe);
    o["version"] = Json(e.version);
    o["use_case"] = Json(e.useCase);
    o["roles"] = strings(e.roles);
    o["status"] = Json(e.status);
    o["grade"] = Json(e.grade);
    o["label"] = Json(e.label);
    o["recipe_sha256"] = Json(e.recipeSha256);
    o["strategies"] = strings(e.strategies);
    o["generator"] = Json(e.generator);
    Json d = Json::object();
    d["file"] = Json(e.decisionFile);
    d["sha256"] = Json(e.decisionSha256);
    o["decision"] = std::move(d);
    return o;
}

Json lifecycleTableToJson(const LifecycleTable& t) {
    Json o = Json::object();
    o["schema"] = Json(kLifecycleSchema);
    Json a = Json::array();
    for (const auto& e : t.entries) a.push(lifecycleEntryToJson(e));
    o["entries"] = std::move(a);
    return o;
}

Result<LifecycleTable> parseLifecycleTable(const Json& doc) {
    using R = Result<LifecycleTable>;
    auto bad = [](const std::string& field, const std::string& msg) { return R::fail("recipe.lifecycle.bad_table", field + ": " + msg); };
    if (!doc.isObject()) return bad("$", "the table must be a JSON object");
    for (const auto& [k, v] : doc.asObject()) {
        (void)v;
        if (k != "schema" && k != "entries") return bad(k, "unknown member");
    }
    if (doc["schema"].asString() != kLifecycleSchema) return bad("schema", std::string("must be ") + kLifecycleSchema);
    if (!doc["entries"].isArray()) return bad("entries", "must be an array");
    if (doc["entries"].size() > kMaxLifecycleEntries) return bad("entries", "more than 4096 entries");
    static const std::set<std::string> members = {"recipe", "version", "use_case", "roles", "status", "grade", "label",
                                                  "recipe_sha256", "strategies", "generator", "decision"};
    LifecycleTable t;
    for (std::size_t i = 0; i < doc["entries"].size(); ++i) {
        const Json& e = doc["entries"].asArray()[i];
        const std::string f = "entries[" + std::to_string(i) + "]";
        if (!e.isObject()) return bad(f, "must be an object");
        for (const auto& [k, v] : e.asObject()) {
            (void)v;
            if (!members.count(k)) return bad(f + "." + k, "unknown member");
        }
        for (const auto& k : members)
            if (!e.contains(k)) return bad(f + "." + k, "missing member");
        LifecycleEntry x;
        x.recipe = e["recipe"].asString();
        if (!e["version"].isInt() || e["version"].asInt() < 1 || e["version"].asInt() > 999) return bad(f + ".version", "must be an integer 1..999");
        x.version = static_cast<int>(e["version"].asInt());
        x.useCase = e["use_case"].asString();
        if (x.recipe.empty()) return bad(f + ".recipe", "must be a recipe id");
        if (!validUseCase(x.useCase)) return bad(f + ".use_case", "must match [a-z][a-z0-9_]*, 3..48");
        if (!e["roles"].isArray() || e["roles"].size() == 0) return bad(f + ".roles", "must be a non-empty array");
        std::set<std::string> seen;
        for (const auto& r : e["roles"].asArray()) {
            if (!r.isString() || !seen.insert(r.asString()).second) return bad(f + ".roles", "roles must be unique strings");
            if (!roleFromName(r.asString())) return bad(f + ".roles", "'" + r.asString() + "' is not a role name");
            x.roles.push_back(r.asString());
        }
        x.status = e["status"].asString();
        if (!statuses().count(x.status)) return bad(f + ".status", "must be candidate, promoted, demoted or retired");
        x.grade = e["grade"].asString();
        if (gradeLabel(x.grade).empty()) return bad(f + ".grade", "must be technical or paired");
        x.label = e["label"].asString();
        if (x.label != gradeLabel(x.grade)) return bad(f + ".label", "must be the fixed label of the grade");
        x.recipeSha256 = e["recipe_sha256"].asString();
        if (!isHex64(x.recipeSha256)) return bad(f + ".recipe_sha256", "must be 64 lowercase hex digits");
        if (!e["strategies"].isArray()) return bad(f + ".strategies", "must be an array");
        for (const auto& s : e["strategies"].asArray()) x.strategies.push_back(s.asString());
        x.generator = e["generator"].asString();
        const Json& d = e["decision"];
        if (!d.isObject() || d.size() != 2 || !d["file"].isString() || !isHex64(d["sha256"].asString()))
            return bad(f + ".decision", "must be {file, sha256}");
        x.decisionFile = d["file"].asString();
        x.decisionSha256 = d["sha256"].asString();
        if (!t.entries.empty()) {
            const auto& p = t.entries.back();
            if (std::tie(p.recipe, p.version, p.useCase) >= std::tie(x.recipe, x.version, x.useCase))
                return bad(f, "entries must be sorted by recipe, version, use_case without duplicates");
        }
        t.entries.push_back(std::move(x));
    }
    return t;
}

EntryStatus entryStatus(const LifecycleTable& t, const RecipeCatalog& cat, const std::string& recipe, int version,
                        const std::string& useCase, const GeneratorRegistry& reg) {
    EntryStatus s;
    const LifecycleEntry* e = findEntry(t, recipe, version, useCase);
    if (!e) {
        s.status = "no decision";
        return s;
    }
    s.entry = e;
    s.stored = e->status;
    s.status = e->status;
    const Recipe* r = findRecipe(cat, recipe);
    if (!r || r->version != version) {
        if (e->status != "retired") {
            s.status = "stale";
            s.reason = "recipe version not in the catalog";
        }
        return s;
    }
    if (recipeDocumentSha256(*r) != e->recipeSha256) {
        s.status = "stale";
        s.reason = "recipe document changed since the decision";
    } else if (recipeStrategyVersions(*r, reg) != e->strategies) {
        s.status = "stale";
        s.reason = "strategy versions changed since the decision";
    }
    return s;
}

Json recipeStatusJson(const LifecycleTable& t, const RecipeCatalog& cat, const std::string& useCase, const GeneratorRegistry& reg) {
    Json o = Json::object();
    o["schema"] = Json(kRecipeStatusSchema);
    Json a = Json::array();
    for (const auto& r : cat.recipes()) {
        bool any = false;
        for (const auto& e : t.entries) {
            if (e.recipe != r.id || e.version != r.version || (!useCase.empty() && e.useCase != useCase)) continue;
            any = true;
            const EntryStatus s = entryStatus(t, cat, e.recipe, e.version, e.useCase, reg);
            Json x = Json::object();
            x["recipe"] = Json(e.recipe);
            x["version"] = Json(e.version);
            x["use_case"] = Json(e.useCase);
            x["status"] = Json(s.status);
            x["stored_status"] = Json(e.status);
            x["grade"] = Json(e.grade);
            x["label"] = Json(e.label);
            x["roles"] = strings(e.roles);
            x["reason"] = Json(s.reason);
            a.push(std::move(x));
        }
        if (!any) {
            Json x = Json::object();
            x["recipe"] = Json(r.id);
            x["version"] = Json(r.version);
            x["use_case"] = useCase.empty() ? Json(nullptr) : Json(useCase);
            x["status"] = Json("no decision");
            x["stored_status"] = Json(nullptr);
            x["grade"] = Json(nullptr);
            x["label"] = Json(nullptr);
            x["roles"] = Json::array();
            x["reason"] = Json("");
            a.push(std::move(x));
        }
    }
    o["entries"] = std::move(a);
    return o;
}

Result<Json> parseMigrationApproval(const Json& doc, const RecipeCatalog& cat) {
    using R = Result<Json>;
    auto bad = [](const std::string& f, const std::string& m) { return R::fail("recipe.lifecycle.bad_request", "migration." + f + ": " + m); };
    static const std::set<std::string> members = {"schema", "from", "to", "reason", "reviewer", "date"};
    if (!doc.isObject()) return bad("$", "must be a JSON object");
    for (const auto& [k, v] : doc.asObject()) {
        (void)v;
        if (!members.count(k)) return bad(k, "unknown member");
    }
    if (doc["schema"].asString() != kMigrationSchema) return bad("schema", std::string("must be ") + kMigrationSchema);
    const std::string from = doc["from"].asString(), to = doc["to"].asString();
    auto split = [](const std::string& s, std::string& id, int& v) {
        const auto at = s.find('@');
        if (at == std::string::npos || at == 0 || at + 1 >= s.size()) return false;
        id = s.substr(0, at);
        for (std::size_t i = at + 1; i < s.size(); ++i)
            if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
        v = std::stoi(s.substr(at + 1));
        return v >= 1 && v <= 999;
    };
    std::string fid, tid;
    int fv = 0, tv = 0;
    if (!split(from, fid, fv)) return bad("from", "must be id@version");
    if (!split(to, tid, tv)) return bad("to", "must be id@version");
    if (from == to) return bad("to", "must differ from `from`");
    const Recipe* target = findRecipe(cat, tid);
    if (!target || target->version != tv) return bad("to", "'" + to + "' does not resolve in the catalog");
    if (doc["reason"].asString().empty()) return bad("reason", "must not be empty");
    if (!validReviewer(doc["reviewer"].asString())) return bad("reviewer", "must be 1..48 of [a-z0-9_.-]");
    if (!validDate(doc["date"].asString())) return bad("date", "must be YYYY-MM-DD");
    return doc;
}

bool fileReferencesRecipe(const Json& doc, const std::string& recipe, int version, std::string* kind) {
    if (!doc.isObject()) return false;
    if (doc["schema"].asString() == kRecipeComposeSchema && manifestNames(doc, recipe, version)) {
        if (kind) *kind = "manifest";
        return true;
    }
    const std::string ref = recipe + "@" + std::to_string(version);
    if (doc["metadata"].isObject() && doc["metadata"]["recipe"].asString() == ref) {
        if (kind) *kind = "project";
        return true;
    }
    return false;
}

Result<DecisionOutcome> decide(const LifecycleTable& t, const RecipeCatalog& cat, const Evidence& ev, const DecisionRequest& req,
                               const std::string& recordFile, const GeneratorRegistry& reg) {
    auto fail = [](const std::string& code, const std::string& msg) { return RT::fail("recipe.lifecycle." + code, msg); };
    // 1. Request shape.
    if (req.hasDelete) return fail("no_delete", "delete: the lifecycle never removes an entry, a decision record or a recipe");
    if (req.hasScore) return fail("bad_request", "score: a decision carries no score, rank or best flag (no universal score)");
    if (!kinds().count(req.kind)) return fail("bad_request", "kind: must be candidate, promote, demote or retire");
    if (req.grade == "listening")
        return fail("no_listening_evidence", "grade: no recorded listening result can be read; technical evidence is not listening-validated");
    if (gradeLabel(req.grade).empty()) return fail("bad_request", "grade: must be technical or paired");
    if (!validUseCase(req.useCase)) return fail("bad_request", "use_case: must match [a-z][a-z0-9_]*, 3..48");
    if (!validReviewer(req.reviewer)) return fail("bad_request", "reviewer: must be 1..48 of [a-z0-9_.-]");
    if (!validDate(req.date)) return fail("bad_request", "date: must be YYYY-MM-DD");
    if ((req.kind == "demote" || req.kind == "retire") && req.reason.empty())
        return fail("missing_rationale", "reason: a " + req.kind + " decision needs a reason");
    // 2. Recipe.
    const Recipe* r = findRecipe(cat, req.recipe);
    if (!r || r->version != req.version)
        return RT::fail("recipe.unknown", "recipe: '" + req.recipe + "@" + std::to_string(req.version) + "' is not in the catalog");
    const auto names = recipeRoleNames(*r);
    if (req.roles.empty()) return fail("bad_request", "roles: at least one role");
    std::vector<std::string> roles;
    {
        std::set<std::string> want;
        for (const auto& x : req.roles) {
            if (std::find(names.begin(), names.end(), x) == names.end())
                return fail("bad_request", "roles: '" + x + "' is not a role of " + req.recipe);
            if (!want.insert(x).second) return fail("bad_request", "roles: '" + x + "' is given twice");
        }
        for (const auto& n : names)
            if (want.count(n)) roles.push_back(n);
    }
    // 3. Transition.
    const LifecycleEntry* prev = findEntry(t, req.recipe, req.version, req.useCase);
    if (prev && prev->status == "retired") return fail("retired", "status: the entry is retired; a returning recipe needs a new version");
    if (!prev && (req.kind == "demote" || req.kind == "retire"))
        return fail("no_entry", "use_case: no decision exists for " + req.recipe + "@" + std::to_string(req.version) + " use case " + req.useCase);
    // 4. Version discipline.
    const std::string docSha = recipeDocumentSha256(*r);
    if (prev && prev->recipeSha256 != docSha)
        return fail("version_unchanged", "recipe_sha256: the recipe document changed under the same id and version; publish a new version");
    // 5. Evidence presence and integrity.
    if (!ev.integrityFinding.empty()) return fail("evidence_integrity", "run: " + ev.integrityFinding);
    if (!ev.attemptsComplete) return fail("evidence_integrity", "attempts: attempts.jsonl has an attempt without a terminal line");
    std::vector<const EvidenceSong*> mine, old;
    for (const auto& s : ev.songs) {
        if (s.manifestSha256.empty() || s.midiSha256 != s.doc["midi"]["sha256"].asString())
            return fail("evidence_integrity", "midi: " + s.manifest + ": the manifest's midi.sha256 does not match the indexed MIDI file");
        if (manifestNames(s.doc, req.recipe, req.version))
            mine.push_back(&s);
        else if (req.pairWith && manifestNames(s.doc, req.pairWith->first, req.pairWith->second))
            old.push_back(&s);
        else if (s.doc["recipe"]["id"].asString() == req.recipe)
            return fail("stale_evidence", "recipe: " + s.manifest + ": composed from " + req.recipe + "@" + std::to_string(s.doc["recipe"]["version"].asInt()) +
                                              ", not version " + std::to_string(req.version));
    }
    if (ev.indexRows == 0 || mine.empty())
        return fail("no_evidence", "run: the run folder holds no compose manifest of " + req.recipe + "@" + std::to_string(req.version));
    // 6. Staleness.
    for (const auto* s : mine)
        if (auto why = evidenceMismatch(s->doc, *r); !why.empty()) return fail("stale_evidence", "roles: " + s->manifest + ": " + why);
    // 7. Technical checks.
    Json failures = Json::array();
    for (const auto* s : mine) technicalChecks(*s, *r, failures);
    std::string kind = req.kind;
    std::string reason = req.reason;
    if (failures.size() > 0 && kind != "demote") {
        if (prev && prev->status == "promoted" && (kind == "promote" || kind == "candidate")) {
            kind = "demote";
            reason = "technical checks failed on new evidence: " + failures.asArray()[0]["role"].asString() + " " +
                     failures.asArray()[0]["check"].asString();
        } else {
            return fail("checks_failed", "checks: " + failures.asArray()[0]["song"].asString() + " role " + failures.asArray()[0]["role"].asString() + ": " +
                                             failures.asArray()[0]["check"].asString());
        }
    }
    // 8. Pairs.
    std::string grade = req.grade;
    Json pairs(nullptr);
    if (req.pairWith || grade == "paired") {
        if (!req.pairWith) return fail("unpaired", "pair_with: grade paired needs --pair-with (the old side)");
        std::map<std::string, const EvidenceSong*> oldBySeed, newBySeed;
        for (const auto* s : old)
            if (!oldBySeed.emplace(seedOf(s->doc), s).second) return fail("unpaired", "pairs: seed " + seedOf(s->doc) + " has two old-side songs");
        for (const auto* s : mine)
            if (!newBySeed.emplace(seedOf(s->doc), s).second) return fail("unpaired", "pairs: seed " + seedOf(s->doc) + " has two new-side songs");
        if (oldBySeed.empty()) return fail("unpaired", "pair_with: no song of the old side " + req.pairWith->first + "@" + std::to_string(req.pairWith->second));
        for (const auto& [seed, s] : newBySeed) {
            (void)s;
            if (!oldBySeed.count(seed)) return fail("unpaired", "pairs: seed " + seed + " has no old-side song");
        }
        for (const auto& [seed, s] : oldBySeed) {
            auto it = newBySeed.find(seed);
            if (it == newBySeed.end()) return fail("unpaired", "pairs: seed " + seed + " has no new-side song");
            if (s->doc["tempo"].dump() != it->second->doc["tempo"].dump()) return fail("unpaired", "pairs: seed " + seed + ": the two sides differ in tempo");
        }
        if (req.differences.empty() || req.limitations.empty())
            return fail("missing_rationale", "differences: a paired decision states its intended differences and its limitations");
        pairs = Json::object();
        Json with = Json::object();
        with["recipe"] = Json(req.pairWith->first);
        with["version"] = Json(req.pairWith->second);
        pairs["with"] = std::move(with);
        Json items = Json::array();
        for (const auto& [seed, s] : newBySeed) {
            const EvidenceSong* o = oldBySeed.at(seed);
            Json p = Json::object();
            p["seed"] = Json(seed);
            p["a_midi_sha256"] = Json(o->midiSha256);
            p["b_midi_sha256"] = Json(s->midiSha256);
            p["a_notes"] = Json(totalNotes(*o));
            p["b_notes"] = Json(totalNotes(*s));
            Json perRole = Json::array();
            for (const auto& x : r->roles) {
                const std::string role = roleName(x.role);
                auto ia = o->tracks.find(role);
                auto ib = s->tracks.find(role);
                Json pr = Json::object();
                pr["role"] = Json(role);
                pr["a_notes"] = Json(ia == o->tracks.end() ? std::int64_t{0} : ia->second.notes);
                pr["b_notes"] = Json(ib == s->tracks.end() ? std::int64_t{0} : ib->second.notes);
                perRole.push(std::move(pr));
            }
            p["roles"] = std::move(perRole);
            items.push(std::move(p));
        }
        pairs["items"] = std::move(items);
        pairs["differences"] = Json(req.differences);
        pairs["limitations"] = Json(req.limitations);
        grade = "paired";
    }
    // 9. Retirement.
    Json callers(nullptr), migration(nullptr);
    if (kind == "retire") {
        if (!req.callers) return fail("callers_unmigrated", "callers: retirement needs the caller map of the version (kit recipe-callers)");
        const Json& c = *req.callers;
        if (c["schema"].asString() != kCallersSchema || c["recipe"].asString() != req.recipe || c["version"].asInt(-1) != req.version)
            return fail("bad_request", "callers: the caller map is not for " + req.recipe + "@" + std::to_string(req.version));
        const std::int64_t count = static_cast<std::int64_t>(c["callers"].size());
        callers = Json::object();
        callers["file"] = Json(req.callersFile);
        callers["sha256"] = Json(req.callersSha256);
        callers["count"] = Json(count);
        if (count > 0) {
            const std::string self = req.recipe + "@" + std::to_string(req.version);
            if (!req.migration || (*req.migration)["from"].asString() != self)
                return fail("callers_unmigrated", "migration: " + std::to_string(count) + " caller(s) reference " + self + " and no approved migration from it is given");
            const std::string to = (*req.migration)["to"].asString();
            if (!req.pairWith || req.pairWith->first + "@" + std::to_string(req.pairWith->second) != to)
                return fail("unpaired", "pair_with: retirement with callers needs the regression map: a paired run against the migration target " + to);
            migration = Json::object();
            migration["file"] = Json(req.migrationFile);
            migration["sha256"] = Json(req.migrationSha256);
            migration["from"] = Json(self);
            migration["to"] = Json(to);
        }
    }
    // Outcome.
    LifecycleEntry e;
    e.recipe = req.recipe;
    e.version = req.version;
    e.useCase = req.useCase;
    e.roles = roles;
    e.status = statusOf(kind);
    e.grade = grade;
    e.label = gradeLabel(grade);
    e.recipeSha256 = docSha;
    e.strategies = recipeStrategyVersions(*r, reg);
    e.generator = req.generator;
    e.decisionFile = recordFile;
    DecisionOutcome out;
    out.kind = kind;
    Json rec = Json::object();
    rec["schema"] = Json(kDecisionSchema);
    rec["kind"] = Json(kind);
    rec["requested_kind"] = Json(req.kind);
    rec["recipe"] = Json(e.recipe);
    rec["version"] = Json(e.version);
    rec["use_case"] = Json(e.useCase);
    rec["roles"] = strings(e.roles);
    rec["status"] = Json(e.status);
    rec["grade"] = Json(e.grade);
    rec["label"] = Json(e.label);
    rec["reviewer"] = Json(req.reviewer);
    rec["date"] = Json(req.date);
    rec["recipe_sha256"] = Json(e.recipeSha256);
    rec["strategies"] = strings(e.strategies);
    rec["generator"] = Json(e.generator);
    Json run = Json::object();
    run["listing_sha256"] = Json(ev.listingSha256);
    run["index_sha256"] = Json(ev.indexSha256);
    run["songs"] = Json(static_cast<std::int64_t>(mine.size() + old.size()));
    run["attempts_complete"] = Json(ev.attemptsComplete);
    rec["run"] = std::move(run);
    Json songs = Json::array();
    for (const auto* s : mine) songs.push(songRecord(*s, r));
    for (const auto* s : old) songs.push(songRecord(*s, nullptr));
    rec["songs"] = std::move(songs);
    Json checks = Json::object();
    checks["passed"] = Json(failures.size() == 0);
    checks["failures"] = failures;
    rec["checks"] = std::move(checks);
    rec["pairs"] = pairs;
    rec["reason"] = Json(reason);
    rec["callers"] = callers;
    rec["migration"] = migration;
    rec["previous"] = prev ? lifecycleEntryToJson(*prev) : Json(nullptr);
    out.record = std::move(rec);
    out.table = t;
    auto& v = out.table.entries;
    v.erase(std::remove_if(v.begin(), v.end(), [&](const LifecycleEntry& x) {
                return x.recipe == e.recipe && x.version == e.version && x.useCase == e.useCase;
            }),
            v.end());
    v.push_back(e);
    std::sort(v.begin(), v.end(), [](const LifecycleEntry& a, const LifecycleEntry& b) {
        return std::tie(a.recipe, a.version, a.useCase) < std::tie(b.recipe, b.version, b.useCase);
    });
    if (v.size() > kMaxLifecycleEntries) return fail("bad_table", "entries: the table would exceed 4096 entries");
    return out;
}

}  // namespace mg::gen
