#pragma once
#include "swapchain_dispatch.hpp"
#include <filesystem>
namespace mgs5vr {
// Independent native render canvas and PC preview; never changes a monitor mode.
enum class RenderCanvas { flexible, fixed };
void installRenderSizeHooks(IDXGISwapChain* probe,SwapchainCapture capture);
void installRenderSizeHooks(IDXGISwapChain* probe,const std::filesystem::path& configuration,
                            RenderCanvas canvas=RenderCanvas::flexible,SwapchainCapture capture={});
void observeRenderWindow(IDXGISwapChain* swap);
}
