// owner-scripts (CTest governance.owner_scripts / governance.owner_scripts_selftest; MG-865; successor of
// scripts/owner_scripts_check.py). Static checks of the owner tooling:
//   1. the owner CMake scripts cmake/owner/{owner_common,reaper_import,ableton_import,gpu_console_check,
//      midi_device_check}.cmake and docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1 exist (owner request
//      2026-12-05, MG-869: the owner tools moved from scripts/owner and scripts/daw to docs/lab/engineering/owner-tools);
//   2. docs/lab/engineering/owner-tools/ (and the former scripts/owner/ and scripts/daw/) hold no .ps1 except
//      hyperv-clean-vm.ps1, and the files this feature replaced are gone;
//   3. every CMake script stays portable (no PowerShell, cmd, windows.h, file(DOWNLOAD/UPLOAD), user-profile path);
//      every runner offers DRY_RUN with its "<name>: DRY RUN OK" line; the GPU check refuses a Remote Desktop session
//      before it looks up or runs any benchmark and sets QT_OPENGL=desktop; the MIDI check accepts only the kinds
//      physical and virtual; the DAW runners cap their timeouts (300 s REAPER, 1800 s Live) and report SKIPPED when the
//      DAW is absent;
//   4. hyperv-clean-vm.ps1 (the one PowerShell exception, owner-only) keeps the rules of the Python check: no
//      Invoke-Expression, no user-profile path, download only behind -AcceptDownload, -AcceptEvaluationLicense as a
//      precondition, network adapter removed and power cut with Stop-VM -TurnOff, -DryRun offered, every VM/disk/
//      download action inside a Step block; and it no longer dot-sources the deleted helper file;
//   5. the owner guide names every owner command and hyperv-clean-vm.ps1, the DAW guide names both DAW runners, and
//      neither (nor the release packaging table) names a replaced file.
// The PowerShell parse and dry runs of the Python check are not repeated here (the new test code starts no PowerShell);
// the dry runs of the CMake scripts run in CTest governance.r6_owner_tools_cmake.
// Output: one "ERROR <text>" line per problem (exit 1), else "owner_scripts_check: OK (...)" (exit 0).
#include <cctype>
#include <iostream>
#include <map>
#include <regex>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

struct OwnerScript {
    const char* file;   // under cmake/owner/
    const char* label;  // dry-run line prefix; empty for the include-only module
};
const OwnerScript kCMake[] = {
    {"owner_common.cmake", ""},
    {"reaper_import.cmake", "reaper_import"},
    {"ableton_import.cmake", "ableton_import"},
    {"gpu_console_check.cmake", "gpu-console-check"},
    {"midi_device_check.cmake", "midi-device-check"},
};
constexpr const char* kOwnerTools = "docs/lab/engineering/owner-tools/";
constexpr const char* kHyperV = "docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1";
constexpr const char* kOwnerDoc = "docs/lab/owner/owner-validation.md";
constexpr const char* kDawDoc = "docs/lab/reference/guides/daw-compatibility.md";  // RP-186: moved from docs/guides/
constexpr const char* kPackaging = "docs/lab/engineering/release/packaging.md";
const char* const kReplaced[] = {
    "scripts/daw/run_reaper_import.ps1",  "scripts/daw/run_ableton_import.ps1", "scripts/owner/gpu-console-check.ps1",
    "scripts/owner/midi-device-check.ps1", "scripts/owner/owner-common.ps1",    "scripts/owner_scripts_check.py",
};
// Actions in hyperv-clean-vm.ps1 that change the host or the VM; each must sit inside a Step { ... } block.
const char* const kGuarded[] = {"New-VHD",          "Mount-VHD",           "New-VM",         "Remove-VM",
                                "Start-VM",         "Stop-VM",             "Start-BitsTransfer", "Expand-WindowsImage",
                                "Initialize-Disk",  "Copy-Item -ToSession", "Set-VMFirmware", "Remove-VMNetworkAdapter"};

std::string baseName(const std::string& rel) {
    const auto p = rel.find_last_of('/');
    return p == std::string::npos ? rel : rel.substr(p + 1);
}

std::string normalise(std::string text) {
    if (text.size() >= 3 && text.compare(0, 3, "\xEF\xBB\xBF") == 0) text.erase(0, 3);
    std::string out;
    out.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') {
            out += '\n';
            if (i + 1 < text.size() && text[i + 1] == '\n') ++i;
        } else {
            out += text[i];
        }
    }
    return out;
}

bool has(const std::string& s, std::string_view needle) { return s.find(needle) != std::string::npos; }

// PowerShell: block comments <# ... #> removed, then every line starting with # blanked (line count kept).
std::string stripPsComments(const std::string& text) {
    static const std::regex block("<#[\\s\\S]*?#>");
    const std::string noBlock = std::regex_replace(text, block, "");
    std::string out;
    std::size_t start = 0;
    bool first = true;
    while (start <= noBlock.size()) {
        auto end = noBlock.find('\n', start);
        if (end == std::string::npos) end = noBlock.size();
        std::string line = noBlock.substr(start, end - start);
        const auto nb = line.find_first_not_of(" \t\v\f");
        if (nb != std::string::npos && line[nb] == '#') line.clear();
        if (!first) out += '\n';
        out += line;
        first = false;
        if (end == noBlock.size()) break;
        start = end + 1;
    }
    return out;
}

// CMake: full-line comments blanked (line count kept).
std::string stripCMakeComments(const std::string& text) {
    std::string out;
    std::size_t start = 0;
    while (start < text.size()) {
        auto end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(start, end - start);
        const auto nb = line.find_first_not_of(" \t");
        if (nb != std::string::npos && line[nb] == '#') line.clear();
        out += line;
        out += '\n';
        start = end + 1;
    }
    return out;
}

// (action, line) for guarded actions outside the braces of a `Step "..." {` block or of a helper function that is only
// called from Step blocks (Wait-Guest, Resolve-OfficialUrl).
std::vector<std::pair<std::string, int>> unguardedActions(const std::string& code) {
    static const std::regex opener("^\\s*(\\$\\w+\\s*=\\s*)?Step\\s+\"[^\\n]*\\{\\s*$|^function (Wait-Guest|Resolve-OfficialUrl)\\b[^\\n]*\\{\\s*$");
    std::vector<std::pair<std::size_t, std::size_t>> spans;
    std::size_t start = 0;
    while (start < code.size()) {
        auto end = code.find('\n', start);
        if (end == std::string::npos) end = code.size();
        const std::string line = code.substr(start, end - start);
        if (std::regex_search(line, opener)) {
            const auto brace = start + line.find_last_of('{');
            int depth = 0;
            std::size_t j = brace;
            for (; j < code.size(); ++j) {
                if (code[j] == '{') ++depth;
                if (code[j] == '}') --depth;
                if (depth == 0) break;
            }
            spans.emplace_back(start + line.find_first_not_of(" \t"), j);
        }
        start = end + 1;
    }
    std::vector<std::pair<std::string, int>> bad;
    for (const char* action : kGuarded) {
        const std::string a(action);
        std::size_t pos = 0;
        while ((pos = code.find(a, pos)) != std::string::npos) {
            const std::size_t after = pos + a.size();
            const bool wordEnd = after >= code.size() || !(std::isalnum(static_cast<unsigned char>(code[after])) || code[after] == '_');
            if (wordEnd) {
                bool inside = false;
                for (const auto& [s, e] : spans)
                    if (s <= pos && pos <= e) inside = true;
                if (!inside) {
                    int line = 1;
                    for (std::size_t i = 0; i < pos; ++i)
                        if (code[i] == '\n') ++line;
                    bad.emplace_back(a, line);
                }
            }
            pos = after;
        }
    }
    return bad;
}

void hypervProblems(const std::string& rawText, std::vector<std::string>& out) {
    const std::string name = "hyperv-clean-vm.ps1";
    const std::string text = normalise(rawText);
    static const std::regex iex("\\bInvoke-Expression\\b|(^|[\\s;|])iex\\s", std::regex::icase);
    static const std::regex profile("[a-z]:\\\\users\\\\[a-z0-9_.-]+", std::regex::icase);
    if (std::regex_search(text, iex)) out.push_back(name + ": uses Invoke-Expression");
    if (std::regex_search(text, profile)) out.push_back(name + ": contains a user-profile path");
    const std::string code = stripPsComments(text);
    if (!has(code, "[switch]$AcceptDownload") || !has(code, "elseif ($AcceptDownload)"))
        out.push_back(name + ": download must depend on -AcceptDownload");
    if (!has(code, "-AcceptEvaluationLicense given")) out.push_back(name + ": -AcceptEvaluationLicense must be a precondition");
    if (!has(code, "Remove-VMNetworkAdapter") || !has(code, "Stop-VM -Name $VmName -TurnOff"))
        out.push_back(name + ": must remove the network adapter and cut power with Stop-VM -TurnOff");
    if (!has(code, "[switch]$DryRun")) out.push_back(name + ": must offer -DryRun");
    for (const auto& [a, n] : unguardedActions(code))
        out.push_back(name + ": '" + a + "' outside a Step block (line " + std::to_string(n) + ")");
    static const std::regex dotSource("(^|\\n)\\s*\\.\\s+[^\\n]*owner-common\\.ps1");
    if (std::regex_search(code, dotSource)) out.push_back(name + ": dot-sources the deleted owner-common.ps1");
}

void cmakeProblems(const OwnerScript& s, const std::string& rawText, std::vector<std::string>& out) {
    const std::string rel = std::string("cmake/owner/") + s.file;
    const std::string text = normalise(rawText);
    const std::string code = stripCMakeComments(text);
    static const std::regex ps("\\b(powershell|pwsh)\\b", std::regex::icase);
    static const std::regex cmd("(COMMAND\\s+\"?cmd(\\.exe)?\"?\\s)|(\\bcmd(\\.exe)?\\s+/c\\b)", std::regex::icase);
    static const std::regex winh("windows\\.h", std::regex::icase);
    static const std::regex dl("file\\s*\\(\\s*(DOWNLOAD|UPLOAD)\\b", std::regex::icase);
    static const std::regex profile("[a-z]:[\\\\/]+users[\\\\/]+[a-z0-9_.-]+", std::regex::icase);
    if (std::regex_search(code, ps)) out.push_back(rel + ": calls PowerShell");
    if (std::regex_search(code, cmd)) out.push_back(rel + ": calls cmd");
    if (std::regex_search(code, winh)) out.push_back(rel + ": uses windows.h");
    if (std::regex_search(code, dl)) out.push_back(rel + ": downloads or uploads a file");
    if (std::regex_search(text, profile)) out.push_back(rel + ": contains a user-profile path");
    const std::string label = s.label;
    if (label.empty()) return;
    if (!has(code, "DRY_RUN") || !has(code, label + ": DRY RUN OK"))
        out.push_back(rel + ": must offer DRY_RUN ending with '" + label + ": DRY RUN OK'");
    if (label == "gpu-console-check") {
        const auto refuse = code.find("REFUSED");
        const auto bench = code.find("owner_run_benchmarks");
        const auto lookup = code.find("owner_find_program");
        if (refuse == std::string::npos || bench == std::string::npos || refuse > bench ||
            (lookup != std::string::npos && refuse > lookup))
            out.push_back(rel + ": must refuse a Remote Desktop session before running any benchmark");
        static const std::regex gl("set\\s*\\(\\s*ENV\\{QT_OPENGL\\}\\s+\"desktop\"\\s*\\)");
        if (!std::regex_search(code, gl)) out.push_back(rel + ": must set QT_OPENGL=desktop (no silent software OpenGL)");
    }
    if (label == "midi-device-check" && !has(code, "^(physical|virtual)$"))
        out.push_back(rel + ": runs must be labelled physical or virtual");
    static const std::regex cap300("TIMEOUT GREATER 300\\b"), cap1800("TIMEOUT GREATER 1800\\b");
    if (label == "reaper_import" && (!std::regex_search(code, cap300) || !has(code, "SKIPPED")))
        out.push_back(rel + ": must cap TIMEOUT at 300 s and report SKIPPED without REAPER");
    if (label == "ableton_import" && (!std::regex_search(code, cap1800) || !has(code, "SKIPPED")))
        out.push_back(rel + ": must cap TIMEOUT at 1800 s and report SKIPPED without Live");
}

std::vector<std::string> problems(const Context& ctx) {
    std::vector<std::string> out;
    int found = 0;
    for (const auto& s : kCMake) {
        const auto text = readText(ctx.root / "cmake" / "owner" / s.file);
        if (!text) {
            out.push_back(std::string("missing cmake/owner/") + s.file);
            continue;
        }
        ++found;
        cmakeProblems(s, *text, out);
    }
    if (const auto hv = readText(ctx.root / pathFromUtf8(kHyperV))) hypervProblems(*hv, out);
    else out.push_back(std::string("missing ") + kHyperV);
    for (const auto& rel : listFiles(ctx.root, ctx.files)) {
        const bool ownerOrDaw = rel.rfind(kOwnerTools, 0) == 0 || rel.rfind("scripts/owner/", 0) == 0 ||
                                rel.rfind("scripts/daw/", 0) == 0;
        if (ownerOrDaw && asciiLower(pySuffix(rel)) == ".ps1" && rel != kHyperV)
            out.push_back(rel + ": PowerShell file outside the hyperv-clean-vm.ps1 exception");
        else if (!ownerOrDaw && rel == "scripts/owner_scripts_check.py")
            out.push_back(rel + ": replaced by mg_repo_check owner-scripts and must be deleted");
    }
    const auto checkDoc = [&](const char* doc, std::vector<std::string> need, bool required) {
        const auto text = readText(ctx.root / pathFromUtf8(doc));
        if (!text) {
            if (required) out.push_back(std::string("missing ") + doc);
            return;
        }
        const std::string name = baseName(doc);
        for (const auto& n : need)
            if (!has(*text, n)) out.push_back(name + " does not describe " + n);
        for (const char* r : kReplaced)
            if (has(*text, baseName(r))) out.push_back(name + " names the deleted " + r);
    };
    checkDoc(kOwnerDoc,
             {"cmake/owner/reaper_import.cmake", "cmake/owner/ableton_import.cmake", "cmake/owner/gpu_console_check.cmake",
              "cmake/owner/midi_device_check.cmake", "hyperv-clean-vm.ps1"},
             true);
    checkDoc(kDawDoc, {"cmake/owner/reaper_import.cmake", "cmake/owner/ableton_import.cmake"}, true);
    checkDoc(kPackaging, {}, false);
    (void)found;
    return out;
}

int run(const Context& ctx) {
    const auto probs = problems(ctx);
    for (const auto& p : probs) std::cout << "ERROR " << p << "\n";
    if (!probs.empty()) return kExitDefects;
    std::cout << "owner_scripts_check: OK (" << std::size(kCMake)
              << " CMake owner scripts portable with dry runs, hyperv-clean-vm.ps1 safety rules, guides current)\n";
    return kExitOk;
}

// ---------------------------------------------------------------- self-test

std::string replaceOnce(std::string s, const std::string& from, const std::string& to, bool all = false) {
    std::size_t p = 0;
    while ((p = s.find(from, p)) != std::string::npos) {
        s.replace(p, from.size(), to);
        p += to.size();
        if (!all) break;
    }
    return s;
}

void selfTest(Cases& c, const Context& ctx) {
    std::vector<std::string> rels = {kHyperV, kOwnerDoc, kDawDoc};
    for (const auto& s : kCMake) rels.push_back(std::string("cmake/owner/") + s.file);
    std::map<std::string, std::string> base;
    for (const auto& r : rels) {
        const auto t = readText(ctx.root / pathFromUtf8(r));
        if (!t) {
            c.expect("baseline-" + r, false, "cannot read " + r + " under the root");
            return;
        }
        base[r] = *t;
    }
    const auto plant = [&](const std::string& tag, const std::map<std::string, std::string>& over,
                           const std::vector<std::string>& extra = {}) {
        TempTree t("owner_" + tag);
        for (const auto& [r, text] : base) t.write(r, over.count(r) ? over.at(r) : text);
        for (const auto& e : extra) t.write(e, "x\n");
        Context k;
        k.root = t.root();
        return runCaptured(&run, k);
    };
    {
        const auto o = plant("clean", {});
        std::string why = "the copied tree must pass:";
        for (const auto& l : o.lines) why += " | " + l;
        c.expect("clean", o.exit == 0 && o.contains("owner_scripts_check: OK"), why);
    }
    struct Bad {
        const char* name;
        std::string file, from, to, needle;
    };
    const std::string gpu = "cmake/owner/gpu_console_check.cmake", midi = "cmake/owner/midi_device_check.cmake";
    const std::string reaper = "cmake/owner/reaper_import.cmake", live = "cmake/owner/ableton_import.cmake";
    const std::string common = "cmake/owner/owner_common.cmake";
    const std::vector<Bad> bads = {
        {"cmake-powershell", common, "include_guard(GLOBAL)", "include_guard(GLOBAL)\nexecute_process(COMMAND powershell -NoProfile)",
         "cmake/owner/owner_common.cmake: calls PowerShell"},
        {"cmake-cmd", reaper, "include(", "execute_process(COMMAND cmd /c dir)\ninclude(", "cmake/owner/reaper_import.cmake: calls cmd"},
        {"cmake-download", live, "include(", "file(DOWNLOAD https://example.org/x x)\ninclude(",
         "cmake/owner/ableton_import.cmake: downloads or uploads a file"},
        {"cmake-profile-path", midi, "include(", "set(X \"C:/Users/someone/x\")\ninclude(", "cmake/owner/midi_device_check.cmake: contains a user-profile path"},
        {"cmake-windows-h", common, "include_guard(GLOBAL)", "include_guard(GLOBAL)\nset(H windows.h)", "cmake/owner/owner_common.cmake: uses windows.h"},
        {"no-dry-run", reaper, "reaper_import: DRY RUN OK", "reaper_import: ok", "cmake/owner/reaper_import.cmake: must offer DRY_RUN"},
        {"gpu-late-refusal", gpu, "if(remote)\n    owner_say(\"REFUSED", "owner_run_benchmarks()\nif(remote)\n    owner_say(\"REFUSED",
         "cmake/owner/gpu_console_check.cmake: must refuse a Remote Desktop session before running any benchmark"},
        {"gpu-software-gl", gpu, "set(ENV{QT_OPENGL} \"desktop\")", "set(ENV{QT_OPENGL} \"software\")",
         "cmake/owner/gpu_console_check.cmake: must set QT_OPENGL=desktop"},
        {"midi-kind", midi, "^(physical|virtual)$", "^(.*)$", "cmake/owner/midi_device_check.cmake: runs must be labelled physical or virtual"},
        {"reaper-cap", reaper, "TIMEOUT GREATER 300", "TIMEOUT GREATER 3000", "cmake/owner/reaper_import.cmake: must cap TIMEOUT at 300 s"},
        {"live-cap", live, "TIMEOUT GREATER 1800", "TIMEOUT GREATER 18000", ""},
        {"hyperv-iex", kHyperV, "$ErrorActionPreference = 'Stop'", "$ErrorActionPreference = 'Stop'\nInvoke-Expression $x",
         "hyperv-clean-vm.ps1: uses Invoke-Expression"},
        {"hyperv-profile", kHyperV, "$ErrorActionPreference = 'Stop'", "$ErrorActionPreference = 'Stop'\n# C:\\Users\\someone\\x",
         "hyperv-clean-vm.ps1: contains a user-profile path"},
        {"hyperv-unguarded", kHyperV, "$ErrorActionPreference = 'Stop'", "$ErrorActionPreference = 'Stop'\nRemove-VM -Name a",
         "hyperv-clean-vm.ps1: 'Remove-VM' outside a Step block"},
        {"hyperv-download", kHyperV, "elseif ($AcceptDownload)", "elseif ($true)", "hyperv-clean-vm.ps1: download must depend on -AcceptDownload"},
        {"hyperv-dryrun", kHyperV, "[switch]$DryRun", "[switch]$Dry", "hyperv-clean-vm.ps1: must offer -DryRun"},
        {"hyperv-license", kHyperV, "-AcceptEvaluationLicense given", "-AcceptEvaluationLicense", "hyperv-clean-vm.ps1: -AcceptEvaluationLicense must be a precondition"},
        {"hyperv-dot-source", kHyperV, "$ErrorActionPreference = 'Stop'", "$ErrorActionPreference = 'Stop'\n. (Join-Path $PSScriptRoot 'owner-common.ps1')",
         "hyperv-clean-vm.ps1: dot-sources the deleted owner-common.ps1"},
        {"doc-missing-command", kOwnerDoc, "cmake/owner/gpu_console_check.cmake", "the GPU script",
         "owner-validation.md does not describe cmake/owner/gpu_console_check.cmake"},
        {"doc-deleted-script", kDawDoc, "cmake/owner/reaper_import.cmake", "cmake/owner/reaper_import.cmake (was run_reaper_import.ps1)",
         "daw-compatibility.md names the deleted scripts/daw/run_reaper_import.ps1"},
    };
    // The no-dry-run case removes every "DRY RUN OK" line (reaper_import has one per path since MG-1392), as does the
    // owner-doc case for its file name.
    for (const auto& b : bads) {
        const std::string mutated = replaceOnce(normalise(base[b.file]), b.from, b.to,
                                                  b.file == kOwnerDoc || std::string(b.name) == "no-dry-run");
        if (mutated == normalise(base[b.file])) {
            c.expect(std::string(b.name) + "-applies", false, "planted change did not apply: " + b.from);
            continue;
        }
        const auto o = plant(b.name, {{b.file, mutated}});
        const std::string needle = b.needle.empty() ? std::string("cmake/owner/ableton_import.cmake: must cap TIMEOUT at 1800 s and report SKIPPED") : b.needle;
        c.expect(b.name, o.exit == 1 && o.contains("ERROR " + needle), "expected: " + needle);
    }
    {
        const auto o = plant("stray_ps1", {}, {"scripts/daw/run_reaper_import.ps1", "scripts/owner_scripts_check.py"});
        c.expect("stray-ps1", o.exit == 1 && o.contains("ERROR scripts/daw/run_reaper_import.ps1: PowerShell file outside"),
                 "a .ps1 in scripts/daw must be reported");
        c.expect("python-check-left", o.contains("ERROR scripts/owner_scripts_check.py: replaced by mg_repo_check owner-scripts"),
                 "the replaced Python check must be reported");
    }
    {
        const std::string stray = std::string(kOwnerTools) + "daw/run_x.ps1";
        const auto o = plant("stray_ps1_owner_tools", {}, {stray});
        c.expect("stray-ps1-owner-tools", o.exit == 1 && o.contains("ERROR " + stray + ": PowerShell file outside"),
                 "a .ps1 in docs/lab/engineering/owner-tools other than hyperv-clean-vm.ps1 must be reported");
    }
    {
        TempTree t("owner_missing");
        for (const auto& [r, text] : base)
            if (r != gpu) t.write(r, text);
        Context k;
        k.root = t.root();
        const auto o = runCaptured(&run, k);
        c.expect("missing-script", o.exit == 1 && o.contains("ERROR missing cmake/owner/gpu_console_check.cmake"), "missing script");
    }
}

}  // namespace

MG_REPO_CHECK(owner_scripts, "owner-scripts", "owner CMake scripts, hyperv-clean-vm.ps1 safety rules and owner guides (MG-865)",
              run, selfTest);

}  // namespace mg::repo_check
