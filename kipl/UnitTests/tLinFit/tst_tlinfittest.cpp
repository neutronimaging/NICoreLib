// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <math/linfit.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>
#include <vector>

namespace {
// Relative comparison of the Qt Test version (was a qFuzzyCompare overload with qAbs/qMin)
bool fuzzyCompare(double p1, double p2, double e)
{
    return (std::fabs(p1 - p2) <= e * std::min(std::fabs(p1), std::fabs(p2)));
}
}

TEST(TLinFitTest, testFit)
{
    float x[5]={0.1f, 1.0f, 0.5f, 0.3f, 10.0f};
    float y[5];

    const double cm=10.0f;
    const double ck=1.5f;

    double m,k,R2;

    for (int i=0; i<5; i++)
        y[i]=x[i]*ck+cm;

    kipl::math::LinearLSFit(x,y,5,&m,&k, &R2);

    ASSERT_TRUE(fuzzyCompare(m,cm, 1e-7));
    ASSERT_TRUE(fuzzyCompare(k,ck,1e-7));
    ASSERT_TRUE(fuzzyCompare(R2,1.0,1e-7));
}

TEST(TLinFitTest, testQuantileFit)
{
    const int N=100;
    double x[N];
    double y[N];
    double ck=1.5;
    double cm=10;
    for (int i=0; i<N; ++i)
    {
        x[i]=static_cast<double>(i);
        y[i]=ck*x[i]+cm+2.0*((i % 2)-0.5)*(fmod(x[i],10.0)==0 ? 10.0: 0.0);
    }

    double m,k,R2;
    kipl::math::LinearLSFit(x,y,N,&m,&k, &R2,0.9);

    std::cout << "m=" << m << ", k=" << k << ", R2=" << R2 << "\n";
    ASSERT_TRUE(fuzzyCompare(m,cm, 1e-7));
    ASSERT_TRUE(fuzzyCompare(k,ck,1e-7));
    ASSERT_TRUE(fuzzyCompare(R2,1.0,1e-7));
}

TEST(TLinFitTest, testCalls)
{
    float x[5]={0.1f, 1.0f, 0.5f, 0.3f, 10.0f};
    float y[5];

    const double cm=10.0f;
    const double ck=1.5f;

    double m,k,R2;
    double q[3];

    for (int i=0; i<5; i++)
        y[i]=x[i]*ck+cm;

    kipl::math::LinearLSFit(x,y,5,&m,&k, &R2);
    ASSERT_TRUE(fuzzyCompare(m,cm, 1e-7));
    ASSERT_TRUE(fuzzyCompare(k,ck,1e-7));
    ASSERT_TRUE(fuzzyCompare(R2,1.0,1e-7));

    kipl::math::LinearLSFit(x,y,5,q);

    ASSERT_TRUE(fuzzyCompare(m,q[0], 1e-7));
    ASSERT_TRUE(fuzzyCompare(k,q[1],1e-7));
    ASSERT_TRUE(fuzzyCompare(R2,q[2],1e-7));

    kipl::math::LinearLSFit(x,y,5,&m,&k,&R2,0.6);
    std::cout<<"m="<<m<<", k="<<k<<", R2"<<R2<<std::endl;
}

// Many points with the same distance to the line, e.g. all on the line
TEST(TLinFitTest, testFractionEqualDistances)
{
    std::vector<double> x(40), y(40,3.0);
    std::iota(x.begin(),x.end(),0.0);
    double m = 0.0, k = 1.0, R2 = 0.0;
    kipl::math::LinearLSFit(x.data(),y.data(),40,&m,&k,&R2,0.9);
    EXPECT_NEAR(m,3.0,1.0e-9);
    EXPECT_NEAR(k,0.0,1.0e-9);

    // Two outliers are skipped
    y[5]  = 50.0;
    y[30] = -40.0;
    kipl::math::LinearLSFit(x.data(),y.data(),40,&m,&k,&R2,0.9);
    EXPECT_NEAR(m,3.0,1.0e-9);
    EXPECT_NEAR(k,0.0,1.0e-9);
}
