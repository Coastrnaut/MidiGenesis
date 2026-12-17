#pragma once
// MG-3629..3633: small file helpers shared by the experiment controller, the replay cache, the revision store and the
// experiment report. Part of mg_core: Qt-free, network-free. Every write is durable and atomic (platform::saveAtomic);
// a write-once file is placed only when its name is free and otherwise must already hold the same bytes.
#include <filesystem>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::exper {

// Reads and parses one JSON file of at most maxBytes. Codes: io.* from readLimited, json.* from the parser.
Result<Json> readJson(const std::filesystem::path& path, std::size_t maxBytes = 64u << 20);
// Canonical text (sorted keys) followed by one newline, written atomically (no backup).
Status writeJson(const std::filesystem::path& path, const Json& value);
// Places the canonical text under `path` only when nothing has that name. When the file exists it must hold the same
// bytes (io.immutable_changed otherwise). Creates the parent folder.
Status writeJsonOnce(const std::filesystem::path& path, const Json& value);
// SHA-256 (lower-case hex) of the canonical text of `value`.
std::string digestOf(const Json& value);
// SHA-256 of a file's bytes, or "" when it cannot be read.
std::string fileDigest(const std::filesystem::path& path);
// The value with one key removed (objects only); used to digest a record without its own digest field.
Json without(const Json& value, const std::string& key);

}  // namespace mg::exper
