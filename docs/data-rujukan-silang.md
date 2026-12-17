# Data Rujukan Silang

Rujukan silang berasal dari [OpenBible.info Bible Cross References](https://openbible.info/labs/cross-references/)
dengan lisensi [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
Snapshot resmi 14 Desember 2026 mencakup **344.799** pasangan dari **29.364**
ayat sumber dalam 66 kitab. Data hanya berisi nomor rujukan dan skor, bukan teks
Alkitab atau kutipan ESV yang terlihat di situs penerbit. Atribusi dan checksum
lengkap tersedia di `data/CROSSREFS-NOTICE.txt`.

- Sumber tiap baris satu ayat. Tujuan bisa satu ayat atau rentang; 88.150 berupa
  rentang, termasuk 18 lintas kitab.
- Skor relevansi sumber dapat positif, nol, atau negatif. Skor bukan ukuran
  otoritas sebuah tafsir atau jaminan bahwa dua ayat mempunyai makna sama.
- Nomor mengikuti rujukan sumber dan mungkin tidak sama dengan penomoran suatu
  edisi. Edisi AGS tidak memuat Perjanjian Lama. Jangan isi yang hilang dengan
  ayat terdekat atau dengan edisi lain tanpa pilihan pengguna.
- Hasil pindah mengikuti teks edisi yang terpasang. Tidak ada unduhan saat
  pengguna membuka rujukan dari aplikasi.

## Menyiapkan data sumber

Butuh Python 3.10 atau lebih baru, tanpa paket tambahan. Jalankan dari repo:

```powershell
py -3 tools/prepare-crossrefs.py prepare
py -3 tools/prepare-crossrefs.py check
.\build-win.bat
```

Perintah pertama mengambil [ZIP resmi](https://a.openbible.info/data/cross-references.zip),
memeriksa checksum sumber dan hasil, lalu menyiapkan `data/crossrefs.tsv` serta
`data/CROSSREFS-NOTICE.txt`. `check` bekerja offline. Pembuat data tidak mengubah
file yang sudah ada. Bila sudah menyimpan ZIP snapshot resmi, jalankan
`py -3 tools/prepare-crossrefs.py prepare --archive PATH_KE_ZIP` tanpa internet.
Jika arsip resmi diperbarui dan checksum tidak cocok, periksa sumber, lisensi,
cakupan, dan checksum sebelum memindahkan pin; jangan sekadar mengganti angka.

Format TSV: tanpa header, UTF-8, LF, tiga kolom dipisahkan tab. Kolom pertama
adalah OSIS ayat sumber (`Book.chapter.verse`); kolom kedua OSIS ayat atau
rentang tujuan (`Book.chapter.verse-Book.chapter.verse`); kolom ketiga bilangan
bulat bertanda. Tidak ada perubahan nomor, urutan sumber, atau nilai skor.