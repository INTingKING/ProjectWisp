#include "wisp/bed.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

std::string read_file(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("failed to read " + path.string());
    }
    std::ostringstream out;
    out << in.rdbuf();
    return out.str();
}

}

int main(int argc, char** argv) {
    try {
        if (argc < 2) {
            throw std::runtime_error("usage: test_bed <fixture-dir>");
        }
        const std::filesystem::path fixture_dir = argv[1];
        const std::string filtered_line = wisp::filter_bed_columns(
            "chr2\t100\t200\ta\t0\t+\t100\t200\t255,0,0\tx\tPLS\ty");
        if (filtered_line != "chr2\t100\t200\ta\t0\t+\t100\t200\t255,0,0\tPLS") {
            std::cerr << "column filter mismatch: " << filtered_line << '\n';
            return 1;
        }
        const std::string short_line = wisp::filter_bed_columns("chr1\t9\t10\td");
        if (short_line != "chr1\t9\t10\td") {
            std::cerr << "short column filter mismatch: " << short_line << '\n';
            return 1;
        }
        const std::filesystem::path work = std::filesystem::temp_directory_path() / "wisp_bed_test";
        std::filesystem::create_directories(work);
        const std::filesystem::path filtered = work / "filtered.bed";
        const std::filesystem::path sorted = work / "sorted.bed";
        wisp::filter_bed_file(fixture_dir / "input.bed", filtered);
        if (read_file(filtered) != read_file(fixture_dir / "filtered.bed")) {
            std::cerr << "filtered file mismatch\n";
            return 1;
        }
        wisp::sort_bed_file(filtered, sorted);
        if (read_file(sorted) != read_file(fixture_dir / "sorted.bed")) {
            std::cerr << "sorted file mismatch\n";
            return 1;
        }
        std::filesystem::remove_all(work);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
