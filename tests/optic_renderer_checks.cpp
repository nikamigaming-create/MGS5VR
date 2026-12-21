#include "mgs5vr/mailbox.hpp"
#include "mgs5vr/optic_renderer.hpp"
#include "mgs5vr/optic_markers.hpp"
#include "mgs5vr/input_bridge.hpp"
#include "../src/prop_lighting.hpp"
#include <d3dcompiler.h>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace {
void testSceneMeter(ID3D11Device* device,ID3D11DeviceContext* context){
    using namespace mgs5vr;
    ComPtr<ID3DBlob> code,errors;
    if(FAILED(D3DCompile(prop_light::meter,sizeof(prop_light::meter)-1,"scene light",nullptr,nullptr,
             "main","cs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&errors)))
        throw std::runtime_error(errors?static_cast<const char*>(errors->GetBufferPointer()):"light shader compile");
    prop_light::Meter light;
    if(!light.initialize(device,code->GetBufferPointer(),code->GetBufferSize()))
        throw std::runtime_error("scene light allocation");
    D3D11_TEXTURE2D_DESC d{};d.Width=d.Height=96;d.ArraySize=d.MipLevels=d.SampleDesc.Count=1;
    d.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
    d.Format=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    ComPtr<ID3D11Texture2D> scene,staging;
    ComPtr<ID3D11RenderTargetView> target;ComPtr<ID3D11ShaderResourceView> input;
    checkHr(device->CreateTexture2D(&d,nullptr,&scene),"Create lighting scene");
    checkHr(device->CreateRenderTargetView(scene.Get(),nullptr,&target),"Create lighting target");
    checkHr(device->CreateShaderResourceView(scene.Get(),nullptr,&input),"Create lighting source");
    d.Width=2;d.Height=1;d.BindFlags=0;d.Format=DXGI_FORMAT_R32G32B32A32_FLOAT;
    d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    checkHr(device->CreateTexture2D(&d,nullptr,&staging),"Create lighting readback");
    EyeFrame eye{};eye.projected=true;eye.activation=19;eye.sourceSequence=101;eye.sampleTime=1000;
    const std::array<float,16> view{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    const auto measure=[&](float red,float green,float blue,bool cabin=false){
        const float rgb[]{red,green,blue,1};
        context->ClearRenderTargetView(target.Get(),rgb);
        context->CSSetShaderResources(1,1,input.GetAddressOf());
        if(!light.update(context,input.Get(),eye,view,cabin,false)||!light.matches(eye))
            throw std::runtime_error("no scene light for current eye");
        ComPtr<ID3D11ShaderResourceView> original;
        context->CSGetShaderResources(1,1,&original);
        if(original.Get()!=input.Get())throw std::runtime_error("scene meter changed game binding");
        ID3D11ShaderResourceView* empty=nullptr;context->CSSetShaderResources(1,1,&empty);
        ComPtr<ID3D11Resource> data;
        light.samples[light.active].view->GetResource(&data);
        context->CopyResource(staging.Get(),data.Get());
        D3D11_MAPPED_SUBRESOURCE read{};
        checkHr(context->Map(staging.Get(),0,D3D11_MAP_READ,0,&read),"Read scene light");
        std::array<float,8> sample{};
        std::memcpy(sample.data(),read.pData,sizeof(sample));
        context->Unmap(staging.Get(),0);
        for(float value:sample)if(!std::isfinite(value))throw std::runtime_error("invalid scene meter output");
        return sample;
    };
    const auto cool=measure(.010f,.014f,.017f);
    eye.eye=1;
    const auto stereo=measure(.15f,.18f,.21f);
    if(stereo!=cool||cool[0]>=cool[2]||cool[1]<.1f||cool[1]>.23f)
        throw std::runtime_error("stereo light mismatch or incorrect sRGB decode");
    eye.eye=0;++eye.sourceSequence;eye.sampleTime+=11;
    const auto next=measure(.12f,.067f,.031f);
    ++eye.activation;++eye.sourceSequence;eye.sampleTime+=11;
    const auto warm=measure(.12f,.067f,.031f);
    if(warm[0]<=warm[2]||warm[3]*warm[0]<=cool[3]*cool[0]*5
       ||next[0]<=cool[0]||next[0]>=warm[0]*.55f)throw std::runtime_error("light adaptation or reset");
    ++eye.sourceSequence;eye.sampleTime+=11;
    const auto cabin=measure(0,0,0,true);
    if(cabin[3]<=warm[3]||cabin[0]<.27f||cabin[0]>.6f)
        throw std::runtime_error("cabin transition or dark floor");
    std::cout<<"Stereo scene light, binding restore, adaptation and cabin floor passed. Night / dawn red "
        <<cool[0]<<" / "<<warm[0]<<"\n";
}
}
int opticRendererChecks(){
    using namespace mgs5vr;
    try{
        ComPtr<ID3D11Device> device;ComPtr<ID3D11DeviceContext> context;
        const D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
        checkHr(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,&level,1,D3D11_SDK_VERSION,
            &device,nullptr,&context),"Create asset-free optic fixture");
        testSceneMeter(device.Get(),context.Get());
        D3D11_TEXTURE2D_DESC desc{};desc.Width=desc.Height=128;desc.MipLevels=desc.ArraySize=1;
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
        ComPtr<ID3D11Texture2D> target,scene;ComPtr<ID3D11RenderTargetView> targetView,sceneView;
        checkHr(device->CreateTexture2D(&desc,nullptr,&target),"Create optic target");
        checkHr(device->CreateTexture2D(&desc,nullptr,&scene),"Create optic scene");
        checkHr(device->CreateRenderTargetView(target.Get(),nullptr,&targetView),"Create optic target view");
        checkHr(device->CreateRenderTargetView(scene.Get(),nullptr,&sceneView),"Create optic source view");
        const float blue[]{0,0,1,1},green[]{0,1,0,1};
        context->ClearRenderTargetView(targetView.Get(),blue);context->ClearRenderTargetView(sceneView.Get(),green);
        auto* bound=targetView.Get();context->OMSetRenderTargets(1,&bound,nullptr);
        const D3D11_VIEWPORT viewport{0,0,128,128,0,1};context->RSSetViewports(1,&viewport);
        // Native-style +Z view with an ocular normal toward the eye. The
        // fixture tests real shader compilation, pixels and restored state;
        // it is not a substitute for the equipped game's sight geometry.
        const std::array<float,16> world{1,0,0,0,0,1,0,0,0,0,-1,0,0,0,.1f,1};
        const std::array<float,16> view{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        const std::array<float,16> projection{2,0,0,0,0,2,0,0,0,0,0,1,0,0,.03f,0};
        if(!drawPhysicalWeaponScope(context.Get(),world,view,projection,.02f,4,scene.Get()))
            throw std::runtime_error("Weapon lens shaders or draw failed");
        ComPtr<ID3D11RenderTargetView> restored;ComPtr<ID3D11DepthStencilView> restoredDepth;
        context->OMGetRenderTargets(1,&restored,&restoredDepth);
        if(restored.Get()!=bound||restoredDepth)throw std::runtime_error("Optic changed native target/depth binding");
        desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> readback;checkHr(device->CreateTexture2D(&desc,nullptr,&readback),"Create optic readback");
        context->CopyResource(readback.Get(),target.Get());D3D11_MAPPED_SUBRESOURCE mapped{};
        checkHr(context->Map(readback.Get(),0,D3D11_MAP_READ,0,&mapped),"Read optic pixels");
        const auto sample=[&](UINT x,UINT y){
            const auto* p=static_cast<const unsigned char*>(mapped.pData)+y*mapped.RowPitch+x*4;
            return std::array<unsigned char,4>{p[0],p[1],p[2],p[3]};
        };
        const bool image=sample(74,54)[1]>240&&sample(74,54)[2]<10;
        const bool outside=sample(20,20)==std::array<unsigned char,4>{0,0,255,255};
        const bool reticle=sample(64,54)[1]<180;
        context->Unmap(readback.Get(),0);
        if(!image||!outside||!reticle)throw std::runtime_error("Weapon lens image, aperture or reticle pixels are incorrect");
        // A reflex dot stays at the optic's bearing for either eye and while
        // leaning. A dot painted at glass centre follows the shifted housing.
        for(float eyeShift:{-.01f,0.f,.01f}){
            context->ClearRenderTargetView(targetView.Get(),blue);
            auto shifted=view;shifted[12]=eyeShift;
            if(!drawPhysicalWeaponScope(context.Get(),world,shifted,projection,.02f,1,nullptr,true))
                throw std::runtime_error("Collimator draw failed");
            context->CopyResource(readback.Get(),target.Get());
            checkHr(context->Map(readback.Get(),0,D3D11_MAP_READ,0,&mapped),"Read collimated dot pixels");
            double weight=0,xSum=0;
            for(UINT y=0;y<128;++y)for(UINT x=0;x<128;++x){
                const auto pixel=sample(x,y);weight+=pixel[0];xSum+=(x+.5)*pixel[0];
            }
            context->Unmap(readback.Get(),0);
            if(weight<1||std::abs(xSum/weight-64.)>.6)
                throw std::runtime_error("Collimator dot follows the glass instead of the optical bearing");
        }
        // Actual D3D pixels: a lens passing the near plane must not be depth
        // clamped across the user's normal eye image.
        for(float z:{.015f,-.02f}){
            context->ClearRenderTargetView(targetView.Get(),blue);
            auto crossing=world;crossing[14]=z;
            drawPhysicalWeaponScope(context.Get(),crossing,view,projection,.02f,4,scene.Get());
            context->CopyResource(readback.Get(),target.Get());
            checkHr(context->Map(readback.Get(),0,D3D11_MAP_READ,0,&mapped),"Read near-eye scope pixels");
            bool untouched=true;
            for(UINT y=0;y<128&&untouched;++y)for(UINT x=0;x<128;++x)
                if(sample(x,y)!=std::array<unsigned char,4>{0,0,255,255}){untouched=false;break;}
            context->Unmap(readback.Get(),0);
            if(!untouched)throw std::runtime_error("Near-eye scope obscures the surrounding world");
        }
        stopPhysicalOpticRenderer();
        // Resolve compact world labels at a raster size large enough to
        // measure their actual pixels, independent of the desktop mirror.
        constexpr UINT markerRaster=512;
        targetView.Reset();target.Reset();readback.Reset();
        desc.Width=desc.Height=markerRaster;desc.Usage=D3D11_USAGE_DEFAULT;desc.CPUAccessFlags=0;
        desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
        checkHr(device->CreateTexture2D(&desc,nullptr,&target),"Create world marker target");
        checkHr(device->CreateRenderTargetView(target.Get(),nullptr,&targetView),"Create world marker target view");
        desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        checkHr(device->CreateTexture2D(&desc,nullptr,&readback),"Create world marker readback");
        bound=targetView.Get();context->OMSetRenderTargets(1,&bound,nullptr);
        const D3D11_VIEWPORT markerViewport{0,0,float(markerRaster),float(markerRaster),0,1};
        context->RSSetViewports(1,&markerViewport);
        headCamera().configure(true);headCamera().track({},true,steadyMilliseconds());headCamera().toggle();
        const auto frame=headCamera().resolveCurrent(1,{});
        OpticWaypoints markers;markers.activation=frame.activation;markers.count=markers.points.size();
        for(auto& marker:markers.points)marker={{0,0,3},1};
        const auto markerCenter=[&](float translation,bool expired,HudMode mode=HudMode::full,bool enemyMarkers=true){
            context->ClearRenderTargetView(targetView.Get(),blue);
            auto shifted=view;shifted[12]=translation;
            markers.sampleTime=steadyMilliseconds()-(expired?1000:0);
            drawWorldWaypoints(context.Get(),shifted,projection,{},markers,mode,enemyMarkers);
            restored.Reset();restoredDepth.Reset();context->OMGetRenderTargets(1,&restored,&restoredDepth);
            if(restored.Get()!=bound||restoredDepth)throw std::runtime_error("World markers changed native target/depth binding");
            context->CopyResource(readback.Get(),target.Get());
            checkHr(context->Map(readback.Get(),0,D3D11_MAP_READ,0,&mapped),"Read world marker pixels");
            unsigned count{};double total{};UINT minX=markerRaster,minY=markerRaster,maxX=0,maxY=0;
            for(UINT y=0;y<markerRaster;++y)for(UINT x=0;x<markerRaster;++x){const auto pixel=sample(x,y);
                if(pixel[0]>180&&pixel[2]<100){++count;total+=x;
                    minX=std::min(minX,x);minY=std::min(minY,y);maxX=std::max(maxX,x);maxY=std::max(maxY,y);}
            }
            const bool clearCorner=sample(4,4)==std::array<unsigned char,4>{0,0,255,255};
            context->Unmap(readback.Get(),0);
            if(!clearCorner)throw std::runtime_error("World marker draw touched unrelated background");
            if(count&&!markers.points[0].letter&&(maxX-minX+1>16||maxY-minY+1>16))
                throw std::runtime_error("Enemy world tag obscures more than its compact label envelope");
            return count?total/count:-1.;
        };
        const auto left=markerCenter(.3f,false),right=markerCenter(-.3f,false),stale=markerCenter(0,true);
        for(auto& marker:markers.points)marker.letter=0;
        const auto enemies=markerCenter(0,false,HudMode::binocularsOnly,true);
        const auto disabled=markerCenter(0,false,HudMode::full,false);
        const auto hudOff=markerCenter(0,false,HudMode::off,true);
        headCamera().configure(false);stopPhysicalOpticRenderer();
        if(left<0||right<0||left-right<20||stale!=-1)
            throw std::runtime_error("World marker projection, crowded marker upload or stale-source rejection failed");
        if(enemies<0||disabled!=-1||hudOff!=-1)
            throw std::runtime_error("Enemy marker toggle/HUD Off did not change actual shader pixels");
        std::cout<<"Asset-free scope shader compilation, aperture/reticle pixels and target restoration passed.\n";
        std::cout<<"World marker per-eye motion, crowded uploads, stale-source rejection and target restoration passed.\n";
        return 0;
    }catch(const std::exception& e){
        stopPhysicalOpticRenderer();std::cerr<<"Optic renderer: "<<e.what()<<'\n';return 1;
    }
}
