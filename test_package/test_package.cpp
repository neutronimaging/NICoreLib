// Uses one exported symbol of every nicorelib library, with the include styles of the sources.
#include <iostream>
#include <string>

#include <base/timage.h>             // nicorelib::kipl (includes sse2neon on arm64)
#include <base/KiplException.h>
#include <ModuleException.h>         // nicorelib::ModuleConfig
#include <ImagingException.h>        // nicorelib::ImagingAlgorithms
#include <advancedfilterexception.h> // nicorelib::AdvancedFilters
#include <profileextractor.h>        // nicorelib::ImagingQAAlgorithms
#include <readerexception.h>         // nicorelib::ReaderConfig

int main()
{
    kipl::base::TImage<float, 2> img({8, 8});
    img = 1.0f;

    ImagingQAAlgorithms::ProfileExtractor profile;
    profile.setPrecision(0.5f);

    int caught = 0;
    try { throw ModuleException("module"); }            catch (kipl::base::KiplException &) { ++caught; }
    try { throw ImagingException("imaging"); }          catch (kipl::base::KiplException &) { ++caught; }
    try { throw AdvancedFiltersException("filters"); }  catch (kipl::base::KiplException &) { ++caught; }
    try { throw ReaderException("reader"); }            catch (kipl::base::KiplException &) { ++caught; }

    std::cout << "nicorelib test_package: image " << img.Size(0) << "x" << img.Size(1)
              << ", sum " << img[0] * static_cast<float>(img.Size())
              << ", precision " << profile.precision() << ", exceptions " << caught << std::endl;
    return (caught == 4 && profile.precision() == 0.5f) ? 0 : 1;
}
