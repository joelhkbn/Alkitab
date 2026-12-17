# Big QA: Alkitab Klasik

Jalankan setelah ketiga alat Bahan dan data pendukungnya sudah terintegrasi.
Sebelum itu hanya lakukan kompilasi atau cek buka aplikasi; jangan menyebutnya
QA penuh. Gunakan salinan Windows x64 portable yang diekstrak di luar checkout
dan profil Windows uji terpisah. Jangan buka, ubah, atau salin catatan pribadi.

## Alur rilis

1. Build sumber demo bersih. Lalu siapkan AYT, AGS dan WEB dari sumber resmi,
   cek hash dan catatan lisensinya, dan build paket lengkap.
2. Jalankan rangkaian regresi lokal yang sudah ada pada build yang sama.
   Simulasi DPI tinggi bukan pengujian monitor fisik. Pengujian akhir sesi
   bukan shutdown Windows sungguhan.
3. Jalankan alur Bahan di profil uji baru dengan catatan dan rujukan sintetis
   untuk data pengguna. Ulangi di profil kedua untuk memastikan pemisahan.
4. Uji ulang di ZIP yang akan dikirim. Catat SHA commit dan paket; tandai
   pengujian yang belum dijalankan. Jangan menyertakan data pribadi di Git.

## Fitur Bahan

- **Catatan Ayat:** simpan catatan Unicode beberapa baris pada ayat AYT;
  restart, edit dan hapus. Buka rujukan yang sama di WEB dan cek catatan
  tidak ikut. Uji file terkunci, rusak, dan dua jendela. Jangan hilangkan
  catatan lama atau sebut tersimpan jika penulisan ditolak.
- **Daftar Ayat:** buat daftar bernama, masukkan rujukan dari dua edisi,
  buka tiap item, singkirkan item, dan hapus hanya daftar uji. Setelah restart
  urutan dan edisinya harus tetap sama; bookmark dan catatan tidak berubah.
  Coba duplikat, nama kosong, edisi tidak terpasang, dan penyimpanan terkunci.
- **Bandingkan Edisi:** buka Yoh 3:16 dan cek label AYT, AGS dan WEB.
  Coba Kej 1:3 (AGS tidak punya PL), Mat 17:21 (AGS tidak punya ayat itu),
  serta paket demo (tidak ada pembanding). Jangan memindahkan edisi/pasal
  bacaan aktif atau mengira ayat tetangga adalah rujukan yang diminta.
- **Mode Baca:** default tiga panel; aktifkan/lepas sambil baca dan saat
  menemukan hasil. Uji fokus, Tab, posisi ayat, edisi, zoom, hasil dan
  cakupan pencarian, serta jendela pada ukuran minimum yang tersedia.
## Catatan hasil preview Bahan

Dialog asli alat Bahan lulus 30 pemeriksaan dengan desktop dan profil uji
Windows terpisah. Validasi penyimpanan sintetis dan pembanding edisi juga
dijalankan. Skala 200% masih pemodelan; clipboard dan shutdown Windows
sungguhan tidak dijalankan selama QA.
