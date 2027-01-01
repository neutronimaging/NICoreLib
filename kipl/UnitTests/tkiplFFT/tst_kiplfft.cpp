// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <algorithm>
#include <atomic>
#include <complex>
#include <functional>
#include <iostream>

// add necessary includes here

#include <vector>
#include <cmath>
#include <thread>
#include <fft/fftbase.h>
#include <fft/zeropadding.h>
#include <profile/Timer.h>

void doubleThread(size_t i, std::vector<double> *fdata);
void floatThread(size_t i, std::vector<float> *fdata);

static inline bool qFuzzyCompare(double p1, double p2, double delta)
{
    return (std::abs(p1 - p2) <= delta );
}

// Fixture: Qt Test built one object for all test functions; GoogleTest builds the fixture (and runs its
// constructor) for every test.
class kiplFFT : public ::testing::Test
{
protected:
    kiplFFT();
    ~kiplFFT();
protected:
    std::vector<double> ddata;
    std::vector<float>  fdata;
};

kiplFFT::kiplFFT() :
    ddata(8192,0.0),
    fdata(8192,0.0f)
{
    for (size_t i=0; i<ddata.size(); ++i)
    {
        ddata[i]=sin(i*0.01);
        fdata[i]=sin(i*0.01f);
    }
}

kiplFFT::~kiplFFT()
{

}

void doubleThread(size_t i, std::vector<double> *ddata)
{
    std::cout << "Thread" << " " << i << " " << "started" << std::endl;

    kipl::math::fft::FFTBase fft({ddata->size()});

    std::vector<std::complex<double> > res(ddata->size(),0.0);

    fft(ddata->data(),res.data());
    std::cout << "Thread" << " " << i << " " << "made it!" << std::endl;
}

void floatThread(size_t i, std::vector<float> *fdata)
{
    std::cout << "Thread" << " " << i << " " << "started" << std::endl;

    kipl::math::fft::FFTBaseFloat fft({fdata->size()});

    std::vector<std::complex<float> > res(fdata->size(),0.0);

    fft(fdata->data(),res.data());
    std::cout << "Thread" << " " << i << " " << "made it!" << std::endl;
}

TEST_F(kiplFFT, test_FFTdoubleCTor)
{
    kipl::math::fft::FFTBase fft({1024UL});
}

TEST_F(kiplFFT, test_FFTfloatCTor)
{
    kipl::math::fft::FFTBaseFloat fft({1024UL});
}

TEST_F(kiplFFT, test_FFTdouble)
{
    kipl::profile::Timer timer;

    kipl::math::fft::FFTBase fft({ddata.size()});

    std::vector<std::complex<double> > resC(ddata.size(),0.0);

    fft(ddata.data(),resC.data());

    std::vector<double> resR(ddata.size(),0.0);

    fft(resC.data(),resR.data());

    timer.Toc();

    std::cout << timer.elapsedTime() << std::endl;
    std::ostringstream msg;
    for (size_t i=0; i<ddata.size(); ++i)
    {
        msg.str(""); msg<<"i="<<i<<" res="<<resR[i]/(resR.size())<<", ddata="<<ddata[i];
        ASSERT_TRUE(qFuzzyCompare(resR[i]/(resR.size()),ddata[i],1e-9)) << msg.str().c_str();
    }
}

TEST_F(kiplFFT, test_FFTfloat)
{
    kipl::profile::Timer timer;

    timer.Tic();
    kipl::math::fft::FFTBaseFloat fft({fdata.size()});

    std::vector<std::complex<float> > resC(fdata.size(),0.0);

    fft(fdata.data(),resC.data());
    std::vector<float> resR(fdata.size(),0.0);

    fft(resC.data(),resR.data());

    timer.Toc();

    std::cout << timer.elapsedTime() << std::endl;

    std::ostringstream msg;
    for (size_t i=0; i<ddata.size(); ++i)
    {
        msg.str(""); msg<<"i="<<i<<" res="<<resR[i]/(resR.size())<<", ddata="<<ddata[i];
        ASSERT_TRUE(qFuzzyCompare(resR[i]/(resR.size()),fdata[i],1e-5)) << msg.str().c_str();
    }
}

TEST_F(kiplFFT, test_FFTdoubleInThreads)
{
    kipl::profile::Timer timer;

    timer.Tic();
    const size_t concurentThreadsSupported = std::thread::hardware_concurrency();

    std::vector<std::thread> threads;

    for(size_t i = 0; i < concurentThreadsSupported; ++i)
    {
        // spawn threads
        threads.push_back(std::thread([=] { doubleThread(i,&ddata); }));
    }

    // call join() on each thread in turn
    for_each(threads.begin(), threads.end(),
        std::mem_fn(&std::thread::join));

    timer.Toc();

    std::cout << timer.elapsedTime() << std::endl;
}

TEST_F(kiplFFT, test_FFTfloatInThreads)
{
    kipl::profile::Timer timer;

    timer.Tic();
    const size_t concurentThreadsSupported = std::thread::hardware_concurrency();

    std::vector<std::thread> threads;

    for(size_t i = 0; i < concurentThreadsSupported; ++i)
    {
        // spawn threads
        threads.push_back(std::thread([=] { floatThread(i,&fdata); }));
    }

    // call join() on each thread in turn
    for_each(threads.begin(), threads.end(),
        std::mem_fn(&std::thread::join));

    timer.Toc();

    std::cout << timer.elapsedTime() << std::endl;
}

// FFTW only allows one thread at a time to make or destroy plans. The FFT classes must lock both, or this test crashes:
// new threads in each round make, use and destroy their own FFT object at the same time. Shorter signals or fewer
// threads show the error less often.
template <class FFT, class T>
static size_t countWrongTransforms(const std::vector<T> &data, double tolerance)
{
    std::vector<std::complex<T>> reference(data.size());
    {
        std::vector<T> input(data);
        FFT fft({input.size()});
        fft(input.data(),reference.data());
    }

    std::atomic<size_t> nWrong{0};
    for (size_t round=0; round<200; ++round)
    {
        std::vector<std::thread> threads;
        for (size_t i=0; i<16; ++i)
        {
            threads.emplace_back([&]
            {
                std::vector<T> input(data);
                std::vector<std::complex<T>> res(data.size());
                FFT fft({input.size()});
                fft(input.data(),res.data());

                for (size_t k=0; k<=data.size()/2; ++k)
                    if (!(std::abs(res[k]-reference[k])<=tolerance))
                    {
                        ++nWrong;
                        break;
                    }
            });
        }

        for (auto &thread : threads)
            thread.join();
    }

    return nWrong;
}

TEST_F(kiplFFT, test_FFTdoubleRepeatedInThreads)
{
    EXPECT_EQ((countWrongTransforms<kipl::math::fft::FFTBase,double>(ddata,1e-7)),0u);
}

TEST_F(kiplFFT, test_FFTfloatRepeatedInThreads)
{
    EXPECT_EQ((countWrongTransforms<kipl::math::fft::FFTBaseFloat,float>(fdata,1e-1)),0u);
}
