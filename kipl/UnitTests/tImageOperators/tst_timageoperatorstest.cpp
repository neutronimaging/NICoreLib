// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <cmath>
#include <base/timage.h>
#include <base/imageoperators.h>

// Fixture: the Qt Test object built the image once for all tests; here it is built per test (the tests only read it).
class TImageOperatorsTest : public ::testing::Test
{
protected:
    TImageOperatorsTest()
    {
        makeTestImage();
    }

    void makeTestImage()
    {
        std::vector<size_t> dims={4,4};

        img.resize(dims);
        for (size_t i=0; i<img.Size(); ++i)
            img[i]=i+1;
    }

    kipl::base::TImage<float,2> img;
};

TEST_F(TImageOperatorsTest, testMin)
{
    kipl::base::TImage<float,2> img2=img;
    img2.Clone();

    float val=kipl::base::min(img2);
    NICORE_COMPARE(val,1.0f);

    for (size_t i=0; i<img.Size(); ++i)
        NICORE_COMPARE(img2[i],img[i]);
}

TEST_F(TImageOperatorsTest, testMax)
{
    kipl::base::TImage<float,2> img2=img;
    img2.Clone();

    float val=kipl::base::max(img2);
    NICORE_COMPARE(val,static_cast<float>(img.Size(0)*img.Size(1)));

    for (size_t i=0; i<img.Size(); ++i)
        NICORE_COMPARE(img2[i],img[i]);
}

TEST_F(TImageOperatorsTest, testSum)
{
    kipl::base::TImage<float,2> img2=img;
    img2.Clone();

    float val=kipl::base::sum(img2);
    float N=img2[img2.Size()-1];

    NICORE_COMPARE(val,(N*(N+1.0f))*0.5f);

    for (size_t i=0; i<img.Size(); ++i)
        NICORE_COMPARE(img2[i],img[i]);
}

TEST_F(TImageOperatorsTest, testMean)
{
    kipl::base::TImage<float,2> img2=img;
    img2.Clone();

    float val=kipl::base::mean(img2);
    float N=img2[img2.Size()-1];

    NICORE_COMPARE(val,(N*(N+1.0f))*0.5f/N);

    for (size_t i=0; i<img.Size(); ++i)
        NICORE_COMPARE(img2[i],img[i]);
}

TEST_F(TImageOperatorsTest, testCountNaN)
{
    kipl::base::TImage<float,2> img2=img;
    img2.Clone();

    img2[2]=NAN;
    img2[5]=NAN;
    img2[img2.Size()-1]=-NAN;

    NICORE_COMPARE(kipl::base::count_NaN(img2),3UL);
    NICORE_COMPARE(kipl::base::count_NaN(img),0UL);
}

TEST_F(TImageOperatorsTest, testCountInf)
{
    kipl::base::TImage<float,2> img2=img;
    img2.Clone();

    img2[2]=INFINITY;
    img2[5]=INFINITY;
    img2[img2.Size()-1]=-INFINITY;

    NICORE_COMPARE(kipl::base::count_Inf(img2),3UL);
    NICORE_COMPARE(kipl::base::count_Inf(img),0UL);
}
