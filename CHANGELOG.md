# Perubahan Alkitab Klasik

## Preview Gaya Kartu

- Tambah Ilustrasi Hangat dan Buku Spiral. Kredit desain tampil pada
  baris sendiri, terpisah dari atribusi teks, di semua gaya kartu.

- Tambah Kertas Lawas, Catatan Stabilo, dan Serif Editorial.
- Sketsa tetap gaya awal dengan ukuran 9:16. Semua gaya bisa dipakai
  pada rasio bawaan dan ukuran khusus.
- Catatan Stabilo memilih satu frasa dari teks sumber tanpa mengubah
  ayatnya. Kartu tetap dibuat lokal, dengan rujukan dan kredit edisi.

## Preview Bahan

- Tambah Mode Baca untuk melipat panel Kitab dan Pasal tanpa pindah ayat.
- Catatan Ayat, Daftar Ayat bernama, dan Bandingkan Edisi tersedia di menu Bahan.
- Penyimpanan catatan dan daftar hanya lokal. Bandingkan memakai nomor ayat
  yang sama persis dan menyatakan jika ayat atau edisi tidak tersedia.

## Preview 0.1 • iterasi QA Windows

- Pencarian menerima bentuk seperti `Yoh 3 ayat 16`, rentang dengan tanda pisah, dan rentang lintas pasal. Batas yang tidak ada di edisi aktif ditolak dengan pesan.
- Mengganti kata, cakupan, pasal, atau edisi tidak lagi membuat tombol hasil berikutnya membuka hasil lama.
- Aplikasi kembali ke ayat pertama yang sedang terlihat terakhir kali, dan mengingat ukuran huruf.
- Penanda kini disimpan lokal per edisi dan tetap ada setelah aplikasi dibuka ulang. Ctrl+D menambah atau menghapus penanda untuk bagian yang sedang dibaca.
- Format salin menyertakan edisi dan rujukan, menjaga Unicode serta nomor ayat asli pada edisi dengan jeda penomoran.
- Ctrl+H membuka hingga 10 lokasi bacaan terakhir per edisi. Riwayat tetap lokal dan tidak menyimpan kata pencarian.
- Saat lompat ke ayat, tetap tampilkan sedikit konteks di atasnya jika ruang cukup.
- Riwayat bisa dihapus khusus untuk edisi aktif, dengan konfirmasi. Posisi baca dan penanda tetap utuh.
- Posisi baca dan riwayat yang belum disimpan dicoba disimpan saat Windows mengonfirmasi akhir sesi. Pembatalan tidak mengubah data; teruji dengan simulasi pesan Windows, bukan restart sungguhan.
- Tombol hasil pencarian menyesuaikan lebar baca yang sangat sempit; perbaikan 200% diverifikasi dengan model dan belum dengan monitor fisik.
- Jendela menyesuaikan area layar; label status edisi tidak saling tumpang tindih.
- Paket portable membaca data hanya dari folder `data` sendiri. Paket tidak dibuat bila edisi yang dipin hilang atau berubah.
- Checkout publik tetap hanya berisi kode dan teks demo; lihat panduan untuk menyiapkan edisi dari sumber masing-masing.

Verifikasi saat rilis QA: uji reader, uji aplikasi Win32 dengan profil terisolasi, uji paket yang baru diekstrak, dan uji ukuran jendela pada laptop di 96 DPI. Skala 125–200% belum diuji pada display nyata.
