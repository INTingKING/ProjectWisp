#include "wisp/bed.hpp"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <ranges>
#include <stdexcept>

namespace wisp {

std::vector<std::string> split_tabs(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    for (const char ch : line) {
        if (ch == '\t') {
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }
    fields.push_back(current);
    return fields;
}

std::string join_tabs(const std::vector<std::string>& fields) {
    std::string line;
    for (std::size_t i = 0uz; i < fields.size(); ++i) {
        if (i != 0uz) {
            line.push_back('\t');
        }
        line += fields[i];
    }
    return line;
}

std::string filter_bed_columns(const std::string& line) {
    const std::vector<std::string> fields = split_tabs(line);
    std::vector<std::string> kept;
    const std::size_t first_block = std::min(fields.size(), 9uz);
    kept.reserve(first_block + (fields.size() >= 11uz ? 1uz : 0uz));
    std::ranges::copy(fields | std::views::take(first_block), std::back_inserter(kept));
    if (fields.size() >= 11uz) {
        kept.push_back(fields[10]);
    }
    return join_tabs(kept);
}

void filter_bed_file(const std::filesystem::path& input, const std::filesystem::path& output) {
    std::ifstream in(input);
    if (!in) {
        throw std::runtime_error("failed to open BED file: " + input.string());
    }
    std::ofstream out(output);
    if (!out) {
        throw std::runtime_error("failed to write BED file: " + output.string());
    }
    std::string line;
    while (std::getline(in, line)) {
        if (line.ends_with('\r')) {
            line.pop_back();
        }
        out << filter_bed_columns(line) << '\n';
    }
}

void sort_bed_file(const std::filesystem::path& input, const std::filesystem::path& output) {
    std::ifstream in(input);
    if (!in) {
        throw std::runtime_error("failed to open BED file: " + input.string());
    }
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        if (line.ends_with('\r')) {
            line.pop_back();
        }
        lines.push_back(line);
    }
    std::ranges::stable_sort(lines, [](const std::string& left, const std::string& right) {
        const std::vector<std::string> left_fields = split_tabs(left);
        const std::vector<std::string> right_fields = split_tabs(right);
        const std::string left_chrom = left_fields.empty() ? std::string() : left_fields[0];
        const std::string right_chrom = right_fields.empty() ? std::string() : right_fields[0];
        if (left_chrom != right_chrom) {
            return left_chrom < right_chrom;
        }
        const std::int64_t left_start = left_fields.size() > 1uz ? std::stoll(left_fields[1]) : 0;
        const std::int64_t right_start = right_fields.size() > 1uz ? std::stoll(right_fields[1]) : 0;
        return left_start < right_start;
    });
    std::ofstream out(output);
    if (!out) {
        throw std::runtime_error("failed to write BED file: " + output.string());
    }
    for (const std::string& sorted_line : lines) {
        out << sorted_line << '\n';
    }
}

}
