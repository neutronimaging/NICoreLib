# AI declaration

This file declares how generative AI was used in NICoreLib. It is part of the repository and must be updated with
every change made with AI assistance (section 6).

| | |
|---|---|
| Project | NICoreLib — neutron imaging core libraries (kipl, imaging algorithms, module and reader configuration) with python bindings |
| Repository | <https://github.com/neutronimaging/NICoreLib> |
| Responsible maintainer | Anders Kaestner, PSI – Laboratory for Neutron Scattering and Imaging |
| AI system | Claude (Anthropic), used through Claude Code; model identifier `claude-opus-5-5` (from the commit trailers; the serving model can differ from the configured one) |
| Period | November 2026 – (ongoing) |
| Last updated | 2026-12-12 |

## 1. Summary

The **library source code is human-written.** kipl, ImagingAlgorithms, AdvancedFilters, ImagingQAAlgorithms,
ModuleConfig, ReaderConfig and the pybind11 bindings come from `imagingsuite/core`, developed by the imagingsuite
authors over many years (the history before November 2026, about 1200 commits, contains no commits with an AI co-author trailer).

The **AI wrote the build and packaging infrastructure** that lets this repository build on its own: the root CMake and
Conan files, the Conan profiles, the GitHub Actions workflows, the pixi environment and tasks, the Conan packaging with
its consumer test, the python smoke tests, and the documentation (README, this file). It also made **one fix in the
library code** (out-of-bounds reads in `TMedianFilter`, section 2).

Every AI-assisted commit carries a `Co-Authored-By: Claude …` trailer:

```bash
git log --grep="Co-Authored-By: Claude" --oneline
```

## 2. Division of work

| activity | human (maintainer) | AI (Claude) |
|---|---|---|
| Library code (`kipl/`, `algorithms/`, `modules/`) | written in imagingsuite; unchanged except for the fix below | `kipl/kipl/include/filters/core/medianfilter.hpp`: edge-window bounds in `TMedianFilter::ExtractNeighborhood` (beac75c) |
| Build system | requirements (stand-alone build, imagingsuite style, Conan, shared libraries) | root `CMakeLists.txt`, `conanfile.py`, `profiles/*` (the sub-project `CMakeLists.txt` files come from imagingsuite) |
| CI | asked for the fixes; pushed some fixes directly (OpenBLAS/MSVC); approved every commit and push | `.github/workflows/*.yml`: runners, action versions, OpenBLAS CPU baseline, failed-test logs, pixi-based steps, package step |
| Developer environment | asked for pixi, Conan ≥ 2.33, CI compiler kept, newest Apple clang locally | `pixi.toml`, `pixi.lock`, `profiles/macos_arm_local_release` |
| Conan package | asked for the libraries to be usable by other projects, versions derived automatically | `package()`, `package_info()` with one component per library, `set_version()` from git tags, `test_package/` |
| Tests | asked for the migration strategy (Qt Test → GoogleTest) and a pilot | `python/tests/test_bindings.py`, `test_package/`; `testsupport/` (`nicore_test.h`, `tTestSupport`), `tools/qcompare_reference.py`, the GoogleTest version of `kipl/UnitTests/tLogging`; the other C++ unit tests (`*/UnitTests`) come from imagingsuite |
| Documentation | review | `README.md`, `AI-declaration.md` |
| Decisions (what to change, commit, push, release) | yes | no |

## 3. Verification status

| item | verified where | result |
|---|---|---|
| Core libraries + C++ unit tests | GitHub Actions: windows-2022 (MSVC 2022), ubuntu-22.04 (GCC 11), macos-15 (Apple clang 17), commit 47fa846 | build OK, ctest 24/24 on each |
| Conan package + `test_package` | same CI run; locally on macOS arm64 (Apple clang 21) | packages contain the 6 libraries and headers; `test_package` links all components and runs |
| Static package (`shared=False`, static dependencies) + `test_package` | GitHub Actions run 46280326631 (windows-2022, ubuntu-22.04, macos-15), commit 3ea57c2; locally macOS arm64 | 6 `.a` files; `test_package` links and runs on all three platforms (Windows: `*_LIBRARY` export macros for static builds); consumed by ibexrec CI (run 46280332102) on Linux, Windows and macOS |
| Consumer build with `conan export` + `--build=missing` | locally on macOS arm64 | nicorelib built from the exported recipe; consumer runs |
| Python bindings (Python 3.11, 3.12, 3.13) | GitHub Actions on all three platforms, commit 47fa846; locally macOS arm64 | build OK, pytest 5/5 per job; Windows logs show each job built against its own pixi Python (cp311/cp313 checked) |
| `TMedianFilter` fix | locally macOS arm64 with AddressSanitizer; CI (tkiplfilters) | heap-buffer-overflow reported before the fix, none after; tkiplfilters passes on all three platforms |
| Version from git tags | locally (dev version, tagged copy, copy without git); CI | `4.5.2-dev.N+g<sha>`, `4.6.0` on a tag, CMake fallback without git; plain version ranges skip dev versions |
| GoogleTest pilot (`tLogging`, `NICORE_COMPARE`) | macOS arm64 locally (Apple clang 21, Qt 6.10.3); CI to be confirmed | `tLogging`: same 5 test names and results as the Qt Test version (JUnit XML compared); a deliberately wrong expected string in a scratch copy is reported as a failure; `NICORE_COMPARE` gives QCOMPARE's result in all 79 floating-point reference cases (table produced by running QCOMPARE); ctest 31/31 (24 programs − tLogging + 5 tLogging cases + 3 tTestSupport cases) |
| Qt removed from the build (no built test uses Qt Test) | macOS arm64 locally: clean configure in a fresh build folder without `QTPATH`; CI to be confirmed | build-core, ctest and the Conan package work without Qt; `modules/ReaderGUI` (Qt Widgets/Charts, QtAddons) stays built in imagingsuite (maintainer's decision); the unbuilt Qt Test folders are unchanged. fresh build folder, `QTPATH` unset: build-core OK, no Qt in the configure log, ctest 177/177 (2 skipped), test binaries link no Qt (`otool -L`), `pixi run create-package` with `test_package` OK |
| GoogleTest migration, batch 6 (`tkiplbasetest`, `tImagingAlgorithms`, `tKiplMath`): all 24 built test programs on GoogleTest | macOS arm64 locally (Apple clang 21); CI to be confirmed | converted by `tools/qtest2gtest.py` and reviewed; same test names and results as the Qt Test versions, whole programs (JUnit XML) and every test alone (61 vs 61; 59 pass, the same 2 skip: `PiercingPoint_Processing` not implemented, `piercingPointExperiment` time consuming); converter regression against batches 3 and 5 unchanged (only the hand-added `<list>` include differs); ctest 184/184 with 2 reported as skipped. Then 7 tests removed from tImagingAlgorithms (`PixelInfo`, `MorphSpotClean_*`; plus the never-run helper `MorphSpotClean_ListAlgorithm`) because they are identical to those in tSpotCleaners (bodies compared after removing comments and whitespace; both fixtures load the same `2D/tiff/spots/balls.tif`, the only fixture data these tests use): tImagingAlgorithms 15 pass + 2 skip, ctest 177/177 |
| GoogleTest migration, batch 5 (`tKIPL_IO`, `tImagingQAAlgorithms`, `tReaderConfig`, `tSpotCleaners`), converter with fixture support | macOS arm64 locally (Apple clang 21); CI to be confirmed | all four converted by `tools/qtest2gtest.py` and reviewed; same test names and results as the Qt Test versions, whole programs (JUnit XML) and every test alone (30 vs 30, all pass); converter regression: re-converting the Qt originals of tAlgorithms, tSubImage, tKIPLbaseTImage gives the committed files (blank lines aside), tKIPLMathFunctions differs only by a hand-added comment; ctest 126/126 |
| GoogleTest migration, batch 4 (`tKIPLHistogram`, `tkiplfilters`, `tThreadPool`, `tKIPLbaseTImage`, `tSubImage`), `NICORE_TIMED` instead of `QBENCHMARK` | macOS arm64 locally (Apple clang 21); CI to be confirmed | same test names and results as the Qt Test versions, whole programs (JUnit XML) and every test alone (31 vs 31, all pass); first use of `nicore::test::dataPath()` (tkiplfilters reads TestData); `NICORE_TIMED` runs its block once (tTestSupport `NicoreTimed.*`); printed single-run times are close to the former QBENCHMARK results (e.g. Histogram 3.7 vs 3.8 ms, HistogramOpt 7.6 vs 8.0 ms, median single 809 vs 781 ms, parallel 55 vs 52 ms) except where start-up dominates (DummyProcessor with all threads: 8.5 ms single run vs 0.09 ms per QBENCHMARK iteration); ctest 100/100 |
| `TimerTests.test_BasicTiming` revised (wall time bracketed by `steady_clock` instead of CPU time within 5%), new `TimerTests.test_TimeUnits` | macOS arm64 locally, also with all cores busy (see change log); CI to be confirmed | PR #5 macOS CI failed the old check with CPU 561 ms vs wall 653 ms (run 46685532966), after Linux/macOS had failed it the other way in PR #4; the revised test passes repeatedly with and without load, `OPENBLAS_NUM_THREADS=1` removed. Changes what the test checks (maintainer's decision, requested) |
| GoogleTest migration, batch 3 (`tAlgorithms`, `tDirAnalysis`, `tKIPLMathFunctions`) | macOS arm64 locally (Apple clang 21); CI to be confirmed | same test names and results as the Qt Test versions, both as whole programs (JUnit XML) and with every test run alone (29 Qt functions vs 29 gtest cases, all pass); `tDirAnalysis.testDirAnalyzer` checks `DirAnalyzer::GetDirList` against a `std::filesystem` listing plus `.`/`..` instead of `QDir::entryList` (QDir::System entries not covered); ctest 71/71 |
| GoogleTest migration, batch 2 (`tFillHole`, `tNoiseImage`, `tSTLVectorOperations`, `tLinFit`, `tImageOperators`, `tKIPLTimers`, `tedgefunction`, `tIndex2Coord`) | macOS arm64 locally (Apple clang 21); GitHub Actions run 46668580775 (b5bcdac): Windows green, Linux and macOS failed `TimerTests.test_BasicTiming`; fix: CI to be confirmed | each program: same test names and results as its Qt Test version (JUnit XML compared, recorded before the conversion). `TimerTests.test_BasicTiming` fails when it runs alone in a fresh process (CPU 4.8 s vs wall 0.38 s locally; CI: 979 vs 714 ms macOS, 517 vs 414 ms Linux) and passes after `test_case1` in the same process: OpenBLAS worker threads spin after start-up. Correction: the earlier statement that the Qt Test version fails the same way was based on running only `test_BasicTiming` in it, i.e. the same isolated situation. With `OPENBLAS_NUM_THREADS=1` set for tKIPLTimers in CMake: plain ctest 45/45 locally |
| GoogleTest migration of the test folders imagingsuite did not build (`tKIPLStrings`, `tSegmentationTest`, `tkiplFFT`, `tkiplmorpgeo`, `tkiplmorphalgorithms`, `tkiplmorphologytest`, `tAdvancedFilters`; `tkipliotest` merged into `tKIPL_IO`); redundant tests removed | macOS arm64 locally (Apple clang 21, Qt 6.10.3 for the baselines); CI to be confirmed | Qt Test baselines built against the same libkipl (scratch build with moc + clang++, after the same API updates): every test alone and every whole program, compared with the GoogleTest version alone and whole: identical results for all 72 tests that exist in both, except `kiplSegmentationTest.testThreshold`, which fails in Qt Test (it expects `>`/`<=`, kipl's `Threshold` implements `>=`/`<`, as the 2018 version of the test checked) and was changed to the implemented behaviour (maintainer to confirm). Redundancy: test bodies compared with all built tests (normalised text similarity, then by hand): `tKiplAdvFilters` identical to `tAdvancedFilters` (5 of 6 tests), `tst_kiplsegmentationtest.cpp` an older copy, `tMorphology`, `tFillHole`, `testCroppedFITSreading`, `testTIFFAdvancedMultiFrame` and 3 tests of `tKIPL_IO` without checks. ctest 245/245 (14 skipped, each with the reason of its Qt Test version) |
| No HDF5 dependency (direct requirement removed, armadillo `use_hdf5=False`) | macOS arm64 locally (Apple clang 21); CI to be confirmed | no source includes an HDF5 header; the NeXus code needs `HAVE_NEXUS`, which no build defines; `ImageReader::ReadHDF` throws "not implemented". After the change: resolved graph without hdf5 (`conan graph info`), `libkipl` links no HDF5 (`otool -L`), ctest 177/177 (2 skipped), pytest 5/5, `create-package` and `create-package-static` with `test_package` OK |
| CMake 4.5.1, VS 2026 profile and `windows-2025` CI, Conan cache per workflow and runner image | macOS arm64 locally (Apple clang 21, CMake 4.5.1 from `pixi.lock`, empty Conan home); Windows: dependency graphs only (`conan graph info`); CI to be confirmed | all 11 dependencies built from source (FFTW 3.3.10 shared and static, with the CMake on PATH and, separately, with Conan's `cmake/4.5.1` injected by a profile); ctest 245 tests, none failed, 14 skipped; pytest 5/5; shared and static packages with `test_package` OK. With `windows_msvc_18_release` the core, static and python graphs resolve to `cmake/4.5.1` for every package and OpenBLAS `target=HASWELL` |
| Conan compatibility plugin: MSVC 195 → 194/193 (`conan-config/`) | `conan graph info` with `windows_msvc_18_release` on macOS arm64 (fresh Conan homes, Conan 2.34); CI to be confirmed | without the plugin 10 dependencies are `Missing` (built from source), with it 8 are downloaded from ConanCenter (MSVC 194 binaries); openblas and armadillo stay `Missing` because NICoreLib sets OpenBLAS `target=HASWELL` and armadillo `use_hdf5=False`. imagingsuite's graph: all 11 downloaded. Linking VS 2022 binaries into the VS 2026 build and the tests on Windows: CI to be confirmed |
| pixi tasks `build`, `test`, `test-core`, `test-python` | macOS arm64 only | OK; on Linux and Windows only the CI tasks (`build-core`, `build-python`, `run-ctest`, `pytest`, `create-package`) have run |

**Not verified:** a release build from a pushed tag in CI; uploading to a Conan remote; the python artifacts in a
python.org (non-conda) Python; `conan editable` use; macOS x86_64 and Linux arm64.

## 4. Third-party code and provenance

* No code from other projects was copied into this repository by the AI. `LICENSE` is the GPL-3.0 text from
  imagingsuite (identical file), as the library code comes from there.
* Dependencies are used as Conan packages from ConanCenter (armadillo, OpenBLAS, FFTW, libtiff, cfitsio,
  libxml2, zlib, nlohmann_json, pybind11, dirent, sse2neon) and conda-forge/PyPI packages through pixi; they are not
  part of the repository.
* The Conan recipe structure follows the Conan 2 documentation; the sse2neon forwarding header follows the KIPL recipe
  in ibexrec (same maintainer, also AI-generated).

## 5. Known limitations of the AI contribution

* The AI could only observe macOS arm64 directly; Linux and Windows results come from GitHub Actions logs.
* Local macOS builds use OpenBLAS `TARGET=VORTEX` without `DYNAMIC_ARCH` (Apple clang 21), a workaround for an
  upstream issue that should be revisited. The former CMake < 4.5 pin (an FFTW build failure seen on 2026-11-29)
  was removed on 2026-12-12: the failure did not reproduce with CMake 4.5.1 (conda-forge or Conan) on macOS arm64.
* The VS 2026 profile (`windows_msvc_18_release`) and the `windows-2025` runners are verified only by CI; the AI
  cannot build on Windows.
* `conan-config/extensions/plugins/compatibility/compatibility.py` is a modified copy of Conan's default plugin
  (2.33/2.34); because it replaces the default, it must be compared with Conan's after Conan updates.

## 6. Maintenance rules

1. Every AI-assisted change gets a change-log row below (requested / produced / verified where) and a
   `Co-Authored-By` trailer in the commit.
2. If the verification of an item changes, update section 3. Never strengthen a statement there without a run that
   shows it; give the platform and commit.
3. Library code changes by the AI are listed separately in section 2.

## 7. Change log

| date | commit(s) | requested | produced | verified |
|---|---|---|---|---|
| 2026-11-27 | c4247c0, e3896d2 | stand-alone build of the imagingsuite core libraries, CI | root `CMakeLists.txt`, `conanfile.py`, profiles; workflows for the core library and python bindings; `python/tests/test_bindings.py` | macOS arm64 locally |
| 2026-11-28 | 321cd6a, d3158c3 | fix failed macOS build; Node.js 20 deprecation | macos-14 → macos-15 with an Apple clang 17 profile; upload-artifact/setup-python v6 | CI |
| 2026-11-28 | df3eb5b | logs for failed tests (tkiplfilters on Windows) | rerun of failed tests with a Qt text log, archived | CI |
| 2026-11-28 | 3dc0d0e, 3f95331, 6b279d6 | SIGILL in OpenBLAS on CI runners; MSVC build errors | OpenBLAS `dynamic_arch` (not on Windows), `TARGET=HASWELL` on x86_64 | CI, all platforms |
| 2026-11-29 | beac75c | cause of the intermittent tkiplfilters failure | `TMedianFilter` edge bounds fix | ASan on macOS arm64; CI |
| 2026-11-29 | b536cc6 | pixi for local builds; Conan ≥ 2.33; newest Apple clang locally | `pixi.toml`, `pixi.lock`, `profiles/macos_arm_local_release` | macOS arm64: ctest 24/24, pytest 5/5 |
| 2026-11-29 | 13dc7ab, e89c67b | use pixi in CI (python bindings) | pixi-based python workflow; Python path via `$ENV{}` (Windows) | CI, 9 python jobs |
| 2026-11-29 | 04482ce | use pixi in CI (core library) | `build-core` and `run-ctest` tasks; pixi-based core workflow | CI, all platforms |
| 2026-11-29 | 47fa846 | make the libraries usable by other projects through Conan; automatic versions | `package()`, `package_info()`, options, `set_version()` from git tags, `test_package/`, package step in CI, sse2neon from Conan | CI, all platforms; macOS arm64 locally |
| 2026-11-29 | 4a6eb31 | README with build instructions and use by other projects | `README.md` | commands and consumer example checked on macOS arm64 |
| 2026-11-29 | ae7854a | AI declaration | `AI-declaration.md`, link in README | — |
| 2026-11-29 | c3b71ac | LICENSE file | `LICENSE` (GPL-3.0, copied from imagingsuite), licence in `conanfile.py` and in the package (`licenses/`), README | `conan create` on macOS arm64 |
| 2026-11-29 | 3ea57c2 | static libraries for ibexrec (self-contained Python module and wheels) | option `shared` (BUILD_SHARED_LIBS; dependencies follow it), Windows export macros for static builds, OpenMP runtime instead of OpenMP flags for consumers, OpenBLAS VORTEX on macOS arm64 in the recipe, `create-package-static` task and CI step | macOS arm64: static and shared `conan create` with `test_package`, `pixi run test` 24/24 + 5/5 |
| 2026-11-29 | ec8be35 | run CI on the static-package branch, open PR | §3 row for the static package updated with the CI result | CI run 46280326631 (core, all platforms, shared + static `test_package`), run 46280329333 (9 python jobs) |
| 2026-11-29 | 8b177e4 | strategy for replacing Qt Test by GoogleTest; pilot on one test program | gtest as Conan `test_requires` (with_tests); `testsupport/` with `NICORE_COMPARE` (QCOMPARE rules), `dataPath()`, `nicore_add_gtest()` (one ctest case per test); QCOMPARE reference table and `tools/qcompare_reference.py`; `tLogging` converted; README section on the migration rules | macOS arm64: build, ctest 31/31, test-list comparison with the Qt Test version, mutation check |
| 2026-12-01 | 105b5e6 | resolve the conflicts of the pilot PR with master (after the static-package PR) | merge of master into `gtest-pilot`: README, conanfile options and AI-declaration combined | macOS arm64: rebuild, ctest |
| 2026-12-01 | b5bcdac | migrate the next test programs to GoogleTest | 8 kipl test programs converted (fixture for tImageOperators, never-run timer helper kept uncalled, `qDebug` → `std::cout`); README list and rules | macOS arm64: baseline comparison per program, ctest 45/45 (`OPENBLAS_NUM_THREADS=1`) |
| 2026-12-01 | 2652796 | 2 failed CI checks on PR #4 (Linux, macOS: `TimerTests.test_BasicTiming`) | cause: ctest runs each GoogleTest case in its own process, so OpenBLAS's start-up thread spinning lands in the CPU-time measurement; `nicore_add_gtest(... ENVIRONMENT ...)`, `OPENBLAS_NUM_THREADS=1` for tKIPLTimers; README and §3 corrected (wrong earlier explanation) | macOS arm64: isolated vs whole-program runs (fails 3/3 vs passes 3/3), plain ctest 45/45 |
| 2026-12-01 | 0c8ee23 | migrate the next test programs to GoogleTest | `tools/qtest2gtest.py` (first-pass converter, stops where a decision is needed); `tAlgorithms` and `tKIPLMathFunctions` converted with it, `tDirAnalysis` by hand (`std::filesystem` instead of QDir/QFile/QStringList); README: converter, two-way comparison | macOS arm64: whole-program and per-test comparison with the Qt Test versions, ctest 71/71 |
| 2026-12-01 | 934c598 | revise `TimerTests.test_BasicTiming` so that system load cannot fail it | wall-clock bracket `inner <= Timer <= outer` with a 50 ms sleep, CPU time printed only; `test_TimeUnits` (all `elapsedTime` units agree); `OPENBLAS_NUM_THREADS=1` removed from tKIPLTimers; README rule | macOS arm64 (18 cores): ctest 72/72; test_BasicTiming + test_TimeUnits 20/20 idle and 20/20 with 36 busy processes; without OPENBLAS_NUM_THREADS the CPU time printed was 686 ms for a 53 ms interval and the test still passed |
| 2026-12-01 | 66889f3 | Windows job of PR #5 failed downloading Qt (mirror connection error); enable caching | `build-core.yml`: `install-qt-action` with `cache: true`; README | CI to be confirmed (the first run fills the cache) |
| 2026-12-01 | f80d456 | migrate the next test programs to GoogleTest; benchmarks as plain `std::chrono` timing | `NICORE_TIMED` in `nicore_test.h` (+ tests), 5 kipl programs converted (`tKIPLbaseTImage`, `tSubImage` with `tools/qtest2gtest.py`, the others by hand), converter turns `QBENCHMARK` into `NICORE_TIMED`; README rules | macOS arm64: whole-program and per-test comparison, ctest 100/100 |
| 2026-12-01 | 5d1ac73 | migrate the next test programs to GoogleTest | `tools/qtest2gtest.py`: fixtures (members, helpers, constructor → `TEST_F`), `init`/`cleanup` → `SetUp`/`TearDown`, TestData path → `dataPath()`, `qDebug` → `std::cout`, Qt names in comments ignored; 4 programs converted with it; tImagingQAAlgorithms includes `<list>` (missing in `contrastsampleanalysis.h`, was provided by the Qt headers); README | macOS arm64: whole-program and per-test comparison, converter regression, ctest 126/126 |
| 2026-12-01 | b1f90ce | migrate the next (last) test programs to GoogleTest | converter: empty `initTestCase`/`cleanupTestCase` dropped, braces of inline member functions kept, `qAbs`/`qMin`/`qMax` → `std::`, Qt lowercase functions detected; tkiplbasetest, tImagingAlgorithms, tKiplMath converted; README lists the unbuilt Qt Test folders; requested: duplicated PixelInfo/MorphSpotClean tests removed from tImagingAlgorithms (kept in tSpotCleaners) | macOS arm64: whole-program and per-test comparison, converter regression, ctest 184/184 (2 skipped); after removing the duplicates ctest 177/177 (2 skipped) |
| 2026-12-01 | 62300c9 | keep ReaderGUI in imagingsuite, remove the test-only Qt setup | `build-core.yml`: Install Qt, QTPATH and the Qt-log rerun steps removed; `CMakeLists.txt`: QTPATH prefix path and message removed; `conanfile.py`: Qt library copy removed; pixi and README comments | macOS arm64: fresh build folder, `QTPATH` unset: build-core OK, no Qt in the configure log, ctest 177/177 (2 skipped), test binaries link no Qt (`otool -L`), `pixi run create-package` with `test_package` OK |
| 2026-12-03 | dd90ffc | remove HDF5 from NICoreLib (unused; OpenBLAS does not need it) | `conanfile.py`: no `hdf5` requirement, `hdf5::hdf5` removed from kipl's component, armadillo `use_hdf5=False`; `CMakeLists.txt`, `kipl/kipl/CMakeLists.txt`: no `find_package(HDF5)` / `HDF5::HDF5`; README | macOS arm64: graph, link check, ctest, pytest, shared and static packages |
| 2026-12-03 | 28c4857 | check which unbuilt Qt tests are redundant; delete them and convert the rest | removed `tKiplAdvFilters`, `tMorphology`, `tFillHole`, `tSegmentationTest/tst_kiplsegmentationtest.cpp`; 7 programs converted (`tools/qtest2gtest.py` + hand edits: TestData paths, kipl API updates, Rosin skipped as unimplemented, Otsu test checks the threshold lies between the peaks); tkipliotest's 7 remaining tests moved into `tKIPL_IO`, its empty tests removed; `gradientguidedthreshold.hpp`: `kipl::base::conn8` → `eConnectivity::conn8` (did not compile); `tAdvancedFilters` compiles `nonlocalmeans.cpp`; README | macOS arm64: Qt Test baselines and GoogleTest compared per test and per program, ctest 245/245 (14 skipped) |
| 2026-12-12 | 4845249 | remove ReaderGUI from NICoreLib so `modules/` matches imagingsuite's `core/modules` (ReaderGUI moved to imagingsuite's `GUI/qt/ReaderGUI` in neutronimaging/imagingsuite#858; it belongs to the Qt GUI layer) | `modules/ReaderGUI` removed (18 files, never built here); `CMakeLists.txt` comment and README updated; `modules/builder.sh` (obsolete Qt 5.6 qmake script) left unchanged, identical to imagingsuite's copy | macOS arm64 locally (Apple clang 21): `pixi run test` — ctest 245 tests, none failed, 14 skipped (corrected 2026-12-12: the PR description and the first version of this row said 3; only the last three skipped tests had been read from the log), pytest 5/5; `pixi run create-package` with `test_package` OK, no ReaderGUI file in the package; `modules/` has the same folders as imagingsuite `core/modules` (differences only in the library `CMakeLists.txt` files and the GoogleTest `tReaderConfig`); CI to be confirmed |
| 2026-12-12 | (this commit) | make the NICoreLib build match imagingsuite's (neutronimaging/imagingsuite#857, #859) for friction-free use there; take over imagingsuite's FFTW/CMake solution | `profiles/windows_msvc_18_release` (copy of imagingsuite's: msvc 195, `!cmake/*: cmake/[>=4.2 <5]`); CI Windows on `windows-2025` with it (both workflows); `pixi.toml`: CMake `<4.5` pin lifted to `<5`, `pixi.lock` updated to CMake 4.5.1; Conan cache: `actions/cache/restore` + `save`, keys `conan-core-…` / `conan-python-…` per runner image (the shared key let the python jobs' cache stay incomplete for the core jobs, which rebuilt gtest, OpenBLAS and armadillo every run), saved only after the dependency-building steps succeeded, after `conan cache clean`; README; corrected the skipped-test count in the 4845249 row | see section 3: macOS arm64 locally from source with CMake 4.5.1; Windows only `conan graph info`; CI to be confirmed |
| 2026-12-12 | (this commit) | let VS 2026 builds use ConanCenter's VS 2022 binaries (ConanCenter has only MSVC 194; Conan's default plugin falls back only 194 → 193) | `conan-config/extensions/plugins/compatibility/compatibility.py` (Conan's default plugin with 195 → 194, 193; identical file in imagingsuite), pixi task `conan-config`, workflow step *Install Conan configuration* after the cache restore in both workflows, plugin in the cache key; README | see section 3: graph resolution only; Windows build and tests: CI to be confirmed |
