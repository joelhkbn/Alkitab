#include "verse_card_render.hpp"

#include <objidl.h>
#include <gdiplus.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cwchar>
#include <new>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <initializer_list>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "ole32.lib")

namespace bible::verse_card {
namespace {
using namespace Gdiplus;

class Runtime {
public:
    Runtime() {
        GdiplusStartupInput in;
        // Only the built-in Windows codecs are needed for these offline cards.
        in.SuppressExternalCodecs = TRUE;
        ready = GdiplusStartup(&token_, &in, nullptr) == Ok;
    }
    ~Runtime() { if (ready) GdiplusShutdown(token_); }
    Runtime(const Runtime&) = delete;
    Runtime& operator=(const Runtime&) = delete;
    bool ready = false;
private:
    ULONG_PTR token_ = 0;
};

struct Palette {
    Color bg, glow, body, muted, accent, edge;
    bool centered = false;
};

Palette palette(Theme theme) {
    if (theme == Theme::malam)
        return {Color(34, 23, 45), Color(61, 40, 67), Color(255, 244, 224),
                Color(221, 195, 207), Color(241, 191, 120), Color(105, 76, 104), true};
    if (theme == Theme::klasik)
        return {Color(249, 251, 255), Color(230, 237, 255), Color(26, 38, 65),
                Color(62, 78, 108), Color(61, 88, 155), Color(184, 199, 225), false};
    return {Color(255, 250, 241), Color(243, 227, 205), Color(53, 40, 49),
            Color(103, 75, 82), Color(151, 91, 39), Color(212, 181, 147), false};
}

struct Credit {
    std::wstring text;
    bool approved = false;
};
Credit credit_for(std::wstring_view edition) {
    if (edition == L"AYT")
        return {L"Alkitab Yang Terbuka \u00a9 2011\u20132024 YLSA-AYT\n"
                L"Nonkomersial \u00b7 ayt.co/hakcipta", true};
    if (edition == L"AGS")
        return {L"Alkitab Gratis untuk Semua (draf) \u00a9 2021\u20132023 Jonathan Gallagher\n"
                L"CC BY-SA 4.0 \u00b7 ebible.org/Scriptures/details.php?id=indags", true};
    if (edition == L"WEB")
        return {L"World English Bible (WEBP) \u00b7 domain publik \u00b7 WorldEnglish.Bible", true};
    if (edition == L"DEMO") return {L"Data demo \u00b7 hanya untuk pratinjau", false};
    return {L"Edisi tanpa izin ekspor yang terverifikasi \u00b7 hanya pratinjau", false};
}

struct FontSet {
    FontFamily named;
    const FontFamily* family;
    FontSet(const wchar_t* name, bool serif)
        : named(name), family(named.GetLastStatus() == Ok ? &named :
                              serif ? FontFamily::GenericSerif() : FontFamily::GenericSansSerif()) {}
};

struct TextFit {
    float size = 0.0f;
    float height = 0.0f;
    float width = 0.0f;
};

bool measure(Graphics& gfx, const std::wstring& text, const FontFamily* family,
             int mode, float px, const RectF& box, const StringFormat& format,
             TextFit& out) {
    Font font(family, px, mode, UnitPixel);
    if (font.GetLastStatus() != Ok) return false;
    INT used = 0, lines = 0;
    RectF ink{};
    const auto len = static_cast<INT>(text.size());
    const auto rc = gfx.MeasureString(text.c_str(), len, &font, box, &format, &ink, &used, &lines);
    auto required = text.size();
    while (required && detail::blank(text[required - 1])) --required;
    if (rc != Ok || used < static_cast<INT>(required) || lines < 1 ||
        ink.Width > box.Width + 0.75f || ink.Height > box.Height + 0.75f) return false;
    out = {px, ink.Height, ink.Width};
    return true;
}

std::optional<TextFit> fit_text(Graphics& gfx, const std::wstring& text, const FontFamily* family,
                                int mode, float min_px, float max_px, const RectF& box,
                                const StringFormat& format) {
    if (!family || box.Width <= 0 || box.Height <= 0) return std::nullopt;
    TextFit best{};
    if (!measure(gfx, text, family, mode, min_px, box, format, best)) return std::nullopt;

    float low = min_px;
    float high = (std::max)(min_px, max_px);
    TextFit sample{};
    if (measure(gfx, text, family, mode, high, box, format, sample)) return sample;
    for (int i = 0; i < 14 && high - low > 0.2f; ++i) {
        const auto mid = (low + high) * 0.5f;
        if (measure(gfx, text, family, mode, mid, box, format, sample)) {
            best = sample;
            low = mid;
        } else high = mid;
    }
    return best;
}

bool draw_text(Graphics& gfx, const std::wstring& text, const FontFamily* family,
               int mode, const TextFit& fit, const RectF& box, const StringFormat& format,
               const Color& color) {
    Font font(family, fit.size, mode, UnitPixel);
    if (font.GetLastStatus() != Ok) return false;
    SolidBrush brush(color);
    return gfx.DrawString(text.c_str(), static_cast<INT>(text.size()), &font, box,
                          &format, &brush) == Ok;
}

bool decorate(Graphics& gfx, const Palette& p, Theme theme, float w, float h, float s) {
    const RectF page(0.0f, 0.0f, w, h);
    LinearGradientBrush background(page, p.bg, p.glow, LinearGradientModeForwardDiagonal);
    if (gfx.FillRectangle(&background, page) != Ok) return false;
    const auto line = (std::max)(1.0f, s * .0014f);
    const auto margin = s * .041f;
    Pen border(p.edge, line);
    if (gfx.DrawRectangle(&border, RectF(margin, margin, w - 2.0f * margin, h - 2.0f * margin)) != Ok)
        return false;
    const auto x = w * .115f;
    const auto y = h * .105f;
    Pen accent(p.accent, (std::max)(1.2f, s * .0021f));
    const auto stroke = (std::min)(s * .115f, w * .17f);
    if (theme == Theme::klasik) {
        if (gfx.DrawLine(&accent, x, y, x, y + stroke * .47f) != Ok ||
            gfx.DrawLine(&accent, x, y, x + stroke, y) != Ok) return false;
        return gfx.DrawLine(&accent, w - x, h - y, w - x - stroke, h - y) == Ok;
    }
    const auto rule_x = p.centered ? (w - stroke) * .5f : x;
    if (gfx.DrawLine(&accent, rule_x, y, rule_x + stroke, y) != Ok) return false;
    const auto cx = w - x;
    const auto cy = y;
    const auto r = (std::max)(2.0f, s * .009f);
    const PointF gem[] = {{cx - r, cy}, {cx, cy - r}, {cx + r, cy}, {cx, cy + r}};
    SolidBrush jewel(p.accent);
    return gfx.FillPolygon(&jewel, gem, 4) == Ok;
}

// Local brush marks, not a bitmap: the line weight and the book's position
// follow the type block rather than a fixed crop of a portrait template.
bool draw_sketch_marks(Graphics& gfx, const Color& ink, float cx, float top,
                       float bookX, float bookY, float unit) {
    auto map = [](float x, float y, float k, const PointF& p) {
        return PointF(x + k * p.X, y + k * p.Y);
    };
    SolidBrush brush(ink);
    const auto shape = [&](std::initializer_list<PointF> points) {
        std::vector<PointF> path;
        for (const auto& p : points) path.push_back(map(cx, top, unit, p));
        return gfx.FillPolygon(&brush, path.data(), static_cast<INT>(path.size())) == Ok;
    };
    if (!shape({{-4,4},{-2,2},{-1,4},{1,1},{2,2},{4,0},{5,4},{5,9},{4,17},{4,26},
                {3,40},{1,53},{0,64},{-1,63},{-3,68},{-4,67},{-6,69},{-8,66},
                {-8,61},{-7,53},{-6,43},{-5,29},{-5,18}}) ||
        !shape({{-26,23},{-22,20},{-17,20},{-6,18},{2,18},{11,16},{21,15},
                {21,16},{24,16},{26,19},{24,22},{22,23},{18,24},{13,24},
                {6,25},{-5,27},{-15,29},{-25,29},{-24,27},{-26,26},{-25,24}})) return false;
    // Fine uneven bristles keep the ends soft at phone and wallpaper sizes.
    Pen dry(Color(178,249,249,247), (std::max)(.6f, unit * .76f));
    const auto stroke = [&](float x1, float y1, float x2, float y2) {
        return gfx.DrawLine(&dry, cx + x1 * unit, top + y1 * unit,
                            cx + x2 * unit, top + y2 * unit) == Ok;
    };
    if (!stroke(-4.8f,1,-5.9f,32) || !stroke(5.3f,3,4.2f,27) ||
        !stroke(-6.5f,41,-9,64) || !stroke(3.4f,41,.2f,65) ||
        !stroke(-25,21,-3,17) || !stroke(-24,30,-6,27) ||
        !stroke(2,17,22,14) || !stroke(5,26,23,23)) return false;
    Pen pen(ink, (std::max)(1.05f, unit * 2.25f));
    pen.SetLineJoin(LineJoinRound);
    pen.SetStartCap(LineCapRound); pen.SetEndCap(LineCapRound);
    const auto line = [&](std::initializer_list<PointF> points) {
        std::vector<PointF> path;
        for (const auto& p : points) path.push_back(map(bookX, bookY, unit, p));
        return gfx.DrawLines(&pen, path.data(), static_cast<INT>(path.size())) == Ok;
    };
    // Hard cover, inset pages, cloth spine, bookmark, cover cross and three glints.
    return line({{10,35},{40,30},{78,24},{83,55},{88,81},{92,111},{61,116},{24,121},
                 {20,93},{15,68},{10,35}}) &&
           line({{10,35},{2,28},{29,23},{67,18},{70,24}}) &&
           line({{2,28},{6,54},{11,82},{15,113},{24,121}}) &&
           line({{9,30},{32,26},{62,21}}) &&
           line({{30,121},{33,139},{40,134},{47,138},{44,119}}) &&
           line({{48,50},{51,66},{54,85}}) && line({{38,62},{49,60},{62,58}}) &&
           line({{65,10},{63,1}}) && line({{82,15},{88,7}}) && line({{91,29},{99,28}});
}

Result render_sketch(Graphics& gfx, const Card& card, const Credit& credit,
                     float w, float h, float s, float& font_size) {
    const Color ink(249,249,247);
    if (gfx.Clear(Color(35,39,51)) != Ok) return Result::draw_failed;
    FontSet body(L"Garamond", true), ui(L"Segoe UI", false);
    StringFormat fmt(StringFormat::GenericDefault());
    fmt.SetFormatFlags(StringFormatFlagsLineLimit);
    fmt.SetTrimming(StringTrimmingNone);
    fmt.SetAlignment(StringAlignmentCenter);
    fmt.SetLineAlignment(StringAlignmentNear);

    auto source = card.edition + L" \u00b7 " + credit.text;
    const auto split = source.find(L'\n');
    if (split != std::wstring::npos) source.replace(split, 1, L" \u00b7 ");
    const RectF foot_area(w * .06f, 0, w * .88f, s * .19f);
    const auto foot = fit_text(gfx, source, ui.family, FontStyleRegular,
                               (std::max)(8.0f, s * .014f), s * .016f, foot_area, fmt);
    if (!foot) return Result::text_too_long;
    const float foot_y = h - s * .045f - foot->height;
    const float unit = s / 736.0f;
    const float width = (std::min)(w * .706f, s * 1.28f);
    const float left = (w - width) * .5f;
    const float cross_space = 85.0f * unit;
    const float book_height = 142.0f * unit;
    const float gap = .002f * s;
    const auto min_px = (std::max)(15.0f, s * .027f);
    const auto max_px = (std::max)(min_px, (std::min)(w * .059f, s * .075f));
    const auto reference = fit_text(gfx, card.reference, body.family, FontStyleRegular,
                                    (std::max)(10.0f, s * .022f), max_px,
                                    RectF(left, 0, width, h * .135f), fmt);
    if (!reference) return Result::text_too_long;
    const float usable = foot_y - s * .085f - cross_space - gap;
    const float verse_limit = usable - (std::max)(reference->height, book_height);
    const auto verse = fit_text(gfx, card.verse, body.family, FontStyleRegular,
                                min_px, max_px, RectF(left, 0, width, verse_limit), fmt);
    if (!verse) return Result::text_too_long;

    // Keep a small, centered citation directly under the last line. Measure the
    // last visible glyph before tucking the sketch into otherwise empty space.
    const float ref_px = (std::min)(reference->size, verse->size);
    TextFit ref{};
    if (!measure(gfx, card.reference, body.family, FontStyleRegular, ref_px,
                 RectF(left, 0, width, h * .135f), fmt, ref)) return Result::text_too_long;
    const float book_width = 100.0f * unit;
    const float ref_left = (w - ref.width) * .5f;
    const float book_x = (std::max)(s * .045f, (std::min)(left + s * .015f,
                                  ref_left - book_width - s * .034f));
    const bool below = ref_left < book_x + book_width + s * .016f;
    float tuck = 0;
    const auto last = card.verse.find_last_not_of(L" \t\r\n");
    if (!below && last != std::wstring::npos) {
        Font font(body.family, verse->size, FontStyleRegular, UnitPixel);
        RectF last_glyph;
        StringFormat probe(&fmt);
        CharacterRange tail(static_cast<INT>(last), 1);
        Region region;
        if (probe.SetMeasurableCharacterRanges(1, &tail) == Ok &&
            gfx.MeasureCharacterRanges(card.verse.c_str(), static_cast<INT>(card.verse.size()),
                                       &font, RectF(left, 0, width, verse_limit), &probe, 1, &region) == Ok &&
            region.GetBounds(&last_glyph, &gfx) == Ok && last_glyph.Width > 0 &&
            w - last_glyph.GetRight() > book_x + book_width + s * .038f)
            tuck = (std::min)(verse->size * .58f, 24.0f * unit);
    }
    const float ref_offset = cross_space + verse->height + gap;
    const float book_offset = ref_offset - tuck + (below ? ref.height : 0);
    const float bottom = (std::max)(book_offset + book_height, ref_offset + ref.height);
    if (bottom > foot_y - s * .065f) return Result::text_too_long;
    const float top = (std::min)((h - bottom) * .5f + s * .012f, foot_y - s * .024f - bottom);
    if (top < 0) return Result::text_too_long;
    if (!draw_sketch_marks(gfx, ink, w * .5f, top, book_x, top + book_offset, unit) ||
        !draw_text(gfx, card.verse, body.family, FontStyleRegular, *verse,
                   RectF(left, top + cross_space, width, verse_limit), fmt, ink) ||
        !draw_text(gfx, card.reference, body.family, FontStyleRegular, ref,
                   RectF(left, top + ref_offset, width, h * .135f), fmt, ink) ||
        !draw_text(gfx, source, ui.family, FontStyleRegular, *foot,
                   RectF(foot_area.X, foot_y, foot_area.Width, foot_area.Height), fmt,
                   Color(159,165,180))) return Result::draw_failed;
    font_size = verse->size;
    return Result::ok;
}

bool png_path(const std::filesystem::path& path) {
    auto ext = path.extension().wstring();
    for (auto& ch : ext) if (ch >= L'A' && ch <= L'Z') ch = static_cast<wchar_t>(ch + 32);
    return ext == L".png";
}

std::filesystem::path owned_temporary(const std::filesystem::path& absolute_target) {
    // Reserve a unique sibling before GDI+ opens it. Renaming within the same
    // directory keeps the approved destination untouched until encoding succeeds.
    for (int trial = 0; trial < 3; ++trial) {
        GUID id{};
        if (CoCreateGuid(&id) != S_OK) return {};
        wchar_t token[40]{};
        if (!StringFromGUID2(id, token, static_cast<int>(std::size(token)))) return {};
        const auto p = absolute_target.parent_path() / (std::wstring(L".kartu-ayat-") + token + L".tmp");
        const HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                     FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            CloseHandle(h);
            return p;
        }
        if (GetLastError() != ERROR_FILE_EXISTS) return {};
    }
    return {};
}

} // namespace

Rendered render_card(const Card& card, Theme theme) {
    Rendered out;
    if (!valid_card(card)) return out;
    out.actual_size = card.size;
    try {
        const auto runtime = std::make_shared<Runtime>();
        if (!runtime->ready) {
            out.status = Result::renderer_unavailable;
            return out;
        }
        auto image = std::shared_ptr<Bitmap>(
            new Bitmap(card.size.width, card.size.height, PixelFormat32bppARGB),
            [runtime](Bitmap* p) { delete p; });
        if (!image || image->GetLastStatus() != Ok) {
            out.status = Result::renderer_unavailable;
            return out;
        }
        Graphics gfx(image.get());
        if (gfx.GetLastStatus() != Ok || gfx.SetPageUnit(UnitPixel) != Ok ||
            gfx.SetSmoothingMode(SmoothingModeAntiAlias) != Ok ||
            gfx.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit) != Ok) {
            out.status = Result::draw_failed;
            return out;
        }
        const float w = static_cast<float>(card.size.width);
        const float h = static_cast<float>(card.size.height);
        const auto s = (std::min)(w, h);
        const auto credit = credit_for(card.edition);
        if (theme == Theme::sketsa) {
            out.status = render_sketch(gfx, card, credit, w, h, s, out.fit_font);
            if (out.status != Result::ok) return out;
            gfx.Flush(FlushIntentionSync);
            out.export_allowed_ = credit.approved;
            out.image_ = std::move(image);
            return out;
        }
        const auto p = palette(theme);
        const auto inset = w * .113f;
        const auto span = w - 2.0f * inset;
        const RectF verse_box(inset, h * .177f, span, h * .483f);
        const RectF ref_box(inset, h * .704f, span, h * .098f);
        const RectF credit_box(inset, h * .817f, span, h * .117f);
        const std::wstring reference = card.reference + L" \u00b7 " + card.edition;
        FontSet copy(theme == Theme::klasik ? L"Cambria" : L"Georgia", true);
        FontSet ui(L"Segoe UI", false);
        StringFormat format(StringFormat::GenericDefault());
        format.SetFormatFlags(StringFormatFlagsLineLimit);
        format.SetTrimming(StringTrimmingNone);
        format.SetAlignment(p.centered ? StringAlignmentCenter : StringAlignmentNear);
        format.SetLineAlignment(StringAlignmentNear);

        const auto verse = fit_text(gfx, card.verse, copy.family, FontStyleRegular,
                                   (std::max)(15.0f, s * .027f),
                                   s * (w > 1.25f * h ? .085f : .073f), verse_box, format);
        const auto ref = fit_text(gfx, reference, ui.family, FontStyleBold,
                                 (std::max)(10.0f, s * .021f), s * .043f, ref_box, format);
        const auto foot = fit_text(gfx, credit.text, ui.family, FontStyleRegular,
                                  (std::max)(8.0f, s * .016f), s * .022f, credit_box, format);
        if (!verse || !ref || !foot) {
            out.status = Result::text_too_long;
            return out;
        }

        auto centered_text = verse_box;
        const float gap = (std::max)(0.0f, (verse_box.Height - verse->height) * .5f);
        centered_text.Y += gap;
        centered_text.Height -= gap;
        const float divider = h * .684f;
        const float rule = (std::min)(s * .19f, span);
        const float rule_x = p.centered ? (w - rule) * .5f : inset;
        Pen tiny(p.edge, (std::max)(1.0f, s * .0013f));
        if (!decorate(gfx, p, theme, w, h, s) ||
            !draw_text(gfx, card.verse, copy.family, FontStyleRegular, *verse,
                       centered_text, format, p.body) ||
            gfx.DrawLine(&tiny, rule_x, divider, rule_x + rule, divider) != Ok ||
            !draw_text(gfx, reference, ui.family, FontStyleBold, *ref, ref_box, format, p.body) ||
            !draw_text(gfx, credit.text, ui.family, FontStyleRegular, *foot, credit_box, format, p.muted)) {
            out.status = Result::draw_failed;
            return out;
        }
        gfx.Flush(FlushIntentionSync);
        out.status = Result::ok;
        out.fit_font = verse->size;
        out.export_allowed_ = credit.approved;
        out.image_ = std::move(image);
    } catch (const std::bad_alloc&) {
        out.status = Result::renderer_unavailable;
    }
    return out;
}

bool draw_preview(HDC target, const RECT& bounds, const Rendered& card) {
    if (!target || card.status != Result::ok || !card.image_) return false;
    const float w = static_cast<float>(bounds.right - bounds.left);
    const float h = static_cast<float>(bounds.bottom - bounds.top);
    if (w <= 0 || h <= 0) return false;
    const auto iw = static_cast<float>(card.actual_size.width);
    const auto ih = static_cast<float>(card.actual_size.height);
    if (iw <= 0 || ih <= 0) return false;
    const auto scale = (std::min)(w / iw, h / ih);
    const float dw = std::floor(iw * scale);
    const float dh = std::floor(ih * scale);
    if (dw <= 0 || dh <= 0) return false;
    Graphics gfx(target);
    if (gfx.GetLastStatus() != Ok || gfx.SetPageUnit(UnitPixel) != Ok ||
        gfx.SetInterpolationMode(InterpolationModeHighQualityBicubic) != Ok ||
        gfx.SetPixelOffsetMode(PixelOffsetModeHalf) != Ok) return false;
    const float x = static_cast<float>(bounds.left) + std::floor((w - dw) * .5f);
    const float y = static_cast<float>(bounds.top) + std::floor((h - dh) * .5f);
    return gfx.DrawImage(card.image_.get(), RectF(x, y, dw, dh)) == Ok;
}

Result save_png(const Rendered& card, const std::filesystem::path& target) {
    if (card.status != Result::ok || !card.image_) return Result::invalid_input;
    if (!card.can_export()) return Result::export_disabled;
    if (target.empty() || !png_path(target)) return Result::invalid_input;
    std::error_code ec;
    const auto full = std::filesystem::absolute(target, ec);
    if (ec || !std::filesystem::is_directory(full.parent_path(), ec) || ec)
        return Result::save_failed;
    const auto temporary = owned_temporary(full);
    if (temporary.empty()) return Result::save_failed;

    // Built-in Windows GDI+ PNG encoder (lossless).
    const CLSID png_encoder = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
    if (card.image_->Save(temporary.c_str(), &png_encoder, nullptr) == Ok &&
        MoveFileExW(temporary.c_str(), full.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return Result::ok;

    DeleteFileW(temporary.c_str());
    return Result::save_failed;
}

const wchar_t* result_message(Result status) noexcept {
    switch (status) {
    case Result::ok: return L"Kartu ayat siap.";
    case Result::invalid_input: return L"Pilih ayat, ukuran, dan nama file PNG yang valid.";
    case Result::text_too_long: return L"Teks tidak muat tanpa dipotong. Pilih lebih sedikit ayat atau coba rasio lain.";
    case Result::renderer_unavailable: return L"Pratinjau gambar belum bisa dibuat. Coba ukuran yang lebih kecil.";
    case Result::draw_failed: return L"Kartu ayat tidak berhasil digambar.";
    case Result::save_failed: return L"PNG gagal disimpan. Coba folder lain atau ganti nama file.";
    case Result::export_disabled: return L"Edisi ini hanya bisa dipratinjau, tidak bisa diekspor.";
    }
    return L"Kartu ayat belum siap.";
}

} // namespace bible::verse_card
