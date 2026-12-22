"""Publish only pinned, validated universal AU + VST3 builds via GitHub CLI."""
import hashlib
import json
import os
from pathlib import Path
import plistlib
import re
import subprocess
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]
SUITE = "javelinmaxx/J-SONIC-Processor-Suite"
START = "<!-- J-SONIC macOS updates -->"
END = "<!-- /J-SONIC macOS updates -->"
VERSION = r"[0-9]+\.[0-9]+\.[0-9]+"


def run(*args, cwd=ROOT, data=None):
    return subprocess.run(args, cwd=cwd, input=data, text=True, check=True,
                          stdout=subprocess.PIPE).stdout.strip()


def api(repo, endpoint, patch=None):
    args = ["gh", "api", f"repos/{repo}/{endpoint}"]
    if patch is not None:
        args.extend(["--method", "PATCH", "--input", "-"])
    return json.loads(run(*args, data=json.dumps(patch) if patch else None))


def require(ok, message):
    if not ok:
        raise ValueError(message)


def version(value):
    require(re.fullmatch(VERSION, value), f"Invalid version {value}")
    return tuple(map(int, value.split(".")))


def repository(key):
    url = run("git", "config", "-f", ".gitmodules", "--get", f"submodule.projects/{key}.url")
    match = re.fullmatch(r"https://github.com/(javelinmaxx/J-SONIC-[A-Za-z0-9_-]+)\.git", url)
    require(match and match[1] != SUITE, f"Unexpected repository for {key}: {url}")
    return match[1]


def clean_head(directory, suite=False):
    status = run("git", "status", "--porcelain",
                 "--ignore-submodules=all" if suite else "--ignore-submodules=none", cwd=directory)
    require(not status, f"Commit or remove local changes in {directory} before publishing.")
    return run("git", "rev-parse", "HEAD", cwd=directory)


def check_source(plan, remote=False):
    sha = clean_head(ROOT, suite=True)
    require(sha == plan["sha"], "Suite checkout changed during the build.")
    if remote:
        require(api(SUITE, f"compare/{sha}...master")["merge_base_commit"]["sha"] == sha,
                "Push the suite commit to master before publishing.")
    for item in plan["plugins"]:
        key = item["key"]
        path = ROOT / "projects" / key
        require((path / ".git").exists() and clean_head(path) == item["sha"],
                f"{key} must match the committed suite pin.")
        if remote:
            comparison = api(item["repo"], f"compare/{item['sha']}...main")
            require(comparison["merge_base_commit"]["sha"] == item["sha"],
                    f"Push {key} to main before publishing.")


def releases(repo):
    lines = run("gh", "api", "--paginate", f"repos/{repo}/releases?per_page=100",
                "--jq", ".[] | {tag_name,draft,prerelease} | @json")
    return [json.loads(line) for line in lines.splitlines()]


def index_body(body, updates):
    # Keep the original suite's archive table and Windows links verbatim.
    body = body.replace("\r\n", "\n")
    require(body.count(START) == body.count(END) <= 1, "Malformed suite index markers.")
    previous, _, original = body.partition(END)
    if START in body:
        require(previous.startswith(START), "Unexpected content before the managed index.")
        original = original.lstrip("\n")
    else:
        previous, original = "", body
    rows = {}
    for line in previous.splitlines():
        if line.startswith("| ["):
            key = line.split("]")[0][3:]
            rows[key] = line
    # ReleaseCheck reads the first two-cell version row for each project.
    versions = dict(re.findall(r"^\| (\w+) \| (" + VERSION + r") \|$", previous, re.M))
    require(rows.keys() == versions.keys(), "Inconsistent suite index. Check the managed table.")
    for item in updates:
        key, tag = item["key"], item["version"]
        if key in versions and version(versions[key]) > version(tag):
            continue
        root = f"https://github.com/{item['repo']}/releases"
        rows[key] = (f"| [{key}]({root}/tag/{tag}) | {tag} | "
                     f"[AU + VST3]({root}/download/{tag}/{item['archive']}) |")
        versions[key] = tag
    if not rows:
        return original
    return "\n".join([START, "## Independent macOS releases", "",
                      "Universal builds for Apple silicon and Intel. The original suite and Windows downloads follow below.",
                      "", "| Plugin | Version | Download |", "| --- | --- | --- |",
                      *[rows[k] for k in sorted(rows)], "", "<!-- Plugin update versions",
                      *[f"| {k} | {versions[k]} |" for k in sorted(rows)], "-->", END, "", original])


def update_index(items):
    if not items:
        return
    latest = api(SUITE, "releases/latest")
    version(latest["tag_name"])
    body = index_body(latest["body"] or "", items)
    if body != (latest["body"] or "").replace("\r\n", "\n"):
        endpoint = f"releases/{latest['id']}"
        require(api(SUITE, endpoint)["body"] == latest["body"], "Suite notes changed. Retry to refresh the index.")
        api(SUITE, endpoint, {"body": body})
    print("Suite index:", latest["html_url"])


def prepare(folder, draft, keys):
    run("gh", "auth", "status", "--hostname", "github.com")
    plan = {"sha": clean_head(ROOT, suite=True), "draft": draft, "plugins": [], "existing": []}
    versions = dict(re.findall(r'^set\(J_SONIC_VERSION_(\w+) "([^"]+)"\)',
                               (ROOT / "projects/PluginVersion.cmake").read_text(), re.M))
    for key in keys:
        repo, tag = repository(key), versions[key]
        current = version(tag)
        path = ROOT / "projects" / key
        product, = re.findall(r'^\s*PRODUCT_NAME "([A-Za-z0-9 -]+)"', (path / "CMakeLists.txt").read_text(), re.M)
        item = dict(key=key, product=product, version=tag, repo=repo,
                    sha=run("git", "rev-parse", f"HEAD:projects/{key}"),
                    archive=f"J-Sonic-{key}-{tag}-macOS-universal-AU-VST3.zip")
        history = releases(repo)
        existing = next((r for r in history if r["tag_name"] == tag), None)
        if existing:
            print(f"Skipping existing {'draft' if existing['draft'] else 'release'}: {key} {tag}")
            # A retry can repair an interrupted index edit or pick up a manually published draft.
            if not draft and not existing["draft"] and not existing["prerelease"]:
                published = api(repo, f"releases/tags/{tag}")
                if any(a["name"] == item["archive"] and a["state"] == "uploaded" for a in published["assets"]):
                    plan["existing"].append(item)
            continue
        require(not any(version(r["tag_name"]) > current for r in history
                        if not r["draft"] and not r["prerelease"] and re.fullmatch(VERSION, r["tag_name"])),
                f"Refusing to publish an older version of {key}.")
        require(not run("git", "ls-remote", f"https://github.com/{repo}.git", f"refs/tags/{tag}"),
                f"{repo} already has tag {tag} without a release. Resolve it first.")
        plan["plugins"].append(item)
    if plan["plugins"]:
        check_source(plan, remote=True)
        if not draft:
            latest = api(SUITE, "releases/latest")
            version(latest["tag_name"])
            index_body(latest["body"] or "", plan["plugins"])
    elif not draft:
        update_index(plan["existing"])
    (folder / "plan.json").write_text(json.dumps(plan))
    (folder / "pending").write_text(";".join(i["key"] for i in plan["plugins"]))


def package(item, dist, folder, suite_sha):
    key, product, tag = item["key"], item["product"], item["version"]
    work = folder / key
    work.mkdir()
    archive = work / item["archive"]
    with zipfile.ZipFile(archive, "x", zipfile.ZIP_DEFLATED) as output:
        for fmt, ext in [("AU", "component"), ("VST3", "vst3")]:
            bundle = dist / fmt / f"{product}.{ext}"
            contents = bundle / "Contents"
            info = plistlib.loads((contents / "Info.plist").read_bytes())
            require(info["CFBundleShortVersionString"] == tag and info["CFBundleExecutable"] == product,
                    f"{key} {fmt} product/version mismatch")
            binary = contents / "MacOS" / product
            require(os.access(binary, os.X_OK), f"Invalid executable: {binary}")
            run("lipo", str(binary), "-verify_arch", "arm64", "x86_64")
            for path in sorted(bundle.rglob("*")):
                require(not path.is_symlink(), f"Unexpected bundle symlink: {path}")
                if path.is_file():
                    output.write(path, path.relative_to(dist))
    with zipfile.ZipFile(archive) as check:
        require(check.testzip() is None, f"Archive failed validation: {archive}")
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    (work / "SHA256SUMS.txt").write_text(f"{digest}  {archive.name}\n")
    notes = ROOT / "projects" / key / "release-notes" / f"{tag}.md"
    summary = notes.read_text().strip() if notes.exists() else f"{product} {tag} for macOS."
    (work / "notes.md").write_text(f"""{summary}

Download the universal AU and VST3 ZIP below. Extract the complete bundles to
`~/Library/Audio/Plug-Ins/Components/` and `~/Library/Audio/Plug-Ins/VST3/`.

[Plugin source](https://github.com/{item['repo']}/tree/{item['sha']}) · [Suite source](https://github.com/{SUITE}/tree/{suite_sha}) · [Suite downloads and Windows builds](https://github.com/{SUITE}/releases/latest)
""")


def upload(folder, suite_version, manifest):
    plan = json.loads((folder / "plan.json").read_text())
    check_source(plan)
    version(suite_version)
    # Never pick up an old export when the build omitted a requested target.
    built = [Path(line).name for line in Path(manifest).read_text().splitlines()]
    expected = [f"{item['product']}.{ext}" for item in plan["plugins"] for ext in ("component", "vst3")]
    require(sorted(built) == sorted(expected), "Bundle manifest does not match the release selection.")
    dist = ROOT / "dist/macos" / suite_version / "universal"
    for item in plan["plugins"]:
        package(item, dist, folder, plan["sha"])
    check_source(plan)
    for item in plan["plugins"]:
        work = folder / item["key"]
        repo, tag = item["repo"], item["version"]
        files = [work / item["archive"], work / "SHA256SUMS.txt"]
        print(run("gh", "release", "create", tag, "-R", repo, "--draft", "--target", item["sha"],
                  "--title", f"{item['product']} {tag}", "--notes-file", str(work / "notes.md"), *map(str, files)))
        url = run("gh", "release", "view", tag, "-R", repo, "--json", "apiUrl", "--jq", ".apiUrl")
        release = api(repo, f"releases/{int(url.rsplit('/', 1)[1])}")
        require(release["draft"] and release["tag_name"] == tag and release["target_commitish"] == item["sha"],
                f"Unexpected draft target for {repo}")
        item["id"] = release["id"]
        assets = release["assets"]
        require({a["name"]: a["digest"] for a in assets if a["state"] == "uploaded"} ==
                {f.name: "sha256:" + hashlib.sha256(f.read_bytes()).hexdigest() for f in files},
                f"Check uploaded assets on the {repo} draft before publishing.")
    if not plan["draft"]:
        for item in plan["plugins"]:
            result = api(item["repo"], f"releases/{item['id']}", {"draft": False, "make_latest": "true"})
            print(result["html_url"])
            print(next(a["browser_download_url"] for a in result["assets"] if a["name"] == item["archive"]))
        update_index(plan["existing"] + plan["plugins"])


if __name__ == "__main__":
    os.environ["GH_HOST"] = "github.com"
    os.environ["GH_PROMPT_DISABLED"] = "1"
    try:
        stage, location, *args = sys.argv[1:]
        if stage == "prepare":
            prepare(Path(location), args[0] == "true", args[1:])
        elif stage == "upload":
            upload(Path(location), *args)
    except (ValueError, OSError, KeyError, subprocess.CalledProcessError) as error:
        sys.exit(f"Publication stopped: {error}")
