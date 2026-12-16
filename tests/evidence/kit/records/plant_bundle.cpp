// MG-1506 test helper mg_kit_plant_bundle DIR: writes one folder per case of evidence.kit_records_bundle_parts and
// evidence.kit_records_sealed_names. The good bundle comes from the product's own writer; every fault is planted here.
#include "bundle.h"
#include "cli.h"
#include "files.h"
#include "zipstore.h"

#include <iostream>
#include <string>
#include <vector>

using namespace mgevidence;

namespace {

constexpr std::size_t kPartBytes = 700;

void put(const fs::path& file, const std::string& bytes) {
    fs::create_directories(file.parent_path());
    if (!writeBytes(file, bytes)) throw std::runtime_error("cannot write " + pathToUtf8(file));
}

std::string listLine(const std::string& kind, const std::string& name, const std::string& bytes) {
    return kind + " " + sha256(bytes) + " " + name + " " + std::to_string(bytes.size()) + " bytes\n";
}

std::string partName(std::size_t i) { return "bundle.zip.part-0" + std::to_string(i); }

std::vector<std::string> split(const std::string& bundle) {
    std::vector<std::string> parts;
    for (std::size_t at = 0; at < bundle.size(); at += kPartBytes) parts.push_back(bundle.substr(at, kPartBytes));
    return parts;
}

// The folder of a split bundle as the results repository has it.
void putParts(const fs::path& dir, const std::string& bundle) {
    const auto parts = split(bundle);
    std::string list = listLine("whole", "bundle.zip", bundle);
    for (std::size_t i = 0; i < parts.size(); ++i) {
        put(dir / partName(i), parts[i]);
        list += listLine("part", partName(i), parts[i]);
    }
    put(dir / "bundle.zip.parts.sha256", list + "rejoin: copy /b the parts in order\n");
    put(dir / "bundle.zip.sha256", "sha256 " + sha256(bundle) + "\nbytes " + std::to_string(bundle.size()) + "\n");
}

// The same bundle with one entry replaced; the archive itself stays sound.
std::string withEntry(const std::string& bundle, const std::string& name, const std::string& from, const std::string& to) {
    ZipEntries entries = zipRead(bundle).first.value().entries;
    for (auto& [entry, text] : entries) {
        if (entry != name) continue;
        const std::size_t at = text.find(from);
        if (at == std::string::npos) throw std::runtime_error("not in " + name + ": " + from);
        text.replace(at, from.size(), to);
    }
    return zipStore(entries).value();
}

// The same archive, but it says that the named entry is compressed, which the reader does not accept. The name stands last
// in the directory at the end of the archive; the two bytes for the method lie 36 bytes before it.
std::string withCompressedEntry(std::string bundle, const std::string& name) {
    const std::size_t at = bundle.rfind(name);
    if (at == std::string::npos || at < 46) throw std::runtime_error("no entry " + name);
    bundle[at - 36] = 8;
    return bundle;
}

// A folder with a parts list as given and the hash file of `bundle`.
void putList(const fs::path& dir, const std::string& bundle, const std::string& list) {
    put(dir / "bundle.zip.parts.sha256", list + "rejoin: copy /b the parts in order\n");
    put(dir / "bundle.zip.sha256", "sha256 " + sha256(bundle) + "\nbytes " + std::to_string(bundle.size()) + "\n");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        const fs::path work = pathFromUtf8(argv[1]), run = work / "run";
        put(run / "songs.txt", "one song\n");
        put(run / "result.txt", "songs 1\n");
        put(run / "notes.txt", std::string(1500, 'n') + "\n");
        // bundle write writes into an existing folder (as evidence.py did), so the planted folders are made here
        fs::create_directories(work / "made");
        bundleWrite(run, work / "made" / "bundle.zip");
        const std::string bundle = readBytes(work / "made" / "bundle.zip").value();
        const std::string manifest = readBytes(work / "made" / "bundle-manifest.json").value();
        const std::string root = bundleVerify(work / "made" / "bundle.zip")["content_root"].asString();

        putParts(work / "good", bundle);
        put(work / "good" / "bundle-manifest.json", manifest);
        put(work / "good" / "README.txt", "A note for people.\n");
        putParts(work / "both", bundle);
        put(work / "both" / "bundle.zip", bundle);

        putParts(work / "part-changed", bundle);
        std::string changed = split(bundle)[1];
        changed[10] = changed[10] == 'x' ? 'y' : 'x';
        put(work / "part-changed" / partName(1), changed);

        putParts(work / "part-missing", bundle);
        fs::remove(work / "part-missing" / partName(1));

        putParts(work / "part-extra", bundle);
        put(work / "part-extra" / "bundle.zip.part-09", "not listed");

        putParts(work / "no-list", bundle);
        fs::remove(work / "no-list" / "bundle.zip.parts.sha256");

        putParts(work / "bad-line", bundle);
        put(work / "bad-line" / "bundle.zip.parts.sha256", "part of the bundle\n");

        putList(work / "no-parts", bundle, listLine("whole", "bundle.zip", bundle));
        putList(work / "empty-part", bundle, listLine("whole", "bundle.zip", bundle) + listLine("part", partName(0), ""));
        put(work / "empty-part" / partName(0), "");

        putParts(work / "inner-file", withEntry(bundle, "content/songs.txt", "one song", "two song"));
        putParts(work / "inner-root", withEntry(bundle, "bundle-manifest.json", root, std::string(64, '0')));
        putParts(work / "not-a-bundle", std::string(1000, 'z'));

        putParts(work / "record-wrong", bundle);
        put(work / "record-wrong" / "bundle.zip.sha256", "sha256 " + std::string(64, '0') + "\nbytes 1\n");
        put(work / "record-wrong" / "bundle-manifest.json", manifest + "\n");

        put(work / "only-hash" / "bundle.zip.sha256", "sha256 " + sha256(bundle) + "\nbytes 1\n");

        // A bundle with an entry that has a sealed name, and a folder with one beside it.
        put(run / "holdout-songs.txt", "sealed\n");
        fs::create_directories(work / "made-sealed");
        bundleWrite(run, work / "made-sealed" / "bundle.zip");
        const std::string withSealed = readBytes(work / "made-sealed" / "bundle.zip").value();
        putParts(work / "sealed", withSealed);
        put(work / "sealed" / "My-HoldOut" / "a.mid", "sealed");
        putParts(work / "sealed-entry", withCompressedEntry(withSealed, "content/holdout-songs.txt"));

        // Names in the parts list that only look like the sealed set. The wrong hashes would be findings if they were read.
        putList(work / "sealed-whole", bundle, "whole " + std::string(64, '0') + " my-holdout-bundle.zip 5 bytes\n");
        put(work / "sealed-whole" / "my-holdout-bundle.zip", "sealed");
        putParts(work / "sealed-part", bundle);
        const fs::path list = work / "sealed-part" / "bundle.zip.parts.sha256";
        put(list, readBytes(list).value() + "part " + std::string(64, '0') + " bundle.zip.part-holdout 5 bytes\n");
        put(work / "sealed-part" / "bundle.zip.part-holdout", "sealed");
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 3;
    }
    return 0;
}
