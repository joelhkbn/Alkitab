# Alkitab Klasik

Pembaca Alkitab desktop Windows x64 dan x86 berbasis C++17 dan Win32. Tata letaknya mengikuti aplikasi Windows klasik: daftar kitab dan pasal di kiri, panel ayat di kanan, dan pencarian di bawah. Tidak perlu akun atau jaringan untuk membaca edisi yang sudah tersedia.

[Baca panduan pengguna lengkap](docs/panduan-pengguna.md) untuk mengikuti alur baca, studi, peta, dan Kartu Ayat.

## Panduan cepat

Panduan muncul ketika aplikasi dibuka. Centang **Jangan tampilkan lagi**
lalu klik **Mulai baca** untuk melewatinya di pembukaan berikutnya.
Buka **Info > Panduan cepat** kapan saja untuk membacanya lagi atau
membatalkan pilihan itu. Menutup dengan X atau Esc tidak mengubah pilihan.
Menjalankan dengan `--no-guide` hanya melewati panduan untuk sesi tersebut.

## Perumpamaan Yesus

Klik **Perumpamaan** di toolbar, pilih **Bahan > Perumpamaan Yesus**, atau tekan **Ctrl+Shift+P**. Jendela terpisah ini berisi 41 bahan studi: perumpamaan dan beberapa kiasan pendek. Cari kata atau saring menurut Injil dan tema. Setiap entri membedakan **konteks historis**, **eksegesis** (apa yang sedang dikerjakan teks), dan **hermeneutika** (cara membawa maksud teks ke konteks sekarang). Pilih rujukan utama atau teks sejajar, lalu tekan **Buka ayat** untuk pindah ke awal rujukan di edisi aktif. **Tutup** tidak mengubah posisi baca.

Untuk 12 perumpamaan pilihan, ilustrasi GPT Image tampil bersama pintasan bagian. Klik **Konteks historis**, **Eksegesis**, atau **Hermeneutika** untuk melompat di halaman yang sama. Saat jendela dipersempit, ilustrasi dan pintasan ditumpuk. Entri tanpa ilustrasi langsung menampilkan catatan tanpa menyisakan panel kosong. Seluruh catatan studi dan ilustrasi yang disertakan tersedia offline. Catatan adalah bahan studi editorial, bukan teks Alkitab atau tafsir resmi penerbit. Untuk teks AYT dari Yayasan Lembaga SABDA dan ketentuan lisensinya, lihat [pemberitahuan sumber](data/NOTICES.txt).

## Kamus dan Tafsiran

Buka **Bahan > Kamus Alkitab** untuk menelusuri 52 istilah, nama, atau kebiasaan, serta **Bahan > Tafsiran Alkitab** untuk mencari 38 catatan awal PL dan PB. Di pembaca, klik kanan pada kata lalu pilih **Definisi**, atau klik kanan pada ayat lalu pilih **Tafsiran ayat ini**. Kamus tidak mengganti kata yang tak ditemukan dengan kata yang kebetulan mirip. Tafsiran hanya menampilkan catatan yang mencakup ayat itu. Pilih **Semua** untuk beralih ke pencarian umum.

**Buka ayat** membuka rujukan di edisi aktif. **Tutup** tidak mengubah posisi baca. Data dapat digunakan tanpa internet dan belum mencakup semua istilah atau ayat. Catatan ditulis untuk proyek ini dan bukan tafsir resmi penerbit Alkitab. [Pedoman pengaturan tampilan](docs/UI-HIERARCHY.md).

## Peta Alkitab

**Bahan > Peta Alkitab** (Ctrl+Shift+M) membuka atlas interaktif tanpa koneksi internet. Pilih zaman, lalu klik titik atau label di peta untuk membuka **Ilustrasi konteks**. Dari daftar tempat, pilih nama dan tekan **Ilustrasi** (Alt+I). Jendela kecil ini memuat gambar, catatan kisah, serta rujukan ayat. Gunakan **Sebelum** dan **Berikut** untuk melihat kisah lain pada zaman yang sama. **Tutup** atau Esc mengembalikan Anda ke peta. Klik **Buka ayat** atau klik ganda nama di daftar untuk berpindah ke pembaca. Jika suatu ayat tidak ada pada edisi aktif, peta masih bisa dibuka. Tekan **+** untuk memperbesar sekitar tempat yang dipilih, seret latar untuk menggeser, lalu pilih **Peta penuh** untuk kembali. Pilihan tempat diingat selama sesi aplikasi.

Dua belas tampilan: Abraham dan Yakub, Keluaran dan padang gurun, penaklukan Kanaan, para hakim, kerajaan Israel, Israel dan Yehuda terpecah, pembuangan Babel, kepulangan, zaman Yesus, Kisah Para Rasul, serta perjalanan Paulus pertama dan kedua. Tersedia 103 kisah bergambar, termasuk tempat yang muncul kembali dalam cerita berbeda. Misalnya, pilih Betel (Abram) atau Betel (Yakub) di titik yang sama, Mara dan Gosyen di bagian Keluaran, serta Babel di bagian Pembuangan Babel. Ke-103 adegan memiliki ilustrasi GPT Image yang telah diperiksa. Gambar vektor asli tetap tersedia sebagai cadangan jika berkas gambar hilang atau rusak. Gambar ikut di folder data dan tetap terbuka tanpa koneksi. Ini ilustrasi cerita, bukan rekonstruksi arkeologis.

**Galeri Keluaran:** buka Raamses untuk melihat Paskah pertama dan penyeberangan laut, serta Sinai untuk melihat Sepuluh Firman. Raamses adalah titik keberangkatan, bukan titik penyeberangan; lokasi penyeberangan tidak ditandai pada peta. Titik Sinai mengikuti lokasi tradisional.

**Galeri kelahiran Yesus:** di Betlehem ada enam gambar. Tombol **Gambar** mengganti adegan tanpa memindahkan titik peta. Tombol **Tempat** berganti titik. Setiap adegan punya latar dan rujukan sendiri: gembala dekat Betlehem/Efrata, bintang yang dilihat orang majus di Timur, kunjungan mereka ke rumah di Betlehem, kabar untuk Zakharia di Yerusalem, dan kabar Gabriel kepada Maria di Nazaret. Dua adegan terakhir juga bisa dibuka dari titik masing-masing. **Buka ayat** membuka ayat untuk gambar yang sedang tampil.

**Galeri Kisah Para Rasul:** buka Yerusalem, Lida, Yope, Kaisarea Maritima, Damsyik, atau Antiokhia Siria untuk membandingkan peristiwa berbeda yang dikaitkan dengan tempat itu. Ilustrasi tambahan mencakup khotbah Pentakosta, tujuh pelayan, Eneas, Tabita, penglihatan Petrus, pertemuan dengan Kornelius, kedatangan Ananias kepada Saulus, dan bantuan bagi jemaat di Yudea.

**Cara membaca peta:** tanda tanya dan lingkaran kosong menunjukkan perkiraan atau wilayah umum. Garis putus-putus menghubungkan tempat yang disebut dalam kisah, bukan rekonstruksi lintasan sebenarnya. Batas kerajaan yang berubah tidak digambar sebagai garis pasti. [Asal data dan keterbatasan peta dasar](docs/ATLAS-BASE.md).

## Build lokal

Jalankan `build-win.bat x64` untuk 64-bit (output `build`) atau `build-win.bat x86` untuk 32-bit (output `build-x86`). Tanpa argumen, build tetap x64.

Pasang Visual Studio 2022 Build Tools dengan workload C++ desktop dan Windows SDK. Setelah build, buka `Alkitab-Klasik.exe` dari folder output yang sesuai. Clone ini hanya membawa data demo sintetis, bukan teks Alkitab. Untuk memuat edisi yang sama dengan preview, ikuti [panduan data edisi](docs/DATA-SETUP.md). Utilitas `package-preview.ps1` mensyaratkan data AYT, AGS, dan WEB yang disiapkan secara terpisah; utilitas tersebut tidak mengambil data dari internet.

## Data edisi

Taruh satu atau beberapa file `ayt.tsv`, `ags.tsv`, atau `web.tsv` di folder `data` sebelum build, atau di folder `data` di samping EXE. Jangan gunakan nama edisi untuk teks yang berbeda. Format: UTF-8, tanpa header, empat kolom dipisahkan tab: nama kitab, pasal, nomor ayat, teks. Gunakan data yang diizinkan sumbernya dan pertahankan teks, rujukan, serta atribusinya.

- [AYT](https://github.com/sabdacode/ayt) ([ketentuan](https://ayt.co/hakcipta)): penggunaan teks nonkomersial.
- [AGS](https://www.ebible.org/Scriptures/details.php?id=indags): draf Perjanjian Baru, CC BY-SA 4.0.
- [WEB](https://www.ebible.org/find/details.php?id=engwebp): World English Bible, domain publik.
- Lihat [data/NOTICES.txt](data/NOTICES.txt) untuk atribusi dan sumber rilis. TB/TB2 tidak termasuk.

`tests/reader_tests.cpp` bisa dijalankan dengan toolchain C++17 dan tidak memerlukan edisi asli. Tes UI dan validasi korpus memerlukan tiga TSV sumber tadi. Publikasi kode di GitHub tidak mengubah ketentuan masing-masing teks.

Checklist uji Windows: [docs/qa-checklist.md](docs/qa-checklist.md). Contoh format cari dan rentang ayat: [panduan pencarian](docs/reference-examples.md).

Setelah edisi disiapkan, jalankan `pwsh -NoProfile -File tests/run-qa.ps1` untuk rangkaian QA lokal. Tambahkan `-DemoOnly` untuk cek build sumber tanpa seluruh edisi.

Lihat [data untuk menu Bahan](docs/data-fitur.md) dan [rencana Big QA](docs/big-qa.md).

## Alat studi offline

Untuk Ayat Terkait, siapkan pasangan data dengan [panduan rujukan silang](docs/data-rujukan-silang.md). Data rujukan berisi alamat ayat, bukan kutipan dari internet. Kumpulkan Rujukan menggunakan edisi yang sudah dipasang. Lihat [alur studi, contoh input, dan batas sprint](docs/sprint-studi-offline.md).

Paket yang menyertakan Ayat Terkait dapat diverifikasi dengan tests/run-qa.ps1 -ReferenceTools. Flag ini mensyaratkan data rujukan dan catatan lisensi saat membuat ZIP uji.

## Judul perikop AYT

Judul resmi AYT ditampilkan sebelum ayat pembuka di panel bacaan. Judul bukan kutipan ayat dan tidak diterapkan pada AGS, WEB, atau DEMO. Untuk build dari sumber, ikuti [panduan data perikop](docs/data-perikop-ayt.md). Paket lengkap dapat diuji dengan tests/run-qa.ps1 -ReferenceTools -AytHeadings.

## Kartu Ayat

Klik kanan ayat di panel bacaan > **Buat Kartu Ayat** untuk membuka
pratinjau ayat tersebut. Untuk beberapa ayat, sorot teksnya lalu klik
kanan di dalam sorotan. Bisa juga memakai ikon **Kartu Ayat** di bawah
menu, **Ctrl+Shift+G**, atau **Bahan > Buat Kartu Ayat**. Pratinjau dan PNG
dibuat di Windows tanpa internet. Gaya awal Sketsa (9:16) memadukan latar
biru gelap polos, teks serif rata tengah, salib dan gambar Alkitab dari
goresan vektor. Gaya Terang, Klasik, dan Malam tetap tersedia.
Pilihan tambahan: Kertas Lawas (mesin tik dan lipatan kertas),
Catatan Stabilo (satu frasa asli diberi sapuan warna, dipilih otomatis),
Serif Editorial (teks rata kiri di bidang gading), Ilustrasi Hangat
(sepasang kelinci), dan Buku Spiral (kertas putih berjilid kawat).
Kaki kartu memisahkan nama desainer dari atribusi terjemahan.
Klik tombol 16:9, 9:16, 1:1, 3:4, 4:3, 4:5 atau pilih rasio/ukuran khusus.
Pratinjau dan dimensi piksel otomatis mengikuti pilihan terakhir. Kartu
yang belum siap atau berukuran tidak valid tidak bisa dibagikan.

**Salin gambar** menyalin gambar utuh untuk ditempel di aplikasi lain.
**WhatsApp Web**, **Facebook**, dan **X** menyalin gambar lalu membuka
situsnya di peramban. Pilih penerima atau postingan, tempel dengan Ctrl+V
dan periksa sebelum mengirim. Untuk **Instagram**, simpan PNG dahulu dan
pilih berkas itu saat mengunggah. Gunakan **Simpan PNG** juga bila situs
tidak menerima tempelan gambar. Tombol situs memerlukan koneksi; aplikasi
tidak mengunggah atau mengirim gambar secara otomatis.

Kartu memuat teks ayat dan atribusi edisi,
bukan judul perikop. Edisi DEMO tidak bisa diekspor. Jalankan
tests/run-qa.ps1 -ReferenceTools -AytHeadings -VerseCards untuk cakupan lengkap.
