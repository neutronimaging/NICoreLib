// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <iostream>

#include <cmath>

// add necessary includes here
#include <sstream>

#include <base/timage.h>
#include <base/KiplException.h>
#include <base/kiplenums.h>
#include <morphology/morphology.h>
#include <morphology/label.h>
#include <morphology/morphdist.h>
#include <morphology/morphextrema.h>

#include <io/io_tiff.h>

// Fixture: Qt Test built one object for all test functions; GoogleTest builds the fixture (and runs its
// constructor) for every test.
class kiplmorphalgorithms : public ::testing::Test
{
protected:
    kiplmorphalgorithms();
    ~kiplmorphalgorithms();
    void loadData();
protected:
    // Not test functions (private, not slots, in the Qt Test version): compiled, not run.
    void test_EuclideanDistance();
    void test_EuclideanDistance2();
protected:
    kipl::base::TImage<float,2> img;
};

kiplmorphalgorithms::kiplmorphalgorithms()
{

}

kiplmorphalgorithms::~kiplmorphalgorithms()
{

}

void kiplmorphalgorithms::loadData()
{
    kipl::io::ReadTIFF(img,nicore::test::dataPath()+"2D/tiff/bilevel_ws.tif");
}

void kiplmorphalgorithms::test_EuclideanDistance()
{
    loadData();

    kipl::base::TImage<float,2> dist_dev,dist_ref;

    kipl::morphology::EuclideanDistance(img,dist_dev,false,kipl::base::eConnectivity::conn8);
    loadData();
    kipl::morphology::old::EuclideanDistance(img,dist_ref,false,kipl::morphology::conn8);

    size_t cnt=0;
    for (size_t i =0; i< dist_dev.Size(); i++)
    {
        if (dist_dev[i]!=dist_ref[i])
            cnt++;
    }
    kipl::io::WriteTIFF(dist_dev,"eucliddist_dev.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dist_ref,"eucliddist_ref.tif",kipl::base::Float32);

    NICORE_COMPARE(cnt, 0UL);

}

void kiplmorphalgorithms::test_EuclideanDistance2()
{
    std::vector<size_t> dims ={2000,2000};
    kipl::base::TImage<float,2> bw(dims);
    bw=1.0f;
    bw[dims[0]*dims[1]/2+dims[0]/2]=0.0f;

    kipl::base::TImage<float,2> dist_dev,dist_ref;

    kipl::morphology::EuclideanDistance(bw,dist_dev,false,kipl::base::eConnectivity::conn8);
    bw=1.0f;
    bw[dims[0]*dims[1]/2+dims[0]/2]=0.0f;
    kipl::morphology::old::EuclideanDistance(bw,dist_ref,false,kipl::morphology::conn8);

    size_t cnt=0;
    for (size_t i =0; i< dist_dev.Size(); i++)
    {
        if (dist_dev[i]!=dist_ref[i])
            cnt++;
    }
    kipl::io::WriteTIFF(bw,"eucliddist2_bw.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dist_dev,"eucliddist2_dev.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dist_ref,"eucliddist2_ref.tif",kipl::base::Float32);

    NICORE_COMPARE(cnt, 0UL);

}

TEST_F(kiplmorphalgorithms, test_LabelImage)
{
    loadData();
    kipl::base::TImage<int,2> result;
    size_t lblCnt=0;
    lblCnt=kipl::morphology::LabelImage(img,result,kipl::base::eConnectivity::conn4);

    NICORE_COMPARE(img.Size(), result.Size());
    NICORE_COMPARE(lblCnt, 24UL);

    // Special cases
    int data[]={   0,0,0,0,0,1,1,0,
                   1,1,0,0,0,1,1,0,
                   1,1,0,0,0,0,0,0,
                   0,0,0,1,1,0,0,0,
                   0,0,0,1,1,0,0,0,
                   0,0,0,0,0,0,1,1,
                   0,1,1,0,0,0,1,1,
                   0,1,1,0,0,0,0,0
             };

    std::vector<size_t> dims ={8,8};
    kipl::base::TImage<int,2> s(dims);
    std::copy_n(data,s.Size(),s.GetDataPtr());
    lblCnt=kipl::morphology::LabelImage(s,result,kipl::base::eConnectivity::conn4);
    kipl::io::WriteTIFF(result,"lblresult_4x4blocks_4connect.tif");

    lblCnt=kipl::morphology::LabelImage(s,result,kipl::base::eConnectivity::conn8);
    kipl::io::WriteTIFF(result,"lblresult_4x4blocks_8connect.tif");
}

TEST_F(kiplmorphalgorithms, test_LabelImageRealData)
{

    std::string fname=nicore::test::dataPath()+"2D/tiff/maskOtsuFilled.tif";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::base::TImage<int,2> a;
    kipl::base::TImage<int,2> result;

    kipl::io::ReadTIFF(a,fname.c_str());

    size_t lblCnt=0;

    lblCnt=kipl::morphology::LabelImage(a,result,kipl::base::eConnectivity::conn4);
    std::cout << lblCnt << std::endl;
    lblCnt=kipl::morphology::LabelImage(a,result,kipl::base::eConnectivity::conn8);
    std::cout << lblCnt << std::endl;
    kipl::io::WriteTIFF(result,"lblrealresult_8connect.tif");
}

TEST_F(kiplmorphalgorithms, test_RemoveConnectedRegion)
{
    loadData();
    kipl::base::TImage<int,2> result;
    size_t lblCnt=0;

    lblCnt=kipl::morphology::LabelImage(img,result,kipl::base::eConnectivity::conn4);

    NICORE_COMPARE(img.Size(), result.Size());
    NICORE_COMPARE(lblCnt, 24UL);

    std::vector< pair<size_t,size_t>> arealist;
    kipl::morphology::LabelArea(result,lblCnt,arealist);
    NICORE_COMPARE(arealist.size(), lblCnt+1UL);

    int res=kipl::morphology::RemoveConnectedRegion(result, {},kipl::base::eConnectivity::conn4);

    NICORE_COMPARE(res, 0);

    kipl::morphology::RemoveConnectedRegion(result, {arealist[10].second,arealist[20].second},kipl::base::eConnectivity::conn4);

    kipl::io::WriteTIFF(result,"removelbl.tif");
}

TEST_F(kiplmorphalgorithms, test_LabelledItemsInfo)
{
    GTEST_SKIP() << "Test is not implemented";
}

TEST_F(kiplmorphalgorithms, test_pixdist)
{
    ptrdiff_t dims[3]={15,20,25};
    ptrdiff_t sx=dims[0];
    ptrdiff_t sxy=dims[0]*dims[1];
    std::ostringstream msg;
    ptrdiff_t a=7;
    ptrdiff_t b=10;
    ptrdiff_t c=12;
    ptrdiff_t p0=a+b*sx+c*sxy;
    ptrdiff_t p1=0;

    for (int z=0; z<dims[2]; ++z )
        for (int y=0; y<dims[1]; ++y)
            for (int x=0; x<dims[0]; ++x)
            {
                p1=x+y*sx+z*sxy;
                ptrdiff_t result = kipl::morphology::pixdist_x(p0,p1,sx,sxy);
                ptrdiff_t expected = std::abs(x-a);
                msg.str(""); msg<<"X: x:"<<x<<", y:"<<y<<", z:"<<z<<" result:"<<result<<", expected:"<<expected;
                ASSERT_TRUE(result==expected) << msg.str().c_str();

                result = kipl::morphology::pixdist_y(p0,p1,sx,sxy);
                expected = std::abs(y-b);
                msg.str(""); msg<<"Y: x:"<<x<<", y:"<<y<<", z:"<<z<<" result:"<<result<<", expected:"<<expected;
                ASSERT_TRUE(result==expected) << msg.str().c_str();

                result = kipl::morphology::pixdist_z(p0,p1,sx,sxy);
                expected = std::abs(z-c);
                msg.str(""); msg<<"Z: x:"<<x<<", y:"<<y<<", z:"<<z<<" result:"<<result<<", expected:"<<expected;
                ASSERT_TRUE(result==expected) << msg.str().c_str();
            }
}

TEST_F(kiplmorphalgorithms, test_FillSpots)
{
    kipl::base::TImage<float,2> img;
    kipl::base::TImage<float,2> res;
    kipl::io::ReadTIFF(img,nicore::test::dataPath()+"2D/tiff/spots/balls.tif");
    img = -img;
    NICORE_TIMED("test_FillSpots") {
        res = -kipl::morphology::FillSpot(img,5,kipl::base::eConnectivity::conn8);
    }
    kipl::io::WriteTIFF(res,"fillspots.tif");
}
