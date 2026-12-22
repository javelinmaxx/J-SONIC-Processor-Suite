"""Offline publication regression tests. No network or GitHub token required."""
import hashlib
import importlib.util
import json
from pathlib import Path
import plistlib
import subprocess
import tempfile
import unittest
import zipfile
from unittest.mock import patch

spec = importlib.util.spec_from_file_location("publisher", Path(__file__).with_name("publish-macos.py"))
pub = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pub)
ORIGINAL = "## Downloads\n[Windows](existing.zip)\n\n| Tan | 0.8.5 |\n"
KEYS = ["Tan", "ANG"]


class Publication(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)
        self.start_patch("ROOT", self.folder)
        self.start_patch("run", self.command)
        self.releases = {}
        self.dirty = False
        self.bad_digest = False
        self.pushed = True
        self.has_tag = False
        self.history = []
        self.index = dict(id=1, tag_name="0.8.5", body=ORIGINAL, html_url="suite")
        projects = self.folder / "projects"
        projects.mkdir()
        self.dist = self.folder / "dist/macos/0.8.5/universal"
        versions = []
        for key in KEYS:
            path = projects / key
            (path / ".git").mkdir(parents=True)
            name = "Test " + key
            (path / "CMakeLists.txt").write_text(f'    PRODUCT_NAME "{name}"\n')
            versions.append(f'set(J_SONIC_VERSION_{key} "0.8.6")')
            for fmt, ext in [("AU", "component"), ("VST3", "vst3")]:
                contents = self.dist / fmt / f"{name}.{ext}/Contents"
                binary = contents / "MacOS" / name
                binary.parent.mkdir(parents=True)
                binary.write_text("universal")
                binary.chmod(0o755)
                (contents / "Info.plist").write_bytes(plistlib.dumps({
                    "CFBundleExecutable": name, "CFBundleShortVersionString": "0.8.6"}))
        (projects / "PluginVersion.cmake").write_text("\n".join(versions))

    def start_patch(self, attr, value):
        mock = patch.object(pub, attr, value)
        mock.start()
        self.addCleanup(mock.stop)

    def command(self, *args, cwd=None, data=None):
        if args[:2] == ("git", "config"):
            key = args[-1].split("/")[-1].split(".")[0]
            return f"https://github.com/javelinmaxx/J-SONIC-{key}.git"
        if args[:2] == ("git", "status"):
            return " M tracked" if self.dirty else ""
        if args[:2] == ("git", "rev-parse"):
            return (cwd.name if cwd != self.folder else "suite") if cwd else args[-1].split("/")[-1]
        if args[:2] == ("git", "ls-remote"):
            return "existing" if self.has_tag else ""
        if args[0] == "lipo":
            self.assertEqual(args[2:], ("-verify_arch", "arm64", "x86_64"))
            if Path(args[1]).read_text() != "universal":
                raise subprocess.CalledProcessError(1, args)
            return ""
        if args[:2] == ("gh", "auth"):
            return ""
        if args[:3] == ("gh", "api", "--paginate"):
            return "\n".join(json.dumps(r) for r in self.history)
        if args[:2] == ("gh", "release"):
            repo = args[args.index("-R")+1]
            if args[2] == "view":
                return f"https://api.github.com/repos/{repo}/releases/2"
            self.assertEqual(args[2], "create")
            self.assertIn("--draft", args)
            assets = []
            for file in map(Path, args[-2:]):
                digest = hashlib.sha256(file.read_bytes()).hexdigest()
                assets.append(dict(name=file.name, state="uploaded", browser_download_url=file.name,
                                   digest="bad" if self.bad_digest else "sha256:"+digest))
            self.releases[repo] = dict(id=2, tag_name=args[3], draft=True,
                target_commitish=args[args.index("--target")+1], assets=assets, html_url=repo)
            return repo
        self.assertEqual(args[:2], ("gh", "api"))
        _, owner, project, endpoint = args[2].split("/", 3)
        if endpoint.startswith("compare/"):
            commit = endpoint.split("/")[1].split("...")[0]
            return json.dumps({"merge_base_commit": {"sha": commit if self.pushed else "other"}})
        release = self.index if project == "J-SONIC-Processor-Suite" else self.releases[owner+"/"+project]
        if data:
            self.assertEqual(args[3:], ("--method", "PATCH", "--input", "-"))
            release.update(json.loads(data))
        return json.dumps(release)

    def upload(self):
        manifest = self.folder / "bundles-Release.txt"
        keys = (self.folder / "pending").read_text().split(";")
        manifest.write_text("".join(f"/build/Test {key}.{ext}\n" for key in keys
                                    for ext in ("component", "vst3")))
        pub.upload(self.folder, "0.8.5", manifest)

    def test_partial_build_cannot_publish_stale_exports(self):
        pub.prepare(self.folder, False, KEYS)
        manifest = self.folder / "bundles-Release.txt"
        manifest.write_text("/build/Test ANG.vst3\n")
        with self.assertRaisesRegex(ValueError, "manifest"):
            pub.upload(self.folder, "0.8.5", manifest)
        self.assertFalse(self.releases)

    def test_independent_versions_and_index(self):
        pub.prepare(self.folder, False, KEYS)
        self.upload()
        self.assertEqual(len(self.releases), 2)
        self.assertTrue(all(not r["draft"] for r in self.releases.values()))
        body = self.index["body"]
        self.assertTrue(body.endswith(ORIGINAL))
        self.assertLess(body.index("| Tan | 0.8.6 |"), body.index("| Tan | 0.8.5 |"))
        for key in KEYS:
            archive, = (self.folder/key).glob("*.zip")
            self.assertIn(archive.name, body)
            with zipfile.ZipFile(archive) as z:
                self.assertEqual(len(z.namelist()), 4)
                self.assertTrue(all(key in path for path in z.namelist()))
        self.history = [dict(tag_name="0.8.6", draft=False, prerelease=False)]
        self.index["body"] = ORIGINAL
        pub.prepare(self.folder, False, KEYS)
        self.assertEqual((self.folder/"pending").read_text(), "")
        self.assertEqual(self.index["body"], body)
        pub.prepare(self.folder, False, ["Tan"])
        self.assertEqual(self.index["body"], body)

    def test_drafts(self):
        pub.prepare(self.folder, True, ["Tan"])
        self.upload()
        self.assertTrue(next(iter(self.releases.values()))["draft"])
        self.assertEqual(self.index["body"], ORIGINAL)

    def test_bad_upload_is_never_published(self):
        self.bad_digest = True
        pub.prepare(self.folder, False, KEYS)
        with self.assertRaisesRegex(ValueError, "uploaded assets"):
            self.upload()
        self.assertTrue(next(iter(self.releases.values()))["draft"])
        self.assertEqual(self.index["body"], ORIGINAL)

    def test_validate_all_before_uploading(self):
        pub.prepare(self.folder, False, KEYS)
        (self.dist/"AU/Test ANG.component/Contents/MacOS/Test ANG").write_text("arm64")
        with self.assertRaises(subprocess.CalledProcessError):
            self.upload()
        self.assertFalse(self.releases)

    def test_source_and_tag_guards(self):
        self.dirty = True
        with self.assertRaisesRegex(ValueError, "local changes"):
            pub.prepare(self.folder, False, KEYS)
        self.dirty = False
        self.pushed = False
        with self.assertRaisesRegex(ValueError, "Push the suite"):
            pub.prepare(self.folder, False, KEYS)
        self.pushed = True
        self.has_tag = True
        with self.assertRaisesRegex(ValueError, "already has tag"):
            pub.prepare(self.folder, False, KEYS)
        self.assertFalse(self.releases)


if __name__ == "__main__":
    unittest.main()
