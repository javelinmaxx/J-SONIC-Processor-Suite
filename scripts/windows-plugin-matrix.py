"""Select registered projects by version change or explicit name, then verify JUCE targets."""
import argparse
import json
from pathlib import Path
import re

projects = Path(__file__).resolve().parents[1] / "projects"


def versions(path):
    text = path.read_text(encoding="utf-8")
    rows = re.findall(r'^\s*set\(J_SONIC_VERSION_(\w+)\s+"(\d+\.\d+\.\d+)"\)', text, re.M)
    if not rows or len(dict(rows)) != len(rows) or len(rows) != len(re.findall(r'^\s*set\(J_SONIC_VERSION_', text, re.M)):
        raise SystemExit(f"Invalid or duplicate plugin versions in {path}")
    return dict(rows)


def select(current, previous, names):
    if previous is not None:
        return sorted(k for k, v in current.items() if previous.get(k) != v)
    if names:
        requested = {name.strip() for name in names.split(",")}
        if not requested <= current.keys():
            raise SystemExit(f"Unknown plugin(s): {sorted(requested - current.keys())}")
        return sorted(requested)
    return sorted(current)


def dependencies(key):
    """Walk quoted includes and the shared translation units listed by CMake."""
    root = projects / key
    cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
    stack = list((root / "Source").rglob("*.cpp"))
    stack.extend(root / path for path in re.findall(r'\.\./Shared/[\w./-]+', cmake))
    seen = set()
    while stack:
        path = stack.pop().resolve()
        if path in seen or projects not in path.parents:
            continue
        seen.add(path)
        if path.is_file():
            text = path.read_text(encoding="utf-8-sig")
            stack.extend(path.parent / name for name in
                         re.findall(r'^\s*#\s*include\s*"([^"]+)"', text, re.M))
    return {p.relative_to(projects.parent).as_posix() for p in seen}


def affected(keys, paths):
    """Include pin changes, transitive shared code, and suite-wide build inputs."""
    selected = {key for key in keys if "projects/" + key in paths}
    shared = {p for p in paths if p.startswith("projects/Shared/")}
    for path in paths:
        if path.startswith(("modules/", "extras/")) or path in {"CMakeLists.txt", "projects/CMakeLists.txt"}:
            return set(keys)
        if path.startswith("projects/") and path.endswith(".cmake") and path != "projects/PluginVersion.cmake":
            return set(keys)
    if shared:
        graph = {key: dependencies(key) for key in keys}
        # Unknown or removed inputs may be generated or included through macros.
        if shared.difference(*graph.values()):
            return set(keys)
        selected.update(k for k, files in graph.items() if files & shared)
    return selected


def inventory(keys):
    plugins = []
    for key in keys:
        source = (projects / key / "CMakeLists.txt").read_text(encoding="utf-8")
        if not (re.fullmatch(r"[A-Za-z][A-Za-z0-9]*", key)
                and f"project({key} VERSION ${{J_SONIC_VERSION_{key}}} " in source
                and re.search(rf"^juce_add_plugin\({key}\s", source, re.M)):
            raise SystemExit(f"Project, target and version key must match {key}")
        product, = re.findall(r'^\s*PRODUCT_NAME "([A-Za-z0-9 -]+)"', source, re.M)
        option, = re.findall(r"^option\((\w+_BUILD_TESTS)\s", source, re.M)
        plugins.append(dict(project=key, product=product, test_option=option))
    for field in ("project", "product"):
        if len({p[field].casefold() for p in plugins}) != len(plugins):
            raise SystemExit(f"Duplicate Windows {field} name")
    return plugins


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--previous", type=Path)
    group.add_argument("--plugins")
    parser.add_argument("--changed", type=Path, help="Include consumers of changed suite paths (one path per line)")
    parser.add_argument("--keys", action="store_true", help="Print project names before submodule checkout")
    args = parser.parse_args()
    registered = versions(projects / "PluginVersion.cmake")
    keys = select(registered, versions(args.previous) if args.previous else None, args.plugins)
    if args.changed:
        if not args.previous:
            parser.error("--changed requires --previous")
        paths = set(args.changed.read_text(encoding="utf-8").splitlines())
        keys = sorted(set(keys) | affected(registered, paths))
    if args.keys:
        for key in keys:
            print(key)
    else:
        if not args.previous and not args.plugins and set(registered) != {p.parent.name for p in projects.glob("*/CMakeLists.txt")}:
            raise SystemExit("Plugin version inventory and project folders disagree")
        print(json.dumps(inventory(keys), separators=(",", ":")))
