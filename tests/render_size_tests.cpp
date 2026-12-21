#include "mgs5vr/render_size.hpp"
#include "mgs5vr/swapchain_dispatch.hpp"
#include "mgs5vr/log.hpp"
#include <windows.h>
#include <d3d11.h>
#include <wrl/client.h>
#include <MinHook.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
using Microsoft::WRL::ComPtr;
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
namespace {
unsigned capturedFrames{},capturedResizes{},nestedPresents{};
IDXGISwapChain* underlying{};
HRESULT STDMETHODCALLTYPE capturePresent(IDXGISwapChain* swap,UINT interval,UINT flags){
    ++capturedFrames;
    underlying=swap;
    return swap->Present(interval,flags);
}
HRESULT STDMETHODCALLTYPE captureResize(IDXGISwapChain* swap,UINT count,UINT w,UINT h,DXGI_FORMAT format,UINT flags){
    ++capturedResizes;
    if(SUCCEEDED(swap->Present(0,DXGI_PRESENT_TEST)))++nestedPresents;
    return swap->ResizeBuffers(count,w,h,format,flags);
}
void checkCaptureDispatch(IDXGISwapChain* probe,IDXGISwapChain* game){
    require(SUCCEEDED(probe->Present(0,DXGI_PRESENT_TEST))&&!capturedFrames,
            "Other swapchains using the same DXGI implementation must stay untouched");
    require(SUCCEEDED(game->Present(0,DXGI_PRESENT_TEST))&&SUCCEEDED(game->Present(0,0))
            &&capturedFrames==2&&underlying&&underlying!=game,"Forward each game Present once to the original object");
    ComPtr<IUnknown> identity;
    ComPtr<IDXGISwapChain> again;
    require(SUCCEEDED(game->QueryInterface(IID_PPV_ARGS(&identity)))&&SUCCEEDED(identity.As(&again))
            &&again.Get()==game,"Querying the game swapchain keeps its COM identity");
    ComPtr<ID3D11Texture2D> backbuffer;
    require(SUCCEEDED(game->GetBuffer(0,IID_PPV_ARGS(&backbuffer))),"Acquire native backbuffer through the game interface");
    require(game->ResizeBuffers(0,1920,1080,DXGI_FORMAT_UNKNOWN,0)==DXGI_ERROR_INVALID_CALL,
            "Forward DXGI resize failure while a game backbuffer is live");
    backbuffer.Reset();
    require(SUCCEEDED(game->ResizeBuffers(0,1920,1080,DXGI_FORMAT_UNKNOWN,0))&&capturedResizes==2
            &&nestedPresents==2&&capturedFrames==2,"A nested graphics call during resize never loops through capture");
    require(SUCCEEDED(game->Present(0,DXGI_PRESENT_TEST))&&capturedFrames==3,"Game capture resumes after resize");
    auto* untouched=probe;
    require(!mgs5vr::wrapGameSwapchain(&untouched,{capturePresent,nullptr})&&untouched==probe,
            "Partial capture configuration must preserve the native reference");
}
}
int main(int argc,char**){
    HWND probeWindow{},gameWindow{};std::filesystem::path path,logPath;int result=1;
    try {
        const auto suffix=std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
        path=std::filesystem::temp_directory_path()/(L"mgs5vr-display-fixture-"+suffix+L".ini");
        require(!std::filesystem::exists(path),"Fixture path already exists");
        logPath=path;logPath.replace_extension(L".log");
        require(!std::filesystem::exists(logPath),"Fixture log already exists");
        mgs5vr::setLogPath(logPath);
        mgs5vr::installRenderSizeHooks(nullptr,path);
        {std::ofstream out(path);out<<"[display]\nenabled=0\n";}
        mgs5vr::installRenderSizeHooks(nullptr,path);
        {
            std::ifstream input(logPath);
            const auto utf8Path=path.u8string();
            const std::string loggedPath(utf8Path.begin(),utf8Path.end());
            std::string line;
            require(std::getline(input,line)&&line.ends_with("config missing): "+loggedPath),"Report missing display config and path");
            require(std::getline(input,line)&&line.ends_with("expected [display] enabled=1): "+loggedPath),"Report disabled display config and path");
        }
        {std::ofstream out(path);out<<"[display]\nenabled=1\nrender_width=4160\nrender_height=4160\nmirror_width=1280\nmirror_height=720\n";}
        // Both windows remain hidden. No game, headset, or monitor mode changes.
        probeWindow=CreateWindowExW(0,L"STATIC",L"MGS5VR display test probe",WS_OVERLAPPEDWINDOW,0,0,32,32,nullptr,nullptr,nullptr,nullptr);
        gameWindow=CreateWindowExW(0,L"STATIC",argc>1?L"METAL GEAR SOLID V: GROUND ZEROES":L"METAL GEAR SOLID V: THE PHANTOM PAIN",WS_OVERLAPPEDWINDOW,0,0,100,100,nullptr,nullptr,nullptr,nullptr);
        require(probeWindow&&gameWindow,"Create hidden test windows");
        ComPtr<ID3D11Device> device;ComPtr<ID3D11DeviceContext> context;ComPtr<IDXGISwapChain> probe;
        DXGI_SWAP_CHAIN_DESC desc{};desc.BufferDesc.Width=32;desc.BufferDesc.Height=32;desc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count=1;desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;desc.BufferCount=1;desc.OutputWindow=probeWindow;desc.Windowed=TRUE;
        require(SUCCEEDED(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&desc,&probe,&device,nullptr,&context)),"Create test D3D device");
        require(MH_Initialize()==MH_OK,"Initialize test hooks");
        const bool gz=argc>1;
        if(gz)std::filesystem::remove(path);
        mgs5vr::installRenderSizeHooks(probe.Get(),path,gz?mgs5vr::RenderCanvas::fixed:mgs5vr::RenderCanvas::flexible,
                                       {capturePresent,captureResize});
        ComPtr<IDXGIDevice> dxgi;ComPtr<IDXGIAdapter> adapter;ComPtr<IDXGIFactory> factory;ComPtr<IDXGISwapChain> native;
        require(SUCCEEDED(device.As(&dxgi))&&SUCCEEDED(dxgi->GetAdapter(&adapter))&&SUCCEEDED(adapter->GetParent(IID_PPV_ARGS(&factory))),"Find DXGI factory");
        desc.OutputWindow=gameWindow;desc.BufferDesc.Width=1920;desc.BufferDesc.Height=1080;
        require(SUCCEEDED(factory->CreateSwapChain(device.Get(),&desc,&native)),"Create game-like swapchain");
        checkCaptureDispatch(probe.Get(),native.Get());
        require(SUCCEEDED(native->GetDesc(&desc))&&desc.BufferDesc.Width==1920&&desc.BufferDesc.Height==1080&&desc.Windowed,"Display adapter must never override engine-owned render dimensions");
        mgs5vr::observeRenderWindow(native.Get());
        if(!gz){
            RECT bootClient{};GetClientRect(gameWindow,&bootClient);
            require(bootClient.right!=1280,"Do not shrink the bootstrap window before native resources have the requested size");
            require(SUCCEEDED(native->ResizeBuffers(1,4160,4160,DXGI_FORMAT_R8G8B8A8_UNORM,0)),"Native engine may change render size above 4K");
            mgs5vr::observeRenderWindow(native.Get());
        }
        MSG message{};while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)){TranslateMessage(&message);DispatchMessageW(&message);}
        for(int attempt=0;attempt<3;++attempt){
            SetWindowLongPtrW(gameWindow,GWL_STYLE,WS_POPUP|WS_MAXIMIZE);
            SetWindowPos(gameWindow,HWND_TOPMOST,0,0,3840,2160,SWP_NOACTIVATE|SWP_FRAMECHANGED);
            RECT client{};GetClientRect(gameWindow,&client);
            require(client.right==1280&&client.bottom==720,"Native startup must not enlarge PC preview");
            require(!(GetWindowLongPtrW(gameWindow,GWL_STYLE)&(WS_POPUP|WS_MAXIMIZE)),"Full-screen window style must not return");
        }
        require(!IsWindowVisible(gameWindow),"Test window must stay hidden");
        require(SUCCEEDED(native->GetDesc(&desc))&&desc.BufferDesc.Width==(gz?1920u:4160u)&&desc.BufferDesc.Height==(gz?1080u:4160u),"Engine-selected size must be retained");
        require(SUCCEEDED(native->SetFullscreenState(TRUE,nullptr)),"Exclusive request must be converted to windowed");
        BOOL fullscreen{};require(SUCCEEDED(native->GetFullscreenState(&fullscreen,nullptr))&&!fullscreen,"No monitor mode switch");
        native.Reset();probe.Reset();context.Reset();device.Reset();
        std::cout<<"Native "<<desc.BufferDesc.Width<<"x"<<desc.BufferDesc.Height<<" buffer, fixed 1280x720 hidden preview, repeated startup resize and no exclusive fullscreen: passed\n";result=0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';}
    if(gameWindow)DestroyWindow(gameWindow);if(probeWindow)DestroyWindow(probeWindow);
    MH_Uninitialize();if(!path.empty())std::filesystem::remove(path);
    if(!logPath.empty())std::filesystem::remove(logPath);return result;
}
