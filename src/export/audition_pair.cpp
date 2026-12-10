// MG-1071 audition pair files (see audition_pair.h).
#include "midigenesis/export/audition_pair.h"

#include <filesystem>
#include <system_error>

#include "midigenesis/midi/smf.h"

namespace mg::exporter {
namespace {

namespace fs = std::filesystem;

bool nonEmptyDir(const fs::path& p) {
    std::error_code ec;
    if (!fs::exists(p, ec)) return false;
    if (!fs::is_directory(p, ec)) return true;
    return fs::directory_iterator(p, ec) != fs::directory_iterator();
}

Status writeText(const fs::path& p, const std::string& text) {
    return midi::writeFileAtomic(p.string(), std::vector<std::uint8_t>(text.begin(), text.end()));
}

}  // namespace

Status writeAuditionPair(const gen::motif::AuditionPair& pair, const std::string& outDir) {
    const fs::path out(outDir), listen = out / "listen", key = out / "key";
    if (nonEmptyDir(listen) || nonEmptyDir(key))
        return Status::fail("export.audition.exists", "an audition pair already exists in " + outDir + "; nothing was overwritten");
    std::error_code ec;
    fs::create_directories(listen, ec);
    if (ec) return Status::fail("export.audition.io", "cannot create " + listen.string() + ": " + ec.message());
    fs::create_directories(key, ec);
    if (ec) return Status::fail("export.audition.io", "cannot create " + key.string() + ": " + ec.message());
    if (auto st = midi::writeFileAtomic((listen / "A.mid").string(), midi::writeSmf(midi::compositionToSmf(pair.a))); !st) return st;
    if (auto st = midi::writeFileAtomic((listen / "B.mid").string(), midi::writeSmf(midi::compositionToSmf(pair.b))); !st) return st;
    if (auto st = writeText(listen / "form.txt",
                            "Listen to A.mid and B.mid (same source, same length).\n"
                            "Which do you prefer? Write one of: A, B, tie, neither\n"
                            "answer:\n");
        !st)
        return st;
    const bool repFirst = pair.order == "repetition_first";
    const std::string json = std::string("{\n  \"order\": \"") + pair.order + "\",\n  \"seed\": " + std::to_string(pair.seed) +
                             ",\n  \"a\": \"" + (repFirst ? "repetition" : "variation") + "\",\n  \"b\": \"" +
                             (repFirst ? "variation" : "repetition") + "\",\n  \"length_ticks\": " + std::to_string(pair.lengthTicks) + "\n}\n";
    return writeText(key / "key.json", json);
}

}  // namespace mg::exporter
