// Journal fichier tolerant aux appels concurrents (un fil d'ecriture a la fois).
#pragma once

#include <mutex>
#include <string>

namespace apollon {

class Log {
public:
    void set_path(const std::string& path);
    std::string path() const;
    void line(const std::string& text);
    void printf(const char* fmt, ...);

private:
    mutable std::mutex mu_;
    std::string path_;
};

}  // namespace apollon
