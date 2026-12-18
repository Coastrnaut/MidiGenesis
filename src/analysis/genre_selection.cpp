// MG-3688: the genre selection table; see the header.
#include "midigenesis/analysis/genre_selection.h"

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/lead_map.h"
#include "midigenesis/analysis/must_sound.h"
#include "midigenesis/core/project.h"

namespace mg::analysis {

namespace {
Error tableError(const std::string& why) { return Error{"genre.table", "genre selection table: " + why}; }
}  // namespace

Result<Json> genreSelection(std::string_view genre) {
    const auto text = embeddedResource(kGenreTableId);
    if (text.empty()) return tableError("the build carries no factory.genre.selection resource");
    auto parsed = Json::parse(text);
    if (!parsed.ok() || parsed.value()["schema"].asString() != kGenreTableSchema || !parsed.value()["genres"].isObject())
        return tableError("not an mg.genre_selection/1 document");
    const Json& table = parsed.value();
    const Json& genres = table["genres"];
    if (!genres.contains(std::string(genre))) {
        std::string known;
        for (const auto& [name, unused] : genres.asObject()) known += (known.empty() ? "" : ", ") + name;
        return Error{"genre.unknown", "unknown genre '" + std::string(genre) + "' (known: " + known + ")"};
    }
    const Json& row = genres[std::string(genre)];
    for (const char* k : {"dialect", "weights", "weights_version", "judge_profile"})
        if (!row[k].isString() || row[k].asString().empty()) return tableError(std::string(genre) + " has no " + k);
    const auto profile = weightProfileFor(row["weights"].asString());
    if (!profile.ok()) return tableError(std::string(genre) + " names an unknown weight profile " + row["weights"].asString());
    if (profileVersion(profile.value()) != row["weights_version"].asString())
        return tableError(std::string(genre) + " weights_version " + row["weights_version"].asString() + " differs from the product's " +
                          profileVersion(profile.value()));
    if (!row["keymap"].isString()) return Error{"genre.no_keymap", "genre " + std::string(genre) + " has no pinned kit keymap"};
    const auto keymapText = embeddedResource(row["keymap"].asString());
    if (keymapText.empty()) return tableError(std::string(genre) + " names keymap " + row["keymap"].asString() + ", which the build does not carry");
    const auto keymap = sound::readKeymap(keymapText);  // keymap_sha256 is the map's fingerprint, as every sound record names it
    if (!keymap.ok()) return tableError(std::string(genre) + " keymap: " + keymap.error().message);
    return Json(JsonObject{{"genre", std::string(genre)}, {"table_version", table["version"]}, {"dialect", row["dialect"]},
        {"weights", row["weights"]}, {"weights_version", row["weights_version"]}, {"judge_profile", row["judge_profile"]},
        {"keymap", row["keymap"]}, {"keymap_sha256", keymap.value().sha256}});
}

std::string selectionKeymapText(const Json& selection) { return embeddedResource(selection["keymap"].asString()); }

}  // namespace mg::analysis
