// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <iostream>
#include <vector>
#include <stltools/stlvecmath.h>

// No check in the Qt Test version either: runs medianFilter on 1e7 values (prints them only for N < 30).
TEST(STLVecOperations, test_medianFilter)
{
    size_t N=10000000;
    std::vector<float> orig(N);
    std::vector<float> result(N);

    float val=1;
    for (auto &x : orig)
    {
        x+=val;
        val+=x;
    }
    orig=medianFilter(orig,7);
    if (N<30)
    {
        auto it=result.begin();
        for (auto &x: orig)
        {
            std::cout << x << " " << (*it) << "\n";
            ++it;
        }
    }
}

TEST(STLVecOperations, test_MAD)
{
    std::vector<float> v={0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 1000.0f};

    auto mad = MAD(v);

    ASSERT_TRUE(mad==3.0);
}
