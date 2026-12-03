// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <sstream>
#include <string>
#include <base/timage.h>
#include <io/io_tiff.h>
#include <vector>
#include <limits>
#include <base/KiplException.h>
#include <io/io_fits.h>
#include <io/DirAnalyzer.h>
#include <io/io_vivaseq.h>
#include <strings/filenames.h>
#include <io/io_stack.h>
#include <io/analyzefileext.h>
#include <filesystem>

// Fixture: Qt Test built one object for all test functions; GoogleTest builds the fixture (and runs its
// constructor) for every test.
class tKIPL_IOTest : public ::testing::Test
{
protected:
    tKIPL_IOTest();
protected:
    std::string data_path;
};

tKIPL_IOTest::tKIPL_IOTest()
{
    data_path = nicore::test::dataPath();
    
    kipl::strings::filenames::CheckPathSlashes(data_path,true);
}

TEST_F(tKIPL_IOTest, testBasicReadWriteTIFF)
{
    std::vector<size_t> dims={100,50};

    kipl::base::TImage<float,2> fimg(dims);
    fimg.info.sArtist="UnitTest";
    fimg.info.sCopyright="none";
    fimg.info.sDescription="slope = 1.0E0 \noffset = 0.0E0";
    fimg.info.SetDPCMX(123.0f);
    fimg.info.SetDPCMY(321.0f);

    for (size_t i=0; i<fimg.Size(); i++)
        fimg[i]=static_cast<float>(i);

    kipl::io::WriteTIFF(fimg,"basicRW.tif");

    kipl::base::TImage<float,2> resimg;

    kipl::io::ReadTIFF(resimg,"basicRW.tif");
    std::ostringstream msg;
    ASSERT_TRUE(fimg.Size(0)==resimg.Size(0)) << "X size missmatch";
    ASSERT_TRUE(fimg.Size(1)==resimg.Size(1)) << "Y size missmatch";

    ASSERT_TRUE(fimg.info.sArtist==resimg.info.sArtist) << "Artist information error";
    ASSERT_TRUE(fimg.info.sDescription==resimg.info.sDescription) << "Description error";
    ASSERT_TRUE(fimg.info.sCopyright==resimg.info.sCopyright) << "Copyright error";
    ASSERT_TRUE(fimg.info.GetDPCMX()==resimg.info.GetDPCMX()) << "X Resolution error";
    msg<<"Y resolution error: fimg="<<fimg.info.GetDPCMY()<<", resimg="<<resimg.info.GetDPCMY();
    ASSERT_TRUE(fimg.info.GetDPCMY()==resimg.info.GetDPCMY()) << msg.str().c_str();

    for (size_t i=0; i<fimg.Size(); i++) {
        ASSERT_TRUE(fimg[i]==resimg[i]) << "Pixels not similar";
    }
}

TEST_F(tKIPL_IOTest, testReadRoiTIFF)
{
    std::string fname=data_path+"2D/tiff/normalized_edge.tif"; // Image size 122x300
    kipl::strings::filenames::CheckPathSlashes(fname,false);

    kipl::base::TImage<float,2> img;

    kipl::io::ReadTIFF(img,fname);

    std::vector<size_t> roi={10,10,100,100};
    kipl::io::ReadTIFF(img,fname,roi,0);

    NICORE_COMPARE(img.Size(0), roi[2]-roi[0]);
    NICORE_COMPARE(img.Size(1), roi[3]-roi[1]);

    std::vector<size_t> roi2={10,10,20,200}; // Vertical slab taller than the image size
    kipl::io::ReadTIFF(img,fname,roi2,0);

    NICORE_COMPARE(img.Size(0), roi2[2]-roi2[0]);
    NICORE_COMPARE(img.Size(1), roi2[3]-roi2[1]);

    std::vector<size_t> roi3={10,10,20,400}; // Vertical slab outside the image size
    ASSERT_THROW(kipl::io::ReadTIFF(img,fname,roi3,0), kipl::base::KiplException);

    std::vector<size_t> roi4={10,300,20,200}; // Vertical slab outside the image size
    ASSERT_THROW(kipl::io::ReadTIFF(img,fname,roi4,0), kipl::base::KiplException);
}

TEST_F(tKIPL_IOTest, testDataTypesWriteTIFF)
{
    std::vector<size_t> dims={100,50};

    kipl::base::TImage<float,2> fimg(dims);
    fimg.info.sArtist="UnitTest";
    fimg.info.sCopyright="none";
    fimg.info.sDescription="slope = 1.0E0 \noffset = 0.0E0";
    fimg.info.SetDPCMX(123.0f);
    fimg.info.SetDPCMY(321.0f);

    for (size_t i=0; i<fimg.Size(); i++)
        fimg[i]=static_cast<float>(i)*0.5;
        
    kipl::io::WriteTIFF(fimg,"basicRW8.tif",kipl::base::UInt8);
    kipl::io::WriteTIFF(fimg,"basicRW16.tif",kipl::base::UInt16);
    kipl::io::WriteTIFF(fimg,"basicRWfloat.tif",kipl::base::Float32);

    kipl::base::TImage<float,2> res;
    kipl::io::ReadTIFF(res,"basicRWfloat.tif");
    NICORE_COMPARE(res.Size(0), fimg.Size(0));
    NICORE_COMPARE(res.Size(1), fimg.Size(1));
    for (size_t i = 0 ; i<fimg.Size(); ++i)
        NICORE_COMPARE(res[i], fimg[i]);

    kipl::io::ReadTIFF(res,"basicRW16.tif");
    NICORE_COMPARE(res.Size(0), fimg.Size(0));
    NICORE_COMPARE(res.Size(1), fimg.Size(1));
    for (size_t i = 0 ; i<fimg.Size(); ++i)
        NICORE_COMPARE(res[i], floor(fimg[i]));

    kipl::io::ReadTIFF(res,"basicRW8.tif");
    NICORE_COMPARE(res.Size(0), fimg.Size(0));
    NICORE_COMPARE(res.Size(1), fimg.Size(1));

    kipl::base::TImage<unsigned char,2> img8bit(dims);
    std::copy_n(fimg.GetDataPtr(),fimg.Size(),img8bit.GetDataPtr());

    for (size_t i = 0 ; i<fimg.Size(); ++i)
        NICORE_COMPARE(res[i], img8bit[i]);
        //NICORE_COMPARE(res[i], fmod(floor(fimg[i]),256.0f));
}

// Former tkipliotest (Qt Test, not built before): suite kiplIOTest keeps its test names. Its
// testTIFFBasicReadWrite repeated testBasicReadWriteTIFF above and was dropped; testReadNexus read a file on one
// machine with HDF5, which is no longer built, and was dropped together with the empty tests
// testMultiFrameReadTIFF, testMultiFrameWriteTIFF and testReadNexus of this program. testCroppedFITSreading and
// testTIFFAdvancedMultiFrame had no checks (placeholders) and were dropped.
TEST(kiplIOTest, testFITSreadwrite)
{
    std::vector<size_t> dims={100,256};
    kipl::base::TImage<short,2> img(dims);
    kipl::base::TImage<short,2> res;

    for (size_t i=0; i<img.Size(); ++i)
    {
            img[i]=static_cast<short>(i);
    }

    kipl::io::WriteFITS(img,"test.fits");

    kipl::io::ReadFITS(res,"test.fits");

    ASSERT_TRUE(img.Size(0)==res.Size(0)) << "dim0 miss match";
    ASSERT_TRUE(img.Size(1)==res.Size(1)) << "dim1 miss match";

    for (size_t i=0; i<img.Size(); ++i)
        ASSERT_TRUE(img[i]==res[i]) << "value error";
}

TEST(kiplIOTest, testSEQHeader)
{
   std::ostringstream msg;
   kipl::io::ViVaSEQHeader header;

   if (std::filesystem::exists("/Users/kaestner/Desktop/Video1.seq")==false)
       GTEST_SKIP() << "Test data is missing";

   msg<<"sizeof(header)=="<<sizeof(header);
   ASSERT_TRUE(sizeof(header)==2048) << msg.str().c_str();

   kipl::io::GetViVaSEQHeader("/Users/kaestner/Desktop/Video1.seq",&header);

   auto dims=kipl::io::GetViVaSEQDims("/Users/kaestner/Desktop/Video1.seq");

   ASSERT_TRUE(dims[0]==header.imageWidth);
   ASSERT_TRUE(dims[1]==header.imageHeight);
   ASSERT_TRUE(dims[2]==header.numberOfFrames);
}

TEST(kiplIOTest, testSEQRead)
{

    if (std::filesystem::exists("/Users/kaestner/Desktop/Video1.seq")==false)
        GTEST_SKIP() << "Test data is missing";

    kipl::base::TImage<float,3> img;
    kipl::io::ViVaSEQHeader header;

    kipl::io::GetViVaSEQHeader("/Users/kaestner/Desktop/Video1.seq",&header);
    kipl::io::ReadViVaSEQ("/Users/kaestner/Desktop/Video1.seq",img);

    ASSERT_TRUE(img.Size(0)==header.imageWidth);
    ASSERT_TRUE(img.Size(1)==header.imageHeight);
    ASSERT_TRUE(img.Size(2)==header.numberOfFrames);

    std::vector<size_t> roi={100,100,300,200};

    kipl::io::ReadViVaSEQ("/Users/kaestner/Desktop/Video1.seq",img,roi);

    ASSERT_TRUE(img.Size(0)==(roi[2]-roi[0]));
    ASSERT_TRUE(img.Size(1)==(roi[3]-roi[1]));
    ASSERT_TRUE(img.Size(2)==header.numberOfFrames);
}

TEST(kiplIOTest, testTIFFMultiFrame)
{
    std::string fname=nicore::test::dataPath()+"3D/tiff/multiframe.tif";
    if (std::filesystem::exists(fname)==false)
        GTEST_SKIP() << "Test data is missing";

    size_t dims[3]={0,0,0};
    size_t nframes = kipl::io::GetTIFFDims(fname,dims);

    NICORE_COMPARE(dims[0], 145UL);
    NICORE_COMPARE(dims[1], 249UL);
    NICORE_COMPARE(nframes, 5);

    auto dimsv=kipl::io::GetTIFFDims(fname);

    NICORE_COMPARE(dimsv.size(), 3UL);
    NICORE_COMPARE(dimsv[0], 145UL);
    NICORE_COMPARE(dimsv[1], 249UL);
    NICORE_COMPARE(dimsv[2], 5UL);

    float minvals[5]={4032.0f,4443.0f,5244.0f,5849.0f,3687.0f};
    float maxvals[5]={65192.0f,65534.0f,65534.0f,57957.0f,42548.0f};

    std::vector<size_t> crop={10,10,100,100};

    kipl::base::TImage<float,2> img, img_crop;

    kipl::base::TImage<float,3> img3ref(dimsv);
    for (size_t i = 0 ; i<nframes; ++i) {
        kipl::io::ReadTIFF(img,fname,{},i);
        std::copy_n(img.GetDataPtr(),img.Size(),img3ref.GetLinePtr(0,i));

        NICORE_COMPARE(img.Size(0), 145UL);
        NICORE_COMPARE(img.Size(1), 249UL);

        float *mi=std::min_element(img.GetDataPtr(),img.GetDataPtr()+img.Size());
        NICORE_COMPARE(*mi, minvals[i]);

        float *ma=std::max_element(img.GetDataPtr(),img.GetDataPtr()+img.Size());
        NICORE_COMPARE(*ma, maxvals[i]);

        kipl::io::ReadTIFF(img_crop,fname.c_str(),crop,i);
        NICORE_COMPARE(img_crop.Size(0), 90UL);
        NICORE_COMPARE(img_crop.Size(1), 90UL);

        for (size_t y=0; y<img_crop.Size(1); ++y) {
            float *pLine0=img.GetLinePtr(y+crop[1])+crop[0];
            float *pLine1=img_crop.GetLinePtr(y);

            for (size_t x=0; x<img_crop.Size(0); x++)
                NICORE_COMPARE(pLine1[x], pLine0[x]);
        }
    }

    kipl::base::TImage<float,3> img3;
    kipl::io::ReadTIFF(img3,fname);

    NICORE_COMPARE(img3.Size(0), img3ref.Size(0));
    NICORE_COMPARE(img3.Size(1), img3ref.Size(1));
    NICORE_COMPARE(img3.Size(2), img3ref.Size(2));

    for (size_t i=0; i<img3.Size(); ++i) {
        NICORE_COMPARE(img3[i], img3ref[i]);
    }

    kipl::io::WriteTIFF(img3ref,"test.tif");
    img3.FreeImage();
    kipl::io::ReadTIFF(img3,"test.tif");

    NICORE_COMPARE(img3.Size(0), img3ref.Size(0));
    NICORE_COMPARE(img3.Size(1), img3ref.Size(1));
    NICORE_COMPARE(img3.Size(2), img3ref.Size(2));

    for (size_t i=0; i<img3.Size(); ++i) {
        NICORE_COMPARE(img3[i], img3ref[i]);
    }

    kipl::base::TImage<float,3> img3ref2=img3ref;
    img3ref2+=1.0f;

    kipl::io::WriteTIFF(img3ref2,"test.tif",kipl::base::UInt16,kipl::base::ImagePlaneXY,true);

    img3.FreeImage();
    kipl::io::ReadTIFF(img3,"test.tif");

    NICORE_COMPARE(img3.Size(0), img3ref.Size(0));
    NICORE_COMPARE(img3.Size(1), img3ref.Size(1));
    NICORE_COMPARE(img3.Size(2), 2*img3ref.Size(2));

    for (size_t i=0; i<img3ref.Size(); ++i) {
        NICORE_COMPARE(img3[i], img3ref[i]);
        NICORE_COMPARE(img3[i+img3ref.Size()], img3ref2[i]);
    }
}

TEST(kiplIOTest, testTIFF32)
{
    std::vector<size_t> dims={100,110,120};

    kipl::base::TImage<float,2> imgref2d(dims);
    kipl::base::TImage<float,3> imgref3d(dims);

    float scale=1.0f/static_cast<float>(imgref2d.Size());
    for (size_t i=0; i<imgref2d.Size(); ++i)
        imgref2d[i]=static_cast<float>(i)*scale;
    kipl::io::WriteTIFF(imgref2d,"tiff32_2D.tif",kipl::base::Float32);

    scale=1.0f/static_cast<float>(imgref3d.Size());
    for (size_t i=0; i<imgref3d.Size(); ++i)
        imgref3d[i]=static_cast<float>(i)*scale;
    kipl::io::WriteTIFF(imgref3d,"tiff32_3D.tif",kipl::base::Float32);

    kipl::base::TImage<float,2> img2d(dims);
    kipl::io::ReadTIFF(img2d,"tiff32_2D.tif");
    NICORE_COMPARE(img2d.Size(0), imgref2d.Size(0));
    NICORE_COMPARE(img2d.Size(1), imgref2d.Size(1));

    for (size_t i=0; i<img2d.Size(); ++i) {
        NICORE_COMPARE(img2d[i], imgref2d[i]);
    }

    kipl::base::TImage<float,3> img3d(dims);
    kipl::io::ReadTIFF(img3d,"tiff32_3D.tif");

    NICORE_COMPARE(img3d.Size(0), imgref3d.Size(0));
    NICORE_COMPARE(img3d.Size(1), imgref3d.Size(1));
    NICORE_COMPARE(img3d.Size(2), imgref3d.Size(2));

    for (size_t i=0; i<img3d.Size(); ++i) {
        NICORE_COMPARE(img3d[i], imgref3d[i]);
    }
}

TEST(kiplIOTest, testTIFFclamp)
{
    GTEST_SKIP() << "Seems to crash";
    // Test accepts a difference of +-1
    std::ostringstream msg;
    std::vector<size_t> dims={100,110,120};

    kipl::base::TImage<float,2> imgref2d(dims);
    kipl::base::TImage<float,3> imgref3d(dims);

    float clampmin=0.1f;
    float clampmax=0.9f;

    float scale=1.0f/static_cast<float>(imgref2d.Size());
    for (size_t i=0; i<imgref2d.Size(); ++i)
        imgref2d[i]=static_cast<float>(i)*scale;
    kipl::io::WriteTIFF(imgref2d,"tiffclamp_2D.tif",clampmin,clampmax);

    scale=1.0f/static_cast<float>(imgref3d.Size());
    for (size_t i=0; i<imgref3d.Size(); ++i)
        imgref3d[i]=static_cast<float>(i)*scale;
    kipl::io::WriteTIFF(imgref3d,"tiffclamp_3D.tif",clampmin,clampmax);

    kipl::base::TImage<float,2> img2d(dims);
    kipl::io::ReadTIFF(img2d,"tiffclamp_2D.tif");
    NICORE_COMPARE(img2d.Size(0), imgref2d.Size(0));
    NICORE_COMPARE(img2d.Size(1), imgref2d.Size(1));

    float slope=0.0f;
    float intercept=0.0f;
    kipl::io::GetSlopeOffset(img2d.info.sDescription,slope,intercept);

//    NICORE_COMPARE(slope, static_cast<float>(std::numeric_limits<unsigned short>::max())/(clampmax-clampmin));
//    NICORE_COMPARE(intercept, clampmin);

    for (size_t i=0; i<img2d.Size(); ++i) {

        float val=(min(max(imgref2d[i],clampmin),clampmax)-clampmin)*static_cast<float>(std::numeric_limits<unsigned short>::max())/(clampmax-clampmin);
        float diff=fabs(img2d[i]-static_cast<float>(static_cast<unsigned short>(val)));

        msg.str("");
        msg<<"i="<<i<<", val="<<val<<", img2d[i]="<<img2d[i]<<", diff="<<diff;

        ASSERT_TRUE(fabs(img2d[i]-val)<=1.0f) << msg.str().c_str();
    }

    kipl::base::TImage<float,3> img3d(dims);
    kipl::io::ReadTIFF(img3d,"tiffclamp_3D.tif");

    NICORE_COMPARE(img3d.Size(0), imgref3d.Size(0));
    NICORE_COMPARE(img3d.Size(1), imgref3d.Size(1));
    NICORE_COMPARE(img3d.Size(2), imgref3d.Size(2));

    for (size_t i=0; i<img3d.Size(); ++i) {
        float val=(min(max(imgref3d[i],clampmin),clampmax)-clampmin)*static_cast<float>(std::numeric_limits<unsigned short>::max())/(clampmax-clampmin);
        float diff=fabs(img2d[i]-static_cast<float>(static_cast<unsigned short>(val)));

        msg.str("");
        msg<<"i="<<i<<", val="<<val<<", img3d[i]="<<img3d[i]<<", diff="<<diff;

        ASSERT_TRUE(fabs(img3d[i]-val)<=1.0f) << msg.str().c_str();

    }
}

TEST(kiplIOTest, testIOStack_enums)
{
    kipl::io::eFileType ft;

    string2enum("TIFF8bits",ft);
    NICORE_COMPARE(ft, kipl::io::TIFF8bits);

    string2enum("TIFF16bits",ft);
    NICORE_COMPARE(ft, kipl::io::TIFF16bits);

   string2enum("TIFFfloat",ft);
    NICORE_COMPARE(ft, kipl::io::TIFFfloat);

    string2enum("TIFF8bitsMultiFrame",ft);
    NICORE_COMPARE(ft, kipl::io::TIFF8bitsMultiFrame);

    string2enum("TIFF16bitsMultiFrame",ft);
    NICORE_COMPARE(ft, kipl::io::TIFF16bitsMultiFrame);

    string2enum("TIFFfloatMultiFrame",ft);
    NICORE_COMPARE(ft, kipl::io::TIFFfloatMultiFrame);

    string2enum("NeXusfloat",ft);
    NICORE_COMPARE(ft, kipl::io::NeXusfloat);

    string2enum("NeXus16bits",ft);
    NICORE_COMPARE(ft, kipl::io::NeXus16bits);

    string2enum("PNG8bits",ft);
    NICORE_COMPARE(ft, kipl::io::PNG8bits);

    string2enum("PNG16bits",ft);
    NICORE_COMPARE(ft, kipl::io::PNG16bits);

    // enum 2 string

    NICORE_COMPARE(enum2string(kipl::io::TIFF8bits), std::string("TIFF8bits"));
    NICORE_COMPARE(enum2string(kipl::io::TIFF16bits), std::string("TIFF16bits"));
    NICORE_COMPARE(enum2string(kipl::io::TIFFfloat), std::string("TIFFfloat"));
    NICORE_COMPARE(enum2string(kipl::io::TIFF8bitsMultiFrame), std::string("TIFF8bitsMultiFrame"));
    NICORE_COMPARE(enum2string(kipl::io::TIFF16bitsMultiFrame), std::string("TIFF16bitsMultiFrame"));
    NICORE_COMPARE(enum2string(kipl::io::TIFFfloatMultiFrame), std::string("TIFFfloatMultiFrame"));

    NICORE_COMPARE(enum2string(kipl::io::NeXusfloat), std::string("NeXusfloat"));
    NICORE_COMPARE(enum2string(kipl::io::NeXus16bits), std::string("NeXus16bits"));

    NICORE_COMPARE(enum2string(kipl::io::PNG8bits), std::string("PNG8bits"));
    NICORE_COMPARE(enum2string(kipl::io::PNG16bits), std::string("PNG16bits"));
}
