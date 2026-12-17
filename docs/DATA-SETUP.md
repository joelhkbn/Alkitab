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