// Licence classes of the evidence release (MG-1247); see licences.h.
#include "licences.h"

#include <algorithm>
#include <cctype>

namespace mgevidence {

namespace {

bool endsWithCi(const std::string& s, const std::string& suffix) {
    if (s.size() < suffix.size()) return false;
    for (std::size_t i = 0; i < suffix.size(); ++i)
        if (std::tolower(static_cast<unsigned char>(s[s.size() - suffix.size() + i])) != suffix[i]) return false;
    return true;
}

bool knownClass(const std::string& c) {
    for (const auto& k : licenceClasses())
        if (c == k.name) return true;
    return false;
}

}  // namespace

const std::vector<LicenceClass>& licenceClasses() {
    static const std::vector<LicenceClass> classes = {
        {"code_mit", "MIT licence of the MidiGenesis repository (LICENSE)"},
        {"model_output", "the model provider's terms of use for generated output"},
        {"soundfont_render", "the licence of the SoundFont used for the render"},
    };
    return classes;
}

std::string licenceClassFor(const std::string& relPath) {
    for (const char* ext : {".wav", ".flac", ".ogg", ".mp3"})
        if (endsWithCi(relPath, ext)) return "soundfont_render";
    const std::string folder = "model-outputs/";
    if (relPath.rfind(folder, 0) == 0 || relPath.find("/" + folder) != std::string::npos) return "model_output";
    return "code_mit";
}

mg::Json licenceMap(const mg::Json& outputs) {
    mg::Json map = mg::Json::object();
    if (outputs.isObject())
        for (const auto& [name, hash] : outputs.asObject()) map[name] = mg::Json(licenceClassFor(name));
    return map;
}

std::vector<std::string> licenceReadmeLines() {
    std::vector<std::string> lines = {"## Licence classes", "",
                                      "Every released file has one class in the manifest's `licences` map:", ""};
    for (const auto& c : licenceClasses()) lines.push_back(std::string("- `") + c.name + "`: " + c.terms);
    return lines;
}

std::vector<std::pair<std::string, std::string>> licenceDefects(const mg::Json& manifest, const std::string& readme,
                                                                bool readmePresent) {
    std::vector<std::pair<std::string, std::string>> out;
    const mg::Json empty = mg::Json::object();
    const mg::Json& outputs = manifest.isObject() && manifest.contains("outputs") && manifest["outputs"].isObject()
                                  ? manifest["outputs"] : empty;
    const mg::Json& map = manifest.isObject() && manifest.contains("licences") && manifest["licences"].isObject()
                              ? manifest["licences"] : empty;
    for (const auto& [name, hash] : outputs.asObject()) {
        if (!map.contains(name) || !map[name].isString()) {
            out.emplace_back("licence_missing", name + ": no licence class");
            continue;
        }
        const std::string c = map[name].asString();
        if (!knownClass(c)) out.emplace_back("licence_unknown", name + ": unknown licence class " + c);
    }
    for (const auto& [name, cls] : map.asObject())
        if (!outputs.contains(name)) out.emplace_back("licence_extra", name + ": licence class for a file that is not released");
    // The section runs from its heading to the next "## " heading.
    std::string section;
    if (readmePresent) {
        const std::string head = "## Licence classes";
        std::size_t at = std::string::npos;
        for (std::size_t p = readme.find(head); p != std::string::npos; p = readme.find(head, p + 1))
            if ((p == 0 || readme[p - 1] == '\n') &&
                (p + head.size() == readme.size() || readme[p + head.size()] == '\n' || readme[p + head.size()] == '\r')) {
                at = p + head.size();
                break;
            }
        if (at != std::string::npos) {
            const std::size_t next = readme.find("\n## ", at);
            section = readme.substr(at, next == std::string::npos ? std::string::npos : next - at);
        }
    }
    for (const auto& c : licenceClasses()) {
        const std::string tick = std::string("`") + c.name + "`";
        bool listed = false;
        std::size_t start = 0;
        while (start <= section.size()) {
            const std::size_t end = section.find('\n', start);
            const std::string line = section.substr(start, end == std::string::npos ? std::string::npos : end - start);
            if (line.rfind("- ", 0) == 0 && line.find(tick) != std::string::npos) listed = true;
            if (end == std::string::npos) break;
            start = end + 1;
        }
        if (!listed) out.emplace_back("licence_readme", std::string(c.name) + ": not listed in README.md \"## Licence classes\"");
    }
    return out;
}

}  // namespace mgevidence
