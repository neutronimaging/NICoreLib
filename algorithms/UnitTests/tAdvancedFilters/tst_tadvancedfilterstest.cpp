// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <iostream>
#include <vector>
#include <base/timage.h>
#include <io/io_tiff.h>
#include <nonlocalmeans.h>
#include <base/KiplException.h>
#include <advancedfilters.h>

TEST(TAdvancedFiltersTest, HistogramBin_ctor)
{
    advancedfilters::HistogramBin bin;
    NICORE_COMPARE(bin.cnt, 0UL);
    NICORE_COMPARE(bin.sum, 0.0);
    NICORE_COMPARE(bin.bin, 0.0);
    NICORE_COMPARE(bin.local_avg, 0.0);

    bin.cnt=10UL;
    bin.sum=100.0;
    bin.bin=123.0;
    bin.local_avg=11.0;

    advancedfilters::HistogramBin bin2(bin);
    NICORE_COMPARE(bin2.cnt, bin.cnt);
    NICORE_COMPARE(bin2.sum, bin.sum);
    NICORE_COMPARE(bin2.bin, bin.bin);
    NICORE_COMPARE(bin2.local_avg, bin.local_avg);

    advancedfilters::HistogramBin bin3=bin;
    NICORE_COMPARE(bin3.cnt, bin.cnt);
    NICORE_COMPARE(bin3.sum, bin.sum);
    NICORE_COMPARE(bin3.bin, bin.bin);
    NICORE_COMPARE(bin3.local_avg, bin.local_avg);

    advancedfilters::HistogramBin bin4;
    bin4=bin;
    NICORE_COMPARE(bin4.cnt, bin.cnt);
    NICORE_COMPARE(bin4.sum, bin.sum);
    NICORE_COMPARE(bin4.bin, bin.bin);
    NICORE_COMPARE(bin4.local_avg, bin.local_avg);
}

TEST(TAdvancedFiltersTest, HistogramBin_container)
{
    std::vector<advancedfilters::HistogramBin> vec(3);

    NICORE_COMPARE(vec[0].cnt, 0UL);
    NICORE_COMPARE(vec[0].sum, 0.0);
    NICORE_COMPARE(vec[0].local_avg, 0.0);
    NICORE_COMPARE(vec[0].bin, 0.0);

    vec[1].cnt=10UL;
    vec[1].sum=100.0;
    vec[1].bin=123.0;
    vec[1].local_avg=11.0;

    NICORE_COMPARE(vec[1].cnt, 10UL);
    NICORE_COMPARE(vec[1].sum, 100.0);
    NICORE_COMPARE(vec[1].local_avg, 11.0);
    NICORE_COMPARE(vec[1].bin, 123.0);

    std::vector<advancedfilters::HistogramBin> vec2=vec;

    NICORE_COMPARE(vec[1].cnt, vec2[1].cnt);
    NICORE_COMPARE(vec[1].sum, vec2[1].sum);
    NICORE_COMPARE(vec[1].local_avg, vec2[1].local_avg);
    NICORE_COMPARE(vec[1].bin, vec2[1].bin);
}

TEST(TAdvancedFiltersTest, NLMeans_WindowEnum)
{
    NICORE_COMPARE(enum2string(advancedfilters::NonLocalMeans::NLMwindows::NLM_window_sum), std::string("NLM_window_sum"));
    NICORE_COMPARE(enum2string(advancedfilters::NonLocalMeans::NLMwindows::NLM_window_avg), std::string("NLM_window_avg"));
    NICORE_COMPARE(enum2string(advancedfilters::NonLocalMeans::NLMwindows::NLM_window_gauss), std::string("NLM_window_gauss"));
    NICORE_COMPARE(enum2string(advancedfilters::NonLocalMeans::NLMwindows::NLM_window_buades), std::string("NLM_window_buades"));
//    ASSERT_THROW(enum2string(static_cast<advancedfilters::NonLocalMeans::NLMwindows>(100000)), kipl::base::KiplException);
}

TEST(TAdvancedFiltersTest, NLMeans_AlgorithmEnum)
{
}

TEST(TAdvancedFiltersTest, NLMeans_process)
{
    GTEST_SKIP() << "Data is not available";
    kipl::base::TImage<float,2> img, res;
    kipl::io::ReadTIFF(img,"../data/scroll_256.tif");
//    kipl::io::ReadTIFF(img,"../data/lena256x256_8bit.tif");
    kipl::io::WriteTIFF(img,"orig_test.tif");

//    advancedfilters::NonLocalMeans nlfilter(11,
//                                  5000.0f,
//                                  8192,
//                                  advancedfilters::NonLocalMeans::NLMwindows::NLM_window_gauss,
//                                  advancedfilters::NonLocalMeans::NLMalgorithms::NLM_HistogramSumParallel);

    advancedfilters::NonLocalMeans nlfilter(11,
                                  200.0f,
                                  2048,
                                  advancedfilters::NonLocalMeans::NLMwindows::NLM_window_gauss,
                                  advancedfilters::NonLocalMeans::NLMalgorithms::NLM_Bivariate);

    NICORE_TIMED("NLMeans_process") {
        nlfilter(img,res);
    }

    kipl::io::WriteTIFF(res,"nl_test.tif",kipl::base::Float32);
}

TEST(TAdvancedFiltersTest, ISStypeDef)
{
    advancedfilters::ISSfilterQ3Df iss;
}
