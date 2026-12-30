// MG-1041 amendment 001: a replace that is stopped for real. A child process (this same test program) replaces a bundle
// and ends itself at a chosen step with platform::terminateNow: no destructor, no clean-up, as a kill would do. The
// parent then looks at the folder and exports again. Process ends only; a power cut is not simulated.
#include "bundle_interrupted_cases.h"

#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/song.h"
#include "subprocess.h"

namespace bundle_interrupted {

namespace {
namespace fs = std::filesystem;
using namespace mg;

constexpr int kStopCode = 41;
// Two tokens of the exporter's form, and the folder names a person might type.
const char* const kPreviousOne = "song.previous-1a2b-123456789abc-1";
const char* const kPreviousTwo = "song.previous-1a2b-123456789abd-2";

using Files = std::map<std::string, std::string>;  // relative path -> SHA-256; folders are listed with an empty hash

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

void writeAll(const fs::path& p, const std::string& text) {
    std::ofstream out(p, std::ios::binary);
    out << text;
}

// What macOS writes beside a file on a volume without its file rights: the mark of the AppleDouble format, its version, the rest.
const std::string kMacHiddenFile = std::string("\x00\x05\x16\x07\x00\x02\x00\x00", 8) + "Mac OS X        ";

Files tree(const fs::path& dir) {
    Files files;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return files;
    for (const auto& e : fs::recursive_directory_iterator(dir)) {
        const std::string name = pathToGenericUtf8(fs::relative(e.path(), dir));
        files[name] = e.is_regular_file() ? sha256Hex(readAll(e.path())) : std::string();
    }
    return files;
}

// The folders directly in `parent` whose name has `mark`.
std::vector<fs::path> marked(const fs::path& parent, const std::string& mark) {
    std::vector<fs::path> found;
    for (const auto& e : fs::directory_iterator(parent))
        if (pathToUtf8(e.path().filename()).find(mark) != std::string::npos) found.push_back(e.path());
    return found;
}

// Two revisions that differ in every musical file: other style, seed and form.
Composition revision(bool second) {
    gen::ComposeRequest r;
    r.title = second ? "Second revision" : "First revision";
    r.preset = second ? "lofi_hiphop" : "synthwave";
    r.seed = second ? 2042 : 1041;
    r.form = second ? "verse:4,chorus:4" : "intro:2,verse:4";
    auto c = gen::composeSong(r);
    if (!c) throw std::runtime_error("composeSong: " + c.error().message);
    return c.value();
}

exporter::BundleOptions options(bool replace) {
    exporter::BundleOptions bo;
    bo.renderAudio = false;
    bo.includeVariations = false;
    bo.replace = replace;
    return bo;
}

Result<exporter::BundleResult> exportSong(const fs::path& parent, const Composition& c, bool replace) {
    return exporter::exportBundle(c, nullptr, pathToUtf8(parent), "song", options(replace));
}

template <class T>
std::string codeOf(const Result<T>& r) {
    return r ? std::string("ok") : r.error().code;
}

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

std::string allNotes(const Result<exporter::BundleResult>& r) {
    if (!r) return r.error().message;
    std::string text;
    for (const auto& n : r.value().notes) text += n + "\n";
    return text;
}

// Renders normally and, while the export is still writing, a person's folder appears at the target.
class PlantsFolder final : public exporter::SynthBackend {
public:
    explicit PlantsFolder(fs::path folder) : folder_(std::move(folder)) {}
    std::string name() const override { return exporter::OscillatorBackend().name(); }
    bool available(std::string* = nullptr) const override { return true; }
    Result<audio::Buffer> render(const Composition& c, const audio::RenderOptions& opt) const override {
        fs::create_directories(folder_);
        writeAll(folder_ / "mine.txt", "my recordings");
        return audio::render(c, opt);
    }

private:
    fs::path folder_;
};

mgh::RunSpec childSpec(const std::string& runner, const fs::path& parent, const char* step, const char* action) {
    mgh::RunSpec spec;
    spec.program = runner;
    spec.args = {"bundle_safety_check", "--child", step, action, pathToUtf8(parent)};
    spec.timeoutSeconds = 120.0;
    return spec;
}

// Runs the child until it ends itself at `step`.
std::string stopAt(const std::string& runner, const fs::path& parent, const char* step) {
    const mgh::RunResult r = mgh::run(childSpec(runner, parent, step, "stop"));
    if (r.exitCode == kStopCode && !r.timedOut) return " child_stopped";
    std::cout << "child at " << step << ": exit " << r.exitCode << "\n" << r.out << r.err << "\n";
    return " child_not_stopped";
}

// A fresh folder; with `old`, it holds the first revision as the bundle "song".
fs::path folderWith(const fs::path& root, const char* name, const Composition* old) {
    const fs::path parent = root / name;
    fs::create_directories(parent);
    if (old && !exportSong(parent, *old, false)) throw std::runtime_error(std::string(name) + ": first export failed");
    return parent;
}

std::string countOf(const fs::path& parent, const std::string& mark, const std::string& word) {
    const std::size_t n = marked(parent, mark).size();
    return n == 1 ? " one_" + word : " " + std::to_string(n) + "_" + word;
}
}  // namespace

int runChild(int argc, char** argv) {
    if (argc != 5) return 2;
    const std::string step = argv[2];
    const bool stop = std::string(argv[3]) == "stop";
    exporter::BundleOptions bo = options(true);
    bo.onSwapStep = [&](const char* at) {
        if (step != at) return;
        if (stop) platform::terminateNow(kStopCode);
        std::cout << "waiting" << std::endl;
        std::string line;
        std::getline(std::cin, line);
    };
    const auto r = exporter::exportBundle(revision(true), nullptr, argv[4], "song", bo);
    std::cout << codeOf(r) << std::endl;
    return r ? 0 : 1;
}

void runCases(const std::string& runner, const fs::path& root, std::vector<std::string>& got) {
    const Composition first = revision(false), second = revision(true);
    const Files oldFiles = tree(folderWith(root, "reference_first", &first) / "song");
    const Files newFiles = tree(folderWith(root, "reference_second", &second) / "song");

    // A stop before the first move: the old bundle never left its place.
    {
        const fs::path p = folderWith(root, "before", &first);
        const std::string child = stopAt(runner, p, "before_moves");
        got.push_back("stopped_before_moves" + child + (tree(p / "song") == oldFiles ? " old_at_target" : " old_changed") + countOf(p, ".partial-", "partial"));
        const auto next = exportSong(p, second, true);
        got.push_back("stopped_before_moves_next " + codeOf(next) + (tree(p / "song") == newFiles ? " new_at_target" : " not_new") + (allNotes(next).empty() ? " no_notes" : " notes"));
    }
    // A stop between the moves: the next export puts the old bundle back. Without a replace choice it then refuses.
    {
        const fs::path p = folderWith(root, "between", &first);
        const std::string child = stopAt(runner, p, "between_moves");
        got.push_back("stopped_between_moves" + child + (fs::exists(p / "song") ? " target_exists" : " target_missing") + countOf(p, ".previous-", "previous"));
        const auto refused = exportSong(p, second, false);
        got.push_back("put_back_without_replace " + codeOf(refused) + (tree(p / "song") == oldFiles ? " old_byte_for_byte" : " old_changed") +
                      (has(allNotes(refused), "was put back") ? " says_put_back" : " silent") + (marked(p, ".previous-").empty() ? " no_previous" : " previous_left"));
    }
    // The same stop, and the next export has the replace choice.
    {
        const fs::path p = folderWith(root, "between_replace", &first);
        (void)stopAt(runner, p, "between_moves");
        const auto next = exportSong(p, second, true);
        got.push_back("put_back_then_replace " + codeOf(next) + (tree(p / "song") == newFiles ? " new_at_target" : " not_new") +
                      (has(allNotes(next), "was put back") ? " says_put_back" : " silent") + (has(allNotes(next), "was put back and then replaced") ? " and_replaced" : "") + (marked(p, ".previous-").empty() ? " no_previous" : " previous_left"));
    }
    // The same stop, and the next export fails while writing: the old bundle is in place and the error says so.
    {
        const fs::path p = folderWith(root, "between_write_failure", &first);
        (void)stopAt(runner, p, "between_moves");
        auto bo = options(true);
        bo.failAfterFile = "chord_progression.json";
        const auto r = exporter::exportBundle(second, nullptr, pathToUtf8(p), "song", bo);
        got.push_back("put_back_then_write_failure " + codeOf(r) + (tree(p / "song") == oldFiles ? " old_byte_for_byte" : " old_changed") +
                      (has(allNotes(r), "was put back") ? " says_put_back" : " silent"));
    }
    // The replaced bundle cannot be fully removed: the export succeeds and names the folder with what is left.
    {
        const fs::path p = folderWith(root, "rest", &first);
        auto bo = options(true);
        std::ifstream held;  // Windows: an open file cannot be removed; elsewhere: a folder without write permission
        fs::path tracks;
        bo.onSwapStep = [&](const char* at) {
            if (std::string(at) != "after_moves") return;
            const auto old = marked(p, ".previous-");
            if (old.size() != 1) throw std::runtime_error("rest: no previous folder");
            tracks = old.front() / "tracks";
            if (platform::kWindows) held.open(old.front() / "composition.json", std::ios::binary);
            else fs::permissions(tracks, fs::perms::owner_read | fs::perms::owner_exec);
        };
        const auto r = exporter::exportBundle(second, nullptr, pathToUtf8(p), "song", bo);
        held.close();
        if (!platform::kWindows) fs::permissions(tracks, fs::perms::owner_all);
        const auto left = marked(p, ".previous-");
        got.push_back("replaced_not_fully_removed " + codeOf(r) + (tree(p / "song") == newFiles ? " new_at_target" : " not_new") +
                      (left.size() == 1 && has(allNotes(r), "could not be fully removed; what is left is in '" + pathToUtf8(left.front().filename()) + "'") ? " names_rest" : " silent") +
                      (has(allNotes(r), "older copy") ? " called_a_kept_copy" : ""));
    }
    // The same stop, and a caller only checks (what the Studio does before it asks).
    {
        const fs::path p = folderWith(root, "between_check", &first);
        (void)stopAt(runner, p, "between_moves");
        const auto check = exporter::recoverInterruptedBundle(pathToUtf8(p), "song");
        got.push_back("put_back_by_check " + codeOf(check) + (check && check.value().restored ? " restored" : " not_restored") +
                      (tree(p / "song") == oldFiles ? " old_byte_for_byte" : " old_changed"));
        const auto again = exporter::recoverInterruptedBundle(pathToUtf8(p), "song");
        got.push_back("put_back_second_check " + codeOf(again) + (again && !again.value().restored && again.value().note.empty() ? " nothing_to_do" : " did_something"));
    }
    // A stop after the second move: the new bundle is complete, the old copy stays until the person deletes it.
    {
        const fs::path p = folderWith(root, "after", &first);
        const std::string child = stopAt(runner, p, "after_moves");
        got.push_back("stopped_after_moves" + child + (tree(p / "song") == newFiles ? " new_at_target" : " not_new") + countOf(p, ".previous-", "previous"));
        const auto next = exportSong(p, second, true);
        const auto kept = marked(p, ".previous-");
        const bool named = kept.size() == 1 && has(allNotes(next), pathToUtf8(kept.front().filename()));
        const bool unchanged = kept.size() == 1 && tree(kept.front()) == oldFiles;
        got.push_back("stopped_after_moves_next " + codeOf(next) + (tree(p / "song") == newFiles ? " new_at_target" : " not_new") +
                      (named ? " names_kept_copy" : " silent") + (unchanged ? " kept_copy_unchanged" : " kept_copy_changed"));
    }
    // No old bundle: the complete staged copy of a stopped first export is not taken for a bundle.
    {
        const fs::path p = folderWith(root, "first_export", nullptr);
        const std::string child = stopAt(runner, p, "before_moves");
        got.push_back("stopped_first_export" + child + (fs::exists(p / "song") ? " target_exists" : " target_missing") + countOf(p, ".partial-", "partial"));
        const auto next = exportSong(p, first, false);
        const auto partial = marked(p, ".partial-");
        got.push_back("stopped_first_export_next " + codeOf(next) + (tree(p / "song") == oldFiles ? " new_at_target" : " not_new") + (allNotes(next).empty() ? " no_notes" : " notes") +
                      (partial.size() == 1 && tree(partial.front()) == newFiles ? " partial_unchanged" : " partial_changed"));
    }
    // Several previous folders, or one that is incomplete: nothing on disk changes and all are named.
    {
        const fs::path p = folderWith(root, "several", &first);
        fs::copy(p / "song", p / kPreviousOne, fs::copy_options::recursive);
        fs::rename(p / "song", p / kPreviousTwo);
        const Files before = tree(p);
        const auto r = exportSong(p, second, true);
        got.push_back("several_previous " + codeOf(r) + (tree(p) == before ? " nothing_changed" : " changed") +
                      (has(allNotes(r), kPreviousOne) && has(allNotes(r), kPreviousTwo) ? " names_all" : " names_missing"));
    }
    {
        const fs::path p = folderWith(root, "incomplete", &first);
        fs::rename(p / "song", p / kPreviousOne);
        fs::remove(p / kPreviousOne / "composition.json");
        const Files before = tree(p);
        const auto r = exportSong(p, second, true);
        got.push_back("incomplete_previous " + codeOf(r) + (tree(p) == before ? " nothing_changed" : " changed") + (has(allNotes(r), kPreviousOne) ? " names_all" : " names_missing"));
    }
    // A bundle the person edited is put back with the edit.
    {
        const fs::path p = folderWith(root, "edited", &first);
        writeAll(p / "song" / "my notes.txt", "keep me");
        writeAll(p / "song" / "chord_progression.json", "{\"mine\": true}\n");
        const Files edited = tree(p / "song");
        fs::rename(p / "song", p / kPreviousOne);
        const auto r = exporter::recoverInterruptedBundle(pathToUtf8(p), "song");
        got.push_back("edited_previous " + codeOf(r) + (r && r.value().restored ? " restored" : " not_restored") + (tree(p / "song") == edited ? " edit_kept" : " edit_lost"));
    }
    // Folders and files the exporter did not create, and the previous folder of another song: never touched, no reason to refuse.
    {
        const fs::path p = folderWith(root, "foreign", nullptr);
        for (const char* name : {"song.previous", "song.previous-mine", "song.previous-2026-12-12", "song 2.previous-1a2b-123456789abc-1"}) {
            fs::create_directories(p / name);
            writeAll(p / name / "mine.txt", name);
        }
        writeAll(p / kPreviousTwo, "a file, not a folder");
        const Files before = tree(p);
        const auto check = exporter::recoverInterruptedBundle(pathToUtf8(p), "song");
        got.push_back("foreign_folders " + codeOf(check) + (check && !check.value().restored && check.value().note.empty() ? " nothing_to_do" : " did_something") +
                      (tree(p) == before ? " nothing_changed" : " changed"));
    }
    // Two exporters: the first waits between its moves, so the target is missing and looks like a stop. The second must
    // not put the old bundle back; the first then finishes normally.
    {
        const fs::path p = folderWith(root, "two", &first);
        mgh::Session child(childSpec(runner, p, "between_moves", "wait"));
        const auto waiting = child.readLine(60.0);
        if (!waiting || *waiting != "waiting") throw std::runtime_error("two exporters: the child did not reach the step");
        const Files before = tree(p);
        auto bo = options(true);
        bo.swapWaitMs = 300;
        const auto r = exporter::exportBundle(first, nullptr, pathToUtf8(p), "song", bo);
        got.push_back("two_exporters " + codeOf(r) + (tree(p) == before && !fs::exists(p / "song") ? " nothing_changed" : " changed"));
        child.writeLine("go on");
        const bool finished = child.wait(60.0) == 0;
        got.push_back(std::string("two_exporters_first") + (finished ? " child_finished" : " child_failed") + (tree(p / "song") == newFiles ? " new_at_target" : " not_new") +
                      (marked(p, ".previous-").empty() && marked(p, ".partial-").empty() ? " no_helpers" : " helpers_left"));
    }
    // Amendment 002: only a bundle or an empty folder may be replaced; everything else stays as it is.
    {
        struct Case { const char* label; const char* file; const char* text; };
        const Case cases[] = {{"replace_own_files", "mine.txt", "my recordings"},
                              {"replace_other_manifest", "manifest.json", "{\"schema\": \"other.program\", \"files\": {\"a.mid\": \"0\"}}"},
                              {"replace_damaged_manifest", "manifest.json", "{\"schema\": \"midigenesis.bundle\", \"files\": {"}};
        for (const Case& c : cases) {
            const fs::path p = folderWith(root, c.label, nullptr);
            fs::create_directories(p / "song");
            writeAll(p / "song" / c.file, c.text);
            const Files before = tree(p);
            const auto with = exportSong(p, second, true);
            const auto without = exportSong(p, second, false);
            got.push_back(std::string(c.label) + " " + codeOf(with) + " " + codeOf(without) + (tree(p) == before ? " nothing_changed" : " changed") +
                          (has(allNotes(with), "not a MidiGenesis bundle") ? " says_not_a_bundle" : " silent"));
        }
    }
    {
        const fs::path p = folderWith(root, "replace_empty", nullptr);
        fs::create_directories(p / "song");
        const auto refused = exportSong(p, second, false);
        got.push_back("replace_empty_without_choice " + codeOf(refused) + (fs::is_empty(p / "song") ? " still_empty" : " changed"));
        const auto r = exportSong(p, second, true);
        got.push_back("replace_empty_folder " + codeOf(r) + (tree(p / "song") == newFiles ? " new_at_target" : " not_new") + (marked(p, ".previous-").empty() ? " no_previous" : " previous_left"));
    }
    // Only the schema counts: a bundle with an edited and a missing file can be replaced.
    {
        const fs::path p = folderWith(root, "replace_edited", &first);
        writeAll(p / "song" / "chord_progression.json", "{\"mine\": true}\n");
        fs::remove(p / "song" / "composition.json");
        const auto r = exportSong(p, second, true);
        got.push_back("replace_edited_bundle " + codeOf(r) + (tree(p / "song") == newFiles ? " new_at_target" : " not_new"));
    }
    // The person's folder appears while the export writes: the second check, right before the moves, refuses it.
    {
        const fs::path p = folderWith(root, "replace_meanwhile", nullptr);
        PlantsFolder backend(p / "song");
        auto bo = options(true);
        bo.renderAudio = true;
        bo.audioBackend = &backend;
        const auto r = exporter::exportBundle(second, nullptr, pathToUtf8(p), "song", bo);
        const Files now = tree(p);
        got.push_back("replace_appeared_meanwhile " + codeOf(r) + (readAll(p / "song" / "mine.txt") == "my recordings" && now.size() == 2 ? " nothing_changed" : " changed"));
    }
    // The folder is exchanged after the last check before the moves (here: after them): it is kept and named, not deleted.
    {
        const fs::path p = folderWith(root, "replace_changed", &first);
        auto bo = options(true);
        Files moved;
        bo.onSwapStep = [&](const char* at) {
            if (std::string(at) != "after_moves") return;
            const auto old = marked(p, ".previous-");
            if (old.size() != 1) throw std::runtime_error("replace_changed: no previous folder");
            fs::remove(old.front() / "manifest.json");
            writeAll(old.front() / "mine.txt", "my recordings");
            moved = tree(old.front());
        };
        const auto r = exporter::exportBundle(second, nullptr, pathToUtf8(p), "song", bo);
        const auto kept = marked(p, ".previous-");
        got.push_back("replace_changed_after_move " + codeOf(r) + (tree(p / "song") == newFiles ? " new_at_target" : " not_new") +
                      (kept.size() == 1 && tree(kept.front()) == moved ? " kept_unchanged" : " lost") +
                      (kept.size() == 1 && has(allNotes(r), "was kept; it is in '" + pathToUtf8(kept.front().filename()) + "'") ? " names_it" : " silent"));
    }
    // MG-4876: files of the person in the bundle folder. Refused before anything is written, named, nothing changed.
    {
        const auto refused = [&](const std::string& label, const std::vector<std::string>& mine, const std::string& says,
                                 const std::string& content = "my recordings") {
            const fs::path p = folderWith(root, label.c_str(), &first);
            for (const auto& rel : mine) {
                fs::create_directories((p / "song" / rel).parent_path());
                writeAll(p / "song" / rel, content);
            }
            const Files before = tree(p);
            const auto with = exportSong(p, second, true);
            const auto without = exportSong(p, second, false);
            got.push_back(label + " " + codeOf(with) + " " + codeOf(without) + (tree(p) == before ? " nothing_changed" : " changed") + (has(allNotes(with), says) ? " names_them" : " silent"));
        };
        refused("replace_keeps_own_file", {"mine.txt"}, "did not make: 'mine.txt'; nothing was changed");
        refused("replace_keeps_own_deep_files", {"tracks/mine.mid", "takes/one.wav", "composition.json.bak"}, ": 'composition.json.bak', 'takes', 'tracks/mine.mid'; ");
        std::vector<std::string> many;
        for (int i = 10; i < 22; ++i) many.push_back("take" + std::to_string(i) + ".wav");
        refused("replace_keeps_many_files", many, "'take19.wav' and 2 more; ");
        // MG-5346: a Mac's hidden file belongs to the file whose name it carries. These belong to no file of the bundle's list, or aren't a Mac's.
        refused("replace_mac_foreign_files", {"._mine.txt", "._tracks", "tracks/._take.mid"}, ": '._mine.txt', '._tracks', 'tracks/._take.mid'; ", kMacHiddenFile);
        refused("replace_mac_name_own_content", {"._manifest.json"}, ": '._manifest.json'; ");
        refused("replace_mac_name_folder", {"._composition.json/take.wav"}, ": '._composition.json'; ", kMacHiddenFile);
    }
    // MG-5346: a link with such a name isn't a Mac's hidden file, whatever it leads to. It has no line of its own in expected.txt, because Windows
    // may refuse to make links; a wrong result adds one.
    {
        const fs::path p = folderWith(root, "replace_mac_name_link", &first);
        const fs::path target = root / "replace_mac_name_link_target";
        const fs::path link = p / "song" / "._manifest.json";
        writeAll(target, kMacHiddenFile);
        std::error_code ec;
        fs::create_symlink(target, link, ec);
        if (ec) {
            std::fprintf(stderr, "replace_mac_name_link: not checked, no link could be made here (%s)\n", ec.message().c_str());
        } else {
            const Files before = tree(p);
            const auto r = exportSong(p, second, true);
            const bool kept = tree(p) == before && fs::is_symlink(link) && readAll(target) == kMacHiddenFile;
            if (codeOf(r) != "bundle.other_files" || !kept || !has(allNotes(r), "'._manifest.json'"))
                got.push_back("replace_mac_name_link " + codeOf(r) + (kept ? " nothing_changed" : " changed"));
        }
    }
    // MG-5346: on a stick without Mac file rights every file of the bundle has such a hidden file beside it. They go with the old bundle.
    {
        const fs::path p = folderWith(root, "replace_mac_files", &first);
        for (const auto& [name, hash] : oldFiles) {
            const fs::path file = p / "song" / pathFromUtf8(name);
            if (fs::is_regular_file(file)) writeAll(file.parent_path() / ("._" + file.filename().string()), kMacHiddenFile);
        }
        const bool beside = fs::exists(p / "song" / "._manifest.json") && marked(p / "song" / "tracks", "._").size() > 1;
        const auto r = exportSong(p, second, true);
        got.push_back("replace_mac_files " + codeOf(r) + (beside && tree(p / "song") == newFiles ? " new_at_target" : " not_new") +
                      (marked(p, ".previous-").empty() ? " no_previous" : " previous_left"));
    }
    {
        const fs::path p = folderWith(root, "replace_system_files", &first);
        writeAll(p / "song" / ".DS_Store", "x");
        writeAll(p / "song" / "tracks" / "Thumbs.db", "x");
        writeAll(p / "song" / "desktop.ini", "x");
        const auto r = exportSong(p, second, true);
        got.push_back("replace_system_files " + codeOf(r) + (tree(p / "song") == newFiles ? " new_at_target" : " not_new"));
    }
    // A file arrives while the export writes: the check right before the moves sees it. After the moves: the old folder is kept.
    {
        const fs::path p = folderWith(root, "own_file_meanwhile", &first);
        PlantsFolder backend(p / "song");
        auto bo = options(true);
        bo.renderAudio = true;
        bo.audioBackend = &backend;
        const auto r = exporter::exportBundle(second, nullptr, pathToUtf8(p), "song", bo);
        Files now = tree(p / "song");
        const bool there = now.erase("mine.txt") == 1;
        got.push_back("own_file_meanwhile " + codeOf(r) + (there && now == oldFiles ? " nothing_changed" : " changed") + (marked(p, ".partial-").empty() ? " no_helpers" : " helpers_left"));
    }
    {
        const fs::path p = folderWith(root, "own_file_after_move", &first);
        auto bo = options(true);
        bo.onSwapStep = [&](const char* at) {
            if (std::string(at) == "after_moves") writeAll(marked(p, ".previous-").at(0) / "mine.txt", "my recordings");
        };
        const auto r = exporter::exportBundle(second, nullptr, pathToUtf8(p), "song", bo);
        const auto kept = marked(p, ".previous-");
        got.push_back("own_file_after_move " + codeOf(r) + (tree(p / "song") == newFiles ? " new_at_target" : " not_new") +
                      (kept.size() == 1 && readAll(kept.front() / "mine.txt") == "my recordings" ? " kept" : " lost") +
                      (kept.size() == 1 && has(allNotes(r), "was kept; it is in '" + pathToUtf8(kept.front().filename()) + "'") ? " names_it" : " silent"));
    }
    // One revision (FR-012): after a replace every file is the second revision's, and none of the first one is left.
    {
        const std::set<std::string> musical = {"full_composition.mid", "composition.json",         "chord_progression.json", "musical_structure.json",
                                               "quality_report.json",  "generation_settings.json", "score.musicxml",         "manifest.json"};
        const fs::path p = folderWith(root, "revision", &first);
        const auto r = exportSong(p, second, true);
        const Files now = tree(p / "song");
        bool fromOld = false;
        for (const auto& [name, hash] : oldFiles) {
            const auto it = now.find(name);
            const bool isMusical = musical.count(name) != 0 || (has(name, "tracks/") && !hash.empty());
            if (isMusical && it != now.end() && it->second == hash) {
                fromOld = true;
                std::cout << "same file in both revisions: " << name << "\n";
            }
        }
        got.push_back("one_revision " + codeOf(r) + (now == newFiles ? " all_files_from_new" : " files_differ") + (fromOld ? " file_from_old" : " no_file_from_old"));
        // The bundle's own composition.json, exported again, gives every file again: all files tell of one revision.
        auto parsed = Json::parse(readAll(p / "song" / "composition.json"));
        if (!parsed) throw std::runtime_error("one revision: composition.json does not parse");
        const auto reread = compositionFromJson(parsed.value());
        if (!reread) throw std::runtime_error("one revision: composition.json: " + reread.error().message);
        const fs::path q = folderWith(root, "revision_again", nullptr);
        const auto again = exportSong(q, reread.value(), false);
        got.push_back("one_revision_reexport " + codeOf(again) + (tree(q / "song") == now ? " same_files" : " files_differ"));
        // Planted: one file of the first revision among the second's must be seen by the same comparison.
        fs::copy_file(root / "reference_first" / "song" / "chord_progression.json", p / "song" / "chord_progression.json", fs::copy_options::overwrite_existing);
        got.push_back(std::string("planted_mixed_revision ") + (tree(p / "song") != newFiles ? "detected" : "missed"));
    }
}

}  // namespace bundle_interrupted
