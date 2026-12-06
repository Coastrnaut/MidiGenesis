// draw-targets (MG-866; former tests/r6/fixture_manifest/draw_targets.py, MG-659 R6-004): the seeded redraw of the
// brief targets of the frozen main fixture set (checks/draw_targets.h, CPython random.Random in checks/py_random.h).
//   mg_repo_check draw-targets            print the 24 drawn sidecars as one JSON list (json.dumps(docs, indent=2))
//   mg_repo_check draw-targets --write    write tests/fixtures/r6/main/sidecars/main-NN.targets.json
// Exit 0, or 2 on a usage error. Used by fixture-manifest, which compares every committed sidecar with the redraw.
#include <cstdio>
#include <fstream>
#include <iterator>
#include <iostream>

#include "checks/draw_targets.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

int runDraw(const Context& ctx) {
    const auto docs = drawt::draw();
    if (ctx.args == std::vector<std::string>{"--write"}) {
        const fs::path out = ctx.root / "tests" / "fixtures" / "r6" / "main" / "sidecars";
        std::error_code ec;
        fs::create_directories(out, ec);
        for (const auto& d : docs) py::writeText(out / (d["brief_id"].str() + ".targets.json"), drawt::render(d));
        std::cout << "wrote " << docs.size() << " sidecars to " << out.string() << "\n";
        return kExitOk;
    }
    if (!ctx.args.empty()) {
        std::cerr << "usage: mg_repo_check draw-targets [--write]\n";
        return kExitError;
    }
    std::cout << py::dumps(py::Value::array(docs), 2, true) << "\n";
    return kExitOk;
}

void selfTestDraw(Cases& c, const Context& ctx) {
    // CPython reference values (python -c "import random; r = random.Random(N); print(r.getrandbits(32))").
    pyrandom::Random a(20261203);
    c.expect("getrandbits(32) of seed 20261203", a.getrandbits(32) == 3781886026ULL);
    pyrandom::Random b(-7);
    c.expect("seed -7 sequence", b.getrandbits(32) == 1390851128ULL && b.getrandbits(40) == 167279807972ULL && b.randrange(10, 1000) == 414);
    const auto docs = drawt::draw();
    c.expect("24 docs", docs.size() == 24);
    // The committed sidecars are the redraw, byte for byte.
    int same = 0;
    for (const auto& d : docs) {
        const auto p = ctx.root / "tests" / "fixtures" / "r6" / "main" / "sidecars" / (d["brief_id"].str() + ".targets.json");
        std::ifstream in(p, std::ios::binary);
        const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (bytes == drawt::render(d)) ++same;
    }
    c.expect("redraw equals the committed sidecars", same == 24, std::to_string(same) + " of 24 equal");
}

}  // namespace
}  // namespace mg::repo_check

MG_REPO_CHECK(draw_targets, "draw-targets", "MG-659/MG-866: seeded redraw of the R6 main fixture brief targets",
              mg::repo_check::runDraw, mg::repo_check::selfTestDraw);
