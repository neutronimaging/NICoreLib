// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <iostream>

#include <string>
#include <strings/filenames.h>
#include <strings/miscstring.h>
#include <strings/string2array.h>

TEST(TKIPLStringsTest, testMakeFileName)
{
    std::string mask="test_###.txt";
    std::string fname,ext;
    std::string validation_name="test_001.txt";
    std::string validation_ext=".txt";

    kipl::strings::filenames::MakeFileName(mask,1,fname,ext,'#','0');

    ASSERT_TRUE(fname==validation_name);
    ASSERT_TRUE(ext==validation_ext);

    mask="test#.abc";
    validation_name="test100.abc";
    validation_ext=".abc";

    kipl::strings::filenames::MakeFileName(mask,100,fname,ext,'#','0');

    ASSERT_TRUE(fname==validation_name);
    ASSERT_TRUE(ext==validation_ext);
}

TEST(TKIPLStringsTest, testGetStrNum)
{
}

TEST(TKIPLStringsTest, testStripFileName)
{
    std::string fname;
    std::string name;
    std::string path;
    std::vector<std::string> ext;

    fname="file01.txt";
    kipl::strings::filenames::StripFileName(fname,path,name,ext);
    #ifndef _MSC_VER
        std::string ref="./";
    #else
        std::string ref= "";
    #endif
    kipl::strings::filenames::CheckPathSlashes(ref,false);

    NICORE_COMPARE(path, ref);
    NICORE_COMPARE(name, std::string("file01"));
    NICORE_COMPARE(ext[0], std::string(".txt"));

    fname="file01.txt.csv";
    kipl::strings::filenames::StripFileName(fname,path,name,ext);
    NICORE_COMPARE(path, ref);
    NICORE_COMPARE(name, std::string("file01"));
    NICORE_COMPARE(ext[0], std::string(".txt"));
    NICORE_COMPARE(ext[1], std::string(".csv"));

    fname="w/file01.txt";
    kipl::strings::filenames::CheckPathSlashes(fname,false);

    kipl::strings::filenames::StripFileName(fname,path,name,ext);
    ref = "w/";
    kipl::strings::filenames::CheckPathSlashes(ref,false);

    NICORE_COMPARE(path, ref);
    NICORE_COMPARE(name, std::string("file01"));
    NICORE_COMPARE(ext[0], std::string(".txt"));

    fname="/w/file01.txt";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::strings::filenames::StripFileName(fname,path,name,ext);
    ref = "/w/";
    kipl::strings::filenames::CheckPathSlashes(ref,false);
    NICORE_COMPARE(path, ref);
    NICORE_COMPARE(name, std::string("file01"));
    NICORE_COMPARE(ext[0], std::string(".txt"));

    fname="q/w/file01.txt";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::strings::filenames::StripFileName(fname,path,name,ext);
    ref = "q/w/";
    kipl::strings::filenames::CheckPathSlashes(ref,false);
    std::cout << path.c_str() << " " << ", " << " " << ref.c_str() << std::endl;
    NICORE_COMPARE(path, ref);
    NICORE_COMPARE(name, std::string("file01"));
    NICORE_COMPARE(ext[0], std::string(".txt"));

    fname="/q/w/file01.txt";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::strings::filenames::StripFileName(fname,path,name,ext);
    ref = "/q/w/";
    kipl::strings::filenames::CheckPathSlashes(ref,false);
    NICORE_COMPARE(path, ref);
    NICORE_COMPARE(name, std::string("file01"));
    NICORE_COMPARE(ext[0], std::string(".txt"));

    fname="w/file01.txt.csv";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::strings::filenames::StripFileName(fname,path,name,ext);
    ref = "w/";
    kipl::strings::filenames::CheckPathSlashes(ref,false);
    NICORE_COMPARE(path, ref);
    NICORE_COMPARE(name, std::string("file01"));
    NICORE_COMPARE(ext[0], std::string(".txt"));
    NICORE_COMPARE(ext[1], std::string(".csv"));

    fname="/w/file01.txt.csv";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::strings::filenames::StripFileName(fname,path,name,ext);
    ref = "/w/";
    kipl::strings::filenames::CheckPathSlashes(ref,false);
    NICORE_COMPARE(path, ref);
    NICORE_COMPARE(name, std::string("file01"));
    NICORE_COMPARE(ext[0], std::string(".txt"));
    NICORE_COMPARE(ext[1], std::string(".csv"));

    fname="q/w/file01.txt.csv";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::strings::filenames::StripFileName(fname,path,name,ext);
    ref = "q/w/";
    kipl::strings::filenames::CheckPathSlashes(ref,false);
    NICORE_COMPARE(path, ref);
    NICORE_COMPARE(name, std::string("file01"));
    NICORE_COMPARE(ext[0], std::string(".txt"));
    NICORE_COMPARE(ext[1], std::string(".csv"));

    fname="/q/w/file01.txt.csv";
    kipl::strings::filenames::CheckPathSlashes(fname,false);
    kipl::strings::filenames::StripFileName(fname,path,name,ext);
    ref = "/q/w/";
    kipl::strings::filenames::CheckPathSlashes(ref,false);
    NICORE_COMPARE(path, ref);
    NICORE_COMPARE(name, std::string("file01"));
    NICORE_COMPARE(ext[0], std::string(".txt"));
    NICORE_COMPARE(ext[1], std::string(".csv"));
}

TEST(TKIPLStringsTest, testExtractWildCard)
{
}

TEST(TKIPLStringsTest, testCheckPathSlashes)
{
}

TEST(TKIPLStringsTest, testGetFileExtension)
{
}

TEST(TKIPLStringsTest, testString2List_strings)
{
    std::string str="hej hopp hopsan testing";

    std::list<std::string> sl;

    size_t n=kipl::strings::String2List(str,sl);

    NICORE_COMPARE(n, 4UL);
    auto it=sl.begin();
    NICORE_COMPARE(*it, std::string("hej")); ++it;
    NICORE_COMPARE(*it, std::string("hopp")); ++it;
    NICORE_COMPARE(*it, std::string("hopsan")); ++it;
    NICORE_COMPARE(*it, std::string("testing"));
}

TEST(TKIPLStringsTest, testString2Array_strings)
{
    std::string str="hej hopp hopsan testing";

    std::vector<std::string> sl;

    size_t n=kipl::strings::String2Array(str,sl);

    NICORE_COMPARE(n, 4UL);
    auto it=sl.begin();
    NICORE_COMPARE(*it, std::string("hej")); ++it;
    NICORE_COMPARE(*it, std::string("hopp")); ++it;
    NICORE_COMPARE(*it, std::string("hopsan")); ++it;
    NICORE_COMPARE(*it, std::string("testing"));
}
