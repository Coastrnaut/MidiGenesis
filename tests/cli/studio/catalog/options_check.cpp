// MG-3548 core.r6_studio_options: an option of a studio command is passed on or refused, never dropped.
//   studio_options_check <scratch dir>
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "studio_catalog.h"
#include "studio_core.h"

#define CHECK(x, why) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(why).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
using Options = std::map<std::string, std::vector<std::string>>;

namespace {

// An option for each listed parameter of each command arrives with the listed type.
int everyParameter() {
    int checked = 0;
    for (const auto& row : st::builtinRegistry().rows()) {
        for (const auto& [name, schema] : row.catalog.params["properties"].asObject()) {
            if (name == "args" || name == "params") continue;  // positional words; --params holds the parameters themselves
            std::string option = name;
            for (auto& ch : option)
                if (ch == '_') ch = '-';
            const std::string type = schema["type"].asString(), where = row.name + " --" + option;
            if (option == "declaration" && row.name == "stats multiverse") continue;  // names a file there
            const bool program = option == "seed" || option == "input" || option == "score";
            const std::vector<std::string> values = type == "array" ? std::vector<std::string>{"1", "2"}
                                                    : type == "object" ? std::vector<std::string>{"{\"a\": 1}"}
                                                    : type == "integer" ? std::vector<std::string>{"3"}
                                                    : type == "number" ? std::vector<std::string>{"0.5"}
                                                    : type == "boolean" ? std::vector<std::string>{"true"}
                                                                        : std::vector<std::string>{"text"};
            Json params = Json::object();
            const auto taken = st::takeOptions(row, {{option, values}}, false, params);
            CHECK(taken.ok(), where);
            if (program) continue;  // read by the program for every command
            CHECK(params.contains(name), where);
            const Json& v = params[name];
            const bool fits = type == "array" ? v.isArray() && v.size() == 2
                              : type == "object" ? v.isObject()
                              : type == "integer" ? v.isInt()
                              : type == "number" ? v.isNumber()
                              : type == "boolean" ? v.isBool() && v.asBool()
                                                  : v.isString();
            CHECK(fits, where + " as " + type);
            ++checked;
        }
    }
    CHECK(checked > 300, std::to_string(checked));
    return 0;
}

int oneCommand() {
    const st::CommandRow* bench = st::builtinRegistry().find("bench run");
    const st::CommandRow* stats = st::builtinRegistry().find("stats association");
    const st::CommandRow* multiverse = st::builtinRegistry().find("stats multiverse");
    CHECK(bench && stats && multiverse, "the commands exist");
    Json p = Json::object();
    CHECK(st::takeOptions(*bench, {{"merge", {"a.json", "b.json"}}, {"iterations", {"two"}}}, false, p).ok(), "taken");
    CHECK(p["merge"].asArray()[1].asString() == "b.json" && p["iterations"].asString() == "two", p.dump());
    CHECK(st::validateParams(*bench, p).error().code == st::kInvalidParamsCode, "a word is no number of iterations");
    p = Json::object();
    CHECK(st::takeOptions(*stats, {{"x", {"[1, 2.5]"}}, {"ci", {"false"}}}, false, p).ok(), "taken");
    CHECK(p["x"].size() == 2 && p["x"].asArray()[1].asDouble() == 2.5 && p["ci"].isBool() && !p["ci"].asBool(), p.dump());
    // What the command line has put in already stays; --declaration names a file.
    p = Json::object();
    p["declaration_file"] = Json("plan.json");
    CHECK(st::takeOptions(*multiverse, {{"declaration", {"plan.json"}}}, false, p).ok() && p.size() == 1, p.dump());

    const auto refused = [&](const Options& options, bool request) {
        Json none = Json::object();
        const auto r = st::takeOptions(*bench, options, request, none);
        return r.ok() ? std::string() : r.error().code + " " + r.error().message;
    };
    CHECK(refused({{"iteratons", {"3"}}}, false).find("studio.usage.params unknown option --iteratons for studio bench run (did you mean --iterations?)") == 0,
          refused({{"iteratons", {"3"}}}, false));
    CHECK(refused({{"zzzzzzzzzz", {"3"}}}, false).find("did you mean") == std::string::npos && !refused({{"args", {"smoke"}}}, false).empty(), "no near name");
    CHECK(refused({{"grid", {"smoke"}}, {"request", {"-"}}}, true).find("option --grid does not go with --request") != std::string::npos, "beside a request");
    CHECK(refused({{"base-revision", {"r"}}}, true).find("--base-revision") != std::string::npos && refused({{"base-revision", {"r"}}}, false).empty(), "base revision");
    // What follows "=" is never shown: it may be a key.
    for (const bool request : {false, true})
        for (const char* option : {"api-key=sk-secret", "iterations=sk-secret", "iteratons=sk-secret", "params=sk-secret"}) {
            const std::string said = refused({{option, {"3"}}}, request);
            CHECK(!said.empty() && said.find("sk-secret") == std::string::npos && said.find("write --name VALUE") != std::string::npos, said);
        }
    // The same parameter as an option and in --params: equal values are fine, different ones are refused.
    const auto both = [&](const st::CommandRow& row, const Options& options) {
        Json taken = Json::parse(options.at("params").back()).value();
        const auto r = st::takeOptions(row, options, false, taken);
        return r.ok() ? std::string() : r.error().message;
    };
    CHECK(both(*bench, {{"iterations", {"3"}}, {"params", {R"({"iterations": 3})"}}}).empty(), "equal");
    CHECK(both(*bench, {{"iterations", {"3"}}, {"params", {R"({"iterations": 4})"}}}).find("option --iterations and iterations in --params have different values") == 0, "new option");
    CHECK(both(*stats, {{"seed", {"7"}}, {"params", {R"({"seed": 7.0})"}}}).empty() && !both(*stats, {{"seed", {"7"}}, {"params", {R"({"seed": 8})"}}}).empty(), "older option");
    CHECK(both(*stats, {{"seed", {"7"}}, {"params", {R"({"resamples": 8})"}}}).empty(), "another parameter");
    CHECK(!both(*stats, {{"seed", {"9007199254740993"}}, {"params", {R"({"seed": 9007199254740992})"}}}).empty(), "large seeds that differ by one");
    CHECK(refused({{"json", {"true"}}, {"spec", {"a.mgl"}}, {"seed", {"1"}}}, true).empty(), "program options");
    return 0;
}

// Through the command line: refused before anything opens, and nothing is written.
int wholeProgram(const fs::path& scratch) {
    fs::remove_all(scratch);
    fs::create_directories(scratch);
    const std::string song = (scratch / "song.mgproj").string();
    mg::Composition c;
    c.title = "Options";
    CHECK(mg::saveProject(song, c).ok(), "song");
    const auto run = [&](std::vector<std::string> args, const std::string& text = {}) {
        st::Host host;
        host.program = "studio_options_check";
        std::ostringstream out, err;
        std::istringstream in(text);
        args.insert(args.begin(), "studio");
        args.push_back("--json");
        const int code = st::run(args, host, out, err, in, st::builtinRegistry());
        // Both streams: a refusal that comes before --json is read (an --name=VALUE in front of it) is written as text to
        // err, and a value must appear in neither (MG-3548 FR-007).
        return std::to_string(code) + " " + out.str() + err.str();
    };
    const fs::path target = scratch / "copy.mid";
    std::string r = run({"snapshot", "--input", song, "--brnch", "idea", "--out", target.string()});
    CHECK(r.find("2 ") == 0 && r.find("--brnch") != std::string::npos && r.find("did you mean --branch?") != std::string::npos && !fs::exists(target), r);
    r = run({"snapshot", "--input", song, "--out", target.string()});
    CHECK(r.find("0 ") == 0 && fs::exists(target), r);
    r = run({"info", "--request", "-", "--input", song, "--branch", "main"}, R"({"command": "info"})");
    CHECK(r.find("2 ") == 0 && r.find("--branch does not go with --request") != std::string::npos, r);
    r = run({"info", "--request", "-", "--input", song}, R"({"command": "info"})");
    CHECK(r.find("0 ") == 0, r);
    r = run({"export", "--input", song, "--format", "mid", "--lanes", "general-14", "--out", scratch.string()});
    CHECK(r.find("2 ") == 0 && r.find("unknown option --lanes for studio export") != std::string::npos, r);
    r = run({"info", "--input", song, "--api-key=sk-secret"});  // in front of --json, which it takes as its value
    CHECK(r.find("2 ") == 0 && r.find("sk-secret") == std::string::npos && r.find("--api-key") != std::string::npos, r);
    r = run({"snapshot", "--input", song, "--branch", "main", "--params", R"({"branch": "idea"})"});
    CHECK(r.find("2 ") == 0 && r.find("option --branch and branch in --params have different values") != std::string::npos, r);
    r = run({"bench", "run", "--iterations", "2", "--warmup", "0"});
    CHECK(r.find("0 ") == 0 && r.find("\"iterations\": 2") != std::string::npos && r.find("\"warmup\": 0") != std::string::npos, "the report shows what was asked for");
    r = run({"bench", "run", "--iterations", "none"});
    CHECK(r.find("2 ") == 0 && r.find("iterations") != std::string::npos, r);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_options_check, int argc, char** argv) {
    if (argc < 2) return 2;
    if (everyParameter() || oneCommand() || wholeProgram(argv[1])) return 1;
    std::printf("studio_options_check: OK\n");
    return 0;
}
