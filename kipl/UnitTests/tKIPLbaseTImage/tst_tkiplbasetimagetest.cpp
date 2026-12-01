// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <iostream>
#include <base/timage.h>
#include <base/core/sharedbuffer.h>
#include <base/KiplException.h>

TEST(TKIPLbaseTImageTest, testSharedBuffer)
{
    // Constructors
    kipl::base::core::buffer<float> a(10);

    NICORE_COMPARE(a.Size(), 10UL);
    ASSERT_TRUE(a.References()==1);
    ASSERT_TRUE(reinterpret_cast<size_t>(a.GetDataPtr()) % 32 == 0UL); // Memory alignment on 4x4 bytes

    for (size_t i=0; i<a.Size(); ++i)
        a[i]=static_cast<float>(i);

    for (size_t i=0; i<a.Size(); ++i) {
        NICORE_COMPARE(a[i], static_cast<float>(i));
    }

    kipl::base::core::buffer<float> b=a;
    ASSERT_TRUE(a.Size()==10);
    ASSERT_TRUE(b.Size()==10);

    ASSERT_TRUE(a.References()==2);
    ASSERT_TRUE(b.References()==2);

    for (size_t i=0; i<a.Size(); ++i)
        a[i]=static_cast<float>(i);

    NICORE_COMPARE(a.GetDataPtr(), b.GetDataPtr());
    b.Clone();
    ASSERT_TRUE(a.Size()==10);
    ASSERT_TRUE(b.Size()==10);

    ASSERT_TRUE(a.References()==1);
    ASSERT_TRUE(b.References()==1);

    ASSERT_TRUE(a.GetDataPtr()!=b.GetDataPtr());
    ASSERT_TRUE((a==b)==false);
    ASSERT_TRUE((a!=b)==true);

    for (size_t i=0; i<a.Size(); i++)
        NICORE_COMPARE(a[i], b[i]);

    b=a;
    ASSERT_TRUE(a.Size()==10);
    ASSERT_TRUE(b.Size()==10);

    ASSERT_TRUE(a.References()==2);
    ASSERT_TRUE(b.References()==2);

    ASSERT_TRUE(a.GetDataPtr()==b.GetDataPtr());
    ASSERT_TRUE((a==b)==true);
    ASSERT_TRUE((a!=b)==false);

    // Resize
    a.Resize(20);

    ASSERT_TRUE(a.References()==1);
    ASSERT_TRUE(b.References()==1);

    ASSERT_TRUE(a!=b);

    ASSERT_TRUE(a.Size()==20);
    ASSERT_TRUE(b.Size()==10);

    // Ridiculusly huge allocation
    ASSERT_THROW(kipl::base::core::buffer<float> c(100000000000000UL), kipl::base::KiplException);
}

TEST(TKIPLbaseTImageTest, testConstructors)
{
    { // Empty image
    kipl::base::TImage<float,1> img1D;
    ASSERT_TRUE(img1D.Size()==0);

    kipl::base::TImage<float,2> img2D;
    ASSERT_TRUE(img2D.Size()==0);

    kipl::base::TImage<float,3> img3D;
    ASSERT_TRUE(img3D.Size()==0);
    }

    // Set dimensions

    std::vector<size_t> dims1={3};
    kipl::base::TImage<float,1> img1D(dims1);
    ASSERT_TRUE(img1D.Size()==dims1[0]);
    ASSERT_TRUE(img1D.Size(0)==dims1[0]);
    ASSERT_THROW(img1D.Size(1), kipl::base::KiplException);

    std::vector<size_t> dims2={3,4};
    kipl::base::TImage<float,2> img2D(dims2);
    ASSERT_TRUE(img2D.Size()==dims2[0]*dims2[1]);
    ASSERT_TRUE(img2D.Size(0)==dims2[0]);
    ASSERT_TRUE(img2D.Size(1)==dims2[1]);
    ASSERT_THROW(img2D.Size(2), kipl::base::KiplException);

    std::vector<size_t> dims3={3,4,5};
    kipl::base::TImage<float,3> img3D(dims3);
    ASSERT_TRUE(img3D.Size()==dims3[0]*dims3[1]*dims3[2]);
    ASSERT_TRUE(img3D.Size(0)==dims3[0]);
    ASSERT_TRUE(img3D.Size(1)==dims3[1]);
    ASSERT_TRUE(img3D.Size(2)==dims3[2]);
    ASSERT_THROW(img3D.Size(3), kipl::base::KiplException);

    // Copy constructor
    kipl::base::TImage<float,2> img2Db(img2D);

    ASSERT_TRUE(img2D.Size()==img2Db.Size());
    ASSERT_TRUE(img2D.Size(0)==img2Db.Size(0));
    ASSERT_TRUE(img2D.Size(1)==img2Db.Size(1));
    ASSERT_TRUE(img2D.GetDataPtr()==img2Db.GetDataPtr());

    for (size_t i=0; i<img2D.Size(); ++i)
        img2D[i]=i;

    img2Db.Clone();
    ASSERT_TRUE(img2D.Size()==img2Db.Size());
    ASSERT_TRUE(img2D.Size(0)==img2Db.Size(0));
    ASSERT_TRUE(img2D.Size(1)==img2Db.Size(1));
    ASSERT_TRUE(img2D.GetDataPtr()!=img2Db.GetDataPtr());

    for (size_t i=0; i<img2D.Size(); ++i)
        NICORE_COMPARE(img2Db[i], img2D[i]);

    dims3[0]=6; dims3[1]=7; dims3[2]=8;
    img3D.resize(dims3);
    ASSERT_TRUE(img3D.Size()==dims3[0]*dims3[1]*dims3[2]);
    ASSERT_TRUE(img3D.Size(0)==dims3[0]);
    ASSERT_TRUE(img3D.Size(1)==dims3[1]);
    ASSERT_TRUE(img3D.Size(2)==dims3[2]);
}

TEST(TKIPLbaseTImageTest, testAssignment)
{
    std::vector<size_t> dims={3,4};
    kipl::base::TImage<float,2> a(dims);

    a=0.0f;
    for (size_t i=0; i<a.Size(); ++i)
        ASSERT_TRUE(a[i]==0.0f);

    a=3.1415f;
    for (size_t i=0; i<a.Size(); ++i)
        NICORE_COMPARE(a[i], 3.1415f);

    ASSERT_TRUE(a.References()==1);
    kipl::base::TImage<float,2> b;
    b=a;
    ASSERT_TRUE(a.References()==2);
    ASSERT_TRUE(b.References()==2);
    ASSERT_TRUE(a.Size()  == b.Size());
    ASSERT_TRUE(a.Size(0) == b.Size(0));
    ASSERT_TRUE(a.Size(1) == b.Size(1));
    ASSERT_TRUE(a.GetDataPtr() == b.GetDataPtr());
}

TEST(TKIPLbaseTImageTest, testScalarArithmetics)
{
    std::vector<size_t> dims={4,4};

    kipl::base::TImage<float,2> img(dims);

    for (size_t i=0; i<img.Size(); ++i)
        img[i]=i;

    kipl::base::TImage<float,2> res;

    res=img+2.0f;

    ASSERT_TRUE(res.Size(0)==img.Size(0));
    ASSERT_TRUE(res.Size(1)==img.Size(1));
    ASSERT_TRUE(res.Size()==img.Size());

    for (size_t i=0; i<img.Size(); ++i)
        NICORE_COMPARE(res[i], i+2.0f);

    res=img-2.0f;

    ASSERT_TRUE(res.Size(0)==img.Size(0));
    ASSERT_TRUE(res.Size(1)==img.Size(1));
    ASSERT_TRUE(res.Size()==img.Size());

    for (size_t i=0; i<img.Size(); ++i)
        NICORE_COMPARE(res[i], i-2.0f);

    res=img*2.0f;

    ASSERT_TRUE(res.Size(0)==img.Size(0));
    ASSERT_TRUE(res.Size(1)==img.Size(1));
    ASSERT_TRUE(res.Size()==img.Size());

    for (size_t i=0; i<img.Size(); ++i)
        NICORE_COMPARE(res[i], i*2.0f);

    res=img/2.0f;

    ASSERT_TRUE(res.Size(0)==img.Size(0));
    ASSERT_TRUE(res.Size(1)==img.Size(1));
    ASSERT_TRUE(res.Size()==img.Size());

    for (size_t i=0; i<img.Size(); ++i)
        NICORE_COMPARE(res[i], i/2.0f);
}

TEST(TKIPLbaseTImageTest, testDataAccess)
{
    // Pointers vs indexing

    // indexing outside buffer
}

TEST(TKIPLbaseTImageTest, testClones)
{
    std::vector<size_t> dims={100,110};

    kipl::base::TImage<float,2> a(dims),b,c;
    for (size_t i=0; i<a.Size(); i++)
        a[i]=static_cast<float>(i);

    a=b;

    ASSERT_TRUE(a.GetDataPtr()==b.GetDataPtr());
    b.Clone();
    ASSERT_TRUE(a.GetDataPtr()!=b.GetDataPtr());

    for (size_t i=0; i<a.Size(); i++)
        NICORE_COMPARE(a[i], b[i]);

    c.Clone(a);

    ASSERT_TRUE(a.GetDataPtr()!=c.GetDataPtr());
    ASSERT_TRUE(a.Size()==c.Size());
    ASSERT_TRUE(a.Size(0)==c.Size(0));
    ASSERT_TRUE(a.Size(1)==c.Size(1));

    for (size_t i=0; i<a.Size(); i++)
        NICORE_COMPARE(a[i], c[i]);
}

TEST(TKIPLbaseTImageTest, testExternalBuffer)
{
    std::vector<size_t> dims1={3,4,5};
    std::vector<size_t> dims2={6,7,8};

    kipl::base::TImage<float,3> img1(dims1);
    NICORE_COMPARE(img1.haveExternalBuffer(), false);

    const size_t N=dims2[0]*dims2[1]*dims2[2];
    float *buffer = new float[N];
    kipl::base::TImage<float,3> img2(buffer,dims2);
    NICORE_COMPARE(img2.haveExternalBuffer(), true);
    NICORE_COMPARE(img2.Size(), N);
    NICORE_COMPARE(img2.Size(0), dims2[0]);
    NICORE_COMPARE(img2.Size(1), dims2[1]);
    NICORE_COMPARE(img2.Size(2), dims2[2]);

    for (size_t i=0; i<N; ++i)
    {
        img2[i]=static_cast<float>(i);
        NICORE_COMPARE(img2[i], buffer[i]);

    }

    img2=img1;

    NICORE_COMPARE(img2.haveExternalBuffer(), false);
    NICORE_COMPARE(img2.Size(), img1.Size());

    kipl::base::TImage<float,3> img3(buffer,dims2);
    for (size_t i=0; i<N; ++i)
    {
        NICORE_COMPARE(img3[i], buffer[i]);
    }

    std::vector<size_t> dims3={3,2,1};
    NICORE_COMPARE(img3.haveExternalBuffer(), true);
    NICORE_COMPARE(img3.References(), 1);
    kipl::base::TImage<float,3> img4=img3;
    NICORE_COMPARE(img3.References(), 2);
    NICORE_COMPARE(img4.References(), 2);
    NICORE_COMPARE(img3.Size(), N);
    img3.resize(dims3);
    NICORE_COMPARE(img3.References(), 1);
    NICORE_COMPARE(img4.References(), 1);

    for (size_t i=0; i<N; ++i)
    {
        NICORE_COMPARE(img4[i], buffer[i]);
    }

    NICORE_COMPARE(img3.Size(), 6UL);
    NICORE_COMPARE(img3.haveExternalBuffer(), false);

    kipl::base::TImage<float,3> img5=img4;
    NICORE_COMPARE(img5.References(), 2);
    NICORE_COMPARE(img4.References(), 2);

    img5.Clone();
    NICORE_COMPARE(img5.References(), 1);
    NICORE_COMPARE(img4.References(), 1);
    ASSERT_TRUE(img4.GetDataPtr()!=img5.GetDataPtr());

    img3.Clone(img4);
    NICORE_COMPARE(img3.Size(), img4.Size());
    ASSERT_TRUE(img3.GetDataPtr()!=img4.GetDataPtr());

    for (size_t i=0; i<N; ++i)
    {
        NICORE_COMPARE(img4[i], img3[i]);
    }

    delete [] buffer;
}
