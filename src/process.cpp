#include "wisp/process.hpp"

#include <stdexcept>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace wisp {
namespace {

#ifdef _WIN32
std::string quote_windows_arg(const std::string& arg) {
    if (arg.find_first_of(" \t\"") == std::string::npos) {
        return arg;
    }
    std::string quoted = "\"";
    for (const char ch : arg) {
        if (ch == '"') {
            quoted += "\\\"";
        } else {
            quoted.push_back(ch);
        }
    }
    quoted.push_back('"');
    return quoted;
}

std::string join_windows_command(const std::vector<std::string>& args) {
    std::string command;
    for (std::size_t i = 0uz; i < args.size(); ++i) {
        if (i != 0uz) {
            command.push_back(' ');
        }
        command += quote_windows_arg(args[i]);
    }
    return command;
}

int wait_windows_process(HANDLE process) {
    WaitForSingleObject(process, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(process, &code);
    CloseHandle(process);
    return static_cast<int>(code);
}
#else
std::vector<char*> make_argv(const std::vector<std::string>& args, std::vector<std::string>& storage) {
    storage = args;
    std::vector<char*> argv;
    argv.reserve(storage.size() + 1);
    for (std::string& arg : storage) {
        argv.push_back(arg.data());
    }
    argv.push_back(nullptr);
    return argv;
}

int wait_posix_process(pid_t pid) {
    int status = 0;
    if (waitpid(pid, &status, 0) < 0) {
        throw std::runtime_error("failed to wait for child process");
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return 1;
}
#endif

}

int run_command(const std::vector<std::string>& args, const std::filesystem::path& cwd) {
    if (args.empty()) {
        throw std::runtime_error("empty command");
    }
#ifdef _WIN32
    std::string command = join_windows_command(args);
    STARTUPINFOA startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION info{};
    const std::string cwd_string = cwd.string();
    if (!CreateProcessA(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                        cwd.empty() ? nullptr : cwd_string.c_str(), &startup, &info)) {
        throw std::runtime_error("failed to start command: " + args.front());
    }
    CloseHandle(info.hThread);
    return wait_windows_process(info.hProcess);
#else
    const pid_t pid = fork();
    if (pid < 0) {
        throw std::runtime_error("failed to fork");
    }
    if (pid == 0) {
        if (!cwd.empty()) {
            if (chdir(cwd.c_str()) != 0) {
                _exit(127);
            }
        }
        std::vector<std::string> storage;
        std::vector<char*> argv = make_argv(args, storage);
        execvp(argv[0], argv.data());
        _exit(127);
    }
    return wait_posix_process(pid);
#endif
}

struct PipedProcess::Impl {
#ifdef _WIN32
    HANDLE stdin_write = nullptr;
    HANDLE process = nullptr;
#else
    int stdin_write = -1;
    pid_t pid = -1;
#endif
    bool waited = false;
    int exit_code = 1;
};

PipedProcess::PipedProcess(const std::vector<std::string>& args,
                           const std::filesystem::path& cwd,
                           const std::filesystem::path& stdout_path)
    : impl_(std::make_unique<Impl>()) {
    if (args.empty()) {
        throw std::runtime_error("empty command");
    }
#ifdef _WIN32
    SECURITY_ATTRIBUTES security{};
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;
    HANDLE stdin_read = nullptr;
    HANDLE stdin_write = nullptr;
    if (!CreatePipe(&stdin_read, &stdin_write, &security, 0)) {
        throw std::runtime_error("failed to create stdin pipe");
    }
    SetHandleInformation(stdin_write, HANDLE_FLAG_INHERIT, 0);
    HANDLE stdout_handle = CreateFileA(stdout_path.string().c_str(), GENERIC_WRITE, 0, &security,
                                       CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (stdout_handle == INVALID_HANDLE_VALUE) {
        CloseHandle(stdin_read);
        CloseHandle(stdin_write);
        throw std::runtime_error("failed to open process stdout file: " + stdout_path.string());
    }
    STARTUPINFOA startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = stdin_read;
    startup.hStdOutput = stdout_handle;
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION info{};
    std::string command = join_windows_command(args);
    const std::string cwd_string = cwd.string();
    const BOOL started = CreateProcessA(nullptr, command.data(), nullptr, nullptr, TRUE, 0, nullptr,
                                        cwd.empty() ? nullptr : cwd_string.c_str(), &startup, &info);
    CloseHandle(stdin_read);
    CloseHandle(stdout_handle);
    if (!started) {
        CloseHandle(stdin_write);
        throw std::runtime_error("failed to start command: " + args.front());
    }
    CloseHandle(info.hThread);
    impl_->stdin_write = stdin_write;
    impl_->process = info.hProcess;
#else
    int pipe_fds[2];
    if (pipe(pipe_fds) != 0) {
        throw std::runtime_error("failed to create stdin pipe");
    }
    const int stdout_fd = open(stdout_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (stdout_fd < 0) {
        close(pipe_fds[0]);
        close(pipe_fds[1]);
        throw std::runtime_error("failed to open process stdout file: " + stdout_path.string());
    }
    const pid_t pid = fork();
    if (pid < 0) {
        close(pipe_fds[0]);
        close(pipe_fds[1]);
        close(stdout_fd);
        throw std::runtime_error("failed to fork");
    }
    if (pid == 0) {
        close(pipe_fds[1]);
        dup2(pipe_fds[0], STDIN_FILENO);
        dup2(stdout_fd, STDOUT_FILENO);
        close(pipe_fds[0]);
        close(stdout_fd);
        if (!cwd.empty()) {
            if (chdir(cwd.c_str()) != 0) {
                _exit(127);
            }
        }
        std::vector<std::string> storage;
        std::vector<char*> argv = make_argv(args, storage);
        execvp(argv[0], argv.data());
        _exit(127);
    }
    close(pipe_fds[0]);
    close(stdout_fd);
    impl_->stdin_write = pipe_fds[1];
    impl_->pid = pid;
#endif
}

PipedProcess::~PipedProcess() {
    if (!impl_) {
        return;
    }
    try {
        wait();
    } catch (...) {
    }
}

void PipedProcess::write(const char* data, std::size_t size) {
    std::size_t offset = 0;
    while (offset < size) {
#ifdef _WIN32
        DWORD written = 0;
        const DWORD chunk = static_cast<DWORD>(size - offset);
        if (!WriteFile(impl_->stdin_write, data + offset, chunk, &written, nullptr)) {
            throw std::runtime_error("failed to write to child stdin");
        }
        offset += written;
#else
        const ssize_t written = ::write(impl_->stdin_write, data + offset, size - offset);
        if (written <= 0) {
            throw std::runtime_error("failed to write to child stdin");
        }
        offset += static_cast<std::size_t>(written);
#endif
    }
}

int PipedProcess::wait() {
    if (impl_->waited) {
        return impl_->exit_code;
    }
#ifdef _WIN32
    if (impl_->stdin_write != nullptr) {
        CloseHandle(impl_->stdin_write);
        impl_->stdin_write = nullptr;
    }
    impl_->exit_code = wait_windows_process(impl_->process);
    impl_->process = nullptr;
#else
    if (impl_->stdin_write >= 0) {
        close(impl_->stdin_write);
        impl_->stdin_write = -1;
    }
    impl_->exit_code = wait_posix_process(impl_->pid);
#endif
    impl_->waited = true;
    return impl_->exit_code;
}

bool file_nonempty(const std::filesystem::path& path) {
    std::error_code error;
    return std::filesystem::exists(path, error) && std::filesystem::is_regular_file(path, error) &&
           std::filesystem::file_size(path, error) > 0;
}

void download_url(const std::string& url, const std::filesystem::path& dest, const std::filesystem::path& cwd) {
    if (file_nonempty(dest)) {
        return;
    }
    if (dest.has_parent_path()) {
        std::filesystem::create_directories(dest.parent_path());
    }
    const int code = run_command({"curl", "-fL", "--retry", "3", "-o", dest.string(), url}, cwd);
    if (code != 0) {
        throw std::runtime_error("download failed: " + url);
    }
}

}
