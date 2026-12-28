import os
import re

from conan import ConanFile
from conan.tools.cmake import CMakeToolchain, CMake, cmake_layout, CMakeDeps
from conan.tools.env import VirtualRunEnv
from conan.tools.files import copy, load, save
from conan.tools.scm import Git


class NICoreLibRecipe(ConanFile):
    """NICoreLib: kipl and the imaging algorithm / module libraries.

    Two uses:
      * developer and CI builds in this checkout (`conan build .`, pixi tasks): with_tests and
        with_python switch on the GoogleTest unit tests and the pybind11 modules,
      * a Conan package for other projects (`conan create .`): libraries and headers only, one
        component per library (nicorelib::kipl, nicorelib::ImagingAlgorithms, ...).
    """
    name = "nicorelib"
    description = "Neutron imaging core libraries (kipl, imaging algorithms, module and reader configuration)"
    url = "https://github.com/neutronimaging/NICoreLib"
    license = "GPL-3.0-only"   # LICENSE, as imagingsuite, where the code comes from
    package_type = "library"          # shared or static: option shared (BUILD_SHARED_LIBS)
    settings = "os", "compiler", "build_type", "arch"
    options = {
        "shared": [True, False],        # shared libraries (default); static for self-contained consumers
        "fPIC": [True, False],
        "with_tests": [True, False],    # GoogleTest unit tests (gtest from Conan)
        "with_python": [True, False],   # pybind11 python modules
    }
    default_options = {
        "shared": True,
        "fPIC": True,
        "with_tests": False,
        "with_python": False,
    }
    exports_sources = "LICENSE", "CMakeLists.txt", "kipl/*", "algorithms/*", "modules/*"

    # Libraries and where their public headers live in the source tree. The package keeps the
    # source layout below include/<library>/, because headers include each other with relative
    # paths (e.g. "../../include/kipl_global.h", "../src/stdafx.h").
    _libraries = {
        "kipl":                {"src": "kipl/kipl",                     "headers": ["include/*"],        "includedir": "include"},
        "ModuleConfig":        {"src": "modules/ModuleConfig",          "headers": ["include/*", "src/stdafx.h"], "includedir": "include"},
        "ImagingAlgorithms":   {"src": "algorithms/ImagingAlgorithms",  "headers": ["include/*"],        "includedir": "include"},
        "AdvancedFilters":     {"src": "algorithms/AdvancedFilters",    "headers": ["*.h", "*.hpp"],     "includedir": ""},
        "ImagingQAAlgorithms": {"src": "algorithms/ImagingQAAlgorithms", "headers": ["*.h"],             "includedir": ""},
        "ReaderConfig":        {"src": "modules/ReaderConfig",          "headers": ["*.h"],              "includedir": ""},
    }

    def set_version(self):
        """Package version from the git tags (a release is a tag vX.Y[.Z]):
          * on a tag:                    v4.5.1           -> 4.5.1
          * N commits after the tag:     v4.5.1-65-gabc12 -> 4.5.2-dev.65+gabc12 (pre-release of the
            next patch version: above 4.5.1, below 4.5.2; version ranges skip it unless
            pre-releases are enabled),
          * no git or no tag (source copy): project(NICoreLib VERSION ...) in CMakeLists.txt.
        `conan create . --version x.y.z` overrides all of this."""
        if self.version:
            return
        try:
            describe = Git(self, folder=self.recipe_folder).run("describe --tags --long --match v[0-9]*")
        except Exception:
            describe = ""
        m = re.fullmatch(r"v(\d+)\.(\d+)(?:\.(\d+))?-(\d+)-g([0-9a-f]+)", describe.strip())
        if m:
            major, minor, patch, distance, commit = m.groups()
            patch = int(patch or 0)
            if int(distance) == 0:
                self.version = f"{major}.{minor}.{patch}"
            else:
                self.version = f"{major}.{minor}.{patch + 1}-dev.{distance}+g{commit}"
            return
        cmakelists = os.path.join(self.recipe_folder, "CMakeLists.txt")
        if not os.path.isfile(cmakelists):
            # The recipe alone, without its sources (e.g. a Conan server reading the metadata of an
            # uploaded recipe, as Cloudsmith does): the version comes from the package reference.
            return
        self.output.warning(f"No git version tag found ('{describe.strip()}'), using CMakeLists.txt")
        text = load(self, cmakelists)
        self.version = re.search(r"project\(NICoreLib VERSION ([0-9.]+)", text).group(1)

    def config_options(self):
        if self.settings.os == "Windows":
            del self.options.fPIC

    def configure(self):
        if self.options.shared:
            self.options.rm_safe("fPIC")
        # The dependencies follow the shared option: shared NICoreLib with shared dependencies
        # (copied next to the libraries in developer builds, generate()); a static NICoreLib with
        # static dependencies, so that a consumer links one self-contained binary.
        self.options["*"].shared = bool(self.options.shared)
        # Without DYNAMIC_ARCH OpenBLAS is tuned to the CPU of the machine that built it; a
        # cached package then crashes with SIGILL on CI runners with an older CPU.
        # Not on Windows: with DYNAMIC_ARCH OpenBLAS uses variable-length arrays
        # (driver/level3/syrk_kernel.c), which MSVC does not compile.
        # macOS arm64: OpenBLAS 0.3.30 with DYNAMIC_ARCH does not link with Apple clang 21 (undefined
        # sgemm_direct_sme1_* in the ARMV9SME kernels); VORTEX (Apple M1) runs on all Apple Silicon.
        if self.settings.os == "Macos" and self.settings.arch == "armv8":
            self.options["openblas"].dynamic_arch = False
            self.options["openblas"].target = "VORTEX"
        elif self.settings.os != "Windows":
            self.options["openblas"].dynamic_arch = True
        # OpenBLAS compiles its non-kernel code (LAPACK, drivers) for TARGET, which defaults to
        # the CPU of the build machine even with DYNAMIC_ARCH. Pin it to an AVX2 baseline so a
        # package built on a newer CPU (e.g. AVX-512) runs on any x86_64 runner (SIGILL otherwise).
        if self.settings.arch == "x86_64":
            self.options["openblas"].target = "HASWELL"
        # No HDF5: NICoreLib does not use it (the NeXus reader needs HAVE_NEXUS, which no build defines;
        # ImageReader::ReadHDF throws "not implemented"). Armadillo would otherwise require HDF5 for its
        # HDF5 matrix I/O, which NICoreLib does not call.
        self.options["armadillo"].use_hdf5 = False

    def requirements(self):
        self.requires("zlib/[1.3.1]")
        self.requires("openblas/[>=0.3.30 <4]")
        self.requires("libxml2/[2.15.0]")
        self.requires("armadillo/[12.6.4]")
        self.requires("libtiff/[4.7.1]")
        self.requires("fftw/[3.3.10]")
        self.requires("cfitsio/[4.6.3]")
        self.requires("nlohmann_json/[3.12.0]")
        if self.options.with_python:
            self.requires("pybind11/3.0.1")
        if self.settings.os == "Windows":
            self.requires("dirent/1.24") # Header files only
        if str(self.settings.arch).startswith("armv8"):
            # kipl's public headers include <sse2neon/sse2neon.h> on arm64 (SSE intrinsics)
            self.requires("sse2neon/1.9.1", transitive_headers=True)

    def build_requirements(self): # Only used if conanbuild.bat environment is used, such as by "conan build ."
        self.tool_requires("ninja/[1.13.1]")
        self.tool_requires("cmake/[4.1.2]")
        if self.options.with_tests:
            # GoogleTest unit tests (testsupport/); not passed on to consumers of the package
            self.test_requires("gtest/1.17.0")

    def layout(self):
        cmake_layout(
            self,
            build_folder="../build-NICoreLib",
            )
        # `conan editable add`: where another project finds the headers and libraries in this checkout and its
        # build folder (package_info() describes the package, which is laid out differently).
        config_folder = self.cpp.build.bindir      # "Release" with a multi-config layout, otherwise "."
        lib_folder = os.path.normpath(os.path.join("lib", config_folder))
        bin_folder = os.path.normpath(os.path.join("bin", config_folder))
        for name, lib in self._libraries.items():
            self.cpp.source.components[name].includedirs = [os.path.join(lib["src"], lib["includedir"]).rstrip("/\\")]
            self.cpp.build.components[name].libdirs = [lib_folder]
            self.cpp.build.components[name].bindirs = [bin_folder]
        # <sse2neon/sse2neon.h> is placed in the lib folder (generate())
        self.cpp.build.components["kipl"].includedirs = [lib_folder]
        # Projects that copy the shared libraries next to their programs take them from here
        self.cpp.build.libdirs = [lib_folder]
        self.cpp.build.bindirs = [bin_folder]

    def generate(self):
        deps = CMakeDeps(self)
        deps.generate()
        tc = CMakeToolchain(self, generator="Ninja") #default is None
        tc.cache_variables["BUILD_TESTS"] = bool(self.options.with_tests)
        tc.cache_variables["BUILD_PYTHON"] = bool(self.options.with_python)
        tc.generate()
        ms = VirtualRunEnv(self)
        ms.generate()

        bin_folder = os.path.abspath(os.path.join(self.build_folder, self.cpp.build.bindir))
        self.lib_folder = os.path.abspath(os.path.join(self.build_folder, self.cpp.build.components["kipl"].libdirs[0]))
        # Copy dynamic libraries from conan
        for dep in self.dependencies.values():
            if len(dep.cpp_info.bindirs)>0: # Avoid errors when using header-only files such as dirent
                copy(self, "*.dll", dep.cpp_info.bindirs[0], bin_folder)
            if len(dep.cpp_info.libdirs)>0:
                copy(self, "*.so*", dep.cpp_info.libdirs[0], self.lib_folder)
                copy(self, "*.dylib", dep.cpp_info.libdirs[0], self.lib_folder)

        # The sources include <sse2neon/sse2neon.h>; the Conan package provides <sse2neon.h>.
        # On macOS the lib folder is an include directory (CMakeLists.txt), so the header is
        # placed there as sse2neon/sse2neon.h (no Homebrew needed).
        if "sse2neon" in self.dependencies.host:
            sse2neon_include = self.dependencies.host["sse2neon"].cpp_info.includedirs[0]
            copy(self, "sse2neon.h", sse2neon_include, os.path.join(self.lib_folder, "sse2neon"))

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        copy(self, "LICENSE", self.source_folder, os.path.join(self.package_folder, "licenses"))
        for name, lib in self._libraries.items():
            src = os.path.join(self.source_folder, lib["src"])
            dst = os.path.join(self.package_folder, "include", name)
            for pattern in lib["headers"]:
                copy(self, pattern, src, dst, excludes=["*.cpp", "*.txt", "*.pro", "*.md", "makefile", "python/*"])
            # Only this project's libraries: the build lib/bin folders also hold copies of the
            # dependencies' shared libraries (generate()).
            # (copy() matches the path relative to the build folder: lib/..., bin/Release/...)
            for pattern in [f"*/lib{name}.so*", f"*/lib{name}.dylib", f"*/lib{name}.*.dylib", f"*/lib{name}.a", f"*/{name}.lib"]:
                copy(self, pattern, self.build_folder, os.path.join(self.package_folder, "lib"), keep_path=False)
            copy(self, f"*/{name}.dll", self.build_folder, os.path.join(self.package_folder, "bin"), keep_path=False)
        # <sse2neon/sse2neon.h> as included by kipl, forwarding to the sse2neon package
        if str(self.settings.arch).startswith("armv8"):
            save(self, os.path.join(self.package_folder, "include", "kipl", "include", "sse2neon", "sse2neon.h"),
                 "#pragma once\n#include <sse2neon.h>\n")

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "NICoreLib")
        self.cpp_info.set_property("cmake_target_name", "nicorelib::nicorelib")

        def component(name, requires):
            c = self.cpp_info.components[name]
            c.set_property("cmake_target_name", f"nicorelib::{name}")
            c.libs = [name]
            c.includedirs = [os.path.join("include", name, self._libraries[name]["includedir"]).rstrip("/\\")]
            c.requires = requires
            return c

        kipl_requires = ["zlib::zlib", "openblas::openblas", "libxml2::libxml2", "armadillo::armadillo",
                         "libtiff::libtiff", "fftw::fftw", "cfitsio::cfitsio",
                         "nlohmann_json::nlohmann_json"]
        if self.settings.os == "Windows":
            kipl_requires.append("dirent::dirent")
        if str(self.settings.arch).startswith("armv8"):
            kipl_requires.append("sse2neon::sse2neon")
        kipl = component("kipl", kipl_requires)
        # kipl is compiled with OpenMP on Linux (GCC) and Windows (/openmp). Consumers do not get
        # OpenMP compile flags (header templates with OpenMP pragmas then run serially); a static
        # kipl needs the OpenMP runtime at link time (MSVC links vcomp automatically).
        if self.settings.os == "Linux":
            kipl.system_libs = ["pthread", "m"]
            if not self.options.shared and self.settings.compiler == "gcc":
                kipl.system_libs.append("gomp")
        elif self.settings.os == "Windows":
            kipl.defines = ["NOMINMAX"]
        # Windows, static: the classes are dllimport unless <NAME>_LIBRARY is defined (CMakeLists.txt)
        static_windows = self.settings.os == "Windows" and not self.options.shared
        macros = {"kipl": "KIPL_LIBRARY", "ModuleConfig": "MODULECONFIG_LIBRARY",
                  "ImagingAlgorithms": "IMAGINGALGORITHMS_LIBRARY", "AdvancedFilters": "ADVANCEDFILTERS_LIBRARY",
                  "ImagingQAAlgorithms": "IMAGINGQAALGORITHMS_LIBRARY", "ReaderConfig": "READERCONFIG_LIBRARY"}

        component("ModuleConfig", ["kipl", "libxml2::libxml2"])
        component("ImagingAlgorithms", ["kipl"])
        component("AdvancedFilters", ["kipl"])
        component("ImagingQAAlgorithms", ["kipl"])
        component("ReaderConfig", ["kipl", "ImagingAlgorithms", "libxml2::libxml2"])
        if static_windows:
            for name, macro in macros.items():
                self.cpp_info.components[name].defines.append(macro)
