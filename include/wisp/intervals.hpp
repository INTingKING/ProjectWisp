#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace wisp {

struct Interval {
    std::int64_t start = 0;
    std::int64_t end = 0;
};

using IntervalMap = std::unordered_map<std::string, std::vector<Interval>>;

void merge_intervals(IntervalMap& intervals);
std::int64_t total_bases(const IntervalMap& intervals);
IntervalMap subtract_intervals(const IntervalMap& minuend, const IntervalMap& subtrahend);
IntervalMap unite_intervals(const IntervalMap& left, const IntervalMap& right);

}
