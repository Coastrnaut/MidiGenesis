// Adversarial fixture for the sandbox (MG-096). Each mode attempts something the sandbox must deny or stop.
#include "mg_test_main.h"
#include <winsock2.h>
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

MG_TEST_MAIN_ARGS(adversarial_worker, int argc, char** argv) {
    std::string mode = argc > 1 ? argv[1] : "ok";
    if (mode == "ok") { std::printf("HELLO\n"); return 0; }
    if (mode == "net") {
        WSADATA w;
        WSAStartup(MAKEWORD(2, 2), &w);
        SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_port = htons(static_cast<u_short>(argc > 2 ? std::atoi(argv[2]) : 80));
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        bool ok = false;
        if (s != INVALID_SOCKET) {
            u_long nb = 1;
            ioctlsocket(s, FIONBIO, &nb);  // bounded connect: isolated loopback drops packets silently
            int rc = connect(s, reinterpret_cast<sockaddr*>(&a), sizeof a);
            if (rc == 0) {
                ok = true;
            } else if (WSAGetLastError() == WSAEWOULDBLOCK) {
                fd_set wr, ex;
                FD_ZERO(&wr);
                FD_ZERO(&ex);
                FD_SET(s, &wr);
                FD_SET(s, &ex);
                timeval tv{2, 0};
                ok = select(0, nullptr, &wr, &ex, &tv) > 0 && FD_ISSET(s, &wr) && !FD_ISSET(s, &ex);
            }
        }
        std::printf(ok ? "NET_OK\n" : "NET_DENIED\n");
        return 0;
    }
    if (mode == "write" && argc > 2) {
        HANDLE h = CreateFileA(argv[2], GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        std::printf(h == INVALID_HANDLE_VALUE ? "WRITE_DENIED\n" : "WRITE_OK\n");
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        return 0;
    }
    if (mode == "read" && argc > 2) {
        HANDLE h = CreateFileA(argv[2], GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        std::printf(h == INVALID_HANDLE_VALUE ? "READ_DENIED\n" : "READ_OK\n");
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        return 0;
    }
    if (mode == "mem") {
        std::vector<char*> blocks;
        for (int i = 0; i < 64; ++i) {  // try to commit 2 GiB
            char* p = static_cast<char*>(VirtualAlloc(nullptr, 32u << 20, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
            if (!p) { std::printf("MEM_DENIED\n"); return 7; }
            for (std::size_t k = 0; k < (32u << 20); k += 4096) p[k] = 1;
            blocks.push_back(p);
        }
        std::printf("MEM_OK\n");
        return 0;
    }
    if (mode == "cpu") {
        volatile unsigned long long x = 0;
        for (;;) x = x + 1;
    }
    if (mode == "spawn") {
        STARTUPINFOA si{};
        si.cb = sizeof si;
        PROCESS_INFORMATION pi{};
        char cmd[] = "cmd.exe /c exit 0";
        BOOL ok = CreateProcessA(nullptr, cmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi);
        std::printf(ok ? "SPAWN_OK\n" : "SPAWN_DENIED\n");
        if (ok) { CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
        return 0;
    }
    return 2;
}
