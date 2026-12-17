#!/usr/bin/env python3
"""Prepare the three licensed corpora for a source checkout (Python 3.10+)."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import re
from urllib.parse import urlsplit
from urllib.request import Request, urlopen
import zipfile

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "data"
MAX_DOWNLOAD = 24 * 1024 * 1024
BOOKS = (
    "Kejadian|Keluaran|Imamat|Bilangan|Ulangan|Yosua|Hakim-Hakim|Rut|"
    "1 Samuel|2 Samuel|1 Raja-Raja|2 Raja-Raja|1 Tawarikh|2 Tawarikh|Ezra|"
    "Nehemia|Ester|Ayub|Mazmur|Amsal|Pengkhotbah|Kidung Agung|Yesaya|"
    "Yeremia|Ratapan|Yehezkiel|Daniel|Hosea|Yoel|Amos|Obaja|Yunus|"
    "Mikha|Nahum|Habakuk|Zefanya|Hagai|Zakharia|Maleakhi|Matius|Markus|"
    "Lukas|Yohanes|Kisah Para Rasul|Roma|1 Korintus|2 Korintus|Galatia|"
    "Efesus|Filipi|Kolose|1 Tesalonika|2 Tesalonika|1 Timotius|2 Timotius|"
    "Titus|Filemon|Ibrani|Yakobus|1 Petrus|2 Petrus|1 Yohanes|2 Yohanes|"
    "3 Yohanes|Yudas|Wahyu"
).split("|")
CODES = (
    "GEN EXO LEV NUM DEU JOS JDG RUT 1SA 2SA 1KI 2KI 1CH 2CH EZR NEH "
    "EST JOB PSA PRO ECC SOL ISA JER LAM EZE DAN HOS JOE AMO OBA JON MIC "
    "NAH HAB ZEP HAG ZEC MAL MAT MAR LUK JOH ACT ROM 1CO 2CO GAL EPH PHI "
    "COL 1TH 2TH 1TI 2TI TIT PHM HEB JAM 1PE 2PE 1JO 2JO 3JO JUD REV"
).split()
NAMES = dict(zip(CODES, BOOKS))
SOURCES = {
    "ayt": (
        "https://raw.githubusercontent.com/sabdacode/ayt/"
        "8ff5d79c5b0645d634ce6374a2cb0a56a8253cd5/json/ayt.json"
    ),
    "ags": "https://ebible.org/Scriptures/indags_vpl.zip",
    "web": "https://ebible.org/Scriptures/engwebp_vpl.zip",
}
MODULES = {"ags": "indags", "web": "engwebp"}
RELEASE = {
    "ayt": (31102, 66, "4b000375737913d66b33a2fc07f595817f363e548ae500abc1fa562f532622f1"),
    "ags": (7942, 27, "9c39bb581ee9e77abaa46312a7f8614c21cc0aaf127317bffc6eba2618a18bfb"),
    "web": (31098, 66, "6f073cfacd5fc48b776292aa92e7ab3026be76dfd06b3ba8b3611dd759e84bd6"),
}
VPL = re.compile(r"(\w+) (\d+):(\d+) (.*)")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def download(url):
    req = Request(url, headers={"User-Agent": "Alkitab-Klasik-data-preparation/1"})
    with urlopen(req, timeout=30) as response:
        final = urlsplit(response.geturl())
        if final.scheme != "https" or final.hostname not in {
            "raw.githubusercontent.com", "ebible.org", "www.ebible.org"
        }:
            raise ValueError(f"Sumber mengarahkan ke domain yang tidak dikenali: {final.hostname}")
        data = response.read(MAX_DOWNLOAD + 1)
    if not data or len(data) > MAX_DOWNLOAD:
        raise ValueError("Unduhan kosong atau melebihi batas ukuran.")
    return data


def convert(edition, data):
    if edition == "ayt":
        rows = []
        for record in json.loads(data):
            book_number = int(record["book"])
            if not 1 <= book_number <= len(BOOKS):
                raise ValueError("Nomor kitab AYT tidak dikenal.")
            rows.append((
                BOOKS[book_number - 1],
                int(record["chapter"]),
                int(record["verse"]),
                record["text"].replace("<t />", ""),
            ))
    else:
        with zipfile.ZipFile(io.BytesIO(data)) as archive:
            info = archive.getinfo(MODULES[edition] + "_vpl.txt")
            if info.file_size > MAX_DOWNLOAD:
                raise ValueError("Berkas teks di dalam ZIP melebihi batas ukuran.")
            lines = archive.read(info).decode("utf-8-sig").splitlines()
        rows = []
        for index, row in enumerate(lines, 1):
            match = VPL.fullmatch(row)
            if not match:
                raise ValueError(f"Baris VPL {index} tidak valid.")
            book, chapter, verse, verse_text = match.groups()
            if verse_text.strip():
                rows.append((NAMES[book], int(chapter), int(verse), verse_text.strip()))
    return "".join(f"{b}\t{c}\t{v}\t{t}\n" for b, c, v, t in rows).encode("utf-8")


def verify(edition, data):
    expected_count, book_count, checksum = RELEASE[edition]
    if digest(data) != checksum:
        raise ValueError(f"{edition}: SHA-256 tidak cocok; periksa sumber dan NOTICES.txt.")
    books, keys = {}, set()
    for index, line in enumerate(data.decode("utf-8").split("\n")[:-1], 1):
        book, chapter, verse, body = line.split("\t")
        key = (book, int(chapter), int(verse))
        if book not in BOOKS or min(key[1:]) < 1 or not body.strip() or key in keys:
            raise ValueError(f"{edition}: ayat atau rujukan tak valid di baris {index}.")
        keys.add(key)
        books[book] = True
    expected_books = BOOKS[-book_count:]
    if len(keys) != expected_count or list(books) != expected_books:
        raise ValueError(f"{edition}: jumlah/urutan kitab dan ayat tidak sesuai.")
    print(f"{edition}: {len(keys):,} ayat, {len(books)} kitab, SHA-256 cocok.", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group(required=True)
    modes.add_argument("--check", action="store_true", help="Periksa tiga TSV lokal tanpa internet.")
    modes.add_argument("--verify-upstream", action="store_true", help="Uji sumber tanpa menulis TSV.")
    modes.add_argument("--prepare", action="store_true", help="Unduh dan buat hanya TSV yang belum ada.")
    args = parser.parse_args()
    try:
        if not (DATA / "NOTICES.txt").is_file():
            raise ValueError("data/NOTICES.txt wajib ada; gunakan checkout yang lengkap.")
        to_fetch = {}
        for name, url in SOURCES.items():
            path = DATA / (name + ".tsv")
            if args.verify_upstream:
                to_fetch[name] = (path, url)
            elif path.exists():
                try:
                    verify(name, path.read_bytes())
                except (OSError, ValueError) as error:
                    raise ValueError(
                        f"{path.name} lokal tidak valid dan tidak ditimpa. "
                        f"Cadangkan lalu pindahkan jika ingin impor ulang. ({error})"
                    ) from error
            elif args.check:
                raise ValueError(f"{path.name} belum ada. Jalankan --prepare saat ada internet.")
            else:
                to_fetch[name] = (path, url)

        pending = {}
        for name, (path, url) in to_fetch.items():
            print(f"Mengambil {name} dari sumber resmi...", flush=True)
            try:
                contents = convert(name, download(url))
                verify(name, contents)
            except OSError as error:
                raise ValueError(
                    f"{path.name} tidak bisa diunduh. Periksa koneksi lalu coba lagi; "
                    f"belum ada TSV baru yang ditulis. ({error})"
                ) from error
            except (ValueError, KeyError, zipfile.BadZipFile) as error:
                raise ValueError(
                    f"Sumber {path.name} tidak cocok dengan rilis. Periksa NOTICES.txt; "
                    f"belum ada TSV baru yang ditulis. ({error})"
                ) from error
            pending[path] = contents

        if args.prepare:
            # All candidates passed before writing; exclusive creation cannot overwrite another file.
            for path, contents in pending.items():
                try:
                    with path.open("xb") as output:
                        output.write(contents)
                except FileExistsError as error:
                    raise ValueError(
                        f"{path.name} muncul selama impor dan tidak ditimpa. "
                        "Jalankan --check untuk memeriksa file yang ada."
                    ) from error
                print(f"Disiapkan: {path.name}")
        return 0
    except (OSError, ValueError, KeyError, zipfile.BadZipFile) as error:
        parser.exit(1, f"Gagal: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())