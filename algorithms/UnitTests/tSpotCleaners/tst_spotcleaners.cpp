// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

//<LICENSE>

#include <sstream>
#include <iostream>
#include <map>
#include <algorithm>
#include <cmath>
#include <limits>
#include <base/timage.h>
#include <base/tsubimage.h>
#include <io/io_fits.h>
#include <io/io_tiff.h>

#include <MorphSpotClean.h>
#include <sortspotclean.h>
#include <ImagingException.h>

// Fixture: Qt Test built one object for all test functions; GoogleTest builds the fixture (and runs its
// constructor) for every test.
class TestSpotCleaners : public ::testing::Test
{
protected:
    TestSpotCleaners();
protected:
    void MorphSpotClean_ListAlgorithm();
protected:
    std::string dataPath;
    kipl::base::TImage<float,2> holes;
    kipl::base::TImage<float,2> spots;
    kipl::base::TImage<float,3> volume;
    std::map<size_t,float> points;
    // size_t pos1;
    // size_t pos2;
};

TestSpotCleaners::TestSpotCleaners() 
{
    dataPath = nicore::test::dataPath();
    
    kipl::strings::filenames::CheckPathSlashes(dataPath,true);

    std::string fname = dataPath+"2D/tiff/spots/balls.tif";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::io::ReadTIFF(holes,fname);

    size_t patchSize=200;

    kipl::base::ImagePatchExtractor<float,2> extractor(holes.dims(), {patchSize,patchSize}, 0 ,false);

    auto patches = extractor.getAllSubImages();

    volume.resize({patchSize,patchSize,patches.size()});

    size_t idx=0;
    for (const auto & patch : patches)
    {
        auto subImg = patch.extract(holes);
        kipl::base::InsertSlice(subImg, volume, idx++, kipl::base::eImagePlanes::ImagePlaneXY);
    }

}

void TestSpotCleaners::MorphSpotClean_ListAlgorithm()
{
    ImagingAlgorithms::MorphSpotClean cleaner;

    kipl::base::TImage<float,2> img,res;

    std::string fname = dataPath+"2D/tiff/spots/balls.tif";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::io::ReadTIFF(img,fname);
    
    try {
        res.Clone(img);
    } catch (kipl::base::KiplException &e) {
        std::cout<<"Clone failed with "<<e.what()<<std::endl;
    }

    cleaner.setCleanMethod(ImagingAlgorithms::eMorphDetectionMethod::Holes,ImagingAlgorithms::eMorphCleanMethod::Fill);
    cleaner.setConnectivity(kipl::base::eConnectivity::conn4);

    cleaner.process(res,0.04,0.01);
}

TEST_F(TestSpotCleaners, PixelInfo)
{
    ImagingAlgorithms::PixelInfo pi;

    NICORE_COMPARE(pi.pos, 0);
    NICORE_COMPARE(pi.value, 0.0f);
    NICORE_COMPARE(pi.weight, 1.0f);
    pi.pos=1; pi.value=2.0f; pi.weight=4.0f;

    ImagingAlgorithms::PixelInfo pi2(pi);
    NICORE_COMPARE(pi2.pos, 1);
    NICORE_COMPARE(pi2.value, 2.0f);
    NICORE_COMPARE(pi2.weight, 4.0f);

    ImagingAlgorithms::PixelInfo pi3;
    pi.pos=10; pi.value=20.0f; pi.weight=40.0f;
    pi3=pi;
    NICORE_COMPARE(pi3.pos, 10);
    NICORE_COMPARE(pi3.value, 20.0f);
    NICORE_COMPARE(pi3.weight, 40.0f);
}

TEST_F(TestSpotCleaners, MorphSpotClean_Initialization)
{
    ImagingAlgorithms::MorphSpotClean cleaner;

    NICORE_COMPARE(cleaner.connectivity(), kipl::base::eConnectivity::conn8);
    cleaner.setConnectivity(kipl::base::eConnectivity::conn4);
    NICORE_COMPARE(cleaner.connectivity(), kipl::base::eConnectivity::conn4);
    
    ASSERT_THROW(cleaner.setConnectivity(kipl::base::eConnectivity::conn6), kipl::base::KiplException);
    ASSERT_THROW(cleaner.setConnectivity(kipl::base::eConnectivity::conn18), kipl::base::KiplException);
    ASSERT_THROW(cleaner.setConnectivity(kipl::base::eConnectivity::conn26), kipl::base::KiplException);

    NICORE_COMPARE(cleaner.detectionMethod(), ImagingAlgorithms::eMorphDetectionMethod::Holes);
    NICORE_COMPARE(cleaner.cleanMethod(), ImagingAlgorithms::eMorphCleanMethod::Replace);

    cleaner.setCleanMethod(ImagingAlgorithms::eMorphDetectionMethod::Both, ImagingAlgorithms::eMorphCleanMethod::Fill);
    NICORE_COMPARE(cleaner.detectionMethod(), ImagingAlgorithms::eMorphDetectionMethod::Both);
    NICORE_COMPARE(cleaner.cleanMethod(), ImagingAlgorithms::eMorphCleanMethod::Fill);

    NICORE_COMPARE(cleaner.clampLimits(), std::vector<float>({-0.1f,7.0f}));
    NICORE_COMPARE(cleaner.clampActive(), false);
    NICORE_COMPARE(cleaner.maxArea(), 100);
    cleaner.setLimits(true, -1, 20, 21);
    NICORE_COMPARE(cleaner.clampLimits(), std::vector<float>({-1.0f,20.0f}));
    NICORE_COMPARE(cleaner.clampActive(), true);
    NICORE_COMPARE(cleaner.maxArea(), 21);

    NICORE_COMPARE(cleaner.edgeConditionLength(), 9);
    cleaner.setEdgeConditioning(15);
    NICORE_COMPARE(cleaner.edgeConditionLength(), 15);

    NICORE_COMPARE(cleaner.cleanInfNan(), false);
    cleaner.setCleanInfNan(true);
    NICORE_COMPARE(cleaner.cleanInfNan(), true);
}

TEST_F(TestSpotCleaners, MorphSpotClean_CleanHoles)
{
    ImagingAlgorithms::MorphSpotClean cleaner;

    kipl::base::TImage<float,2> img=holes;
    img.Clone();

    cleaner.setCleanMethod(ImagingAlgorithms::eMorphDetectionMethod::DarkSpots,ImagingAlgorithms::eMorphCleanMethod::Replace);
    cleaner.setConnectivity(kipl::base::eConnectivity::conn8);
    cleaner.setThresholdByFraction(true);
    cleaner.process(img,0.95f,0.05f);

    kipl::io::WriteTIFF(img,"cleandark.tif",kipl::base::Float32);
}

TEST_F(TestSpotCleaners, MorphSpotClean_CleanPeaks)
{
    ImagingAlgorithms::MorphSpotClean cleaner;

    kipl::base::TImage<float,2> img=holes;
    img.Clone();

    cleaner.setCleanMethod(ImagingAlgorithms::eMorphDetectionMethod::BrightSpots, ImagingAlgorithms::eMorphCleanMethod::Replace);
    cleaner.setConnectivity(kipl::base::eConnectivity::conn8);
    cleaner.process(img,0.95f,0.05f);

    kipl::io::WriteTIFF(img,"cleanbright.tif",kipl::base::Float32);
}

TEST_F(TestSpotCleaners, MorphSpotClean_CleanBoth)
{
    ImagingAlgorithms::MorphSpotClean cleaner;

    kipl::base::TImage<float,2> img=holes;
    img.Clone();

    cleaner.setCleanMethod(ImagingAlgorithms::eMorphDetectionMethod::Both,ImagingAlgorithms::eMorphCleanMethod::Replace);
    cleaner.setConnectivity(kipl::base::eConnectivity::conn8);
    cleaner.process(img,0.95f,0.05f);

    kipl::io::WriteTIFF(img,"cleanall.tif",kipl::base::Float32);
}

TEST_F(TestSpotCleaners, MorphSpotClean_EdgePreparation)
{
    kipl::base::TImage<float,2> img;

    img.Clone(holes);
    ImagingAlgorithms::MorphSpotClean cleaner;

    cleaner.setCleanMethod(ImagingAlgorithms::eMorphDetectionMethod::Both,ImagingAlgorithms::eMorphCleanMethod::Replace);
    cleaner.setConnectivity(kipl::base::eConnectivity::conn8);
    cleaner.process(img,1.0f,0.05f);

    kipl::io::WriteTIFF(img,"spotcleaned.tif",kipl::base::Float32);
}

TEST_F(TestSpotCleaners, MorphSpotClean_enums)
{
    std::map<std::string, ImagingAlgorithms::eMorphDetectionMethod> enummap;

    enummap["morphdetectbrightspots"] = ImagingAlgorithms::eMorphDetectionMethod::BrightSpots ;
    enummap["morphdetectdarkspots"]   = ImagingAlgorithms::eMorphDetectionMethod::DarkSpots ;
    enummap["morphdetectallspots"]    = ImagingAlgorithms::eMorphDetectionMethod::AllSpots ;
    enummap["morphdetectholes"]       = ImagingAlgorithms::eMorphDetectionMethod::Holes ;
    enummap["morphdetectpeaks"]       = ImagingAlgorithms::eMorphDetectionMethod::Peaks ;
    enummap["morphdetectboth"]        = ImagingAlgorithms::eMorphDetectionMethod::Both ;

    ImagingAlgorithms::eMorphDetectionMethod mdm;

    for (auto & item : enummap)
    {
        NICORE_COMPARE(enum2string(item.second), item.first);

        string2enum(item.first,mdm);
        NICORE_COMPARE(mdm, item.second);
    }

    ASSERT_THROW(string2enum("qwerty",mdm), kipl::base::KiplException);
}

TEST_F(TestSpotCleaners, SortSpotClean_BasicRun)
{
    ImagingAlgorithms::SortSpotClean cleaner;

    auto img=kipl::base::TSubImage<float,2>::Get(holes,{200,200},{32,32});
    kipl::io::WriteTIFF(img,"sortspot_patch.tif",kipl::base::Float32);

    cleaner.process(img,0.95f,1.0f);
    auto mask=cleaner.getSpotMask();
    kipl::io::WriteTIFF(mask,"sortspotmask.tif",kipl::base::Float32);

    auto diff=cleaner.getDifferenceImage();
    kipl::io::WriteTIFF(diff,"sortspotdiff.tif",kipl::base::Float32);
}

TEST_F(TestSpotCleaners, SortSpotClean_RunPatches)
{
    ImagingAlgorithms::SortSpotClean cleaner(true,24UL,false);
    NICORE_COMPARE(cleaner.isThreaded(), false);
    NICORE_COMPARE(cleaner.numberOfThreads(), 1);
    auto img=holes;
    // auto img=spots;
    img.Clone();
    kipl::io::WriteTIFF(img,"sortspot_orig.tif",kipl::base::Float32);

    // timer.start();
    NICORE_TIMED("SortSpotClean_RunPatches"){
        cleaner.process(img,0.95f,1.0f);
    }
    // qint64 elapsed = timer.elapsed();
    // std::cout << "SortSpotClean_RunPatches processing time: " << elapsed << " ms" << std::endl;

    // auto mask=cleaner.getSpotMask();
    // kipl::io::WriteTIFF(mask,"sortspotmask.tif",kipl::base::Float32);

    // auto diff=cleaner.getDifferenceImage();
    kipl::io::WriteTIFF(img,"sortspotdiff_full_cleaned.tif",kipl::base::Float32);
}

TEST_F(TestSpotCleaners, SortSpotClean_RunThreaded)
{
    ImagingAlgorithms::SortSpotClean cleaner_s(true,24UL,false);
    ImagingAlgorithms::SortSpotClean cleaner_p(true,24UL,true);

    auto img=holes;
    // auto img=spots;
    img.Clone();
    kipl::io::WriteTIFF(img,"sortspot_orig.tif",kipl::base::Float32);

    NICORE_COMPARE(cleaner_p.isThreaded(), true);
    NICORE_COMPARE(cleaner_p.numberOfThreads(), std::thread::hardware_concurrency());
    // QElapsedTimer timer;
    // timer.start();
    // NICORE_TIMED("SortSpotClean_RunThreaded"){
        cleaner_p.process(img,0.95f,1.0f);
    // }
    // qint64 elapsed = timer.elapsed();
    // std::cout << "SortSpotClean_RunThreaded processing time: " << elapsed << " ms" << std::endl;
    kipl::io::WriteTIFF(img,"sortspotdiff_full_th_all_cleaned.tif",kipl::base::Float32);

    auto img_s = holes;
    // auto img_s = spots;
    img_s.Clone();

    cleaner_s.process(img_s,0.95f,1.0f);
    kipl::io::WriteTIFF(img_s,"sortspotdiff_full_th_single_cleaned.tif",kipl::base::Float32);

    size_t diffs = 0UL;

    for (size_t i=0; i<img.Size(); ++i)
    {
        diffs += (img[i] != img_s[i]) ? 1 : 0;
    }
    
    NICORE_COMPARE(diffs, 0UL);
}

TEST_F(TestSpotCleaners, SortSpotClean_Run3D)
{
    ImagingAlgorithms::SortSpotClean cleaner_s(true,32UL,false);

    auto volA = volume;
    auto volB = volume;
    auto volC = volume;
    volA.Clone();
    volB.Clone();
    volC.Clone();

    for (size_t i=0; i<volA.Size(2); ++i)
    {
        auto img = kipl::base::ExtractSlice(volA, i, kipl::base::eImagePlanes::ImagePlaneXY);
        cleaner_s.process(img,0.95f,1.0f);
        kipl::base::InsertSlice(img, volA, i, kipl::base::eImagePlanes::ImagePlaneXY);
    }

    cleaner_s.process(volB,0.95f,1.0f);

    size_t sum=0UL;
    size_t diffsum = 0UL;
    for (size_t i=0; i<volA.Size(); ++i)
    {
        sum += (volA[i] != volB[i]) ? 1 : 0;
        diffsum += (volume[i] != volB[i]) ? 1 : 0;
    }
    NICORE_COMPARE(sum, 0UL);
    std::cout << "Total differences between slice-wise and 3D processing (single thread): " << " " << diffsum << " " << " out of " << " " << volA.Size() << " " << " voxels." << std::endl;

    ImagingAlgorithms::SortSpotClean cleaner_p(true,32UL,true);

    cleaner_p.process(volC,0.95f,1.0f);
    sum=0UL;
    diffsum = 0UL;

    for (size_t i=0; i<volA.Size(); ++i)
    {
        sum += (volA[i] != volC[i]) ? 1 : 0;
        diffsum += (volume[i] != volC[i]) ? 1 : 0;
    }
    NICORE_COMPARE(sum, 0UL);
    std::cout << "Total differences between slice-wise and 3D processing (multi threaded): " << " " << diffsum << " " << " out of " << " " << volA.Size() << " " << " voxels." << std::endl;
}

TEST_F(TestSpotCleaners, SortSpotClean_enums)
{
    std::map<std::string, ImagingAlgorithms::eSortSpotQuantile> enummap;

    enummap["All"]         = ImagingAlgorithms::eSortSpotQuantile::All ;
    enummap["BrightSpots"] = ImagingAlgorithms::eSortSpotQuantile::BrightSpots ;
    enummap["DarkSpots"]   = ImagingAlgorithms::eSortSpotQuantile::DarkSpots ;
    enummap["Both"]        = ImagingAlgorithms::eSortSpotQuantile::Both ;

    ImagingAlgorithms::eSortSpotQuantile esq;

    for (auto & item : enummap)
    {
        NICORE_COMPARE(enum2string(item.second), item.first);

        string2enum(item.first,esq);
        NICORE_COMPARE(esq, item.second);

        std::stringstream ss;
        ss << item.second;
        NICORE_COMPARE(ss.str(), item.first);
    }

    ASSERT_THROW(string2enum("qwerty",esq), ImagingException);
}

namespace {
// Smooth image with a little structure and one spot in the centre
template <size_t N>
kipl::base::TImage<float,N> makeSpotImage(const std::vector<size_t> &dims, float spot, size_t &pos)
{
    kipl::base::TImage<float,N> img(dims);
    for (size_t i=0; i<img.Size(); ++i)
        img[i] = 1.0f + 0.01f*static_cast<float>((i*7919UL)%101UL)/101.0f;

    const size_t sliceSize = dims[0]*dims[1];
    pos = (dims[1]/2)*dims[0]+dims[0]/2;
    for (size_t i=pos; i<img.Size(); i+=sliceSize)
        img[i] = spot;

    return img;
}
}

// neutronimaging/imagingsuite#854: images smaller than a patch terminated the program (exception in a pool thread)
TEST_F(TestSpotCleaners, SortSpotClean_SmallerThanPatch)
{
    const std::vector<std::vector<size_t>> sizes = {{64,8},{8,64},{64,31},{20,20},{64,1},{64,32}};
    for (bool threads : {false, true})
    {
        for (const auto &size : sizes)
        {
            SCOPED_TRACE(std::to_string(size[0])+"x"+std::to_string(size[1])+(threads ? " threads" : " single"));
            ImagingAlgorithms::SortSpotClean cleaner(true,32UL,threads);
            size_t pos=0UL;

            auto img=makeSpotImage<2>(size,5.0f,pos);
            ASSERT_NO_THROW(cleaner.process(img,0.95f,3.0f,ImagingAlgorithms::eSortSpotQuantile::BrightSpots));
            EXPECT_NEAR(img[pos],1.005f,0.01f);

            auto vol=makeSpotImage<3>({size[0],size[1],5UL},5.0f,pos);
            ASSERT_NO_THROW(cleaner.process(vol,0.95f,3.0f,ImagingAlgorithms::eSortSpotQuantile::BrightSpots));
            for (size_t i=pos; i<vol.Size(); i+=size[0]*size[1])
                EXPECT_NEAR(vol[i],1.005f,0.01f);
        }
    }
}

// An exception in a pool thread must reach the caller, and the cleaner must work afterwards
TEST_F(TestSpotCleaners, SortSpotClean_ThreadedException)
{
    ImagingAlgorithms::SortSpotClean cleaner(true,32UL,true);
    const auto invalid = static_cast<ImagingAlgorithms::eSortSpotQuantile>(99);
    size_t pos=0UL;

    auto img=makeSpotImage<2>({64UL,64UL},5.0f,pos);
    EXPECT_THROW(cleaner.process(img,0.95f,3.0f,invalid),ImagingException);
    EXPECT_EQ(img[pos],5.0f);

    auto vol=makeSpotImage<3>({64UL,64UL,5UL},5.0f,pos);
    EXPECT_THROW(cleaner.process(vol,0.95f,3.0f,invalid),ImagingException);

    EXPECT_NO_THROW(cleaner.process(img,0.95f,3.0f,ImagingAlgorithms::eSortSpotQuantile::BrightSpots));
    EXPECT_NEAR(img[pos],1.005f,0.01f);
}

// The threshold is the distance to a line through the sorted pixels: 0.4 is kept, 0.6 is a spot.
TEST_F(TestSpotCleaners, SortSpotClean_LineFit)
{
    const std::vector<size_t> dims = {64UL,64UL};
    const size_t N = dims[0]*dims[1];
    auto position = [N](size_t i) { return (i*7919UL)%N; }; // neighbors in the sorted list are not neighbors in the image

    for (bool bright : {true, false})
    {
        SCOPED_TRACE(bright ? "bright spots" : "dark spots");
        kipl::base::TImage<float,2> img(dims);
        for (size_t i=0; i<N; ++i)
            img[position(i)] = 1.0f + 0.001f*static_cast<float>(i);

        const size_t kept  = position(bright ? N-2UL : 1UL);
        const size_t spot  = position(bright ? N-1UL : 0UL);
        const float  sign  = bright ? 1.0f : -1.0f;
        const float  value = img[kept] + sign*0.4f;
        img[kept]  = value;
        img[spot] += sign*0.6f;
        const float before = img[spot];

        ImagingAlgorithms::SortSpotClean cleaner(false,32UL,false);
        cleaner.process(img,0.95f,0.5f,
                        bright ? ImagingAlgorithms::eSortSpotQuantile::BrightSpots : ImagingAlgorithms::eSortSpotQuantile::DarkSpots,
                        ImagingAlgorithms::eSortSpotThresholdMethod::Absolute);
        EXPECT_EQ(img[kept],value);
        EXPECT_NE(img[spot],before);
    }
}

// Many threaded runs, each must give the result of one thread. On Windows the line fit sometimes failed when several
// threads used LAPACK for the first time at the same moment.
TEST_F(TestSpotCleaners, SortSpotClean_ThreadedRepeated)
{
    size_t pos=0UL;
    const std::vector<size_t> dims = {128UL,128UL};
    auto reference=makeSpotImage<2>(dims,5.0f,pos);
    ImagingAlgorithms::SortSpotClean single(true,32UL,false);
    single.process(reference,0.95f,3.0f,ImagingAlgorithms::eSortSpotQuantile::BrightSpots);
    EXPECT_NEAR(reference[pos],1.005f,0.01f);

    for (int repeat=0; repeat<50; ++repeat)
    {
        auto img=makeSpotImage<2>(dims,5.0f,pos);
        ImagingAlgorithms::SortSpotClean cleaner(true,32UL,true);
        ASSERT_NO_THROW(cleaner.process(img,0.95f,3.0f,ImagingAlgorithms::eSortSpotQuantile::BrightSpots));
        for (size_t i=0; i<img.Size(); ++i)
            ASSERT_EQ(img[i],reference[i]) << "run " << repeat << ", pixel " << i;
    }
}

TEST_F(TestSpotCleaners, SortSpotClean_ConnectivityIsUsed)
{
    for (bool patches : {false, true})
    {
        size_t pos=0UL;
        auto img4=makeSpotImage<2>({64UL,64UL},5.0f,pos);
        auto img8=makeSpotImage<2>({64UL,64UL},5.0f,pos);
        const std::vector<size_t> n4={pos-1UL,pos+1UL,pos-64UL,pos+64UL};
        float mean4=0.0f;
        for (size_t i : n4)
            mean4+=img4[i]/4.0f;
        float mean8=mean4/2.0f;
        for (size_t i : {pos-65UL,pos-63UL,pos+63UL,pos+65UL})
            mean8+=img4[i]/8.0f;
        ASSERT_GT(std::fabs(mean4-mean8),1.0e-4f);

        ImagingAlgorithms::SortSpotClean cleaner(patches,32UL,false);
        cleaner.process(img8,0.95f,1.0f,ImagingAlgorithms::eSortSpotQuantile::BrightSpots,
                        ImagingAlgorithms::eSortSpotThresholdMethod::Absolute);
        EXPECT_NEAR(img8[pos],mean8,1.0e-5f); // default: 8-connectivity

        cleaner.setConnectivity(kipl::base::eConnectivity::conn4);
        cleaner.process(img4,0.95f,1.0f,ImagingAlgorithms::eSortSpotQuantile::BrightSpots,
                        ImagingAlgorithms::eSortSpotThresholdMethod::Absolute);
        EXPECT_NEAR(img4[pos],mean4,1.0e-5f);
    }
}

TEST_F(TestSpotCleaners, SortSpotClean_InfNanAndLimits)
{
    for (bool threads : {false, true})
    {
        ImagingAlgorithms::SortSpotClean cleaner(true,32UL,threads);
        cleaner.setCleanInfNan(true);
        size_t pos=0UL;

        auto vol=makeSpotImage<3>({64UL,64UL,3UL},1.0f,pos);
        vol[100]=std::numeric_limits<float>::infinity();
        vol[5000]=std::numeric_limits<float>::quiet_NaN();
        auto img=makeSpotImage<2>({64UL,64UL},1.0f,pos);
        img[100]=-std::numeric_limits<float>::infinity();
        img[200]=std::numeric_limits<float>::quiet_NaN();

        // a threshold that finds no spots: only inf and NaN are replaced
        cleaner.process(vol,0.95f,100.0f,ImagingAlgorithms::eSortSpotQuantile::BrightSpots,
                        ImagingAlgorithms::eSortSpotThresholdMethod::Absolute);
        cleaner.process(img,0.95f,100.0f,ImagingAlgorithms::eSortSpotQuantile::BrightSpots,
                        ImagingAlgorithms::eSortSpotThresholdMethod::Absolute);
        EXPECT_NEAR(vol[100],1.01f,0.001f);  // the largest finite value of the slice, like MorphSpotClean
        EXPECT_NEAR(vol[5000],1.01f,0.001f);
        EXPECT_NEAR(img[100],1.01f,0.001f);
        EXPECT_NEAR(img[200],1.01f,0.001f);

        cleaner.setLimits(true,1.002f,1.005f);
        cleaner.process(img,0.95f,100.0f,ImagingAlgorithms::eSortSpotQuantile::BrightSpots,
                        ImagingAlgorithms::eSortSpotThresholdMethod::Absolute);
        const auto [lo,hi]=std::minmax_element(img.GetDataPtr(),img.GetDataPtr()+img.Size());
        EXPECT_EQ(*lo,1.002f);
        EXPECT_EQ(*hi,1.005f);
    }
}

TEST_F(TestSpotCleaners, SortSpotClean_DarkSpots)
{
    ImagingAlgorithms::SortSpotClean cleaner(true,32UL,false);
    size_t pos=0UL;

    auto dark=makeSpotImage<2>({64UL,64UL},0.1f,pos);
    cleaner.process(dark,0.95f,3.0f,ImagingAlgorithms::eSortSpotQuantile::DarkSpots);
    EXPECT_NEAR(dark[pos],1.005f,0.01f);

    auto bright=makeSpotImage<2>({64UL,64UL},5.0f,pos);
    cleaner.process(bright,0.95f,3.0f,ImagingAlgorithms::eSortSpotQuantile::DarkSpots);
    EXPECT_EQ(bright[pos],5.0f);
}
