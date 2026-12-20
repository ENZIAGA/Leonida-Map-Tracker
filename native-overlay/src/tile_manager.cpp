#include "tile_manager.h"
#include "map_data.h"
#include "vicehook_dyn.h"

namespace lmap {

bool IconAtlasManager::init(const std::filesystem::path& baseDir, ID2D1DeviceContext* dc) {
    shutdown();
    if (!dc) return false;

    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_PPV_ARGS(&m_wic));
    if (FAILED(hr)) {
        vh::log("WIC factory creation failed: 0x%08X", static_cast<unsigned>(hr));
        return false;
    }

    m_gsAtlas = loadBitmapFromFile(dc, baseDir / "icons" / "gamersky_atlas.png");
    m_mgAtlas = loadBitmapFromFile(dc, baseDir / "icons" / "mapgenie_atlas.png");
    int own = 0;
    for (int i = 0; i < Config::kIconAtlases; ++i) {
        m_ownAtlas[i] = loadBitmapFromFile(dc, baseDir / "icons" / (std::string(Config::iconAtlasName(i)) + "_atlas.png"));
        if (m_ownAtlas[i]) ++own;
    }
    vh::log("IconAtlasManager: gsAtlas=%d mgAtlas=%d own atlases=%d", m_gsAtlas ? 1 : 0, m_mgAtlas ? 1 : 0, own);
    return (m_gsAtlas || m_mgAtlas || own > 0);
}

IconArt IconAtlasManager::art(MapSource src, const Category* cat) const {
    ID2D1Bitmap* own = ownAtlas();
    if (own && cat && cat->ownRect.valid()) {
        const D2D1_SIZE_U size = own->GetPixelSize();
        const IconRect& r = cat->ownRect;
        if (static_cast<int64_t>(r.x) + r.w <= size.width && static_cast<int64_t>(r.y) + r.h <= size.height) {
            return {own, true};
        }
    }
    return {src == MapSource::MapGenie ? m_mgAtlas.Get() : m_gsAtlas.Get(), false};
}

void IconAtlasManager::shutdown() {
    m_gsAtlas.Reset();
    m_mgAtlas.Reset();
    for (auto& atlas : m_ownAtlas) atlas.Reset();
    m_wic.Reset();
}

Microsoft::WRL::ComPtr<ID2D1Bitmap> IconAtlasManager::loadBitmapFromFile(
    ID2D1DeviceContext* dc, const std::filesystem::path& path) {
    std::error_code ec;  // a folder that cannot be looked at is a missing file, not an exception
    if (!m_wic || !dc || !std::filesystem::exists(path, ec)) return nullptr;
    Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
    if (FAILED(m_wic->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                                                WICDecodeMetadataCacheOnLoad, &decoder))) {
        return nullptr;
    }
    Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> frame;
    if (FAILED(decoder->GetFrame(0, &frame))) return nullptr;
    Microsoft::WRL::ComPtr<IWICFormatConverter> conv;
    if (FAILED(m_wic->CreateFormatConverter(&conv))) return nullptr;
    if (FAILED(conv->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA,
                                WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) {
        return nullptr;
    }
    Microsoft::WRL::ComPtr<ID2D1Bitmap> bmp;
    if (FAILED(dc->CreateBitmapFromWicBitmap(conv.Get(), nullptr, &bmp))) return nullptr;
    return bmp;
}

bool loadPictureRgba(const std::filesystem::path& path, std::vector<uint8_t>& rgba, int& width, int& height) {
#ifdef _MSC_VER
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) return false;
    Microsoft::WRL::ComPtr<IWICImagingFactory> wic;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)))) return false;
    Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
    if (FAILED(wic->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder))) {
        return false;
    }
    Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> frame;
    if (FAILED(decoder->GetFrame(0, &frame))) return false;
    Microsoft::WRL::ComPtr<IWICFormatConverter> conv;
    if (FAILED(wic->CreateFormatConverter(&conv))) return false;
    // Straight alpha, as VISE takes it: 32bppRGBA, the bytes in R, G, B, A order
    if (FAILED(conv->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0,
                                WICBitmapPaletteTypeCustom))) {
        return false;
    }
    UINT w = 0, h = 0;
    if (FAILED(conv->GetSize(&w, &h)) || w == 0 || h == 0 || w > 8192 || h > 8192) return false;
    std::vector<uint8_t> pixels(static_cast<size_t>(w) * h * 4);
    if (FAILED(conv->CopyPixels(nullptr, w * 4, static_cast<UINT>(pixels.size()), pixels.data()))) return false;
    rgba = std::move(pixels);
    width = static_cast<int>(w);
    height = static_cast<int>(h);
    return true;
#else
    (void)path; (void)rgba; (void)width; (void)height;
    return false;
#endif
}

}  // namespace lmap
