# Peta dasar atlas Alkitab

Made with Natural Earth. Peta dasar geografis menggunakan data fisik Natural Earth **1:10 juta** dari tag distribusi **v5.1.2**. [Ketentuan Natural Earth](https://www.naturalearthdata.com/about/terms-of-use/) menyatakan data vektor dan raster ini berada di domain publik.

| Lapisan | Sumber GeoJSON dari repositori Natural Earth | SHA-256 sumber |
| --- | --- | --- |
| Daratan | [ne_10m_land.geojson](https://raw.githubusercontent.com/nvkelso/natural-earth-vector/v5.1.2/geojson/ne_10m_land.geojson) | 1AC90796408BC6AD6911D69448485D3C4DBF2190370080368A09976E1C9F7416 |
| Danau | [ne_10m_lakes.geojson](https://raw.githubusercontent.com/nvkelso/natural-earth-vector/v5.1.2/geojson/ne_10m_lakes.geojson) | 2D036F53DEDEC578001C5C30C2959EE7D4EEBC1306900FA4367C49929EC8F2D9 |
| Sungai | [ne_10m_rivers_lake_centerlines.geojson](https://raw.githubusercontent.com/nvkelso/natural-earth-vector/v5.1.2/geojson/ne_10m_rivers_lake_centerlines.geojson) | BB854A900ECBD3B408DF46D5E16E3E0F974BA55993F9D8B5C26E855273C0905A |

## Batas penggunaan

- Basis modern adalah konteks geografis, **bukan** rekonstruksi garis pantai, delta, aliran sungai, ukuran danau atau rawa di zaman Alkitab. Tampilan skala dekat tetap disebut peta skematis; bukan gambar satelit atau peta navigasi.
- Aplikasi tidak memuat batas negara modern dari Natural Earth, kontur topografi, ataupun data pelacakan. Lapisan zaman Alkitab terpisah dari peta dasar.
- Generator membatasi wilayah ke 10–60° BT, 16–53° LU, membulatkan tiap koordinat ke empat desimal, dan memangkas sebagian fitur buatan yang dapat diidentifikasi. Garis di sekitar kawasan Levant dipertahankan lebih rinci daripada konteks regional. Jumlah desimal **bukan** jaminan ketelitian.
- Laut Mati, Danau Galilea, Sungai Yordan, Sungai Nil, Tigris, dan Efrat berasal dari data sumber (bukan garis buatan model). Dataset yang digeneralisasi bisa menyederhanakan alur dan tidak mencakup semua fitur kecil.

## Ilustrasi dan titik cerita

Setiap entri tempat membuka gambar kecil. Bila ada JPG GPT Image yang telah diperiksa, aplikasi menampilkannya dari folder data. Jika gambar belum tersedia, tidak cocok rujukannya, atau rusak, aplikasi tetap menampilkan ilustrasi vektor asli. Adegan, pakaian, bangunan dan bentang alam di jendela ilustrasi adalah interpretasi visual, **bukan** sumber data peta atau rekonstruksi arkeologis. Gambar tidak ditempel pada koordinat peta. Nama, rujukan dan catatan di bawah gambar diambil dari entri yang sama dengan panel tempat. Urutan gambar di setiap zaman mengikuti urutan entri tempat; jika entri dipindah atau ditambah, sesuaikan juga pemetaan di berkas atlas_art_*.inl.

- Betel (Abram) dan Betel (Yakub) memakai titik geografis yang sama. Entri Yakub (Kejadian 28:10-19) tidak terhubung oleh garis perjalanan Abram.
- Mara (Keluaran 15:23-25) diberi titik perkiraan di kawasan Sinai barat. Lokasi itu bukan identifikasi pasti. Lihat pembahasan tentang [usulan rute Keluaran dan pencarian Mara](https://academic.oup.com/book/36060/chapter-abstract/313143272).
- Gosyen (Kejadian 47:27) ditampilkan sebagai latar sebelum Keluaran. Titik kawasan umum di Delta Nil timur bukan batas wilayah atau tempat tinggal yang telah dipastikan. Lihat [catatan tentang lokasi Gosyen](https://library.biblicalarchaeology.org/endnote/endnote-12-4/).

### Pembaruan ilustrasi GPT Image

Kode lokasi menggunakan dua nomor **mulai dari 1**, seperti 02-08 untuk Mara: nomor zaman, lalu nomor pada daftar tempat. Gambar dipersiapkan menjadi JPEG 2:1, lebar 320–880 px. Siapkan folder aset mentah terpisah dari Git. Buat JSON dengan array entries; tiap objek memuat id, nama file (file), dan asal gambar (source). Opsional crop berisi [x,y,lebar,tinggi]. Untuk gambar panel yang telah diperiksa satu per satu, tools/review-atlas-sheet.ps1 membantu menentukan crop dalam urutan kiri-kanan, atas-bawah. Grid bisa diberi batas potong secara manual. Sel yang tidak cocok harus ditolak, bukan dipindahkan ke cerita yang berbeda tanpa pemeriksaan.

Jalankan tools/prepare-atlas-art.ps1 dengan -InputFolder, -ReviewJson dan -OutputFolder yang baru. Periksa gambar dan provenance.json, simpan paket final di art/atlas-context, lalu jalankan build biasa. Build menyalin manifest dan JPEG sah ke build/data/atlas-context. Nama tempat, ayat, dimensi dan SHA-256 diperiksa; data geografis atau teks ayat tidak diubah. Uji Windows di tests/atlas-context-smoke.ps1 memeriksa gambar mana yang benar-benar ditampilkan.

Galeri adegan terkait menggunakan `gallery.tsv` dan pemetaan di `src/atlas_gallery.hpp`. Pilih `-Gallery` saat menyiapkan gambar dan indeks galeri. Nama kunci, judul, ayat pembuka dan hash setiap JPG diperiksa. Berkas galeri opsional dan terpisah dari daftar 103 penanda. Satu aset galeri bisa ditampilkan dari beberapa penanda tanpa digandakan. Lokasi adegan ditulis di kartu; bintang dan padang gembala tidak menambah koordinat tertentu.

## Ulangi pengolahan

Unduh tiga berkas sumber di atas ke satu folder. Jalankan:

    node tools/prepare-atlas-earth.cjs path/to/geojson-folder

Nama singkat land.json, lakes.json, dan rivers_lake_centerlines.json juga diterima. Output standar adalah src/atlas_earth.inl (701 bentuk dan 19.804 titik). Keluaran C++ disertakan di proyek; Node dan jaringan tidak dibutuhkan untuk build biasa atau saat aplikasi digunakan.
