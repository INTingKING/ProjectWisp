#include "wisp/fetch.hpp"

#include "wisp/bed.hpp"
#include "wisp/gzip_io.hpp"
#include "wisp/process.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace wisp {
namespace {

constexpr std::string_view kT2t = "https://s3-us-west-2.amazonaws.com/human-pangenomics/T2T/CHM13/assemblies";
constexpr std::string_view kUcsc = "https://hgdownload.soe.ucsc.edu";

struct DownloadItem {
    std::string url;
    std::string filename;
};

std::string ucsc_tool_platform() {
#ifdef _WIN32
    throw std::runtime_error("use WSL on Windows");
#elif defined(__APPLE__)
#if defined(__aarch64__)
    return "macOSX.arm64";
#else
    return "macOSX.x86_64";
#endif
#else
    return "linux.x86_64";
#endif
}

bool tool_ready(const std::filesystem::path& path) {
    std::error_code error;
    if (!std::filesystem::exists(path, error) || !std::filesystem::is_regular_file(path, error)) {
        return false;
    }
#ifdef _WIN32
    return true;
#else
    const auto perms = std::filesystem::status(path, error).permissions();
    return (perms & std::filesystem::perms::owner_exec) != std::filesystem::perms::none;
#endif
}

void make_executable(const std::filesystem::path& path) {
#ifndef _WIN32
    std::filesystem::permissions(path,
                                 std::filesystem::perms::owner_exec | std::filesystem::perms::group_exec |
                                     std::filesystem::perms::others_exec,
                                 std::filesystem::perm_options::add);
#else
    (void)path;
#endif
}

void ensure_tool(const std::filesystem::path& data_dir, const std::string& platform, const std::string& tool) {
    const std::filesystem::path dest = data_dir / "tools" / tool;
    if (tool_ready(dest)) {
        return;
    }
    const std::string url = std::string(kUcsc) + "/admin/exe/" + platform + "/" + tool;
    if (std::filesystem::exists(dest)) {
        std::filesystem::remove(dest);
    }
    const int code = run_command({"curl", "-fL", "--retry", "3", "-o", dest.string(), url}, data_dir);
    if (code != 0) {
        throw std::runtime_error("download failed: " + url);
    }
    make_executable(dest);
}

void require_ok(int code, const std::string& what) {
    if (code != 0) {
        throw std::runtime_error(what);
    }
}

void compress_reference(const std::filesystem::path& data_dir) {
    const std::filesystem::path bgz = data_dir / "hs1.fa.bgz";
    if (file_nonempty(bgz)) {
        return;
    }
    GzipReader reader(data_dir / "hs1.fa.gz");
    PipedProcess bgzip({"bgzip", "-@4", "-c"}, data_dir, bgz);
    char buffer[1 << 16];
    while (true) {
        const int got = reader.read(buffer, sizeof(buffer));
        if (got == 0) {
            break;
        }
        bgzip.write(buffer, static_cast<std::size_t>(got));
    }
    require_ok(bgzip.wait(), "bgzip failed");
    require_ok(run_command({"samtools", "faidx", "hs1.fa.bgz"}, data_dir), "samtools faidx failed");
}

void lift_ccres(const std::filesystem::path& data_dir) {
    const std::filesystem::path lifted = data_dir / "ccre.hs1.bed";
    if (file_nonempty(lifted)) {
        return;
    }
    const std::filesystem::path big_bed_to_bed = data_dir / "tools" / "bigBedToBed";
    const std::filesystem::path lift_over = data_dir / "tools" / "liftOver";
    require_ok(run_command({big_bed_to_bed.string(), "encodeCcreCombined.bb", "ccre.hg38.bed"}, data_dir),
               "bigBedToBed failed");
    filter_bed_file(data_dir / "ccre.hg38.bed", data_dir / "ccre.hg38.min.bed");
    require_ok(run_command({lift_over.string(), "-bedPlus=9", "-tab", "ccre.hg38.min.bed",
                            "hg38ToHs1.over.chain.gz", "ccre.hs1.unsorted.bed", "ccre.unmapped.bed"},
                           data_dir),
               "liftOver failed");
    sort_bed_file(data_dir / "ccre.hs1.unsorted.bed", lifted);
    std::filesystem::remove(data_dir / "ccre.hs1.unsorted.bed");
}

}

int fetch_data(const std::filesystem::path& target_dir) {
    const std::string platform = ucsc_tool_platform();
    std::filesystem::create_directories(target_dir / "tools");
    const std::filesystem::path data_dir = std::filesystem::absolute(target_dir);
    ensure_tool(data_dir, platform, "bigBedToBed");
    ensure_tool(data_dir, platform, "liftOver");

    const std::string variants =
        std::string(kT2t) +
        "/variants/1000_Genomes_Project/chm13v2.0/unrelated_samples_2504/allele_freq/"
        "1KGP.CHM13v2.0.chr22.recalibrated.snp_indel.pass.withafinfo.vcf.gz";
    const std::vector<DownloadItem> downloads = {
        {std::string(kUcsc) + "/goldenPath/hs1/bigZips/hs1.fa.gz", "hs1.fa.gz"},
        {std::string(kUcsc) + "/goldenPath/hs1/liftOver/hs1ToHg38.over.chain.gz", "hs1ToHg38.over.chain.gz"},
        {std::string(kUcsc) + "/goldenPath/hg38/liftOver/hg38ToHs1.over.chain.gz", "hg38ToHs1.over.chain.gz"},
        {std::string(kT2t) + "/annotation/chm13v2.0_RefSeq_Liftoff_v5.3.gff.gz",
         "chm13v2.0_RefSeq_Liftoff_v5.3.gff.gz"},
        {std::string(kT2t) + "/annotation/chm13v2.0_RepeatMasker_4.1.2p1.2022Apr14.bed",
         "chm13v2.0_RepeatMasker_4.1.2p1.2022Apr14.bed"},
        {std::string(kT2t) + "/chain/v1_nflo/chm13v2-unique_to_hg38.bed", "chm13v2-unique_to_hg38.bed"},
        {variants, "1KGP.CHM13v2.0.chr22.recalibrated.snp_indel.pass.withafinfo.vcf.gz"},
        {variants + ".tbi", "1KGP.CHM13v2.0.chr22.recalibrated.snp_indel.pass.withafinfo.vcf.gz.tbi"},
        {std::string(kUcsc) + "/gbdb/hg38/encode3/ccre/encodeCcreCombined.bb", "encodeCcreCombined.bb"},
    };
    for (const DownloadItem& item : downloads) {
        download_url(item.url, data_dir / item.filename, data_dir);
    }
    compress_reference(data_dir);
    lift_ccres(data_dir);
    std::cout << "done: " << data_dir.string() << '\n';
    return 0;
}

}
