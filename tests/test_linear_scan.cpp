#include "../src.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <numeric>
#include <random>

// Independent quadratic simulation of the specification.
std::vector<int> reference(const std::vector<LiveInterval>& intervals, int regs) {
    std::vector<int> result(intervals.size(), -1), active, free;
    for (int r = regs - 1; r >= 0; --r) free.push_back(r);
    for (int i = 0; i < static_cast<int>(intervals.size()); ++i) {
        std::sort(active.begin(), active.end(), [&](int a, int b) {
            return intervals[a].endpoint < intervals[b].endpoint;
        });
        while (!active.empty() && intervals[active.front()].endpoint < intervals[i].startpoint) {
            free.push_back(result[active.front()]);
            active.erase(active.begin());
        }
        if (!free.empty()) {
            result[i] = free.back();
            free.pop_back();
            active.push_back(i);
        } else if (!active.empty() && intervals[active.back()].endpoint > intervals[i].endpoint) {
            int old = active.back();
            active.pop_back();
            result[i] = result[old];
            result[old] = -1;
            active.push_back(i);
        }
    }
    return result;
}

void check(std::vector<LiveInterval> intervals, int regs, LinearScanRegisterAllocator& allocator) {
    const auto expected = reference(intervals, regs);
    allocator.linearScanRegisterAllocate(intervals);
    for (std::size_t i = 0; i < intervals.size(); ++i) {
        Location* location = intervals[i].location;
        assert(location && location->getId() == expected[i]);
        assert(location->show() == (expected[i] < 0 ? "stack" : "reg" + std::to_string(expected[i])));
        // The required base class has no virtual destructor.
        if (expected[i] < 0) delete static_cast<StackSlot*>(location);
        else delete static_cast<Register*>(location);
    }
}

int main() {
    Register reg(42);
    StackSlot slot;
    assert(reg.show() == "reg42" && reg.getId() == 42);
    assert(slot.show() == "stack" && slot.getId() == -1);
    LinearScanRegisterAllocator two(2);
    check({{1, 4}, {2, 5}, {3, 9}, {5, 8}, {6, 7}}, 2, two);
    check({{1, 2}, {1, 3}, {4, 5}, {4, 6}}, 2, two);
    LinearScanRegisterAllocator one(1);
    check({{1, 2}, {2, 3}, {3, 4}}, 1, one);
    check({{1, 100}, {2, 90}, {3, 80}, {4, 5}}, 1, one);
    check({}, 1, one);
    std::mt19937 rng(119);
    for (int trial = 0; trial < 10000; ++trial) {
        int n = rng() % 100, regs = 1 + rng() % 12;
        std::vector<int> ends(250);
        std::iota(ends.begin(), ends.end(), 1);
        std::shuffle(ends.begin(), ends.end(), rng);
        std::vector<LiveInterval> intervals;
        for (int i = 0; i < n; ++i) {
            intervals.push_back({1 + static_cast<int>(rng() % ends[i]), ends[i]});
        }
        std::stable_sort(intervals.begin(), intervals.end(), [](const LiveInterval& a, const LiveInterval& b) {
            return a.startpoint < b.startpoint;
        });
        LinearScanRegisterAllocator allocator(regs);
        check(intervals, regs, allocator);
    }
    std::vector<LiveInterval> large;
    for (int i = 0; i < 100000; ++i) large.push_back({i + 1, 200000 - i});
    LinearScanRegisterAllocator thousand(1000);
    thousand.linearScanRegisterAllocate(large);
    for (int i = 0; i < 100000; ++i) {
        assert(large[i].location->getId() == (i < 99000 ? -1 : i % 1000));
        if (i < 99000) delete static_cast<StackSlot*>(large[i].location);
        else delete static_cast<Register*>(large[i].location);
    }
    std::cout << "All deterministic, randomized, and stress tests passed.\n";
}
