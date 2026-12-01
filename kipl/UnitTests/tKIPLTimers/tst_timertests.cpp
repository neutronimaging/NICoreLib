// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <iostream>
#include <iomanip>
#include <chrono>
#include <cmath>
#include <ctime>
#include <thread>
#include <typeinfo>

#include <profile/Timer.h>

// the function f() does some time-consuming work
void f()
{
    volatile double d = 0.0;
    for(int n=0; n<10000; ++n)
       for(int m=0; m<10000; ++m)
           d = d + d*n*m;
}

TEST(TimerTests, test_case1)
{
    std::clock_t c_start = std::clock();
    auto t_start = std::chrono::high_resolution_clock::now();
    std::thread t1(f);
    std::thread t2(f); // f() is called on two threads
    t1.join();
    t2.join();
    std::clock_t c_end = std::clock();
    std::chrono::high_resolution_clock::time_point t_end = std::chrono::high_resolution_clock::now();

    std::cout << std::fixed << std::setprecision(2) << "CPU time used: "
              << 1000.0 * (c_end-c_start) / CLOCKS_PER_SEC << " ms\n"
              << "Wall clock time passed: "
              << std::chrono::duration<double, std::milli>(t_end-t_start).count()
            << " ms\n";
}

// kipl::profile::Timer measures wall time (high_resolution_clock). The Qt Test version compared it with the CPU time
// of the process (std::clock) within 5%, which fails on a loaded machine in both directions (other threads add CPU
// time; a paused process loses CPU time). Here the Timer is bracketed by a second wall clock read just outside and
// just inside Tic()/Toc(): inner <= timer <= outer holds however long the process is paused, and still catches a
// wrong unit, a Tic/Toc mix-up or a Timer that counts CPU time. The work is a sleep, which never returns early.
TEST(TimerTests, test_BasicTiming)
{
    using clock = std::chrono::steady_clock;
    using ms = std::chrono::duration<double, std::milli>;
    const double sleep_ms = 50.0;
    const double slack_ms = 0.5;   // clock resolution; the Timer's clock is system_clock on Linux (libstdc++)

    kipl::profile::Timer timer;
    std::clock_t c_start = std::clock();

    const auto outer0 = clock::now();
    timer.Tic();
    const auto inner0 = clock::now();
    std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(sleep_ms)));
    const auto inner1 = clock::now();
    const double dt = timer.Toc();
    const auto outer1 = clock::now();

    std::clock_t c_end = std::clock();
    const double inner = ms(inner1 - inner0).count();
    const double outer = ms(outer1 - outer0).count();
    std::cout << std::fixed << std::setprecision(3) << "[measured] inner " << inner << " ms, timer " << dt
              << " ms, outer " << outer << " ms, CPU time " << 1000.0 * (c_end-c_start) / CLOCKS_PER_SEC
              << " ms (information only)\n";

    ASSERT_GE(inner, sleep_ms);             // reference clock sanity: a sleep never returns early
    ASSERT_GE(dt, inner - slack_ms);        // the Timer covers the work it surrounds
    ASSERT_LE(dt, outer + slack_ms);        // and no more than the interval around it
    ASSERT_GE(dt, sleep_ms - slack_ms);
}

// All units of elapsedTime() come from the same stored Tic/Toc readings, so they must agree up to rounding,
// independent of load (were checked only in the never-run helper below).
TEST(TimerTests, test_TimeUnits)
{
    kipl::profile::Timer timer;
    timer.Tic();
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    const double dt = timer.Toc();

    const double t_ms = timer.elapsedTime(kipl::profile::Timer::milliSeconds);
    ASSERT_DOUBLE_EQ(timer.elapsedTime(), t_ms);   // default unit
    ASSERT_DOUBLE_EQ(dt, t_ms);                    // Toc() returns milliseconds
    const double rel = 1e-12 * t_ms;
    ASSERT_NEAR(timer.elapsedTime(kipl::profile::Timer::nanoSeconds) * 1e-6, t_ms, rel);
    ASSERT_NEAR(timer.elapsedTime(kipl::profile::Timer::microSeconds) * 1e-3, t_ms, rel);
    ASSERT_NEAR(timer.elapsedTime(kipl::profile::Timer::seconds) * 1e3, t_ms, rel);
    ASSERT_NEAR(timer.elapsedTime(kipl::profile::Timer::minutes) * 6e4, t_ms, rel);
    ASSERT_NEAR(timer.elapsedTime(kipl::profile::Timer::hours) * 3.6e6, t_ms, rel);
    ASSERT_GE(t_ms, 20.0);
}

// A private helper in the Qt Test version, so it never ran; kept as an uncalled function (not a TEST: a gtest
// DISABLED_ test is registered by gtest_discover_tests and ctest counts it as failed). ASSERT_* works in any
// void function, so the checks stop at the first failure, as QVERIFY did.
[[maybe_unused]] static void test_ThreadedTiming()
{
    kipl::profile::Timer timer;

    std::clock_t c_start = std::clock();
    timer.Tic();
    std::thread t1(f);
    std::thread t2(f); // f() is called on two threads
    t1.join();
    t2.join();
    std::clock_t c_end = std::clock();
    double t=timer.Toc();

#ifdef _MSC_VER
    double rtime = std::fabs(1000.0 * (c_end-c_start) / CLOCKS_PER_SEC/t-1);
#else
    double rtime = std::fabs(1000.0 * (c_end-c_start) / CLOCKS_PER_SEC/t-2);
#endif
    ASSERT_TRUE(rtime <0.05);
    ASSERT_TRUE((timer.elapsedTime()-t)/t<0.1);

    ASSERT_TRUE(std::fabs(1-timer.elapsedTime(kipl::profile::Timer::nanoSeconds)*1e-6/t)<0.01);
    ASSERT_TRUE(std::fabs(1-timer.elapsedTime(kipl::profile::Timer::microSeconds)*1e-3/t)<0.01);
    ASSERT_TRUE(std::fabs(1-timer.elapsedTime(kipl::profile::Timer::milliSeconds)/t)<0.01);
    ASSERT_TRUE(std::fabs(1-timer.elapsedTime(kipl::profile::Timer::seconds)*1e3/t)<0.01);
}
