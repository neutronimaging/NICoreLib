// GoogleTest version of the former Qt Test program (same test names and checks).
// QDir/QFile/QStringList are replaced by std::filesystem and std::ofstream (see testDirAnalyzer for the listing).
#include <nicore_test.h>

#include <io/DirAnalyzer.h>
#include <strings/filenames.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

// Writes N files named after mask (indices first ... first+N-1) into the working directory, each containing its own
// name. Also creates the folder "data" (unused, as in the Qt Test version).
void MakeFiles(std::string mask, int N, int first)
{
    std::error_code ec;
    fs::create_directory("data", ec);

    std::string fname,ext;
    for (int i=0; i<N; ++i) {
        kipl::strings::filenames::MakeFileName(mask,i+first,fname,ext,'#');
        std::ofstream f(fname, std::ios::out | std::ios::trunc);
        if (!f) {
            std::cerr << "tdiranalysistest: failed to create test file " << fname << "\n";
            return;
        }
        f.write(fname.c_str(), static_cast<std::streamsize>(fname.size()));
    }
}

// Reference listing for DirAnalyzer::GetDirList (was QDir::entryList(QDir::AllEntries | QDir::Hidden)): all entries
// of the folder plus "." and "..". Sockets, FIFOs and broken links (QDir::System) are not expected in the build folder.
std::set<std::string> referenceListing(const fs::path &path)
{
    std::set<std::string> names = {".", ".."};
    for (const auto &entry : fs::directory_iterator(path))
        names.insert(entry.path().filename().string());
    return names;
}

}   // namespace

TEST(TDirAnalysisTest, testGetDirList)
{
    kipl::io::DirAnalyzer da;
    std::string path="testfiles";
    std::string mask0 = "file_####.fits";

    std::vector<std::string> fl0;

    std::fstream fs;

    std::string fname, fullname;
    std::string ext;

    std::error_code ec;   // std::filesystem spelled out: the local std::fstream above is called fs
    if (!std::filesystem::exists(path))
        std::filesystem::create_directory(path, ec);

    for (int i=0; i<10; ++i) {
        kipl::strings::filenames::MakeFileName(mask0,i,fname,ext,'#','0');
        fl0.push_back(fname);
        fullname = path + kipl::strings::filenames::slash + fname;
        fs.open(fullname.c_str(), std::ios::out);
        fs.close();
    }
    std::string mask1 = "elif_###.tif";
    for (int i=4; i<6; ++i) {
        kipl::strings::filenames::MakeFileName(mask1,i,fname,ext,'#','0');
        fl0.push_back(fname);

        fullname = path + kipl::strings::filenames::slash + fname;
        fs.open(fullname.c_str(), std::ios::out);
        fs.close();
    }

    std::vector<std::string> flist=da.GetDirList(path);

    std::cout << flist.size() << ", " << fl0.size() << "\n";
    ASSERT_TRUE(flist.size()==fl0.size()+2);
    for (auto it=fl0.begin(); it!=fl0.end(); ++it) {
        ASSERT_TRUE(std::find(flist.begin(),flist.end(),*it)!=flist.end());
    }
}

TEST(TDirAnalysisTest, testGetFileMask)
{
    kipl::io::DirAnalyzer da;
    kipl::io::FileItem fi;
    fi=da.GetFileMask("file_0123.tif");
    NICORE_COMPARE(fi.m_sMask,std::string("file_####.tif"));
    NICORE_COMPARE(fi.m_nIndex,123);
    NICORE_COMPARE(fi.m_sExt,std::string("tif"));

    fi=da.GetFileMask("file0_0231.fits");
    NICORE_COMPARE(fi.m_sMask,std::string("file0_####.fits"));
    NICORE_COMPARE(fi.m_nIndex,231);
    NICORE_COMPARE(fi.m_sExt,std::string("fits"));

    fi=da.GetFileMask("file_abc.tif");
    NICORE_COMPARE(fi.m_sMask,std::string("file_abc.tif"));
    NICORE_COMPARE(fi.m_nIndex,-1);
    NICORE_COMPARE(fi.m_sExt,std::string("tif"));

    fi=da.GetFileMask("file_abc");
    NICORE_COMPARE(fi.m_sMask,std::string("file_abc"));
    NICORE_COMPARE(fi.m_nIndex,-1);
    NICORE_COMPARE(fi.m_sExt,std::string(""));

    fi=da.GetFileMask("file_0001");
    NICORE_COMPARE(fi.m_sMask,std::string("file_####"));
    NICORE_COMPARE(fi.m_nIndex,1);
    NICORE_COMPARE(fi.m_sExt,std::string(""));

    fi=da.GetFileMask("file1_0002");
    NICORE_COMPARE(fi.m_sMask,std::string("file1_####"));
    NICORE_COMPARE(fi.m_nIndex,2);
    NICORE_COMPARE(fi.m_sExt,std::string(""));
}

TEST(TDirAnalysisTest, testAnalyzeDirList)
{
    // Basic list
    std::string mask0 = "file_####.fits";

    std::vector<std::string> fl0;

    std::string fname;
    std::string ext;
    // Simple case: only one mask index in sequence
    for (int i=0; i<10; ++i) {
        kipl::strings::filenames::MakeFileName(mask0,i,fname,ext,'#','0');
        fl0.push_back(fname);
    }

    kipl::io::DirAnalyzer da;
    std::map<std::string,std::pair<int,int> > masks0;
    da.AnalyzeDirList(fl0,masks0);

    ASSERT_TRUE(masks0.size() == 1);
    ASSERT_TRUE(masks0.find(mask0) != masks0.end());
    ASSERT_TRUE(masks0[mask0].first == 0 );
    ASSERT_TRUE(masks0[mask0].second == 9 );

    // Simple case: two masks index in sequence
    std::string mask1 = "elif_###.tif";
    for (int i=4; i<6; ++i) {
        kipl::strings::filenames::MakeFileName(mask1,i,fname,ext,'#','0');
        fl0.push_back(fname);
    }

    fl0.push_back(".");
    fl0.push_back("..");
    da.AnalyzeDirList(fl0,masks0);

    for (auto it=masks0.begin(); it!=masks0.end(); ++it)
        std::cout<<it->first<<" "<<it->second.first<<" "<<it->second.second<<std::endl;

    ASSERT_TRUE(masks0.size() == 2);
    ASSERT_TRUE(masks0.find(mask0) != masks0.end());
    ASSERT_TRUE(masks0[mask0].first == 0 );
    ASSERT_TRUE(masks0[mask0].second == 9 );

    ASSERT_TRUE(masks0.find(mask1) != masks0.end());
    ASSERT_TRUE(masks0[mask1].first == 4 );
    ASSERT_TRUE(masks0[mask1].second == 5 );
}

TEST(TDirAnalysisTest, testFileItem)
{
    kipl::io::FileItem fi;

    ASSERT_TRUE(fi.m_nIndex==0);
    ASSERT_TRUE(fi.m_sExt=="tif");
    ASSERT_TRUE(fi.m_sMask=="noname_####.tif");
    ASSERT_TRUE(fi.m_sPath=="");

    kipl::io::FileItem fi2("hepp_####.abc",1,"abc","/home/data/");
    ASSERT_TRUE(fi2.m_nIndex==1);
    ASSERT_TRUE(fi2.m_sExt=="abc");
    ASSERT_TRUE(fi2.m_sMask=="hepp_####.abc");

    fi=fi2;

    ASSERT_TRUE(fi2.m_nIndex==fi.m_nIndex);
    ASSERT_TRUE(fi2.m_sExt==fi.m_sExt);
    ASSERT_TRUE(fi2.m_sMask==fi.m_sMask);
    ASSERT_TRUE(fi2.m_sPath==fi.m_sPath);
}

TEST(TDirAnalysisTest, testDirAnalyzer) // todo Check for redundant parts
{
    MakeFiles("test_####.fits",5,1);
    MakeFiles("test2_#####.fits",3,6);

    kipl::io::DirAnalyzer di;

    kipl::io::FileItem fi=di.GetFileMask("hepp_1234.xyz");

    ASSERT_TRUE(fi.m_nIndex==1234);
    ASSERT_TRUE(fi.m_sExt=="xyz");
    ASSERT_TRUE(fi.m_sMask=="hepp_####.xyz");
    ASSERT_TRUE(fi.m_sPath=="");

    kipl::io::FileItem fi2=di.GetFileMask("hopp2_56780.abc");

    ASSERT_TRUE(fi2.m_nIndex==56780);
    ASSERT_TRUE(fi2.m_sExt=="abc");
    ASSERT_TRUE(fi2.m_sMask=="hopp2_#####.abc");
    ASSERT_TRUE(fi2.m_sPath=="");

    kipl::io::FileItem fi3=di.GetFileMask("hopp567.xyz");

    ASSERT_TRUE(fi3.m_nIndex==567);
    ASSERT_TRUE(fi3.m_sExt=="xyz");
    ASSERT_TRUE(fi3.m_sMask=="hopp###.xyz");
    ASSERT_TRUE(fi3.m_sPath=="");

    std::string fname="/home/data/hopp_567.xyz";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::io::FileItem fi4=di.GetFileMask(fname);

    ASSERT_TRUE(fi4.m_nIndex==567);
    ASSERT_TRUE(fi4.m_sExt=="xyz");
    std::cout << fi4.m_sMask << "  vs. /home/data/hopp_###.xyz\n";
    std::string ref = "/home/data/hopp_###.xyz";
    kipl::strings::filenames::CheckPathSlashes(ref,false);
    NICORE_COMPARE(fi4.m_sMask,ref);
    std::cout<<fi4.m_sPath<<std::endl;
    ref = "/home/data/";
    kipl::strings::filenames::CheckPathSlashes(ref,false);
    NICORE_COMPARE(fi4.m_sPath,ref);

    std::string path=fs::current_path().string();
    std::vector<std::string> dirlist=di.GetDirList(path);

    int cnt,first,last;

    const std::set<std::string> reference=referenceListing(fs::current_path());
    std::ostringstream msg;
    msg<<"di size="<<dirlist.size()<<", reference size="<<reference.size();

    ASSERT_TRUE(reference.size()==dirlist.size()) << msg.str().c_str();

    for (auto it=dirlist.begin(); it!=dirlist.end(); ++it)
        ASSERT_TRUE(reference.count(*it)==1) << *it;

    di.AnalyzeMatchingNames("test_####.fits",cnt,first,last);
    ASSERT_TRUE(cnt==5);
    ASSERT_TRUE(first==1);
    ASSERT_TRUE(last==5);

    di.AnalyzeMatchingNames("test2_#####.fits",cnt,first,last);
    ASSERT_TRUE(cnt==3);
    ASSERT_TRUE(first==6);
    ASSERT_TRUE(last==8);
}

TEST(TDirAnalysisTest, testCountLinesInFile)
{
    std::string fname="listfile.txt";
    std::error_code ec;
    fs::remove(fname, ec);
    std::ofstream outfile(fname.c_str());

    int N=5;
    for (int i=0; i<N; i++)
    {
        outfile<<i<<", text"<<i<<".fits"<<std::endl;
    }

    kipl::io::DirAnalyzer da;

    int cnt=0;
    da.AnalyzeFileList(fname,cnt);

    ASSERT_TRUE(N==cnt);
}
