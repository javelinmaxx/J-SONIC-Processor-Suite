"""Check one complete x64 VST3 bundle per project before publishing."""
import json
import os
from pathlib import Path
import sys

artifacts = Path(sys.argv[1])
plugins = json.loads(os.environ["PLUGINS"])
expected = {p["project"] + "-Windows-x64-VST3": p["product"] for p in plugins}
found = {path.name for path in artifacts.iterdir()}
if not expected or len(expected) != len(plugins) or expected.keys() != found:
    raise SystemExit(f"Expected {len(plugins)} artifacts, found {len(found)}. "
                     f"Missing {sorted(expected.keys() - found)}, extra {sorted(found - expected.keys())}")
for name, product in expected.items():
    folder = artifacts / name
    bundle = folder / (product + ".vst3")
    if list(folder.glob("*.vst3")) != [bundle] or not bundle.is_dir():
        raise SystemExit(f"Expected only {bundle} inside {name}")
    binary = bundle / "Contents" / "x86_64-win" / bundle.name
    if not binary.is_file() or not binary.stat().st_size:
        raise SystemExit(f"Missing or empty binary in {bundle}")
    print(f"Verified {bundle.name}")
print(f"Validated {len(expected)} Windows VST3 artifacts")
