// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

// Placeholder in the Qt Test version as well (QVERIFY2(true, ...)); kept so that the test list stays the same.
TEST(FillHoleTest, testCase1)
{
    ASSERT_TRUE(true) << "Failure";
}
