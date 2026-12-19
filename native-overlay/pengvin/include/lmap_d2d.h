// Direct2D, DirectWrite, WIC, Direct3D 11, DXGI and DirectComposition, as far as the mod uses them, for its
// PengVIn build on Linux (see lmap_win32.h).
//
// Nothing is drawn here: a device context records what the mod draws, in pixels, as triangles (shapes and
// pictures) and text boxes, and the swap chain's Present() hands that frame to PengVIn's overlay, which
// draws it on the title's picture (../src/frame.cpp). COM is reduced to reference counting, and
// QueryInterface to the C++ class hierarchy: an object is every interface it derives from.
#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "lmap_win32.h"

namespace lmap_d2d {
struct Image;  // a decoded picture, straight-alpha RGBA (../src/frame.h)
struct Frame;
class Recorder;
}  // namespace lmap_d2d

// ---------------------------------------------------------------- COM

struct IUnknown;
// Known by its address; `cast` gives the interface of an object, or null (none for a CLSID or a pixel format)
struct IID {
    void* (*cast)(IUnknown*);
};
typedef const IID& REFIID;
typedef IID GUID;
typedef IID CLSID;
typedef const IID& REFCLSID;
typedef const GUID& REFWICPixelFormatGUID;

namespace lmap_com {
template <typename T>
const IID& iid() {
    static const IID id{[](IUnknown* obj) -> void* { return dynamic_cast<T*>(obj); }};
    return id;
}
}  // namespace lmap_com
#define __uuidof(T) ::lmap_com::iid<T>()

struct IUnknown {
    IUnknown() = default;
    IUnknown(const IUnknown&) = delete;
    IUnknown& operator=(const IUnknown&) = delete;
    virtual ~IUnknown() = default;
    virtual HRESULT QueryInterface(REFIID iid, void** out);
    ULONG AddRef() { return ++m_refs; }
    ULONG Release() {
        const ULONG left = --m_refs;
        if (left == 0) delete this;
        return left;
    }

private:
    std::atomic<ULONG> m_refs{1};
};

namespace Microsoft::WRL {
template <typename T>
class ComPtr;

// What &ptr gives: the address of the pointer, emptied first, as T** or void**
template <typename T>
class ComPtrRef {
public:
    explicit ComPtrRef(ComPtr<T>* p) : m_p(p) {}
    operator T**() { return m_p->ReleaseAndGetAddressOf(); }
    operator void**() { return reinterpret_cast<void**>(m_p->ReleaseAndGetAddressOf()); }
    ComPtr<T>* owner() const { return m_p; }

private:
    ComPtr<T>* m_p;
};

template <typename T>
class ComPtr {
public:
    ComPtr() = default;
    ComPtr(std::nullptr_t) {}
    ComPtr(T* p) : m_ptr(p) { if (m_ptr) m_ptr->AddRef(); }
    ComPtr(const ComPtr& o) : m_ptr(o.m_ptr) { if (m_ptr) m_ptr->AddRef(); }
    ComPtr(ComPtr&& o) noexcept : m_ptr(std::exchange(o.m_ptr, nullptr)) {}
    ~ComPtr() { Reset(); }

    ComPtr& operator=(const ComPtr& o) {
        ComPtr copy(o);
        std::swap(m_ptr, copy.m_ptr);
        return *this;
    }
    ComPtr& operator=(ComPtr&& o) noexcept {
        ComPtr taken(std::move(o));
        std::swap(m_ptr, taken.m_ptr);
        return *this;
    }
    ComPtr& operator=(T* p) {
        ComPtr copy(p);
        std::swap(m_ptr, copy.m_ptr);
        return *this;
    }
    ComPtr& operator=(std::nullptr_t) {
        Reset();
        return *this;
    }

    T* Get() const { return m_ptr; }
    T* operator->() const { return m_ptr; }
    explicit operator bool() const { return m_ptr != nullptr; }
    T** GetAddressOf() { return &m_ptr; }
    T** ReleaseAndGetAddressOf() {
        Reset();
        return &m_ptr;
    }
    ComPtrRef<T> operator&() { return ComPtrRef<T>(this); }
    void Reset() {
        if (T* p = std::exchange(m_ptr, nullptr)) p->Release();
    }
    template <typename U>
    HRESULT As(ComPtr<U>* out) const {
        if (!m_ptr) return E_NOINTERFACE;
        return m_ptr->QueryInterface(__uuidof(U), reinterpret_cast<void**>(out->ReleaseAndGetAddressOf()));
    }
    template <typename U>
    HRESULT As(ComPtrRef<U> out) const {
        return As(out.owner());
    }

    friend bool operator==(const ComPtr& a, std::nullptr_t) { return a.m_ptr == nullptr; }
    friend bool operator!=(const ComPtr& a, std::nullptr_t) { return a.m_ptr != nullptr; }

private:
    T* m_ptr = nullptr;
};
}  // namespace Microsoft::WRL

namespace lmap_com {
template <typename T>
REFIID iidOf(Microsoft::WRL::ComPtrRef<T>) {
    return iid<T>();
}
template <typename T>
REFIID iidOf(T**) {
    return iid<T>();
}
template <typename T>
void** ppvOf(Microsoft::WRL::ComPtrRef<T> r) {
    return static_cast<void**>(r);
}
template <typename T>
void** ppvOf(T** p) {
    return reinterpret_cast<void**>(p);
}
}  // namespace lmap_com
#define IID_PPV_ARGS(pp) ::lmap_com::iidOf(pp), ::lmap_com::ppvOf(pp)

HRESULT CoCreateInstance(REFCLSID clsid, IUnknown* outer, DWORD context, REFIID iid, void** out);
#define CLSCTX_INPROC_SERVER 0x1ul

// ---------------------------------------------------------------- Direct2D values

typedef uint32_t UINT32;
typedef uint64_t UINT64;

struct D2D1_COLOR_F {
    float r, g, b, a;
};
struct D2D1_POINT_2F {
    float x, y;
};
struct D2D1_SIZE_F {
    float width, height;
};
struct D2D1_SIZE_U {
    UINT32 width, height;
};
struct D2D1_RECT_F {
    float left, top, right, bottom;
};
struct D2D1_ELLIPSE {
    D2D1_POINT_2F point;
    float radiusX, radiusY;
};
struct D2D1_ROUNDED_RECT {
    D2D1_RECT_F rect;
    float radiusX, radiusY;
};
struct D2D1_MATRIX_3X2_F {
    float _11, _12, _21, _22, _31, _32;
};

enum DXGI_FORMAT { DXGI_FORMAT_UNKNOWN = 0, DXGI_FORMAT_B8G8R8A8_UNORM = 87 };
enum D2D1_ALPHA_MODE { D2D1_ALPHA_MODE_UNKNOWN = 0, D2D1_ALPHA_MODE_PREMULTIPLIED = 1, D2D1_ALPHA_MODE_STRAIGHT = 2 };
struct D2D1_PIXEL_FORMAT {
    DXGI_FORMAT format;
    D2D1_ALPHA_MODE alphaMode;
};
enum D2D1_BITMAP_OPTIONS {
    D2D1_BITMAP_OPTIONS_NONE = 0,
    D2D1_BITMAP_OPTIONS_TARGET = 1,
    D2D1_BITMAP_OPTIONS_CANNOT_DRAW = 2,
};
inline D2D1_BITMAP_OPTIONS operator|(D2D1_BITMAP_OPTIONS a, D2D1_BITMAP_OPTIONS b) {
    return static_cast<D2D1_BITMAP_OPTIONS>(static_cast<int>(a) | static_cast<int>(b));
}
struct D2D1_BITMAP_PROPERTIES {
    D2D1_PIXEL_FORMAT pixelFormat;
    float dpiX, dpiY;
};
struct D2D1_BITMAP_PROPERTIES1 {
    D2D1_PIXEL_FORMAT pixelFormat;
    float dpiX, dpiY;
    D2D1_BITMAP_OPTIONS bitmapOptions;
    void* colorContext;
};
enum D2D1_ANTIALIAS_MODE { D2D1_ANTIALIAS_MODE_PER_PRIMITIVE = 0, D2D1_ANTIALIAS_MODE_ALIASED = 1 };
enum D2D1_BITMAP_INTERPOLATION_MODE {
    D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR = 0,
    D2D1_BITMAP_INTERPOLATION_MODE_LINEAR = 1,
};
enum D2D1_INTERPOLATION_MODE {
    D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR = 0,
    D2D1_INTERPOLATION_MODE_LINEAR = 1,
    D2D1_INTERPOLATION_MODE_CUBIC = 2,
    D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC = 5,
};
enum D2D1_DRAW_TEXT_OPTIONS { D2D1_DRAW_TEXT_OPTIONS_NONE = 0, D2D1_DRAW_TEXT_OPTIONS_NO_SNAP = 1, D2D1_DRAW_TEXT_OPTIONS_CLIP = 2 };
enum DWRITE_MEASURING_MODE { DWRITE_MEASURING_MODE_NATURAL = 0 };
enum D2D1_FACTORY_TYPE { D2D1_FACTORY_TYPE_SINGLE_THREADED = 0, D2D1_FACTORY_TYPE_MULTI_THREADED = 1 };
struct D2D1_FACTORY_OPTIONS {
    int debugLevel;
};
enum D2D1_DEVICE_CONTEXT_OPTIONS { D2D1_DEVICE_CONTEXT_OPTIONS_NONE = 0 };
typedef UINT64 D2D1_TAG;

namespace D2D1 {
inline D2D1_COLOR_F ColorF(float r, float g, float b, float a = 1.0f) { return {r, g, b, a}; }
inline D2D1_POINT_2F Point2F(float x = 0.0f, float y = 0.0f) { return {x, y}; }
inline D2D1_SIZE_U SizeU(UINT32 w = 0, UINT32 h = 0) { return {w, h}; }
inline D2D1_RECT_F RectF(float l = 0.0f, float t = 0.0f, float r = 0.0f, float b = 0.0f) { return {l, t, r, b}; }
inline D2D1_ELLIPSE Ellipse(const D2D1_POINT_2F& c, float rx, float ry) { return {c, rx, ry}; }
inline D2D1_ROUNDED_RECT RoundedRect(const D2D1_RECT_F& r, float rx, float ry) { return {r, rx, ry}; }
inline D2D1_PIXEL_FORMAT PixelFormat(DXGI_FORMAT f = DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE a = D2D1_ALPHA_MODE_UNKNOWN) {
    return {f, a};
}
inline D2D1_BITMAP_PROPERTIES1 BitmapProperties1(D2D1_BITMAP_OPTIONS options = D2D1_BITMAP_OPTIONS_NONE,
                                                 D2D1_PIXEL_FORMAT format = PixelFormat(), float dpiX = 96.0f,
                                                 float dpiY = 96.0f, void* colorContext = nullptr) {
    return {format, dpiX, dpiY, options, colorContext};
}

class Matrix3x2F : public D2D1_MATRIX_3X2_F {
public:
    Matrix3x2F() : D2D1_MATRIX_3X2_F{1, 0, 0, 1, 0, 0} {}
    Matrix3x2F(float m11, float m12, float m21, float m22, float dx, float dy)
        : D2D1_MATRIX_3X2_F{m11, m12, m21, m22, dx, dy} {}
    static Matrix3x2F Identity() { return {}; }
    static Matrix3x2F Translation(float x, float y) { return {1, 0, 0, 1, x, y}; }
    static Matrix3x2F Scale(float x, float y, D2D1_POINT_2F c = {0, 0}) {
        return {x, 0, 0, y, c.x - x * c.x, c.y - y * c.y};
    }
    // As Direct2D: a * b applies a first, then b
    friend Matrix3x2F operator*(const D2D1_MATRIX_3X2_F& a, const D2D1_MATRIX_3X2_F& b) {
        return {a._11 * b._11 + a._12 * b._21, a._11 * b._12 + a._12 * b._22,
                a._21 * b._11 + a._22 * b._21, a._21 * b._12 + a._22 * b._22,
                a._31 * b._11 + a._32 * b._21 + b._31, a._31 * b._12 + a._32 * b._22 + b._32};
    }
};
}  // namespace D2D1

// ---------------------------------------------------------------- DirectWrite

enum DWRITE_FACTORY_TYPE { DWRITE_FACTORY_TYPE_SHARED = 0, DWRITE_FACTORY_TYPE_ISOLATED = 1 };
enum DWRITE_FONT_WEIGHT {
    DWRITE_FONT_WEIGHT_NORMAL = 400,
    DWRITE_FONT_WEIGHT_MEDIUM = 500,
    DWRITE_FONT_WEIGHT_SEMI_BOLD = 600,
    DWRITE_FONT_WEIGHT_BOLD = 700,
    DWRITE_FONT_WEIGHT_BLACK = 900,
};
enum DWRITE_FONT_STYLE { DWRITE_FONT_STYLE_NORMAL = 0 };
enum DWRITE_FONT_STRETCH { DWRITE_FONT_STRETCH_NORMAL = 5 };
enum DWRITE_TEXT_ALIGNMENT { DWRITE_TEXT_ALIGNMENT_LEADING = 0, DWRITE_TEXT_ALIGNMENT_TRAILING = 1, DWRITE_TEXT_ALIGNMENT_CENTER = 2 };
enum DWRITE_PARAGRAPH_ALIGNMENT { DWRITE_PARAGRAPH_ALIGNMENT_NEAR = 0, DWRITE_PARAGRAPH_ALIGNMENT_FAR = 1, DWRITE_PARAGRAPH_ALIGNMENT_CENTER = 2 };
enum DWRITE_WORD_WRAPPING { DWRITE_WORD_WRAPPING_WRAP = 0, DWRITE_WORD_WRAPPING_NO_WRAP = 1 };
enum DWRITE_TRIMMING_GRANULARITY { DWRITE_TRIMMING_GRANULARITY_NONE = 0, DWRITE_TRIMMING_GRANULARITY_CHARACTER = 1 };
struct DWRITE_TRIMMING {
    DWRITE_TRIMMING_GRANULARITY granularity;
    UINT32 delimiter;
    UINT32 delimiterCount;
};
struct IDWriteFontCollection : IUnknown {};

struct IDWriteInlineObject : IUnknown {};

struct IDWriteTextFormat : IUnknown {
    HRESULT SetTextAlignment(DWRITE_TEXT_ALIGNMENT a) {
        align = a;
        return S_OK;
    }
    HRESULT SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT a) {
        paragraph = a;
        return S_OK;
    }
    HRESULT SetWordWrapping(DWRITE_WORD_WRAPPING w) {
        wrap = w == DWRITE_WORD_WRAPPING_WRAP;
        return S_OK;
    }
    HRESULT SetTrimming(const DWRITE_TRIMMING* t, IDWriteInlineObject* sign) {
        ellipsis = t && t->granularity != DWRITE_TRIMMING_GRANULARITY_NONE && sign != nullptr;
        return S_OK;
    }

    float size = 12.0f;  // DIPs
    DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL;
    DWRITE_TEXT_ALIGNMENT align = DWRITE_TEXT_ALIGNMENT_LEADING;
    DWRITE_PARAGRAPH_ALIGNMENT paragraph = DWRITE_PARAGRAPH_ALIGNMENT_NEAR;
    bool wrap = true;
    bool ellipsis = false;
};

struct IDWriteFactory : IUnknown {
    HRESULT CreateTextFormat(const wchar_t* family, IDWriteFontCollection* collection, DWRITE_FONT_WEIGHT weight,
                             DWRITE_FONT_STYLE style, DWRITE_FONT_STRETCH stretch, float size, const wchar_t* locale,
                             IDWriteTextFormat** out);
    HRESULT CreateEllipsisTrimmingSign(IDWriteTextFormat* format, IDWriteInlineObject** out);
};
HRESULT DWriteCreateFactory(DWRITE_FACTORY_TYPE type, REFIID iid, IUnknown** out);

// ---------------------------------------------------------------- WIC

struct IWICBitmapSource : IUnknown {
    std::shared_ptr<const lmap_d2d::Image> image;
};
struct IWICBitmapFrameDecode : IWICBitmapSource {};
struct IWICBitmapDecoder : IUnknown {
    HRESULT GetFrame(UINT index, IWICBitmapFrameDecode** out);
    std::shared_ptr<const lmap_d2d::Image> image;
};
struct IWICPalette : IUnknown {};
enum WICDecodeOptions { WICDecodeMetadataCacheOnDemand = 0, WICDecodeMetadataCacheOnLoad = 1 };
enum WICBitmapDitherType { WICBitmapDitherTypeNone = 0 };
enum WICBitmapPaletteType { WICBitmapPaletteTypeCustom = 0 };
struct IWICFormatConverter : IWICBitmapSource {
    HRESULT Initialize(IWICBitmapSource* source, REFWICPixelFormatGUID format, WICBitmapDitherType dither,
                       IWICPalette* palette, double alphaThreshold, WICBitmapPaletteType paletteType);
};
struct IWICImagingFactory : IUnknown {
    // Linux paths are narrow, as std::filesystem::path::c_str() gives them
    HRESULT CreateDecoderFromFilename(const char* path, const GUID* vendor, DWORD access, WICDecodeOptions options,
                                      IWICBitmapDecoder** out);
    HRESULT CreateFormatConverter(IWICFormatConverter** out);
};
extern const CLSID CLSID_WICImagingFactory;
extern const GUID GUID_WICPixelFormat32bppPBGRA;

// ---------------------------------------------------------------- DXGI, Direct3D 11, DirectComposition

struct IDXGIObject : IUnknown {};
struct IDXGIFactory2;
struct IDXGIAdapter : IDXGIObject {
    HRESULT GetParent(REFIID iid, void** out);
};
struct IDXGIDevice : IDXGIObject {
    HRESULT GetAdapter(IDXGIAdapter** out);
};
struct IDXGISurface : IDXGIObject {
    struct IDXGISwapChain1* chain = nullptr;  // not owned: the surface lives no longer than its chain is used
};

enum DXGI_USAGE_FLAGS { DXGI_USAGE_RENDER_TARGET_OUTPUT = 0x20 };
enum DXGI_SWAP_EFFECT { DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL = 3 };
enum DXGI_ALPHA_MODE { DXGI_ALPHA_MODE_UNSPECIFIED = 0, DXGI_ALPHA_MODE_PREMULTIPLIED = 1 };
enum DXGI_SCALING { DXGI_SCALING_STRETCH = 0 };
#define DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT 64u
struct DXGI_SAMPLE_DESC {
    UINT Count, Quality;
};
struct DXGI_SWAP_CHAIN_DESC1 {
    UINT Width, Height;
    DXGI_FORMAT Format;
    BOOL Stereo;
    DXGI_SAMPLE_DESC SampleDesc;
    UINT BufferUsage;
    UINT BufferCount;
    DXGI_SCALING Scaling;
    DXGI_SWAP_EFFECT SwapEffect;
    DXGI_ALPHA_MODE AlphaMode;
    UINT Flags;
};

struct IDXGISwapChain1 : IDXGIObject {
    HRESULT ResizeBuffers(UINT count, UINT w, UINT h, DXGI_FORMAT format, UINT flags);
    HRESULT GetBuffer(UINT index, REFIID iid, void** out);
    HRESULT Present(UINT sync, UINT flags);
    UINT width = 0, height = 0;
    std::shared_ptr<lmap_d2d::Frame> pending;  // the frame drawn into the back buffer, until Present
};
struct IDXGISwapChain2 : IDXGISwapChain1 {
    HRESULT SetMaximumFrameLatency(UINT frames);
    HANDLE GetFrameLatencyWaitableObject();
};
struct IDXGIFactory2 : IDXGIObject {
    HRESULT CreateSwapChainForComposition(IUnknown* device, const DXGI_SWAP_CHAIN_DESC1* desc, void* restrictTo,
                                          IDXGISwapChain1** out);
};

enum D3D_DRIVER_TYPE { D3D_DRIVER_TYPE_UNKNOWN = 0, D3D_DRIVER_TYPE_HARDWARE = 1, D3D_DRIVER_TYPE_WARP = 5 };
enum D3D_FEATURE_LEVEL { D3D_FEATURE_LEVEL_11_0 = 0xb000, D3D_FEATURE_LEVEL_11_1 = 0xb100 };
#define D3D11_SDK_VERSION 7u
#define D3D11_CREATE_DEVICE_BGRA_SUPPORT 0x20u
enum D3D11_USAGE { D3D11_USAGE_DEFAULT = 0, D3D11_USAGE_STAGING = 3 };
#define D3D11_BIND_SHADER_RESOURCE 0x8u
#define D3D11_BIND_RENDER_TARGET 0x20u
#define D3D11_CPU_ACCESS_READ 0x20000u
enum D3D11_MAP { D3D11_MAP_READ = 1 };
struct D3D11_TEXTURE2D_DESC {
    UINT Width, Height, MipLevels, ArraySize;
    DXGI_FORMAT Format;
    DXGI_SAMPLE_DESC SampleDesc;
    D3D11_USAGE Usage;
    UINT BindFlags, CPUAccessFlags, MiscFlags;
};
struct D3D11_MAPPED_SUBRESOURCE {
    void* pData;
    UINT RowPitch, DepthPitch;
};
struct ID3D11Resource : IUnknown {};
struct ID3D11Texture2D : ID3D11Resource {};
struct ID3D11DeviceContext : IUnknown {
    void CopyResource(ID3D11Resource* dst, ID3D11Resource* src) {}
    HRESULT Map(ID3D11Resource* res, UINT sub, D3D11_MAP type, UINT flags, D3D11_MAPPED_SUBRESOURCE* out) {
        return E_NOTIMPL;
    }
    void Unmap(ID3D11Resource* res, UINT sub) {}
};
struct ID3D11Device : IUnknown {
    HRESULT QueryInterface(REFIID iid, void** out) override;
    // The copied window of Proton is not needed here: no texture to copy the picture through
    HRESULT CreateTexture2D(const D3D11_TEXTURE2D_DESC* desc, const void* data, ID3D11Texture2D** out) {
        return E_NOTIMPL;
    }
};
HRESULT D3D11CreateDevice(IDXGIAdapter* adapter, D3D_DRIVER_TYPE type, HMODULE software, UINT flags,
                          const D3D_FEATURE_LEVEL* levels, UINT count, UINT sdk, ID3D11Device** device,
                          D3D_FEATURE_LEVEL* level, ID3D11DeviceContext** context);

struct IDCompositionVisual : IUnknown {
    HRESULT SetContent(IUnknown* content) { return S_OK; }
};
struct IDCompositionTarget : IUnknown {
    HRESULT SetRoot(IDCompositionVisual* visual) { return S_OK; }
};
struct IDCompositionDevice : IUnknown {
    HRESULT CreateTargetForHwnd(HWND hwnd, BOOL topmost, IDCompositionTarget** out);
    HRESULT CreateVisual(IDCompositionVisual** out);
    HRESULT Commit() { return S_OK; }
};
HRESULT DCompositionCreateDevice(IDXGIDevice* device, REFIID iid, void** out);

// ---------------------------------------------------------------- Direct2D objects

struct ID2D1Factory;
struct ID2D1Resource : IUnknown {};
struct ID2D1Image : ID2D1Resource {};
struct ID2D1Bitmap : ID2D1Image {
    D2D1_SIZE_U GetPixelSize() const { return {width, height}; }
    D2D1_SIZE_F GetSize() const { return {width * 96.0f / dpi, height * 96.0f / dpi}; }

    UINT32 width = 0, height = 0;
    float dpi = 96.0f;
    std::shared_ptr<const lmap_d2d::Image> image;  // none for a drawing target
    IDXGISwapChain1* chain = nullptr;               // set for the swap chain's back buffer (not owned)
};
struct ID2D1Bitmap1 : ID2D1Bitmap {};
struct ID2D1Brush : ID2D1Resource {};
struct ID2D1SolidColorBrush : ID2D1Brush {
    void SetColor(const D2D1_COLOR_F& c) { color = c; }
    D2D1_COLOR_F color{0, 0, 0, 1};
};
struct ID2D1StrokeStyle : ID2D1Resource {};

struct ID2D1DeviceContext;
struct ID2D1Device : ID2D1Resource {
    HRESULT CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS options, ID2D1DeviceContext** out);
};

struct ID2D1RenderTarget : ID2D1Resource {
    ID2D1RenderTarget();
    ~ID2D1RenderTarget() override;

    void BeginDraw();
    HRESULT EndDraw(D2D1_TAG* tag1 = nullptr, D2D1_TAG* tag2 = nullptr);
    void Clear(const D2D1_COLOR_F& color);
    void SetTransform(const D2D1_MATRIX_3X2_F& m);
    void SetDpi(float x, float y);
    void GetDpi(float* x, float* y) const;
    D2D1_SIZE_F GetSize() const;
    HRESULT CreateSolidColorBrush(const D2D1_COLOR_F& color, ID2D1SolidColorBrush** out);

    void FillRectangle(const D2D1_RECT_F& r, ID2D1Brush* brush);
    void DrawRectangle(const D2D1_RECT_F& r, ID2D1Brush* brush, float width = 1.0f, ID2D1StrokeStyle* style = nullptr);
    void FillRoundedRectangle(const D2D1_ROUNDED_RECT& r, ID2D1Brush* brush);
    void DrawRoundedRectangle(const D2D1_ROUNDED_RECT& r, ID2D1Brush* brush, float width = 1.0f,
                              ID2D1StrokeStyle* style = nullptr);
    void FillEllipse(const D2D1_ELLIPSE& e, ID2D1Brush* brush);
    void DrawEllipse(const D2D1_ELLIPSE& e, ID2D1Brush* brush, float width = 1.0f, ID2D1StrokeStyle* style = nullptr);
    void DrawLine(D2D1_POINT_2F a, D2D1_POINT_2F b, ID2D1Brush* brush, float width = 1.0f, ID2D1StrokeStyle* style = nullptr);
    void DrawText(const wchar_t* text, UINT32 length, IDWriteTextFormat* format, const D2D1_RECT_F& rect,
                  ID2D1Brush* brush, D2D1_DRAW_TEXT_OPTIONS options = D2D1_DRAW_TEXT_OPTIONS_NONE,
                  DWRITE_MEASURING_MODE mode = DWRITE_MEASURING_MODE_NATURAL);
    void DrawBitmap(ID2D1Bitmap* bitmap, const D2D1_RECT_F* dst = nullptr, float opacity = 1.0f,
                    D2D1_BITMAP_INTERPOLATION_MODE mode = D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
                    const D2D1_RECT_F* src = nullptr);
    void DrawBitmap(ID2D1Bitmap* bitmap, const D2D1_RECT_F& dst, float opacity = 1.0f,
                    D2D1_BITMAP_INTERPOLATION_MODE mode = D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
                    const D2D1_RECT_F* src = nullptr) {
        DrawBitmap(bitmap, &dst, opacity, mode, src);
    }
    void DrawBitmap(ID2D1Bitmap* bitmap, const D2D1_RECT_F& dst, float opacity, D2D1_BITMAP_INTERPOLATION_MODE mode,
                    const D2D1_RECT_F& src) {
        DrawBitmap(bitmap, &dst, opacity, mode, &src);
    }
    void PushAxisAlignedClip(const D2D1_RECT_F& r, D2D1_ANTIALIAS_MODE mode);
    void PopAxisAlignedClip();

protected:
    std::unique_ptr<lmap_d2d::Recorder> m_rec;
    Microsoft::WRL::ComPtr<ID2D1Bitmap> m_target;  // set by the device context
};

struct ID2D1DeviceContext : ID2D1RenderTarget {
    using ID2D1RenderTarget::DrawBitmap;
    void DrawBitmap(ID2D1Bitmap* bitmap, const D2D1_RECT_F* dst, float opacity, D2D1_INTERPOLATION_MODE mode,
                    const D2D1_RECT_F* src = nullptr, const void* perspective = nullptr) {
        DrawBitmap(bitmap, dst, opacity, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, src);
    }
    void SetTarget(ID2D1Image* target);
    // No second context to draw sprites with: pins are drawn directly (PinSprites::init gives up)
    void GetDevice(ID2D1Device** out) const { if (out) *out = nullptr; }
    HRESULT CreateBitmap(D2D1_SIZE_U size, const void* data, UINT32 pitch, const D2D1_BITMAP_PROPERTIES1& props,
                         ID2D1Bitmap1** out);
    HRESULT CreateBitmapFromDxgiSurface(IDXGISurface* surface, const D2D1_BITMAP_PROPERTIES1* props, ID2D1Bitmap1** out);
    HRESULT CreateBitmapFromWicBitmap(IWICBitmapSource* source, const D2D1_BITMAP_PROPERTIES* props, ID2D1Bitmap** out);
};

struct ID2D1Factory : ID2D1Resource {};
struct ID2D1Factory1 : ID2D1Factory {
    HRESULT CreateDevice(IDXGIDevice* device, ID2D1Device** out);
};
HRESULT D2D1CreateFactory(D2D1_FACTORY_TYPE type, REFIID iid, const D2D1_FACTORY_OPTIONS* options, void** out);
