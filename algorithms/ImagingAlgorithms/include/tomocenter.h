//<LICENSE>
#ifndef TOMOCENTER_H
#define TOMOCENTER_H
#include "ImagingAlgorithms_global.h"
#include <vector>

#include <base/timage.h>
#include <logging/logger.h>

namespace ImagingAlgorithms {
/// Estimates the position of the rotation axis from two projections, 180 degrees apart.
///
/// Positions are pixel indices relative to the left side of the ROI: 0 is the center of the first pixel. This is the
/// position that the back-projectors of MuhRec need as center.
class IMAGINGALGORITHMSSHARED_EXPORT TomoCenter
{
    kipl::logging::Logger logger;
public:
    enum eEstimator {
        leastSquare,
        correlation,
        centerOfGravity
    };

    TomoCenter();

    /// Fraction of the lines used for the estimate, those far from the mean or the fitted line are skipped.
    void setFraction(double f);

    /// \param img0 projection at 0 degrees
    /// \param img180 projection at 180 degrees
    /// \param est method to compare the lines
    /// \param _roi region of interest (x0, y0, x1, y1), without x1 and y1
    /// \param bTilt fit a line to the positions, otherwise use their mean
    /// \param center position of the axis, with bTilt in the line pivot
    /// \param tilt angle in degrees: the axis is at center-tan(tilt)*(y-pivot) in line y of the image (only with bTilt)
    /// \param pivot line of the image (only with bTilt)
    void estimate(kipl::base::TImage<float,2> &img0,
                  kipl::base::TImage<float,2> &img180,
                  ImagingAlgorithms::TomoCenter::eEstimator est,
                  const std::vector<size_t> & _roi,
                  bool bTilt,
                  double &center,
                  double &tilt,
                  double &pivot);

    void estimate(kipl::base::TImage<float,2> &img0,
                  kipl::base::TImage<float,2> &img180,
                  ImagingAlgorithms::TomoCenter::eEstimator est,
                  const std::vector<size_t> &_roi,
                  bool bTilt,
                  float &center,
                  float &tilt,
                  float &pivot);

    vector<double> centers();
    void tiltParameters(double &k, double &m);
    double center(double y);
    double R2();
    void savePoints(bool save);
    void setPointsFileName(const std::string & fname);
private:
    double computeR2(std::vector<double> &vec,double k, double m);
    float CorrelationCenter();

    float LeastSquareCenter();

    float CenterOfGravity(const kipl::base::TImage<float,2> img, size_t start, size_t end);

    std::vector<size_t> roi;
    double fraction;
    double tiltM;
    double tiltK;
    double mR2;
    kipl::base::TImage<float,2> m_Proj0Deg;
    kipl::base::TImage<float,2> m_Proj180Deg;
    std::vector<double> m_vCoG;
    bool bSavePoints;
    std::string pointsFileName;
};
}
#endif // TOMOCENTER_H
