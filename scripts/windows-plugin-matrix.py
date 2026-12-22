"""Generate the Windows build and artifact inventory from the JUCE projects."""
import json
from pathlib import Path
import re

projects = Path(__file__).resolve().parents[1] / "projects"
versions = (projects / "PluginVersion.cmake").read_text(encoding="utf-8")
registered = re.findall(r"^set\(J_SONIC_VERSION_(\w+) ", versions, re.M)
plugins = []
for path in sorted(projects.glob("*/CMakeLists.txt")):
    source = path.read_text(encoding="utf-8")
    key = path.parent.name
    if not (re.fullmatch(r"[A-Za-z][A-Za-z0-9]*", key)
            and f"project({key} VERSION ${{J_SONIC_VERSION_{key}}} " in source
            and re.search(rf"^juce_add_plugin\({key}\s", source, re.M)):
        raise SystemExit(f"Project, target and version key must match {key}")
    product, = re.findall(r'^\s*PRODUCT_NAME "([A-Za-z0-9 -]+)"', source, re.M)
    option, = re.findall(r"^option\((\w+_BUILD_TESTS)\s", source, re.M)
    plugins.append(dict(project=key, product=product, test_option=option))

if not plugins or sorted(registered) != sorted(p["project"] for p in plugins):
    raise SystemExit("Plugin version inventory and project folders disagree")
for field in ("project", "product"):
    if len({p[field].casefold() for p in plugins}) != len(plugins):
        raise SystemExit(f"Duplicate Windows {field} name")
print(json.dumps(plugins, separators=(",", ":")))
