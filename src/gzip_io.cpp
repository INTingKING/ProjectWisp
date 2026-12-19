#include "wisp/gzip_io.hpp"

#include <stdexcept>

namespace wisp {

void GzCloser::operator()(gzFile_s* file) const noexcept {
    if (file != nullptr) {
        gzclose(file);
    }
}

GzipReader::GzipReader(const std::filesystem::path& path)
    : file_(gzopen(path.string().c_str(), "rb")) {
    if (!file_) {
        throw std::runtime_error("failed to open gzip file: " + path.string());
    }
}

int GzipReader::read(void* buffer, unsigned length) {
    const int got = gzread(file_.get(), buffer, length);
    if (got < 0) {
        throw std::runtime_error("failed to read gzip file");
    }
    if (got == 0) {
        exhausted_ = true;
    }
    return got;
}

bool GzipReader::read_line(std::string& line) {
    line.clear();
    while (true) {
        const auto newline = pending_.find('\n');
        if (newline != std::string::npos) {
            line = pending_.substr(0, newline);
            pending_.erase(0, newline + 1);
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            return true;
        }
        if (exhausted_) {
            if (pending_.empty()) {
                return false;
            }
            line = pending_;
            pending_.clear();
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            return true;
        }
        char buffer[8192];
        const int got = read(buffer, sizeof(buffer));
        if (got > 0) {
            pending_.append(buffer, static_cast<std::size_t>(got));
        }
    }
}

}
