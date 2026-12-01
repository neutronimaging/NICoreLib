//<LICENSE>
// GoogleTest version of the former Qt Test program (same test names and checks).
// QBENCHMARK blocks are NICORE_TIMED blocks: run once, wall time printed (nicore_test.h). The Qt Test version also
// set a TestData path that no test used; it is left out.
#include <nicore_test.h>

#include <cmath>
#include <numeric>
#include <sstream>
#include <string>
#include <thread>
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
