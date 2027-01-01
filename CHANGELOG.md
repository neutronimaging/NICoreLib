# Changelog

Changes of NICoreLib releases. Versions come from the git tags (see *Version* in `README.md`); NICoreLib's history
before 2026-11-27 is the `core/` directory of [imagingsuite](https://github.com/neutronimaging/imagingsuite), so
`v4.5.1` is imagingsuite's tag.

Add new changes under an *Unreleased* heading at the top; it gets the version and date when the release is tagged.

## 4.8.1 — 2027-01-01

Bug fix release (#63). The interface is unchanged.

**MuhRec up to 4.7.0 crashes at every start** if the sample, operator or instrument name was empty, or had an `&`, in the last
reconstruction. This version has the fix; MuhRec gets it when it is built with 4.8.1. Until then, delete the file
`.imagingtools/CurrentRecon.xml` in the home folder.

### Fixed

* `ConfigBase::LoadConfigFile`: crash if the operator, instrument, project number or sample in the file is empty, or has a
  character that is not valid in XML, such as `&`. MuhRec crashed at every start after a reconstruction with such a text.
  Files with invalid characters now give a `ModuleException`; empty texts are read as empty texts.
* `ConfigBase::cUserInformation::WriteXML` and `ModuleConfig::WriteXML` encode `&`, `<`, `>` and quotation marks, so that the file
  can be read again.
* `ConfigBase::LoadConfigFile` closes the file if it stops with an exception. On Windows the file could not be changed or deleted
  until the program ended.

## 4.8.0 — 2027-01-01

Fixes of two crashes (#46), and a setting that is not used any more is removed (#41).

**The interface changes:** `kipl::base::eThreadingMethod` is removed. MuhRec up to 4.6.1 does not compile with this version; to
build these versions from source, use NICoreLib 4.7.1 or older. MuhRec 4.7.0 and NIGUILib 4.6.1 compile without changes.

### Changed

* The description of `kipl::base::HistogramOpt` says that it is experimental test code and that `Histogram` is the function to
  use.

### Removed

* `kipl::base::eThreadingMethod` (`threadingSTL`, `threadingOpenMP`) with `enum2string`, `string2enum` and the stream operator.
  NICoreLib did not use it. It selected the version of MuhRec's back-projector, which only has threads now. Programs that use
  the enum, such as MuhRec up to 4.6.1, do not compile with this version.

### Fixed

* `FFTBase` and `FFTBaseFloat`: programs that use FFT objects in several threads could crash, because the plans of FFTW were
  destroyed without the lock.
* `TMedianFilter`: crash if the image was smaller than the filter, for example 3x40 pixels with a 5x5 filter
  (neutronimaging/imagingsuite#422). The results for larger images do not change.

## 4.7.1 — 2026-12-31

Bug fix release (#42). The interface is unchanged.

**The center of rotation from `TomoCenter` changes.** Centers from the method *Least square* are 0.5 pixels lower than
before. If you corrected the centers of earlier versions by hand, do not do it any more.

### Fixed

* `TomoCenter`: the center is the pixel index that MuhRec's back-projectors need. *Least square* gave a center 0.5 pixels
  too high. *Correlation* gave the mirrored center (109.5 instead of 90 in an image with 200 columns) and the wrong sign of
  the tilt; it also used the product of the lines without normalization, which prefers strong signals to matching lines.
* `LinearLSFit` with a fraction of the points read outside its data if several points had the same distance to the line, for
  example if all lines of an image gave the same center.

## 4.7.0 — 2026-12-30

`ThreadPool::parallel_for` (#37), its first use in `ReferenceImageCorrection` instead of OpenMP (#35), and fixes of an endless
loop in `RepairHoles` (#36) and of an occasional error of `SortSpotClean` with threads on Windows (#39). Programs that use
`ReferenceImageCorrection` must be compiled again.

### Added

* `kipl::utilities::ThreadPool::parallel_for(begin, end, block_size, f)` calls `f(first, last)` for blocks of an index range
  in parallel and returns when they are finished. The blocks do not depend on the number of threads, exceptions reach the
  caller, and several threads or nested calls can use the same pool (neutronimaging/imagingsuite#855, points 2 and 3).

### Changed

* The Conan recipe describes the folders of a checkout, so other projects can use it with `conan editable add`
  (imagingsuite's README, *Working on NICoreLib or NIGUILib at the same time*). The package is unchanged.

* `ReferenceImageCorrection` (open beam and black body correction) uses kipl's `ThreadPool` instead of OpenMP. Same results;
  parallel on macOS too. The class has a new private member: programs that use it must be compiled again.

### Fixed

* `kipl::morphology::RepairHoles` never returned if the image has no valid pixel. MuhRec would hang on a projection without
  signal (open beam correction with logarithm); the spot cleaning uses the same function. Now such pixels keep their value,
  and `ReferenceImageCorrection` writes a warning to the log.

* `SortSpotClean` with several threads sometimes stopped with "solve(): solution not found" on Windows. Threads that used
  LAPACK for the first time at the same moment could get wrong machine constants. The straight line is now calculated
  without LAPACK; same results, and faster with threads.

### Removed

* Commented-out OpenMP code and the old project files (Eclipse, qmake, makefiles, `modules/builder.sh`) of libraries that
  CMake builds. The compiled code is the same.

## 4.6.4 — 2026-12-27

Fixes of the weighted average in `AverageImage` (#30). The other library code is that of 4.6.3.

### Fixed

* `AverageImage`, weighted average: NaN pixels for images with many counts and little noise, e.g. most of an image with
  30000 counts and a noise of 5 (neutronimaging/imagingsuite#819). `StdDevFilter` now calculates in double precision;
  its result is never NaN for finite images.
* `AverageImage`, weighted average: images without local variation have the weight of the least noisy image, as in the MAD
  weighted average. Their weight was 1/(number of pixels), so a spot in one of several empty dark images got nearly the
  full weight.
* `AverageImage`, weighted and MAD weighted average: inf and NaN pixels have no weight. A pixel is NaN only if no image
  has a finite value there.
* `AverageImage::setWindowSize` had no effect.

## 4.6.3 — 2026-12-24

Fixes of `SortSpotClean`, needed by imagingsuite 4.6.0 (#26). The other library code is that of 4.6.2.

### Fixed

* `SortSpotClean`: images smaller than the patch size in one direction terminated the program when threads were used
  (neutronimaging/imagingsuite#854) and threw an exception otherwise. The patch is now limited to the image size.
* `SortSpotClean`: exceptions thrown in the thread pool reach the caller instead of terminating the program.
* `SortSpotClean`: `setConnectivity`, `setLimits` and `setCleanInfNan` had no effect. Inf and NaN are replaced and the
  values limited before the spots are detected, as in `MorphSpotClean`. Results with the default settings are unchanged.
* `SortSpotClean`: `eSortSpotQuantile::DarkSpots` never found a spot, its range of candidates was empty.

### Tests

* `modules/UnitTests/tModuleConfig` converted to GoogleTest and added to the build (the last Qt Test program). Its
  three tests that used `ReconConfig` (imagingsuite's ReconFramework) use the test's `DummyConfig`, which now writes
  and parses three projection parameters like `ReconConfig`; `testGetCommandLinePars` checks the parsed values.
  No library change.

## 4.6.2 — 2026-12-18

Same library code as 4.6.1 (and imagingsuite's frozen `core/`); the first release uploaded to Cloudsmith, so
version ranges such as `nicorelib/[>=4.6.1 <5]` resolve without pre-releases (neutronimaging/imagingsuite#873).

### Build and packaging

* CI uploads the Conan packages to Cloudsmith: tags `v*` to `neutronimaging/nicorelib-release`, `master` to
  `neutronimaging/nicorelib-devel` (shared and static, three platforms; #20). The dependency binaries ConanCenter
  lacks for these profiles (checked on every upload by `tools/conan_upload.py`) always go to `nicorelib-release`
  (#21).
* `conanfile.py`: the recipe loads without its sources (a Conan server reading an uploaded recipe); the version then
  comes from the package reference (#20).

## 4.6.1 — 2026-12-13

Same library code as imagingsuite's frozen `core/` (neutronimaging/imagingsuite#866).

### Fixes

- `gradientGuidedThreshold::setDataThreshold`: the `T0` and `std::set<T0>` overloads did not compile; the
  `T0 *, size_t` overload copied `N` (the image dimension) values instead of `Nelements`. The single-value overload
  now replaces the thresholds with that value, like the other overloads. `gradientguidedthreshold.h` includes `<set>`,
  `<map>` and `<string>`, the `.hpp` `<algorithm>`. New unit test `testGradientGuidedThresholdSetters` (#16).

### Maintenance

- Removed two macOS `.DS_Store` files added by mistake in #16; `.gitignore` ignores them (#18).

## 4.6.0 — 2026-12-12

First release of NICoreLib as a repository and Conan package of its own. Compared with `core/` in imagingsuite
4.5.1:

### Packaging and build

- Root Conan recipe and CMake build: package `nicorelib` with one Conan component and CMake target per library
  (`nicorelib::kipl`, …) and `nicorelib::nicorelib` for all; version from the git tags; `test_package` (#1).
- Conan option `shared=False`: static libraries with static dependencies (#2).
- Options `with_tests` (GoogleTest unit tests) and `with_python` (pybind11 modules `imgalg`, `advfilters`, `imgio`; `imgio` added to this list in 4.6.1).
- Profiles for Linux (gcc 11), macOS arm64 (Apple clang) and Windows (VS 2022 `windows_msvc_17_release`, VS 2026
  `windows_msvc_18_release`); pixi tasks for building, testing and packaging.
- GitHub Actions for the libraries (shared and static packages) and the python modules on Linux, macOS and Windows
  (`windows-2025` with VS 2026), with a Conan cache per workflow and runner image (#1, #13).
- `conan-config/`: Conan compatibility plugin that lets VS 2026 (MSVC 195) builds use ConanCenter's VS 2022 binaries
  (`pixi run conan-config` or `conan config install conan-config`) (#13).
- CMake 3.30 or newer; 4.2 or newer for VS 2026.

### Removed

- HDF5: no longer a dependency (it was unused); armadillo is built with `use_hdf5=False` (#10).
- ReaderGUI (Qt GUI library): it belongs to the GUI layer and is in imagingsuite's `GUI/qt/ReaderGUI` (#12).
- Qt: the unit tests no longer use Qt Test, so building and testing NICoreLib needs no Qt (#3–#9, #11).

### Library changes (made in imagingsuite after 4.5.1, before the split)

- **Source-incompatible:** `kipl::base::eConnectivity` and `ImagingAlgorithms::eAverageImageMethod` are now
  `enum class`; use qualified names such as `kipl::base::eConnectivity::conn8`.
- Average images: MAD-weighted average (`eAverageImageMethod::MADWeightedAverage`); sigma clipping
  (`math/sigmaclip.h`); `std::vector` version of `median_STL`.
- `argsort` (`algorithms/sortalg.h`); `ImagePatchExtractor` (`base/tsubimage.h`) with boundary checks; const access
  operators of `TImage` fixed.
- Spot cleaning: the sort-spot-clean algorithm (`sortspotclean.h`, also in `imgalg`) with an absolute threshold;
  dilation of pixel lists with 4- and 8-connectivity (`algorithms/listmorphology.h`).
- Windows: `windows.h` min/max conflict in `utilities/threadpool.h` fixed.

### Fixes in NICoreLib

- `TMedianFilter`: out-of-bounds reads at the right and bottom image edges.
- `gradientGuidedThreshold`: did not compile after the `eConnectivity` change (#11).
- `contrastsampleanalysis.h` includes `<list>` itself (it relied on other headers to provide it).

### Unit tests

- All unit tests use GoogleTest (`testsupport/` helpers, `NICORE_TIMED` for timing output) and run with ctest;
  pytest smoke tests for the python modules (#3–#9, #11).
