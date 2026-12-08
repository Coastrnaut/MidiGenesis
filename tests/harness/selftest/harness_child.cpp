// MG-966 (Round 7 HA): stand-in child program for core.r7_harness_helpers (run as `mg_core_tests r7_harness_child
// <mode> [args]`). Modes:
//   args <a>...        prints each argument on its own line, then exits 0
//   env <NAME>         prints `env=<value>` (or `env=(unset)`)
//   streams <code>     prints `out-line` to stdout and `err-line` to stderr, exits with <code>
//   sleep <seconds>    sleeps, then prints `woke` (the timeout case stops it first)
//   cat                copies stdin to stdout until EOF
//   echo-lines         answers each stdin line with `echo:<line>` (flushed) until EOF, then prints `bye`
//   planted-fail       a report with one failing check: must print the FAIL line, no OK line, exit non-zero
#include "mg_test_main.h"
#include "report.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

MG_TEST_MAIN_ARGS(r7_harness_child, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "r7_harness_child: mode missing\n");
        return 2;
    }
    const std::string mode = argv[1];
    if (mode == "args") {
        for (int i = 2; i < argc; ++i) {
            std::printf("%s\n", argv[i]);
        }
        return 0;
    }
    if (mode == "env" && argc >= 3) {
        const char* v = std::getenv(argv[2]);
        std::printf("env=%s\n", v ? v : "(unset)");
        return 0;
    }
    if (mode == "streams" && argc >= 3) {
        std::printf("out-line\n");
        std::fprintf(stderr, "err-line\n");
        return std::atoi(argv[2]);
    }
    if (mode == "sleep" && argc >= 3) {
        std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<long long>(std::atof(argv[2]) * 1000.0)));
        std::printf("woke\n");
        return 0;
    }
    if (mode == "cat") {
        std::string line;
        std::string all;
        char buf[1024];
        std::size_t n = 0;
        while ((n = std::fread(buf, 1, sizeof buf, stdin)) > 0) {
            all.append(buf, n);
        }
        std::fwrite(all.data(), 1, all.size(), stdout);
        return 0;
    }
    if (mode == "echo-lines") {
        std::string line;
        while (std::getline(std::cin, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            std::printf("echo:%s\n", line.c_str());
            std::fflush(stdout);
        }
        std::printf("bye\n");
        return 0;
    }
    if (mode == "planted-fail") {
        mgh::Report r("r7_harness_planted");
        r.check(true, "PLANT-001", "a passing check");
        r.check(false, "PLANT-002", "the planted failing check");
        return r.finish();
    }
    std::fprintf(stderr, "r7_harness_child: unknown mode %s\n", mode.c_str());
    return 2;
}
