#include "wisp/coverage.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#define WISP_POPEN _popen
#define WISP_PCLOSE _pclose
#else
#define WISP_POPEN popen
#define WISP_PCLOSE pclose
#endif

namespace {

std::string read_file(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("failed to read " + path);
    }
    std::ostringstream out;
    out << in.rdbuf();
    return out.str();
}

std::string quote(const std::string& value) {
    return "\"" + value + "\"";
}

std::string run_capture(const std::string& command) {
    FILE* pipe = WISP_POPEN(command.c_str(), "r");
    if (pipe == nullptr) {
        throw std::runtime_error("failed to run " + command);
    }
    std::string output;
    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
    }
    const int status = WISP_PCLOSE(pipe);
    if (status != 0) {
        throw std::runtime_error("command failed: " + command);
    }
    return output;
}

}

int main(int argc, char** argv) {
    try {
        if (argc < 3) {
            throw std::runtime_error("usage: test_coverage <coverage-bin> <fixture-dir>");
        }
        const std::string coverage_bin = argv[1];
        const std::string fixture_dir = argv[2];
        const std::string expected = read_file(fixture_dir + "/expected.txt");
        const std::string library_output = wisp::coverage_report(fixture_dir);
        if (library_output != expected) {
            std::cerr << "library output mismatch\nexpected:\n" << expected << "actual:\n" << library_output;
            return 1;
        }
        const std::string tool_output = run_capture(quote(coverage_bin) + " " + quote(fixture_dir));
        if (tool_output != expected) {
            std::cerr << "tool output mismatch\nexpected:\n" << expected << "actual:\n" << tool_output;
            return 1;
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
