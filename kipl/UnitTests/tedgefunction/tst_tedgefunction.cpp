// GoogleTest version of the former Qt Test program (same test names and checks).
//
// The Qt Test version had no checks: its constructor held a commented-out exercise of kipl::math::edgefunction
// (edgefunction.h and Faddeeva are not built here) and test_case1 only printed a line. The commented-out code is in
// the git history (kipl/UnitTests/tedgefunction/tst_tedgefunction.cpp before the GoogleTest migration).
#include <nicore_test.h>

#include <iostream>

TEST(tedgefunction, test_case1)
{
    std::cout << "testing case 1 empty" << std::endl;
}
