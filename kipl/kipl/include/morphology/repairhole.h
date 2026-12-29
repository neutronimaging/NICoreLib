//LICENSE
#ifndef REPAIRHOLE_H
#define REPAIRHOLE_H

#include <list>
#include <limits>

#include "../base/kiplenums.h"
#include "../base/timage.h"
#include "morphology.h"


namespace kipl {
namespace morphology {

/// \brief Replaces pixels by the average of their valid neighbors, from the border of each hole inwards.
/// \param img the image to repair
/// \param holelist positions (index in the image data) of the pixels to replace
/// \param connect the neighborhood used for the average
///
/// Pixels with the largest value of T count as not valid. Pixels that can't be reached from a valid pixel, e.g. if all
/// pixels of the image are in the list, keep their value.
template <class T>
void RepairHoles(kipl::base::TImage<T> &img, std::vector<size_t> &holelist, kipl::base::eConnectivity connect);
}

}

#include "core/repairhole.hpp"
#endif // REPAIRHOLE_H
