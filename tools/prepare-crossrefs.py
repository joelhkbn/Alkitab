#!/usr/bin/env python3
"""Prepare the pinned OpenBible.info reference-only index (Python 3.10+)."""
import argparse
import hashlib
import io
from pathlib import Path
import re
from urllib.parse import urlsplit
from urllib.request import Request, urlopen
import zipfile

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "data"
URL = "https://a.openbible.info/data/cross-references.zip"
PAGE = "https://openbible.info/labs/cross-references/"
LICENSE = "https://creativecommons.org/licenses/by/4.0/"
ZIP_HASH = "ab02b3c0e5d53cdeafcf7328026dddfd75ca3be661f6e61d8e3bb26f940decd8"
RAW_HASH = "c450ed9d9afd87f08e53738fbe0c49bae47ab82596ff56e8488ad82d793f75e9"
TSV_HASH = "774cde3ab4578b6c316f27621c7a79e77bd9665108970f5c60c9dc84ad40db68"
HEADER = "From Verse\tTo Verse\tVotes\t#www.openbible.info CC-BY 2026-12-14"
VERSION = "2026-12-14"
MAX_ZIP = 4 * 1024 * 1024
MAX_TEXT = 12 * 1024 * 1024
ROW_COUNT, SOURCE_COUNT, BOOK_COUNT, RANGE_COUNT, CROSS_BOOK_COUNT = 344_799, 29_364, 66, 88_150, 18
BOOKS = set(
    ("Gen Exod Lev Num Deut Josh Judg Ruth 1Sam 2Sam 1Kgs 2Kgs 1Chr 2Chr "
     "Ezra Neh Esth Job Ps Prov Eccl Song Isa Jer Lam Ezek Dan Hos Joel Amos "
     "Obad Jonah Mic Nah Hab Zeph Hag Zech Mal Matt Mark Luke John Acts Rom "
     "1Cor 2Cor Gal Eph Phil Col 1Thess 2Thess 1Tim 2Tim Titus Phlm Heb Jas "
     "1Pet 2Pet 1John 2John 3John Jude Rev").split()
)
OSIS = re.compile(r"([A-Za-z0-9]+)\.([1-9][0-9]{0,2})\.([1-9][0-9]{0,2})")
VOTES = re.compile(r"-?[0-9]{1,4}")


def sha(data):
    return hashlib.sha256(data).hexdigest()


def notice():
    return (f"""RUJUKAN SILANG ALKITAB - OPENBIBLE.INFO
==========================================

Atribusi: OpenBible.info, Bible Cross References, snapshot {VERSION}.
Sumber penerbit: {PAGE}
Arsip sumber: {URL}
Lisensi data: Creative Commons Attribution 4.0 International (CC BY 4.0).
{LICENSE}

Berkas crossrefs.tsv berisi rujukan, rentang, dan skor, bukan teks ayat.
Tidak ada kutipan ESV dari halaman web penerbit yang disertakan.
Data utamanya berasal dari Treasury of Scripture Knowledge, dengan bobot
awal dari Topical Bible dan Twitter Bible Search menurut penerbit.

Pengubahan format: header arsip dibuang, baris memakai UTF-8 dan LF.
Rujukan OSIS, rentang, skor bertanda, dan urutan sumber tidak diubah.
Tidak ada dukungan atau afiliasi resmi yang dinyatakan oleh aplikasi ini.

Ruang lingkup: 344.799 pasangan, 29.364 ayat sumber tunggal, 66 kitab.
Ada 88.150 tujuan berupa rentang, termasuk 18 rentang lintas kitab.
Bobot -85 hingga 1.323 adalah sinyal relevansi dari sumber, bukan
penilaian teologis. Tidak setiap ayat atau edisi memiliki rujukan yang sama.

SHA-256 arsip sumber: {ZIP_HASH}
SHA-256 cross_references.txt: {RAW_HASH}
SHA-256 crossrefs.tsv: {TSV_HASH}
""").encode("utf-8")


def download():
    req = Request(URL, headers={"User-Agent": "Alkitab-Klasik-crossref-preparation/1"})
    with urlopen(req, timeout=30) as response:
        final = urlsplit(response.geturl())
        if final.scheme != "https" or final.hostname != "a.openbible.info":
            raise ValueError("Arsip mengarahkan ke domain yang tidak dikenali.")
        return limited(response, MAX_ZIP, "ZIP")


def limited(stream, maximum, label):
    data = stream.read(maximum + 1)
    if not data or len(data) > maximum:
        raise ValueError(f"Berkas {label} kosong atau melebihi batas ukuran.")
    return data


def book(ref):
    m = OSIS.fullmatch(ref)
    if not m or m[1] not in BOOKS:
        raise ValueError(f"Referensi OSIS tidak dikenal: {ref}")
    return m[1]


def verify(tsv):
    if sha(tsv) != TSV_HASH:
        raise ValueError("crossrefs.tsv: SHA-256 tidak cocok dengan snapshot.")
    locations, sources, unique_pairs = set(), set(), set()
    ranged = crossed = 0
    scores = []
    for index, line in enumerate(tsv.decode("utf-8").splitlines(), 1):
        s, t, vote = line.split("\t")
        if (s, t) in unique_pairs or not VOTES.fullmatch(vote):
            raise ValueError(f"Pasangan/skor tidak valid di baris {index}.")
        unique_pairs.add((s, t))
        sources.add(s)
        locations.add(book(s))
        endpoints = t.split("-")
        if not 1 <= len(endpoints) <= 2:
            raise ValueError(f"Rentang rujukan tidak valid di baris {index}.")
        endpoints = [book(ref) for ref in endpoints]
        locations.update(endpoints)
        if len(endpoints) == 2:
            ranged += 1
            crossed += endpoints[0] != endpoints[1]
        scores.append(int(vote))
    actual = len(unique_pairs), len(sources), len(locations), ranged, crossed
    if actual != (ROW_COUNT, SOURCE_COUNT, BOOK_COUNT, RANGE_COUNT, CROSS_BOOK_COUNT):
        raise ValueError("Cakupan atau jenis referensi tidak cocok dengan snapshot.")
    if min(scores) != -85 or max(scores) != 1323:
        raise ValueError("Skor rujukan tidak cocok dengan snapshot.")


def convert(source):
    if sha(source) != ZIP_HASH:
        raise ValueError(
            "SHA-256 ZIP resmi telah berubah. Tidak menggunakan data baru diam-diam; "
            "gunakan arsip snapshot dengan --archive atau tinjau ulang sumber dan atribusi."
        )
    with zipfile.ZipFile(io.BytesIO(source)) as archive:
        info = archive.getinfo("cross_references.txt")
        if info.file_size > MAX_TEXT:
            raise ValueError("Berkas cross_references.txt melebihi batas ukuran.")
        raw = archive.read(info)
    if sha(raw) != RAW_HASH:
        raise ValueError("SHA-256 cross_references.txt tidak cocok.")
    header, *rows = raw.decode("utf-8-sig").splitlines()
    if header != HEADER:
        raise ValueError("Header sumber tidak cocok dengan snapshot.")
    tsv = ("\n".join(rows) + "\n").encode("utf-8")
    verify(tsv)
    return tsv


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("prepare", "check"))
    parser.add_argument("--archive", type=Path, help="Pakai ZIP sumber yang sudah diunduh (mode prepare).")
    args = parser.parse_args()
    tsv_path, notice_path = DATA / "crossrefs.tsv", DATA / "CROSSREFS-NOTICE.txt"
    try:
        expected_notice = notice()
        if notice_path.exists() and notice_path.read_bytes() != expected_notice:
            raise ValueError("Catatan atribusi sudah ada tetapi berbeda; tidak ditimpa.")
        if args.mode == "check" or tsv_path.exists():
            if args.mode == "check" and (not tsv_path.is_file() or not notice_path.is_file()):
                raise ValueError("Dataset atau catatan atribusi belum ada. Jalankan prepare.")
            verify(tsv_path.read_bytes())
        else:
            if args.archive:
                with args.archive.open("rb") as stream:
                    source = limited(stream, MAX_ZIP, "ZIP")
            else:
                source = download()
            contents = convert(source)
            DATA.mkdir(parents=True, exist_ok=True)
            with tsv_path.open("xb") as output:
                output.write(contents)
        if args.mode == "prepare" and not notice_path.exists():
            with notice_path.open("xb") as output:
                output.write(expected_notice)
        print(f"OpenBible.info {VERSION}: {ROW_COUNT:,} rujukan, {BOOK_COUNT} kitab, SHA-256 cocok.")
        return 0
    except (OSError, ValueError, KeyError, zipfile.BadZipFile) as error:
        parser.exit(1, f"Gagal: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())