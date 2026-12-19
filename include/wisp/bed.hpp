#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace wisp {

std::vector<std::string> split_tabs(const std::string& line);
std::string join_tabs(const std::vector<std::string>& fields);
std::string filter_bed_columns(const std::string& line);
void filter_bed_file(const std::filesystem::path& input, const std::filesystem::path& output);
void sort_bed_file(const std::filesystem::path& input, const std::filesystem::path& output);

}
