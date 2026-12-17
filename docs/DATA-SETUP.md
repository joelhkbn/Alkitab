# Menyiapkan edisi dari source checkout

Repo hanya menyertakan teks demo sintetis. Untuk build lengkap, periksa dulu
[notices dan lisensi tiap edisi](../data/NOTICES.txt). AYT boleh dipakai dan
dibagikan nonkomersial; keberadaannya di repo kode tidak memberi izin komersial.
AGS adalah draf Perjanjian Baru. WEB adalah teks berbahasa Inggris.

Siapkan **Python 3.10 atau lebih baru**; tidak perlu memasang paket Python lain.
Untuk membangun aplikasinya di Windows, siapkan juga Visual Studio 2022 Build
Tools dengan workload **Desktop development with C++** dan Windows SDK.
Jalankan dari folder repo:

```powershell
py -3 tools/prepare-editions.py --prepare
py -3 tools/prepare-editions.py --check
.\build-win.bat
```

Jika `py` tidak tersedia, pakai `python` setelah memastikan
`python --version` menunjukkan versi 3.10 atau lebih baru. Jika Windows
membuka Microsoft Store atau melaporkan kegagalan dari `WindowsApps`, cek
`Get-Command py,python -All` di PowerShell dan gunakan path lengkap ke
`python.exe` yang benar-benar terpasang (misalnya
`& 'C:\path\ke\python.exe' tools/prepare-editions.py --prepare`).

`--prepare` mengambil teks dari GitHub resmi SABDA dan eBible.org, memeriksa
jumlah kitab/ayat serta checksum yang sama dengan catatan rilis, lalu mengisi
file TSV yang belum ada. File yang sudah ada tidak ditimpa. Python dan internet
hanya dipakai untuk penyiapan sumber; aplikasi yang sudah dibangun membaca
edisi lokal tanpa Python, jaringan, atau akun.

`--check` tidak perlu internet. `--verify-upstream` mengecek apakah sumber
resmi masih bisa menghasilkan tiga file rilis yang persis sama, tanpa menulis data.
Tes importer mandiri tanpa internet dan tanpa teks Alkitab asli bisa dijalankan
dengan `py -3 -B tests/test_prepare_editions.py -v`.

Kalau unduhan gagal, cek koneksi dan ulangi `--prepare`; file valid yang sudah
ada dilewati. Kalau muncul pesan checksum tidak cocok, jangan ganti angka
checksum supaya lolos. Untuk perbedaan sumber resmi, bandingkan isi dan tinjau
ulang ketentuan penerbit sebelum menyesuaikan catatan sumber. Untuk file lokal
yang rusak, cadangkan lalu pindahkan file yang disebutkan sebelum mengimpor ulang.
Opsi demo tetap bekerja tanpa tiga file sumber ini.

## Cakupan edisi dan nomor ayat

- **AYT (Alkitab Yang Terbuka):** bahasa Indonesia, 66 kitab (PL dan PB),
  31.102 ayat berteks.
- **AGS (Alkitab Gratis untuk Semua):** bahasa Indonesia, draf Perjanjian Baru,
  27 kitab dan 7.942 ayat berteks.
- **WEB (World English Bible, edisi WEBP):** teks bahasa Inggris, 66 kitab
  (PL dan PB) dan 31.098 ayat berteks. Nama kitab di antarmuka tetap bahasa Indonesia.

Nomor ayat mengikuti masing-masing edisi, bukan penomoran tunggal. Contohnya,
Yohanes 5:4 ada di AYT tetapi slot nomor itu kosong di sumber AGS.
WEB mempunyai Roma 14:24–26, sedangkan pada bagian penutup Roma AYT
memakai 16:25–27. Rujukan dengan nomor yang sama belum tentu merujuk
ke bagian yang sama di semua edisi.

Importer tidak membuat ayat baru dari slot kosong: 17 di sumber AGS dan 5
di sumber WEB. Slot kosong tidak ditampilkan, dan ayat sesudahnya tetap
memegang nomor asli. Jadi, sebuah nomor yang tidak tersedia bukan dengan
sendirinya tanda unduhan rusak. Jika kitab/pasal yang semestinya tersedia
tidak muncul atau teks terasa tidak lengkap, jalankan pemeriksaan
checksum `--check` untuk memastikan file lokal sesuai dengan versi rilis.
