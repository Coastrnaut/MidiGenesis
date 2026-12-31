// MG-4144: does this command line ask for help? Every program asks this first, before it opens a file, a song, a key or
// a provider, so that `--help` added to a finished line never does what the line says.
#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace mg {

// Takes `--help` and `-h` out of words[from..] and says whether there was one. `--help` always asks for help. `-h` may
// be the value of the option before it: takesValue(name without its dashes) says so.
inline bool takeHelp(std::vector<std::string>& words, std::size_t from, const std::function<bool(const std::string&)>& takesValue = {}) {
    bool asked = false;
    std::vector<std::string> kept(words.begin(), words.begin() + static_cast<std::ptrdiff_t>(from < words.size() ? from : words.size()));
    for (std::size_t i = from; i < words.size(); ++i) {
        const bool afterOption = i > from && words[i - 1].rfind("--", 0) == 0;
        const bool isValue = words[i] == "-h" && afterOption && takesValue && takesValue(words[i - 1].substr(2));
        if (words[i] == "--help" || (words[i] == "-h" && !isValue)) asked = true;
        else kept.push_back(words[i]);
    }
    words = std::move(kept);
    return asked;
}

}  // namespace mg
