#pragma once
// MG-3449: before imported or third-party material is sent to a provider, the person confirms they may send it.
// A song read from a MIDI file or a song text (metadata `source` = `smf-import` or `song-text-import`, MG-1060/MG-3545)
// is imported material. The verb panel asks the person once per send (default No); a Yes puts a Confirmation on the
// request. Every verb transport runs checkSend first and refuses an imported request without a matching confirmation
// before any provider call; the sending transport then writes one `mg.send_rights/1` line to `send-rights.jsonl` beside
// its call records. Separate from cloud consent: no consent file or call record changes. Qt-free, no network.
// Contract: specs/3449-mg-3449-send-rights-prompt/contracts/send-rights.md.
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::ai::sendrights {

inline constexpr const char* kSchema = "mg.send_rights/1";
inline constexpr const char* kStatementVersion = "send-rights-v1";
inline constexpr const char* kFileName = "send-rights.jsonl";
inline constexpr const char* kDeclinedCode = "send.rights_declined";
inline constexpr const char* kUnconfirmedCode = "send.rights_unconfirmed";
inline constexpr const char* kRecordFailedCode = "send.rights_record_failed";

// The material a request carries. origin "" = the person's own (or no song); else the import source.
struct Material {
    std::string origin;
    std::string scoreHash;
    bool imported() const { return !origin.empty(); }
};

// The person's Yes for one request.
struct Confirmation {
    std::string requestTextSha256;
    std::string statementVersion = kStatementVersion;
    std::int64_t at = 0;  // Unix seconds
};

// null song: own material (Create sends no notes).
Material materialOf(const Composition* song, const std::string& scoreHash = {});

// ok for own material; for imported material ok only when the confirmation names this request's text sha256 and the
// current statement version; else send.rights_unconfirmed.
Status checkSend(const Material& material, const std::optional<Confirmation>& confirmation, std::string_view requestTextSha256);

// The record line (keys in contract order); holds no notes, no request text and no key.
Json recordLine(const Material& material, const Confirmation& confirmation, const std::string& routeLabel);

// Appends recordLine + "\n" durably to dir/send-rights.jsonl (creating dir); failure: send.rights_record_failed.
Status appendRecord(const std::filesystem::path& dir, const Material& material, const Confirmation& confirmation,
                    const std::string& routeLabel);

// The question shown to the person (plain text, statement send-rights-v1).
std::string questionText(const Material& material, const std::string& routeLabel, const std::string& songName);

}  // namespace mg::ai::sendrights
