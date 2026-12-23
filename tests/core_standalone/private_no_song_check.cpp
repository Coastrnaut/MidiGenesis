// MG-4303 FR-035: who may say that a request holds no song. Such a statement lets a request pass without a look at the marks, so a
// wrong one sends a private part and no route test needs to notice. Every place in src/ and include/ that makes the statement
// stands in the list below with its reason; a new place, a changed line or a missing proof fails here. Case: callers <root>.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {

struct Caller {
    const char* file;
    const char* line;                 // the whole line without its indent and its comment
    std::vector<const char*> beside;  // what stands within the 12 lines before or the 6 lines after it, as the proof of the reason
    int times;
    const char* why;
};

const std::vector<Caller>& allowed() {
    static const std::vector<const char*> kCheck = {"system = kCheckSystem;", "kCheckUser, {}, {}"};
    static const std::vector<Caller> list = {
        {"include/midigenesis/ai/private_gate.h", "static SongContent noSong() { return SongContent(Kind::NoSong, {}, {}); }", {}, 1, "the statement itself"},
        {"src/ai/consent/private_gate.cpp", "if (!isPrivateText(text)) return noSong();", {"SongContent SongContent::ofText("}, 1, "a text without the line of a private song"},
        {"src/ai/consent/private_gate.cpp", "if (kind_ == Kind::NoSong) return {};", {}, 1, "reads the statement"},
        {"src/ai/consent/private_gate.cpp", "if (content.kind() == SongContent::Kind::NoSong) return std::nullopt;", {}, 1, "reads the statement"},
        {"src/ai/verbs.cpp", "else r.content = SongContent::noSong();",
         {"if (in.verb != Verb::Create) r.content = SongContent::of(*in.song, in.privateMarks);", "else if (in.privateMarks) r.content = SongContent::askedIn(in.privateMarks);",
          "privateTextRefusal({in.sentence, in.brief})"},
         1, "Create while no song is open: the person's sentence and brief"},
        {"src/ai/provider/provider.cpp", "ModelPlanProvider adapter(*provider, std::string(), cap > 0 ? cap : 4096, SongContent::noSong());",
         {"planWithModelFallback(ModelProvider* provider, const std::string& prompt"}, 1, "a plan from a typed sentence; no program calls it"},
        {"src/gui/panels.cpp", "p.stateContent(mg::ai::SongContent::noSong());",
         {"\"You are a connectivity check for a local music tool.\", \"Reply with the single word OK.\""}, 1, "connection test: two fixed sentences"},
        {"src/gui/provider_studio.cpp", "item.request.content = mg::ai::SongContent::noSong();", kCheck, 1, "status check as a batch: two fixed sentences"},
        {"src/gui/provider_studio.cpp", "req.content = mg::ai::SongContent::noSong();", kCheck, 2, "status check and its offline demo: two fixed sentences"},
        // Texts whose own line decides: a plan or prompt that a person gives.
        {"include/midigenesis/ai/private_gate.h", "static SongContent ofText(std::string_view text);", {}, 1, "the statement itself"},
        {"src/ai/consent/private_gate.cpp", "SongContent SongContent::ofText(std::string_view text) {", {}, 1, "the statement itself"},
        {"src/ai/factory/factory_run.cpp", "r.content = SongContent::ofText(isPrivateText(system) ? system : text);", {}, 1, "song batch: the texts of the plan file"},
        {"src/ai/factory/factory_run.cpp", "if (auto no = privateRefusal(SongContent::ofText(t.value() + c.system)))", {}, 1, "song batch, before the plan is made"},
        {"src/cli/studio/studio_critique_s5a.cpp", "const auto content = ai::SongContent::ofText(song->text);", {"readSong(inv)"}, 1, "critique of a plan file"},
        {"src/cli/studio/studio_provider.cpp", "if (auto no = ai::privateRefusal(ai::SongContent::ofText(text))) return no;",
         {"inv.service.presentPrivateMarks().marks"}, 1, "a prompt of the command line, after the marks of the open song"},
    };
    return list;
}

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

std::string code(std::string line) {
    if (const auto c = line.find("  //"); c != std::string::npos) line.resize(c);
    const auto a = line.find_first_not_of(" \t"), b = line.find_last_not_of(" \t\r");
    return a == std::string::npos ? std::string() : line.substr(a, b - a + 1);
}

std::vector<std::string> linesOf(const std::string& text) {
    std::vector<std::string> out(1);
    for (char ch : text)
        if (ch == '\n') out.emplace_back();
        else out.back() += ch;
    return out;
}

// A line that makes or reads the statement. `noSong()` alone counts inside the class only: another function has the same name.
bool states(const std::string& file, const std::string& line) {
    if (line.rfind("//", 0) == 0) return false;
    if (has(line, "SongContent::noSong") || has(line, "Kind::NoSong") || has(line, "ofText(")) return true;
    return has(file, "private_gate.") && has(line, "noSong()");
}

using Sources = std::map<std::string, std::string>;  // path from the root -> text

std::vector<std::string> faults(const Sources& sources) {
    std::vector<std::string> out;
    std::vector<int> found(allowed().size(), 0);
    for (const auto& [file, text] : sources) {
        if (!has(text, "SongContent")) continue;
        const auto lines = linesOf(text);
        for (std::size_t i = 0; i < lines.size(); ++i) {
            const std::string line = code(lines[i]);
            if (!states(file, line)) continue;
            const std::string where = file + ":" + std::to_string(i + 1) + ": " + line;
            const auto entry = std::find_if(allowed().begin(), allowed().end(), [&](const Caller& c) { return file == c.file && line == c.line; });
            if (entry == allowed().end()) {
                out.push_back(where + "\n  isn't in the list of callers that may say \"no song\". Does the request really hold nothing of a song? Then add it with its reason.");
                continue;
            }
            ++found[static_cast<std::size_t>(entry - allowed().begin())];
            std::string near;
            for (std::size_t k = i > 12 ? i - 12 : 0; k < std::min(lines.size(), i + 7); ++k) near += lines[k] + "\n";
            for (const char* proof : entry->beside)
                if (!has(near, proof)) out.push_back(where + "\n  the reason \"" + entry->why + "\" no longer holds: beside it is missing: " + proof);
        }
    }
    for (std::size_t i = 0; i < found.size(); ++i)
        if (found[i] != allowed()[i].times)
            out.push_back(std::string(allowed()[i].file) + ": " + std::to_string(found[i]) + " instead of " + std::to_string(allowed()[i].times) + " times: " + allowed()[i].line);
    return out;
}

int fail(const std::string& what) {
    std::fprintf(stderr, "CHECK failed: %s\n", what.c_str());
    return 1;
}

int callers(const fs::path& root) {
    Sources sources;
    for (const char* folder : {"src", "include"})
        for (const auto& e : fs::recursive_directory_iterator(root / folder)) {
            const auto ext = e.path().extension();
            if (!e.is_regular_file() || (ext != ".cpp" && ext != ".h" && ext != ".inc")) continue;
            auto text = readText(pathToUtf8(e.path()));
            if (!text.ok()) return fail("a source can't be read: " + pathToUtf8(e.path()));
            sources[pathToGenericUtf8(e.path().lexically_relative(root))] = std::move(text).take();
        }
    if (sources.size() < 500) return fail("the sources are found");
    const auto real = faults(sources);
    for (const auto& f : real) std::fprintf(stderr, "%s\n", f.c_str());
    if (!real.empty()) return 1;
    // The check itself: a new caller, a changed one, one that sends other words, one more of the same and a lost one are found.
    const auto broken = [&](const char* file, const std::string& from, const std::string& to) {
        Sources s = sources;
        std::string& text = s[file];
        const auto at = text.find(from);
        if (at == std::string::npos) return false;
        text.replace(at, from.size(), to);
        return !faults(s).empty();
    };
    const char* studio = "src/gui/provider_studio.cpp";
    const std::string statement = "req.content = mg::ai::SongContent::noSong();";
    if (!broken("src/gui/ai_song_flow.cpp", "bool AiSongFlow::askForPlan() {", "bool AiSongFlow::askForPlan() {\n    const auto c = ai::SongContent::noSong();")) return fail("a new caller");
    if (!broken("src/ai/verbs.cpp", "else if (in.privateMarks) r.content", "else if (in.verb == Verb::Ask) r.content")) return fail("a changed condition");
    if (!broken(studio, "req.turns = {{\"user\", kCheckUser, {}, {}}};\n", "req.turns = {{\"user\", songText(), {}, {}}};\n") &&
        !broken(studio, "req.turns = {{\"user\", kCheckUser, {}, {}}};\r\n", "req.turns = {{\"user\", songText(), {}, {}}};\r\n"))
        return fail("other words beside the statement");
    if (!broken(studio, statement, statement + "\n    " + statement)) return fail("one more");
    if (!broken(studio, statement, "")) return fail("a lost one");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(private_no_song_check, int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "callers") {
        const int r = callers(pathFromUtf8(argv[2]));
        if (r == 0) std::printf("private_no_song_check callers: OK\n");
        return r;
    }
    std::fprintf(stderr, "usage: private_no_song_check callers <root>\n");
    return 2;
}
