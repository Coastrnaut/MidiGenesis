// Qt-free check core.lmstudio_prompt_log: the local server prompt log notice and the read-only probe of LM Studio's
// server settings file (research finding, arXiv 2609.18526 Tables 10-11). Synthetic fixture configs in
// tests/fixtures/lmstudio (written for this test, not copied from an install) give the matching notice; a missing,
// unreadable, directory or unparsable file gives "unknown" with no error; the probed file's bytes and modification
// time are unchanged and no file is created. Never reads the person's real LM Studio files; no network.
#include "mg_test_main.h"
#include "mg_temp_dir.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <system_error>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <share.h>
#include <sys/stat.h>
#endif

#include "midigenesis/ai/local_server_log.h"
#include "midigenesis/ai/privacy_summary.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using namespace mg::ai;

namespace {
bool has(const std::string& s, const std::string& what) { return s.find(what) != std::string::npos; }

std::string bytesOf(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

std::set<std::string> listing(const fs::path& dir) {
    std::set<std::string> out;
    for (const auto& e : fs::directory_iterator(dir)) out.insert(e.path().filename().string());
    return out;
}
}  // namespace

MG_TEST_MAIN_ARGS(lmstudio_prompt_log_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: lmstudio_prompt_log_check <fixture-dir>\n");
        return 2;
    }
    const fs::path dir = fs::path(argv[1]) / "lmstudio";
    CHECK(fs::is_directory(dir));
    const auto before = listing(dir);

    // (a) The notice names LM Studio's own prompt log and says MidiGenesis's settings do not cover it.
    const std::string notice = localServerLogNotice();
    CHECK(has(notice, "LM Studio may keep its own log of your prompts"));
    CHECK(has(notice, "logSensitiveData"));
    CHECK(has(notice, "do not cover that log"));

    // (b) Fixture configs: on/off/nested decide; the file is untouched by the probe.
    struct Case {
        const char* file;
        PromptLogSetting want;
        const char* reason;
    };
    const Case cases[] = {
        {"http-server-config-on.json", PromptLogSetting::On, "read"},
        {"http-server-config-off.json", PromptLogSetting::Off, "read"},
        {"http-server-config-nested.json", PromptLogSetting::On, "read"},
        {"http-server-config-nofield.json", PromptLogSetting::Unknown, "no_field"},
        {"http-server-config-broken.json", PromptLogSetting::Unknown, "unparsable"},
    };
    for (const auto& c : cases) {
        const fs::path p = dir / c.file;
        const std::string bytes = bytesOf(p);
        const auto mtime = fs::last_write_time(p);
        CHECK(!bytes.empty());
        const auto r = probeLmStudioPromptLog(p);
        if (r.setting != c.want || r.reason != c.reason) {
            std::fprintf(stderr, "%s: got %s/%s\n", c.file, promptLogSettingName(r.setting), r.reason.c_str());
            return 1;
        }
        CHECK(bytesOf(p) == bytes);
        CHECK(fs::last_write_time(p) == mtime);
        // The candidate-list form probes the first existing file.
        CHECK(probeLmStudioPromptLog(std::vector<fs::path>{dir / "absent.json", p}).setting == c.want);
    }
    const std::string onText = localServerLogNoticeWith(probeLmStudioPromptLog(dir / "http-server-config-on.json").setting);
    CHECK(has(onText, notice) && has(onText, "logSensitiveData on"));
    const std::string offText = localServerLogNoticeWith(probeLmStudioPromptLog(dir / "http-server-config-off.json").setting);
    CHECK(has(offText, notice) && has(offText, "logSensitiveData off"));
    CHECK(has(localServerLogNoticeWith(PromptLogSetting::Unknown), "unknown"));

    // Missing, empty path, directory, a path below a file: unknown, no error, nothing created.
    const fs::path missing = dir / "no-such-http-server-config.json";
    auto r = probeLmStudioPromptLog(missing);
    CHECK(r.setting == PromptLogSetting::Unknown && r.reason == "missing");
    CHECK(!fs::exists(missing));
    CHECK(probeLmStudioPromptLog(fs::path()).reason == "no_path");
    CHECK(probeLmStudioPromptLog(std::vector<fs::path>{}).reason == "no_path");
    CHECK(probeLmStudioPromptLog(std::vector<fs::path>{missing}).reason == "missing");
    CHECK(probeLmStudioPromptLog(dir).reason == "not_a_file");
    CHECK(probeLmStudioPromptLog(dir / "http-server-config-on.json" / "child.json").setting == PromptLogSetting::Unknown);
    CHECK(listing(dir) == before);

    // Parser edge cases (no file): byte order mark, non-object JSON, non-boolean field.
    CHECK(parseLmStudioServerConfig("\xEF\xBB\xBF{\"logSensitiveData\":false}").setting == PromptLogSetting::Off);
    CHECK(parseLmStudioServerConfig("[true]").reason == "no_field");
    CHECK(parseLmStudioServerConfig("").reason == "unparsable");
    CHECK(parseLmStudioServerConfig("{\"logSensitiveData\":1}").setting == PromptLogSetting::Unknown);

    // Unreadable: a copy held open with an exclusive share lock cannot be read; unknown, no error.
    {
        std::error_code ec;
        const fs::path tmp = fs::temp_directory_path(ec) /
                             ("mg_lmstudio_probe_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        const mgtest::TempGuard tempGuard(tmp);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
        CHECK(!ec);
        fs::create_directories(tmp, ec);
        CHECK(!ec);
        const fs::path copy = tmp / "http-server-config.json";
        fs::copy_file(dir / "http-server-config-on.json", copy, ec);
        CHECK(!ec);
        CHECK(probeLmStudioPromptLog(copy).setting == PromptLogSetting::On);
#ifdef _WIN32
        int fd = -1;
        CHECK(_wsopen_s(&fd, copy.c_str(), _O_RDONLY | _O_BINARY, _SH_DENYRW, _S_IREAD) == 0);
        const auto locked = probeLmStudioPromptLog(copy);
        _close(fd);
        CHECK(locked.setting == PromptLogSetting::Unknown && locked.reason == "unreadable");
#endif
        fs::remove_all(tmp, ec);
    }

    // Documented locations below a profile folder (a fixture profile; never the real one).
    const auto cands = lmStudioServerConfigCandidates(fs::path("C:/profile-fixture"));
    CHECK(cands.size() == 2);
    CHECK(cands[0] == fs::path("C:/profile-fixture") / ".lmstudio" / ".internal" / "http-server-config.json");
    CHECK(has(cands[1].generic_string(), ".cache/lm-studio/.internal/http-server-config.json"));
    CHECK(lmStudioServerConfigCandidates(fs::path()).empty());

    // The privacy summary carries the notice for the local server only.
    {
        PrivacySummaryInput in;
        in.provider = ProviderKind::LocalCompatible;
        in.destination = "127.0.0.1:1234";
        in.localServerLog = PromptLogSetting::On;
        const auto s = describeWhatIsSent(in);
        bool found = false;
        for (const auto& st : s.statements)
            if (st.id == "local_server_log") found = has(st.text, notice) && has(st.text, "logSensitiveData on") && !st.sent;
        CHECK(found);
        CHECK(has(privacySummaryText(s), "do not cover that log"));
        PrivacySummaryInput claude;
        claude.provider = ProviderKind::Claude;
        CHECK(!has(privacySummaryText(describeWhatIsSent(claude)), "logSensitiveData"));
        CHECK(!has(privacySummaryText(describeWhatIsSent(PrivacySummaryInput{})), "logSensitiveData"));
    }
    std::puts("lmstudio_prompt_log_check: OK");
    return 0;
}
