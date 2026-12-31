//<LICENSE>
// GoogleTest version of the former Qt Test program (same test names and checks).
// QBENCHMARK blocks are NICORE_TIMED blocks: run once, wall time printed (nicore_test.h). The Qt Test version also
// set a TestData path that no test used; it is left out.
#include <nicore_test.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <limits>
#include <mutex>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <utilities/threadpool.h>

#include "dummyprocessor.h"

namespace {
const size_t Ndata = 100000;
}

TEST(TestThreadPool, test_Constructor)
{
    kipl::utilities::ThreadPool pool(std::thread::hardware_concurrency());
    NICORE_COMPARE(pool.pool_size(),       std::thread::hardware_concurrency());
    NICORE_COMPARE(pool.queue_size(),      0UL);
    NICORE_COMPARE(pool.tasks_processed(), 0UL);
    NICORE_COMPARE(pool.tasks_submitted(), 0UL);

    kipl::utilities::ThreadPool pool2(3UL);
    NICORE_COMPARE(pool2.pool_size(),       3UL);
    NICORE_COMPARE(pool2.queue_size(),      0UL);
    NICORE_COMPARE(pool2.tasks_processed(), 0UL);
    NICORE_COMPARE(pool2.tasks_submitted(), 0UL);
}

TEST(TestThreadPool, test_FillTaskList)
{
    kipl::utilities::ThreadPool pool(std::thread::hardware_concurrency());

    std::ostringstream msg;
    size_t N=200;

    std::vector<float> sums(N,0.0f);
    for (size_t i = 0; i < N; ++i)
    {
        pool.enqueue([i,&sums] {
            float sum=0.0f;

            for (size_t cnt=0; cnt<100000; ++cnt)
                sum+=sqrt(static_cast<float>(cnt));

            sums[i]=sum;
        });
    }

    pool.barrier(); // Wait until all tasks have been processed
    NICORE_COMPARE(pool.tasks_processed(),N);
    NICORE_COMPARE(pool.tasks_submitted(),N);
}

TEST(TestThreadPool, test_Processor)
{
    size_t N=std::thread::hardware_concurrency();
    DummyProcessor processor(N);

    std::vector<float> data(Ndata*N);
    std::vector<float> result;
    std::iota(data.begin(),data.end(),0);

    NICORE_TIMED("DummyProcessor, hardware_concurrency threads")
    {
        result = processor.process(data);
    }

    NICORE_COMPARE(data.size(),result.size());

    for (size_t i=0; i<data.size(); ++i)
        NICORE_COMPARE(result[i],std::floor(sqrt(data[i])*1000.0f));
}

TEST(TestThreadPool, test_ProcessorSingle)
{
    size_t N=std::thread::hardware_concurrency();
    DummyProcessor processor(1);

    std::vector<float> data(Ndata*N);
    std::vector<float> result;
    std::iota(data.begin(),data.end(),0);

    NICORE_TIMED("DummyProcessor, 1 thread")
    {
        result = processor.process(data);
    }

    NICORE_COMPARE(data.size(),result.size());

    for (size_t i=0; i<data.size(); ++i)
        NICORE_COMPARE(result[i],std::floor(sqrt(data[i])*1000.0f));
}

TEST(TestThreadPool, test_Transform)
{
    size_t N=std::thread::hardware_concurrency();
    kipl::utilities::ThreadPool pool(N);

    std::vector<float> data(Ndata*N);

    NICORE_TIMED("ThreadPool::transform, block 8192")
    {
        std::iota(data.begin(),data.end(),0);

        pool.transform(data.data(),data.size(),[](float &val){
            val = std::floor(sqrt(val)*1000.0f);
        },8192UL);
    }

    for (size_t i=0; i<data.size(); ++i) {
        std::string errorMsg = "Error in data[" + std::to_string(i) + "]=" + std::to_string(data[i]) + " != " + std::to_string(std::floor(sqrt(static_cast<float>(i)) * 1000.0f));
        ASSERT_TRUE(data[i] == std::floor(sqrt(static_cast<float>(i)) * 1000.0f)) << errorMsg.c_str();
    }
}

TEST(TestThreadPool, test_ParallelFor_Blocks)
{
    using Block = std::pair<size_t,size_t>;

    for (unsigned int threads : {1u, 2u, 7u})
    {
        kipl::utilities::ThreadPool pool(threads);
        for (size_t begin : std::vector<size_t>{0, 5})
        {
            for (size_t size : std::vector<size_t>{1, 9, 10, 11, 1000, 1003})
            {
                for (size_t blockSize : std::vector<size_t>{1, 10, 2000})
                {
                    SCOPED_TRACE(testing::Message() << threads << " threads, begin " << begin << ", size " << size
                                                    << ", block size " << blockSize);
                    std::vector<Block> expected;
                    for (size_t i=begin; i<begin+size; i+=blockSize)
                        expected.emplace_back(i,(std::min)(i+blockSize,begin+size));

                    std::mutex mutex;
                    std::vector<Block> blocks;
                    pool.parallel_for(begin,begin+size,blockSize,[&](size_t first, size_t last) {
                        std::lock_guard<std::mutex> lock(mutex);
                        blocks.emplace_back(first,last);
                    });
                    std::sort(blocks.begin(),blocks.end());
                    ASSERT_EQ(blocks,expected);
                }
            }
        }
    }
}

TEST(TestThreadPool, test_ParallelFor_Limits)
{
    kipl::utilities::ThreadPool pool(4);
    int calls = 0;
    auto count = [&calls](size_t, size_t) { ++calls; };

    pool.parallel_for(0,0,10,count);
    pool.parallel_for(7,7,10,count);
    pool.parallel_for(8,7,10,count);
    EXPECT_EQ(calls,0);
    EXPECT_THROW(pool.parallel_for(0,10,0,count),std::invalid_argument);
    EXPECT_EQ(calls,0);

    // No overflow at the end of the number range
    const size_t maxVal = (std::numeric_limits<size_t>::max)();
    pool.parallel_for(maxVal-5,maxVal,maxVal,[&](size_t first, size_t last) {
        ++calls;
        EXPECT_EQ(first,maxVal-5);
        EXPECT_EQ(last,maxVal);
    });
    EXPECT_EQ(calls,1);

    // One block: in the calling thread, without a task
    EXPECT_EQ(pool.tasks_submitted(),0UL);
}

// Two blocks that wait for each other can only finish if two threads work, one of them the calling thread.
TEST(TestThreadPool, test_ParallelFor_CallerWorks)
{
    kipl::utilities::ThreadPool pool(2);
    std::atomic<int> started{0};
    std::atomic<int> inCaller{0};
    const auto caller = std::this_thread::get_id();

    pool.parallel_for(0,2,1,[&](size_t, size_t) {
        if (std::this_thread::get_id()==caller)
            ++inCaller;
        ++started;
        const auto limit = std::chrono::steady_clock::now()+std::chrono::seconds(20);
        while (started<2 && std::chrono::steady_clock::now()<limit)
            std::this_thread::yield();
        EXPECT_EQ(started.load(),2);
    });
    EXPECT_EQ(inCaller.load(),1);
}

TEST(TestThreadPool, test_ParallelFor_Exception)
{
    for (unsigned int threads : {1u, 4u})
    {
        kipl::utilities::ThreadPool pool(threads);

        for (int repeat=0; repeat<100; ++repeat)
        {
            std::atomic<size_t> calls{0};
            try
            {
                pool.parallel_for(0,100000,1,[&](size_t first, size_t) {
                    ++calls;
                    if (first==3)
                        throw std::runtime_error("block 3");
                    // Otherwise the other threads may finish all blocks while the system pauses the one that throws
                    std::this_thread::sleep_for(std::chrono::microseconds(10));
                });
                FAIL() << "no exception";
            }
            catch (const std::runtime_error &e)
            {
                EXPECT_STREQ(e.what(),"block 3");
            }
            EXPECT_LT(calls.load(),100000UL); // the remaining blocks are not started
            if (threads==1u)
                EXPECT_EQ(calls.load(),4UL);
        }

        // The pool can be used again
        std::atomic<size_t> sum{0};
        pool.parallel_for(0,100,1,[&](size_t first, size_t) { sum+=first; });
        EXPECT_EQ(sum.load(),4950UL);
    }
}

// All threads of the pool are in the outer loop when the inner loops start.
TEST(TestThreadPool, test_ParallelFor_Nested)
{
    kipl::utilities::ThreadPool pool(4);
    std::vector<std::atomic<int>> hits(40*50);

    pool.parallel_for(0,40,1,[&](size_t outer, size_t) {
        pool.parallel_for(0,50,3,[&,outer](size_t first, size_t last) {
            for (size_t i=first; i<last; ++i)
                ++hits[outer*50+i];
        });
    });

    for (size_t i=0; i<hits.size(); ++i)
        ASSERT_EQ(hits[i].load(),1) << i;
}

TEST(TestThreadPool, test_ParallelFor_TwoCallers)
{
    kipl::utilities::ThreadPool pool(4);

    auto caller = [&pool](std::atomic<int> &errors) {
        for (int repeat=0; repeat<300; ++repeat)
        {
            std::vector<int> data(1000,0);
            pool.parallel_for(0,data.size(),13,[&](size_t first, size_t last) {
                for (size_t i=first; i<last; ++i)
                    ++data[i];
            });
            // All own blocks are finished when the call returns
            if (std::count(data.begin(),data.end(),1)!=1000)
                ++errors;
        }
    };

    std::atomic<int> errors{0};
    std::thread a(caller,std::ref(errors));
    std::thread b(caller,std::ref(errors));
    a.join();
    b.join();
    EXPECT_EQ(errors.load(),0);
}

// It does not wait for tasks of others, and works while they occupy all threads of the pool.
TEST(TestThreadPool, test_ParallelFor_BusyPool)
{
    kipl::utilities::ThreadPool pool(2);
    std::mutex mutex;
    std::condition_variable condition;
    bool release = false;
    std::atomic<int> released{0};

    for (int i=0; i<2; ++i)
        pool.enqueue([&] {
            std::unique_lock<std::mutex> lock(mutex);
            if (condition.wait_for(lock,std::chrono::seconds(20),[&]{ return release; }))
                ++released;
        });

    std::vector<int> data(100,0);
    pool.parallel_for(0,data.size(),10,[&](size_t first, size_t last) {
        for (size_t i=first; i<last; ++i)
            data[i] = 1;
    });
    EXPECT_EQ(std::count(data.begin(),data.end(),1),100);

    {
        std::lock_guard<std::mutex> lock(mutex);
        release = true;
    }
    condition.notify_all();
    pool.barrier();
    EXPECT_EQ(released.load(),2); // both were still waiting when parallel_for returned
}

// Sums per block, added in the order of the blocks, do not depend on the number of threads.
TEST(TestThreadPool, test_ParallelFor_ReproducibleSum)
{
    std::vector<float> data(100003);
    for (size_t i=0; i<data.size(); ++i)
        data[i] = 1.0f/static_cast<float>(i+1);

    auto sum = [&data](unsigned int threads) {
        const size_t blockSize = 1000;
        kipl::utilities::ThreadPool pool(threads);
        std::vector<float> sums(data.size()/blockSize+1,0.0f);
        pool.parallel_for(0,data.size(),blockSize,[&](size_t first, size_t last) {
            sums[first/blockSize] = std::accumulate(data.begin()+static_cast<std::ptrdiff_t>(first),
                                                    data.begin()+static_cast<std::ptrdiff_t>(last),0.0f);
        });
        return std::accumulate(sums.begin(),sums.end(),0.0f);
    };

    const float reference = sum(1);
    for (unsigned int threads : {2u, 3u, 8u})
        EXPECT_EQ(sum(threads),reference) << threads << " threads";
}
