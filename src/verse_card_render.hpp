#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <filesystem>
#include <memory>

#include "verse_card_model.hpp"

namespace Gdiplus { class Bitmap; }

namespace bible::verse_card {

enum class Theme { terang, klasik, malam, sketsa, kertas_lawas, catatan_stabilo, serif_editorial,
                   ilustrasi_hangat, buku_spiral };
enum class Result {
    ok,
    invalid_input,
    text_too_long,
    renderer_unavailable,
    draw_failed,
    save_failed,
    export_disabled
};

class Rendered {
public:
    Rendered() = default;
    Rendered(Rendered&&) noexcept = default;
    Rendered& operator=(Rendered&&) noexcept = default;
    Rendered(const Rendered&) = delete;
    Rendered& operator=(const Rendered&) = delete;

    Result status = Result::invalid_input;
    Size actual_size{};
    float fit_font = 0.0f;
    bool can_export() const noexcept { return status == Result::ok && image_ && export_allowed_; }

private:
    std::shared_ptr<Gdiplus::Bitmap> image_;
    bool export_allowed_ = false;
    friend Rendered render_card(const Card&, Theme);
    friend bool copy_image(HWND, const Rendered&);
    friend bool draw_preview(HDC, const RECT&, const Rendered&);
    friend Result save_png(const Rendered&, const std::filesystem::path&);
};

Rendered render_card(const Card& card, Theme theme = Theme::sketsa);
bool copy_image(HWND owner, const Rendered& card);
bool draw_preview(HDC target, const RECT& bounds, const Rendered& card);
Result save_png(const Rendered& card, const std::filesystem::path& target);
const wchar_t* result_message(Result status) noexcept;

} // namespace bible::verse_card
