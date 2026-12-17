#pragma once
#include <array>
#include <string_view>

// Related Bible stories are not new geographic markers. Each card states
// its own setting, even when linked from a pin in a different place.
namespace atlasart {
struct GalleryScene {const char* id;const wchar_t *title,*setting,*ref,*displayRef,*note;};
inline constexpr GalleryScene galleryScenes[]={
    {"kelahiran-gembala",L"Gembala di padang",L"Sekitar Betlehem (Efrata)",L"Lukas 2:8",L"Lukas 2:8\u201320",L"Para gembala berjaga di padang pada malam hari ketika mendengar kabar kelahiran Yesus. Mereka kemudian pergi ke Betlehem. Letak persis padang tidak disebut."},
    {"kelahiran-majus-rumah",L"Orang majus mengunjungi Yesus",L"Rumah di Betlehem",L"Matius 2:11",L"Matius 2:11",L"Orang majus masuk ke sebuah rumah dan melihat Anak itu bersama Maria. Mereka membawa emas, kemenyan, dan mur. Matius tidak menyebut jumlah mereka atau mengatakan bahwa peristiwa ini terjadi pada malam kelahiran."},
    {"kelahiran-zakaria",L"Kabar untuk Zakharia",L"Bait Suci, Yerusalem",L"Lukas 1:11",L"Lukas 1:11\u201313",L"Malaikat Gabriel menampakkan diri kepada Zakharia ketika ia melayani di Bait Suci. Gabriel menyampaikan bahwa Elisabet akan melahirkan Yohanes."},
    {"kelahiran-maria",L"Gabriel menyampaikan kabar kepada Maria",L"Nazaret, Galilea",L"Lukas 1:26",L"Lukas 1:26\u201338",L"Gabriel diutus ke Nazaret untuk menyampaikan kepada Maria bahwa ia akan mengandung dan melahirkan Yesus."},
    {"kelahiran-bintang",L"Orang majus melihat bintang",L"Di Timur (lokasi tidak diketahui)",L"Matius 2:2",L"Matius 2:2",L"Para majus mengatakan bahwa mereka melihat bintang-Nya di Timur. Matius tidak menyebut negeri asal mereka atau tempat tepat mereka melihatnya. Ini berbeda dari kunjungan mereka ke rumah di Betlehem."},
    {"rasul-petrus-pentakosta",L"Petrus berbicara saat Pentakosta",L"Yerusalem",L"Kisah Para Rasul 2:14",L"Kisah Para Rasul 2:14\u201341",L"Petrus berdiri bersama kesebelas rasul dan berbicara kepada orang banyak. Ia menjelaskan apa yang terjadi dan memberitakan Yesus. Titik menunjukkan Yerusalem, bukan lokasi persis ia berdiri."},
    {"rasul-tujuh-pelayan",L"Tujuh orang dipilih untuk melayani",L"Yerusalem",L"Kisah Para Rasul 6:3",L"Kisah Para Rasul 6:1\u20136",L"Saat ada keluhan bahwa sebagian janda terlewat dalam pembagian sehari-hari, para rasul meminta jemaat memilih tujuh orang untuk menangani pelayanan ini."},
    {"rasul-ananias-damsyik",L"Ananias mengunjungi Saulus",L"Damsyik",L"Kisah Para Rasul 9:17",L"Kisah Para Rasul 9:17\u201318",L"Ananias mendatangi Saulus di rumah Yudas dan meletakkan tangan atasnya. Setelah itu Saulus dapat melihat kembali. Titik peta menandai kota, bukan rumahnya."},
    {"rasul-tabita-yope",L"Petrus membangkitkan Tabita",L"Yope",L"Kisah Para Rasul 9:40",L"Kisah Para Rasul 9:40\u201341",L"Petrus berlutut dan berdoa, lalu meminta Tabita bangun. Tabita membuka mata dan duduk. Petrus membawanya menemui orang-orang percaya dan para janda."},
    {"rasul-penglihatan-yope",L"Penglihatan Petrus di atap rumah",L"Yope",L"Kisah Para Rasul 10:9",L"Kisah Para Rasul 10:9\u201316",L"Petrus naik ke atap rumah untuk berdoa. Dalam penglihatannya ia melihat sesuatu seperti kain lebar yang diturunkan, berisi bermacam-macam binatang. Gambar menunjukkan penglihatan, bukan benda sungguhan di atas kota."},
    {"rasul-kornelius-kaisarea",L"Kornelius menyambut Petrus",L"Kaisarea Maritima",L"Kisah Para Rasul 10:25",L"Kisah Para Rasul 10:25\u201326",L"Kornelius menyambut Petrus dan tersungkur di kakinya. Petrus menyuruhnya berdiri karena ia juga manusia."},
    {"rasul-eneas-lida",L"Eneas bangun dari tempat tidurnya",L"Lida",L"Kisah Para Rasul 9:34",L"Kisah Para Rasul 9:34",L"Petrus menemui Eneas, yang sudah lama terbaring. Petrus berkata bahwa Yesus Kristus menyembuhkannya, lalu Eneas bangun."},
    {"rasul-antiokhia",L"Jemaat menyiapkan bantuan",L"Antiokhia Siria",L"Kisah Para Rasul 11:29",L"Kisah Para Rasul 11:29\u201330",L"Murid-murid memutuskan mengirim bantuan kepada saudara-saudara di Yudea sesuai kemampuan masing-masing. Bantuan itu dibawa Barnabas dan Saulus."},
    {"keluaran-paskah-pertama",L"Paskah pertama di Mesir",L"Mesir, sebelum keluarnya Israel",L"Keluaran 12:21",L"Keluaran 12:21\u201328",L"Musa menyampaikan petunjuk Paskah kepada para tua-tua. Orang Israel menaatinya sebelum berangkat. Raamses adalah titik keberangkatan pada peta, bukan lokasi rumah dalam gambar."},
    {"keluaran-penyeberangan-laut",L"Israel menyeberangi laut",L"Kawasan penyeberangan tidak diketahui",L"Keluaran 14:21",L"Keluaran 14:19\u201331",L"Musa mengulurkan tangannya ke atas laut dan orang Israel berjalan di tanah kering. Ini kisah lanjutan setelah berangkat dari Mesir. Titik Raamses bukan tempat penyeberangan."},
    {"keluaran-sepuluh-firman",L"Sepuluh Firman di Sinai",L"Gunung Sinai (lokasi tradisional)",L"Keluaran 20:1",L"Keluaran 20:1\u201317",L"Allah menyampaikan Sepuluh Firman kepada Israel di Sinai. Gambar menampilkan umat di kaki gunung. Titik peta mengikuti lokasi Sinai menurut tradisi, bukan kepastian."}
};
inline constexpr const GalleryScene* galleryScene(std::string_view id) {
    for(const auto& scene:galleryScenes) if(scene.id==id) return &scene;
    return nullptr;
}
inline constexpr std::array<int,5> galleryOrder(int era,int site) {
    if(era==1 && site==0) return {13,14,-1,-1,-1};
    if(era==1 && site==2) return {15,-1,-1,-1,-1};
    if(era==8 && site==0) return {0,4,1,2,3};
    if(era==8 && site==1) return {3,-1,-1,-1,-1};
    if(era==8 && site==8) return {2,-1,-1,-1,-1};
    if(era==9 && site==0) return {5,6,-1,-1,-1};
    if(era==9 && site==3) return {11,-1,-1,-1,-1};
    if(era==9 && site==4) return {8,9,-1,-1,-1};
    if(era==9 && site==5) return {10,-1,-1,-1,-1};
    if(era==9 && site==6) return {7,-1,-1,-1,-1};
    if(era==9 && site==8) return {12,-1,-1,-1,-1};
    return {-1,-1,-1,-1,-1};
}
} // namespace atlasart
