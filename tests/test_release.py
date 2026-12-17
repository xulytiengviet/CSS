"""Negative cases for the static release check. No program in the ZIP is run."""
from hashlib import sha256
from pathlib import Path
import shutil
import tempfile
import unittest
from zipfile import ZipFile

from tools.verify_release import ROOT, collect


class ReleaseTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.folder = Path(temp.name) / "downloads"
        shutil.copytree(ROOT / "downloads", self.folder)
        self.archives = {a: self.folder / f"CVNSS4-Windows-{a}.zip" for a in ("x86", "x64")}

    def refresh_manifest(self):
        entries = [f"{sha256(p.read_bytes()).hexdigest()}  {p.name}\n" for p in self.archives.values()]
        (self.folder / "SHA256SUMS.txt").write_text("".join(entries), encoding="ascii")

    def test_published(self):
        self.assertEqual(6, len(collect(self.folder)))

    def test_extra_member(self):
        with ZipFile(self.archives["x64"], "a") as z:
            z.writestr("extra.txt", "unexpected")
        self.refresh_manifest()
        with self.assertRaisesRegex(ValueError, "Unexpected ZIP entries"):
            collect(self.folder)

    def test_changed_binary(self):
        with self.archives["x86"].open("ab") as f:
            f.write(b"changed")
        with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
            collect(self.folder)

    def test_swapped_bitness(self):
        shutil.copyfile(self.archives["x86"], self.archives["x64"])
        self.refresh_manifest()
        with self.assertRaisesRegex(ValueError, "Wrong architecture"):
            collect(self.folder)

    def test_missing_embedded_dll(self):
        path = self.archives["x86"]
        with ZipFile(path) as z:
            exe = z.read("CVNSS4.exe")
        with ZipFile(path, "w") as z:
            z.writestr("CVNSS4.exe", exe.replace(b"CvnssCore.dll", b"missing__.dll"))
            z.writestr("Huongdan.txt", b"test")
        self.refresh_manifest()
        with self.assertRaisesRegex(ValueError, "Missing core resource"):
            collect(self.folder)
