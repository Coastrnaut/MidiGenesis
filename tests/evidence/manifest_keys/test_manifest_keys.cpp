// MG-2008 evidence.manifest_forward_slashes: no file name in a manifest has a backslash. The run folder is given with the
// separators of the system (backslashes on Windows) and its files lie three folders deep. Checked: the record of a stage's
// files by path, and bundle-manifest.json as it lies on disk. Planted: the same rule refuses a manifest with the system's
// own form of a name. Usage: mg_evidence_manifest_keys_test WORK-FOLDER (own folder, emptied first). Offline.
#include "bundle.h"
#include "files.h"
#include "journal.h"

#include <cstdio>
#include <exception>
#include <set>
#include <string>

using namespace mgevidence;
using mg::Json;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL: %s\n", what.c_str());
}

// The file names of a manifest: the keys of {path: sha256}, or "path" of every row of "files".
std::set<std::string> namesOf(const Json& manifest) {
    std::set<std::string> out;
    if (manifest.contains("files")) {
        for (const auto& row : manifest["files"].asArray()) out.insert(row["path"].asString());
    } else {
        for (const auto& [name, hash] : manifest.asObject()) out.insert(name);
    }
    return out;
}
bool forwardOnly(const Json& manifest) {
    for (const auto& n : namesOf(manifest))
        if (n.find('\\') != std::string::npos) return false;
    return true;
}

void run(const fs::path& work) {
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::path run = work / "run" / "dev-1";
    run.make_preferred();
    fs::path deep = run / "results" / "E-01" / "songs" / "a.txt";
    deep.make_preferred();
    fs::create_directories(deep.parent_path());
    check(writeBytes(deep, "one\n") && writeBytes(run / "summary.txt", "two\n"), "the run folder cannot be written");
#ifdef _WIN32
    check(deep.string().find('\\') != std::string::npos, "the folder was not given with backslashes");
#endif

    const Json record = runall::outputsOf(run, runall::filesUnder(run));
    check(namesOf(record) == std::set<std::string>{"results/E-01/songs/a.txt", "summary.txt"}, "the record names other files: " + record.dump());
    check(forwardOnly(record), "the record has a backslash in a name: " + record.dump());

    const fs::path out = (work / "bundle" / "bundle.zip").make_preferred();
    fs::create_directories(out.parent_path());
    bundleWrite(run, out);
    const auto text = readBytes(out.parent_path() / "bundle-manifest.json");
    check(text.has_value(), "no bundle-manifest.json");
    if (!text) return;
    const auto manifest = Json::parse(*text);
    check(manifest.ok(), "bundle-manifest.json is not readable");
    if (!manifest.ok()) return;
    const auto names = namesOf(manifest.value());
    check(names.count("content/results/E-01/songs/a.txt") == 1 && names.count("content/summary.txt") == 1, "the bundle manifest names other files: " + *text);
    check(forwardOnly(manifest.value()), "the bundle manifest has a backslash in a name: " + *text);

    Json keyed = Json::object();
    keyed["results\\E-01\\songs\\a.txt"] = Json("0");
    check(!forwardOnly(keyed), "planted: a key with backslashes passes");
    Json rows = Json::array(), row = Json::object(), listed = Json::object();
    row["path"] = Json("content\\summary.txt");
    rows.push(row);
    listed["files"] = rows;
    check(!forwardOnly(listed), "planted: a row with a backslash passes");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        run(pathFromUtf8(argv[1]));
    } catch (const std::exception& e) {
        check(false, std::string("exception: ") + e.what());
    }
    if (failures == 0) std::printf("manifest_keys: OK\n");
    return failures ? 1 : 0;
}
