namespace card_clipboard_detail {

class GlobalMemory {
public:
    explicit GlobalMemory(SIZE_T size) : handle_(GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, size)) {}
    ~GlobalMemory() { if (handle_) GlobalFree(handle_); }
    GlobalMemory(const GlobalMemory&) = delete;
    GlobalMemory& operator=(const GlobalMemory&) = delete;

    HGLOBAL get() const { return handle_; }
    bool publish(UINT format) {
        if (!handle_ || !format || !SetClipboardData(format, handle_)) return false;
        handle_ = nullptr; // Clipboard owns the storage after successful transfer.
        return true;
    }
private:
    HGLOBAL handle_;
};

bool fill_png(Gdiplus::Bitmap& bitmap, const CLSID& encoder, IStream* stream,
              SIZE_T& byte_count) {
    if (bitmap.Save(stream, &encoder, nullptr) != Gdiplus::Ok) return false;
    STATSTG info{};
    if (FAILED(stream->Stat(&info, STATFLAG_NONAME)) || info.cbSize.HighPart ||
        !info.cbSize.LowPart) return false;
    byte_count = info.cbSize.LowPart;
    return true;
}

bool fill_dib(Gdiplus::Bitmap& bitmap, GlobalMemory& memory, UINT width,
              UINT height, SIZE_T pixel_bytes) {
    void* data = GlobalLock(memory.get());
    if (!data) return false;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = static_cast<LONG>(width);
    info.bmiHeader.biHeight = static_cast<LONG>(height);
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 24; // Opaque BGR; avoid ambiguous alpha in BI_RGB.
    info.bmiHeader.biCompression = BI_RGB;
    info.bmiHeader.biSizeImage = static_cast<DWORD>(pixel_bytes);

    HBITMAP handle = nullptr;
    const auto status = bitmap.GetHBITMAP(Gdiplus::Color(255, 255, 255), &handle);
    const HDC dc = (status == Gdiplus::Ok && handle) ? CreateCompatibleDC(nullptr) : nullptr;
    const bool copied = dc &&
        GetDIBits(dc, handle, 0, height,
                  static_cast<BYTE*>(data) + sizeof(BITMAPINFOHEADER),
                  &info, DIB_RGB_COLORS) == static_cast<int>(height);
    if (copied) CopyMemory(data, &info.bmiHeader, sizeof(BITMAPINFOHEADER));
    if (dc) DeleteDC(dc);
    if (handle) DeleteObject(handle);
    GlobalUnlock(memory.get());
    return copied;
}

} // namespace card_clipboard_detail

bool copy_bitmap_to_clipboard(HWND owner, Gdiplus::Bitmap& bitmap, const CLSID& encoder) {
    using namespace card_clipboard_detail;
    const UINT width = bitmap.GetWidth();
    const UINT height = bitmap.GetHeight();
    // Same dimension cap as the card exporter; bound both memory and casts.
    if (!owner || !width || !height || width > 4096 || height > 4096) return false;
    const SIZE_T row_bytes = (static_cast<SIZE_T>(width) * 3 + 3) & ~SIZE_T{3};
    const SIZE_T pixel_bytes = row_bytes * height;
    GlobalMemory dib(sizeof(BITMAPINFOHEADER) + pixel_bytes);
    if (!dib.get() || !fill_dib(bitmap, dib, width, height, pixel_bytes)) return false;

    IStream* stream = nullptr;
    if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &stream))) return false;
    SIZE_T png_size = 0;
    HGLOBAL png_source = nullptr;
    if (!fill_png(bitmap, encoder, stream, png_size)
        || FAILED(GetHGlobalFromStream(stream, &png_source))) {
        stream->Release();
        return false;
    }
    GlobalMemory png(png_size);
    auto* const source = GlobalLock(png_source);
    auto* const dest = png.get() ? GlobalLock(png.get()) : nullptr;
    if (source && dest) CopyMemory(dest, source, png_size);
    if (dest) GlobalUnlock(png.get());
    if (source) GlobalUnlock(png_source);
    stream->Release();
    if (!source || !dest) return false;

    const UINT png_format = RegisterClipboardFormatW(L"PNG");
    const UINT private_format = RegisterClipboardFormatW(L"ExcludeClipboardContentFromMonitorProcessing");
    GlobalMemory private_data(sizeof(DWORD));
    if (!png_format || !private_format || !private_data.get()) return false;
    auto* const flag = static_cast<DWORD*>(GlobalLock(private_data.get()));
    if (!flag) return false;
    *flag = 1;
    GlobalUnlock(private_data.get());

    // Prepare everything before touching the user's current clipboard. The
    // documented Windows privacy format prevents history/cloud sync of the card.
    if (!OpenClipboard(owner)) return false;
    bool copied = false;
    if (EmptyClipboard() && private_data.publish(private_format)) {
        const bool png_published = png.publish(png_format);
        const bool dib_published = dib.publish(CF_DIB);
        copied = png_published || dib_published;
    }
    CloseClipboard();
    return copied;
}
