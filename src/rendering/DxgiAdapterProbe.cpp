#include "rendering/DxgiAdapterProbe.h"

#include <windows.h>
#include <dxgi1_2.h>

#include <utility>

namespace bedrockvr::rendering {

namespace {

std::string toUtf8(const wchar_t* value) {
    if (value == nullptr || *value == L'\0') {
        return {};
    }

    const int required = WideCharToMultiByte(CP_UTF8, 0, value, -1, nullptr, 0, nullptr, nullptr);
    if (required <= 1) {
        return {};
    }

    std::string result(static_cast<std::size_t>(required), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value, -1, result.data(), required, nullptr, nullptr);
    result.pop_back();
    return result;
}

} // namespace

std::vector<GraphicsAdapterInfo> enumerateDxgiAdapters() {
    std::vector<GraphicsAdapterInfo> adapters;

    IDXGIFactory1* factory = nullptr;
    const HRESULT factoryResult = CreateDXGIFactory1(
        __uuidof(IDXGIFactory1),
        reinterpret_cast<void**>(&factory)
    );
    if (FAILED(factoryResult) || factory == nullptr) {
        return adapters;
    }

    for (UINT index = 0;; ++index) {
        IDXGIAdapter1* adapter = nullptr;
        const HRESULT adapterResult = factory->EnumAdapters1(index, &adapter);
        if (adapterResult == DXGI_ERROR_NOT_FOUND) {
            break;
        }
        if (FAILED(adapterResult) || adapter == nullptr) {
            break;
        }

        DXGI_ADAPTER_DESC1 description{};
        if (SUCCEEDED(adapter->GetDesc1(&description))) {
            GraphicsAdapterInfo info;
            info.description = toUtf8(description.Description);
            info.vendorId = description.VendorId;
            info.deviceId = description.DeviceId;
            info.flags = description.Flags;
            info.luidLow = description.AdapterLuid.LowPart;
            info.luidHigh = static_cast<std::uint32_t>(description.AdapterLuid.HighPart);
            adapters.push_back(std::move(info));
        }

        adapter->Release();
    }

    factory->Release();
    return adapters;
}

} // namespace bedrockvr::rendering
