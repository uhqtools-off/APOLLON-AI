// Trace de demarrage tres precoce et gestionnaire de crash (PS4).
// N'utilise ni stdio, ni allocation, ni mutex : seulement open/write/close et libkernel.
#include "core/trace.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <fcntl.h>
#include <orbis/libkernel.h>
#include <signal.h>
#include <sys/stat.h>
#include <ucontext.h>
#include <unistd.h>

namespace apollon {
namespace trace {
namespace {

int g_fd = -1;
uint64_t g_start_us = 0;
bool g_have_start = false;

void raw_write(const char* data, std::size_t len) {
    if (g_fd < 0) {
        return;
    }
    std::size_t off = 0;
    while (off < len) {
        const ssize_t n = ::write(g_fd, data + off, len - off);
        if (n <= 0) {
            break;
        }
        off += static_cast<std::size_t>(n);
    }
}

struct Writer {
    char buf[256];
    int len;

    Writer() : len(0) {}
    void ch(char c) {
        if (len < 250) {
            buf[len++] = c;
        }
    }
    void str(const char* s) {
        if (s == nullptr) {
            return;
        }
        while (*s != '\0' && len < 250) {
            buf[len++] = *s++;
        }
    }
    void u64(uint64_t v, bool hex) {
        char tmp[24];
        int n = 0;
        const uint64_t base = hex ? 16u : 10u;
        const char* digits = hex ? "0123456789ABCDEF" : "0123456789";
        if (v == 0) {
            tmp[n++] = '0';
        }
        while (v > 0) {
            tmp[n++] = digits[v % base];
            v /= base;
        }
        while (n > 0) {
            ch(tmp[--n]);
        }
    }
    void i64(long long v) {
        if (v < 0) {
            ch('-');
            const uint64_t u = static_cast<uint64_t>(-(v + 1)) + 1ull;
            u64(u, false);
        } else {
            u64(static_cast<uint64_t>(v), false);
        }
    }
    void flush() {
        if (g_fd >= 0 && len > 0) {
            raw_write(buf, static_cast<std::size_t>(len));
        }
        len = 0;
    }
};

uint64_t elapsed_ms() {
    if (!g_have_start) {
        return 0;
    }
    const uint64_t now = sceKernelGetProcessTime();
    return now >= g_start_us ? (now - g_start_us) / 1000ull : 0;
}

void write_line(const char* tag, bool with_value, long long value, bool hex) {
    if (g_fd < 0) {
        return;
    }
    Writer w;
    w.u64(elapsed_ms(), false);
    w.str("ms ");
    w.str(tag != nullptr ? tag : "?");
    if (with_value) {
        w.ch('=');
        if (hex) {
            w.str("0x");
            w.u64(static_cast<uint64_t>(value), true);
        } else {
            w.i64(value);
        }
    }
    w.ch('\n');
    w.flush();
}

void crash_handler(int sig, siginfo_t* info, void* ctx) {
    unsigned long long addr = 0;
    long long code = 0;
    if (info != nullptr) {
        addr = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(info->si_addr));
        code = static_cast<long long>(info->si_code);
    }
    unsigned long long rip = 0;
    unsigned long long rsp = 0;
    unsigned long long rbp = 0;
    if (ctx != nullptr) {
        const ucontext_t* uc = static_cast<const ucontext_t*>(ctx);
        rip = static_cast<unsigned long long>(uc->uc_mcontext.gregs[REG_RIP]);
        rsp = static_cast<unsigned long long>(uc->uc_mcontext.gregs[REG_RSP]);
        rbp = static_cast<unsigned long long>(uc->uc_mcontext.gregs[REG_RBP]);
    }
    Writer w;
    w.str("CRASH sig=");
    w.i64(sig);
    w.str(" code=");
    w.i64(code);
    w.str(" addr=0x");
    w.u64(addr, true);
    w.str(" rip=0x");
    w.u64(rip, true);
    w.str(" rsp=0x");
    w.u64(rsp, true);
    w.str(" rbp=0x");
    w.u64(rbp, true);
    w.ch('\n');
    w.flush();
    ::_exit(139);
}

void on_terminate() {
    Writer w;
    w.str("TERMINATE uncaught exception or abort\n");
    w.flush();
    ::_exit(134);
}

}  // namespace

void begin() {
    if (g_fd >= 0) {
        return;
    }
    static const char* const kDirs[2] = {"/data/apollon/logs", "/temp/apollon/logs"};
    for (int i = 0; i < 2 && g_fd < 0; ++i) {
        ::mkdir(i == 0 ? "/data/apollon" : "/temp/apollon", 0777);
        ::mkdir(kDirs[i], 0777);
        char path[128];
        std::size_t n = 0;
        const char* dir = kDirs[i];
        while (dir[n] != '\0' && n < 96) {
            path[n] = dir[n];
            ++n;
        }
        const char* suffix = "/boot_trace.log";
        for (std::size_t j = 0; suffix[j] != '\0'; ++j) {
            path[n++] = suffix[j];
        }
        path[n] = '\0';
        const int fd = ::open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (fd >= 0) {
            g_fd = fd;
        }
    }
    g_start_us = sceKernelGetProcessTime();
    g_have_start = true;
    if (g_fd >= 0) {
        const char header[] = "\n=== APOLLON boot trace ===\n";
        raw_write(header, sizeof(header) - 1);
    }
}

void mark(const char* tag) {
    write_line(tag, false, 0, false);
}

void mark_int(const char* tag, long long value) {
    write_line(tag, true, value, false);
}

void install_crash_handler() {
    struct sigaction sa;
    std::memset(&sa, 0, sizeof(sa));
    // L'en-tete OpenOrbis definit la macro sa_sigaction vers __sa_handler.sa_sigaction
    // alors que le membre de l'union s'appelle __sa_sigaction : acces direct.
    sa.__sa_handler.__sa_sigaction = crash_handler;
    sa.sa_flags = SA_SIGINFO;
    sigemptyset(&sa.sa_mask);
    const int sigs[5] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT};
    int first_error = 0;
    for (int i = 0; i < 5; ++i) {
        const int rc = ::sigaction(sigs[i], &sa, nullptr);
        if (rc != 0 && first_error == 0) {
            first_error = rc;
        }
    }
    if (first_error == 0) {
        mark("crash_handler:ok");
    } else {
        mark_int("crash_handler:rc", first_error);
    }
}

void install_terminate_handler() {
    std::set_terminate(on_terminate);
    mark("terminate_handler:ok");
}

}  // namespace trace
}  // namespace apollon
