// mg_oracle_ne5: independent NE5' endpoint (MG-1148, contracts/ne5-cli.md of the spec).
//   mg_oracle_ne5 --identity
//   mg_oracle_ne5 --song <song.json> --out <dir>
// Exit codes (MG-1023 table): 0 verdict pass, 5 verdict fail (reports written), 2 usage, 7 refusal (nothing written),
// 1 internal error only. Each of 2 and 7 prints one "ne5: refused: <reason>" stderr line.
// Independence rule: standard library and independent oracle sources only (PROTOCOL.md).
#include <exception>
#include <iostream>
#include <string>

#include "ne5.h"

namespace {

int usage(const std::string& reason) {
    std::cerr << "ne5: refused: " << reason
              << " (usage: mg_oracle_ne5 --identity | mg_oracle_ne5 --song <song.json> --out <dir>)\n";
    return 2;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        if (argc < 2) return usage("no arguments");
        const std::string argv0 = argv[0] ? argv[0] : "";
        const std::string first = argv[1];
        if (first == "--identity") {
            if (argc != 2) return usage("--identity takes no further arguments");
            const ne5::Identity id = ne5::readIdentity(argv0);
            std::cout << "binary_sha256=" << id.binarySha256 << "\nsources_sha256=" << id.sourcesSha256
                      << "\nendpoint_hash=" << id.endpointHash << "\n";
            return 0;
        }
        std::string song, out;
        for (int i = 1; i < argc; ++i) {
            const std::string a = argv[i];
            if ((a == "--song" || a == "--out") && i + 1 < argc) {
                (a == "--song" ? song : out) = argv[++i];
            } else {
                return usage("unknown or incomplete argument " + a);
            }
        }
        if (song.empty()) return usage("--song is missing");
        if (out.empty()) return usage("--out is missing");
        ne5::checkPath(song, "song");
        ne5::checkPath(out, "output");
        const ne5::Identity id = ne5::readIdentity(argv0);
        return ne5::runSong(song, out, id);
    } catch (const ne5::Refusal& r) {
        std::cerr << "ne5: refused: " << r.what() << "\n";
        return 7;
    } catch (const std::exception& e) {
        std::cerr << "ne5: internal error: " << e.what() << "\n";
        return 1;
    }
}
