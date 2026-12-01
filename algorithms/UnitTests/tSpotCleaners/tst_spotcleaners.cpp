// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

//<LICENSE>

#include <sstream>
#include <iostream>
#include <map>
#include <cmath>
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
