//<LICENSE>
// GoogleTest version of the former Qt Test program (same test names and checks).
// QBENCHMARK blocks are NICORE_TIMED blocks: run once, wall time printed (nicore_test.h). TestData comes from
// nicore::test::dataPath() instead of paths relative to the build folder.
#include <nicore_test.h>

#include <cmath>
#include <vector>
#include <string>
#include <filters/savitzkygolayfilter.h>
#include <base/timage.h>
#include <base/kiplenums.h>
#include <io/io_tiff.h>
#include <strings/filenames.h>

#include <filters/medianfilter.h>

class KiplFilters : public ::testing::Test
{
protected:
    KiplFilters()
    {
        dataPath = nicore::test::dataPath();
        kipl::strings::filenames::CheckPathSlashes(dataPath,true);
    }

    std::string dataPath;
};

TEST_F(KiplFilters, test_SavGolCoeffs)
{
    kipl::filters::SavitzkyGolayFilter<double> sg;
    auto res=sg.coeffs(5,2);
    std::vector<double> expres = {-0.0857142857143,  0.342857142857,  0.485714285714,  0.342857142857, -0.0857142857143};

    NICORE_COMPARE(res.size(),expres.size());

    for (auto itA=res.begin(),itB=expres.begin(); itA!=res.end(); ++itA, ++itB)
    {
        ASSERT_TRUE(fabs(*itA-*itB)<1e-5);
    }

    res = sg.coeffs(5, 2, 1);
    std::vector<double> expres2 = { -2.00000000e-01,  -1.00000000e-01,  -2.02197100567e-16, 1.00000000e-01, 2.00000000e-01};
    NICORE_COMPARE(res.size(),expres2.size());
    for (auto itA=res.begin(),itB=expres2.begin(); itA!=res.end(); ++itA, ++itB)
    {
       ASSERT_TRUE(fabs(*itA-*itB)<1e-5);
    }
}

TEST_F(KiplFilters, test_SavGolFilter)
{
    std::vector<double> x = {2, 2, 5, 2, 1, 0, 1, 4, 9};
    kipl::filters::SavitzkyGolayFilter<double> sg;
    std::vector<double> res;

    try
    {
        res = sg(x, 5, 2);
    }
    catch (kipl::base::KiplException &e)
    {
        FAIL() << e.what();
    }
    catch (std::exception &e)
    {
        FAIL() << e.what();
    }
    std::vector<double> expres= {1.65714285714, 3.17143, 3.54286, 2.85714, 0.657143, 0.171429, 1.  , 4.  , 9.};

    NICORE_COMPARE(res.size(),expres.size());
    for (auto itA=res.begin(),itB=expres.begin(); itA!=res.end(); ++itA, ++itB)
    {
      ASSERT_TRUE(fabs(*itA-*itB)<1e-5);
      // QCOMPARE is too sensitive for the test data
    }
}

TEST_F(KiplFilters, test_MedianFilter)
{
    kipl::base::TImage<float,2> img;

    std::string fname = dataPath+"2D/tiff/scroll_256.tif";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::io::ReadTIFF(img,fname);

    kipl::filters::TMedianFilter<float,2> med({5,5});

    med.medianAlgorithm = kipl::filters::MedianAlg_HeapSortMedian;
    auto res_single   = med(img,kipl::filters::FilterBase::EdgeZero);

    NICORE_COMPARE(img.Size(),res_single.Size());

    med.medianAlgorithm = kipl::filters::MedianAlg_HeapSortMedianSTL;
    auto res_parallel = med(img,kipl::filters::FilterBase::EdgeZero);

    NICORE_COMPARE(img.Size(),res_parallel.Size());

    for (size_t i =0; i<res_single.Size(); ++i)
        NICORE_COMPARE(res_single[i],res_parallel[i]);
}

TEST_F(KiplFilters, benchmark_MedianFilterSingle)
{
    kipl::base::TImage<float,2> img;

    std::string fname = dataPath+"2D/tiff/scroll_1024.tif";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::io::ReadTIFF(img,fname);

    kipl::filters::TMedianFilter<float,2> med({51,1});

    med.medianAlgorithm = kipl::filters::MedianAlg_HeapSortMedian;
    NICORE_TIMED("median 51x1, 1024x1024, HeapSortMedian")
    {
        auto res_single   = med(img,kipl::filters::FilterBase::EdgeZero);
    }
}

TEST_F(KiplFilters, benchmark_MedianFilterParallel)
{
    kipl::base::TImage<float,2> img;

    std::string fname = dataPath+"2D/tiff/scroll_1024.tif";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::io::ReadTIFF(img,fname);

    kipl::filters::TMedianFilter<float,2> med({51,1});

    med.medianAlgorithm = kipl::filters::MedianAlg_HeapSortMedianSTL;
    NICORE_TIMED("median 51x1, 1024x1024, HeapSortMedianSTL")
    {
        auto res_parallel = med(img,kipl::filters::FilterBase::EdgeZero);
    }
}
