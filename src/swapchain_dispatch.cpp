#include "mgs5vr/swapchain_dispatch.hpp"
#include <atomic>
#include <new>

namespace mgs5vr {
namespace {
// FOX requests the base swapchain interface. Keep its identity and lifetime
// separate from the real object used by DXGI, the overlay, and scene capture.
// Neither the shared method table nor the Present/Resize entries are patched.
class GameSwapchain final : public IDXGISwapChain {
public:
    GameSwapchain(IDXGISwapChain* chain,SwapchainCapture capture) noexcept
        :chain_(chain),capture_(capture){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** result) override {
        if(!result)return E_POINTER;
        if(id==__uuidof(IUnknown)||id==__uuidof(IDXGIObject)||id==__uuidof(IDXGIDeviceSubObject)
           ||id==__uuidof(IDXGISwapChain)){
            *result=static_cast<IDXGISwapChain*>(this);
            AddRef();
            return S_OK;
        }
        return chain_->QueryInterface(id,result);
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs_; }
    ULONG STDMETHODCALLTYPE Release() override {
        const auto remaining=--refs_;
        if(!remaining){chain_->Release();delete this;}
        return remaining;
    }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID id,UINT size,const void* data) override {
        return chain_->SetPrivateData(id,size,data);
    }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID id,const IUnknown* data) override {
        return chain_->SetPrivateDataInterface(id,data);
    }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID id,UINT* size,void* data) override {
        return chain_->GetPrivateData(id,size,data);
    }
    HRESULT STDMETHODCALLTYPE GetParent(REFIID id,void** result) override { return chain_->GetParent(id,result); }
    HRESULT STDMETHODCALLTYPE GetDevice(REFIID id,void** result) override { return chain_->GetDevice(id,result); }
    HRESULT STDMETHODCALLTYPE Present(UINT interval,UINT flags) override {
        return capture_.present(chain_,interval,flags);
    }
    HRESULT STDMETHODCALLTYPE GetBuffer(UINT index,REFIID id,void** result) override {
        return chain_->GetBuffer(index,id,result);
    }
    HRESULT STDMETHODCALLTYPE SetFullscreenState(BOOL fullscreen,IDXGIOutput* output) override {
        return chain_->SetFullscreenState(fullscreen,output);
    }
    HRESULT STDMETHODCALLTYPE GetFullscreenState(BOOL* fullscreen,IDXGIOutput** output) override {
        return chain_->GetFullscreenState(fullscreen,output);
    }
    HRESULT STDMETHODCALLTYPE GetDesc(DXGI_SWAP_CHAIN_DESC* desc) override { return chain_->GetDesc(desc); }
    HRESULT STDMETHODCALLTYPE ResizeBuffers(UINT count,UINT width,UINT height,DXGI_FORMAT format,UINT flags) override {
        return capture_.resize(chain_,count,width,height,format,flags);
    }
    HRESULT STDMETHODCALLTYPE ResizeTarget(const DXGI_MODE_DESC* target) override { return chain_->ResizeTarget(target); }
    HRESULT STDMETHODCALLTYPE GetContainingOutput(IDXGIOutput** output) override { return chain_->GetContainingOutput(output); }
    HRESULT STDMETHODCALLTYPE GetFrameStatistics(DXGI_FRAME_STATISTICS* stats) override { return chain_->GetFrameStatistics(stats); }
    HRESULT STDMETHODCALLTYPE GetLastPresentCount(UINT* count) override { return chain_->GetLastPresentCount(count); }
private:
    std::atomic<ULONG> refs_{1};
    IDXGISwapChain* const chain_;
    const SwapchainCapture capture_;
};
}
bool wrapGameSwapchain(IDXGISwapChain** created,SwapchainCapture capture) noexcept {
    if(!created||!*created||!capture.present||!capture.resize)return false;
    auto* wrapper=new(std::nothrow) GameSwapchain(*created,capture);
    if(!wrapper)return false;
    *created=wrapper;
    return true;
}
}
