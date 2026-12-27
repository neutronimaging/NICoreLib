//<LICENCE>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

#include "../../include/filters/filterbase.h"
#include "../../include/filters/filter.h"
#include "../../include/filters/stddevfilter.h"


namespace kipl { namespace filters {


StdDevFilter::StdDevFilter(size_t size, FilterBase::EdgeProcessingStyle eps) :
    m_FilterSize(size),
    m_eEdgeProcessingStyle(eps)
{

}

StdDevFilter::~StdDevFilter()
{

}

kipl::base::TImage<float,2> StdDevFilter::operator() (kipl::base::TImage<float,2> img)
{
    kipl::base::TImage<float,2> res(img.dims());
    std::fill_n(res.GetDataPtr(),res.Size(),0.0f);

    if (m_FilterSize<2UL) // A single pixel has no deviation
        return res;

    kipl::base::TImage<double,2> values(img.dims());
    kipl::base::TImage<double,2> squares(img.dims());
    const float *pImg=img.GetDataPtr();
    double *pValues=values.GetDataPtr();
    double *pSquares=squares.GetDataPtr();
    for (size_t i=0; i<img.Size(); i++) {
        pValues[i]=pImg[i];
        pSquares[i]=pValues[i]*pValues[i];
    }

    const kipl::base::TImage<double,2> s2=BoxFilter(squares);
    const kipl::base::TImage<double,2> m=BoxFilter(values);

    float *pRes=res.GetDataPtr();
    const double *pS2=s2.GetDataPtr();
    const double *pM=m.GetDataPtr();

    const double M=1.0/static_cast<double>(m_FilterSize*m_FilterSize);
    const double M1=1.0/static_cast<double>(m_FilterSize*m_FilterSize-1);
    const double resolution=std::numeric_limits<float>::epsilon();

    for (size_t i=0; i<res.Size(); i++) {
        const double variance=M1*(pS2[i]-M*pM[i]*pM[i]);
        const double limit=resolution*M*pM[i];
        pRes[i]=variance<=limit*limit ? 0.0f : static_cast<float>(std::sqrt(variance)); // NaN stays NaN
    }

    return res;
}

kipl::base::TImage<double,2> StdDevFilter::BoxFilter(kipl::base::TImage<double,2> img)
{
    const std::vector<size_t> dimsU={m_FilterSize,1};
    const std::vector<size_t> dimsV={1,m_FilterSize};
    const std::vector<double> fKernel(m_FilterSize,1.0);

    kipl::filters::TFilter<double,2> filterU(fKernel,dimsU);
    kipl::filters::TFilter<double,2> filterV(fKernel,dimsV);

    kipl::base::TImage<double,2> imgU=filterU(img, m_eEdgeProcessingStyle);

    return filterV(imgU, m_eEdgeProcessingStyle);
}
}}
