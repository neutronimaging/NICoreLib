// GoogleTest version of the former Qt Test program (same test names and checks).
// QBENCHMARK blocks are NICORE_TIMED blocks: run once, wall time printed (nicore_test.h).
#include <nicore_test.h>

#include <vector>
#include <base/timage.h>
#include <base/thistogram.h>
#include <generators/NoiseImage.h>

// Fixture: the Qt Test object built the noise image once for all tests; here it is built per test (the tests only
// read it).
class HistogramTest : public ::testing::Test
{
protected:
    HistogramTest()
    {
        makeTestImage();
    }

    void makeTestImage()
    {
        img = kipl::base::TImage<float,3>({1000,1000,10});
        kipl::generators::NoiseGenerator<float,3> noise;
        noise.Gauss(img, 0.0, 1.0);
    }

    kipl::base::TImage<float,3> img;
};

TEST_F(HistogramTest, testBaselineVsOpt)
{
    const size_t nBins = 500;
    std::vector<size_t> hist(nBins);
    std::vector<float> axis(nBins);
    kipl::base::Histogram(img.GetDataPtr(), img.Size(), nBins, hist, axis);

    std::vector<size_t> hist2(nBins);
    std::vector<float> axis2(nBins);
    kipl::base::HistogramOpt(img.GetDataPtr(), img.Size(), nBins, hist2, axis2);

    for (size_t i = 0; i < nBins; ++i)
    {
        NICORE_COMPARE(hist[i],hist2[i]);
        NICORE_COMPARE(axis[i],axis2[i]);
    }
}

TEST_F(HistogramTest, benchmarkBaseline)
{
    NICORE_TIMED("Histogram, 1e7 values, 500 bins")
    {
        const size_t nBins = 500;
        std::vector<size_t> hist(nBins);
        std::vector<float> axis(nBins);
        kipl::base::Histogram(img.GetDataPtr(), img.Size(), nBins, hist, axis,-2.0,2.0,true);
    }
}

TEST_F(HistogramTest, benchmarkOpt)
{
    NICORE_TIMED("HistogramOpt, 1e7 values, 500 bins")
    {
        const size_t nBins = 500;
        std::vector<size_t> hist(nBins);
        std::vector<float> axis(nBins);
        kipl::base::HistogramOpt(img.GetDataPtr(), img.Size(), nBins, hist, axis,-2.0,2.0,true,4192);
    }
}
