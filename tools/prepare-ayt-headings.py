#!/usr/bin/env python3
"""Prepare official headings for the pinned AYT corpus (Python 3.10+)."""
import argparse
import csv
import hashlib
import io
from pathlib import Path
from urllib.parse import urlsplit
from urllib.request import Request, urlopen

DATA = Path(__file__).resolve().parents[1] / "data"
COMMIT = "8ff5d79c5b0645d634ce6374a2cb0a56a8253cd5"
CSV_URL = f"https://raw.githubusercontent.com/sabdacode/ayt/{COMMIT}/csv/ayt.csv"
CSV_SHA = "57c878ab6ee8bdd1487b20dde4c043e1f09be73ba900e5dc3dec305a18d8338b"
AYT_SHA = "4b000375737913d66b33a2fc07f595817f363e548ae500abc1fa562f532622f1"
HEADINGS_SHA = "8f2020989bae796c52b5ec0e3ae72526f76bb4abe5b55c61e10a2b3ab6e1a584"
MAX_CSV = 12 * 1024 * 1024
ROWS, BOOKS, HEADINGS, MARKED = 31_102, 66, 2_603, 9
COLUMNS = ["id", "book", "abbr", "chapter", "verse", "text", "title"]


def sha(blob):
    return hashlib.sha256(blob).hexdigest()


def notice():
    return f"""JUDUL PERIKOP AYT - SUMBER DAN ATRIBUSI
==========================================

Alkitab Yang Terbuka (AYT), hak cipta teks © 2011–2024 YLSA-AYT
(Yayasan Lembaga SABDA). Dataset resmi https://github.com/sabdacode/ayt
dan ketentuan penerbit https://ayt.co/hakcipta
Sumber persis: {CSV_URL}

YLSA mengizinkan pemakaian/distribusi teks nonkomersial dan menyatakan
Creative Commons BY-NC-SA untuk turunan bentuk, format, media, alat, dan
sumber daya. Versi lisensi tidak dinyatakan pada halaman penerbit.
Berkas ayt-headings.tsv dipakai sesuai ketentuan penerbit tersebut.
Paket tidak memberi izin distribusi komersial atau izin atas merek AYT.
Aplikasi ini independen dan tidak menyatakan dukungan resmi penerbit.

Judul diambil dari kolom title CSV, dipasangkan dengan kitab, pasal, dan
ayat pembuka asli, lalu disimpan sebagai TSV UTF-8, LF, tanpa header.
Kata, tanda baca, dan markup <br/> judul tidak diubah. Nama kitab memakai
nama yang sama dengan edisi AYT di aplikasi. Ini judul AYT saja: tidak
ditambahkan ke AGS, WEB, atau demo. Tidak semua pasal memulai judul baru.
Berkas berisi 2.603 judul pada 66 kitab; tidak memuat teks ayat.

SHA-256 ayt.csv: {CSV_SHA}
SHA-256 ayt.tsv: {AYT_SHA}
SHA-256 ayt-headings.tsv: {HEADINGS_SHA}
""".encode("utf-8")


def limited(stream):
    contents = stream.read(MAX_CSV + 1)
    if not contents or len(contents) > MAX_CSV:
        raise ValueError("CSV kosong atau melebihi batas ukuran.")
    return contents


def download():
    req = Request(CSV_URL, headers={"User-Agent": "Alkitab-Klasik-AYT-headings/1"})
    with urlopen(req, timeout=30) as response:
        final = urlsplit(response.geturl())
        if final.scheme != "https" or final.hostname != "raw.githubusercontent.com":
            raise ValueError("CSV mengarahkan ke domain yang tidak dikenali.")
        return limited(response)


def edition_rows(blob):
    if sha(blob) != AYT_SHA:
        raise ValueError("ayt.tsv bukan snapshot pasangan. Lihat data/NOTICES.txt.")
    rows = [row.split("\t") for row in blob.decode("utf-8").splitlines()]
    if len(rows) != ROWS:
        raise ValueError("Jumlah ayat AYT tidak cocok.")
    return rows


def verify(blob, edition):
    if sha(blob) != HEADINGS_SHA:
        raise ValueError("ayt-headings.tsv tidak cocok dengan checksum resmi persiapan.")
    raw = [row.split("\t") for row in blob.decode("utf-8").splitlines()]
    anchors = {(book, chapter, verse) for book, chapter, verse, _ in edition}
    used = set()
    all_books = set()
    markup = 0
    for name, chapter, verse, title in raw:
        anchor = name, chapter, verse
        if anchor in used or anchor not in anchors or not title.strip():
            raise ValueError("Judul dobel, kosong, atau tidak punya jangkar di AYT.")
        if "<" in title.replace("<br/>", "") or ">" in title.replace("<br/>", ""):
            raise ValueError("Markup judul AYT tidak dikenal.")
        used.add(anchor)
        all_books.add(name)
        markup += "<br/>" in title
    if (len(used), len(all_books), markup) != (HEADINGS, BOOKS, MARKED):
        raise ValueError("Cakupan atau format judul tidak cocok dengan snapshot.")


def convert(blob, edition):
    if sha(blob) != CSV_SHA:
        raise ValueError("CSV sumber berubah. Jangan gunakan snapshot baru tanpa pemeriksaan.")
    reader = csv.DictReader(io.StringIO(blob.decode("utf-8-sig"), newline=""), strict=True)
    if reader.fieldnames != COLUMNS:
        raise ValueError("Kolom AYT CSV tidak sesuai.")
    headings = []
    names_by_num = {}
    for expected_id, (row, base) in enumerate(zip(reader, edition, strict=True), 1):
        name, chapter, verse, text = base
        if (row["id"], row["chapter"], row["verse"], row["text"].replace("<t />", "")) != (
            str(expected_id), chapter, verse, text
        ):
            raise ValueError(f"AYT CSV dan TSV tidak sejajar pada baris {expected_id}.")
        if names_by_num.setdefault(row["book"], name) != name:
            raise ValueError(f"Nama kitab tidak cocok pada baris {expected_id}.")
        title = row["title"]
        if title:
            if any(ord(char) < 32 for char in title):
                raise ValueError(f"Judul mengandung karakter kontrol di baris {expected_id}.")
            headings.append("\t".join((name, chapter, verse, title)))
    output = ("\n".join(headings) + "\n").encode("utf-8")
    verify(output, edition)
    return output


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("prepare", "check"))
    parser.add_argument("--csv", type=Path, help="Gunakan CSV resmi snapshot yang sudah diunduh.")
    args = parser.parse_args()
    corpus = DATA / "ayt.tsv"
    tsv_path = DATA / "ayt-headings.tsv"
    notice_path = DATA / "AYT-HEADINGS-NOTICE.txt"
    try:
        if not corpus.is_file():
            raise ValueError("ayt.tsv belum ada. Siapkan edisi AYT terlebih dulu.")
        edition = edition_rows(corpus.read_bytes())
        if notice_path.exists() and notice_path.read_bytes() != notice():
            raise ValueError("Catatan atribusi berbeda; tidak ditimpa.")
        if tsv_path.is_file():
            verify(tsv_path.read_bytes(), edition)
        elif args.mode == "check":
            raise ValueError("ayt-headings.tsv belum ada. Jalankan mode prepare.")
        else:
            if args.csv:
                with args.csv.open("rb") as stream:
                    source = limited(stream)
            else:
                source = download()
            headings = convert(source, edition)
            with tsv_path.open("xb") as output:
                output.write(headings)
        if not notice_path.exists():
            if args.mode == "check":
                raise ValueError("AYT-HEADINGS-NOTICE.txt belum ada. Jalankan mode prepare.")
            with notice_path.open("xb") as output:
                output.write(notice())
        print("AYT: 2.603 judul perikop, 66 kitab; SHA-256 dan atribusi cocok.")
        return 0
    except (OSError, ValueError, KeyError, csv.Error) as error:
        parser.exit(1, f"Gagal: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())