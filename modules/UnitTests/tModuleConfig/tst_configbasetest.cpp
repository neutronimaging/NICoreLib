//<LICENSE>
// GoogleTest version of the former Qt Test program (same test names). Tests ConfigBase through DummyConfig only;
// until 2026-12 three tests used ReconConfig from imagingsuite's ReconFramework (its cases belong in tReconConfig).
#include <nicore_test.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <list>
#include <string>
#include <vector>

#include <ModuleConfig.h>
#include <ModuleException.h>
#include <modulelibnamemanager.h>
#include <strings/filenames.h>
#include "dummyconfig.h"

TEST(ConfigBaseTest, testConstructor)
{
    DummyConfig config;

    NICORE_COMPARE(config.m_sName, "DummyConfig");
    NICORE_COMPARE(config.m_sApplicationPath, "");
    NICORE_COMPARE(config.UserInformation.sSample, "Unknown item");
    NICORE_COMPARE(config.UserInformation.sComment, "No comment");
    NICORE_COMPARE(config.UserInformation.sVersion, "0");
    NICORE_COMPARE(config.UserInformation.sOperator, "Anders Kaestner");
    NICORE_COMPARE(config.UserInformation.sInstrument, "ICON");
    NICORE_COMPARE(config.UserInformation.sProjectNumber, "P11001");
}

TEST(ConfigBaseTest, testCopyConstructor)
{
    DummyConfig config;

    config.m_sName                        = "NewConfig";
    config.m_sApplicationPath             = "/home/sweet/home";
    config.UserInformation.sSample        = "Known item";
    config.UserInformation.sComment       = "A good comment";
    config.UserInformation.sVersion       = "1.0";
    config.UserInformation.sOperator      = "Pelle Jons";
    config.UserInformation.sInstrument    = "NEUTRA";
    config.UserInformation.sProjectNumber = "P2020001";

    auto c2(config);

    NICORE_COMPARE(c2.m_sName, "NewConfig");
    NICORE_COMPARE(c2.m_sApplicationPath, "/home/sweet/home");
    NICORE_COMPARE(c2.UserInformation.sSample, "Known item");
    NICORE_COMPARE(c2.UserInformation.sComment, "A good comment");
    NICORE_COMPARE(c2.UserInformation.sVersion, "1.0");
    NICORE_COMPARE(c2.UserInformation.sOperator, "Pelle Jons");
    NICORE_COMPARE(c2.UserInformation.sInstrument, "NEUTRA");
    NICORE_COMPARE(c2.UserInformation.sProjectNumber, "P2020001");
}

TEST(ConfigBaseTest, testAssignment)
{
    DummyConfig config;

    config.m_sName                        = "NewConfig";
    config.m_sApplicationPath             = "/home/sweet/home";
    config.UserInformation.sSample        = "Known item";
    config.UserInformation.sComment       = "A good comment";
    config.UserInformation.sVersion       = "1.0";
    config.UserInformation.sOperator      = "Pelle Jons";
    config.UserInformation.sInstrument    = "NEUTRA";
    config.UserInformation.sProjectNumber = "P2020001";

    DummyConfig c2;

    c2 = config;

    NICORE_COMPARE(c2.m_sName, "NewConfig");
    NICORE_COMPARE(c2.m_sApplicationPath, "/home/sweet/home");
    NICORE_COMPARE(c2.UserInformation.sSample, "Known item");
    NICORE_COMPARE(c2.UserInformation.sComment, "A good comment");
    NICORE_COMPARE(c2.UserInformation.sVersion, "1.0");
    NICORE_COMPARE(c2.UserInformation.sOperator, "Pelle Jons");
    NICORE_COMPARE(c2.UserInformation.sInstrument, "NEUTRA");
    NICORE_COMPARE(c2.UserInformation.sProjectNumber, "P2020001");
}

TEST(ConfigBaseTest, testConfigChanged)
{
        DummyConfig a(""),b("");
        std::list<std::string> freelist;
        std::cout << "start" << std::endl;

        ASSERT_TRUE(a.ConfigChanged(b,freelist) == false) << "Same config failed";

        b.ProjectionInfo.fCenter=1234.0f;
        ASSERT_TRUE(a.ConfigChanged(b,freelist) == true) << "One parameter changed failed";

        freelist.push_back("center");
        ASSERT_TRUE(a.ConfigChanged(b,freelist) == false) << "One parameter in the free list changed";

        freelist.push_back("correcttilt");
        ASSERT_TRUE(a.ConfigChanged(b,freelist) == false) << "Two parameters in the free list one changed";

        b.ProjectionInfo.bCorrectTilt=true;
        ASSERT_TRUE(a.ConfigChanged(b,freelist) == false) << "Two parameters in the free list both changed";

        b.ProjectionInfo.dose_roi[2]=1234;
        ASSERT_TRUE(a.ConfigChanged(b,freelist) == true) << "Two parameters in the free list, three changed";

        DummyConfig c(""),d("");
        ASSERT_TRUE(c.ConfigChanged(d,freelist) == false) << "Two parameters in the free list, same config";
}

TEST(ConfigBaseTest, testEvalArg)
{
    std::string arg;
    std::string group;
    std::string var;
    std::string value;

    arg="userinformation:sample=mouse";
    DummyConfig config("");

    config.EvalArg(arg, group, var, value);

    ASSERT_TRUE(group=="userinformation") << "Extract group";
    ASSERT_TRUE(var=="sample") << var.c_str();
    ASSERT_TRUE(value=="mouse") << value.c_str();

    // Provoke no value
    arg="userinformation:sample";
    group.clear(); var.clear(); value.clear();
    ASSERT_THROW(config.EvalArg(arg,group,var,value), ModuleException);

    arg="userinformationsample";
    group.clear(); var.clear(); value.clear();
    ASSERT_THROW(config.EvalArg(arg,group,var,value), ModuleException);

    arg="projections:roi=40 40 50 50";
    config.EvalArg(arg, group, var, value);

    ASSERT_TRUE(group=="projections") << "Extract group";
    ASSERT_TRUE(var=="roi") << var.c_str();
    ASSERT_TRUE(value=="40 40 50 50") << value.c_str();

    arg="\"projections:roi=10 20 40 60\"";
    config.EvalArg(arg, group, var, value);
    ASSERT_TRUE(group=="projections") << "Extract group";
    ASSERT_TRUE(var=="roi") << var.c_str();
    ASSERT_TRUE(value=="10 20 40 60") << value.c_str();

    arg="'projections:roi=1 2 4 6'";
    config.EvalArg(arg, group, var, value);
    ASSERT_TRUE(group=="projections") << "Extract group";
    ASSERT_TRUE(var=="roi") << var.c_str();
    ASSERT_TRUE(value=="1 2 4 6") << value.c_str();
}

TEST(ConfigBaseTest, testGetCommandLinePars)
{
    std::vector<std::string> args;

    args.push_back("muhrec3");
    args.push_back("-f");
    args.push_back("/Users/kaestner/.imagingtools/test.xml");
    args.push_back("userinformation:sample=mouse");
    args.push_back("projections:center=100.45");

    DummyConfig config("");

    config.GetCommandLinePars(args);

    // ConfigBase::ParseArgv handles userinformation, DummyConfig::ParseArgv projections; the -f file is not read
    NICORE_COMPARE(config.UserInformation.sSample, "mouse");
    NICORE_COMPARE(config.ProjectionInfo.fCenter, 100.45f);
}

TEST(ConfigBaseTest, testLibNameManagerMac)
{
    std::string appPath     = "/Users/kaestner/git/deployed/MuhRec.app/Contents/MacOS/";
    std::string category    = "BackProjectors";
    std::string modulePathExt = "/Users/kaestner/libStdBackProjectors.1.0.0.dylib";

    //
    // Tests with standard path
    //
    {
    std::string modulePathStd1  = "/Users/kaestner/git/deployed/MuhRec.app/Contents/Frameworks/libStdBackProjectors.dylib";
    std::string modulePathStd2 = "/Users/kaestner/git/deployed/MuhRec.app/Contents/MacOS/../Frameworks/libStdBackProjectors.dylib";

    ModuleLibNameManager mlnm_std(appPath,false,category);

    std::string name=mlnm_std.stripLibName(modulePathStd1,kipl::base::OSMacOS);
    NICORE_COMPARE(name, std::string("StdBackProjectors"));

    name=mlnm_std.stripLibName(modulePathStd2,kipl::base::OSMacOS);
    NICORE_COMPARE(name, std::string("StdBackProjectors"));

    name = mlnm_std.generateLibName("StdBackProjectors", kipl::base::OSMacOS);
    NICORE_COMPARE(name, modulePathStd1);
    

    // Test plugins outside the app bundle
    NICORE_COMPARE(mlnm_std.stripLibName(modulePathExt,kipl::base::OSMacOS), modulePathExt);
    NICORE_COMPARE(mlnm_std.generateLibName(modulePathExt,kipl::base::OSMacOS), modulePathExt);
    }

    //
    // Tests with plugin path
    //
    {
        std::string modulePathPlugins1  = "/Users/kaestner/git/deployed/MuhRec.app/Contents/PlugIns/BackProjectors/libStdBackProjectors.dylib";
        std::string modulePathPlugins2  = "/Users/kaestner/git/deployed/MuhRec.app/Contents/MacOS/../PlugIns/BackProjectors/libStdBackProjectors.dylib";
        ModuleLibNameManager mlnm_plugins(appPath,true,category);

        std::string name=mlnm_plugins.stripLibName(modulePathPlugins1,kipl::base::OSMacOS);
        NICORE_COMPARE(name, std::string("StdBackProjectors"));

        name=mlnm_plugins.stripLibName(modulePathPlugins2,kipl::base::OSMacOS);
        NICORE_COMPARE(name, std::string("StdBackProjectors"));

        name = mlnm_plugins.generateLibName("StdBackProjectors", kipl::base::OSMacOS);
        NICORE_COMPARE(name, modulePathPlugins1);
        

        // Test plugins outside the app bundle
        NICORE_COMPARE(mlnm_plugins.stripLibName(modulePathExt,kipl::base::OSMacOS), modulePathExt);
        NICORE_COMPARE(mlnm_plugins.generateLibName(modulePathExt,kipl::base::OSMacOS), modulePathExt);

        std::string path = mlnm_plugins.generateLibPath(kipl::base::OSMacOS);
        NICORE_COMPARE(path, std::string("/Users/kaestner/git/deployed/MuhRec.app/Contents/PlugIns/BackProjectors/"));
    }
}

TEST(ConfigBaseTest, testLibNameManagerWindows)
{
    std::string appPath       = "C:\\Users\\kaestner\\git\\deployed\\muhrec\\";
    std::string category      = "BackProjectors";
    std::string modulePathExt = "C:\\Users\\kaestner\\StdBackProjectors.dll";

    //
    // Tests with standard path
    //
    {
        std::string modulePathStd1 = "C:\\Users\\kaestner\\git\\deployed\\muhrec\\StdBackProjectors.dll";

        ModuleLibNameManager mlnm_std(appPath,false,category);

        std::string name=mlnm_std.stripLibName(modulePathStd1,kipl::base::OSWindows);
        NICORE_COMPARE(name, std::string("StdBackProjectors"));

        name = mlnm_std.generateLibName("StdBackProjectors", kipl::base::OSWindows);
        NICORE_COMPARE(name, modulePathStd1);
        
        // Test plugins outside the app bundle
        NICORE_COMPARE(mlnm_std.stripLibName(modulePathExt,kipl::base::OSWindows), modulePathExt);
        NICORE_COMPARE(mlnm_std.generateLibName(modulePathExt,kipl::base::OSWindows), modulePathExt);

        std::string path = mlnm_std.generateLibPath(kipl::base::OSWindows);
        NICORE_COMPARE(path, std::string("C:\\Users\\kaestner\\git\\deployed\\muhrec\\"));
    }
    //
    // Tests with plugin path
    //
    {
        std::string modulePathPlugins1  = "C:\\Users\\kaestner\\git\\deployed\\muhrec\\PlugIns\\BackProjectors\\StdBackProjectors.dll";
        ModuleLibNameManager mlnm_plugins(appPath,true,category);

        std::string name=mlnm_plugins.stripLibName(modulePathPlugins1,kipl::base::OSWindows);
        NICORE_COMPARE(name, std::string("StdBackProjectors"));

        name = mlnm_plugins.generateLibName("StdBackProjectors", kipl::base::OSWindows);
        NICORE_COMPARE(name, modulePathPlugins1);
        

        // Test plugins outside the app bundle
        NICORE_COMPARE(mlnm_plugins.stripLibName(modulePathExt,kipl::base::OSWindows), modulePathExt);
        NICORE_COMPARE(mlnm_plugins.generateLibName(modulePathExt,kipl::base::OSWindows), modulePathExt);

        std::string path = mlnm_plugins.generateLibPath(kipl::base::OSWindows);
        NICORE_COMPARE(path, std::string("C:\\Users\\kaestner\\git\\deployed\\muhrec\\PlugIns\\BackProjectors\\"));
    }
}

TEST(ConfigBaseTest, testLibNameManagerLinux)
{
    std::string appPath       = "/home/kaestner/build-imagingsuite/Release/bin";
    std::string category      = "BackProjectors";
    std::string modulePathExt = "/Users/kaestner/libStdBackProjectors.1.0.0.so";

    //
    // Tests with standard path
    //
    {
        std::string modulePathStd1 = "/home/kaestner/build-imagingsuite/Release/lib/libStdBackProjectors.so";
        std::string modulePathStd2 = "/home/kaestner/build-imagingsuite/Release/bin/../lib/libStdBackProjectors.so";

        ModuleLibNameManager mlnm_std(appPath,false,category);

        std::string name=mlnm_std.stripLibName(modulePathStd1,kipl::base::OSLinux);
        NICORE_COMPARE(name, std::string("StdBackProjectors"));

        name=mlnm_std.stripLibName(modulePathStd2,kipl::base::OSLinux);
        NICORE_COMPARE(name, std::string("StdBackProjectors"));

        name = mlnm_std.generateLibName("StdBackProjectors", kipl::base::OSLinux);
        NICORE_COMPARE(name, modulePathStd1);
        
        // Test plugins outside the app bundle
        NICORE_COMPARE(mlnm_std.stripLibName(modulePathExt,kipl::base::OSLinux), modulePathExt);
        NICORE_COMPARE(mlnm_std.generateLibName(modulePathExt,kipl::base::OSLinux), modulePathExt);

        std::string path = mlnm_std.generateLibPath(kipl::base::OSLinux);
        NICORE_COMPARE(path, std::string("/home/kaestner/build-imagingsuite/Release/lib/"));
    }
    //
    // Tests with plugin path
    //
    {
        std::string modulePathPlugins1  = "/home/kaestner/build-imagingsuite/Release/PlugIns/BackProjectors/libStdBackProjectors.so";
        std::string modulePathPlugins2  = "/home/kaestner/build-imagingsuite/Release/bin/../PlugIns/BackProjectors/libStdBackProjectors.so";
        ModuleLibNameManager mlnm_plugins(appPath,true,category);

        std::string name=mlnm_plugins.stripLibName(modulePathPlugins1,kipl::base::OSLinux);
        NICORE_COMPARE(name, std::string("StdBackProjectors"));

        name=mlnm_plugins.stripLibName(modulePathPlugins2,kipl::base::OSLinux);
        NICORE_COMPARE(name, std::string("StdBackProjectors"));

        name = mlnm_plugins.generateLibName("StdBackProjectors", kipl::base::OSLinux);
        NICORE_COMPARE(name, modulePathPlugins1);
        

        // Test plugins outside the app bundle
        NICORE_COMPARE(mlnm_plugins.stripLibName(modulePathExt,kipl::base::OSLinux), modulePathExt);
        NICORE_COMPARE(mlnm_plugins.generateLibName(modulePathExt,kipl::base::OSLinux), modulePathExt);

        std::string path = mlnm_plugins.generateLibPath(kipl::base::OSLinux);
        NICORE_COMPARE(path, std::string("/home/kaestner/build-imagingsuite/Release/PlugIns/BackProjectors/"));
    }
}

namespace {
/// Writes the user information to a configuration file and reads it back
ConfigBase::cUserInformation writeAndRead(ConfigBase::cUserInformation info, const std::string &fileName)
{
    std::ofstream(fileName) << "<dummyconfig>\n" << info.WriteXML(4) << "</dummyconfig>\n";
    DummyConfig config;
    config.LoadConfigFile(fileName,"dummyconfig");
    std::filesystem::remove(fileName);
    return config.UserInformation;
}

ConfigBase::cUserInformation userInformation(const std::string &text)
{
    ConfigBase::cUserInformation info;
    for (auto value : {&info.sOperator,&info.sInstrument,&info.sProjectNumber,&info.sSample,&info.sComment,&info.sDate,&info.sVersion})
        *value = text;
    return info;
}
}

// Empty texts, texts with characters that have a meaning in XML and letters outside ASCII
TEST(ConfigBaseTest, testUserInformationInFile)
{
    for (const std::string text : {"A text","","Lead & steel, d<5 mm > \"3\" 'x' &amp;","Z\xC3\xBCrich"})
    {
        const auto info = writeAndRead(userInformation(text),"testUserInformationInFile.xml");
        EXPECT_EQ(info.sOperator,text);
        EXPECT_EQ(info.sInstrument,text);
        EXPECT_EQ(info.sProjectNumber,text);
        EXPECT_EQ(info.sSample,text);
        EXPECT_EQ(info.sComment,text);
        EXPECT_EQ(info.sDate,text);
        EXPECT_EQ(info.sVersion,text);
    }
}

// Files of earlier versions can have a text that is not valid in XML: an exception, no crash
TEST(ConfigBaseTest, testInvalidUserInformation)
{
    const std::string fileName = "testInvalidUserInformation.xml";
    for (const std::string name : {"operator","instrument","projectnumber","sample","comment"})
        for (const std::string text : {"Lead & steel","d<5 mm"})
        {
            std::ofstream(fileName) << "<dummyconfig>\n<userinformation>\n<" << name << ">" << text << "</" << name << ">\n</userinformation>\n</dummyconfig>\n";
            DummyConfig config;
            EXPECT_THROW(config.LoadConfigFile(fileName,"dummyconfig"),ModuleException) << name << ": " << text;
        }
    std::filesystem::remove(fileName);
}

TEST(ConfigBaseTest, testModuleParametersInFile)
{
    const std::string fileName = "testModuleParametersInFile.xml";
    ModuleConfig module("","");
    module.m_sModule  = "AModule";
    module.parameters = {{"mask","data & more <1>_####.tif"},{"number","5"}};
    std::ofstream(fileName) << module.WriteXML(0);

    ModuleConfig result("","");
    xmlTextReaderPtr reader = xmlReaderForFile(fileName.c_str(),nullptr,0);
    ASSERT_NE(reader,nullptr);
    ASSERT_EQ(xmlTextReaderRead(reader),1);
    result.ParseModule(reader);
    xmlFreeTextReader(reader);
    std::filesystem::remove(fileName);
    EXPECT_EQ(result.m_sModule,module.m_sModule);
    EXPECT_EQ(result.parameters,module.parameters);
}
