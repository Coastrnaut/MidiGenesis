// MG-1156: a stand-in program for `reaper.exe` in daw.sandbox_runner_planted. It is not REAPER and starts nothing: it writes a
// planted report for each job of MG_REAPER_JOBS and, as MG_FAKE_REAPER asks, also does one thing a sandbox run must not do.
//   ok | template (changes the settings template) | profile (writes into %APPDATA%/REAPER, a planted folder in the test) |
//   other (says it uses other settings) | missing (no report for the first song)
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

namespace {
std::string env(const char* name) {
#ifdef _MSC_VER
    char* value = nullptr;
    std::size_t size = 0;
    _dupenv_s(&value, &size, name);
    const std::string s = value ? value : "";
    std::free(value);
    return s;
#else
    const char* value = std::getenv(name);
    return value ? value : "";
#endif
}

std::string readAll(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

void append(const std::string& path, const std::string& text) { std::ofstream(path, std::ios::binary | std::ios::app) << text; }
}  // namespace

int main() {
    const std::string mode = env("MG_FAKE_REAPER"), report = readAll(env("MG_FAKE_REPORT"));
    append(env("MG_REAPER_STARTED"), "started 7.00/stand-in\n");
    std::istringstream jobs(readAll(env("MG_REAPER_JOBS")));
    std::string midi, out, sha;
    bool first = true;
    while (std::getline(jobs, midi, '\t') && std::getline(jobs, out, '\t') && std::getline(jobs, sha)) {
        if (!sha.empty() && sha.back() == '\r') sha.pop_back();
        if (!(first && mode == "missing"))
            append(out, R"({"input_sha256": ")" + sha + R"(", "instance": {"run": ")" + env("MG_REAPER_RUN") + R"(", "settings": ")" +
                            (mode == "other" ? "other" : "sandbox") + R"("}, )" + report.substr(report.find('{') + 1));
        first = false;
    }
    if (mode == "template") append(env("MG_FAKE_TEMPLATE") + "/reaper.ini", "touched=1\n");
    if (mode == "profile") append(env("APPDATA") + "/REAPER/reaper.ini", "touched=1\n");
    append(env("MG_REAPER_DONE"), "done\n");
    return 0;
}
