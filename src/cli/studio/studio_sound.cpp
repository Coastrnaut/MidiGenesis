// MG-3678: studio sound check (owner decisions 140 and 141 in the product core, analysis/must_sound.h). Reports by
// default (exit 0 with the verdict object, also when a guard fails); --enforce refuses (exit 7) a fail or pending status.
// Reads files only: no provider, no network, nothing written. Contract: specs/3678-mg-3678-core-must-sound/contracts/.
// MCP: none on purpose (host files by path; the MCP server exposes no file-system tools), so it is CLI-only.
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/must_sound.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/midi/note_events.h"
#include "midigenesis/midi/smf.h"

namespace mg::studio {

namespace {

namespace snd = analysis::sound;
using R = Result<Json>;

const char* kUsage =
    "usage: studio sound check CANDIDATE.mid [CHAIN.mid ...] [--parent PARENT.mid] [--original O.mid] [--keymap KIT.json | --keymap-profile industrial] "
    "[--proven CELLS.json] [--report-only] [--enforce]";

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<std::vector<std::uint8_t>> bytesOf(const std::string& path, const char* what) {
    auto b = midi::readFileBytes(pathToUtf8(pathFromUtf8(path)));
    if (!b) return Error{"studio.io.sound", std::string("cannot read ") + what + ": " + path};
    return b.value();
}

Result<std::vector<midi::NoteEvent>> eventsOf(const std::string& path, const char* what) {
    auto b = bytesOf(path, what);
    if (!b) return b.error();
    auto ev = midi::noteEvents(b.value());
    if (!ev) return Error{"studio.io.sound", std::string(what) + " is not a readable Standard MIDI File: " + path};
    return ev.value();
}

R cmdSoundCheck(Invocation& inv) {
    const Json& args = inv.params["args"];
    if (!args.isArray() || args.size() < 1) return R::fail("studio.usage.sound", kUsage);
    std::vector<std::string> files;
    for (const auto& a : args.asArray()) files.push_back(a.asString());
    const std::string parentPath = inv.params["parent"].asString(), originalPath = inv.params["original"].asString();
    if (files.size() > 1 && (parentPath.empty() || originalPath.empty()))
        return R::fail("studio.usage.sound", std::string("chain files need --parent and --original; ") + kUsage);
    if (parentPath.empty() && !originalPath.empty()) return R::fail("studio.usage.sound", std::string("--original needs --parent; ") + kUsage);
    const bool reportOnly = inv.params["report_only"].asBool(), enforce = inv.params["enforce"].asBool();

    std::optional<snd::Keymap> keymap;
    const std::string profile = inv.params["keymap_profile"].asString();  // MG-3685
    if (!profile.empty() && !inv.params["keymap"].asString().empty())
        return R::fail("studio.usage.sound", std::string("give --keymap or --keymap-profile, not both; ") + kUsage);
    if (!profile.empty()) {
        auto km = snd::profileKeymap(profile);
        if (!km) return R::fail("studio.usage.sound_keymap", km.error().message);
        keymap = std::move(km.value());
    }
    if (const std::string kp = inv.params["keymap"].asString(); !kp.empty()) {
        auto b = bytesOf(kp, "the key map");
        if (!b) return R(b.error());
        auto km = snd::readKeymap(std::string(b.value().begin(), b.value().end()));
        if (!km) return R::fail("studio.usage.sound_keymap", km.error().message);
        keymap = std::move(km.value());
    }
    std::vector<snd::ProvenCell> proven;
    if (const std::string pp = inv.params["proven"].asString(); !pp.empty()) {
        auto b = bytesOf(pp, "the proven cells");
        if (!b) return R(b.error());
        auto j = Json::parse(std::string(b.value().begin(), b.value().end()));
        if (!j) return R::fail("studio.usage.sound", "the proven cells are not JSON: " + j.error().message);
        auto cells = snd::readProven(j.value());
        if (!cells) return R::fail("studio.usage.sound", cells.error().message);
        proven = std::move(cells.value());
    }
    auto cand = eventsOf(files[0], "the candidate MIDI");
    if (!cand) return R(cand.error());

    JsonObject out;
    out["schema"] = snd::kCheckSchema;
    out["keymap_sha256"] = keymap ? Json(keymap->sha256) : Json();
    out["keymap_sources"] = keymap ? keymap->sources : Json();
    if (!profile.empty()) out["keymap_profile"] = profile;
    const std::string unused = keymap ? snd::keymapUnused(*keymap, cand.value()) : std::string();  // MG-4847
    if (!unused.empty()) out["keymap_unused"] = unused;
    if (parentPath.empty()) {
        out["mode"] = "absolute";
        out["absolute"] = keymap ? snd::absoluteSound(*keymap, cand.value()) : Json();
    } else {
        out["mode"] = "relative";
        auto parent = eventsOf(parentPath, "the parent MIDI");
        if (!parent) return R(parent.error());
        std::optional<std::vector<midi::NoteEvent>> original;
        if (!originalPath.empty()) {
            auto o = eventsOf(originalPath, "the original MIDI");
            if (!o) return R(o.error());
            original = std::move(o.value());
        }
        std::vector<std::vector<midi::NoteEvent>> chain;
        for (std::size_t i = 1; i < files.size(); ++i) {
            auto c = eventsOf(files[i], "a chain MIDI");
            if (!c) return R(c.error());
            chain.push_back(std::move(c.value()));
        }
        out["silent"] = keymap ? snd::silentNew(*keymap, cand.value(), parent.value(), original ? &*original : nullptr, chain,
                                                reportOnly, proven)
                               : Json();
        // Decision 141 is measured against O (the parent when no O is given), with or without a key map.
        out["lengths"] = snd::lengthCheck(cand.value(), original ? *original : parent.value(), reportOnly, proven,
                                          keymap ? &*keymap : nullptr);
    }
    const std::string status = snd::soundStatus(Json(out));
    out["status"] = status;
    out["outcome"] = status;
    if (!keymap) out["reason"] = "no keymap";
    else if (!unused.empty()) out["reason"] = unused;
    out["report_only"] = reportOnly;
    if (enforce && status != "pass") {
        inv.errorResult = Json(out);
        return R::fail("studio.refused.sound", "sound check " + status + (!keymap ? " (no keymap)" : unused.empty() ? "" : " (" + unused + ")"));
    }
    return Json(out);
}

CatalogInfo soundCheckCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 64, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "the candidate MIDI, then (relative mode) the chain from O up to but not including the parent, O first"},
        "parent": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the real parent MIDI (relative mode, decisions 140 and 141); without it each note's own key state is checked (absolute mode)"},
        "original": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "O, the original MIDI (relative mode)"},
        "keymap": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the render setup's kit key map (mg.kit.keymap/1); without it the status is pending, never pass"},
        "keymap_profile": {"type": "string", "enum": ["industrial"], "description": "MG-3685: the pinned key map of a genre profile (industrial: kit full5, the album-1 render kit), instead of --keymap"},
        "proven": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "cells an MG-3608 receipt proves audible: [{track, key, velocity, cc7, cc11, gate_ticks}]"},
        "report_only": {"type": "boolean", "description": "mark the sections non-blocking (diagnostics); counts and status unchanged"},
        "enforce": {"type": "boolean", "description": "refuse (exit 7) a fail or pending status"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["outcome", "schema", "status", "mode", "report_only"], "properties": {
        "outcome": {"type": "string", "enum": ["pass", "fail", "pending"]}, "schema": {"type": "string", "enum": ["mg.sound.check/1"]}, "status": {"type": "string", "enum": ["pass", "fail", "pending"]},
        "mode": {"type": "string", "enum": ["relative", "absolute"]}, "reason": {"type": "string"},
        "report_only": {"type": "boolean"}, "lengths": {"type": "object"}, "keymap_profile": {"type": "string"}}})json");
    // keymap_sha256 (string or null), keymap_sources, silent and absolute (object or null) are always written but left
    // out of the schema: the catalog's schema subset has one type per property.
    c.outcomes = {"pass", "fail", "pending"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "sound", "check", "--json"}, 2, "without a candidate is studio.usage.sound"}};
    return c;
}

}  // namespace

void addSoundCommands(Registry& r) {
    CommandRow check{"sound check", "decisions 140 and 141 in the product: newly silent, unknown or unresolved notes against a kit key map, and notes shorter than O's lane minimum (MG-3678)",
                     nullptr, false, {0, 1, 2, 3, 7}, cmdSoundCheck};
    check.catalog = soundCheckCatalog();
    check.songOptional = true;
    r.add(std::move(check));
}

}  // namespace mg::studio
