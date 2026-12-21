#pragma once
#include <dxgi.h>

namespace mgs5vr {
// Only the swapchain returned to FOX receives these callbacks. The argument
// is always the underlying DXGI object, including during a nested call.
struct SwapchainCapture {
    HRESULT (STDMETHODCALLTYPE* present)(IDXGISwapChain*,UINT,UINT){};
    HRESULT (STDMETHODCALLTYPE* resize)(IDXGISwapChain*,UINT,UINT,UINT,DXGI_FORMAT,UINT){};
};

// Takes over the factory's reference on success. Failure leaves it with the caller.
bool wrapGameSwapchain(IDXGISwapChain** created,SwapchainCapture capture) noexcept;
}
