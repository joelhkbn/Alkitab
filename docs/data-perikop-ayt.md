# Data judul perikop

Judul bersumber dari kolom `title` di [CSV resmi AYT](https://github.com/sabdacode/ayt/blob/8ff5d79c5b0645d634ce6374a2cb0a56a8253cd5/csv/ayt.csv),
snapshot yang sama dengan data AYT di Alkitab Klasik. Satu judul punya satu
jangkar (kitab, pasal, dan nomor ayat). Judul ditempatkan sebelum ayatnya;
dataset tidak menetapkan ayat akhir suatu perikop. Sebagian pasal tidak
memulai judul baru; judul tidak dibuat-buat untuk mengisi kekosongan.

Berkas `data/ayt-headings.tsv` berisi 2.603 judul pada 66 kitab, format
UTF-8 LF tanpa header: nama kitab, pasal, ayat, dan judul dipisahkan tab.
Sembilan judul memakai penanda `<br/>` dari sumber untuk baris baru; hanya
penanda itu yang ditafsirkan sebagai format sederhana, bukan HTML.
Teks ayat tidak terdapat dalam berkas judul. Judul ini tidak dipasang
sebagai judul AGS, WEB, atau mode DEMO.

## Menyiapkan dari source checkout

Siapkan AYT sesuai [panduan edisi](DATA-SETUP.md), lalu dari folder repo
jalankan dengan Python 3.10 atau lebih baru:

```powershell
py -3 tools/prepare-ayt-headings.py prepare
py -3 tools/prepare-ayt-headings.py check
.\build-win.bat
```

Perintah `prepare` memeriksa CSV pin, memastikan setiap judul cocok dengan
rujukan dan teks pada snapshot AYT, dan membuat data serta catatan atribusi.
Berkas yang sudah ada tidak ditimpa. `check` berjalan offline; untuk
memakai CSV resmi yang sudah tersedia secara lokal, tambahkan
`--csv PATH_KE_CSV` pada perintah `prepare`.

Sertakan `data/AYT-HEADINGS-NOTICE.txt` jika mendistribusikan judul. Ini
berlaku bersama [ketentuan AYT](https://ayt.co/hakcipta) untuk penggunaan
nonkomersial; jangan memasukkan data terjemahan ke repo kode.