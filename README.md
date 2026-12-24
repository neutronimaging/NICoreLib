# NICoreLib

Core C++ libraries for neutron imaging: the image-processing library **kipl**, the imaging and
quality-assurance algorithms, and the module and image-reader configuration used by the
[imagingsuite](https://github.com/neutronimaging/imagingsuite) applications (MuhRec, ...). Python
bindings (pybind11) expose the algorithms and the image reader.

The code comes from `imagingsuite/core` and is built here on its own, with Conan for the C++
dependencies, so that other projects can use it as a Conan package.

## Contents

| Library | Folder | Purpose |
|---|---|---|
| `kipl` | `kipl/kipl` | Image container `kipl::base::TImage`, I/O (TIFF, FITS, ...), filters, morphology, segmentation, math, FFT, logging, thread pool |
| `ImagingAlgorithms` | `algorithms/ImagingAlgorithms` | Image correction: averaging, normalization, spot cleaning, stripe filter, polynomial correction, centre of rotation, ... |
| `AdvancedFilters` | `algorithms/AdvancedFilters` | Nonlinear diffusion, inverse scale space and non-local means filters |
| `ImagingQAAlgorithms` | `algorithms/ImagingQAAlgorithms` | Quality assurance: ball and contrast phantoms, resolution and collimation estimates, profiles |
| `ModuleConfig` | `modules/ModuleConfig` | Configuration and loading of processing modules (XML) |
| `ReaderConfig` | `modules/ReaderConfig` | File sets, image readers and writers |

| Python module | Folder | Wraps |
|---|---|---|
| `imgalg` | `algorithms/pyimgalg` | ImagingAlgorithms (AverageImage, MorphSpotClean, StripeFilter, NormalizeImage, TomoCenter, ...) |
| `advfilters` | `algorithms/pyadvancedfilters` | AdvancedFilters (ISSfilter3D, NonLinDiffusionFilter2D/3D) |
| `imgio` | `modules/pyimgio` | ReaderConfig (ImageReader, FileSet, buildFileList) |

Other folders: `*/UnitTests` (GoogleTest unit tests, run by ctest; see [Unit tests](#unit-tests)), `testsupport` (GoogleTest helpers), `python/tests` (pytest smoke
tests of the bindings), `profiles` (Conan profiles), `test_package` (Conan consumer check),
`.github/workflows` (CI). ReaderGUI (Qt Widgets/Charts) is not part of NICoreLib; it lives in imagingsuite's
`GUI/qt/ReaderGUI` (Qt GUI layer).

Dependencies (from [ConanCenter](https://conan.io/center), see `conanfile.py`): armadillo,
OpenBLAS, FFTW, libtiff, cfitsio, libxml2, zlib, nlohmann_json, pybind11 (python modules),
dirent (Windows), sse2neon (arm64); GoogleTest for the unit tests (not passed on to package consumers).
The build needs no Qt and no HDF5: HDF5/NeXus reading (`io_nexus`, `ImageReader::ReadHDF`) is not built
(`HAVE_NEXUS` is not defined), and armadillo is built with `use_hdf5=False`. Consumers that use HDF5
themselves must require it in their own recipe.

## Building

The build uses Conan 2 and CMake; the build folder is `../build-NICoreLib` (next to the
repository). Supported platforms and the profiles used in CI:

| Platform | Compiler | Profile |
|---|---|---|
| Linux x86_64 (Ubuntu 22.04) | GCC 11 | `profiles/linux_gcc_11_release` |
| Windows x86_64 (CI, `windows-2025`) | MSVC 2026 (VS 18) | `profiles/windows_msvc_18_release` |
| Windows x86_64 (local) | MSVC 2022 (VS 17) | `profiles/windows_msvc_17_release` |
| macOS arm64 (CI) | Apple clang 17 (Xcode 16.4) | `profiles/macos_arm_clang_17_release` |
| macOS arm64 (local) | installed Apple clang | `profiles/macos_arm_local_release` |

With Visual Studio 2026 run `pixi run conan-config` once (or `conan config install conan-config`): its Conan
compatibility plugin lets MSVC 195 use ConanCenter's VS 2022 (MSVC 194) binaries, which ConanCenter has instead of 2026
ones, so the dependencies are downloaded rather than built from source. It replaces the Conan home's compatibility plugin.

Prerequisites:

* a C++20 compiler matching the profile (GCC, MSVC or Xcode),
* [pixi](https://pixi.sh) (recommended), or Python with Conan ≥ 2.33, CMake ≥ 3.30 (≥ 4.2 for VS 2026) and Ninja,
* for the unit tests:
  [TestData](https://github.com/neutronimaging/TestData) cloned next to this repository:

```bash
git clone https://github.com/neutronimaging/TestData.git ../TestData
```

### With pixi (recommended)

`pixi.toml` provides the tools (Conan, CMake, Ninja, Python with NumPy and pytest; patchelf on
Linux) from `pixi.lock` and the build tasks. The Conan profile is chosen per platform
(`NICORELIB_PROFILE`); a task can be given another one as argument.

```bash
pixi run test             # build libraries, unit tests and python modules; run ctest and pytest
pixi run build            # build only (libraries, unit tests, python modules)
pixi run build-core       # libraries and unit tests, no python modules
pixi run build-python     # libraries and python modules, no unit tests
pixi run test-core        # build, then ctest
pixi run test-python      # build, then pytest
pixi run create-package   # Conan package nicorelib/<version> in the local Conan cache
pixi run create-package-static   # the same with static libraries and static dependencies
pixi run clean            # remove ../build-NICoreLib
```

The python modules are built for the Python of the pixi environment: the default environment uses
the newest supported Python; `py311`, `py312` and `py313` pin a version:

```bash
pixi run -e py311 test-python
pixi run build-python profiles/linux_gcc_11_release    # explicit profile
```

The libraries and modules end up in `../build-NICoreLib/Release/lib` (Linux, macOS) or
`../build-NICoreLib/bin/Release` (Windows).

### With Conan directly

```bash
conan build . --profile:all profiles/linux_gcc_11_release --build=missing \
      -o "&:with_tests=True" -o "&:with_python=True"
ctest --test-dir ../build-NICoreLib/Release --output-on-failure
```

* `with_tests` (default `False`) builds the unit tests (GoogleTest from Conan),
* `with_python` (default `False`) builds the python modules; to choose the Python, add
  `-c tools.cmake.cmaketoolchain:extra_variables="{'Python3_EXECUTABLE': '/path/to/python', 'Python_EXECUTABLE': '/path/to/python'}"`,
* on Linux, the shared libraries copied into `lib/` get `$ORIGIN` runpaths with
  `patchelf --set-rpath '$ORIGIN' *.so*` (done by the pixi tasks).

To use the python modules from the build folder:

```bash
export PYTHONPATH=$PWD/../build-NICoreLib/Release/lib    # Windows: ..\build-NICoreLib\bin\Release
python -c "import imgalg, advfilters, imgio"
```

## Using NICoreLib in other projects

`conan create` (or `pixi run create-package`) makes a Conan package `nicorelib/<version>` with the
six libraries and their headers (no unit tests, no python modules). The package has one component
per library; each brings its dependencies with it.

Option `shared` (default `True`): with `-o "nicorelib/*:shared=False"` the libraries and all their
dependencies are static, so a consumer links one self-contained binary (no shared libraries to
deploy; the linker takes only the objects it uses). On Windows the static package defines the
`<NAME>_LIBRARY` export macros for its consumers. Consumers do not get OpenMP compile flags; a static
kipl adds the OpenMP runtime (`gomp`) on Linux.

| CMake target | Requires |
|---|---|
| `nicorelib::kipl` | armadillo, OpenBLAS, FFTW, libtiff, cfitsio, libxml2, zlib, nlohmann_json (+ dirent on Windows, sse2neon on arm64) |
| `nicorelib::ModuleConfig` | kipl, libxml2 |
| `nicorelib::ImagingAlgorithms` | kipl |
| `nicorelib::AdvancedFilters` | kipl |
| `nicorelib::ImagingQAAlgorithms` | kipl |
| `nicorelib::ReaderConfig` | kipl, ImagingAlgorithms, libxml2 |

### Version

The package version comes from the git tags (`set_version` in `conanfile.py`):

| Checkout | Version |
|---|---|
| on tag `v4.6.3` | `4.6.3` |
| N commits after `v4.6.3` | `4.6.4-dev.N+g<commit>` (pre-release of the next patch version) |
| no git or no tags | `project(NICoreLib VERSION ...)` in `CMakeLists.txt` |

A release is a tag: `git tag v4.6.3 && git push --tags`; the changes are in [CHANGELOG.md](CHANGELOG.md).
Version ranges such as `nicorelib/[>=4.6 <5]` resolve to releases only; development versions need the exact version or
`include_prerelease` in the range. `conan create . --version x.y.z` sets a version explicitly.

### Prebuilt packages (Cloudsmith)

CI uploads the packages to [Cloudsmith](https://cloudsmith.com), which hosts them free of charge for open-source
projects:

| Remote | Contents |
|---|---|
| `https://conan.cloudsmith.io/neutronimaging/nicorelib-release/` | releases (tags `v*`) and the dependency binaries ConanCenter lacks, kept |
| `https://conan.cloudsmith.io/neutronimaging/nicorelib-devel/` | development versions from `master` (`X.Y.Z-dev.N+g<commit>`), removed after a while |

Each upload has the shared and the static package for the three CI profiles (`profiles/linux_gcc_11_release`,
`macos_arm_clang_17_release`, `windows_msvc_18_release`). The dependency binaries of these profiles that ConanCenter
does not have are checked on every upload and go to `nicorelib-release` (for example OpenBLAS and armadillo, built with
NICoreLib's options, and on macOS libxml2); the other dependencies come from ConanCenter. Add `nicorelib-release`
also when you use development versions.

```bash
conan remote add nicorelib-release https://conan.cloudsmith.io/neutronimaging/nicorelib-release/
conan install . --build=missing      # nicorelib from Cloudsmith when the profile matches, else built from source
```

For development versions add the `nicorelib-devel` remote and allow pre-releases, for example with
`-cc core.version_ranges:resolve_prereleases=True` (or `include_prerelease` in the range).

### Consumer project

`conanfile.py` of the consumer:

```python
from conan import ConanFile
from conan.tools.cmake import cmake_layout

class MyApp(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps", "CMakeToolchain"

    def requirements(self):
        self.requires("nicorelib/[>=4.6 <5]")

    def layout(self):
        cmake_layout(self)
```

`CMakeLists.txt`:

```cmake
find_package(NICoreLib REQUIRED CONFIG)
add_executable(myapp main.cpp)
target_link_libraries(myapp PRIVATE nicorelib::kipl nicorelib::ImagingAlgorithms)
```

The headers are included as in the NICoreLib sources, for example:

```cpp
#include <base/timage.h>          // kipl
#include <averageimage.h>         // ImagingAlgorithms
#include <readerconfig.h>         // ReaderConfig

kipl::base::TImage<float, 2> img({512, 512});
```

`test_package/` is a complete, minimal example that links every component.

### Getting the package

**Locally:** create the package once in the local Conan cache; every project on the machine can
then require it:

```bash
pixi run create-package                     # or: conan create . --profile:all <profile> --build=missing
conan list "nicorelib/*"
```

**In CI (GitHub Actions), without a Conan server:** the consumer's workflow exports the recipe
into its Conan cache, and `--build=missing` builds NICoreLib there the first time; caching the Conan
home keeps the binaries for later runs.

```yaml
- uses: actions/checkout@v6
  with:
    repository: neutronimaging/NICoreLib
    path: NICoreLib
    ref: v4.6.3                              # tag, branch or commit
    fetch-depth: 0                           # tags are needed for the version
    token: ${{ secrets.NICORELIB_TOKEN }}    # if the repository is private
- uses: actions/cache@v5
  with:
    path: ${{ env.CONAN_HOME }}
    key: ${{ runner.os }}-conan-${{ hashFiles('conanfile.py') }}-nicorelib-v4.6.3
    restore-keys: ${{ runner.os }}-conan-
- run: conan export NICoreLib
- run: conan build . --profile:all <profile> --build=missing
```

With a Conan remote (e.g. Artifactory), NICoreLib's CI would instead upload the package
(`conan upload "nicorelib/*" -r <remote>`) and consumers would add the remote and install the
binaries without building.

## Unit tests

The unit tests come from imagingsuite and used Qt6::Test. All 31 test programs that the build includes use
GoogleTest (migrated one program at a time), and the build does not set up Qt. The test folders that imagingsuite
did not build either (`kipl/UnitTests/{tKIPLStrings, tSegmentationTest, tkiplFFT, tkiplmorpgeo, tkiplmorphalgorithms,
tkiplmorphologytest}`, `algorithms/UnitTests/tAdvancedFilters`) were converted and added; their sources were
updated where the kipl API had changed (`eConnectivity` is an `enum class`, `RepairHoles` takes a `std::vector`,
`Threshold_Otsu` takes a pointer and a size). Removed as redundant: `tKiplAdvFilters` (older copy of
`tAdvancedFilters`), the 2018 copy `tSegmentationTest/tst_kiplsegmentationtest.cpp`, and the placeholders
`tMorphology` and `tFillHole` (`QVERIFY(true)` only); the tests of `tkipliotest` that `tKIPL_IO` lacked are in
`tKIPL_IO` (suite `kiplIOTest`). `tAdvancedFilters` compiles `AdvancedFilters/nonlocalmeans.cpp` itself, because
that file is not part of the library. `modules/UnitTests/tModuleConfig` was the last one: it used `ReconConfig` from
imagingsuite's ReconFramework in three tests and now tests `ConfigBase` through its own `DummyConfig` only, so it is
built here. `tools/qtest2gtest.py <tst_file.cpp> [--write]` does the
mechanical first pass, including fixtures (a test class with members, helpers or a constructor becomes a
`TEST_F` fixture whose constructor runs before every test), the TestData path and `qDebug()`, and stops with a
message where a decision is needed (data-driven tests, non-empty `initTestCase`/`cleanupTestCase`, `QString`/`QDir`,
...).
Check each converted program twice against the Qt Test version: the whole program (`-o file.xml,junitxml` against
`--gtest_output=xml:file.xml`) and every test alone (Qt Test: `<program> <function>`; GoogleTest:
`--gtest_filter=<Suite.test>`), because ctest runs every `TEST()` in its own process. Rules for a migration:

* keep the test names (`Class::function` becomes `Class.function`), so that the Qt Test and GoogleTest
  results can be compared case by case (`-o file.xml,junitxml` against `--gtest_output=xml:file.xml`);
* `QCOMPARE` becomes `NICORE_COMPARE` (`testsupport/nicore_test.h`), which applies QCOMPARE's rules:
  fuzzy comparison for `float`/`double`, `strcmp` for C strings, `std::cmp_equal` for integers.
  Plain `ASSERT_EQ` would compare floating-point values exactly and C strings by pointer.
  `tTestSupport` checks the rule against 79 cases evaluated by QCOMPARE itself
  (`tools/qcompare_reference.py` regenerates the table);
* `QVERIFY(c)`/`QVERIFY2(c, msg)` become `ASSERT_TRUE(c) << msg`, `QVERIFY_THROWS_EXCEPTION(T, s)`
  becomes `ASSERT_THROW(s, T)` (argument order swapped), `QSKIP` becomes `GTEST_SKIP()`: ASSERT
  variants, because QTest also ends a test function at the first failure;
* test data: `nicore::test::dataPath()` (the `TestData` folder next to this repository) instead of
  `../../../../../../TestData` relative paths;
* `nicore_add_gtest(<target> <sources> LIBRARIES <libs>)` (`testsupport/CMakeLists.txt`) builds the
  program and registers every `TEST()` as its own ctest case;
* a QTest slot that never ran (private helper) stays an uncalled function, not a `DISABLED_` test:
  ctest counts discovered disabled tests as failed;
* `qDebug()` output becomes `std::cout`; `QDir`/`QFile` become `std::filesystem`/`std::ofstream`;
* ctest runs every `TEST()` in its own process, so a test no longer profits from what ran before it in
  the same program (`nicore_add_gtest(... ENVIRONMENT ...)` sets variables for one program's tests if needed);
* `QBENCHMARK { ... }` becomes `NICORE_TIMED("label") { ... }` (`nicore_test.h`): the block runs once and its
  wall time is printed as `[timing] Suite.test label: <ms> ms (wall, single run)`. Nothing is checked; a single
  run includes first-run effects (caches, thread-pool start-up), so the numbers only show gross changes. Code
  after the block that checks its result keeps working, because the block always runs;
* timing tests compare wall time with wall time: `TimerTests.test_BasicTiming` checks that kipl's Timer lies
  between two `steady_clock` intervals read just inside and just outside `Tic()`/`Toc()`. The Qt Test version
  compared it with the process CPU time (`std::clock`) within 5%, which failed on loaded machines and CI
  runners in both directions (spinning OpenBLAS threads; a paused process).

## Continuous integration

* `build-core.yml`: libraries and unit tests on Windows, Ubuntu and macOS (`pixi run build-core`,
  `pixi run run-ctest`), then `pixi run create-package` and `pixi run create-package-static`, which
  also build and run `test_package`. GoogleTest prints failures in the ctest output; on failure the
  ctest logs (`Testing/`) are archived.
* `build-python-bindings.yml`: python modules for Python 3.11, 3.12 and 3.13 on all three
  platforms (`pixi run build-python`, `pixi run pytest`); the modules are archived as artifacts.

Both use `prefix-dev/setup-pixi` with the locked environment and cache the Conan home.

## Notes

* OpenBLAS is built for a CPU baseline so that cached binaries run on any CI runner: x86_64 with
  `TARGET=HASWELL` (AVX2) and, on Linux, `DYNAMIC_ARCH`; macOS arm64 with `TARGET=VORTEX` (Apple M1,
  runs on all Apple Silicon; OpenBLAS 0.3.30 with `DYNAMIC_ARCH` does not link with Apple clang 21).
* CMake: pixi uses 4.5.1. An earlier FFTW 3.3.10 build failure with CMake 4.5 did not reproduce (2026-12-12), so
  the `<4.5` limit was lifted.
* Licence: GNU General Public License v3.0 ([LICENSE](LICENSE)), as for
  [imagingsuite](https://github.com/neutronimaging/imagingsuite), where the code comes from.
* AI use: the build, CI and packaging files and the documentation were written with AI assistance;
  see [AI-declaration.md](AI-declaration.md).
