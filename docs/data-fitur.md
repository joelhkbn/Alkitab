# Data fitur Bahan

Tabel ini menjelaskan data yang dipakai oleh menu Bahan.


| Menu | Data yang diperlukan | Yang disimpan |
| --- | --- | --- |
| Bahan > Catatan Ayat | Satu ayat, rujukan aslinya, dan edisi aktif. | Catatan yang pengguna simpan, dengan kunci edisi + kitab + pasal + ayat. Catatan untuk rujukan yang sama pada edisi berbeda tidak digabung. |
| Bahan > Daftar Ayat | Nama daftar yang ditulis pengguna dan rujukan ayat yang dipilih. | Nama daftar dan rujukan yang ditambahkan. Rujukan menyimpan edisi asal; teks ayat dibaca dari data edisi, bukan disalin ke daftar. |
| Bahan > Bandingkan Edisi | Satu rujukan dan data AYT, AGS, atau WEB yang terpasang. | Tidak menyimpan daftar perbandingan. Membuka nomor persis pada tiap edisi; jika ayat, kitab, atau datanya tidak tersedia, tidak mengganti nomor atau edisi secara otomatis. |

## Sumber pembanding

- **AYT**: bahasa Indonesia, Perjanjian Lama dan Baru.
- **AGS**: bahasa Indonesia, draf Perjanjian Baru; tidak ada pembanding AGS
  untuk rujukan Perjanjian Lama.
- **WEB**: bahasa Inggris, Perjanjian Lama dan Baru.

Fitur perbandingan tidak membutuhkan unduhan baru selain data edisi yang
sudah disiapkan. Lihat [panduan data edisi](DATA-SETUP.md) dan
[catatan lisensi](../data/NOTICES.txt). Edisi bisa memakai penomoran yang
berbeda; hasil berdampingan menunjukkan rujukan, bukan menyatakan kesamaan
susunan antar edisi. Data demo sintetis bukan edisi Alkitab pembanding.

## Penyimpanan lokal

Data pribadi berada di profil aplikasi Windows lokal, bukan di folder
`data` paket:

- `%LOCALAPPDATA%\AlkitabKlasik\verse-notes.tsv` untuk catatan.
- `%LOCALAPPDATA%\AlkitabKlasik\verse-lists.tsv` untuk daftar bernama.

Catatan dan daftar dimulai kosong. Membuka aplikasi atau membandingkan ayat
tidak membuat contoh catatan, daftar khotbah, atau salinan isi pribadi;
file data pribadi diisi saat pengguna menyimpan isinya. Jangan masukkan
file pribadi tersebut ke paket rilis atau ke Git. Tidak perlu contoh
khusus untuk memasang fitur: catatan dan daftar berisi data masing-masing
pengguna, dan pembanding memakai data edisi yang sama dengan layar baca.

Batas penyimpanan lokal saat ini: 250 catatan dengan maksimal 4.096 unit
teks UTF-16 per catatan, serta 24 daftar dengan maksimal 120 rujukan per
daftar. Penyimpanan yang gagal atau file yang berubah sejak dibuka tidak
dianggap berhasil; aplikasi mempertahankan data yang masih tersimpan.
