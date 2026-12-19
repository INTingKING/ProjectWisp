# ProjectWisp

A wisp to guide you through the fog of the human genome.

ProjectWisp is a local genome explorer built on the gap-free **T2T-CHM13 v2.0** reference (UCSC `hs1`, NCBI `GCF_009914755.1`). Pick a gene or position and it tells you, in plain language, what is there: gene or exon, repeat family, regulatory element, known variation, and what is still unknown.

The genome overview is a map. Regions are split three ways:
- **Function known** (genes, regulatory elements): clear and coloured.
- **Identified, function unknown** (most repeats and satellites): thin mist.
- **Nothing known**: fog.

The headline number, "X% has a known function", is computed from the loaded layers, never typed in. When a layer adds knowledge, the fog lifts.

Long-term direction: map non-coding DNA to biological mechanisms, and eventually model a human body with genome variables covering human diversity (pangenome). That is far beyond current science; the explorer is step one.

## Status
Milestone 1 (in progress): local explorer with CHM13 sequence, genes, repeats, lifted ENCODE regulatory elements and variants.

## Build
The coverage and fetch tools are C++20 and use CMake. The only library dependency is zlib, which is used to read gzipped GFF files.

Linux and macOS:

```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Windows (MSVC):

```
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

zlib must be visible to CMake (`find_package(ZLIB)`). On Windows, set `ZLIB_ROOT` or `CMAKE_PREFIX_PATH` if zlib is not on the default search path.

## Data
Genome and annotation files are **not** in this repo (10 to 20 GB). Download them with the fetch tool:

```
./build/fetch_data
./build/fetch_data /path/to/data
```

The default target directory is `data`. Fetch uses system `curl`, then `bgzip` and `samtools faidx` for `hs1.fa.bgz`, and UCSC `bigBedToBed` plus `liftOver` to lift ENCODE cCREs onto hs1. Existing non-empty files are skipped. On Windows, run fetch under WSL.

- Sequence: UCSC `hs1.fa.gz`, stored bgzipped with `samtools faidx`.
- liftOver chains `hg38ToHs1` / `hs1ToHg38` from UCSC.

## Coverage
After the data directory is populated, compute per-base coverage shares:

```
./build/coverage data
cd data && ../build/coverage
```

The optional argument is the data directory and defaults to `.`, matching a run from inside `data/`. The report lists `genes`, `ccre`, `known`, `identified`, `nothing`, `notInGRCh38`, `total`, then intron, repeat, and remaining unknown percentages.

## Licence and usage
Everything made for this project (code, logo, graphics, docs) is MIT licensed (see `LICENSE`).

Files taken from elsewhere are not: they keep their original licences. Genome and annotation files are downloaded at runtime from their sources and never redistributed here, and each keeps its own terms. The UCSC liftOver chain files in particular are free only for non-commercial use. If you build something commercial on ProjectWisp, check every data source's terms first.
