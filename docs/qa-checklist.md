# QA regresi Alkitab Klasik 0.1

Catat versi/SHA, hash ZIP, edisi yang diuji, versi Windows, skala layar, tanggal, dan bukti. Centang **Terverifikasi** hanya setelah hasil sesuai pada build yang dicatat. Centang **Belum diuji** jika belum dijalankan; jika gagal, kosongkan keduanya dan catat hasil aktual serta langkah reproduksi. Tes di bawah adalah daftar kerja, bukan laporan kelulusan.

| ID | Terverifikasi | Belum diuji | Skenario dan hasil yang diharapkan |
| --- | --- | --- | --- |
| PKG-01 | [ ] | [x] | Ekstrak ZIP ke folder baru **di luar repo** (dengan spasi dan karakter seperti `É`). Jalankan EXE dari direktori kerja kosong yang berbeda. Jangan salin apa pun dari checkout. AYT, AGS, dan WEB yang disertakan dapat dibuka dari paket itu sendiri; versi demo source-only diuji terpisah. |
| PKG-02 | [ ] | [x] | Jalankan PKG-01 dengan jaringan tidak tersedia pada lingkungan uji terisolasi, tanpa memutus laptop pengguna. Jalankan sebagai pengguna standar. Tidak perlu login, installer, Python, atau akses ke source checkout. Jika jaringan tidak benar-benar dibatasi, jangan tandai tes offline lulus. |
| PKG-03 | [ ] | [x] | Pada **salinan uji** hasil ekstraksi, buat data paket tidak tersedia. Letakkan data edisi yang valid hanya di direktori kerja atau folder induk uji untuk memancing fallback. Data itu tidak boleh dipakai diam-diam. Kondisi Tanpa Data ditampilkan secara jelas; aplikasi tidak menampilkan label edisi yang salah atau crash. |
| PKG-04 | [ ] | [x] | Aktifkan tiap edisi paket dan buka keterangan sumbernya. Nama edisi, cakupan AGS (draf PB), rujukan, dan atribusi cocok dengan dokumen paket; tidak ada klaim TB/TB2. Jangan bandingkan jumlah ayat antar edisi seolah semua harus identik. |
| PRF-01 | [ ] | [x] | Atur variabel `LOCALAPPDATA` **hanya untuk proses uji** ke folder profil kosong. Jalankan pertama kali, pilih edisi/bacaan dan ukuran huruf, tutup normal, lalu buka ulang dengan profil uji yang sama. Pilihan pulih tanpa menyentuh profil pemilik laptop. |
| PRF-02 | [ ] | [x] | Jalankan salinan paket dengan profil proses B yang terpisah. Perubahan di A tidak muncul di B. Folder EXE portable tidak otomatis berarti preferensi ikut pindah; profil Windows dan bundel adalah dua hal berbeda. |
| PRF-03 | [ ] | [x] | Pada profil uji saja, masukkan pasal/ayat/ukuran huruf di luar batas, atau arahkan ke profil yang tidak bisa ditulis. Aplikasi tetap dapat dipakai dan kembali ke nilai yang sah tanpa membuat data di lokasi tak terduga. |
| NAV-01 | [ ] | [x] | Di AYT, buka `Yoh 3:16`, lalu coba `1 Kor 13:4`, pasal awal/akhir, referensi tak dikenal, dan nomor ayat di luar batas. Input valid mendarat di target; input tidak valid tidak mengganti bacaan dengan rujukan yang salah. |
| NAV-02 | [ ] | [x] | Saat sedang di kitab PL, pindah dari AYT ke AGS. Jika rujukan tidak tersedia di AGS, tampilkan kondisi atau lokasi pengganti yang jelas; dilarang menampilkan teks edisi lain memakai label AGS. |
| SRC-01 | [ ] | [x] | Cari kata pada pasal aktif, lalu seluruh edisi. Uji hasil kosong, satu hasil, dan banyak hasil. Buka salah satu hasil; rujukan, nomor ayat, dan edisi bacaan harus cocok. |
| SRC-02 | [ ] | [x] | Dari pencarian dengan banyak hasil, ganti edisi/ruang lingkup lalu cari lagi. Pastikan tidak ada hasil lama, pilihan tidak salah, dan tombol buka/tutup panel tidak meninggalkan fokus tersembunyi. |
| CPY-01 | [ ] | [x] | Di lingkungan uji, salin satu ayat dan tempel ke editor teks. Rujukan, teks, Unicode, dan identitas edisi harus sesuai. Jangan uji clipboard di sesi aktif pengguna tanpa izin. |
| UI-01 | [ ] | [x] | Pada 100%, 125%, 150%, 200% atau skala yang benar-benar tersedia, uji jendela kecil dan maksimum. Toolbar, pencarian bawah, label sumber, serta panel hasil tidak bertumpuk atau keluar area klien. Catat skala fisik yang belum diuji; tes resize pada satu DPI tidak membuktikan semua skala. |
| UI-02 | [ ] | [x] | Pakai keyboard saja dari kotak cari ke hasil, buka bacaan, lalu tutup panel dan lanjut ke kontrol berikut. Fokus terlihat, urutan masuk akal, dan kontrol yang tersembunyi tidak bisa menerima fokus. |
| UI-03 | [ ] | [x] | Besarkan ukuran teks, buka pasal panjang lalu lakukan resize dan pindah pasal. Periksa scroll, baris yang terpotong, dan sinkronnya pilihan kitab/pasal/ayat dengan tampilan. |

## Format pengamatan

`ID | commit/build | lingkungan | langkah | hasil aktual vs. harapan | bukti | perbaikan + hasil uji ulang`

Jalankan uji korpus, parser, dan UI secara terpisah. Lulusnya tes parser dengan demo tidak pernah menggantikan validasi edisi atau smoke test ZIP. Tes yang melibatkan skala layar, clipboard, jaringan, atau profil lakukan di akun/lingkungan uji, bukan dengan mengubah pengaturan Windows pengguna.

Tes dialog hapus riwayat: `tests/history-clear-smoke.ps1` membutuhkan izin
membuat desktop Windows privat. Jangan jalankan dengan profil Windows asli;
skrip menyiapkan profil uji sendiri.
