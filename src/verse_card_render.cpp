#include "verse_card_render.hpp"

#include <objidl.h>
#include <objbase.h>
#include <gdiplus.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cwchar>
#include <cwctype>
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

// The artwork credit and publisher attribution are separate lines. The
// renderer measures both before laying out the verse, including small exports.
std::wstring card_footer(const Credit& credit, std::wstring_view edition = {}) {
    std::wstring footer = L"Desain kartu \u00a9 Joel Hukubun\n";
    if (!edition.empty()) {
        footer += edition;
        footer += L" \u00b7 ";
    }
    const auto split = credit.text.find(L'\n');
    if (split == std::wstring::npos) return footer + credit.text;
    return footer + credit.text.substr(0, split) + L" \u00b7 " + credit.text.substr(split + 1);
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

    const auto source = card_footer(credit, card.edition);
    const RectF foot_area(w * .06f, 0, w * .88f, s * .245f);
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

enum class PaperKind { lawas, stabilo, editorial };

struct PaperDesign {
    Color background, body, reference, credit;
    const wchar_t* font;
    int fontStyle;
    bool centered;
};

PaperDesign paper_design(PaperKind kind) {
    if (kind == PaperKind::lawas)
        return {Color(233,218,193), Color(56,40,32), Color(94,67,48), Color(105,82,61),
                L"Courier New", FontStyleRegular, true};
    if (kind == PaperKind::stabilo)
        return {Color(250,241,237), Color(65,46,51), Color(96,63,75), Color(111,83,91),
                L"Georgia", FontStyleItalic, true};
    return {Color(247,244,235), Color(35,45,42), Color(130,66,48), Color(96,98,85),
            L"Georgia", FontStyleRegular, false};
}

bool paper_background(Graphics& gfx, const PaperDesign& design, PaperKind kind,
                      float w, float h, float s, bool roomy) {
    if (kind != PaperKind::lawas) return gfx.Clear(design.background) == Ok;
    const RectF page(0,0,w,h);
    LinearGradientBrush paper(page, design.background, Color(222,202,176),
                              LinearGradientModeForwardDiagonal);
    const Color tones[] = {Color(218,192,161), Color(238,223,201),
                           Color(242,228,208), Color(223,199,172)};
    const float stops[] = {0, .25f, .64f, 1};
    if (paper.SetInterpolationColors(tones, stops, 4) != Ok ||
        gfx.FillRectangle(&paper, page) != Ok) return false;
    if (!roomy) return true;

    // Little press marks keep the paper warm without making the letters fuzzy.
    // The old fold is only painted into the margins, never over the verse.
    SolidBrush fibers(Color(29,135,88,60));
    std::uint32_t state=0x42a36f21u;
    auto rand_unit = [&]() {
        state=state*1664525u+1013904223u;
        return static_cast<float>((state >> 8u) & 0xffffu)/65535.0f;
    };
    for (int i=0; i<1350; ++i) {
        const float x=rand_unit()*w, y=rand_unit()*h;
        const float grain=(.5f+rand_unit()*1.4f)*s/1080.0f;
        if (gfx.FillEllipse(&fibers,x,y,grain*1.5f,grain) != Ok) return false;
    }
    const float y1=h*.16f, y2=h*.22f;
    const PointF shadow[]={{0,y1},{w,y2},{w,y2+s*.012f},{0,y1+s*.014f}};
    LinearGradientBrush crease(RectF(0,y1,w,y2-y1+s*.018f),
                              Color(30,139,95,62),Color(3,139,95,62),LinearGradientModeVertical);
    Pen ridge(Color(91,253,242,221),(std::max)(1.0f,s*.0021f));
    return gfx.FillPolygon(&crease,shadow,4) == Ok &&
           gfx.DrawLine(&ridge,0.0f,y1-s*.001f,w,y2-s*.001f) == Ok;
}

bool pulse_mark(Graphics& gfx, const std::wstring& text, const FontFamily* family,
                const TextFit& fit, const RectF& area, const StringFormat& fmt, const Color& brushColor) {
    // Mark a literal whole-word phrase, never fabricate a paraphrase. An initial
    // one-word lead-in ("Sebab,") and any leading verse number are not emphasized.
    const auto clause_end = [](wchar_t ch) {
        return std::wstring_view(L",;:.!?/\u2013\u2014\r\n").find(ch) != std::wstring_view::npos;
    };
    const auto token = [](wchar_t ch) {
        return std::iswalnum(ch) != 0 || (ch >= 0x00c0 && ch <= 0x024f) ||
               ch == L'\'' || ch == L'-';
    };
    std::size_t first=0;
    while (first<text.size() && (!token(text[first]) || (text[first]>=L'0'&&text[first]<=L'9'))) ++first;
    if (first == text.size()) return true;
    std::array<std::size_t,5> ends{};
    int count=0;
    for (auto i=first; i<text.size() && count<static_cast<int>(ends.size()); ) {
        while (i<text.size() && token(text[i])) ++i;
        ends[count++]=i;
        const auto word_end=i;
        while (i<text.size() && !token(text[i]) && !clause_end(text[i])) ++i;
        if (i==text.size()) break;
        if (!clause_end(text[i])) continue;
        if (count!=1 || text[i]!=L',') break;
        // A short opening separated by a comma is not the marked phrase.
        if (word_end-first>10) break;
        do { ++i; } while (i<text.size() && !token(text[i]) && text[i]!=L'\r' && text[i]!=L'\n');
        if (i==text.size() || !token(text[i])) break;
        first=i;
        count=0;
    }
    Font font(family,fit.size,FontStyleItalic,UnitPixel);
    if (font.GetLastStatus()!=Ok) return false;
    while (count>0) {
        const auto n = ends[--count]-first;
        if (n<3) continue;
        RectF ink;
        Region region;
        StringFormat probe(&fmt);
        CharacterRange phrase(static_cast<INT>(first),static_cast<INT>(n));
        if (probe.SetMeasurableCharacterRanges(1,&phrase)!=Ok ||
            gfx.MeasureCharacterRanges(text.c_str(),static_cast<INT>(text.size()),&font,area,&probe,1,&region)!=Ok ||
            region.GetBounds(&ink,&gfx)!=Ok) return false;
        if (ink.Width<=0 || ink.Height>font.GetHeight(&gfx)*1.13f) continue;
        const float x=(std::max)(area.X,ink.X-fit.size*.18f);
        const float right=(std::min)(area.GetRight(),ink.GetRight()+fit.size*.19f);
        const float y=ink.Y+ink.Height*.32f, height=ink.Height*.65f;
        const PointF pass[]={{x,y+height*.10f},{x+fit.size*.32f,y+height*.02f},
            {right-fit.size*.14f,y},{right,y+height*.13f},{right-fit.size*.06f,y+height*.70f},
            {right,y+height*.92f},{x+fit.size*.10f,y+height},{x,y+height*.83f}};
        SolidBrush marker(brushColor);
        return gfx.FillPolygon(&marker,pass,static_cast<INT>(std::size(pass)))==Ok;
    }
    return true;
}

bool draw_paper_sprig(Graphics& gfx, float x, float y, float u) {
    const auto pt = [&](float dx,float dy) { return PointF(x+dx*u,y+dy*u); };
    Pen stem(Color(111,129,104),(std::max)(1.0f,u*2.1f));
    stem.SetStartCap(LineCapRound); stem.SetEndCap(LineCapRound);
    if (gfx.DrawBezier(&stem,pt(0,48),pt(20,40),pt(53,20),pt(76,1))!=Ok) return false;
    const auto leaf = [&](float ax,float ay,float bx,float by,float side) {
        const float dx=bx-ax,dy=by-ay;
        GraphicsPath contour;
        const auto a=pt(ax,ay), b=pt(bx,by);
        contour.AddBezier(a,pt(ax+dx*.24f-dy*side,ay+dy*.24f+dx*side),
                          pt(ax+dx*.79f-dy*side,ay+dy*.79f+dx*side),b);
        contour.AddBezier(b,pt(ax+dx*.70f+dy*side*.8f,ay+dy*.70f-dx*side*.8f),
                          pt(ax+dx*.23f+dy*side*.8f,ay+dy*.23f-dx*side*.8f),a);
        contour.CloseFigure();
        SolidBrush fill(Color(199,209,190));
        return gfx.FillPath(&fill,&contour)==Ok && gfx.DrawPath(&stem,&contour)==Ok;
    };
    return leaf(20,39,17,16,.30f) && leaf(32,34,60,39,.25f) &&
           leaf(45,26,44,8,.27f) && leaf(58,16,84,19,.22f) &&
           leaf(68,8,81,0,.28f);
}

Result render_paper_style(Graphics& gfx, const Card& card, const Credit& credit,
                           PaperKind kind, float w, float h, float s, float& font_size) {
    const auto design=paper_design(kind);
    const bool editorial = kind == PaperKind::editorial;
    const bool compact = s < 440.0f || w>h*2.3f || h>w*2.6f;
    FontSet copy(design.font,true), ui(L"Segoe UI",false);
    const auto ref_family=editorial?ui.family:copy.family;
    const int ref_style=editorial?FontStyleBold:FontStyleRegular;
    StringFormat fmt(StringFormat::GenericDefault());
    fmt.SetFormatFlags(StringFormatFlagsLineLimit);
    fmt.SetTrimming(StringTrimmingNone);
    fmt.SetAlignment(design.centered ? StringAlignmentCenter : StringAlignmentNear);
    fmt.SetLineAlignment(StringAlignmentNear);
    StringFormat centered(&fmt);
    centered.SetAlignment(StringAlignmentCenter);
    const auto source = card_footer(credit,card.edition);
    const auto foot = fit_text(gfx,source,ui.family,FontStyleRegular,
                              (std::max)(8.0f,s*.015f),s*.0195f,
                              RectF(w*.06f,0,w*.88f,s*.245f),centered);
    if (!foot) return Result::text_too_long;
    const float foot_y=h-s*.045f-foot->height;

    const float min_px=(std::max)(15.0f,s*.027f);
    const float max_px=(std::max)(min_px,s*(kind==PaperKind::lawas?.052f:(editorial?.078f:.061f)));
    const float desired=(std::min)(w*(kind==PaperKind::lawas?.81f:.755f),s*(editorial?1.68f:1.58f));
    const float relaxed=(std::min)(w*.89f,s*3.3f);
    const float rule_gap=editorial?(compact?s*.043f:s*.076f):0;
    const float verse_gap=s*(compact?.020f:.035f);
    const float top_space=s*(compact?.035f:.058f);
    const float lower_space=s*(compact?.036f:.067f);
    RectF body_area, ref_area;
    std::optional<TextFit> verse, ref;

    // First honor the usual whitespace; if the text is long or the aspect narrow,
    // spend width on words before rejecting it. Never cut text to hold decoration.
    for (const float width : {compact?relaxed:desired,relaxed}) {
        const float x=(w-width)*.5f;
        ref_area=RectF(x,0,width,h*.145f);
        ref=fit_text(gfx,card.reference,ref_family,ref_style,
                     (std::max)(9.0f,s*.020f),s*.034f,ref_area,fmt);
        if (!ref) continue;
        body_area=RectF(x,0,width,foot_y-top_space-lower_space-rule_gap-verse_gap-ref->height);
        verse=fit_text(gfx,card.verse,copy.family,design.fontStyle,min_px,max_px,body_area,fmt);
        if (verse) break;
    }
    if (!verse || !ref) return Result::text_too_long;

    const float block=rule_gap+verse->height+verse_gap+ref->height;
    const float top=(std::min)((h-block)*.5f,foot_y-block-lower_space);
    if (top<top_space) return Result::text_too_long;
    body_area.Y=top+rule_gap;
    ref_area.Y=body_area.Y+verse->height+verse_gap;

    // Avoid long text or custom displays competing with elbows of the ornament.
    const bool roomy=!compact && block<h*.57f && top>h*.24f;
    if (!paper_background(gfx,design,kind,w,h,s,roomy)) return Result::draw_failed;
    if (editorial) {
        Pen rule(design.reference,(std::max)(1.0f,s*.0027f));
        const float x=body_area.X+s*.010f, y=top+s*.017f;
        if (gfx.DrawLine(&rule,x,y,x+s*.102f,y)!=Ok) return Result::draw_failed;
    }
    if (kind == PaperKind::stabilo &&
        !pulse_mark(gfx,card.verse,copy.family,*verse,body_area,fmt,Color(225,195,208)))
        return Result::draw_failed;
    if (kind == PaperKind::stabilo && roomy) {
        const auto sprig_unit=s/768.0f;
        const auto sprig_x=w*.64f, sprig_y=ref_area.Y+ref->height+s*.057f;
        if (sprig_y+sprig_unit*51.0f+lower_space<foot_y &&
            !draw_paper_sprig(gfx,sprig_x,sprig_y,sprig_unit))
            return Result::draw_failed;
    }
    if (!draw_text(gfx,card.verse,copy.family,design.fontStyle,*verse,body_area,fmt,design.body) ||
        !draw_text(gfx,card.reference,ref_family,ref_style,
                   *ref,ref_area,fmt,design.reference) ||
        !draw_text(gfx,source,ui.family,FontStyleRegular,*foot,
                   RectF(w*.06f,foot_y,w*.88f,h-foot_y),centered,design.credit))
        return Result::draw_failed;
    font_size=verse->size;
    return Result::ok;
}

#include "verse_card_warm_art.inl"

// Each wire turns into two round holes in the unprinted left margin.
bool draw_spiral(Graphics& gfx, float h, float s) {
    const Color charcoal(46,44,43);
    Pen wire(charcoal,(std::max)(1.3f,s*.0035f));
    wire.SetLineJoin(LineJoinRound);
    wire.SetStartCap(LineCapRound); wire.SetEndCap(LineCapRound);
    SolidBrush metal(Color(86,82,78)), rim(Color(222,219,212));
    const int count=(std::max)(4,static_cast<int>(std::round((h-s*.064f)/(s*.091f))));
    const float pitch=(h-s*.064f)/static_cast<float>(count);
    const float x=s*.047f, gap=pitch*.19f, bend=s*.008f;
    for(int i=0;i<count;++i) {
        const float y=s*.032f+(static_cast<float>(i)+.5f)*pitch;
        for (const auto yy : {y-gap,y+gap}) {
            if (gfx.FillEllipse(&rim,x-s*.007f,yy-s*.007f,s*.014f,s*.014f)!=Ok ||
                gfx.FillEllipse(&metal,x-s*.005f,yy-s*.005f,s*.010f,s*.010f)!=Ok)
                return false;
        }
        GraphicsPath path;
        const float left=s*.005f;
        path.AddLine(x,y-gap,left+bend,y-gap);
        path.AddBezier(left+bend,y-gap,left,y-gap,left,y-gap+bend*.4f,left,y-gap+bend);
        path.AddLine(left,y-gap+bend,left,y+gap-bend);
        path.AddBezier(left,y+gap-bend,left,y+gap-bend*.4f,left,y+gap,left+bend,y+gap);
        path.AddLine(left+bend,y+gap,x,y+gap);
        if (gfx.DrawPath(&wire,&path)!=Ok) return false;
    }
    return true;
}

Result render_illustrated(Graphics& gfx,const Card& card,const Credit& credit,
                          bool warm,float w,float h,float s,float& font_size) {
    const Color background=warm?Color(255,244,227):Color(253,252,248);
    const Color ink=warm?Color(66,42,41):Color(37,37,36);
    const Color muted=warm?Color(115,84,77):Color(97,96,91);
    const Color citation=warm?Color(126,64,64):ink;
    const float binding=warm?0.0f:s*.068f;
    const float page=w-binding;
    const float center=binding+page*.5f;
    FontSet body(warm?L"Georgia":L"Segoe UI",warm), ui(L"Segoe UI",false);
    const int font_style=warm?FontStyleRegular:FontStyleItalic;
    StringFormat fmt(StringFormat::GenericDefault());
    fmt.SetFormatFlags(StringFormatFlagsLineLimit);
    fmt.SetTrimming(StringTrimmingNone);
    fmt.SetAlignment(StringAlignmentCenter);
    fmt.SetLineAlignment(StringAlignmentNear);
    const auto source=card_footer(credit,card.edition);
    const RectF foot_box(binding+.046f*page,0,.908f*page,s*.245f);
    const auto foot=fit_text(gfx,source,ui.family,FontStyleRegular,
                             (std::max)(8.0f,s*.015f),s*.018f,foot_box,fmt);
    if (!foot) return Result::text_too_long;
    const float foot_y=h-s*.045f-foot->height;
    const float room=foot_y-s*.092f;
    const bool row=warm && w>=h*.98f;
    const float normal=(std::min)(w*.9f,s*(row?1.78f:1.55f));
    const float preferred_art=warm?(row?(std::min)(s*.689f,normal*.422f):
                    (std::min)(s*.69f,room*.54f)):0;
    const float minimum=(std::max)(15.0f,s*.026f);
    const float preferred=s*(warm?.057f:.050f);
    for (const float scale : {1.0f,.68f,.40f,0.0f}) {
        // Compress the illustration first when a longer passage needs room.
        const float side=preferred_art*scale;
        const float art_gap=side>0?s*(row?.048f:.044f):0;
        const float taken=side+art_gap;
        const float total_width=scale<1.0f?page*.90f:(warm?normal:(std::min)(page*.765f,s*1.48f));
        const float box_width=total_width-(row?taken:0);
        const float x=center-total_width*.5f+(row?taken:0);
        const float gap=scale<.5f?s*.024f:s*.038f;
        const auto ref=fit_text(gfx,card.reference,body.family,font_style,
                       (std::max)(9.0f,s*.020f),s*(warm?.041f:.037f),
                       RectF(x,0,box_width,room*.19f),fmt);
        if (!ref) continue;
        const float available=room-(row?0:taken)-gap-ref->height;
        const float target_min=warm && scale>.75f?(std::max)(minimum,s*.036f):minimum;
        const auto verse=fit_text(gfx,card.verse,body.family,font_style,
                                  target_min,preferred,RectF(x,0,box_width,available),fmt);
        if (!verse) continue;
        const float text_height=verse->height+gap+ref->height;
        const float block=row?(std::max)(side,text_height):(taken+text_height);
        const float top=(std::min)((h-block)*.5f,foot_y-s*.052f-block);
        if (top<s*.035f) continue;
        const float y=top+(row?(block-text_height)*.5f:taken);
        if (gfx.Clear(background)!=Ok ||
            (!warm && !draw_spiral(gfx,h,s)) ||
            (side>0 && !draw_warm_pair(gfx,row?center-total_width*.5f:center-side*.5f,
                                        row?top+(block-side)*.5f:top,side)) ||
            !draw_text(gfx,card.verse,body.family,font_style,*verse,
                       RectF(x,y,box_width,available),fmt,ink) ||
            !draw_text(gfx,card.reference,body.family,font_style,*ref,
                       RectF(x,y+verse->height+gap,box_width,room*.19f),fmt,citation) ||
            !draw_text(gfx,source,ui.family,FontStyleRegular,*foot,
                       RectF(foot_box.X,foot_y,foot_box.Width,foot_box.Height),fmt,muted))
            return Result::draw_failed;
        font_size=verse->size;
        return Result::ok;
    }
    return Result::text_too_long;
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
        if (theme == Theme::ilustrasi_hangat || theme == Theme::buku_spiral) {
            out.status = render_illustrated(gfx,card,credit,theme==Theme::ilustrasi_hangat,w,h,s,out.fit_font);
            if (out.status != Result::ok) return out;
            gfx.Flush(FlushIntentionSync);
            out.export_allowed_ = credit.approved;
            out.image_ = std::move(image);
            return out;
        }
        if (theme == Theme::sketsa) {
            out.status = render_sketch(gfx, card, credit, w, h, s, out.fit_font);
            if (out.status != Result::ok) return out;
            gfx.Flush(FlushIntentionSync);
            out.export_allowed_ = credit.approved;
            out.image_ = std::move(image);
            return out;
        }
        if (theme == Theme::kertas_lawas || theme == Theme::catatan_stabilo || theme == Theme::serif_editorial) {
            const auto kind = theme == Theme::kertas_lawas ? PaperKind::lawas :
                              theme == Theme::catatan_stabilo ? PaperKind::stabilo : PaperKind::editorial;
            out.status = render_paper_style(gfx,card,credit,kind,w,h,s,out.fit_font);
            if (out.status != Result::ok) return out;
            gfx.Flush(FlushIntentionSync);
            out.export_allowed_ = credit.approved;
            out.image_ = std::move(image);
            return out;
        }
        const auto p = palette(theme);
        const auto inset = w * .113f;
        const auto span = w - 2.0f * inset;
        const auto source = card_footer(credit);
        const std::wstring reference = card.reference + L" \u00b7 " + card.edition;
        FontSet copy(theme == Theme::klasik ? L"Cambria" : L"Georgia", true);
        FontSet ui(L"Segoe UI", false);
        StringFormat format(StringFormat::GenericDefault());
        format.SetFormatFlags(StringFormatFlagsLineLimit);
        format.SetTrimming(StringTrimmingNone);
        format.SetAlignment(p.centered ? StringAlignmentCenter : StringAlignmentNear);
        format.SetLineAlignment(StringAlignmentNear);

        // Keep the original composition where possible. On very small custom
        // canvases lift the rule and citation instead of clipping a wrapped
        // notice. The lower-right Klasik rule must never cross the credit.
        const auto foot = fit_text(gfx, source, ui.family, FontStyleRegular,
                                   (std::max)(8.0f, s * .016f), s * .022f,
                                   RectF(inset, 0, span, h * .26f), format);
        if (!foot) { out.status = Result::text_too_long; return out; }
        const float floor_y = h * (theme == Theme::klasik ? .88f : .936f);
        const float credit_y = (std::min)(h * .817f, floor_y - foot->height);
        const float lift = h * .817f - credit_y;
        const RectF credit_box(inset, credit_y, span, h * .26f);
        const RectF verse_box(inset, h * .177f, span, h * .483f - lift);
        const RectF ref_box(inset, h * .704f - lift, span, h * .098f);
        const auto verse = fit_text(gfx, card.verse, copy.family, FontStyleRegular,
                                   (std::max)(15.0f, s * .027f),
                                   s * (w > 1.25f * h ? .085f : .073f), verse_box, format);
        const auto ref = fit_text(gfx, reference, ui.family, FontStyleBold,
                                 (std::max)(10.0f, s * .021f), s * .043f, ref_box, format);
        if (!verse || !ref) {
            out.status = Result::text_too_long;
            return out;
        }

        auto centered_text = verse_box;
        const float gap = (std::max)(0.0f, (verse_box.Height - verse->height) * .5f);
        centered_text.Y += gap;
        centered_text.Height -= gap;
        const float divider = h * .684f - lift;
        const float rule = (std::min)(s * .19f, span);
        const float rule_x = p.centered ? (w - rule) * .5f : inset;
        Pen tiny(p.edge, (std::max)(1.0f, s * .0013f));
        if (!decorate(gfx, p, theme, w, h, s) ||
            !draw_text(gfx, card.verse, copy.family, FontStyleRegular, *verse,
                       centered_text, format, p.body) ||
            gfx.DrawLine(&tiny, rule_x, divider, rule_x + rule, divider) != Ok ||
            !draw_text(gfx, reference, ui.family, FontStyleBold, *ref, ref_box, format, p.body) ||
            !draw_text(gfx, source, ui.family, FontStyleRegular, *foot, credit_box, format, p.muted)) {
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

namespace {
#include "verse_card_share.inl"
// Built-in Windows GDI+ PNG encoder (lossless).
const CLSID png_encoder = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
}

bool copy_image(HWND owner, const Rendered& card) {
    return card.can_export() && copy_bitmap_to_clipboard(owner, *card.image_, png_encoder);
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
