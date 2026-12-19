#include "wisp/coverage.hpp"

#include "wisp/bed.hpp"
#include "wisp/gzip_io.hpp"
#include "wisp/intervals.hpp"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace wisp {
namespace {

std::vector<std::string> split_ws(const std::string& line) {
    std::istringstream in(line);
    std::vector<std::string> fields;
    std::string token;
    while (in >> token) {
        fields.push_back(token);
    }
    return fields;
}

void strip_cr(std::string& line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
}

std::int64_t genome_size(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("failed to open FAI file: " + path.string());
    }
    std::int64_t total = 0;
    std::string line;
    while (std::getline(in, line)) {
        strip_cr(line);
        const std::vector<std::string> fields = split_ws(line);
        if (fields.size() < 2) {
            throw std::runtime_error("invalid FAI line in " + path.string());
        }
        total += std::stoll(fields[1]);
    }
    return total;
}

IntervalMap load_gff(const std::filesystem::path& path, const std::string& feature) {
    GzipReader reader(path);
    IntervalMap intervals;
    std::string line;
    while (reader.read_line(line)) {
        const std::vector<std::string> fields = split_tabs(line);
        if (fields.size() > 4 && fields[2] == feature) {
            intervals[fields[0]].push_back(Interval{std::stoll(fields[3]) - 1, std::stoll(fields[4])});
        }
    }
    merge_intervals(intervals);
    return intervals;
}

IntervalMap load_bed(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("failed to open BED file: " + path.string());
    }
    IntervalMap intervals;
    std::string line;
    while (std::getline(in, line)) {
        strip_cr(line);
        if (line.empty()) {
            continue;
        }
        const char first = line[0];
        if (first == '#' || first == 't' || first == 'b') {
            continue;
        }
        const std::vector<std::string> fields = split_tabs(line);
        if (fields.size() < 3) {
            throw std::runtime_error("invalid BED line in " + path.string());
        }
        intervals[fields[0]].push_back(Interval{std::stoll(fields[1]), std::stoll(fields[2])});
    }
    merge_intervals(intervals);
    return intervals;
}

std::string format_share(const std::string& name, std::int64_t value, std::int64_t total) {
    std::ostringstream out;
    out << name << ' ' << value << ' ' << std::fixed << std::setprecision(2)
        << (100.0 * static_cast<double>(value) / static_cast<double>(total)) << '%';
    return out.str();
}

std::string format_percent(std::int64_t value, std::int64_t total) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2)
        << (100.0 * static_cast<double>(value) / static_cast<double>(total)) << '%';
    return out.str();
}

}

std::string coverage_report(const std::filesystem::path& data_dir) {
    const std::int64_t total = genome_size(data_dir / "hs1.fa.bgz.fai");
    const std::filesystem::path gff_path = data_dir / "chm13v2.0_RefSeq_Liftoff_v5.3.gff.gz";
    const IntervalMap genes = load_gff(gff_path, "exon");
    const IntervalMap ccre = load_bed(data_dir / "ccre.hs1.bed");
    const IntervalMap known = unite_intervals(genes, ccre);
    const IntervalMap repeats = subtract_intervals(
        load_bed(data_dir / "chm13v2.0_RepeatMasker_4.1.2p1.2022Apr14.bed"), known);
    const IntervalMap unique = load_bed(data_dir / "chm13v2-unique_to_hg38.bed");
    const std::int64_t known_bases = total_bases(known);
    const std::int64_t identified_bases = total_bases(repeats);
    const std::int64_t nothing_bases = total - known_bases - identified_bases;
    std::ostringstream out;
    out << format_share("genes", total_bases(genes), total) << '\n';
    out << format_share("ccre", total_bases(ccre), total) << '\n';
    out << format_share("known", known_bases, total) << '\n';
    out << format_share("identified", identified_bases, total) << '\n';
    out << format_share("nothing", nothing_bases, total) << '\n';
    out << format_share("notInGRCh38", total_bases(unique), total) << '\n';
    out << "total " << total << '\n';
    const IntervalMap gene_bodies = load_gff(gff_path, "gene");
    const IntervalMap introns = subtract_intervals(gene_bodies, known);
    const IntervalMap repeats_outside_genes = subtract_intervals(repeats, gene_bodies);
    const std::int64_t intron_bases = total_bases(introns);
    const std::int64_t repeat_bases = total_bases(repeats_outside_genes);
    out << "introns " << format_percent(intron_bases, total)
        << " repeats " << format_percent(repeat_bases, total)
        << " nothing " << format_percent(total - known_bases - intron_bases - repeat_bases, total)
        << '\n';
    return out.str();
}

}
