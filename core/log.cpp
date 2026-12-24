#include "core/log.hpp"

#include <cstdarg>
#include <cstdio>
#ifndef _WIN32
#include <fcntl.h>
#include <unistd.h>
#endif

#include "core/text.hpp"

namespace apollon {

void Log::set_path(const std::string& path) {
    std::lock_guard<std::mutex> lock(mu_);
    path_ = path;
}

std::string Log::path() const {
    std::lock_guard<std::mutex> lock(mu_);
    return path_;
}

void Log::line(const std::string& text) {
    std::lock_guard<std::mutex> lock(mu_);
    if (path_.empty()) {
        return;
    }
#ifdef _WIN32
    std::FILE* file = std::fopen(path_.c_str(), "ab");
    if (file == nullptr) {
        return;
    }
    std::fwrite(text.data(), 1, text.size(), file);
    std::fputc('\n', file);
    std::fclose(file);
#else
    // PS4 : open/write/close bruts (O_APPEND natif), sans FILE ni tampon stdio.
    const int fd = ::open(path_.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) {
        return;
    }
    const char* data = text.data();
    std::size_t remaining = text.size();
    while (remaining > 0) {
        const ssize_t n = ::write(fd, data, remaining);
        if (n <= 0) {
            break;
        }
        data += n;
        remaining -= static_cast<std::size_t>(n);
    }
    const char nl = '\n';
    (void)::write(fd, &nl, 1);
    ::close(fd);
#endif
}

void Log::printf(const char* fmt, ...) {
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    const int n = std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (n <= 0) {
        return;
    }
    if (static_cast<std::size_t>(n) < sizeof(buf)) {
        line(std::string(buf, static_cast<std::size_t>(n)));
        return;
    }
    std::string out(static_cast<std::size_t>(n) + 1, '\0');
    va_start(args, fmt);
    std::vsnprintf(&out[0], out.size(), fmt, args);
    va_end(args);
    out.resize(static_cast<std::size_t>(n));
    line(out);
}

}  // namespace apollon
