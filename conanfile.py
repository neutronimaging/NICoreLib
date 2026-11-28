from conan import ConanFile
from conan.tools.cmake import CMakeToolchain, CMake, cmake_layout, CMakeDeps
from conan.tools.env import VirtualRunEnv
from conan.tools.files import copy
import os
from io import StringIO

class NICoreLibRecipe(ConanFile):
    name = "nicorelib"
    settings = "os", "compiler", "build_type", "arch"
    default_options = {"*:shared": True}

    def configure(self):
        # Without DYNAMIC_ARCH OpenBLAS is tuned to the CPU of the machine that built it; a
        # cached package then crashes with SIGILL on CI runners with an older CPU.
        # Not on Windows: with DYNAMIC_ARCH OpenBLAS uses variable-length arrays
        # (driver/level3/syrk_kernel.c), which MSVC does not compile.
        if self.settings.os != "Windows":
            self.options["openblas"].dynamic_arch = True
        # OpenBLAS compiles its non-kernel code (LAPACK, drivers) for TARGET, which defaults to
        # the CPU of the build machine even with DYNAMIC_ARCH. Pin it to an AVX2 baseline so a
        # package built on a newer CPU (e.g. AVX-512) runs on any x86_64 runner (SIGILL otherwise).
        if self.settings.arch == "x86_64":
            self.options["openblas"].target = "HASWELL"

    def requirements(self):
        self.requires("zlib/[1.3.1]")
        self.requires("openblas/[>=0.3.30 <4]")
        self.requires("pybind11/3.0.1")
        self.requires("libxml2/[2.15.0]")
        self.requires("armadillo/[12.6.4]")
        self.requires("libtiff/[4.7.1]")
        self.requires("fftw/[3.3.10]")
        self.requires("cfitsio/[4.6.3]")
        self.requires("hdf5/[1.14.6]")
        self.requires("nlohmann_json/[3.12.0]")
        if self.settings.os == "Windows":
            self.requires("dirent/1.24") # Header files only

    def build_requirements(self): # Only used if conanbuild.bat environment is used, such as by "conan build ."
        self.tool_requires("ninja/[1.13.1]")
        self.tool_requires("cmake/[4.1.2]")

    def layout(self):
        cmake_layout(
            self,
            build_folder="../build-NICoreLib",
            )

    def generate(self):
        deps = CMakeDeps(self)
        deps.generate()
        tc = CMakeToolchain(self, generator="Ninja") #default is None
        tc.generate()
        ms = VirtualRunEnv(self)
        ms.generate()

        bin_folder = os.path.abspath(os.path.join(self.build_folder, "bin", self.cpp.build.bindir))
        self.lib_folder = os.path.abspath(os.path.join(self.build_folder, "lib", self.cpp.build.bindir))
        # Copy dynamic libraries from conan
        for dep in self.dependencies.values():
            if len(dep.cpp_info.bindirs)>0: # Avoid errors when using header-only files such as dirent
                copy(self, "*.dll", dep.cpp_info.bindirs[0], bin_folder)
            if len(dep.cpp_info.libdirs)>0:
                copy(self, "*.so*", dep.cpp_info.libdirs[0], self.lib_folder)
                copy(self, "*.dylib", dep.cpp_info.libdirs[0], self.lib_folder)

        # Copy the Qt libraries needed by the unit tests (Qt6::Test)
        if "QTPATH" in os.environ:
            qtpath = os.environ["QTPATH"]
            for library in ["Qt6Core", "Qt6Test"]:
                copy(self, library+".dll", os.path.join(qtpath, "bin"), bin_folder)
                copy(self, "lib"+library+".so*", os.path.join(qtpath, "lib"), self.lib_folder)
            if self.settings.os == "Linux":
                for library in ["icui18n", "icudata", "icuuc"]:
                    copy(self, "lib"+library+".so*", os.path.join(qtpath, "lib"), self.lib_folder)

        if self.settings.os == "Macos" and self.settings.arch == "armv8":
            sse2neon_dir = StringIO()
            self.run("brew --prefix sse2neon", stdout=sse2neon_dir)
            sse2neon = sse2neon_dir.getvalue().strip()
            copy(self, 'sse2neon/sse2neon.h', os.path.join(sse2neon, "include"), self.lib_folder)

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
