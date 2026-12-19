#pragma once

#include <zlib.h>

#include <filesystem>
#include <memory>
#include <string>

namespace wisp {

struct GzCloser {
    void operator()(gzFile_s* file) const noexcept;
};

class GzipReader {
public:
    explicit GzipReader(const std::filesystem::path& path);
    bool read_line(std::string& line);
    int read(void* buffer, unsigned length);

private:
    std::unique_ptr<gzFile_s, GzCloser> file_;
    std::string pending_;
    bool exhausted_ = false;
};

}
