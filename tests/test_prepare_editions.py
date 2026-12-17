"""Deterministic, offline source preparation tests with invented text."""
import contextlib
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
from urllib.error import URLError
import zipfile

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("prepare_editions", ROOT / "tools/prepare-editions.py")
TOOL = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(TOOL)


def vpl(module, lines):
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w") as archive:
        archive.writestr(module + "_vpl.txt", lines.encode("utf-8"))
    return buf.getvalue()


class PrepareEditionsTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.data = Path(temp.name)
        self.data.joinpath("NOTICES.txt").write_text("Synthetic test notice.", encoding="utf-8")
        self.received = {
            "ayt": json.dumps([{"book": 66, "chapter": 1, "verse": 1,
                                "text": "<t />Rusa \u201cA\u201d memakai pi\u00f1ata."}]).encode("utf-8"),
            "ags": vpl("indags", "REV 22:1 Teks buatan.\nREV 22:2 \nREV 22:3 Nomor tetap.\n"),
            "web": vpl("engwebp", "REV 22:1 Imaginary text.\n"),
        }
        self.expected = {
            "ayt": "Wahyu\t1\t1\tRusa \u201cA\u201d memakai pi\u00f1ata.\n",
            "ags": "Wahyu\t22\t1\tTeks buatan.\nWahyu\t22\t3\tNomor tetap.\n",
            "web": "Wahyu\t22\t1\tImaginary text.\n",
        }
        release = {
            name: (value.count("\n"), 1, hashlib.sha256(value.encode("utf-8")).hexdigest())
            for name, value in self.expected.items()
        }
        self.replace(TOOL, "DATA", self.data)
        self.replace(TOOL, "RELEASE", release)
        self.by_url = {url: key for key, url in TOOL.SOURCES.items()}
        self.requests = []

    def replace(self, obj, key, value):
        p = patch.object(obj, key, value)
        p.start()
        self.addCleanup(p.stop)

    def fetch(self, url):
        name = self.by_url[url]
        self.requests.append(name)
        return self.received[name]

    def invoke(self, option, download=None, *, fails=False):
        log, stderr = io.StringIO(), io.StringIO()
        with patch.object(sys, "argv", ["prepare-editions.py", option]), \
             patch.object(TOOL, "download", side_effect=download or self.fetch), \
             contextlib.redirect_stdout(log), contextlib.redirect_stderr(stderr):
            if fails:
                with self.assertRaises(SystemExit) as error:
                    TOOL.main()
                self.assertEqual(error.exception.code, 1)
            else:
                self.assertEqual(TOOL.main(), 0)
        return log.getvalue(), stderr.getvalue()

    def assert_empty(self):
        self.assertEqual(list(self.data.glob("*.tsv")), [])

    def test_verified_upstream_does_not_write(self):
        self.invoke("--verify-upstream")
        self.assertEqual(self.requests, ["ayt", "ags", "web"])
        self.assert_empty()

    def test_utf8_install_preserves_numbers_then_checks_offline(self):
        self.invoke("--prepare")
        for name, text in self.expected.items():
            self.assertEqual(self.data.joinpath(name + ".tsv").read_bytes(), text.encode("utf-8"))
        self.requests.clear()
        self.invoke("--check")
        self.assertEqual(self.requests, [])

    def test_network_failure_writes_nothing_and_retry_recovers(self):
        def fail_second(url):
            if self.by_url[url] == "ags":
                raise URLError("fake offline")
            return self.fetch(url)

        _, error = self.invoke("--prepare", fail_second, fails=True)
        self.assertIn("ags.tsv tidak bisa diunduh", error)
        self.assert_empty()
        self.invoke("--prepare")
        self.invoke("--check")

    def test_changed_upstream_checksum_blocks_all_new_files(self):
        self.received["web"] = vpl("engwebp", "REV 22:1 Different imaginary text.\n")
        _, error = self.invoke("--prepare", fails=True)
        self.assertIn("SHA-256", error)
        self.assertIn("web.tsv", error)
        self.assert_empty()

    def test_corrupt_existing_file_rejected_before_network_and_never_overwritten(self):
        file = self.data / "ags.tsv"
        file.write_bytes(b"do not overwrite this")
        _, error = self.invoke("--prepare", fails=True)
        self.assertIn("lokal tidak valid dan tidak ditimpa", error)
        self.assertEqual(file.read_bytes(), b"do not overwrite this")
        self.assertEqual(self.requests, [])
        self.assertFalse((self.data / "ayt.tsv").exists())

    def test_no_overwrite_even_if_file_appears_during_fetch(self):
        file = self.data / "ayt.tsv"

        def concurrent_write(url):
            if self.by_url[url] == "web":
                file.write_bytes(b"created during import")
            return self.fetch(url)

        _, error = self.invoke("--prepare", concurrent_write, fails=True)
        self.assertIn("muncul selama impor dan tidak ditimpa", error)
        self.assertEqual(file.read_bytes(), b"created during import")
        self.assertFalse((self.data / "ags.tsv").exists())

    def test_offline_check_tells_how_to_prepare_missing_edition(self):
        _, error = self.invoke("--check", fails=True)
        self.assertIn("ayt.tsv belum ada", error)
        self.assertIn("--prepare", error)
        self.assertEqual(self.requests, [])

    def test_retry_fetches_only_missing_files(self):
        self.data.joinpath("ayt.tsv").write_bytes(self.expected["ayt"].encode("utf-8"))
        digest_before = TOOL.digest(self.data.joinpath("ayt.tsv").read_bytes())
        self.invoke("--prepare")
        self.assertEqual(self.requests, ["ags", "web"])
        self.assertEqual(TOOL.digest(self.data.joinpath("ayt.tsv").read_bytes()), digest_before)


if __name__ == "__main__":
    unittest.main()