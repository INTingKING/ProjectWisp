#include "wisp/fetch.hpp"

#include <exception>
#include <filesystem>
#include <iostream>

int main(int argc, char** argv) {
    try {
        const std::filesystem::path target_dir = argc > 1 ? argv[1] : "data";
        return wisp::fetch_data(target_dir);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
