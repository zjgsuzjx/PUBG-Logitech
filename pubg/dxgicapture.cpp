#include "dxgicapture.h"
#include "cvutils.h"

#include <cstring>

using Microsoft::WRL::ComPtr;

namespace {
QString formatError(HRESULT error)
{
    return QStringLiteral("DXGI 0x%1").arg(static_cast<unsigned long>(error), 8, 16, QLatin1Char('0'));
}

class FrameLease
{
public:
    explicit FrameLease(IDXGIOutputDuplication *duplication) : duplication(duplication) {}
    ~FrameLease() { duplication->ReleaseFrame(); }

private:
    IDXGIOutputDuplication *duplication;
};
}

bool DXGICapture::init()
{
    if (isReady())
        return true;

    result.clear();
    const auto fail = [this](HRESULT error) {
        deinit();
        result = formatError(error);
        return false;
    };

    const HMONITOR primary = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    ComPtr<IDXGIFactory1> factory;
    HRESULT status = CreateDXGIFactory1(IID_PPV_ARGS(factory.GetAddressOf()));
    if (FAILED(status))
        return fail(status);

    for (UINT adapterIndex = 0; ; ++adapterIndex) {
        ComPtr<IDXGIAdapter1> adapter;
        status = factory->EnumAdapters1(adapterIndex, adapter.GetAddressOf());
        if (FAILED(status))
            return fail(status);

        for (UINT outputIndex = 0; ; ++outputIndex) {
            ComPtr<IDXGIOutput> output;
            status = adapter->EnumOutputs(outputIndex, output.GetAddressOf());
            if (status == DXGI_ERROR_NOT_FOUND)
                break;
            if (FAILED(status))
                return fail(status);

            DXGI_OUTPUT_DESC description{};
            status = output->GetDesc(&description);
            if (FAILED(status))
                return fail(status);
            if (description.Monitor != primary)
                continue;
            if (description.Rotation != DXGI_MODE_ROTATION_IDENTITY)
                return fail(DXGI_ERROR_UNSUPPORTED);

            status = D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0,
                nullptr, 0, D3D11_SDK_VERSION, device.GetAddressOf(), nullptr, context.GetAddressOf());
            if (FAILED(status))
                return fail(status);

            ComPtr<IDXGIOutput1> output1;
            status = output.As(&output1);
            if (FAILED(status))
                return fail(status);
            status = output1->DuplicateOutput(device.Get(), duplication.GetAddressOf());
            if (FAILED(status))
                return fail(status);
            return true;
        }
    }
}

void DXGICapture::deinit()
{
    stagingTexture.Reset();
    duplication.Reset();
    context.Reset();
    device.Reset();
    screen.release();
}

cv::Mat DXGICapture::screenShot()
{
    if (!isReady())
        return {};

    ComPtr<IDXGIResource> resource;
    DXGI_OUTDUPL_FRAME_INFO info{};
    const HRESULT status = duplication->AcquireNextFrame(1, &info, resource.GetAddressOf());
    if (status == DXGI_ERROR_ACCESS_LOST || status == DXGI_ERROR_DEVICE_REMOVED) {
        deinit();
        init();
        return {};
    }
    if (FAILED(status))
        return {};

    FrameLease frame(duplication.Get());
    if (info.LastPresentTime.QuadPart == 0)
        return {};

    ComPtr<ID3D11Texture2D> source;
    if (FAILED(resource.As(&source)))
        return {};
    D3D11_TEXTURE2D_DESC description{};
    source->GetDesc(&description);
    if (!stagingTexture) {
        description.MipLevels = 1;
        description.ArraySize = 1;
        description.Usage = D3D11_USAGE_STAGING;
        description.BindFlags = 0;
        description.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        description.MiscFlags = 0;
        if (FAILED(device->CreateTexture2D(&description, nullptr, stagingTexture.GetAddressOf())))
            return {};
    }

    context->CopyResource(stagingTexture.Get(), source.Get());
    screen.create(static_cast<int>(description.Height), static_cast<int>(description.Width), CV_8UC4);
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (FAILED(context->Map(stagingTexture.Get(), 0, D3D11_MAP_READ, 0, &mapped)))
        return {};

    const auto rowSize = static_cast<size_t>(screen.cols) * screen.elemSize();
    if (mapped.RowPitch < rowSize) {
        context->Unmap(stagingTexture.Get(), 0);
        return {};
    }
    const auto *pixels = static_cast<const unsigned char *>(mapped.pData);
    for (int row = 0; row < screen.rows; ++row)
        std::memcpy(screen.ptr(row), pixels + static_cast<size_t>(row) * mapped.RowPitch, rowSize);
    context->Unmap(stagingTexture.Get(), 0);

#if BPIX == 4
    return screen;
#else
    cv::Mat bgr;
    cv::cvtColor(screen, bgr, cv::COLOR_BGRA2BGR);
    return bgr;
#endif
}

DXGICapture *DXGICapture::getInstance()
{
    static DXGICapture capture;
    return &capture;
}
