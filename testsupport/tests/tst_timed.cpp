// SPDX-License-Identifier: GPL-3.0-only
// NICORE_TIMED (QBENCHMARK replacement) must run its block exactly once, also with declarations inside.
#include <nicore_test.h>

#include <chrono>
#include <thread>

TEST(NicoreTimed, RunsBlockOnce)
{
    int runs = 0;
    NICORE_TIMED("increment")
    {
        ++runs;
    }
    NICORE_COMPARE(runs, 1);
}

TEST(NicoreTimed, ResultUsableAfterBlock)
{
    int result = 0;
    NICORE_TIMED("sleep 10 ms")
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        const int local = 42;   // declarations stay local to the block, as with QBENCHMARK
        result = local;
    }
    NICORE_COMPARE(result, 42);
}
