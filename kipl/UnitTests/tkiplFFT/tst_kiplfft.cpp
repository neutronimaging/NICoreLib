// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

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
