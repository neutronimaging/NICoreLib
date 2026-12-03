// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <iostream>

// add necessary includes here
#include <sstream>

#include <base/timage.h>
#include <base/KiplException.h>
#include <base/kiplenums.h>
#include <morphology/morphology.h>
#include <morphology/morphgeo.h>
#include <morphology/morphextrema.h>
#include <io/io_tiff.h>

// Fixture: Qt Test built one object for all test functions; GoogleTest builds the fixture (and runs its
// constructor) for every test.
class morphgeo : public ::testing::Test
{
protected:
    morphgeo();
    ~morphgeo();
protected:
    void loadData();
    kipl::base::TImage<float,2> img;
    kipl::base::TImage<float,2> bilevelimg;
    // Derived algorithms
    //void testFillExtrema();
};

morphgeo::morphgeo()
{
    loadData();
}

morphgeo::~morphgeo()
{

}

void morphgeo::loadData()
{
    kipl::io::ReadTIFF(img,nicore::test::dataPath()+"2D/tiff/scroll_256.tif");
    kipl::io::ReadTIFF(bilevelimg,nicore::test::dataPath()+"2D/tiff/bilevel_ws.tif");
    kipl::io::WriteTIFF(img,"scroll_256.tif");
    kipl::io::WriteTIFF(bilevelimg,"bilevel_ws.tif");
}

TEST_F(morphgeo, test_RecByDilation)
{
    kipl::base::TImage<float,2> img2;
    img2.Clone(img);
    img2+=1.0f;

    kipl::base::TImage<float,2> ref,dev;
    ref=kipl::morphology::old::RecByDilation(img2,img,kipl::morphology::conn8);
    try {
        dev=kipl::morphology::RecByDilation(img2,img,kipl::base::eConnectivity::conn8);
    } catch (kipl::base::KiplException &e) {
        std::cout << e.what() << std::endl;
    }

    NICORE_COMPARE(ref.Size(), dev.Size());
    std::ostringstream msg;
    size_t cnt=0;
    for (size_t i=0; i<ref.Size(); ++i)
    {
        if (ref[i]!=dev[i])
            cnt++;
    }

    kipl::io::WriteTIFF(ref,"recdil_ref.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dev,"recdil_dev.tif",kipl::base::Float32);
    NICORE_COMPARE(cnt, 0UL);
}

TEST_F(morphgeo, test_RecByErosion)
{
    kipl::base::TImage<float,2> img2;
    img2.Clone(img);
    img2+=1.0f;

    kipl::base::TImage<float,2> ref,dev;
//    NICORE_TIMED("test_RecByErosion")
    {
        ref=kipl::morphology::old::RecByErosion(img,img2,kipl::morphology::conn8);
    }
//   NICORE_TIMED("test_RecByErosion")
    {
        dev=kipl::morphology::RecByErosion(img,img2,kipl::base::eConnectivity::conn8);
    }

    NICORE_COMPARE(ref.Size(), dev.Size());
    std::ostringstream msg;
    size_t cnt=0;
    for (size_t i=0; i<ref.Size(); ++i)
    {
        if (ref[i]!=dev[i])
            cnt++;
    }

    kipl::io::WriteTIFF(ref,"recero_ref.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dev,"recero_dev.tif",kipl::base::Float32);
    NICORE_COMPARE(cnt, 0UL);
}

TEST_F(morphgeo, testSelfDualReconstruction)
{
    kipl::base::TImage<float,2> img;
    kipl::io::ReadTIFF(img,nicore::test::dataPath()+"2D/tiff/scroll_256.tif");

    kipl::base::TImage<float,2> img2;
    img2.Clone(img);
    img2+=1.0f;

    kipl::base::TImage<float,2> ref,dev;
    //NICORE_TIMED("testSelfDualReconstruction")
    {
        ref=kipl::morphology::old::SelfDualReconstruction(img,img2,kipl::morphology::conn8);
    }

    //NICORE_TIMED("testSelfDualReconstruction")
    {
        dev=kipl::morphology::SelfDualReconstruction(img,img2,kipl::base::eConnectivity::conn8);
    }

    NICORE_COMPARE(ref.Size(), dev.Size());
    std::ostringstream msg;
    size_t cnt=0;
    for (size_t i=0; i<ref.Size(); ++i)
    {
        if (ref[i]!=dev[i])
            cnt++;
    }

    NICORE_COMPARE(cnt, 0UL);

    kipl::io::WriteTIFF(ref,"recself_ref.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dev,"recselg_dev.tif",kipl::base::Float32);
}

TEST_F(morphgeo, testRemoveEdgeObjects)
{
    GTEST_SKIP() << "This test hangs";
    kipl::base::TImage<float,2> ref,dev;
    //NICORE_TIMED("testRemoveEdgeObjects")
    {
        ref=kipl::morphology::old::RemoveEdgeObj(bilevelimg,kipl::morphology::conn8);
    }

    //NICORE_TIMED("testRemoveEdgeObjects")
    {
        dev=kipl::morphology::RemoveEdgeObj(bilevelimg,kipl::base::eConnectivity::conn8);
    }

    NICORE_COMPARE(ref.Size(), dev.Size());
    std::ostringstream msg;
    size_t cnt=0;
    for (size_t i=0; i<ref.Size(); ++i)
    {
        if (ref[i]!=dev[i])
            cnt++;
    }

    NICORE_COMPARE(cnt, 0UL);

    kipl::io::WriteTIFF(ref,"removeedges_ref.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dev,"removeedges_dev.tif",kipl::base::Float32);
}

TEST_F(morphgeo, testRMin)
{
    kipl::base::TImage<float,2> ref,dev;
    //NICORE_TIMED("testRMin")
    {
        kipl::morphology::old::RMin(img,ref,kipl::morphology::conn8,false);
    }

    //NICORE_TIMED("testRMin")
    {
        kipl::morphology::RMin(img,dev,kipl::base::eConnectivity::conn8,false);
    }

    NICORE_COMPARE(ref.Size(), dev.Size());
    std::ostringstream msg;
    size_t cnt=0;
    for (size_t i=0; i<ref.Size(); ++i)
    {
        if (ref[i]!=dev[i])
            cnt++;
    }

    kipl::io::WriteTIFF(ref,"rmin_ref.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dev,"rmin_dev.tif",kipl::base::Float32);

    NICORE_COMPARE(cnt, 0UL);
}

TEST_F(morphgeo, testRMax)
{
    kipl::base::TImage<float,2> ref,dev;
    //NICORE_TIMED("testRMax")
    {
        kipl::morphology::old::RMax(img,ref,kipl::morphology::conn8);
    }

    //NICORE_TIMED("testRMax")
    {
        kipl::morphology::RMax(img,dev,kipl::base::eConnectivity::conn8);
    }

    NICORE_COMPARE(ref.Size(), dev.Size());
    std::ostringstream msg;
    size_t cnt=0;
    for (size_t i=0; i<ref.Size(); ++i)
    {
        if (ref[i]!=dev[i])
            cnt++;
    }

    NICORE_COMPARE(cnt, 0UL);

    kipl::io::WriteTIFF(ref,"rmax_ref.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dev,"rmax_dev.tif",kipl::base::Float32);
}

TEST_F(morphgeo, testhMax)
{
    kipl::base::TImage<float,2> ref,dev;
    //NICORE_TIMED("testhMax")
    {
        kipl::morphology::old::hMax(img,ref,5.0f,kipl::morphology::conn8);
    }

    NICORE_TIMED("testhMax")
    {
        kipl::morphology::hMax(img,dev,5.0f,kipl::base::eConnectivity::conn8);
    }

    NICORE_COMPARE(ref.Size(), dev.Size());
    std::ostringstream msg;
    size_t cnt=0;
    for (size_t i=0; i<ref.Size(); ++i)
    {
        if (ref[i]!=dev[i])
            cnt++;
    }

    NICORE_COMPARE(cnt, 0UL);

    kipl::io::WriteTIFF(ref,"hmax_ref.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dev,"hmax_dev.tif",kipl::base::Float32);
}

TEST_F(morphgeo, testExtendedMax)
{
    kipl::base::TImage<float,2> ref,dev;
    //NICORE_TIMED("testExtendedMax")
    {
        kipl::morphology::old::ExtendedMax(img,ref,5.0f,kipl::morphology::conn8);
    }

    //NICORE_TIMED("testExtendedMax")
    {
        kipl::morphology::ExtendedMax(img,dev,5.0f,kipl::base::eConnectivity::conn8);
    }

    NICORE_COMPARE(ref.Size(), dev.Size());
    std::ostringstream msg;
    size_t cnt=0;
    for (size_t i=0; i<ref.Size(); ++i)
    {
        if (ref[i]!=dev[i])
            cnt++;
    }

    NICORE_COMPARE(cnt, 0UL);

    kipl::io::WriteTIFF(ref,"emax_ref.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dev,"emax_dev.tif",kipl::base::Float32);
}

TEST_F(morphgeo, testhMin)
{
    kipl::base::TImage<float,2> ref,dev;
    //NICORE_TIMED("testhMin")
    {
        kipl::morphology::old::hMin(img,ref,5.0f,kipl::morphology::conn8);
    }

    //NICORE_TIMED("testhMin")
    {
        kipl::morphology::hMin(img,dev,5.0f,kipl::base::eConnectivity::conn8);
    }

    NICORE_COMPARE(ref.Size(), dev.Size());
    std::ostringstream msg;
    size_t cnt=0;
    for (size_t i=0; i<ref.Size(); ++i)
    {
        if (ref[i]!=dev[i])
            cnt++;
    }

    NICORE_COMPARE(cnt, 0UL);

    kipl::io::WriteTIFF(ref,"hmin_ref.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dev,"hmin_dev.tif",kipl::base::Float32);
}

TEST_F(morphgeo, testExtendedMin)
{
    GTEST_SKIP() << "Function under development";
    loadData();
    kipl::base::TImage<float,2> ref,dev;
    //NICORE_TIMED("testExtendedMin")
    {
        kipl::morphology::old::ExtendedMin(img,ref,5.0f,kipl::morphology::conn4);
    }

    //NICORE_TIMED("testExtendedMin")
    {
        kipl::morphology::ExtendedMin(img,dev,5.0f,kipl::base::eConnectivity::conn4);
    }

    NICORE_COMPARE(ref.Size(), dev.Size());
    std::ostringstream msg;
    size_t cnt=0;
    for (size_t i=0; i<ref.Size(); ++i)
    {
        if (ref[i]!=dev[i])
            cnt++;
    }
    kipl::io::WriteTIFF(ref,"emin_ref.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dev,"emin_dev.tif",kipl::base::Float32);
    NICORE_COMPARE(cnt, 0UL);
}

TEST_F(morphgeo, testMinImpose)
{
    GTEST_SKIP() << "Not implemented";
}

TEST_F(morphgeo, testFillHole)
{
    loadData();
    kipl::base::TImage<float,2> ref,dev;
    //NICORE_TIMED("testFillHole")
    {
        ref=kipl::morphology::old::FillHole(img,kipl::morphology::conn8);
    }

    NICORE_TIMED("testFillHole")
    {
        dev=kipl::morphology::FillHole(img,kipl::base::eConnectivity::conn8);
    }

    NICORE_COMPARE(ref.Size(), dev.Size());
    std::ostringstream msg;
    size_t cnt=0;
    for (size_t i=0; i<ref.Size(); ++i)
    {
        if (ref[i]!=dev[i])
            cnt++;
    }

    kipl::io::WriteTIFF(ref,"fillhole_ref.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dev,"fillhole_dev.tif",kipl::base::Float32);

    NICORE_COMPARE(cnt, 0UL);
}

TEST_F(morphgeo, testFillHoleTransposedTiming)
{
    loadData();

    std::vector<size_t> dims = {64,1024};
    kipl::base::TImage<float,2> input(dims);
    kipl::base::TImage<float,2> dev;

    copy_n(img.GetDataPtr(),input.Size(),input.GetDataPtr());

    NICORE_TIMED("testFillHoleTransposedTiming")
    {
        dev=kipl::morphology::FillHole(input,kipl::base::eConnectivity::conn8);
    }
}

TEST_F(morphgeo, testFillHoleTiming)
{
    loadData();
    std::vector<size_t> dims = {1024,64};
    kipl::base::TImage<float,2> input(dims);
    kipl::base::TImage<float,2> dev;

    copy_n(img.GetDataPtr(),input.Size(),input.GetDataPtr());

    NICORE_TIMED("testFillHoleTiming")
    {
        dev=kipl::morphology::FillHole(input,kipl::base::eConnectivity::conn8);
    }
}

TEST_F(morphgeo, testFillPeaksTransposedTiming)
{
    loadData();

    std::vector<size_t> dims = {64,1024};
    kipl::base::TImage<float,2> input(dims);
    kipl::base::TImage<float,2> dev;

    copy_n(img.GetDataPtr(),input.Size(),input.GetDataPtr());

    NICORE_TIMED("testFillPeaksTransposedTiming")
    {
        dev=kipl::morphology::FillPeaks(input,kipl::base::eConnectivity::conn8);
    }
}

TEST_F(morphgeo, testFillPeaksTiming)
{
    loadData();
    std::vector<size_t> dims = {1024,64};
    kipl::base::TImage<float,2> input(dims);
    kipl::base::TImage<float,2> dev;

    copy_n(img.GetDataPtr(),input.Size(),input.GetDataPtr());

    NICORE_TIMED("testFillPeaksTiming")
    {
        dev=kipl::morphology::FillPeaks(input,kipl::base::eConnectivity::conn8);
    }
}

TEST_F(morphgeo, testFillPeaks)
{
    loadData();
    kipl::base::TImage<float,2> ref,dev;
    //NICORE_TIMED("testFillPeaks")
    {
        ref=kipl::morphology::old::FillPeaks(img,kipl::morphology::conn8);
    }

    NICORE_TIMED("testFillPeaks")
    {
        dev=kipl::morphology::FillPeaks(img,kipl::base::eConnectivity::conn8);
    }

    NICORE_COMPARE(ref.Size(), dev.Size());
    std::ostringstream msg;
    size_t cnt=0;
    for (size_t i=0; i<ref.Size(); ++i)
    {
        if (ref[i]!=dev[i])
            cnt++;
    }

    kipl::io::WriteTIFF(ref,"fillpeaks_ref.tif",kipl::base::Float32);
    kipl::io::WriteTIFF(dev,"fillpeaks_dev.tif",kipl::base::Float32);

    NICORE_COMPARE(cnt, 0UL);
}
