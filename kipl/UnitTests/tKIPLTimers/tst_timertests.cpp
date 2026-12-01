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

TEST(TimerTests, test_BasicTiming)
{
    kipl::profile::Timer timer;
    std::clock_t c_start = std::clock();
    timer.Tic();
    f();
    std::clock_t c_end = std::clock();
    double dt=timer.Toc();

    std::cout << 1000.0 * (c_end-c_start) / CLOCKS_PER_SEC << " " << dt << "\n";
    ASSERT_TRUE(std::fabs(1000.0 * (c_end-c_start) / CLOCKS_PER_SEC - dt)/dt <0.05);
    std::cout << std::fixed << std::setprecision(2) << "CPU time used: "
              << 1000.0 * (c_end-c_start) / CLOCKS_PER_SEC << " ms\n"
              << "Wall clock time passed: "
              << std::chrono::duration<double, std::milli>(c_end-c_start).count()
            << " ms\n";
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
