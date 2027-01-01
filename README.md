# Alkitab Klasik

Alkitab Klasik adalah aplikasi pembaca Alkitab offline untuk Windows (64-bit dan 32-bit). Tampilannya seperti aplikasi Windows klasik: daftar kitab dan pasal di kiri, teks ayat di kanan, dan pencarian di bawah.

Untuk siapa: siapa saja yang ingin membaca dan mempelajari Alkitab di komputer Windows tanpa akun dan tanpa internet.

**Unduh (rilis preview 0.1):** [GitHub Releases — v0.1-windows-preview](https://github.com/joelhkbn/Alkitab/releases/tag/v0.1-windows-preview) — pilih **ZIP offline x64** untuk Windows 64-bit atau **ZIP offline x86** untuk Windows 32-bit. EXE terpisah juga tersedia, tetapi butuh data dan aset dari paket lengkap.

## Cara pakai

1. Unduh ZIP yang sesuai, lalu ekstrak seluruh folder. Jangan pisahkan folder `data` dari EXE.
2. Buka `Alkitab-Klasik.exe`.
3. Baca **Panduan cepat** saat pertama dibuka, lalu klik **Mulai baca**. Panduan bisa dibuka lagi lewat **Info > Panduan cepat**.
4. Pilih edisi, kitab, dan pasal. Tekan `Ctrl+K` untuk mencari kata atau referensi (contoh: `Kej 1:3`).
5. Tekan `Ctrl+D` untuk menyimpan penanda ayat; buka **Tampilan > Daftar penanda** untuk kembali ke ayat tersimpan.

## Yang perlu diketahui

- **Offline.** Tidak perlu akun atau internet untuk membaca edisi yang sudah terpasang. Posisi baca, ukuran huruf, dan penanda disimpan di profil Windows.
- **Edisi dalam paket preview:** AYT (Indonesia, nonkomersial), AGS (Indonesia, draf Perjanjian Baru, CC BY-SA 4.0), dan WEB (Inggris, domain publik). TB dan TB2 tidak disertakan. Lisensi dan atribusi ada di [data/NOTICES.txt](data/NOTICES.txt).
- **Rilis preview, bukan build Windows 7 terverifikasi.** Versi x86 diuji lewat WOW64, bukan di Windows 32-bit terpisah. Build ini belum ditandatangani penerbit; kalau Windows menampilkan peringatan, jangan matikan fitur keamanan sistem.
- **Clone repo ini hanya membawa data demo sintetis, bukan teks Alkitab.** Untuk memuat edisi lengkap dari source, ikuti [docs/DATA-SETUP.md](docs/DATA-SETUP.md).
- Catatan studi, kamus, tafsiran, dan ilustrasi adalah bahan editorial proyek ini, bukan tafsir resmi penerbit atau rekonstruksi arkeologis. Peta memakai penanda perkiraan; garis penghubung bukan rute pasti.
- Panduan pengguna lengkap: [docs/panduan-pengguna.md](docs/panduan-pengguna.md).

<details>
<summary>Fitur lengkap: Perumpamaan, Kamus &amp; Tafsiran, Peta, Kartu Ayat, Ayat Terkait</summary>

- **Perumpamaan Yesus** (`Ctrl+Shift+P`, atau **Bahan > Perumpamaan Yesus**): 41 bahan studi berisi perumpamaan dan kiasan pendek. Bisa dicari dan disaring menurut Injil/tema. Setiap entri membedakan konteks historis, eksegesis, dan hermeneutika. 12 perumpamaan pilihan punya ilustrasi GPT Image. Semua catatan dan ilustrasi tersedia offline.
- **Kamus dan Tafsiran** (**Bahan > Kamus Alkitab** / **Tafsiran Alkitab**, atau klik kanan kata/ayat): 52 istilah dan 38 catatan awal PL/PB. Data belum mencakup semua istilah atau ayat. Catatan ditulis untuk proyek ini, bukan tafsir resmi penerbit.
- **Peta Alkitab** (`Ctrl+Shift+M`, **Bahan > Peta Alkitab**): atlas interaktif offline dengan 12 tampilan zaman dan 103 kisah bergambar. Gambar vektor cadangan tersedia bila berkas gambar hilang. Tanda tanya/lingkaran kosong menunjukkan perkiraan; garis putus-putus bukan rute pasti. Lihat [docs/ATLAS-BASE.md](docs/ATLAS-BASE.md).
- **Kartu Ayat** (klik kanan ayat > **Buat Kartu Ayat**, atau `Ctrl+Shift+G`): pratinjau dan PNG dibuat offline. Gaya awal Sketsa (9:16); tersedia gaya Terang, Klasik, Malam, Kertas Lawas, Catatan Stabilo, Serif Editorial, Ilustrasi Hangat, dan Buku Spiral. Rasio 16:9, 9:16, 1:1, 3:4, 4:3, 4:5, atau ukuran khusus. **Salin gambar** menyalin gambar utuh; tombol WhatsApp Web/Facebook/X menyalin gambar lalu membuka situsnya (butuh koneksi; aplikasi tidak mengunggah otomatis). Untuk Instagram, simpan PNG dulu. Edisi DEMO tidak bisa diekspor. Kartu memuat teks ayat dan atribusi edisi, bukan judul perikop.
- **Alat studi lain:** **Catatan Ayat**, **Daftar Ayat**, dan **Bandingkan Edisi** di menu Bahan; **Ayat Terkait** memakai data rujukan OpenBible.info (atribusi di `data/CROSSREFS-NOTICE.txt`; tidak ada di paket demo source); **Kumpulkan Rujukan** untuk memeriksa beberapa rujukan sekaligus. `Ctrl+H` membuka 10 lokasi terakhir; `Ctrl+Shift+D` membuka daftar penanda (maksimal 30 per edisi). **Tampilan > Mode Baca** menyembunyikan daftar kitab dan pasal.
- Judul perikop resmi AYT tampil sebelum ayat pembuka di panel bacaan; judul bukan kutipan ayat dan tidak diterapkan pada AGS, WEB, atau DEMO.

</details>

<details>
<summary>Build dari sumber, data edisi, dan QA</summary>

Jalankan `build-win.bat x64` (output `build`) atau `build-win.bat x86` (output `build-x86`). Pasang Visual Studio 2022 Build Tools dengan workload C++ desktop dan Windows SDK. Clone ini hanya membawa data demo sintetis; untuk edisi lengkap ikuti [docs/DATA-SETUP.md](docs/DATA-SETUP.md). Utilitas `package-preview.ps1` tidak mengambil data dari internet.

Data edisi: taruh file `ayt.tsv`, `ags.tsv`, atau `web.tsv` di folder `data` sebelum build atau di folder `data` di samping EXE. Format: UTF-8, tanpa header, empat kolom dipisahkan tab (kitab, pasal, ayat, teks). Sumber: [AYT](https://github.com/sabdacode/ayt) ([ketentuan](https://ayt.co/hakcipta), nonkomersial), [AGS](https://www.ebible.org/Scriptures/details.php?id=indags) (draf PB, CC BY-SA 4.0), [WEB](https://www.ebible.org/find/details.php?id=engwebp) (domain publik). Atribusi lengkap di [data/NOTICES.txt](data/NOTICES.txt); TB/TB2 tidak termasuk.

Tes: `tests/reader_tests.cpp` (C++17, tanpa edisi asli); `pwsh -NoProfile -File tests/run-qa.ps1` (tambahkan `-DemoOnly` untuk cek build sumber tanpa seluruh edisi; flag `-ReferenceTools`, `-AytHeadings`, `-VerseCards` untuk cakupan penuh). Lihat [docs/qa-checklist.md](docs/qa-checklist.md), [docs/reference-examples.md](docs/reference-examples.md), [docs/data-fitur.md](docs/data-fitur.md), dan [docs/UI-HIERARCHY.md](docs/UI-HIERARCHY.md).

</details>
