"""Publish only pinned, validated macOS and Windows plugin builds via GitHub CLI."""
import base64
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
START = "<!-- J-SONIC plugin updates -->"
END = "<!-- /J-SONIC plugin updates -->"
PLATFORMS = {"macos": "macOS-universal-AU-VST3", "windows": "Windows-x64-VST3"}
VERSION = r"[0-9]+\.[0-9]+\.[0-9]+"


def run(*args, cwd=ROOT, data=None):
    return subprocess.run(args, cwd=cwd, input=data, encoding="utf-8", check=True,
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
    for marker in (START, END):
        body = body.replace(marker.replace("plugin", "macOS"), marker)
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
        root = f"https://github.com/{item['repo']}/releases"
        prior = rows.get(key, "")
        current = max(versions.get(key, tag), tag, key=version)
        links = []
        for platform, suffix in PLATFORMS.items():
            # Keep the other platform's last published download during staggered rollouts.
            prior_tags = re.findall(re.escape(root) + r"/download/(" + VERSION + r")/[^)]*-" + suffix + r"\.zip", prior)
            filename = f"J-Sonic-{key}-{tag}-{suffix}.zip"
            if filename in item.get("downloads", [item["archive"]]):
                prior_tags.append(tag)
            if prior_tags:
                found = max(prior_tags, key=version)
                name = f"J-Sonic-{key}-{found}-{suffix}.zip"
                links.append(f"[{found}]({root}/download/{found}/{name})")
            else:
                links.append("—")
        rows[key] = f"| [{key}]({root}/tag/{current}) | " + " | ".join(links) + " |"
        versions[key] = current
    if not rows:
        return original
    return "\n".join([START, "## Independent plugin releases", "",
                      "Each link shows its platform version. The original suite downloads follow below.",
                      "", "| Plugin | macOS Universal AU + VST3 | Windows x64 VST3 |", "| --- | --- | --- |",
                      *[rows[k] for k in sorted(rows)], "", "<!-- Plugin update versions",
                      *[f"| {k} | {versions[k]} |" for k in sorted(rows)], "-->", END, "", original])


MANIFEST_BRANCH = "release-manifests"
MANIFEST_PATH = "contents/manifest.json"


def release_record(item, platform, suite_sha, digest):
    repo, tag = item["repo"], item["version"]
    return dict(plugin=item["key"], repository=repo, version=tag, platform=platform,
                source_commit=item["sha"], suite_commit=suite_sha, sha256=digest,
                url=f"https://github.com/{repo}/releases/download/{tag}/{item['archive']}")


def existing_record(item, release, platform):
    # Recover the original build revision after manual draft publication or a retry.
    name = item["archive"][:-4] + ".json"
    if name not in item["downloads"]:
        return None
    data = run("gh", "release", "download", item["version"], "-R", item["repo"],
               "--pattern", name, "--output", "-")
    row = json.loads(data)
    suite_sha = row["suite_commit"]
    # The suite pin can advance while the previous release is still current.
    source = api(item["repo"], f"commits/{item['version']}")["sha"]
    digest, = [a["digest"] for a in release["assets"] if a["name"] == item["archive"]]
    require(re.fullmatch(r"[0-9a-f]{40}", suite_sha) and re.fullmatch("sha256:[0-9a-f]{64}", digest)
            and row == release_record(dict(item, sha=source), platform, suite_sha, digest[7:]),
            f"Invalid published manifest: {name}")
    return row


def merge_manifest(document, records):
    require(document["schema"] == 1, "Unsupported release manifest schema")
    def identity(row):
        return row["plugin"], version(row["version"]), row["platform"]
    rows = {identity(r): r for r in document["releases"]}
    require(len(rows) == len(document["releases"]), "Duplicate release entries")
    for record in records:
        key = identity(record)
        require(rows.setdefault(key, record) == record, f"Conflicting release entry: {key}")
    return dict(schema=1, releases=[rows[k] for k in sorted(rows)])


def update_manifest(items):
    records = [i["record"] for i in items if i.get("record")]
    if not records:
        return
    # Contents API compares the file SHA, protecting concurrent Mac and Windows updates.
    for attempt in range(3):
        file = api(SUITE, f"{MANIFEST_PATH}?ref={MANIFEST_BRANCH}")
        old = json.loads(base64.b64decode(file["content"]))
        merged = merge_manifest(old, records)
        if old == merged:
            return
        content = (json.dumps(merged, sort_keys=True, indent=2) + "\n").encode()
        payload = dict(branch=MANIFEST_BRANCH, sha=file["sha"], message="Index plugin release downloads",
                       content=base64.b64encode(content).decode("ascii"))
        try:
            run("gh", "api", f"repos/{SUITE}/{MANIFEST_PATH}", "--method", "PUT", "--input", "-",
                data=json.dumps(payload))
            return
        except subprocess.CalledProcessError:
            if attempt == 2:
                raise


def update_index(items):
    update_manifest(items)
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


def uploaded(release):
    return [a["name"] for a in release["assets"] if a["state"] == "uploaded"]


def release_details(repo, tag):
    url = run("gh", "release", "view", tag, "-R", repo, "--json", "apiUrl", "--jq", ".apiUrl")
    return api(repo, f"releases/{int(url.rsplit('/', 1)[1])}")


def verify_target(item, release):
    tag = item["version"]
    target = (release["target_commitish"] if release["draft"]
              else api(item["repo"], f"commits/{tag}")["sha"])
    require(release["tag_name"] == tag and target == item["sha"],
            f"{item['key']} {tag} targets a different source revision.")


def prepare(folder, draft, keys, platform="macos"):
    run("gh", "auth", "status", "--hostname", "github.com")
    plan = {"platform": platform, "sha": clean_head(ROOT, suite=True), "draft": draft, "plugins": [], "existing": []}
    versions = dict(re.findall(r'^set\(J_SONIC_VERSION_(\w+) "([^"]+)"\)',
                               (ROOT / "projects/PluginVersion.cmake").read_text(encoding="utf-8"), re.M))
    for key in keys:
        repo, tag = repository(key), versions[key]
        current = version(tag)
        path = ROOT / "projects" / key
        product, = re.findall(r'^\s*PRODUCT_NAME "([A-Za-z0-9 -]+)"', (path / "CMakeLists.txt").read_text(encoding="utf-8"), re.M)
        item = dict(key=key, product=product, version=tag, repo=repo,
                    sha=run("git", "rev-parse", f"HEAD:projects/{key}"),
                    archive=f"J-Sonic-{key}-{tag}-{PLATFORMS[platform]}.zip",
                    checksum="SHA256SUMS-Windows.txt" if platform == "windows" else "SHA256SUMS.txt")
        history = releases(repo)
        existing = next((r for r in history if r["tag_name"] == tag), None)
        if existing:
            if existing["prerelease"] or (draft and not existing["draft"]):
                print(f"Skipping existing public release: {key} {tag}")
                continue
            release = release_details(repo, tag)
            item["downloads"] = uploaded(release)
            # Migrated 0.8.5 pages link both original suite assets directly.
            legacy = f"https://github.com/{SUITE}/releases/download/{tag}/{item['archive']}"
            if item["archive"] in item["downloads"] or legacy in (release.get("body") or ""):
                print(f"Skipping existing {platform} download: {key} {tag}")
                if not draft and not release["draft"] and item["archive"] in item["downloads"]:
                    item["record"] = existing_record(item, release, platform)
                    plan["existing"].append(item)
                continue
            require(not {item["checksum"], item["archive"][:-4] + ".json"}.intersection(item["downloads"]),
                    f"Incomplete release files already present on {repo} {tag}.")
            verify_target(item, release)
            item.update(attach=release["id"], keep_draft=release["draft"])
            plan["plugins"].append(item)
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


def validate_windows(bundle, product, tag):
    contents = bundle / "Contents"
    # Steinberg moduleinfo.json allows trailing commas.
    raw = (contents / "Resources/moduleinfo.json").read_text(encoding="utf-8-sig")
    info = json.loads(re.sub(r",\s*([}\]])", r"\1", raw))
    require(info["Name"] == product and info["Version"] == tag, f"{product} Windows metadata mismatch")
    binary = contents / "x86_64-win" / bundle.name
    with binary.open("rb") as stream:
        require(stream.read(2) == b"MZ", f"Invalid Windows VST3: {binary}")
        stream.seek(60)
        stream.seek(int.from_bytes(stream.read(4), "little"))
        require(stream.read(6) == b"PE\0\0\x64\x86", f"Expected x64 Windows VST3: {binary}")


def package(item, dist, folder, suite_sha, platform):
    key, product, tag = item["key"], item["product"], item["version"]
    work = folder / key
    work.mkdir()
    archive = work / item["archive"]
    with zipfile.ZipFile(archive, "x", zipfile.ZIP_DEFLATED) as output:
        formats = [("AU", "component"), ("VST3", "vst3")] if platform == "macos" else [("", "vst3")]
        for fmt, ext in formats:
            bundle = dist / fmt / f"{product}.{ext}"
            require(not bundle.is_symlink(), f"Unexpected bundle symlink: {bundle}")
            if platform == "windows":
                validate_windows(bundle, product, tag)
            else:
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
    (work / item["checksum"]).write_text(f"{digest}  {archive.name}\n")
    item["record"] = release_record(item, platform, suite_sha, digest)
    archive.with_suffix(".json").write_text(json.dumps(item["record"], indent=2, sort_keys=True) + "\n",
                                          encoding="utf-8")
    notes = ROOT / "projects" / key / "release-notes" / f"{tag}.md"
    summary = notes.read_text(encoding="utf-8").strip() if notes.exists() else f"{product} {tag}"
    (work / "notes.md").write_text(f"""{summary}

Extract the complete bundles from the available platform downloads below.

- macOS Universal AU and VST3 — `~/Library/Audio/Plug-Ins/Components/` and `~/Library/Audio/Plug-Ins/VST3/`
- Windows x64 VST3 — `C:\\Program Files\\Common Files\\VST3\\`

[Plugin source](https://github.com/{item['repo']}/tree/{item['sha']}) · [Suite source](https://github.com/{SUITE}/tree/{suite_sha}) · [Suite download index](https://github.com/{SUITE}/releases/latest)
""", encoding="utf-8")


def upload(folder, suite_version, manifest):
    plan = json.loads((folder / "plan.json").read_text(encoding="utf-8"))
    check_source(plan)
    version(suite_version)
    # Never pick up an old export when the build omitted a requested target.
    built = [Path(line).name for line in Path(manifest).read_text(encoding="utf-8").splitlines()]
    platform = plan["platform"]
    extensions = ("component", "vst3") if platform == "macos" else ("vst3",)
    expected = [f"{item['product']}.{ext}" for item in plan["plugins"] for ext in extensions]
    require(sorted(built) == sorted(expected), "Bundle manifest does not match the release selection.")
    dist = ROOT / "dist" / platform / suite_version / ("universal" if platform == "macos" else "VST3")
    for item in plan["plugins"]:
        package(item, dist, folder, plan["sha"], platform)
    check_source(plan)
    for item in plan["plugins"]:
        work = folder / item["key"]
        repo, tag = item["repo"], item["version"]
        archive = work / item["archive"]
        files = [archive, work / item["checksum"], archive.with_suffix(".json")]
        if "attach" in item:
            before = release_details(repo, tag)
            require(before["id"] == item["attach"] and before["draft"] == item["keep_draft"],
                    f"Release changed during the build: {repo} {tag}")
            verify_target(item, before)
            require(not set(uploaded(before)).intersection(f.name for f in files),
                    f"Assets appeared during the build: {repo} {tag}. Retry publication.")
            # No --clobber. Published files belonging to either platform are immutable here.
            run("gh", "release", "upload", tag, "-R", repo, *map(str, files))
        else:
            print(run("gh", "release", "create", tag, "-R", repo, "--draft", "--target", item["sha"],
                      "--title", f"{item['product']} {tag}", "--notes-file", str(work / "notes.md"), *map(str, files)))
        release = release_details(repo, tag)
        if "attach" not in item:
            require(release["draft"] and release["target_commitish"] == item["sha"],
                    f"Unexpected draft target for {repo}")
        require(release["tag_name"] == tag, f"Unexpected release tag for {repo}")
        item["id"] = release["id"]
        digests = {a["name"]: a.get("digest") for a in release["assets"] if a["state"] == "uploaded"}
        require(all(digests.get(f.name) == "sha256:" + hashlib.sha256(f.read_bytes()).hexdigest() for f in files),
                f"Check uploaded assets on {repo} {tag} before publishing.")
        item["downloads"] = uploaded(release)
        print(release["html_url"])
    if not plan["draft"]:
        public = list(plan["existing"])
        for item in plan["plugins"]:
            if item.get("keep_draft"):
                continue
            if "attach" not in item:
                # GitHub can assign an untagged-* name when a draft is edited without its tag.
                published = api(item["repo"], f"releases/{item['id']}",
                                {"tag_name": item["version"], "draft": False, "make_latest": "true"})
                require(not published["draft"] and published["tag_name"] == item["version"],
                        f"Check the published release on {item['repo']} before updating the suite index.")
            print(f"https://github.com/{item['repo']}/releases/download/{item['version']}/{item['archive']}")
            public.append(item)
        update_index(public)


if __name__ == "__main__":
    os.environ["GH_HOST"] = "github.com"
    os.environ["GH_PROMPT_DISABLED"] = "1"
    try:
        stage, location, *args = sys.argv[1:]
        if stage in ("prepare", "prepare-windows"):
            prepare(Path(location), args[0].lower() == "true", args[1:],
                    "windows" if stage == "prepare-windows" else "macos")
        elif stage == "upload":
            upload(Path(location), *args)
    except (ValueError, OSError, KeyError, subprocess.CalledProcessError) as error:
        sys.exit(f"Publication stopped: {error}")
