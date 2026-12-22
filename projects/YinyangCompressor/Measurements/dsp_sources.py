"""Locate the processor headers for measurements and reproducible source hashes."""
from pathlib import Path
import shutil

PROJECTS = Path(__file__).resolve().parents[2]
LOCAL = PROJECTS / "YinyangCompressor/Source"
SHARED = PROJECTS / "Shared/DSP"


def header(name):
    local = LOCAL / name
    return local if local.is_file() else SHARED / name


def stage_headers(destination):
    """Put the transformer and compressor side by side for isolated baseline builds."""
    for folder in (LOCAL, SHARED):
        for path in folder.glob("*.h"):
            shutil.copy(path, destination)
    dsp = destination / "CompressorDSP.h"
    dsp.write_text(dsp.read_text().replace('../../Shared/DSP/', ''))
