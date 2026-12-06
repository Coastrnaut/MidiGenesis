// mgl-grammar-diff (MG-727, R6-171) stub (red phase).
#include <iostream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {
int run(const Context&) {
    std::cout << "mgl grammar diff: not implemented\n";
    return kExitDefects;
}
void selfTest(Cases&, const Context&) {}
}  // namespace

MG_REPO_CHECK(mgl_grammar_diff, "mgl-grammar-diff", "MG-727: MGL grammar changes classified; revision bump enforced", run,
              selfTest);

}  // namespace mg::repo_check
