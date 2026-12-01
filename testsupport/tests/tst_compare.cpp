// SPDX-License-Identifier: GPL-3.0-only
// NICORE_COMPARE must accept and reject exactly what QCOMPARE accepts and rejects.
#include <nicore_test.h>

#include <cstdint>
#include <limits>
#include <string>

namespace {

enum class Kind { dd, ff, fd, df };   // actual/expected types: double/double, float/float, float/double, double/float

struct Case {
    Kind kind;
    double actual;
    double expected;
    bool qcompare;   // result of QCOMPARE on the same operands
};

constexpr double kInf = std::numeric_limits<double>::infinity();
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

const Case kCases[] = {
#include "qcompare_reference_table.inc"
};

bool nicoreCompare(const Case &c)
{
    using nicore::test::qcompareEqual;
    switch (c.kind) {
    case Kind::dd: return qcompareEqual(c.actual, c.expected);
    case Kind::ff: return qcompareEqual(static_cast<float>(c.actual), static_cast<float>(c.expected));
    case Kind::fd: return qcompareEqual(static_cast<float>(c.actual), c.expected);
    case Kind::df: return qcompareEqual(c.actual, static_cast<float>(c.expected));
    }
    return false;
}

}   // namespace

TEST(NicoreCompare, FloatingPointMatchesQCompare)
{
    int index = 0;
    for (const Case &c : kCases) {
        EXPECT_EQ(nicoreCompare(c), c.qcompare)
            << "case " << index << ": actual " << c.actual << ", expected " << c.expected << ", kind "
            << static_cast<int>(c.kind);
        ++index;
    }
    std::cout << "[measured] " << index << " floating-point cases checked against QCOMPARE\n";
}

// Non-floating rules (Qt 6 qtestcase.h): integers with cmp_equal, C strings with strcmp, otherwise operator==.
TEST(NicoreCompare, IntegersStringsAndOthers)
{
    using nicore::test::qcompareEqual;
    EXPECT_TRUE(qcompareEqual(3, 3L));
    EXPECT_TRUE(qcompareEqual(std::uint8_t(200), 200));
    EXPECT_FALSE(qcompareEqual(-1, std::numeric_limits<unsigned int>::max()));   // == would say true

    const char *a = "debug";
    char b[] = "debug";
    EXPECT_TRUE(qcompareEqual(a, b));                      // content, not pointer
    EXPECT_TRUE(qcompareEqual(std::string("x").c_str(), "x"));
    EXPECT_FALSE(qcompareEqual(a, "verbose"));
    EXPECT_FALSE(qcompareEqual(static_cast<const char *>(nullptr), ""));
    EXPECT_TRUE(qcompareEqual(static_cast<const char *>(nullptr), static_cast<const char *>(nullptr)));

    EXPECT_TRUE(qcompareEqual(std::string("lw"), std::string("lw")));
    EXPECT_TRUE(qcompareEqual(true, true));
    EXPECT_FALSE(qcompareEqual(true, false));
}

TEST(NicoreCompare, MacroPassesAndFails)
{
    NICORE_COMPARE(1.0, 1.0 + 1e-13);
    NICORE_COMPARE("message", std::string("message").c_str());
    const ::testing::AssertionResult failed = nicore::test::qcompareFormat("1.0f", "1.001f", 1.0f, 1.001f);
    EXPECT_FALSE(failed);
    EXPECT_NE(std::string(failed.message()).find("QCOMPARE rules"), std::string::npos) << failed.message();
}
