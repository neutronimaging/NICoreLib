// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <vector>
#include <cmath>
#include <base/timage.h>

#include <math/mathfunctions.h>

// Commented out in the Qt Test version (no tests yet): testImageAbs, testImageReal, testImageImaginary,
// testSigmoidWeights, testUnwrap, testPow, testRoundP, testReplaceInfNaN.

TEST(MathFunctionsTest, testImageSqr)
{
    kipl::base::TImage<float,2> img({10,10});
    for (size_t i = 0; i < img.Size(); ++i)
    {
        img[i] = i;
    }
    
    kipl::base::TImage<float,2> res = kipl::math::sqr(img);
    for (size_t i = 0; i < img.Size(); ++i)
    {
        ASSERT_TRUE(res[i] == i*i);
    }
}

TEST(MathFunctionsTest, testImageSqrt)
{
    kipl::base::TImage<float,2> img({10,10});
    for (size_t i = 0; i < img.Size(); ++i)
    {
        img[i] = i*i;
    }
    
    kipl::base::TImage<float,2> res = kipl::math::sqrt(img);
    for (size_t i = 0; i < img.Size(); ++i)
    {
        ASSERT_TRUE(res[i] == i);
    }
}

TEST(MathFunctionsTest, testSigmoid)
{
    double x = 0.0;
    double level = 0.0;
    double width = 1.0;
    NICORE_COMPARE(kipl::math::sigmoid(x,level,width), 0.5);
    
    x = 1.0;
    NICORE_COMPARE(kipl::math::sigmoid(x,level,width), 0.7310585786300049);
    
    x = -1.0;
    NICORE_COMPARE(kipl::math::sigmoid(x,level,width), 0.2689414213699951);
    
    x = 0.0;
    level = 1.0;
    width = 1.0;
    NICORE_COMPARE(kipl::math::sigmoid(x,level,width), 0.2689414213699951);
    
    x = 1.0;
    NICORE_COMPARE(kipl::math::sigmoid(x,level,width), 0.5);
    
    x = -1.0;
    NICORE_COMPARE(kipl::math::sigmoid(x,level,width), 0.11920292202211755);
    
    x = 0.0;
    level = 0.0;
    width = 2.0;
    NICORE_COMPARE(kipl::math::sigmoid(x,level,width), 0.5);
    
    x = 1.0;
    NICORE_COMPARE(kipl::math::sigmoid(x,level,width), 0.6224593312018546);
    
    x = -1.0;
    NICORE_COMPARE(kipl::math::sigmoid(x,level,width), 0.3775406687981454);
    
    x = 0.0;
    level = 1.0;
    width = 2.0;
    NICORE_COMPARE(kipl::math::sigmoid(x,level,width), 0.3775406687981454);
    
    x = 1.0;
    NICORE_COMPARE(kipl::math::sigmoid(x,level,width), 0.5);
    
    x = -1.0;
    NICORE_COMPARE(kipl::math::sigmoid(x,level,width), 0.2689414213699951);
}

TEST(MathFunctionsTest, testEntropy)
{
    std::vector<double> vec = {0.1, 0.2, 0.3, 0.4};
    NICORE_COMPARE(kipl::math::entropy(vec), 1.8464393446710154);
    
    vec = {0.25, 0.25, 0.25, 0.25};
    NICORE_COMPARE(kipl::math::entropy(vec), 2.0);
    
    vec = {0.0, 0.0, 0.0, 1.0};
    NICORE_COMPARE(kipl::math::entropy(vec), 0.0);
    
    vec = {0.0, 0.0, 1.0, 0.0};
    NICORE_COMPARE(kipl::math::entropy(vec), 0.0);
    
    vec = {0.0, 1.0, 0.0, 0.0};
    NICORE_COMPARE(kipl::math::entropy(vec), 0.0);
    
    vec = {1.0, 0.0, 0.0, 0.0};
    NICORE_COMPARE(kipl::math::entropy(vec), 0.0);
    
    vec = {0.5, 0.5, 0.0, 0.0};
    NICORE_COMPARE(kipl::math::entropy(vec), 1.0);
    
    vec = {0.5, 0.0, 0.5, 0.0};
    NICORE_COMPARE(kipl::math::entropy(vec), 1.0);
    
    vec = {0.5, 0.0, 0.0, 0.5};
    NICORE_COMPARE(kipl::math::entropy(vec), 1.0);
    
    vec = {0.0, 0.5, 0.5, 0.0};
    NICORE_COMPARE(kipl::math::entropy(vec), 1.0);
    
    vec = {0.0, 0.5, 0.0, 0.5};
    NICORE_COMPARE(kipl::math::entropy(vec), 1.0);
    
    vec = {0.0, 0.0, 0.5, 0.5};
    NICORE_COMPARE(kipl::math::entropy(vec), 1.0);

    vec = {0.0, 0.0, 0.0, 0.0};

    ASSERT_THROW(kipl::math::entropy(vec), std::runtime_error);
}

TEST(MathFunctionsTest, testSign)
{
    NICORE_COMPARE(kipl::math::sign(0), 0);
    NICORE_COMPARE(kipl::math::sign(1), 1);
    NICORE_COMPARE(kipl::math::sign(-1), -1);
    NICORE_COMPARE(kipl::math::sign(0.0), 0);
    NICORE_COMPARE(kipl::math::sign(1.0), 1);
    NICORE_COMPARE(kipl::math::sign(-1.0), -1);
    NICORE_COMPARE(kipl::math::sign(0.0f), 0);
    NICORE_COMPARE(kipl::math::sign(1.0f), 1);
    NICORE_COMPARE(kipl::math::sign(-1.0f), -1);
}

TEST(MathFunctionsTest, testFactorial)
{
    NICORE_COMPARE(kipl::math::factorial(0), 1);
    NICORE_COMPARE(kipl::math::factorial(1), 1);
    NICORE_COMPARE(kipl::math::factorial(2), 2);
    NICORE_COMPARE(kipl::math::factorial(3), 6);
    NICORE_COMPARE(kipl::math::factorial(4), 24);
    NICORE_COMPARE(kipl::math::factorial(5), 120);
    NICORE_COMPARE(kipl::math::factorial(6), 720);
    NICORE_COMPARE(kipl::math::factorial(7), 5040);
    NICORE_COMPARE(kipl::math::factorial(8), 40320);
    NICORE_COMPARE(kipl::math::factorial(9), 362880);
    NICORE_COMPARE(kipl::math::factorial(10), 3628800);
}

TEST(MathFunctionsTest, testFactorize)
{
    std::vector<int> factors = kipl::math::factorize(10);
    ASSERT_TRUE(factors.size() == 2);
    ASSERT_TRUE(factors[0] == 2);
    ASSERT_TRUE(factors[1] == 5);
    
    factors = kipl::math::factorize(12);
    ASSERT_TRUE(factors.size() == 3);
    ASSERT_TRUE(factors[0] == 2);
    ASSERT_TRUE(factors[1] == 2);
    ASSERT_TRUE(factors[2] == 3);
    
    factors = kipl::math::factorize(13);
    ASSERT_TRUE(factors.size() == 1);
    ASSERT_TRUE(factors[0] == 13);
    
    factors = kipl::math::factorize(14);
    ASSERT_TRUE(factors.size() == 2);
    ASSERT_TRUE(factors[0] == 2);
    ASSERT_TRUE(factors[1] == 7);
    
    factors = kipl::math::factorize(15);
    ASSERT_TRUE(factors.size() == 2);
    ASSERT_TRUE(factors[0] == 3);
    ASSERT_TRUE(factors[1] == 5);
    
    factors = kipl::math::factorize(16);
    ASSERT_TRUE(factors.size() == 4);
    ASSERT_TRUE(factors[0] == 2);
    ASSERT_TRUE(factors[1] == 2);
    ASSERT_TRUE(factors[2] == 2);
    ASSERT_TRUE(factors[3] == 2);
    
    factors = kipl::math::factorize(17);
    ASSERT_TRUE(factors.size() == 1);
    ASSERT_TRUE(factors[0] == 17);
    
    factors = kipl::math::factorize(18);
    ASSERT_TRUE(factors.size() == 3);
    ASSERT_TRUE(factors[0] == 2);
    ASSERT_TRUE(factors[1] == 3);
    ASSERT_TRUE(factors[2] == 3);
    
    factors = kipl::math::factorize(19);
    ASSERT_TRUE(factors.size() == 1);
    ASSERT_TRUE(factors[0] == 19);
    
    factors = kipl::math::factorize(20);
    ASSERT_TRUE(factors.size() == 3);
    ASSERT_TRUE(factors[0] == 2);
    ASSERT_TRUE(factors[1] == 2);
    ASSERT_TRUE(factors[2] == 5);

    factors = kipl::math::factorize(1125);
    ASSERT_TRUE(factors.size() == 5);
    ASSERT_TRUE(factors[0] == 3);
    ASSERT_TRUE(factors[1] == 3);
    ASSERT_TRUE(factors[2] == 5);
    ASSERT_TRUE(factors[3] == 5);
    ASSERT_TRUE(factors[4] == 5);
}
