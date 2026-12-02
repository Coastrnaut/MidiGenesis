# MG-602: regenerates src/shell/levels.cpp from docs/round4/ux/ia-catalogue.json.
# Usage: python -I gen_levels.py <repo root> <repo root>/src/shell
import json, sys
from pathlib import Path
root = Path(sys.argv[1]); out = Path(sys.argv[2])
d = json.load(open(root / 'docs/round4/ux/ia-catalogue.json', encoding='utf-8'))
ov = {'area:levelToggle', 'dock:instrumentPreviewDock'}
items = [i for i in d['items'] if i['home']['type'] != 'retire']
def simple(i): return i['id'] in ov or i['home']['type'] == 'settings' or i['primary'] or 'new_user' in i['users']
def fmt(lst):
    line = '        '; o = []
    for x in lst:
        s = '"%s", ' % x
        if len(line) + len(s) > 118: o.append(line.rstrip()); line = '        '
        line += s
    o.append(line.rstrip()); return '\n'.join(o)
S = [i['id'] for i in items if simple(i)]; A = [i['id'] for i in items]
print(len(S), len(A))
cpp = '''// Round 4 Simple and Professional levels (MG-602). See include/midigenesis/shell/levels.h.
#include "midigenesis/shell/levels.h"

#include <algorithm>

namespace mg::shell::levels {

const std::vector<Override>& overrides() {
    static const std::vector<Override> o = {
        {"area:levelToggle", Level::Simple, "the switch itself must be visible at both levels, or Simple could not be left"},
        {"dock:instrumentPreviewDock", Level::Simple,
         "the MG-395 Simple Arrange layout shows it: hearing the instrument while editing is core editing"},
    };
    return o;
}

Level minimumLevel(const ItemFacts& f) {
    for (const auto& o : overrides())
        if (o.id == f.id) return o.level;
    if (f.homeType == "settings") return Level::Simple;  // settings are never hidden by the level
    if (f.primary || f.newUser) return Level::Simple;
    return Level::Professional;
}

bool visibleAt(const ItemFacts& f, Level l) { return l == Level::Professional || minimumLevel(f) == Level::Simple; }

// Generated from docs/round4/ux/ia-catalogue.json by the rule above (retired items left out); core.shell_levels
// compares both tables with the catalogue, so a catalogue change fails CTest until they are updated.
const std::vector<std::string_view>& simpleItems() {
    static const std::vector<std::string_view> s = {
''' + fmt(S) + '''
    };
    return s;
}

const std::vector<std::string_view>& catalogueItems() {
    static const std::vector<std::string_view> v = {
''' + fmt(A) + '''
    };
    return v;
}

bool itemVisibleAt(std::string_view id, Level l) {
    if (l == Level::Professional) return true;
    const auto& all = catalogueItems();
    if (std::find(all.begin(), all.end(), id) == all.end()) return true;  // not catalogued: shown at both levels
    const auto& simple = simpleItems();
    return std::find(simple.begin(), simple.end(), id) != simple.end();
}

}  // namespace mg::shell::levels
'''
(out / 'levels.cpp').write_text(cpp, encoding='utf-8')
