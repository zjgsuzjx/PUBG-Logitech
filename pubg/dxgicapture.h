#ifndef DXGICAPTURE_H
#define DXGICAPTURE_H

#include <d3d11.h>
#include <dxgi1_2.h>
#include <opencv2/core.hpp>
#include <QString>
#include <wrl/client.h>

class DXGICapture
{
public:
    static DXGICapture *getInstance();

    bool init();
    void deinit();
    cv::Mat screenShot();
    bool isReady() const { return duplication.Get() != nullptr; }
    QString result;

private:
    Microsoft::WRL::ComPtr<ID3D11Device> device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context;
    Microsoft::WRL::ComPtr<IDXGIOutputDuplication> duplication;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> stagingTexture;
    cv::Mat screen;
};

#endif
