// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

//<LICENSE>

#include <sstream>
#include <iostream>
#include <map>
#include <memory>
#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <string>
#include <vector>
#include <base/timage.h>
#include <io/io_fits.h>
#include <io/io_tiff.h>
#include <io/io_csv.h>

#include <averageimage.h>
#include <piercingpointestimator.h>
#include <PolynomialCorrection.h>
#include <projectionfilter.h>
#include <ImagingException.h>
#include <StripeFilter.h>
#include <ReferenceImageCorrection.h>
#include <ReplaceUnderexposed.h>
#include <tomocenter.h>

// PixelInfo and the MorphSpotClean tests were identical copies of those in tSpotCleaners (same code, same
// TestData image) and are only kept there.

// Fixture: Qt Test built one object for all test functions; GoogleTest builds the fixture (and runs its
// constructor) for every test.
class TestImagingAlgorithms : public ::testing::Test
{
protected:
    TestImagingAlgorithms();
protected:
    std::string dataPath;
};

TestImagingAlgorithms::TestImagingAlgorithms() 
{
    dataPath = nicore::test::dataPath();
    
    kipl::strings::filenames::CheckPathSlashes(dataPath,true);
}

TEST_F(TestImagingAlgorithms, AverageImage_Enums)
{

    std::string key;
    key = enum2string(ImagingAlgorithms::eAverageImageMethod::Average);
    NICORE_COMPARE(key, std::string("ImageAverage"));
    NICORE_COMPARE(enum2string(ImagingAlgorithms::eAverageImageMethod::Sum), std::string("ImageSum"));
    NICORE_COMPARE(enum2string(ImagingAlgorithms::eAverageImageMethod::Median), std::string("ImageMedian"));
    NICORE_COMPARE(enum2string(ImagingAlgorithms::eAverageImageMethod::WeightedAverage), std::string("ImageWeightedAverage"));
    NICORE_COMPARE(enum2string(ImagingAlgorithms::eAverageImageMethod::MADWeightedAverage), std::string("ImageMADWeightedAverage"));
    NICORE_COMPARE(enum2string(ImagingAlgorithms::eAverageImageMethod::Min), std::string("ImageMin"));
    NICORE_COMPARE(enum2string(ImagingAlgorithms::eAverageImageMethod::Max), std::string("ImageMax"));

    ImagingAlgorithms::eAverageImageMethod e;
    string2enum("ImageAverage",e);
    NICORE_COMPARE(e, ImagingAlgorithms::eAverageImageMethod::Average);
    string2enum("ImageSum",e);
    NICORE_COMPARE(e, ImagingAlgorithms::eAverageImageMethod::Sum);
    string2enum("ImageMedian",e);
    NICORE_COMPARE(e, ImagingAlgorithms::eAverageImageMethod::Median);
    string2enum("ImageWeightedAverage",e);
    NICORE_COMPARE(e, ImagingAlgorithms::eAverageImageMethod::WeightedAverage);
    string2enum("ImageMADWeightedAverage",e);
    NICORE_COMPARE(e, ImagingAlgorithms::eAverageImageMethod::MADWeightedAverage);
    string2enum("ImageMin",e);
    NICORE_COMPARE(e, ImagingAlgorithms::eAverageImageMethod::Min);
    string2enum("ImageMax",e);
    NICORE_COMPARE(e, ImagingAlgorithms::eAverageImageMethod::Max);
}

TEST_F(TestImagingAlgorithms, AverageImage_Processing)
{
    ImagingAlgorithms::AverageImage avg;

    std::vector<size_t> dims={11,11,5};

    kipl::base::TImage<float,3> stack(dims);
    kipl::base::TImage<float,2> res(dims);

    for (size_t i=0; i<dims[2]; i++) {
        float *pStack=stack.GetLinePtr(0,i);
        for (size_t j=0; j<res.Size(); j++)
        {
            pStack[j]=i+1;
        }
    }

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::Sum);
    float r0=res[0];
    NICORE_COMPARE(r0, 15.0f);

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::Average);
    r0=res[0];
    NICORE_COMPARE(r0, 3.0f);

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::WeightedAverage);
    r0=res[0];
    NICORE_COMPARE(r0, 3.0f);

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::MADWeightedAverage);
    r0=res[0];
    NICORE_COMPARE(r0, 3.0f);

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::Median);
    r0=res[0];
    NICORE_COMPARE(r0, 3.0f);

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::Min);
    r0=res[0];
    NICORE_COMPARE(r0, 1.0f);

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::Max);
    r0=res[0];
    NICORE_COMPARE(r0, 5.0f);
}

TEST_F(TestImagingAlgorithms, AverageImage_ProcessingWeights)
{
    ImagingAlgorithms::AverageImage avg;

    std::vector<size_t> dims={11,11,5};

    kipl::base::TImage<float,3> stack(dims);
    kipl::base::TImage<float,2> res(dims);
    std::vector<float> w(dims[2]);
    for (size_t i=0; i<dims[2]; i++) {
        float *pStack=stack.GetLinePtr(0,i);
        for (size_t j=0; j<res.Size(); j++)
        {
            pStack[j]=i+1;
        }
        w[i]=static_cast<float>(i+1);
    }

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::Sum,w);
    float r0=res[0];
    NICORE_COMPARE(r0, 55.0f);

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::Average,w);
    r0=res[0];
    NICORE_COMPARE(r0, 11.0f);

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::WeightedAverage,w);
    r0=res[0];
    NICORE_COMPARE(r0, 11.0f);

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::MADWeightedAverage,w);
    r0=res[0];
    NICORE_COMPARE(r0, 9.0f);

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::Median,w);
    r0=res[0];
    NICORE_COMPARE(r0, 9.0f);

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::Min,w);
    r0=res[0];
    NICORE_COMPARE(r0, 1.0f);

    res=avg(stack,ImagingAlgorithms::eAverageImageMethod::Max,w);
    r0=res[0];
    NICORE_COMPARE(r0, 25.0f);
}

// neutronimaging/imagingsuite#819: weights that are not finite. Images with many counts and little noise, as open beam
// images: the rounding error of the local standard deviation was larger than the deviation, the result NaN.
TEST_F(TestImagingAlgorithms, AverageImage_WeightedHighCounts)
{
    ImagingAlgorithms::AverageImage avg;
    const std::vector<size_t> dims={100,100,5};
    const size_t N=dims[0]*dims[1];

    for (float level : {100.0f,10000.0f,60000.0f})
        for (float noise : {0.5f,5.0f})
        {
            SCOPED_TRACE("level "+std::to_string(level)+", noise "+std::to_string(noise));
            std::mt19937 generator(1);
            std::normal_distribution<float> normal(0.0f,noise);
            kipl::base::TImage<float,3> stack(dims);
            for (size_t i=0; i<stack.Size(); ++i)
                stack[i]=std::round(level+normal(generator));

            auto weighted=avg(stack,ImagingAlgorithms::eAverageImageMethod::WeightedAverage);
            auto average =avg(stack,ImagingAlgorithms::eAverageImageMethod::Average);
            double errorWeighted=0.0, errorAverage=0.0;
            size_t notFinite=0;
            for (size_t i=0; i<N; ++i)
            {
                notFinite+=std::isfinite(weighted[i]) ? 0UL : 1UL;
                errorWeighted+=std::pow(weighted[i]-level,2.0);
                errorAverage +=std::pow(average[i]-level,2.0);
            }
            EXPECT_EQ(notFinite,0UL);
            // All images have the same noise: as good as the average
            EXPECT_LT(std::sqrt(errorWeighted),1.05*std::sqrt(errorAverage));
        }
}

// The noisier images get less weight, independent of the gray level
TEST_F(TestImagingAlgorithms, AverageImage_WeightedNoisyImage)
{
    ImagingAlgorithms::AverageImage avg;
    const std::vector<size_t> dims={100,100,5};
    const size_t N=dims[0]*dims[1];
    std::vector<double> errors;

    for (float level : {0.0f,60000.0f})
    {
        std::mt19937 generator(1);
        std::normal_distribution<float> normal(0.0f,1.0f);
        kipl::base::TImage<float,3> stack(dims);
        for (size_t i=0; i<stack.Size(); ++i)
            stack[i]=level+std::round(normal(generator)*(i<N ? 100.0f : 5.0f));

        auto weighted=avg(stack,ImagingAlgorithms::eAverageImageMethod::WeightedAverage);
        auto average =avg(stack,ImagingAlgorithms::eAverageImageMethod::Average);
        double errorWeighted=0.0, errorAverage=0.0;
        for (size_t i=0; i<N; ++i)
        {
            errorWeighted+=std::pow(weighted[i]-level,2.0);
            errorAverage +=std::pow(average[i]-level,2.0);
        }
        EXPECT_LT(std::sqrt(errorWeighted),0.3*std::sqrt(errorAverage));
        errors.push_back(std::sqrt(errorWeighted/N));
    }
    EXPECT_NEAR(errors[0],errors[1],0.01*errors[0]);
}

// An image without local variation is weighted like the least noisy one, as in the MAD weighted average
TEST_F(TestImagingAlgorithms, AverageImage_WeightedConstantImages)
{
    ImagingAlgorithms::AverageImage avg;
    const std::vector<size_t> dims={20,20,5};
    const size_t pos=10*20+10;

    kipl::base::TImage<float,3> stack(dims);
    std::fill_n(stack.GetDataPtr(),stack.Size(),0.0f);
    stack[pos]=1000.0f; // a spot in one of five empty dark images

    auto res=avg(stack,ImagingAlgorithms::eAverageImageMethod::WeightedAverage);
    EXPECT_LE(res[pos],200.001f); // not more than the average
    EXPECT_FLOAT_EQ(res[0],0.0f);
}

TEST_F(TestImagingAlgorithms, AverageImage_NotFinitePixels)
{
    ImagingAlgorithms::AverageImage avg;
    const std::vector<size_t> dims={20,20,5};
    const size_t N=dims[0]*dims[1];
    const size_t pos=10*20+10;
    const float nan=std::numeric_limits<float>::quiet_NaN();
    const float inf=std::numeric_limits<float>::infinity();

    std::mt19937 generator(1);
    std::normal_distribution<float> normal(100.0f,1.0f);
    kipl::base::TImage<float,3> stack(dims);
    for (size_t i=0; i<stack.Size(); ++i)
        stack[i]=normal(generator);

    stack[pos]=nan;
    stack[pos+N]=inf;
    for (size_t j=0; j<dims[2]; ++j)
        stack[j*N]=nan; // no image has a value here

    for (auto method : {ImagingAlgorithms::eAverageImageMethod::WeightedAverage,
                        ImagingAlgorithms::eAverageImageMethod::MADWeightedAverage})
    {
        SCOPED_TRACE(enum2string(method));
        auto res=avg(stack,method);
        EXPECT_FALSE(std::isfinite(res[0]));
        for (size_t i=1; i<N; ++i)
            ASSERT_NEAR(res[i],100.0f,4.0f) << "pixel " << i;
    }
}

TEST_F(TestImagingAlgorithms, AverageImage_WindowSize)
{
    ImagingAlgorithms::AverageImage avg;
    const std::vector<size_t> dims={50,50,3};
    std::mt19937 generator(1);
    std::normal_distribution<float> normal(100.0f,1.0f);
    kipl::base::TImage<float,3> stack(dims);
    for (size_t i=0; i<stack.Size(); ++i)
        stack[i]=normal(generator);

    auto res5=avg(stack,ImagingAlgorithms::eAverageImageMethod::WeightedAverage);
    avg.setWindowSize(9);
    auto res9=avg(stack,ImagingAlgorithms::eAverageImageMethod::WeightedAverage);
    size_t differences=0;
    for (size_t i=0; i<res5.Size(); ++i)
        differences+=res5[i]!=res9[i] ? 1UL : 0UL;
    EXPECT_GT(differences,res5.Size()/2);

    // One pixel has no deviation: plain average
    avg.setWindowSize(1);
    auto res1=avg(stack,ImagingAlgorithms::eAverageImageMethod::WeightedAverage);
    auto average=avg(stack,ImagingAlgorithms::eAverageImageMethod::Average);
    for (size_t i=0; i<res1.Size(); ++i)
        ASSERT_NEAR(res1[i],average[i],1.0e-4f);
}

TEST_F(TestImagingAlgorithms, PiercingPoint_Processing)
{
    GTEST_SKIP() << "Test is not implemented";

    std::vector<size_t> dims={386,256};
    kipl::base::TImage<float,2> img(dims);

    float a =  80800.0f; //220*220+180*180;
    float b = -220.0f;
    float c = -180.0f;
    float d =  0.0f;
    float e =  0.5f;
    float f =  0.75f;

    int i=0;
    for (float y=0.0f; y<256.0f; ++y) {
        for (float x=0.0f; x<386.0f; ++x, ++i) {
            img[i]=-(a+b*x+c*y+d*x*y+e*x*x+f*y*y);
        }
    }

//    kipl::io::WriteTIFF(img,"/Users/kaestner/repos/lib/sq.tif",kipl::base::Float32);

    // ImagingAlgorithms::PiercingPointEstimator pe;

    // pair<float,float> pos=pe(img);

//    std::ostringstream msg;
//    msg<<"pos=("<<pos.first<<", "<<pos.second<<")";
//    ASSERT_TRUE(pos.first==220.0f) << msg.str().c_str();
//    ASSERT_TRUE(pos.second==120.0f) << msg.str().c_str();
}

TEST_F(TestImagingAlgorithms, piercingPointExperiment)
{
    GTEST_SKIP() << "Skipping time consuming test";
    kipl::base::TImage<float,2> ob;
    kipl::base::TImage<float,2> dc;
#ifndef DEBUG
    kipl::io::ReadTIFF(ob,"../imagingsuite/frameworks/tomography/data/cbct/ob_3s_5fps_60kV_150uA_00001.tif");
    kipl::io::ReadTIFF(dc,"../imagingsuite/frameworks/tomography/data/cbct/dc_3s_5fps_00001.tif");
#else
    kipl::io::ReadTIFF(ob,"../../imagingsuite/frameworks/tomography/data/cbct/ob_3s_5fps_60kV_150uA_00001.tif");
    kipl::io::ReadTIFF(dc,"../../imagingsuite/frameworks/tomography/data/cbct/dc_3s_5fps_00001.tif");
#endif
    ImagingAlgorithms::PiercingPointEstimator pe;

    pair<float,float> pos0=pe(ob);
    pair<float,float> pos1=pe(ob,dc,false);

    ASSERT_TRUE(fabs(pos0.first-pos1.first)<3.0f);
    ASSERT_TRUE(fabs(pos0.second-pos1.second)<3.0f);

    // Gain correction
    //pair<float,float> pos2=pe(ob,dc,true);
}

TEST_F(TestImagingAlgorithms, PolynomialCorrection_init)
{
    ImagingAlgorithms::PolynomialCorrection pc;

    NICORE_COMPARE(pc.polynomialOrder(), 3);

    auto vec = pc.coefficients();

    NICORE_COMPARE(vec.size(), 4UL);
    NICORE_COMPARE(vec[0], 0.0f);
    NICORE_COMPARE(vec[1], 0.879f);
    NICORE_COMPARE(vec[2], 0.0966f);
    NICORE_COMPARE(vec[3], 0.0998f);
}

TEST_F(TestImagingAlgorithms, PolynomialCorrection_numeric)
{
    float c[]={1.0f,0.5f,0.2f,0.1f,0.05f,0.02f,0.01f,0.005f,0.002f,0.001f,0.0005f};

    ImagingAlgorithms::PolynomialCorrection pc;
    const int N=5;
    std::vector<float> val={0.0f,1.0f,2.0f,3.0f,4.0f};
    std::vector<float> result(N);

    for (size_t i=1; i<10; ++i)
    {

        pc.setup(c,static_cast<int>(i));
        std::vector<float> vec=pc.coefficients();

        NICORE_COMPARE(vec.size(), static_cast<size_t>(i+1));
        for (size_t j=0; j<(i+1); ++j)
            NICORE_COMPARE(vec[j], c[j]);

        result = pc.process(val);

        for (size_t k=0; k<N; ++k)
        {
            float sum=c[0];

            for (size_t j=1; j<(i+1); ++j)
                sum+= c[j]*std::pow(val[k],j);

            NICORE_COMPARE(result[k], sum);
        }
    }
}

TEST_F(TestImagingAlgorithms, ProjectionFilterParameters)
{
    ImagingAlgorithms::ProjectionFilter pf(nullptr);

    // Check defualt values
    NICORE_COMPARE(pf.filterType(), ImagingAlgorithms::ProjectionFilterHamming);
    NICORE_COMPARE(pf.order(), 1.0f);
    NICORE_COMPARE(pf.cutOff(), 0.5f);
    NICORE_COMPARE(pf.useBias(), true);
    NICORE_COMPARE(pf.biasWeight(), 0.1f);
    NICORE_COMPARE(pf.currentFFTSize(), 0UL);
    NICORE_COMPARE(pf.currentImageSize(), 0UL);
    NICORE_COMPARE(pf.paddingDoubler(), 2UL);

    auto params = pf.parameters();
    NICORE_COMPARE(params["filtertype"], std::string("Hamming"));
    NICORE_COMPARE(params["order"], std::string("1"));
    NICORE_COMPARE(params["cutoff"], std::string("0.5"));
    NICORE_COMPARE(params["usebias"], std::string("true"));
    NICORE_COMPARE(params["biasweight"], std::string("0.1"));
    NICORE_COMPARE(params["paddingdoubler"], std::string("2"));

    params["filtertype"]     = "Parzen";
    params["order"]          = "2";
    params["cutoff"]         = "0.4";
    params["usebias"]        = "false";
    params["biasweight"]     = "0.3";
    params["paddingdoubler"] = "1";

    pf.setParameters(params);

    NICORE_COMPARE(pf.filterType(), ImagingAlgorithms::ProjectionFilterParzen);
    NICORE_COMPARE(pf.order(), 2.0f);
    NICORE_COMPARE(pf.cutOff(), 0.4f);
    NICORE_COMPARE(pf.useBias(), false);
    NICORE_COMPARE(pf.biasWeight(), 0.3f);
    NICORE_COMPARE(pf.paddingDoubler(), 1UL);

    pf.setFilter(ImagingAlgorithms::ProjectionFilterSheppLogan,0.4f);
    NICORE_COMPARE(pf.filterType(), ImagingAlgorithms::ProjectionFilterSheppLogan);
    NICORE_COMPARE(pf.order(), 0.0f);
    NICORE_COMPARE(pf.cutOff(), 0.4f);

    pf.setFilter(ImagingAlgorithms::ProjectionFilterButterworth,0.5f,3.0f);
    NICORE_COMPARE(pf.filterType(), ImagingAlgorithms::ProjectionFilterButterworth);
    NICORE_COMPARE(pf.order(), 3.0f);
    NICORE_COMPARE(pf.cutOff(), 0.5f);

    ASSERT_THROW(pf.setFilter(ImagingAlgorithms::ProjectionFilterButterworth,1.0f,3.0f), ImagingException);
    ASSERT_THROW(pf.setFilter(ImagingAlgorithms::ProjectionFilterButterworth,-1.0f,3.0f), ImagingException);
}

TEST_F(TestImagingAlgorithms, ProjectionFilterProcessing)
{
    kipl::base::TImage<float,2> sino;
#ifdef DEBUG
    kipl::io::ReadTIFF(sino,dataPath+"2D/tiff/woodsino_0200.tif");
#else
    kipl::io::ReadTIFF(sino,dataPath+"2D/tiff/woodsino_0200.tif");
#endif

    ImagingAlgorithms::ProjectionFilter pf(nullptr);

    pf.process(sino);

    kipl::io::WriteTIFF(sino,"projfilt_result.tif",kipl::base::Float32);
    NICORE_COMPARE(pf.currentFFTSize(), 2048UL);
    NICORE_COMPARE(pf.currentImageSize(), sino.Size(0));
}

TEST_F(TestImagingAlgorithms, ProjectionFilterPadding)
{
//    kipl::base::TImage<float,2> sino;
//#ifdef DEBUG
//    kipl::io::ReadTIFF(sino,dataPath+"2D/tiff/woodsino_0200.tif");
//#else
//    kipl::io::ReadTIFF(sino,dataPath+"2D/tiff/woodsino_0200.tif");
//#endif

//    ImagingAlgorithms::ProjectionFilter pf(nullptr);
//    kipl::base::TImage<float,2> tmp=sino;
//    tmp.Clone();

//    pf.process(tmp);

//    pf.pad(sino.GetLinePtr(0), sino.Size(0), float *pDest, const size_t nDestLen);

//    kipl::io::WriteTIFF(sino,"projfilt_result.tif",kipl::base::Float32);
//    NICORE_COMPARE(pf.currentFFTSize(), 2048UL);
//    NICORE_COMPARE(pf.currentImageSize(), sino.Size(0));
}

TEST_F(TestImagingAlgorithms, StripeFilterParameters)
{
   kipl::base::TImage<float,2> sino;
#ifdef DEBUG
   kipl::io::ReadTIFF(sino,dataPath+"2D/tiff/woodsino_0200.tif");
#else
   kipl::io::ReadTIFF(sino,dataPath+"2D/tiff/woodsino_0200.tif");
#endif
   ImagingAlgorithms::StripeFilter sf(sino.dims(),"daub17",4,0.21f);
   NICORE_COMPARE(static_cast<size_t>(sf.dims()[0]), sino.Size(0));
   NICORE_COMPARE(static_cast<size_t>(sf.dims()[1]), sino.Size(1));
   NICORE_COMPARE(sf.sigma(), 0.21f);
   NICORE_COMPARE(sf.decompositionLevels(), 4);
   std::vector<size_t> dims={sino.Size(0),sino.Size(1)};
   NICORE_COMPARE(sf.checkDims(dims), true);
   dims[0]--;
   ASSERT_THROW(sf.checkDims(dims), ImagingException);
   dims[1]--;
   ASSERT_THROW(sf.checkDims(dims), ImagingException);
   dims[0]++;
   ASSERT_THROW(sf.checkDims(dims), ImagingException);

   std::vector<int> dims2={static_cast<int>(sino.Size(0)), static_cast<int>(sino.Size(1))};

   ImagingAlgorithms::StripeFilter sf2(dims2,"daub17",4,0.21f);
   NICORE_COMPARE(static_cast<size_t>(sf2.dims()[0]), sino.Size(0));
   NICORE_COMPARE(static_cast<size_t>(sf2.dims()[1]), sino.Size(1));
   NICORE_COMPARE(sf2.sigma(), 0.21f);
   NICORE_COMPARE(sf2.decompositionLevels(), 4);
   dims[0]=sino.Size(0);
   dims[1]=sino.Size(1);
   NICORE_COMPARE(sf2.checkDims(dims), true);
   dims[0]--;
   ASSERT_THROW(sf2.checkDims(dims), ImagingException);
   dims[1]--;
   ASSERT_THROW(sf2.checkDims(dims), ImagingException);
   dims[0]++;
   ASSERT_THROW(sf2.checkDims(dims), ImagingException);
}

TEST_F(TestImagingAlgorithms, StripeFilterProcessing2D)
{
    kipl::base::TImage<float,2> sino;

    std::string fname = dataPath+"2D/tiff/woodsino_0200.tif";
    kipl::strings::filenames::CheckPathSlashes(fname,false);

    kipl::io::ReadTIFF(sino,fname);

    ImagingAlgorithms::StripeFilter sf(sino.dims(),"daub17",4,0.21f);

    sf.process(sino);
}

TEST_F(TestImagingAlgorithms, RefImgCorrection_Initialization)
{
    ImagingAlgorithms::ReferenceImageCorrection bb;
}

TEST_F(TestImagingAlgorithms, RefImgCorrection_enums)
{
    std::map<std::string, ImagingAlgorithms::ReferenceImageCorrection::eMaskCreationMethod> strmap;
    strmap["otsumask"]                = ImagingAlgorithms::ReferenceImageCorrection::otsuMask;
    strmap["manuallythresholdedmask"] = ImagingAlgorithms::ReferenceImageCorrection::manuallyThresholdedMask;
    strmap["userdefinedmask"]         = ImagingAlgorithms::ReferenceImageCorrection::userDefinedMask;
    strmap["referencefreemask"]       = ImagingAlgorithms::ReferenceImageCorrection::referenceFreeMask;

    ImagingAlgorithms::ReferenceImageCorrection::eMaskCreationMethod em;
    for (auto & item : strmap)
    {
        NICORE_COMPARE(item.first, enum2string(item.second));
        string2enum(item.first,em);
        NICORE_COMPARE(item.second, em);
    }
    em=static_cast<ImagingAlgorithms::ReferenceImageCorrection::eMaskCreationMethod>(9999);
    ASSERT_THROW(enum2string(em), ImagingException);
    ASSERT_THROW(string2enum("flipfolp",em), ImagingException);
}

// Correction of a projection with several blocks of pixels (ReferenceImageCorrection processes blocks in parallel).
// Compared with the formulas of the correction, for all kinds of black body correction.
TEST_F(TestImagingAlgorithms, RefImgCorrection_Values)
{
    using RefCorr = ImagingAlgorithms::ReferenceImageCorrection;

    const std::vector<size_t> dims = {500,300};
    const size_t N      = dims[0]*dims[1];
    const float doseOB  = 1100.0f;
    const float doseDC  = 100.0f;
    const float dose    = 900.0f;
    const float bbOB    = 40.0f;
    const float bbImg   = 30.0f;
    const float bbDose  = 20.0f;

    // Pixels without signal, not beside each other: at the borders of the image and of possible blocks
    const std::vector<size_t> dead = {0UL, 32767UL, 65536UL, 70007UL, 98304UL, N-1};

    enum class BB { none, polynomial, external };
    for (bool logarithm : {true, false})
    {
        for (BB bb : {BB::none, BB::polynomial, BB::external})
        {
            SCOPED_TRACE(testing::Message() << "logarithm " << logarithm << ", black body " << static_cast<int>(bb));

            kipl::base::TImage<float,2> ob(dims), dc(dims), img(dims), extOB(dims), extImg(dims);
            for (size_t i=0; i<N; ++i)
            {
                dc[i]  = 100.0f + static_cast<float>(i % 7);
                ob[i]  = 20000.0f + static_cast<float>(i % 1013);
                img[i] = 10000.0f + static_cast<float>(i % 997);
            }
            for (auto i : dead)
                img[i] = 0.0f;
            extOB  = bbOB;
            extImg = bbImg;

            std::vector<double> expected(N);
            const double obScatter  = bb==BB::none ? 0.0 : bbOB;
            const double imgScatter = bb==BB::none ? 0.0 : bbImg;
            // The dose of the scattered neutrons: from the interpolated images (polynomial) or given (external)
            const double obDose     = doseOB - doseDC - (bb==BB::none ? 0.0 : (bb==BB::polynomial ? bbOB  : bbDose));
            const double imgDose    = dose            - (bb==BB::none ? 0.0 : (bb==BB::polynomial ? bbImg : bbDose));
            for (size_t i=0; i<N; ++i)
            {
                const double transmission = ((img[i]-dc[i]-imgScatter)/imgDose)/((ob[i]-dc[i]-obScatter)/obDose);
                expected[i] = logarithm ? -std::log(transmission) : transmission;
            }

            RefCorr corr;
            corr.SetInterpolationMethod(RefCorr::Polynomial);
            corr.SetComputeMinusLog(logarithm);
            corr.SetPBvariante(true);
            corr.SetTau(1.0f);
            if (bb==BB::polynomial)
            {
                float angles[4] = {0.0f, 360.0f, 0.0f, 360.0f};
                float parOB[6]  = {bbOB,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
                float parImg[6] = {bbImg, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
                corr.SetAngles(angles,1,1);
                corr.SetDoseList({1.0f});
                corr.SetInterpParameters(parOB,parImg,1,1,RefCorr::Average);
            }
            if (bb==BB::external)
            {
                float d1 = bbDose, d2 = bbDose;
                corr.SetExternalBBimages(extOB,extImg,d1,d2);
            }
            corr.SetReferenceImages(&ob,&dc,bb==BB::polynomial,bb==BB::external,true,doseOB,doseDC,false,
                                    {0,0,dims[0],dims[1]},{0,0,50,50});

            kipl::base::TImage<float,3> stack(std::vector<size_t>{dims[0],dims[1],2UL});
            for (size_t z=0; z<2; ++z)
                std::copy_n(img.GetDataPtr(),N,stack.GetLinePtr(0,z));
            std::vector<float> doses = {dose, dose};
            // The second projection has the same black body parameters
            if (bb==BB::polynomial)
            {
                kipl::base::TImage<float,3> single(std::vector<size_t>{dims[0],dims[1],1UL});
                for (size_t z=0; z<2; ++z)
                {
                    std::copy_n(img.GetDataPtr(),N,single.GetDataPtr());
                    corr.Process(single,doses.data());
                    std::copy_n(single.GetDataPtr(),N,stack.GetLinePtr(0,z));
                }
            }
            else
                corr.Process(stack,doses.data());

            const float *res = stack.GetDataPtr();
            double maxDiff = 0.0;
            for (size_t i=0; i<N; ++i)
            {
                if (std::find(dead.begin(),dead.end(),i)==dead.end())
                    maxDiff = std::max(maxDiff,std::abs(static_cast<double>(res[i])-expected[i]));
                ASSERT_EQ(res[i],res[i+N]) << "pixel " << i << ": the second projection differs";
            }
            // Single precision, values up to 1.0; the logarithm is a sum of terms up to 10
            EXPECT_LT(maxDiff,5e-6);
            std::cout << "[measured] largest difference to the formula " << maxDiff << "\n";

            for (auto i : dead)
            {
                if (logarithm)  // replaced by the mean of the neighbours, all between 0.4 and 0.9
                {
                    EXPECT_GT(res[i],0.4f) << "pixel " << i;
                    EXPECT_LT(res[i],0.9f) << "pixel " << i;
                }
                else
                    EXPECT_EQ(res[i],0.0f) << "pixel " << i;
            }
        }
    }
}

// Copies share the threads: both must give the same result, also after the original is gone.
TEST_F(TestImagingAlgorithms, RefImgCorrection_Copy)
{
    using RefCorr = ImagingAlgorithms::ReferenceImageCorrection;

    const std::vector<size_t> dims = {400,300};
    kipl::base::TImage<float,2> ob(dims), dc(dims), img(dims);
    for (size_t i=0; i<img.Size(); ++i)
        img[i] = 5000.0f + static_cast<float>(i % 991);
    ob = 20000.0f;
    dc = 100.0f;

    auto original = std::make_unique<RefCorr>();
    original->SetReferenceImages(&ob,&dc,false,false,false,1100.0f,100.0f,false,{0,0,dims[0],dims[1]},{0,0,50,50});

    kipl::base::TImage<float,2> a(dims), b(dims);
    std::copy_n(img.GetDataPtr(),img.Size(),a.GetDataPtr());
    std::copy_n(img.GetDataPtr(),img.Size(),b.GetDataPtr());

    original->Process(a,900.0f);
    RefCorr copy = *original;
    original.reset();
    copy.Process(b,900.0f);

    for (size_t i=0; i<img.Size(); ++i)
        ASSERT_EQ(a[i],b[i]) << "pixel " << i;
}

// A projection without signal (e.g. closed shutter) has no pixel to repair the others from: Process must return,
// with the logarithm of the open beam dose in all pixels.
TEST_F(TestImagingAlgorithms, RefImgCorrection_NoSignal)
{
    using RefCorr = ImagingAlgorithms::ReferenceImageCorrection;

    const std::vector<size_t> dims = {60,40};
    kipl::base::TImage<float,2> ob(dims), dc(dims), img(dims);
    ob  = 20000.0f;
    dc  = 100.0f;
    img = 100.0f;

    RefCorr corr;
    corr.SetComputeMinusLog(true);
    corr.SetReferenceImages(&ob,&dc,false,false,false,1100.0f,100.0f,false,{0,0,dims[0],dims[1]},{0,0,10,10});
    corr.Process(img,900.0f);

    for (size_t i=0; i<img.Size(); ++i)
        ASSERT_NEAR(img[i],std::log(1000.0f),1e-5f) << "pixel " << i;
}

// Projections at 0 and 180 degrees of a spot 8 pixels from the axis; the axis is at center-tan(tilt)*(y-pivot), as pixel index
static std::pair<kipl::base::TImage<float,2>,kipl::base::TImage<float,2>>
centerProjections(size_t cols, size_t rows, double center, double tilt = 0.0, double pivot = 0.0)
{
    kipl::base::TImage<float,2> p0({cols,rows}), p180({cols,rows});
    for (size_t y=0; y<rows; ++y)
    {
        const double axis = center-std::tan(tilt*std::acos(-1.0)/180.0)*(static_cast<double>(y)-pivot);
        for (size_t x=0; x<cols; ++x)
        {
            const double d = static_cast<double>(x)-axis;
            p0[y*cols+x]   = static_cast<float>(std::exp(-0.02*(d-8.0)*(d-8.0)));
            p180[y*cols+x] = static_cast<float>(std::exp(-0.02*(d+8.0)*(d+8.0)));
        }
    }
    return {p0,p180};
}

TEST_F(TestImagingAlgorithms, TomoCenter_Position)
{
    using ImagingAlgorithms::TomoCenter;
    for (auto method : {TomoCenter::leastSquare, TomoCenter::correlation})
        for (size_t cols : {180UL,181UL})
            for (double axis : {80.0,89.5,90.0,97.5})
            {
                SCOPED_TRACE("method "+std::to_string(method)+", width "+std::to_string(cols)+", axis "+std::to_string(axis));
                auto [p0,p180] = centerProjections(cols,20UL,axis);
                TomoCenter estimator;
                double center = 0.0, tilt = 0.0, pivot = 0.0;
                estimator.estimate(p0,p180,method,{0UL,0UL,cols,20UL},false,center,tilt,pivot);
                EXPECT_NEAR(center,axis,1.0e-9); // The matches are whole pixels, i.e. half pixels for the axis

                // Relative to the ROI
                estimator.estimate(p0,p180,method,{10UL,5UL,cols,15UL},false,center,tilt,pivot);
                EXPECT_NEAR(center,axis-10.0,1.0e-9);
            }
}

TEST_F(TestImagingAlgorithms, TomoCenter_Tilt)
{
    using ImagingAlgorithms::TomoCenter;
    const double tanTo = std::acos(-1.0)/180.0;
    for (auto method : {TomoCenter::leastSquare, TomoCenter::correlation})
        for (double tilt : {-2.0,0.0,1.0})
        {
            SCOPED_TRACE("method "+std::to_string(method)+", tilt "+std::to_string(tilt));
            auto [p0,p180] = centerProjections(200UL,200UL,95.0,tilt,60.0);
            TomoCenter estimator;
            estimator.setFraction(1.0);
            double center = 0.0, angle = 0.0, pivot = 0.0;
            estimator.estimate(p0,p180,method,{0UL,0UL,200UL,200UL},true,center,angle,pivot);
            EXPECT_NEAR(angle,tilt,0.05);
            for (double y : {0.0,100.0,199.0})
            {
                const double axis = 95.0-std::tan(tilt*tanTo)*(y-60.0);
                EXPECT_NEAR(center-std::tan(angle*tanTo)*(y-pivot),axis,0.2) << "line " << y;
                EXPECT_NEAR(estimator.center(y),axis,0.2) << "line " << y;
            }
        }
}

// A wide sample with strong signal on one side: the plain product of the lines has its maximum elsewhere
TEST_F(TestImagingAlgorithms, TomoCenter_StrongSignalOnOneSide)
{
    using ImagingAlgorithms::TomoCenter;
    const size_t cols = 240UL, rows = 4UL;
    const double axis = 118.5;
    const auto sample = [](double x) { return (std::abs(x)<70.0 ? 1.0+0.012*x : 0.0)+0.3*std::exp(-0.05*(x-10.0)*(x-10.0)); };
    kipl::base::TImage<float,2> p0({cols,rows}), p180({cols,rows});
    for (size_t i=0; i<p0.Size(); ++i)
    {
        p0[i]   = static_cast<float>(sample(static_cast<double>(i%cols)-axis));
        p180[i] = static_cast<float>(sample(axis-static_cast<double>(i%cols)));
    }
    for (auto method : {TomoCenter::leastSquare, TomoCenter::correlation})
    {
        TomoCenter estimator;
        double center = 0.0, tilt = 0.0, pivot = 0.0;
        estimator.estimate(p0,p180,method,{0UL,0UL,cols,rows},false,center,tilt,pivot);
        EXPECT_NEAR(center,axis,1.0e-9) << "method " << method;
    }
}

TEST_F(TestImagingAlgorithms, ProjSeriesCorr_Enums)
{
    {
        std::map<std::string, ImagingAlgorithms::ReplaceUnderexposed::eDoseOutlierDetection> strmap;
        strmap["fixedthreshold"] = ImagingAlgorithms::ReplaceUnderexposed::FixedThreshold;
        strmap["mad"]            = ImagingAlgorithms::ReplaceUnderexposed::MAD;

        ImagingAlgorithms::ReplaceUnderexposed::eDoseOutlierDetection em;
        for (auto & item : strmap)
        {
            NICORE_COMPARE(item.first, enum2string(item.second));
            string2enum(item.first,em);
            NICORE_COMPARE(item.second, em);
        }
        em=static_cast<ImagingAlgorithms::ReplaceUnderexposed::eDoseOutlierDetection>(9999);
        ASSERT_THROW(enum2string(em), ImagingException);
        ASSERT_THROW(string2enum("flipfolp",em), ImagingException);
    }

    {
        std::map<std::string, ImagingAlgorithms::ReplaceUnderexposed::eDoseOutlierReplacement> strmap;
        strmap["neighboraverage"] = ImagingAlgorithms::ReplaceUnderexposed::NeighborAverage;
        strmap["weightedaverage"] = ImagingAlgorithms::ReplaceUnderexposed::WeightedAverage;

        ImagingAlgorithms::ReplaceUnderexposed::eDoseOutlierReplacement em;
        for (auto & item : strmap)
        {
            NICORE_COMPARE(item.first, enum2string(item.second));
            string2enum(item.first,em);
            NICORE_COMPARE(item.second, em);
        }
        em=static_cast<ImagingAlgorithms::ReplaceUnderexposed::eDoseOutlierReplacement>(9999);
        ASSERT_THROW(enum2string(em), ImagingException);
        ASSERT_THROW(string2enum("flipfolp",em), ImagingException);
    }
}

TEST_F(TestImagingAlgorithms, ProjSeriesCorr_Detection)
{
 auto data=kipl::io::readCSV(dataPath+"1D/dosedata.txt",',',false);
 auto doses = data["1"];

 std::cout << doses.size() << std::endl;
}

TEST_F(TestImagingAlgorithms, ProjSeriesCorr_Correction)
{
}
