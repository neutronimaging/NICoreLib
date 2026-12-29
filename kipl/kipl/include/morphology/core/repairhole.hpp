//LICENSE
#ifndef REPAIRHOLE_HPP
#define REPAIRHOLE_HPP


#include <list>
#include <vector>

#include "../repairhole.h"
#include "../pixeliterator.h"

namespace kipl {
namespace morphology {

template <class T>
void RepairHoles(kipl::base::TImage<T,2> &img, std::vector<size_t> &holelist, kipl::base::eConnectivity connect)
{
    const T markedPixel = std::numeric_limits<T>::max();

    std::list<size_t> edgePixels;
    std::list<size_t> remainingPixels;

    std::list<pair<size_t,T> > processedPixels;

    kipl::base::PixelIterator neighborhood(img.dims(), connect);

    // Needed if there is no valid pixel to repair from
    std::vector<T> originalValues;
    originalValues.reserve(holelist.size());
    for (const auto & pixIt : holelist)
        originalValues.push_back(img[pixIt]);

    for (const auto  & pixIt : holelist)
    {
        img[pixIt]=markedPixel;
        edgePixels.push_back(pixIt);
    }

    while (!edgePixels.empty())
    {
        while (!edgePixels.empty())
        {
            size_t pixPos=edgePixels.front();
            edgePixels.pop_front();

            neighborhood.setPosition(pixPos);
            double sum=0.0f;
            int hitcnt=0;
            bool isEdge=false;

            for (const auto &neighborPix : neighborhood.neighborhood())
            {
                size_t pixel = pixPos + neighborPix;

                if (pixel<img.Size())
                {
                    T value=img[pixel];

                    if (value!=markedPixel)
                    {
                        sum+=img[pixel];
                        ++hitcnt;
                        isEdge=true;
                    }
                }
            }

            if (isEdge)
            {
                processedPixels.push_back(std::make_pair(pixPos,static_cast<T>(sum/hitcnt)));
            }
            else
            {
                remainingPixels.push_back(pixPos);
            }
        }

        if (processedPixels.empty())
        {
            // No remaining pixel has a valid neighbor and this will not change: restore their values and stop
            for (size_t i=0; i<holelist.size(); ++i)
            {
                if (img[holelist[i]]==markedPixel)
                    img[holelist[i]]=originalValues[i];
            }
            return;
        }

        for (auto & p : processedPixels)
            img[p.first]=p.second;

        processedPixels.clear();

        edgePixels.clear();
        edgePixels=remainingPixels;

        remainingPixels.clear();
    }

}

}

}
#endif // REPAIRHOLE_HPP
