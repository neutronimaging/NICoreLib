// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <iostream>
#include <string>
#include <base/timage.h>
#include <generators/NoiseImage.h>
#include <math/statistics.h>
#include <utilities/compare.h>

TEST(TNoiseImageTest, testGauss)
{
    std::vector<size_t> dims={1000,1000};

    kipl::base::TImage<float,2> img(dims);
    img = 0.0f;

    kipl::generators::NoiseGenerator<float,2> noise;

    noise.Gauss(img,10.0f,1.0f);

    kipl::math::Statistics stats;
    stats.put(img.GetDataPtr(),img.Size());

    std::cout << "Mean: " << stats.E() << "\n";
    std::cout << "Standard deviation: " << stats.s() << "\n";

    ASSERT_TRUE(fuzzyRelativeCompare(static_cast<float>(stats.s()),1.0f,0.1f)) << "Standard deviation is not correct ";
    ASSERT_TRUE(fuzzyRelativeCompare(stats.E(),10.0,0.001)) << "Mean is not correct ";
}

// Empty in the Qt Test version as well; kept so that the test list stays the same.
TEST(TNoiseImageTest, testPoisson)
{
}
