"""Test the exact line-oriented selection consumed by the suite workflow."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

selector = Path(__file__).with_name("windows-plugin-matrix.py")
current = (selector.parents[1] / "projects/PluginVersion.cmake").read_text(encoding="utf-8")


class Selection(unittest.TestCase):
    def changed(self, previous):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "previous.cmake"
            path.write_text(previous, encoding="utf-8")
            return subprocess.check_output([sys.executable, selector, "--keys", "--previous", path], text=True)

    def test_no_build(self):
        self.assertEqual(self.changed(current), "")
        self.assertEqual(self.changed(current.replace("J_SONIC_PACKAGE_VERSION", "OLD_PACKAGE")), "")

    def test_bumps(self):
        old = current.replace("J_SONIC_VERSION_Tan ", 'J_SONIC_VERSION_Tan "0.0.0") # ')
        self.assertEqual(self.changed(old), "Tan\n")
        self.assertEqual(self.changed(old.replace("J_SONIC_VERSION_ANG", "OLD_ANG")), "ANG\nTan\n")

    def test_affected_paths(self):
        import runpy
        mod = runpy.run_path(str(selector))
        keys = mod["versions"](mod["projects"] / "PluginVersion.cmake")
        affected = mod["affected"]
        self.assertEqual(affected(keys, {"projects/Tan", "README.md"}), {"Tan"})
        self.assertEqual(affected(keys, {"projects/PluginVersion.cmake"}), set())
        for path in ("modules/juce_core/juce_core.h", "projects/PluginSetup.cmake",
                     "extras/Build/juceaide/Main.cpp", "CMakeLists.txt"):
            self.assertEqual(affected(keys, {path}), set(keys))

    def test_transitive_dependencies(self):
        import runpy
        mod = runpy.run_path(str(selector))
        affected = mod["affected"]
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder).resolve() / "projects"
            affected.__globals__["projects"] = root
            for name in ("One", "Two", "Three"):
                (root / name / "Source").mkdir(parents=True)
                (root / name / "CMakeLists.txt").write_text(
                    "target_sources(Two PRIVATE ../Shared/Engine.cpp)" if name == "Two" else "")
            (root / "Shared").mkdir()
            (root / "One/Source/Main.cpp").write_text('#include "../../Shared/UI.h"')
            (root / "Shared/UI.h").write_text('#include "Common.h"')
            (root / "Shared/Common.h").write_text('#include "UI.h"')
            (root / "Shared/Engine.cpp").write_text('#include "Common.h"')
            keys = {"One", "Two", "Three"}
            self.assertEqual(affected(keys, {"projects/Shared/Engine.cpp"}), {"Two"})
            self.assertEqual(affected(keys, {"projects/Shared/Common.h"}), {"One", "Two"})
            self.assertEqual(affected(keys, {"projects/Shared/Unknown.h"}), keys)
            self.assertEqual(affected(keys, {"projects/Shared/Common.h", "projects/Three"}), keys)

    def test_manual(self):
        cmd = [sys.executable, selector, "--keys", "--plugins"]
        self.assertEqual(subprocess.check_output(cmd + ["Tan, ANG,Tan"], text=True), "ANG\nTan\n")
        self.assertNotEqual(subprocess.run(cmd + ["unknown"], capture_output=True).returncode, 0)


if __name__ == "__main__":
    unittest.main()
