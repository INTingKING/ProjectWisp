#include "wisp/coverage.hpp"

#include <exception>
#include <filesystem>
#include <iostream>

int main(int argc, char** argv) {
    try {
        const std::filesystem::path data_dir = argc > 1 ? argv[1] : ".";
        std::cout << wisp::coverage_report(data_dir);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
