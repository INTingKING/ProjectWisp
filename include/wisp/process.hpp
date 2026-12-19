#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace wisp {

int run_command(const std::vector<std::string>& args, const std::filesystem::path& cwd);

class PipedProcess {
public:
    PipedProcess(const std::vector<std::string>& args,
                 const std::filesystem::path& cwd,
                 const std::filesystem::path& stdout_path);
    ~PipedProcess();
    PipedProcess(const PipedProcess&) = delete;
    PipedProcess& operator=(const PipedProcess&) = delete;
    void write(const char* data, std::size_t size);
    int wait();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

bool file_nonempty(const std::filesystem::path& path);
void download_url(const std::string& url, const std::filesystem::path& dest, const std::filesystem::path& cwd);

}
