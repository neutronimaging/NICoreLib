// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <algorithms/sortalg.h>
#include <algorithms/unique.h>
#include <algorithms/listmorphology.h>
#include <base/timage.h>

#include <algorithm>
#include <random>
#include <set>
#include <string>

TEST(AlgorithmsTest, testArgSort)
{
    std::vector<int> data = { 40, 10, 5, 20, 30 };
    std::vector<size_t> sorted_indices = kipl::algorithms::arg_sort(data.begin(), data.end());

    std::vector<size_t> expected_indices = { 2, 1, 3, 4, 0 }; // Indices that would sort the array

    NICORE_COMPARE(sorted_indices.size(), expected_indices.size());
    for (size_t i = 0; i < sorted_indices.size(); ++i) {
        NICORE_COMPARE(sorted_indices[i], expected_indices[i]);
    }
}

TEST(AlgorithmsTest, testEmptyInput)
{
    std::vector<int> data;
    auto idx = kipl::algorithms::arg_sort(data.begin(), data.end());
    NICORE_COMPARE(idx.size(), static_cast<size_t>(0));
}

TEST(AlgorithmsTest, testSingleElement)
{
    std::vector<int> data = {42};
    auto idx = kipl::algorithms::arg_sort(data.begin(), data.end());
    std::vector<size_t> expected = {0};
    NICORE_COMPARE(idx, expected);
}

TEST(AlgorithmsTest, testAlreadySorted)
{
    std::vector<int> data = {1,2,3,4,5};
    auto idx = kipl::algorithms::arg_sort(data.begin(), data.end());
    std::vector<int> sorted_values(idx.size());
    for (size_t i = 0; i < idx.size(); ++i) sorted_values[i] = data[idx[i]];
    std::vector<int> expected = data;
    NICORE_COMPARE(sorted_values, expected);
}

TEST(AlgorithmsTest, testReverseSorted)
{
    std::vector<int> data = {5,4,3,2,1};
    auto idx = kipl::algorithms::arg_sort(data.begin(), data.end());
    std::vector<int> sorted_values(idx.size());
    for (size_t i = 0; i < idx.size(); ++i) sorted_values[i] = data[idx[i]];
    std::vector<int> expected = {1,2,3,4,5};
    NICORE_COMPARE(sorted_values, expected);
}

TEST(AlgorithmsTest, testDuplicatesPreserveSortedValues)
{
    std::vector<int> data = {40, 10, 5, 20, 30, 10, 5};
    auto idx = kipl::algorithms::arg_sort(data.begin(), data.end());

    // Verify size and that applying indices yields a non-decreasing sequence
    ASSERT_TRUE(idx.size() == data.size());
    std::vector<int> sorted_values(idx.size());
    for (size_t i = 0; i < idx.size(); ++i) sorted_values[i] = data[idx[i]];

    // Compare with std::sort result (value-wise correctness)
    std::vector<int> expected = data;
    std::sort(expected.begin(), expected.end());
    NICORE_COMPARE(sorted_values, expected);
}

TEST(AlgorithmsTest, testPointerIterator)
{
    double arr[] = {3.5, 1.2, 4.8, 2.0};
    auto idx = kipl::algorithms::arg_sort(std::begin(arr), std::end(arr));
    std::vector<double> sorted_values(idx.size());
    for (size_t i = 0; i < idx.size(); ++i) sorted_values[i] = arr[idx[i]];

    std::vector<double> expected(std::begin(arr), std::end(arr));
    std::sort(expected.begin(), expected.end());
    NICORE_COMPARE(sorted_values, expected);
}

TEST(AlgorithmsTest, testUniqueEmpty)
{
    std::vector<int> v;
    auto u = kipl::algorithms::unique_values(v);
    NICORE_COMPARE(u.size(), size_t(0));
}

TEST(AlgorithmsTest, testUniqueSingle)
{
    std::vector<int> v{42};
    auto u = kipl::algorithms::unique_values(v);
    NICORE_COMPARE(u.size(), size_t(1));
    NICORE_COMPARE(u[0], 42);
}

TEST(AlgorithmsTest, testUniqueNoDuplicates)
{
    std::vector<int> v{5,1,7,3};
    auto u = kipl::algorithms::unique_values(v);
    std::vector<int> expected{1,3,5,7};
    NICORE_COMPARE(u, expected);
}

TEST(AlgorithmsTest, testUniqueAllDuplicates)
{
    std::vector<int> v{9,9,9,9};
    auto u = kipl::algorithms::unique_values(v);
    NICORE_COMPARE(u.size(), size_t(1));
    NICORE_COMPARE(u[0], 9);
}

TEST(AlgorithmsTest, testUniqueMixedUnsorted)
{
    std::vector<int> v{4,2,4,1,2,3,3,4};
    auto u = kipl::algorithms::unique_values(v);
    std::vector<int> expected{1,2,3,4};
    NICORE_COMPARE(u, expected);
}

TEST(AlgorithmsTest, testUniqueNegativeValues)
{
    std::vector<int> v{-1,-5,-1,0,-5,2};
    auto u = kipl::algorithms::unique_values(v);
    std::vector<int> expected{-5,-1,0,2};
    NICORE_COMPARE(u, expected);
}

TEST(AlgorithmsTest, testUniqueStrings)
{
    std::vector<std::string> v{"b","a","b","c","a"};
    auto u = kipl::algorithms::unique_values(v);
    std::vector<std::string> expected{"a","b","c"};
    NICORE_COMPARE(u, expected);
}

TEST(AlgorithmsTest, testUniqueLargeRandom)
{
    std::mt19937 rng(12345);
    std::uniform_int_distribution<int> dist(0, 200);
    std::vector<int> v;
    v.reserve(2000);
    for (int i=0;i<2000;++i) v.push_back(dist(rng));
    auto u = kipl::algorithms::unique_values(v);

    // Check sorted
    ASSERT_TRUE(std::is_sorted(u.begin(), u.end()));

    // Check all unique
    for (size_t i=1;i<u.size();++i)
        ASSERT_TRUE(u[i-1] != u[i]);

    // Cross-check with std::set
    std::set<int> s(v.begin(), v.end());
    NICORE_COMPARE(u.size(), s.size());
    size_t idx = 0;
    for (int val : s) {
        NICORE_COMPARE(u[idx], val);
        ++idx;
    }
}

TEST(AlgorithmsTest, testListDilate)
{ 
    std::vector<size_t> dims={7,5};

    std::vector<int> img = {0,1,0,0,0,0,0,
                            0,0,0,1,0,0,1,
                            0,1,0,0,0,0,0,
                            0,0,1,0,0,0,0,
                            0,0,0,0,1,0,0};

    std::vector<int> exp4 = {1,1,1,1,0,0,1,
                             0,1,1,1,1,1,1,
                             1,1,1,1,0,0,1,
                             0,1,1,1,1,0,0,
                             0,0,1,1,1,1,0};

    std::vector<size_t> pix;

    for (size_t i=0L; i<img.size(); ++i)
        if (img.at(i))
            pix.push_back(i);

    NICORE_COMPARE(pix.size(), 6);

    auto res=kipl::algorithms::dilate_points(pix, dims, kipl::base::eConnectivity::conn4);

    std::vector<int> resimg(img.size(),0);

    for (const auto & pp : res)
        resimg[pp]+=1;

    NICORE_COMPARE(resimg, exp4);
    NICORE_COMPARE(res.size(), 24);

    std::vector<int> exp8 = {1,1,1,1,1,1,1,
                            1,1,1,1,1,1,1,
                            1,1,1,1,1,1,1,
                            1,1,1,1,1,1,0,
                            0,1,1,1,1,1,0}; 

    auto res8=kipl::algorithms::dilate_points(pix, dims, kipl::base::eConnectivity::conn8);

    std::vector<int> resimg8(img.size(),0);

    for (const auto & pp : res8)
        resimg8[pp]+=1;

    NICORE_COMPARE(resimg8, exp8);
    NICORE_COMPARE(res8.size(), 32);
}
