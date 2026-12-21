// MG-3449 send rights confirmation (see include/midigenesis/ai/send_rights.h).
#include "midigenesis/ai/send_rights.h"

#include <system_error>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/provenance_rights.h"

namespace mg::ai::sendrights {

Material materialOf(const Composition* song, const std::string& scoreHash) {
    Material m;
    if (!song || !readFromFile(*song)) return m;
    m.origin = song->metadata.at(kSourceKey);
    m.scoreHash = scoreHash;
    return m;
}

Status checkSend(const Material& material, const std::optional<Confirmation>& confirmation, std::string_view requestTextSha256) {
    if (!material.imported()) return okStatus();
    if (!confirmation || requestTextSha256.empty() || confirmation->requestTextSha256 != requestTextSha256 ||
        confirmation->statementVersion != kStatementVersion)
        return Status::fail(kUnconfirmedCode,
                            "this song was imported from a file and the person has not confirmed they may send it; nothing was sent");
    return okStatus();
}

Json recordLine(const Material& material, const Confirmation& confirmation, const std::string& routeLabel) {
    JsonObject o{{"schema", Json(std::string(kSchema))},
                 {"origin", Json(material.origin)},
                 {"score_hash", Json(material.scoreHash)},
                 {"request_sha256", Json(confirmation.requestTextSha256)},
                 {"statement", Json(confirmation.statementVersion)},
                 {"route", Json(routeLabel)},
                 {"at", Json(confirmation.at)}};
    return Json(std::move(o));
}

Status appendRecord(const std::filesystem::path& dir, const Material& material, const Confirmation& confirmation,
                    const std::string& routeLabel) {
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    auto s = platform::appendDurable(dir / kFileName, recordLine(material, confirmation, routeLabel).dump() + "\n");
    if (!s.ok()) return Status::fail(kRecordFailedCode, "the send confirmation could not be saved (" + s.error().message + "); nothing was sent");
    return okStatus();
}

std::string questionText(const Material& material, const std::string& routeLabel, const std::string& songName) {
    const std::string from = material.origin == "song-text-import" ? "a song text" : "a MIDI file";
    return "The song \"" + songName + "\" was imported from " + from +
           ". It may hold material that someone else made.\n\nDo you have the right to send this imported material to " + routeLabel +
           "?\n\nNothing is sent unless you choose Yes. You are asked again for each send.";
}

}  // namespace mg::ai::sendrights
