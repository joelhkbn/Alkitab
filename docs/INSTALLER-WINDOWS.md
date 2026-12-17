# Installer Windows x64

Installer ini untuk penggunaan pribadi nonkomersial. Teks AYT membawa syarat penerbit tersendiri; lihat "Sumber teks" dalam aplikasi dan berkas lisensi di folder instalasi. Jangan terbitkan installer dengan data edisi ini ke repositori. Repositori hanya menyimpan resep installer.

## Membangun secara lokal

Siapkan build Windows x64 lengkap dengan data yang sah, dari checkout proyek. Gunakan ISCC.exe dari Inno Setup 6.7 atau yang lebih baru, unduh dari situs resmi dan cek tanda tangan penerbitnya. Dari akar repo:

    .\tools\build-installer.ps1 -Iscc "PATH_KE_ISCC.exe" -PrivateNonCommercial

Parameter -Binary memungkinkan pemilihan EXE x64 yang sudah diverifikasi. Default menunjuk ke hasil build Tampilan. Untuk build standar, berikan -Binary .\build\Alkitab-Klasik.exe. Pengemasan akan berhenti jika berkas sumber, cap hash edisi, lisensi, atau manifest ilustrasi tidak cocok.

## Memasang dan melepas

Buka Alkitab-Klasik-Setup-Windows-x64.exe, pilih lokasi atau gunakan default, lalu klik Install. Tidak perlu hak administrator. Setelah selesai, buka Alkitab Klasik dari menu Start. Isi inti tersedia offline. Aplikasi tidak langsung dibuka oleh installer.

Default folder program adalah %LOCALAPPDATA%\Programs\AlkitabKlasik. Pengaturan, penanda, dan catatan pengguna berada terpisah di %LOCALAPPDATA%\AlkitabKlasik. Uninstall lewat Settings > Apps > Installed apps menghapus program dan shortcut, bukan data pengguna. Jangan gunakan folder profil sebagai lokasi pemasangan.

Installer ini belum memiliki tanda tangan penerbit. Cocokkan SHA-256 dengan yang diberikan secara terpisah dan jangan menonaktifkan perlindungan Windows secara permanen.

Mode -Qa membuat installer beridentitas terpisah, tanpa shortcut, untuk uji install/uninstall dengan folder eksplisit yang baru. Jangan sebarkan keluaran -Qa.
