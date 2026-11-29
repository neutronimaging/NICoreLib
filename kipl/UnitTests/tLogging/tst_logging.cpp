// Unit tests for kipl::logging (GoogleTest; converted from the Qt Test version, same test names and checks).
#include <nicore_test.h>

#include <logging/logger.h>
#include <base/KiplException.h>

#include <string>

TEST(LoggingTests, testLoggingEnums)
{
    NICORE_COMPARE(enum2string(kipl::logging::Logger::LogDebug).c_str(),   "debug");
    NICORE_COMPARE(enum2string(kipl::logging::Logger::LogVerbose).c_str(), "verbose");
    NICORE_COMPARE(enum2string(kipl::logging::Logger::LogMessage).c_str(), "message");
    NICORE_COMPARE(enum2string(kipl::logging::Logger::LogWarning).c_str(), "warning");
    NICORE_COMPARE(enum2string(kipl::logging::Logger::LogError).c_str(),   "error");
    NICORE_COMPARE(enum2string(kipl::logging::Logger::LogNone).c_str(),    "none");

    kipl::logging::Logger::LogLevel level;
    string2enum("debug", level);
    NICORE_COMPARE(level, kipl::logging::Logger::LogDebug);
    string2enum("verbose", level);
    NICORE_COMPARE(level, kipl::logging::Logger::LogVerbose);
    string2enum("message", level);
    NICORE_COMPARE(level, kipl::logging::Logger::LogMessage);
    string2enum("warning", level);
    NICORE_COMPARE(level, kipl::logging::Logger::LogWarning);
    string2enum("error", level);
    NICORE_COMPARE(level, kipl::logging::Logger::LogError);
    string2enum("none", level);
    NICORE_COMPARE(level, kipl::logging::Logger::LogNone);
}

TEST(LoggingTests, testLogWriter)
{
    kipl::logging::LogWriter lw("lw");

    NICORE_COMPARE(lw.isValid(), true);

    NICORE_COMPARE(lw.write("test"), 0);
    NICORE_COMPARE(lw.loggerName(), std::string("lw"));
    NICORE_COMPARE(lw.isActive(), true);
    lw.active(false);
    NICORE_COMPARE(lw.isActive(), false);
}

TEST(LoggingTests, testLogStreamWriter)
{
    ASSERT_THROW(kipl::logging::LogStreamWriter badlw("sdfsdfsdfsfsg/dsfs.log"), kipl::base::KiplException);

    kipl::logging::LogStreamWriter lw("tester.log");
    NICORE_COMPARE(lw.isValid(), true);
}

// Empty in the Qt Test version as well (pass without checks); kept so that the test list stays the same.
TEST(LoggingTests, testLogger)
{
}

TEST(LoggingTests, testMultiTargetLogger)
{
}
