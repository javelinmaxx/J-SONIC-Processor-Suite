"""Offline publication regression tests. No network or GitHub token required."""
import base64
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

spec = importlib.util.spec_from_file_location("publisher", Path(__file__).with_name("publish-plugins.py"))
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
        self.assets = {}
        self.manifest = {"schema": 1, "releases": []}
        self.dirty = False
        self.bad_digest = False
        self.pushed = True
        self.has_tag = False
        self.history = []
        self.wrong_tag = False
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
            bundle = self.folder / f"dist/windows/0.8.5/VST3/{name}.vst3/Contents"
            (bundle / "Resources").mkdir(parents=True)
            (bundle / "Resources/moduleinfo.json").write_text(
                '{"Name": "' + name + '", "Version": "0.8.6",}')
            (bundle / "x86_64-win").mkdir()
            (bundle / "x86_64-win" / f"{name}.vst3").write_bytes(
                b"MZ" + bytes(58) + (64).to_bytes(4, "little") + b"PE\0\0\x64\x86")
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
            return (cwd.name if cwd != self.folder else "f" * 40) if cwd else args[-1].split("/")[-1]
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
            if args[2] == "download":
                return self.assets[args[args.index("--pattern")+1]]
            if args[2] == "view":
                return f"https://api.github.com/repos/{repo}/releases/2"
            self.assertIn(args[2], ("create", "upload"))
            assets = []
            for file in map(Path, args[-3:]):
                if file.suffix == ".json":
                    self.assets[file.name] = file.read_text()
                digest = hashlib.sha256(file.read_bytes()).hexdigest()
                assets.append(dict(name=file.name, state="uploaded", browser_download_url=file.name,
                                   digest="bad" if self.bad_digest else "sha256:"+digest))
            if args[2] == "upload":
                self.assertNotIn("--clobber", args)
                existing = self.releases[repo]["assets"]
                self.assertFalse(set(pub.uploaded(self.releases[repo])) & {a["name"] for a in assets})
                existing.extend(assets)
                return ""
            self.assertIn("--draft", args)
            self.releases[repo] = dict(id=2, tag_name=args[3], draft=True,
                target_commitish=args[args.index("--target")+1], assets=assets, html_url=repo)
            return repo
        self.assertEqual(args[:2], ("gh", "api"))
        _, owner, project, endpoint = args[2].split("/", 3)
        if endpoint.startswith("contents/manifest.json"):
            if data:
                request = json.loads(data)
                self.assertEqual(request["branch"], "release-manifests")
                self.manifest = json.loads(base64.b64decode(request["content"]))
                return "{}"
            return json.dumps(dict(sha="abc", content=base64.b64encode(json.dumps(self.manifest).encode()).decode()))
        if endpoint.startswith("compare/"):
            commit = endpoint.split("/")[1].split("...")[0]
            return json.dumps({"merge_base_commit": {"sha": commit if self.pushed else "other"}})
        release = self.index if project == "J-SONIC-Processor-Suite" else self.releases[owner+"/"+project]
        if endpoint.startswith("commits/"):
            return json.dumps({"sha": "wrong" if self.wrong_tag else release["target_commitish"]})
        if data:
            self.assertEqual(args[3:], ("--method", "PATCH", "--input", "-"))
            patch_data = json.loads(data)
            if release.get("draft"):
                self.assertEqual(patch_data["tag_name"], release["tag_name"])
            release.update(patch_data)
        return json.dumps(release)

    def upload(self):
        manifest = self.folder / "bundles-Release.txt"
        keys = (self.folder / "pending").read_text().split(";")
        platform = json.loads((self.folder / "plan.json").read_text())["platform"]
        formats = ("component", "vst3") if platform == "macos" else ("vst3",)
        manifest.write_text("".join(f"/build/Test {key}.{ext}\n" for key in keys for ext in formats))
        pub.upload(self.folder, "0.8.5", manifest)

    def add_second_platform(self, first, second):
        pub.prepare(self.folder, False, ["Tan"], first)
        self.upload()
        release = next(iter(self.releases.values()))
        original = list(release["assets"])
        self.history = [dict(tag_name="0.8.6", draft=False, prerelease=False)]
        self.wrong_tag = True
        with self.assertRaisesRegex(ValueError, "different source"):
            pub.prepare(self.folder, False, ["Tan"], second)
        self.wrong_tag = False
        (self.folder / "Tan").rename(self.folder / "first")
        pub.prepare(self.folder, False, ["Tan"], second)
        self.upload()
        self.assertEqual(original, release["assets"][:3])
        self.assertEqual(len(release["assets"]), 6)
        self.assertFalse(release["draft"])
        rows = self.manifest["releases"]
        self.assertEqual([r["platform"] for r in rows], ["macos", "windows"])
        for row in rows:
            self.assertEqual(row["suite_commit"], "f" * 40)
            self.assertEqual(row["source_commit"], "Tan")
            self.assertTrue(row["url"].endswith(".zip"))
            self.assertRegex(row["sha256"], "^[0-9a-f]{64}$")
        with self.assertRaisesRegex(ValueError, "Conflicting"):
            pub.merge_manifest(self.manifest, [dict(rows[0], sha256="0"*64)])
        body = self.index["body"]
        self.assertIn("Windows-x64-VST3.zip", body)
        self.assertIn("macOS-universal-AU-VST3.zip", body)
        self.assertTrue(body.endswith(ORIGINAL))
        pub.prepare(self.folder, False, ["Tan"], second)
        self.assertEqual((self.folder / "pending").read_text(), "")
        self.assertEqual(self.index["body"], body)
        win = next(self.folder.glob("*/J-Sonic-*-Windows-x64-VST3.zip"))
        with zipfile.ZipFile(win) as z:
            self.assertIn("Test Tan.vst3/Contents/x86_64-win/Test Tan.vst3", z.namelist())

    def test_mac_then_windows(self):
        self.add_second_platform("macos", "windows")

    def test_windows_then_mac(self):
        self.add_second_platform("windows", "macos")

    def test_staggered_upgrade_from_mac_only_index(self):
        root = "https://github.com/javelinmaxx/J-SONIC-Tan/releases"
        mac = f"{root}/download/0.8.6/J-Sonic-Tan-0.8.6-macOS-universal-AU-VST3.zip"
        old = (f"<!-- J-SONIC macOS updates -->\n| [Tan]({root}/tag/0.8.6) | 0.8.6 | [AU + VST3]({mac}) |\n"
               "| Tan | 0.8.6 |\n<!-- /J-SONIC macOS updates -->\n\n" + ORIGINAL)
        item = dict(key="Tan", version="0.8.7", repo="javelinmaxx/J-SONIC-Tan",
                    archive="J-Sonic-Tan-0.8.7-Windows-x64-VST3.zip")
        updated = pub.index_body(old, [item])
        self.assertIn(mac, updated)
        self.assertIn(item["archive"], updated)
        self.assertIn("| Tan | 0.8.7 |", updated)
        self.assertTrue(updated.endswith(ORIGINAL))
        self.assertEqual(pub.index_body(updated, [item]), updated)

    def test_recheck_tag_after_build(self):
        pub.prepare(self.folder, False, ["Tan"])
        self.upload()
        (self.folder / "Tan").rename(self.folder / "first")
        self.history = [dict(tag_name="0.8.6", draft=False, prerelease=False)]
        pub.prepare(self.folder, False, ["Tan"], "windows")
        self.wrong_tag = True
        with self.assertRaisesRegex(ValueError, "different source"):
            self.upload()
        self.assertEqual(len(next(iter(self.releases.values()))["assets"]), 3)

    def test_recover_manifest_and_reject_changed_download(self):
        pub.prepare(self.folder, False, ["Tan"], "windows")
        self.upload()
        original = self.manifest
        self.manifest = {"schema": 1, "releases": []}
        self.history = [dict(tag_name="0.8.6", draft=False, prerelease=False)]
        pub.prepare(self.folder, False, ["Tan"], "windows")
        self.assertEqual(self.manifest, original)
        next(iter(self.releases.values()))["assets"][0]["digest"] = "sha256:" + "0" * 64
        with self.assertRaisesRegex(ValueError, "Invalid published manifest"):
            pub.prepare(self.folder, False, ["Tan"], "windows")

    def test_windows_wrong_architecture(self):
        pub.prepare(self.folder, False, ["Tan"], "windows")
        binary = next(self.folder.glob("dist/windows/*/VST3/Test Tan.vst3/Contents/x86_64-win/*.vst3"))
        binary.write_bytes(binary.read_bytes()[:-2] + bytes(2))
        with self.assertRaisesRegex(ValueError, "x64"):
            self.upload()
        self.assertFalse(self.releases)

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

        self.assertEqual(self.manifest["releases"], [])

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
