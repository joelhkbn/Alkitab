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
    {"kelahiran-bintang",L"Orang majus melihat bintang",L"Di Timur (lokasi tidak diketahui)",L"Matius 2:2",L"Matius 2:2",L"Para majus mengatakan bahwa mereka melihat bintang-Nya di Timur. Matius tidak menyebut negeri asal mereka atau tempat tepat mereka melihatnya. Ini berbeda dari kunjungan mereka ke rumah di Betlehem."}
};
inline constexpr const GalleryScene* galleryScene(std::string_view id) {
    for(const auto& scene:galleryScenes) if(scene.id==id) return &scene;
    return nullptr;
}
inline constexpr std::array<int,5> galleryOrder(int era,int site) {
    if(era==8 && site==0) return {0,4,1,2,3};
    if(era==8 && site==1) return {3,-1,-1,-1,-1};
    if(era==8 && site==8) return {2,-1,-1,-1,-1};
    return {-1,-1,-1,-1,-1};
}
} // namespace atlasart
