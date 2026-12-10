// MG-1032 core.prompt_minimization_parity (Qt-free, every preset): promptMinimizationViolation (explicit scans) gives the
// same answer as the retired regex version, copied below as the oracle, on a hand table, generated texts and 1 MB
// adversarial inputs. Synthetic texts only; no real keys.
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <optional>
#include <random>
#include <regex>
#include <string>
#include <vector>

#include "midigenesis/orchestration/role.h"

namespace {

// The retired implementation (role.cpp before MG-1032), verbatim apart from the name.
std::string lowerOracle(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}
std::optional<std::string> oracle(const mg::ai::StructuredRequest& req, const mg::orch::ProviderBudget& budget) {
    std::string all = req.system;
    for (const auto& t : req.turns) all += "\n" + t.text;
    if (all.size() > budget.maxPromptBytes)
        return "payload of " + std::to_string(all.size()) + " bytes exceeds the " + std::to_string(budget.maxPromptBytes) + "-byte budget";
    static const std::regex drive(R"([A-Za-z]:[\\/])");
    static const std::regex secretKey(R"(\bsk-[A-Za-z0-9_\-]{8,})");
    if (std::regex_search(all, drive)) return "path-like text (drive letter)";
    if (all.find("\\\\") != std::string::npos) return "path-like text (UNC path)";
    const std::string l = lowerOracle(all);
    for (const char* p : {"/home/", "/users/", "file://"})
        if (l.find(p) != std::string::npos) return std::string("path-like text (") + p + ")";
    if (std::regex_search(all, secretKey)) return "secret-like text (API key)";
    static const std::regex secretWord(R"((api[_-]?key|secret[_-]key|bearer\s|passw(or)?d|private\skey))", std::regex::icase);
    if (std::smatch m; std::regex_search(all, m, secretWord)) return "secret-like text (" + lowerOracle(m.str()) + ")";
    return std::nullopt;
}

int failures = 0, cases = 0;

std::string show(const std::optional<std::string>& v) { return v ? "'" + *v + "'" : "none"; }

mg::ai::StructuredRequest request(const std::string& system, const std::vector<std::string>& turns = {}) {
    mg::ai::StructuredRequest r;
    r.system = system;
    for (const auto& t : turns) {
        mg::ai::ChatTurn c;
        c.role = "user";
        c.text = t;
        r.turns.push_back(c);
    }
    return r;
}

void same(const std::string& name, const mg::ai::StructuredRequest& req, const mg::orch::ProviderBudget& budget, bool useOracle = true,
          const std::optional<std::string>& expected = std::nullopt) {
    ++cases;
    const auto got = mg::orch::promptMinimizationViolation(req, budget);
    const auto want = useOracle ? oracle(req, budget) : expected;
    if (got == want) return;
    ++failures;
    std::fprintf(stderr, "FAIL %s: new %s, old %s\n", name.c_str(), show(got).c_str(), show(want).c_str());
}

}  // namespace

MG_TEST_MAIN(prompt_minimization_parity_check) {
    mg::orch::ProviderBudget budget;
    budget.maxPromptBytes = 1u << 22;
    const std::vector<std::string> table = {
        "",
        "a calm melody in D minor",
        "C:\\music",
        "see c:/x",
        "1:/x",
        "path \\\\server\\share",
        "/HOME/someone",
        "/Users/x",
        "FILE://x",
        "sk-abcdefgh",
        "sk-abcdefg",
        "xsk-abcdefgh",
        "_sk-abcdefgh",
        "-sk-abcdefgh",
        "(sk-abc_def-gh)",
        "sk-ABCDEFGH-",
        "API_KEY here",
        "apikey",
        "Api-Key",
        "api key",
        "secret_key",
        "Secret-Key",
        "secretkey",
        "Bearer\tx",
        "BEARER\nx",
        "bearer",
        "bearerx",
        "password",
        "PassWD",
        "passwod",
        "passwordd",
        "private key",
        "Private\tKEY",
        "privatekey",
        "my password then api_key",
        "api_key then password",
        "passw0rd",
        "\xE9sk-abcdefgh",
        "\xFFsk-abcdefgh",
        "sk-\xC3\xA9" "abcdefgh",
        "bearer\xC2\xA0x",
        "private\xC2\xA0key",
        "C\xC3\xA9:/x",
        "\x80\x81 password \xFE",
        "the key signature is D major",
    };
    for (std::size_t i = 0; i < table.size(); ++i) same("table " + std::to_string(i), request(table[i]), budget);
    // The joined text: a marker split across turns joins with "\n" (bearer + newline).
    same("turns bearer", request("bearer", {"x"}), budget);
    same("turns drive", request("C", {":/x"}), budget);
    same("turns key", request("note", {"sk-abcdefgh"}), budget);
    {
        mg::orch::ProviderBudget small;
        small.maxPromptBytes = 8;
        same("over budget", request("C:\\0123456789"), small);
    }
    // Generated texts over a small alphabet that forms every marker often.
    std::mt19937 rng(1032);
    const std::vector<std::string> parts = {"sk-", "a", "B", "_", "-", ":", "/", "\\", "C", "api", "key", "secret", "bearer", " ",
                                            "\t", "\n", "passw", "or", "d", "private", "KEY", "x", "1", "\xC3", "\xA9", "home", "file"};
    for (int n = 0; n < 4000; ++n) {
        std::string t;
        const int len = static_cast<int>(rng() % 12);
        for (int k = 0; k < len; ++k) t += parts[rng() % parts.size()];
        same("generated " + std::to_string(n), request(t), budget);
    }
    // 1 MB adversarial texts: same answer as the oracle gives on the periodic 512-byte text, and fast.
    double worst = 0;
    for (const std::string unit : {"sk-", "a:", "passw", "private ", "api_", "secret-", "bearer", "s"}) {
        std::string t;
        while (t.size() < (1u << 20)) t += unit;
        const auto start = std::chrono::steady_clock::now();
        const auto got = mg::orch::promptMinimizationViolation(request(t), budget);
        const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        worst = std::max(worst, secs);
        ++cases;
        // The oracle (std::regex, recursive per repetition) cannot take 1 MB; the answer for a periodic text is local, so
        // it is computed on a 512-byte prefix of whole units.
        std::string shortText;
        while (shortText.size() < 512) shortText += unit;
        const auto want = oracle(request(shortText), budget);
        if (got != want) {
            ++failures;
            std::fprintf(stderr, "FAIL adversarial '%s': new %s, old %s\n", unit.c_str(), show(got).c_str(), show(want).c_str());
        }
#ifdef NDEBUG
        if (secs >= 1.0) {
            ++failures;
            std::fprintf(stderr, "FAIL adversarial '%s' took %.3f s\n", unit.c_str(), secs);
        }
#endif
    }
    std::printf("prompt_minimization_parity: %d cases, worst adversarial %.3f s\n", cases, worst);
    if (failures) {
        std::fprintf(stderr, "prompt_minimization_parity_check: %d failures\n", failures);
        return 1;
    }
    std::puts("prompt_minimization_parity_check: OK");
    return 0;
}
