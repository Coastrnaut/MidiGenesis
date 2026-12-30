// MG-4123: studio lyric fit -- fit marked words to a part's existing notes (the MG-1476 setter) and keep them in the
// song as one version (contracts: specs/4123-mg-4123-words-fitted-to-existing-melody/contracts/lyric-fit.md). Every
// note, chord, section and part setting stays; only metadata "lyric.track.<id>" changes. Offline, no provider.
#include <string>
#include <utility>

#include "studio_core.h"

#include "midigenesis/generators/lyric_fit.h"
#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/workspace/document_bridge.h"

namespace mg::studio {
namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<Json> lyricError(const Error& e) { return Result<Json>::fail("studio.validation.lyric", e.message + "; nothing was written"); }

Json fitJson(const gen::LyricFit& fit) {
    Json out = Json::object();
    out["track"] = Json(static_cast<std::int64_t>(fit.track));
    out["name"] = fit.name;
    out["set"] = Json(static_cast<std::int64_t>(fit.set));
    out["left_out"] = Json(static_cast<std::int64_t>(fit.leftOut));
    Json left = Json::array();
    for (const auto& t : fit.leftOutText) left.push(Json(t));
    out["left_out_text"] = left;
    out["stressed"] = Json(static_cast<std::int64_t>(fit.stressed));
    out["stressed_on_strong"] = Json(static_cast<std::int64_t>(fit.stressedOnStrong));
    if (fit.share) out["share"] = Json(*fit.share);
    out["stress_marks"] = Json(fit.stressMarks);
    Json groups = Json::array();
    for (const auto& g : fit.groups) {
        Json j = Json::object();
        j["text"] = g.text;
        j["stressed"] = Json(g.stressed);
        j["bar"] = Json(static_cast<std::int64_t>(g.bar));
        j["notes"] = Json(static_cast<std::int64_t>(g.notes));
        j["tick"] = Json(static_cast<std::int64_t>(g.tick));
        groups.push(std::move(j));
    }
    out["groups"] = groups;
    std::string text;
    for (const auto& line : fit.lines()) text += line + "\n";
    out["text"] = text;
    return out;
}

Result<Json> cmdLyricFit(Invocation& inv) {
    const Json& track = inv.params["track"];
    const Json& words = inv.params["lyrics"];
    if (!track.isString() || track.asString().empty() || !words.isString() || words.asString().empty())
        return Result<Json>::fail("studio.usage.lyric", "give --track ID and --lyrics TEXT (syllables split by '-', a stressed one led by ')");
    StableId id = 0;
    for (char ch : track.asString()) {
        if (ch < '0' || ch > '9' || id > 1'000'000'000'000ULL)
            return Result<Json>::fail("studio.usage.lyric", "--track must be a part id (a whole number); nothing was written");
        id = id * 10 + static_cast<StableId>(ch - '0');
    }
    if (!inv.dryRun && !inv.baseRevision)
        return Result<Json>::fail("studio.usage.base_revision", "give --base-revision ID, the head you reviewed (or --dry-run); nothing was written");
    auto head = inv.service.snapshot(inv.branch());
    if (!head.ok()) return Result<Json>(head.error());
    Composition work = head->envelope.score;
    auto fit = gen::fitLyricToTrack(work, id, words.asString());
    if (!fit.ok()) return lyricError(fit.error());
    Json out = fitJson(fit.value());
    const std::string label = "words fitted to part " + std::to_string(id) + " (studio cli)";
    auto env = ws::envelopeWithScore(head->envelope, std::move(work), "manual edit: " + label);
    if (!env.ok()) return Result<Json>(env.error());
    ws::ChangeRequest req;
    req.branch = inv.branch();
    req.baseToken = head->token.str();
    req.kind = ws::gestureKind(head->envelope, env.value().score);
    req.proposed = std::move(env).take();
    req.reason = label;
    auto c = inv.service.commit(req, ws::Actor::cli(inv.allowLockOverride, ws::detectedCliDriver()));
    if (!c.ok()) return Result<Json>(c.error());
    auto snap = inv.service.snapshotAt(c->revision.str());
    if (!snap.ok()) return Result<Json>(snap.error());
    if (!inv.dryRun) {  // MG-5347: a dry run committed into the scratch copy; its version leads nowhere, its hashes are the real ones
        out["revision"] = c->revision.str();
        out["token"] = c->token.str();
        out["sequence"] = Json(c->sequence);
    }
    out["content_hash"] = snap->revision.envelopeHash;
    out["score_hash"] = snap->revision.scoreHash;
    return out;
}

bool alwaysWrites(const Json&) { return true; }

}  // namespace

void addLyricCommands(Registry& r) {
    CommandRow row{"lyric fit",
                   "fit marked words (--lyrics TEXT: syllables split by '-', a stressed one led by ') to the notes of one part (--track ID) "
                   "and keep them in the song as one version; every note stays as it is; shows the stress share and the left-out "
                   "syllables (needs --base-revision unless --dry-run)",
                   alwaysWrites, false, {0, 1, 2, 3, 4, 5, 7}, cmdLyricFit};
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": ["track", "lyrics"], "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch name or id, default main"},
        "track": {"type": "string", "minLength": 1, "maxLength": 20, "description": "id of the part"},
        "lyrics": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the marked words"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["track", "name", "set", "left_out", "left_out_text", "stressed",
        "stressed_on_strong", "stress_marks", "groups", "text"], "properties": {
        "track": {"type": "integer"}, "name": {"type": "string"}, "set": {"type": "integer"}, "left_out": {"type": "integer"},
        "left_out_text": {"type": "array", "items": {"type": "string"}}, "stressed": {"type": "integer"},
        "stressed_on_strong": {"type": "integer"}, "share": {"type": "number", "description": "absent when no set syllable is stressed"},
        "stress_marks": {"type": "boolean"},
        "groups": {"type": "array", "items": {"type": "object", "required": ["text", "stressed", "bar", "notes", "tick"], "properties": {
            "text": {"type": "string"}, "stressed": {"type": "boolean"}, "bar": {"type": "integer", "description": "1-based bar of the first note"},
            "notes": {"type": "integer"}, "tick": {"type": "integer"}}}},
        "text": {"type": "string", "description": "the report lines"},
        "revision": {"type": "string", "description": "the new version; absent on a dry run, as are token and sequence"},
        "token": {"type": "string"}, "sequence": {"type": "integer"}, "content_hash": {"type": "string"}, "score_hash": {"type": "string"}}})js");
    c.sideEffect = "write";
    c.baseRevision = "required";
    c.examples = {{{"studio", "lyric", "fit", "--track", "999999", "--lyrics", "'ev-ery 'night", "--input", "{song}", "--dry-run", "--json"}, 5,
                   "a part id the song does not have is refused (studio.validation.lyric); nothing is written"}};
    row.catalog = std::move(c);
    row.printsText = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
