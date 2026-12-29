"""Check the selected Universal AU and VST3 exports before archiving them."""
import json
import os
from pathlib import Path
import plistlib
import re
import subprocess

keys = json.loads(os.environ["PLUGINS"])
root = Path("dist/macos") / os.environ["SUITE_VERSION"] / "universal"
versions = dict(re.findall(r'^set\(J_SONIC_VERSION_(\w+) "([^"]+)"\)',
                            Path("projects/PluginVersion.cmake").read_text(), re.M))
products = {}
for key in keys:
    if key not in versions:
        raise SystemExit(f"Unknown project: {key}")
    cmake = (Path("projects") / key / "CMakeLists.txt").read_text()
    name, = re.findall(r'^\s*PRODUCT_NAME "([^"]+)"', cmake, re.M)
    products[name] = versions[key]
if not products or len(products) != len(keys):
    raise SystemExit("Expected distinct selected plugin products")

for fmt, ext in (("AU", ".component"), ("VST3", ".vst3")):
    expected = {root / fmt / (name + ext) for name in products}
    found = set((root / fmt).glob("*" + ext))
    if expected != found:
        raise SystemExit(f"Missing {expected - found}, extra {found - expected}")
    for bundle in sorted(expected):
        content = bundle / "Contents"
        info = plistlib.loads((content / "Info.plist").read_bytes())
        binary = content / "MacOS" / bundle.stem
        if (bundle.is_symlink() or not os.access(binary, os.X_OK)
                or info["CFBundleExecutable"] != bundle.stem
                or info["CFBundleShortVersionString"] != products[bundle.stem]):
            raise SystemExit(f"Invalid bundle or version: {bundle}")
        subprocess.run(["lipo", str(binary), "-verify_arch", "arm64", "x86_64"], check=True)
        print(f"Verified {bundle.name} {products[bundle.stem]}")
