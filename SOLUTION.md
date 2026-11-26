# Linear Scan Register Allocation

`src.hpp` implements the supplied interface using only its three permitted
headers. Intervals remain in their original order.

The active set stores interval pointers ordered by endpoint. Before assigning
an interval, remove all active intervals whose endpoints are strictly smaller
than its startpoint, releasing their registers in increasing endpoint order.
A vector acts as the free-register stack, initialized with descending IDs.
Thus the smallest ID is assigned first, and later assignments follow LIFO.

When no register is free, compare the new interval with the active interval
having the largest endpoint. Spill the one ending later, transferring the
register location if the active interval is spilled. This preserves the
specified active-set invariant and deterministic assignment at every step.

Each interval enters and leaves the ordered set at most once. For n intervals
and R registers, time is O(R + n log(R + 1)); auxiliary space is O(R), plus
O(n) returned location objects. Location objects outlive the allocator and
belong to the caller. The template's base class has no virtual destructor;
callers reclaiming objects should delete through the concrete derived type.

## Local verification

```sh
g++ -std=c++17 -O2 tests/test_linear_scan.cpp -o /tmp/problem119_test
/tmp/problem119_test
g++ -std=c++17 -O1 -g -fsanitize=address,undefined tests/test_linear_scan.cpp -o /tmp/problem119_sanitized
/tmp/problem119_sanitized
```

Both runs passed: the supplied example, inclusive endpoint boundaries, LIFO
release order, repeated spill replacement, empty inputs, allocator reuse,
10,000 seeded randomized comparisons against a quadratic simulator, and a
100,000-interval stress case with 1,000 registers.

The test harness uses C++17 aggregate initialization; the submitted header
itself uses C++11 features. The submission client was repaired by adding the
missing `submit_code` method used by its existing command-line interface.

## Judge result

- Submission: 879613 (ACMOJ problem 2559, language `cpp`).
- Submitted implementation commit: `fe424710f26e716d823d52224528d3e3868db048`.
- Result: Accepted, 100/100; all eight test points passed.
- Attempts used: 1 of 5.
- Maximum single-test runtime: 85 ms; peak memory: 8,323,072 bytes.
- No repository modifications or pushes occurred while judging was in progress.
