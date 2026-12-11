// Independent NE5' endpoint (MG-1148, steer §6 NE5' slices E1 and E2).
// Standard C++20 only. Reuses the independent SMF reader, reporting pairing and SHA-256 of MG-1037
// (tests/oracles/fileformat) and the oracle JSON reader (tests/oracles/metric_family); never includes, links or copies
// product code (PROTOCOL.md, governance.oracle_independence, ne5.link_check).
#pragma once

#include <stdexcept>
#include <string>

namespace ne5 {

// A refusal: exit 7, nothing written, one "ne5: refused: <reason>" stderr line (MG-1023 table).
struct Refusal : std::runtime_error {
    explicit Refusal(const std::string& reason) : std::runtime_error(reason) {}
};

// Endpoint identity (data-model.md "Endpoint identity").
struct Identity {
    std::string binarySha256;
    std::string sourcesSha256;
    std::string endpointHash;
};

// Reads the binary named by argv[0] and mg_oracle_ne5.sources beside it; throws Refusal when either cannot be read.
Identity readIdentity(const std::string& argv0);

// Throws Refusal when any component of the path is MidiGenesis-out or r6-holdout.
void checkPath(const std::string& path, const char* what);

// --song/--out: reads the song input and its SMF, writes <out>/<song_id>.multiset.tsv (not on smf_refused) and
// <out>/<song_id>.ne5.json. Returns 0 for verdict pass, 5 for verdict fail; throws Refusal (nothing written).
int runSong(const std::string& songPath, const std::string& outDir, const Identity& id);

}  // namespace ne5
