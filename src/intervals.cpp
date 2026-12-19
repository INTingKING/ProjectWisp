#include "wisp/intervals.hpp"

#include <algorithm>

namespace wisp {

void merge_intervals(IntervalMap& intervals) {
    for (auto& entry : intervals) {
        auto& values = entry.second;
        std::sort(values.begin(), values.end(), [](const Interval& left, const Interval& right) {
            if (left.start != right.start) {
                return left.start < right.start;
            }
            return left.end < right.end;
        });
        std::vector<Interval> merged;
        for (const Interval& interval : values) {
            if (!merged.empty() && interval.start <= merged.back().end) {
                merged.back().end = std::max(merged.back().end, interval.end);
            } else {
                merged.push_back(interval);
            }
        }
        values.swap(merged);
    }
}

std::int64_t total_bases(const IntervalMap& intervals) {
    std::int64_t total = 0;
    for (const auto& entry : intervals) {
        for (const Interval& interval : entry.second) {
            total += interval.end - interval.start;
        }
    }
    return total;
}

IntervalMap subtract_intervals(const IntervalMap& minuend, const IntervalMap& subtrahend) {
    IntervalMap result;
    for (const auto& entry : minuend) {
        const std::string& chrom = entry.first;
        const std::vector<Interval>& values = entry.second;
        static const std::vector<Interval> empty;
        const auto found = subtrahend.find(chrom);
        const std::vector<Interval>& blockers = found == subtrahend.end() ? empty : found->second;
        std::size_t index = 0;
        std::vector<Interval> kept;
        for (const Interval& interval : values) {
            while (index < blockers.size() && blockers[index].end <= interval.start) {
                ++index;
            }
            std::size_t cursor_index = index;
            std::int64_t cursor = interval.start;
            while (cursor_index < blockers.size() && blockers[cursor_index].start < interval.end) {
                if (blockers[cursor_index].start > cursor) {
                    kept.push_back(Interval{cursor, blockers[cursor_index].start});
                }
                cursor = std::max(cursor, blockers[cursor_index].end);
                ++cursor_index;
            }
            if (cursor < interval.end) {
                kept.push_back(Interval{cursor, interval.end});
            }
        }
        result.emplace(chrom, std::move(kept));
    }
    return result;
}

IntervalMap unite_intervals(const IntervalMap& left, const IntervalMap& right) {
    IntervalMap united = left;
    for (const auto& entry : right) {
        auto& dest = united[entry.first];
        dest.insert(dest.end(), entry.second.begin(), entry.second.end());
    }
    merge_intervals(united);
    return united;
}

}
