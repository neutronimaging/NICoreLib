"""Smoke tests for the pybind11 modules imgalg, advfilters and imgio.

The modules are taken from the directory in NICORELIB_MODULE_PATH (the
build's lib folder, or bin/Release on Windows). Tests that need image data use
TestData (https://github.com/neutronimaging/TestData) from NICORELIB_TESTDATA,
default ../TestData next to this repository, and are skipped when it is missing.
"""
import os
import sys
from pathlib import Path

import numpy as np
import pytest

module_path = os.getenv("NICORELIB_MODULE_PATH")
if module_path:
    sys.path.insert(0, module_path)
    if sys.platform == "win32":
        os.add_dll_directory(module_path)

import imgalg  # noqa: E402
import advfilters  # noqa: E402
import imgio  # noqa: E402

TESTDATA = Path(os.getenv("NICORELIB_TESTDATA",
                          Path(__file__).resolve().parents[3] / "TestData"))


def test_modules_expose_main_classes():
    for name in ("AverageImage", "MorphSpotClean", "SortSpotClean", "StripeFilter",
                 "PolynomialCorrection", "NormalizeImage", "TomoCenter"):
        assert hasattr(imgalg, name)
    for name in ("ISSfilter3D", "NonLinDiffusionFilter2D", "NonLinDiffusionFilter3D"):
        assert hasattr(advfilters, name)
    for name in ("ImageReader", "FileSet", "buildFileList"):
        assert hasattr(imgio, name)


@pytest.mark.parametrize("method, reference", [
    (imgalg.AverageImage.eAverageImageMethod.Average, np.mean),
    (imgalg.AverageImage.eAverageImageMethod.Min, np.min),
    (imgalg.AverageImage.eAverageImageMethod.Max, np.max),
])
def test_average_image(method, reference):
    n = 10
    x, y, z = np.meshgrid(np.arange(n), np.arange(n + 1), np.arange(n + 2))
    img = (x + y * n + z * n * n).astype("float32")

    avg = imgalg.AverageImage()
    res = avg.process(img, method, [])

    np.testing.assert_allclose(res, reference(img, axis=0), rtol=1e-6)


def test_imgio_read_tiff():
    fname = TESTDATA / "2D" / "tiff" / "spots" / "balls.tif"
    if not fname.exists():
        pytest.skip(f"TestData not found: {fname}")

    img = np.asarray(imgio.ImageReader().read(str(fname)))

    assert img.ndim == 2
    assert img.size > 0
    assert np.isfinite(img).all()
