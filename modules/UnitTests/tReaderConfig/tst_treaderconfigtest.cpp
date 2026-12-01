// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <iostream>

#include <sstream>
#include <list>
#include <vector>
#include <map>
#include <string>
#include <cmath>
#include <algorithm>
#include <filesystem> 
namespace fs = std::filesystem;

#include <base/KiplException.h>
#include <math/median.h>
#include <analyzefileext.h>
#include <fileset.h>
#include <buildfilelist.h>
#include <imagereader.h>
#include <imagewriter.h>
#include <readerexception.h>
#include <strings/filenames.h>
#include <folders.h>

// Fixture: Qt Test built one object for all test functions; GoogleTest builds the fixture (and runs its
// constructor) for every test.
class TReaderConfigTest : public ::testing::Test
{
protected:
    TReaderConfigTest();
    std::vector<float> goldenAngles(int n, int start, float arc);
protected:
    kipl::base::TImage<float> gradimg;
};

TReaderConfigTest::TReaderConfigTest() :
    gradimg({100,120})
{

    std::iota(gradimg.GetDataPtr(),gradimg.GetDataPtr()+gradimg.Size(),0);

    ImageWriter writer;

    writer.write(gradimg,"testread.tif");
    writer.write(gradimg,"testread.fits");
    
}

std::vector<float> TReaderConfigTest::goldenAngles(int n, int start, float arc)
{
   std::vector<float> gv;
   float phi=0.5f*(1.0f+sqrt(5.0f));

   for (int i=0; i<n; ++i)
       gv.push_back(static_cast<float>(fmod((i+start)*phi*arc,180)));

   return gv;
}

TEST_F(TReaderConfigTest, testAnalyzeFileExt)
{
    // Tests functions in analyzefileext.h
    readers::eExtensionTypes et;
    string2enum("txt", et);  NICORE_COMPARE(et, readers::ExtensionTXT);
    string2enum(".txt", et);  NICORE_COMPARE(et, readers::ExtensionTXT);
    string2enum("tXt", et);  NICORE_COMPARE(et, readers::ExtensionTXT);

    string2enum("dmp", et);  NICORE_COMPARE(et, readers::ExtensionDMP);
    string2enum("dat", et);  NICORE_COMPARE(et, readers::ExtensionDAT);
    string2enum("xml", et);  NICORE_COMPARE(et, readers::ExtensionXML);
    string2enum("raw", et);  NICORE_COMPARE(et, readers::ExtensionRAW);
    string2enum("fit", et);  NICORE_COMPARE(et, readers::ExtensionFITS);
    string2enum("fts", et);  NICORE_COMPARE(et, readers::ExtensionFITS);
    string2enum("fits", et); NICORE_COMPARE(et, readers::ExtensionFITS);
    string2enum("png", et);  NICORE_COMPARE(et, readers::ExtensionPNG);
    string2enum("jpg", et);  NICORE_COMPARE(et, readers::ExtensionJPG);
    string2enum("jpeg", et); NICORE_COMPARE(et, readers::ExtensionJPG);
    string2enum("tif", et);  NICORE_COMPARE(et, readers::ExtensionTIFF);
    string2enum("tiff", et); NICORE_COMPARE(et, readers::ExtensionTIFF);
    string2enum("hdf", et);  NICORE_COMPARE(et, readers::ExtensionHDF5);
    string2enum("hdf4", et); NICORE_COMPARE(et, readers::ExtensionHDF4);
    string2enum("hd4", et);  NICORE_COMPARE(et, readers::ExtensionHDF4);
    string2enum("hdf5", et); NICORE_COMPARE(et, readers::ExtensionHDF5);
    string2enum("hd5", et);  NICORE_COMPARE(et, readers::ExtensionHDF5);
    string2enum("seq", et); NICORE_COMPARE(et, readers::ExtensionSEQ);

    ASSERT_THROW({string2enum("xyz",et);}, kipl::base::KiplException);
    NICORE_COMPARE(enum2string(readers::ExtensionTXT), std::string("txt"));
    NICORE_COMPARE(enum2string(readers::ExtensionDMP), std::string("dmp"));
    NICORE_COMPARE(enum2string(readers::ExtensionDAT), std::string("dat"));
    NICORE_COMPARE(enum2string(readers::ExtensionXML), std::string("xml"));
    NICORE_COMPARE(enum2string(readers::ExtensionRAW), std::string("raw"));
    NICORE_COMPARE(enum2string(readers::ExtensionFITS), std::string("fit"));
    NICORE_COMPARE(enum2string(readers::ExtensionPNG), std::string("png"));
    NICORE_COMPARE(enum2string(readers::ExtensionJPG), std::string("jpg"));
    NICORE_COMPARE(enum2string(readers::ExtensionTIFF), std::string("tif"));
    NICORE_COMPARE(enum2string(readers::ExtensionHDF), std::string("hdf"));
    NICORE_COMPARE(enum2string(readers::ExtensionHDF4), std::string("hd4"));
    NICORE_COMPARE(enum2string(readers::ExtensionHDF5), std::string("hd5"));
    NICORE_COMPARE(enum2string(readers::ExtensionSEQ), std::string("seq"));

    ASSERT_THROW({enum2string(static_cast<readers::eExtensionTypes>(999));}, kipl::base::KiplException);
    NICORE_COMPARE(readers::GetFileExtensionType("test.fits"), readers::ExtensionFITS);
    NICORE_COMPARE(readers::GetFileExtensionType("test000.tif"), readers::ExtensionTIFF);
    NICORE_COMPARE(readers::GetFileExtensionType("test.tif.fits"), readers::ExtensionFITS);

    std::ostringstream msg;

    msg<<readers::ExtensionDAT<<","<<readers::ExtensionFITS;
    NICORE_COMPARE(msg.str(), std::string("dat,fit"));
}

TEST_F(TReaderConfigTest, testDataSetBase)
{
    FileSet l1,l2;

    NICORE_COMPARE(l1.m_nFirst, 0);
    NICORE_COMPARE(l1.m_nLast, 99);
    NICORE_COMPARE(l1.m_nStep, 1);
    NICORE_COMPARE(l1.m_nStride, 1);
    NICORE_COMPARE(l1.m_nRepeat, 1);
    NICORE_COMPARE(l1.getId(), 0);
    NICORE_COMPARE(l2.getId(), 1);
    NICORE_COMPARE(l1.m_sFilemask, std::string("image_####.tif"));
    NICORE_COMPARE(l1.m_sVariableName, std::string("image"));
    ASSERT_TRUE(l1.m_nSkipList.empty());

    std::string xml;
    xml="<first>10</first>\n"
        "<last>200</last>\n"
        "<step>11</step>\n"
        "<stride>20</stride>\n"
        "<repeat>5</repeat>\n"
        "<filemask>new_####.tif</filemask>\n"
        "<variablename>new</variablename>\n"
        "<skiplist>1 2 3 4</skiplist>\n";

    l1.ParseXML(xml);
    NICORE_COMPARE(l1.m_nFirst, 10);
    NICORE_COMPARE(l1.m_nLast, 200);
    NICORE_COMPARE(l1.m_nStep, 11);
    NICORE_COMPARE(l1.m_nStride, 20);
    NICORE_COMPARE(l1.m_nRepeat, 5);

    NICORE_COMPARE(l1.m_sFilemask, std::string("new_####.tif"));
    NICORE_COMPARE(l1.m_sVariableName, std::string("new"));
    NICORE_COMPARE(l1.m_nSkipList.size(), size_t(4));

    std::string xml2=l1.WriteXML(0);

    l2.ParseXML(xml2);
    NICORE_COMPARE(l1.m_nFirst, l2.m_nFirst);
    NICORE_COMPARE(l1.m_nLast, l2.m_nLast);
    NICORE_COMPARE(l1.m_nStep, l2.m_nStep);
    NICORE_COMPARE(l1.m_nStride, l2.m_nStride);
    NICORE_COMPARE(l1.m_nRepeat, l2.m_nRepeat);

    NICORE_COMPARE(l1.m_sFilemask, l2.m_sFilemask);
    NICORE_COMPARE(l1.m_sVariableName, l2.m_sVariableName);
    NICORE_COMPARE(l1.m_nSkipList.size(), l2.m_nSkipList.size());

//    kipl::base::TImage<float,2> Load(int idx, kipl::base::eImageRotate rot, kipl::base::eImageFlip flip, size_t *crop=nullptr);
//    kipl::base::TImage<float,3> Load(kipl::base::eImageRotate rot,kipl::base::eImageFlip flip, size_t *crop=nullptr);
}

TEST_F(TReaderConfigTest, testBuildFileListAngles)
{
    std::vector<FileSet> il;
    FileSet fs;
    fs.m_nFirst=0;
    fs.m_nLast=10;
    il.push_back(fs);

    std::map<float,std::string> list1=BuildProjectionFileList(il, 0, 0, 180);
    NICORE_COMPARE(list1.size(), static_cast<size_t>(fs.m_nLast-fs.m_nFirst+1));
    float angle=0.0f;
    for (auto & item : list1)
    {
        NICORE_COMPARE(item.first, angle);
        angle+=1;
    }

    // Starting from zero index
    std::map<float,std::string> list2=BuildProjectionFileList(il, 1, 0, 180);
    NICORE_COMPARE(list2.size(), static_cast<size_t>(fs.m_nLast-fs.m_nFirst+1));
    auto gv=goldenAngles(11,0,180.0f);
    std::sort(gv.begin(),gv.end());
    auto git=gv.begin();
    for (auto & item : list2)
    {
        NICORE_COMPARE(item.first, *git);
        ++git;
    }

    // Pick sequence from 10 to 20 with start index 0

    std::vector<FileSet> il3;
    FileSet fs3;
    fs3.m_nFirst=10;
    fs3.m_nLast=20;
    il3.push_back(fs3);
    std::map<float,std::string> list4=BuildProjectionFileList(il3, 1, 0, 180);
    NICORE_COMPARE(list4.size(), static_cast<size_t>(fs.m_nLast-fs.m_nFirst+1));
    auto gv2=goldenAngles(11,10,180.0f);
    std::sort(gv2.begin(),gv2.end());
    git=gv2.begin();
    for (auto & item : list4)
    {
        NICORE_COMPARE(item.first, *git);
        ++git;
    }

    // Starting from index 10

    std::vector<FileSet> il2;
    FileSet fs2;
    fs2.m_nFirst=10;
    fs2.m_nLast=20;
    il2.push_back(fs2);
    std::map<float,std::string> list3=BuildProjectionFileList(il2, 1, 10, 180);
    NICORE_COMPARE(list3.size(), static_cast<size_t>(fs.m_nLast-fs.m_nFirst+1));
    git=gv.begin();
    for (auto & item : list3)
    {
        NICORE_COMPARE(item.first, *git);
        ++git;
    }

    // Pick sequence from 20 to 30 with start index 10

    std::vector<FileSet> il4;
    FileSet fs4;
    fs4.m_nFirst=20;
    fs4.m_nLast=30;
    il4.push_back(fs4);
    std::map<float,std::string> list5=BuildProjectionFileList(il4, 1, 10, 180);
    NICORE_COMPARE(list5.size(), static_cast<size_t>(fs4.m_nLast-fs4.m_nFirst+1));

    git=gv2.begin();
    for (auto & item : list5)
    {
        NICORE_COMPARE(item.first, *git);
        ++git;
    }
}

TEST_F(TReaderConfigTest, testImageSize)
{
    ImageReader reader;

    auto dimstiff = reader.imageSize("testread.tif");
    std::cout << dimstiff[0] << " " << dimstiff[1] << " " << dimstiff[2] << std::endl;
    NICORE_COMPARE(dimstiff[0], gradimg.Size(0));
    NICORE_COMPARE(dimstiff[1], gradimg.Size(1));
    NICORE_COMPARE(dimstiff[2], 1UL);
    NICORE_COMPARE(dimstiff.size(), 3UL);

    auto dimsfits = reader.imageSize("testread.fits");
    std::cout << dimsfits[0] << " " << dimsfits[1] << " " << dimsfits[2] << std::endl;
    NICORE_COMPARE(dimsfits[0], gradimg.Size(0));
    NICORE_COMPARE(dimsfits[1], gradimg.Size(1));
    NICORE_COMPARE(dimsfits[2], 1UL);
    NICORE_COMPARE(dimsfits.size(), 3UL);

     ASSERT_THROW(reader.imageSize("dfgdgdfbvxssrgsxdf.fits"), ReaderException);
}

TEST_F(TReaderConfigTest, testRead)
{

    ImageReader reader;

    auto tmp = reader.Read("testread.tif");

    NICORE_COMPARE(tmp.Size(0), gradimg.Size(0));
    NICORE_COMPARE(tmp.Size(1), gradimg.Size(1));

    for (size_t i=0; i<gradimg.Size(); ++i)
        NICORE_COMPARE(tmp[i], gradimg[i]);

    auto tmpfits = reader.Read("testread.fits");

    NICORE_COMPARE(tmpfits.Size(0), gradimg.Size(0));
    NICORE_COMPARE(tmpfits.Size(1), gradimg.Size(1));

    for (size_t i=0; i<gradimg.Size(); ++i)
        NICORE_COMPARE(tmpfits[i], gradimg[i]);
}

TEST_F(TReaderConfigTest, testCroppedRead)
{ 
    ImageReader reader;

    std::vector<size_t> roi={20,20,30,30};

    auto tmp = reader.Read("testread.tif", kipl::base::ImageFlipNone, kipl::base::ImageRotateNone,1.0f,roi);

    NICORE_COMPARE(tmp.Size(0), roi[2]-roi[0]);
    NICORE_COMPARE(tmp.Size(1), roi[3]-roi[1]);

    size_t idx=0UL;
    for (size_t  y = roi[1]; y < roi[3]; ++y)
        for (size_t x = roi[0]; x < roi[2]; ++x, ++idx)
            NICORE_COMPARE(tmp[idx], gradimg(x,y));

    std::vector<size_t> roi2={200,20,30,30};

    ASSERT_THROW({
                                 auto t=reader.Read("testread.tif", kipl::base::ImageFlipNone, kipl::base::ImageRotateNone,1.0f,roi2);
                             }, ReaderException);

    auto tmpfits = reader.Read("testread.fits", kipl::base::ImageFlipNone, kipl::base::ImageRotateNone,1.0f,roi);

    NICORE_COMPARE(tmpfits.Size(0), roi[2]-roi[0]);
    NICORE_COMPARE(tmpfits.Size(1), roi[3]-roi[1]);

    idx=0UL;
    for (size_t  y = roi[1]; y < roi[3]; ++y)
        for (size_t x = roi[0]; x < roi[2]; ++x, ++idx)
            NICORE_COMPARE(tmpfits[idx], gradimg(x,y));
}

TEST_F(TReaderConfigTest, testGetDose)
{
    ImageReader reader;
    std::vector<size_t> doseROI={20,20,30,30};
    float dose=reader.projectionDose("testread.tif",doseROI);
    std::vector<float> means(doseROI[3]-doseROI[1],0.0f);

    for (size_t y=doseROI[1]; y<doseROI[3]; ++y)
    {
        for (size_t x=doseROI[0]; x<doseROI[2]; ++x)
            means[y-doseROI[1]] += gradimg(x,y);
        means[y-doseROI[1]]/=doseROI[2]-doseROI[0];
    }
    float refDose = 0.0f;
    kipl::math::median(means,&refDose);

    NICORE_COMPARE(dose, refDose);
}

TEST_F(TReaderConfigTest, testCreateDirectories)
{
    // void CheckFolders(const std::string &path, bool create);

    std::string path1 = "a/b/c";
    kipl::strings::filenames::CheckPathSlashes(path1,false);
    try {
        std::filesystem::remove_all(path1);
    }
    catch (std::filesystem::filesystem_error &e)
    {
        std::cout << e.what() << std::endl;
    }

    ASSERT_THROW({ CheckFolders(path1,false); }, ReaderException);
    CheckFolders(path1,true);
    ASSERT_TRUE(fs::is_directory(path1));

    CheckFolders(path1,true);

    fs::remove_all("a");

    std::string path2 = "a2/b/c/";
    kipl::strings::filenames::CheckPathSlashes(path2,true);
    CheckFolders(path2,true);
    ASSERT_TRUE(fs::is_directory(path2));
    fs::remove_all("a2");
}
