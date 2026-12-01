// GoogleTest version of the former Qt Test program (same test names and checks).
#include <nicore_test.h>

#include <iostream>

#include <algorithm>

#include <sstream>
#include <list>
#include <limits>
#include <cmath>
#include <tuple>
#include <base/timage.h>
#include <base/index2coord.h>
#include <math/tcenterofgravity.h>
#include <math/circularhoughtransform.h>
#include <math/nonlinfit.h>
#include <filters/filter.h>
#include <drawing/drawing.h>
#include <math/statistics.h>
#include <math/mathfunctions.h>
#include <math/findpeaks.h>
#include <math/image_statistics.h>
#include <math/covariance.h>
#include <math/gradient.h>
#include <math/core/sigmaclip.hpp>
#include <math/linfit.h>
#include <base/thistogram.h>
#include <io/io_tiff.h>
#include <io/io_csv.h>

// Fixture: Qt Test built one object for all test functions; GoogleTest builds the fixture (and runs its
// constructor) for every test.
class TKiplMathTest : public ::testing::Test
{
protected:
    TKiplMathTest();
    static bool qFuzzyCompare(double p1, double p2, double delta=0.000000000001)
    {
        return (std::abs(p1 - p2) <= delta * std::min(std::abs(p1), std::abs(p2)));
    }
protected:
    void testPolyFit();
// Bad
    void testCovDims();
protected:
    void TestGradient();
    kipl::base::TImage<float,2> sin2D;
    std::string data_path;
};

TKiplMathTest::TKiplMathTest()
{
    std::vector<size_t> dims={100,6};
    kipl::base::TImage<float,2> img(dims);
    img=0.0f;
    for (int i=0; i<int(dims[1]); i++) {
        float *d=img.GetLinePtr(i);
        float w=2*(i+1)*3.1415926f/float(dims[0]);
 //       std::cout<<"w="<<w<<std::endl;
        for (int j=0; j<int(dims[0]); j++) {
            d[j]=sin(j*w)+i;
        }
    }
    sin2D=img;

    data_path = nicore::test::dataPath();
    kipl::strings::filenames::CheckPathSlashes(data_path,true);
}

void TKiplMathTest::testCovDims()
{
    kipl::base::TImage<float,2> img=sin2D;

    img.Clone();

    kipl::math::Covariance<float> cov;

    arma::mat C=cov.compute(img.GetDataPtr(),img.dims(),2);

    NICORE_COMPARE(C.n_rows, C.n_cols);

    NICORE_COMPARE(C.n_rows, int(img.Size(1)));
}

void TKiplMathTest::TestGradient()
{
//read data and expected gradient, compute gradient and compare

    double x[12] = {0.0500144, 0.0520624, 0.0541104, 0.0561584, 0.0582064, 0.0602544, 0.0623024,
                    0.0643504, 0.067481,  0.071577,  0.075673,  0.079769};

    double data[12] = {0.232335, 0.217474, 0.203564, 0.190545, 0.414715, 0.497566, 0.51482,  0.515086,
                    0.508319, 0.497549, 0.486791, 0.476251};
    double exp_gradient[12] = {-7.25634766, -7.02416992, -6.57446289, 51.55053711, 74.95629883, 24.43969727,
                               4.27734375, -0.77632507, -2.36423198, -2.62792969, -2.59985352, -2.57324219};

    double *comp_gradient = new double[12];

    kipl::math::num_gradient(data, x, 12, comp_gradient);

    for (int i=0; i<12; ++i)
    {
        std::cout << comp_gradient[i] << std::endl;
        ASSERT_TRUE(fabs(comp_gradient[i]-exp_gradient[i])<1e-7);
//        NICORE_COMPARE(comp_gradient[i], exp_gradient[i]); // does not like negative?
    }

    delete [] comp_gradient;

    // This gives a compilation error
//    // fake arrays to check what happens with int as inputs
//    int intx[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
//    int inty[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
//    int *int_gradient = new int[12];

//    kipl::math::num_gradient(inty, intx, 12, int_gradient);

    float x_f[12] = {0.0500144, 0.0520624, 0.0541104, 0.0561584, 0.0582064, 0.0602544, 0.0623024,
                    0.0643504, 0.067481,  0.071577,  0.075673,  0.079769};

    float data_f[12] = {0.232335, 0.217474, 0.203564, 0.190545, 0.414715, 0.497566, 0.51482,  0.515086,
                    0.508319, 0.497549, 0.486791, 0.476251};
    float exp_gradient_f[12] = {-7.25634766, -7.02416992, -6.57446289, 51.55053711, 74.95629883, 24.43969727,
                               4.27734375, -0.77632507, -2.36423198, -2.62792969, -2.59985352, -2.57324219};

    std::vector<float> comp_gradient_f(12);

    kipl::math::num_gradient(data_f, x_f, 12, comp_gradient_f.data());

    for (int i=0; i<12; ++i)
    {
        std::cout << comp_gradient_f[i] << std::endl;
        ASSERT_TRUE(fabs(comp_gradient_f[i]-exp_gradient_f[i])<1e-3);
//        NICORE_COMPARE(comp_gradient[i], exp_gradient[i]); // does not like negative?
    }

}

void TKiplMathTest::testPolyFit()
{
    std::vector<double> x={-8,-2,-1,0,1,2,15};
    std::vector<double> coef1 = {2,3};

    auto y1=kipl::math::polyVal(x,coef1);

    auto c=kipl::math::polyFit(x,y1,1);

    NICORE_COMPARE(c[0], coef1[0]);
    NICORE_COMPARE(c[1], coef1[1]);

    std::vector<double> coef2 = {2,3,1.5};

    auto y2=kipl::math::polyVal(x,coef2);

    auto c2=kipl::math::polyFit(x,y2,2);

    NICORE_COMPARE(c2[0], coef2[0]);
    NICORE_COMPARE(c2[1], coef2[1]);
    NICORE_COMPARE(c2[2], coef2[2]);

    std::vector<double> coef3 = {2,3,1.5,-0.5};

    auto y3=kipl::math::polyVal(x,coef3);

    auto c3=kipl::math::polyFit(x,y3,3);

    NICORE_COMPARE(c3[0], coef3[0]);
    NICORE_COMPARE(c3[1], coef3[1]);
    NICORE_COMPARE(c3[2], coef3[2]);
    NICORE_COMPARE(c3[3], coef3[3]);

}

TEST_F(TKiplMathTest, testCOG)
{
    kipl::math::CenterOfGravity cog;

    std::vector<size_t> dims={100,100,100};
    kipl::base::TImage<float,3> img(dims);
    kipl::base::coords3Df center;
    center.x=54;
    center.y=45;
    center.z=60;
    float R2=400;

    size_t i=0UL;
    float *pImg=img.GetDataPtr();
    for (size_t z=0; z<dims[2]; ++z)
    {
        for (size_t y=0; y<dims[1]; ++y)
        {
            for (size_t x=0; x<dims[0]; ++x, ++i)
            {
                pImg[i]=((x-center.x)*(x-center.x)+
                        (y-center.y)*(y-center.y)+
                        (z-center.z)*(z-center.z))<R2;
            }
        }
    }

//    kipl::base::coords3Df cogcenter=cog.findCenter(img, false);
//    ostringstream msg;
//    msg<<center.x<<"!="<<cogcenter.x;
//    ASSERT_TRUE(cogcenter.x==center.x) << msg.str().c_str();

//    msg.str("");
//    msg<<center.y<<"!="<<cogcenter.y;
//    ASSERT_TRUE(cogcenter.y==center.y) << msg.str().c_str();
//    msg.str("");
//    msg<<center.z<<"!="<<cogcenter.z;
//    ASSERT_TRUE(cogcenter.z==center.z) << msg.str().c_str();

//    std::vector<float> k(30,1.0f);
//    std::vector<size_t> kd={3,3,3};
//    kipl::filters::TFilter<float,3> box(k,kd);

//    kipl::base::TImage<float,3> fimg=box(img,kipl::filters::FilterBase::EdgeValid);
//    cogcenter=cog.findCenter(fimg, true);

//    msg.str("");
//    msg<<center.x<<"!="<<cogcenter.x;
//    float delta=0.01f;
//    ASSERT_TRUE(qFuzzyCompare(cogcenter.x,center.x,delta)) << msg.str().c_str();

//    msg.str("");
//    msg<<center.y<<"!="<<cogcenter.y;
//    ASSERT_TRUE(qFuzzyCompare(cogcenter.y,center.y,delta)) << msg.str().c_str();
//    msg.str("");
//    msg<<center.z<<"!="<<cogcenter.z;
//    ASSERT_TRUE(qFuzzyCompare(cogcenter.z,center.z,delta)) << msg.str().c_str();
}

TEST_F(TKiplMathTest, testCircularHoughTransform)
{
    std::vector<size_t> dims={100,100};

    kipl::base::TImage<float,2> img(dims);

//    kipl::drawing::Circle<float> circ1(10.0);
//    kipl::drawing::Circle<float> circ2(5.0);

//    circ1.Draw(img,50,50,1.1);

//    circ1.Draw(img,75,25,0.6);
//    circ1.Draw(img,70,80,2.3);
//    circ2.Draw(img,25,75,1.5);

//    kipl::math::CircularHoughTransform cht;

//    kipl::base::TImage<float,2> chm=cht(img,10.0f);

//    kipl::io::WriteTIFF32(img,"cht_orig.tif");
//    kipl::io::WriteTIFF32(chm,"cht_map.tif");

//    chm=cht(img,10.0f,true);

//    kipl::io::WriteTIFF32(img,"chtg_orig.tif");
//    kipl::io::WriteTIFF32(chm,"chtg_map.tif");
}

TEST_F(TKiplMathTest, testNonLinFit_enums)
{
    std::string val;
    Nonlinear::eProfileFunction e;

    val="GaussProfile";
    string2enum(val,e);
    NICORE_COMPARE(e, Nonlinear::eProfileFunction::fnSumOfGaussians);
    val="LorenzProfile";
    string2enum(val,e);
    NICORE_COMPARE(e, Nonlinear::eProfileFunction::fnLorenzian);
    val="VoightProfile";
    string2enum(val,e);
    NICORE_COMPARE(e, Nonlinear::eProfileFunction::fnVoight);

    NICORE_COMPARE(enum2string(Nonlinear::eProfileFunction::fnSumOfGaussians), std::string("GaussProfile"));
    NICORE_COMPARE(enum2string(Nonlinear::eProfileFunction::fnLorenzian), std::string("LorenzProfile"));
    NICORE_COMPARE(enum2string(Nonlinear::eProfileFunction::fnVoight), std::string("VoightProfile"));

    ostringstream msg;

    msg.str("");
    msg<<Nonlinear::eProfileFunction::fnSumOfGaussians;
    NICORE_COMPARE(msg.str(), std::string("GaussProfile"));
    msg.str("");
    msg<<Nonlinear::eProfileFunction::fnLorenzian;
    NICORE_COMPARE(msg.str(), std::string("LorenzProfile"));
    msg.str("");
    msg<<Nonlinear::eProfileFunction::fnVoight;
    NICORE_COMPARE(msg.str(), std::string("VoightProfile"));
}

TEST_F(TKiplMathTest, testFindPeaks)
{
    const size_t N=100;
    float x[N];
    float y[N];

    for (size_t i=0; i<N; ++i) {
        x[i]=float(i)/10.0f;
        y[i]=sin(x[i])+5;
    }

    std::list<size_t> peaks;
    size_t cnt=kipl::math::findPeaks(y,N,5.0f,0.5f,peaks);

    NICORE_COMPARE(cnt, 2UL);
    NICORE_COMPARE(cnt, peaks.size());
}

TEST_F(TKiplMathTest, testStatistics)
{
    kipl::math::Statistics stats;

    ASSERT_TRUE(stats.n()==0UL);
    ASSERT_TRUE(stats.E()==0.0f);
    ASSERT_TRUE(stats.s()==0.0f);
    ASSERT_TRUE(stats.Min()==0.0f);
    ASSERT_TRUE(stats.Max()==0.0f);
    ASSERT_TRUE(stats.V()==0.0f);
    ASSERT_TRUE(stats.Sum()==0.0f);
    ASSERT_TRUE(stats.Sum2()==0.0f);

    double data[10]={ 4.49201549,  3.63910658,  1.14245381,  2.42364998,  2.12082273,
                     -0.89899808,  2.27052317,  0.62877943,  5.10328637,  4.0204556};

    for (int i=0; i<10; ++i)
        stats.put(data[i]);
    double eps=0.0001;
    ASSERT_TRUE(fabs(stats.Sum()==24.942095070011739)<eps);
    ASSERT_TRUE(fabs(stats.Sum2()==93.664900413805682)<eps);
    ASSERT_TRUE(stats.n()==10UL);
    ASSERT_TRUE(fabs(stats.E()-2.4942095070011741)<eps);
    cout<<stats.s()<<std::endl;
    ASSERT_TRUE(fabs(stats.s()-1.7735300889935668)<eps);
    ASSERT_TRUE(fabs(stats.Min()==-0.89899808236334788)<eps);
    ASSERT_TRUE(fabs(stats.Max()==5.1032863747302493)<eps);
    ASSERT_TRUE(fabs(stats.V()==3.1454089765655291)<eps);
}

TEST_F(TKiplMathTest, testImageStats)
{
    double data[10]={ 4.49201549,  3.63910658,  1.14245381,  2.42364998,  2.12082273,
                     -0.89899808,  2.27052317,  0.62877943,  5.10328637,  4.0204556};

    double eps=0.0001;
    std::pair<double,double> stat=kipl::math::statistics(data,10);

    ASSERT_TRUE(fabs(stat.first-2.4942095070011741)<eps);

    std::cout << stat.second << std::endl;
    ASSERT_TRUE(fabs(stat.second-1.7735300889935668)<eps);
}

TEST_F(TKiplMathTest, testSignFunction)
{
    std::ostringstream msg;
    for (int i=-10; i<10; ++i) {
        msg.str("");
        msg<<"Sign for "<<i<<" is "<<kipl::math::sign(i);
        if (i<0)
            ASSERT_TRUE(kipl::math::sign(i)==int(-1)) << msg.str().c_str();
        else {
        if (i==0)
            ASSERT_TRUE(kipl::math::sign(i)==0) << msg.str().c_str();
        else {
            if (i>0)
                ASSERT_TRUE(kipl::math::sign(i)==1) << msg.str().c_str();
            }
        }
    }

    for (float f=-10.0f; f<10.0f; ++f) {
        msg.str("");
        msg<<"Sign for "<<f<<" is "<<kipl::math::sign(f);
        if (f<0.0f)
            ASSERT_TRUE(kipl::math::sign(f)==-1) << msg.str().c_str();
        else {
            if (f==0.0f)
                ASSERT_TRUE(kipl::math::sign(f)==0) << msg.str().c_str();
            else {
                if (f>0.0f)
                    ASSERT_TRUE(kipl::math::sign(f)==1) << msg.str().c_str();
            }
        }

    }

    ASSERT_TRUE(kipl::math::sign(std::numeric_limits<float>::infinity())==1) << "Plus inf";
    ASSERT_TRUE(kipl::math::sign(-std::numeric_limits<float>::infinity())==-1) << "Minus inf";
}

TEST_F(TKiplMathTest, testCovSymmetry)
{
    kipl::base::TImage<float,2> img=sin2D;

    img.Clone();

    kipl::math::Covariance<float> cov;

    arma::mat C=cov.compute(img.GetDataPtr(),img.dims(),2);

    for (int i=0; i<int(img.Size(1)); i++)
    {
        for (int j=i; j<int(img.Size(1)); j++)
        {
            NICORE_COMPARE(C.at(i,j), C.at(j,i));
        }
    }
}

TEST_F(TKiplMathTest, testCovIntactData)
{
    kipl::base::TImage<float,2> img=sin2D;

    img.Clone();

    kipl::math::Covariance<float> cov;

    arma::mat C=cov.compute(img.GetDataPtr(),img.dims(),2);

    for (int i=0; i<int(img.Size()); i++)
        NICORE_COMPARE(img[i], sin2D[i]);
}

TEST_F(TKiplMathTest, testCovSmallData)
{
    kipl::base::TImage<float,2> img=sin2D;

    img.Clone();

    kipl::math::Covariance<float> cov;

    cov.setResultMatrixType(kipl::math::CovarianceMatrix);

    arma::mat C=cov.compute(img.GetDataPtr(),img.dims(),2);

    for (size_t i=0 ; i<img.Size(1); ++i)
    {
        for (size_t j=0 ; j<img.Size(1); ++j)
        {
  //          std::cout<<std::setw(12)<<C[i][j];

        }
//        std::cout<<std::endl;
        ASSERT_TRUE(fabs(C.at(i,i)-0.5)<1e-7);
    }
}

TEST_F(TKiplMathTest, testCorrSmallData)
{
    kipl::base::TImage<float,2> img=sin2D;

    img.Clone();

    kipl::math::Covariance<float> cov;
    cov.setResultMatrixType(kipl::math::CorrelationMatrix);

    arma::mat C=cov.compute(img.GetDataPtr(),img.dims(),2);

    for (size_t i=0 ; i<img.Size(1); i++) {
        for (size_t j=0 ; j<img.Size(1); j++) {
            std::cout<<std::setw(12)<<C.at(i,j);
        }
        std::cout<<std::endl;
        ASSERT_TRUE(fabs(C.at(i,i)-1.0)<1e-7);
    }
}

TEST_F(TKiplMathTest, testMinMax)
{
    std::vector<size_t> dims={100UL,100UL};
    kipl::base::TImage<float,2> img(dims);

    for (size_t i=0; i<img.Size(); ++i)
        img[i]=static_cast<float>(i);

    float mi = 0.0f;
    float ma = 0.0f;

    kipl::math::minmax(img.GetDataPtr(),img.Size(),&mi,&ma);
    NICORE_COMPARE(mi, 0.0f);
    NICORE_COMPARE(ma, img.Size()-1.0f);
    // const float infval=std::numeric_limits<float>::infinity();
    const float nanval=std::numeric_limits<float>::quiet_NaN();

    img[1] =  nanval;
    img[2] = -nanval;

    kipl::math::minmax(img.GetDataPtr(),img.Size(),&mi,&ma,true);
    NICORE_COMPARE(mi, 0.0f);
    NICORE_COMPARE(ma, img.Size()-1.0f);

    
    // kipl::math::minmax(img.GetDataPtr(),img.Size(),&mi,&ma,false);
    // ASSERT_TRUE(std::isnan(mi));
    // ASSERT_TRUE(std::isnan(ma));

    // img[1] =  infval;
    // img[2] = -infval;

    // kipl::math::minmax(img.GetDataPtr(),img.Size(),&mi,&ma,false);
    // ASSERT_TRUE(std::isinf(mi));
    // ASSERT_TRUE(std::isinf(ma));
}

TEST_F(TKiplMathTest, testPolyVal)
{
    std::vector<double> x={-2,-1,0,1,2};
    std::vector<double> y1={-4,-1,2,5,8};
    std::vector<double> coef1 = {2,3};

    auto y=kipl::math::polyVal(x,coef1);

    for (auto itRes=y.begin(), itExp=y1.begin(); itRes!=y.end(); ++itRes, ++itExp)
        NICORE_COMPARE(*itRes, *itExp);
}

TEST_F(TKiplMathTest, testPolyDeriv)
{
    std::vector<double> coef1 = {2,3};
    std::vector<double> dc1   = kipl::math::polyDeriv(coef1,1);
    NICORE_COMPARE(dc1.size(), 1UL);
    NICORE_COMPARE(dc1[0], 3.0);
    std::vector<double> ddc1  = kipl::math::polyDeriv(coef1,2);
    NICORE_COMPARE(ddc1.size(), 0UL);

    std::vector<double> coef2 = {2,3,1.5};
    std::vector<double> dc2   = kipl::math::polyDeriv(coef2,1);
    NICORE_COMPARE(dc2.size(), 2UL);
    NICORE_COMPARE(dc2[0], 3.0);
    NICORE_COMPARE(dc2[1], 3.0);

    std::vector<double> ddc2  = kipl::math::polyDeriv(coef2,2);
    NICORE_COMPARE(ddc2.size(), 1UL);
    NICORE_COMPARE(ddc2[0], 3.0);

    std::vector<double> coef3 = {2,3,1.5,-0.5};
    std::vector<double> dc3   = kipl::math::polyDeriv(coef3,1);

    NICORE_COMPARE(dc3.size(), 3UL);
    NICORE_COMPARE(dc3[0], 3.0);
    NICORE_COMPARE(dc3[1], 3.0);
    NICORE_COMPARE(dc3[2], -1.5);

    std::vector<double> ddc3  = kipl::math::polyDeriv(coef3,2);
    NICORE_COMPARE(ddc3.size(), 2UL);
    NICORE_COMPARE(ddc3[0], 3.0);
    NICORE_COMPARE(ddc3[1], -3.0);
}

TEST_F(TKiplMathTest, testFindLimits)
{
    std::vector<size_t> vec(100,1UL);

    size_t lo,hi;
    kipl::base::FindLimits(vec,90.0f,lo,hi);

    NICORE_COMPARE(lo, 4UL);
    NICORE_COMPARE(hi, 94UL);

    kipl::base::FindLimits(vec,80.0f,lo,hi);
    NICORE_COMPARE(lo, 9UL);
    NICORE_COMPARE(hi, 89UL);
}

TEST_F(TKiplMathTest, testARMANonLinFit_SumOfGaussianFunction)
{
    Nonlinear::SumOfGaussians sog(1);
    NICORE_COMPARE(sog.getNpars(), 3); // Three parameters as we have position, amplitude and width.
    NICORE_COMPARE(sog.getNpars2fit(), 3); // Default all will be fitted

    std::vector<bool> lv={false,true,true};
    sog.setLock(lv);
    for (int i=0; i<sog.getNpars(); ++i)
        NICORE_COMPARE(sog.isFree(i), lv[i]);

    NICORE_COMPARE(sog.getNpars2fit(), 1);
    sog[0]=1;
    sog[1]=0;
    sog[2]=1;

    NICORE_COMPARE(sog(0.0), 1.0);
    ASSERT_TRUE(fabs(sog(1)-0.367879441171)<1.0e-7);

    Nonlinear::SumOfGaussians sog2(2);
    sog2[0]=1;
    sog2[1]=0;
    sog2[2]=1;
    sog2[3]=2;
    sog2[4]=0.5;
    sog2[5]=0.5;

    ASSERT_TRUE(fabs(sog2(0)-1.73575888234)<1.0e-7);
    ASSERT_TRUE(fabs(sog2(1)-1.10363832351)<1.0e-7);

    double x=1;
    double y0=0;
    double y1=0;
    arma::vec dyda(3);

    y0=sog(x);
    sog(x,y1,dyda);
    NICORE_COMPARE(y0, y1);
}

TEST_F(TKiplMathTest, testARMANonLinFit_GaussianFunction)
{
    Nonlinear::Gaussian g;
    NICORE_COMPARE(g.getNpars(), 4); // Three parameters as we have position, amplitude and width.
    NICORE_COMPARE(g.getNpars2fit(), 4); // Default all will be fitted

    std::vector<bool> lv={false,true,true,false};
    g.setLock(lv);
    for (int i=0; i<g.getNpars(); ++i)
        NICORE_COMPARE(g.isFree(i), lv[i]);

    NICORE_COMPARE(g.getNpars2fit(), 2);
    g[0] = 1.5;
    g[1] = 2;
    g[2] = 0.5;
    g[3] = 0.0;

    std::cout << g(1) << std::endl;
    NICORE_COMPARE(g(2.0), 1.5);
    ASSERT_TRUE(fabs(g(1)-0.20300292485491905)<1.0e-7);

    double x  = 1;
    double y0 = 0;
    double y1 = 0;
    arma::vec dyda(4);

    y0=g(x);
    g(x,y1,dyda);
    NICORE_COMPARE(y0, y1);
    std::cout << "dyda" << " " << dyda[0] << " " << dyda[1] << " " << dyda[2] << " " << dyda[3] << std::endl;
}

TEST_F(TKiplMathTest, testARMANonLinFit_fitter)
{
    int N=100;

    arma::vec x(N);
    arma::vec y(N);
    arma::vec sig(N);

    Nonlinear::SumOfGaussians sog0(1),sog(1);
    sog0[0] = 2; //A
    sog0[1] = 0; //m
    sog0[2] = 1; //s

    sog[0] = 1; //A
    sog[1] = 0.5; //m
    sog[2] = 1.5; //s

    for (int i=0; i<N; ++i)
    {
        x[i]=(i-N/2)*0.2;
        y[i]=sog0(x[i]);
      //  std::cout << "Data: x=" << " " << x[i] << " " << ", y=" << " " << y[i] << std::endl;
        sig[i]=1.0;
    }

    Nonlinear::LevenbergMarquardt mrq(1e-15);

    try
    {
        mrq.fit(x,y,sig,sog);
    }
    catch (std::exception &e)
    {
        FAIL() << e.what();
    }

    for (int i=0; i<3; ++i)
    {
        std::cout << "Data: sog=" << " " << sog[i] << " " << ", sog0=" << " " << sog0[i] << std::endl;
    }

    ASSERT_TRUE(fabs(sog[0]-sog0[0])<1e-3f);
    ASSERT_TRUE(fabs(sog[1]-sog0[1])<1e-3f);
    ASSERT_TRUE(fabs(sog[2]-sog0[2])<1e-3f);
}

TEST_F(TKiplMathTest, testARMANonLinFit_realDataFit)
{
    std::map<std::string,std::vector<float>> data;
    try {
        std::string fname=data_path+"1D/edgeprofiles/edgederiv_2mm.txt"; // Image size 122x300
        kipl::strings::filenames::CheckPathSlashes(fname,false);
        data = kipl::io::readCSV(fname,',',false);
    }
    catch (std::exception & e)
    {
         FAIL() << e.what();
    }

    size_t N = data["b"].size();

    arma::vec x(N);
    arma::vec y(N);
    arma::vec sig(N);

    Nonlinear::Gaussian gaussian;

    auto maxIt = std::max_element(data["b"].begin(),data["b"].end());
    auto pos = std::distance(data["b"].begin(),maxIt);

    std::cout << "pos" << " " << pos << std::endl;
    gaussian[0] = *maxIt;//A
    gaussian[1] =  data["a"][maxIt-data["b"].begin()]; //m
    gaussian[2] =  2.5; // s
    gaussian[3] =  0.1; // b

    std::cout << "Initial parameters:" << " " << gaussian[0] << " " << gaussian[1] << " " << gaussian[2] << " " << gaussian[3] << std::endl;
    for (size_t i=0; i<N; ++i)
    {
        x[i]=data["a"][i];
        y[i]=data["b"][i];
        sig[i]=1.0;
    }

    Nonlinear::LevenbergMarquardt mrq(1e-15);

    try
    {
        mrq.fit(x,y,sig,gaussian);
    }
    catch (std::exception &e)
    {
        FAIL() << e.what();
    }
    catch (...) {
        FAIL() << "unknown exception";
    }

    std::cout << "Fit parameters:" << " " << gaussian[0] << " " << gaussian[1] << " " << gaussian[2] << " " << gaussian[3] << std::endl;
}

TEST_F(TKiplMathTest, test_basic_outlier_removal)
{
    std::vector<double> data{1.0, 2.0, 3.0, 1000.0};
    auto [clipped, lower, upper] = kipl::math::sigma_clip(data, 1.0, 1.0);

    std::cout << "Clipped size:" << " " << clipped.size() << std::endl;
    std::cout << "Lower bound:" << " " << lower << std::endl;
    std::cout << "Upper bound:" << " " << upper << std::endl;    
    std::cout << "Clipped data:" << std::endl;
    for (double v : clipped) {
        std::cout << v << std::endl;
    }   
    // 1000 should be removed -> three elements remain
    NICORE_COMPARE(clipped.size(), static_cast<size_t>(3));
    ASSERT_TRUE(std::find(clipped.begin(), clipped.end(), 1000.0) == clipped.end());

    // mean of remaining should be 2.0
    double mean = std::accumulate(clipped.begin(), clipped.end(), 0.0) / clipped.size();
    ASSERT_TRUE(std::abs(mean - 2.0) < 1e-9);

    // bounds should be finite and contain the remaining values
    ASSERT_TRUE(std::isfinite(lower));
    ASSERT_TRUE(std::isfinite(upper));
    for (double v : clipped) {
        ASSERT_TRUE(v >= lower - 1e-12 && v <= upper + 1e-12);
    }
}

TEST_F(TKiplMathTest, test_nan_handling_and_outlier)
{
    std::vector<double> data{1.0, 2.0, std::nan(""), 3.0, 100.0};
    auto [clipped, lower, upper] = kipl::math::sigma_clip(data, 1.0, 1.0);

    // NaN and 100 should be removed -> remaining 1,2,3
    NICORE_COMPARE(clipped.size(), static_cast<size_t>(3));
    ASSERT_TRUE(!std::isnan(clipped[0]) && !std::isnan(clipped[1]) && !std::isnan(clipped[2]));
    double mean = std::accumulate(clipped.begin(), clipped.end(), 0.0) / clipped.size();
    ASSERT_TRUE(std::abs(mean - 2.0) < 1e-9);
}

TEST_F(TKiplMathTest, test_all_clipped_returns_empty)
{
    // Very tight clip -> everything removed
    std::vector<double> data{1000.0, 2000.0};
    auto [clipped, lower, upper] = kipl::math::sigma_clip(data, 0.0001, 0.0001);

    NICORE_COMPARE(clipped.size(), static_cast<size_t>(0));
    NICORE_COMPARE(lower, 0.0);
    NICORE_COMPARE(upper, 0.0);
}
