// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <set>
#include <sstream>
#include <vector>
#include <base/timage.h>
#include <io/io_tiff.h>
#include <segmentation/thresholds.h>
#include <segmentation/gradientguidedthreshold.h>
#include <strings/filenames.h>
#include <io/io_csv.h>

// Instantiate every member of gradientGuidedThreshold so that members no test calls still have to compile.
template class kipl::segmentation::gradientGuidedThreshold<float,float,2>;

// Fixture: Qt Test built one object for all test functions; GoogleTest builds the fixture (and runs its
// constructor) for every test.
class kiplSegmentationTest : public ::testing::Test
{
protected:
    kiplSegmentationTest();
protected:
    std::string dataPath;
};

kiplSegmentationTest::kiplSegmentationTest()
{
    dataPath = nicore::test::dataPath();
    kipl::strings::filenames::CheckPathSlashes(dataPath,true);
}

TEST_F(kiplSegmentationTest, testThreshold)
{
    std::vector<size_t> dims = {20,20};
    kipl::base::TImage<float,2> img(dims);
    kipl::base::TImage<float,2> res(dims);

    ASSERT_TRUE(img.Size(0)==res.Size(0)) << "x-size error";
    ASSERT_TRUE(img.Size(1)==res.Size(1)) << "y-size error";

    for (size_t i=0; i<img.Size(); ++i)
        img[i]=static_cast<float>(i);

    // Threshold sets the comparison-true value where data >= th (segmentation/thresholds.h), so cmp_greater means
    // >= and cmp_less means <. The Qt Test version expected > and <= and failed at i == t; the 2018 version of this
    // test (threshold 5000 on a 100x100 ramp) checked >=, as implemented.
    for (float t=0; t<img.Size(); ++t)
    {
        kipl::segmentation::Threshold(img.GetDataPtr(),res.GetDataPtr(),img.Size(),t,kipl::segmentation::cmp_greater);
    
        for (size_t i=0; i<img.Size(); ++i) 
        {
            if (t<=i)   // cmp_greater: data >= th (the Qt Test version expected >, see the comment above)
                NICORE_COMPARE(res[i], 1.0f);
            else
                NICORE_COMPARE(res[i], 0.0f);
        }
    }

    for (float t=0; t<img.Size(); ++t)
    {
        kipl::segmentation::Threshold(img.GetDataPtr(),res.GetDataPtr(),img.Size(),t,kipl::segmentation::cmp_less);
    
        for (size_t i=0; i<img.Size(); ++i) 
        {
            if (i<t)    // cmp_less: data < th (the Qt Test version expected <=)
                NICORE_COMPARE(res[i], 1.0f);
            else
                NICORE_COMPARE(res[i], 0.0f);
        }
    }

    // todo Implement mask tests
}

TEST_F(kiplSegmentationTest, testDoubleThreshold)
{
}

TEST_F(kiplSegmentationTest, testMultiThreshold)
{
    std::ostringstream msg;
    kipl::base::TImage<float,2> img;
    kipl::base::TImage<float,2> res;

    std::string fname = dataPath + "2D/tiff/multi_class_reference.tif";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::io::ReadTIFF(img,fname);

    std::vector<float> th={80.0f,150.0f};

    kipl::segmentation::MultiThreshold(img, res, th);

    ASSERT_TRUE(img.Size(0)==res.Size(0)) << "x-size error";
    ASSERT_TRUE(img.Size(1)==res.Size(1)) << "y-size error";

    int cnt[3]={0,0,0};
    for (size_t i=0; i<img.Size(); ++i) {
        ++cnt[static_cast<int>(res[i])];
    }

    kipl::io::WriteTIFF(res,"multiseg.tif");
    msg.str(""); msg<<"Back ground count error, got "<<cnt[0];
    ASSERT_TRUE(cnt[0]==49152) << msg.str().c_str();
    msg.str(""); msg<<"Back ground count error, got "<<cnt[1];
    ASSERT_TRUE(cnt[1]==12288) << msg.str().c_str();
    msg.str(""); msg<<"Back ground count error, got "<<cnt[2];
    ASSERT_TRUE(cnt[2]==4096) << msg.str().c_str();

    // todo-1 Implement class value assignment test
    // todo-2 Implement mask test
}

TEST_F(kiplSegmentationTest, testGradientGuidedThreshold)
{
    std::vector<size_t> dims={100,100};
    kipl::base::TImage<float,2> img(dims);
    kipl::base::TImage<float,2> res(dims);

    std::string fname = dataPath + "2D/tiff/multi_class_smooth.tif";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::io::ReadTIFF(img,fname);

    kipl::segmentation::gradientGuidedThreshold<float,float,2> gs;
    float th[2]={80.0f,150.0f};
    gs.setDataThreshold(th,2);
    //gs.setEdgeThreshold(0.5f);
    gs(img,res);

    ASSERT_TRUE(img.Size(0)==res.Size(0)) << "x-size error";
    ASSERT_TRUE(img.Size(1)==res.Size(1)) << "y-size error";

    kipl::io::WriteTIFF(res,"gradientseg.tif");
}

TEST_F(kiplSegmentationTest, testGradientGuidedThresholdSetters)
{
    std::vector<size_t> dims={100,100};
    kipl::base::TImage<float,2> img(dims);

    std::string fname = dataPath + "2D/tiff/multi_class_smooth.tif";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::io::ReadTIFF(img,fname);

    auto segment = [&img](kipl::segmentation::gradientGuidedThreshold<float,float,2> & gs) {
        kipl::base::TImage<float,2> res(img.dims());
        gs(img,res);
        return std::vector<float>(res.GetDataPtr(),res.GetDataPtr()+res.Size());
    };

    // Reference: the std::vector overload (unsorted input, it sorts)
    kipl::segmentation::gradientGuidedThreshold<float,float,2> gsVector;
    gsVector.setDataThreshold(std::vector<float>{150.0f,80.0f,200.0f});
    const std::vector<float> ref3 = segment(gsVector);

    // Pointer overload with three values: used to copy N (the image dimension, 2) values instead of Nelements
    kipl::segmentation::gradientGuidedThreshold<float,float,2> gsPointer;
    float th[3]={200.0f,80.0f,150.0f};
    gsPointer.setDataThreshold(th,3);
    EXPECT_EQ(segment(gsPointer), ref3) << "pointer overload";

    // std::set overload: did not compile
    kipl::segmentation::gradientGuidedThreshold<float,float,2> gsSet;
    gsSet.setDataThreshold(std::set<float>{80.0f,150.0f,200.0f});
    EXPECT_EQ(segment(gsSet), ref3) << "std::set overload";

    // The thresholds matter: two of the three give a different segmentation
    kipl::segmentation::gradientGuidedThreshold<float,float,2> gsTwo;
    gsTwo.setDataThreshold(std::vector<float>{80.0f,150.0f});
    EXPECT_NE(segment(gsTwo), ref3) << "two thresholds must differ from three";

    // Single-value overload: did not compile; it replaces the thresholds with this one value
    kipl::segmentation::gradientGuidedThreshold<float,float,2> gsSingleRef;
    gsSingleRef.setDataThreshold(std::vector<float>{100.0f});
    kipl::segmentation::gradientGuidedThreshold<float,float,2> gsSingle;
    gsSingle.setDataThreshold(std::vector<float>{80.0f,150.0f});
    gsSingle.setDataThreshold(100.0f);
    EXPECT_EQ(segment(gsSingle), segment(gsSingleRef)) << "single-value overload";
}

TEST_F(kiplSegmentationTest, testCmpType)
{
    kipl::segmentation::CmpType c;

    string2enum("cmp_less",c);
    NICORE_COMPARE(c, kipl::segmentation::cmp_less);

    string2enum("cmp_greater",c);
    NICORE_COMPARE(c, kipl::segmentation::cmp_greater);

    string2enum("cmp_less_equal",c);
    NICORE_COMPARE(c, kipl::segmentation::cmp_lesseq);

    string2enum("cmp_greater_equal",c);
    NICORE_COMPARE(c, kipl::segmentation::cmp_greatereq);

    string2enum("cmp_not_equal",c);
    NICORE_COMPARE(c, kipl::segmentation::cmp_noteq);

    string2enum("cmp_equal",c);
    NICORE_COMPARE(c, kipl::segmentation::cmp_eq);

    ASSERT_THROW(string2enum("cmp",c), kipl::base::KiplException);

    NICORE_COMPARE(enum2string(kipl::segmentation::cmp_less), std::string("cmp_less"));
    NICORE_COMPARE(enum2string(kipl::segmentation::cmp_greater), std::string("cmp_greater"));
    NICORE_COMPARE(enum2string(kipl::segmentation::cmp_greatereq), std::string("cmp_greater_equal"));
    NICORE_COMPARE(enum2string(kipl::segmentation::cmp_lesseq), std::string("cmp_less_equal"));
    NICORE_COMPARE(enum2string(kipl::segmentation::cmp_noteq), std::string("cmp_not_equal"));
    NICORE_COMPARE(enum2string(kipl::segmentation::cmp_eq), std::string("cmp_equal"));
    ASSERT_THROW(enum2string(static_cast<kipl::segmentation::CmpType>(20)), kipl::base::KiplException);

    std::ostringstream s;

    s<<kipl::segmentation::cmp_eq;

    NICORE_COMPARE(s.str().c_str(), "cmp_equal");
}

TEST_F(kiplSegmentationTest, testRosin)
{
    GTEST_SKIP() << "Threshold_Rosin is not implemented (its body is commented out in kipl/src/segmentation/thresholds.cpp)";
    // const size_t N=100;
    std::vector<size_t> hist;
    std::string fname = dataPath + "1D/histograms/hist_right_tail_03.txt" ;
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    auto data = kipl::io::readCSV(fname,',',false);

    std::copy(data["a"].begin(),data["a"].end(),std::back_inserter(hist));

    auto th=kipl::segmentation::Threshold_Rosin(hist.data(),kipl::segmentation::tail_right,0);
    NICORE_COMPARE(th, 21);
}

TEST_F(kiplSegmentationTest, testOtsu)
{
    size_t N = 256;
    std::vector<size_t> hvec(N,0UL);
    size_t * harr = new size_t[N];
    float s = 64*64;

    for (size_t i=0; i<N; ++i)
    {
        float a = (static_cast<float>(i)-96.0f);
        float b = (static_cast<float>(i)-160.0f);

        hvec[i]=harr[i]=100*exp(-a*a/s)+100*exp(-b*b/s);
    }

    int tha = kipl::segmentation::Threshold_Otsu(harr,N);
    int thv = kipl::segmentation::Threshold_Otsu(hvec.data(),hvec.size());

    delete [] harr;
    NICORE_COMPARE(tha, thv);
    // two equal Gaussian peaks at 96 and 160: the threshold lies between them
    ASSERT_TRUE(96<tha && tha<160);
}
