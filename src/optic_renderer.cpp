#include "mgs5vr/optic_renderer.hpp"
#include "mgs5vr/core.hpp"
#include "mgs5vr/eyepatch.hpp"
#include "mgs5vr/field_gear.hpp"
#include "mgs5vr/optic_rig.hpp"
#include "mgs5vr/optic_markers.hpp"
#include "mgs5vr/optic_native_lighting_probe.hpp"
#include "mgs5vr/input_bridge.hpp"
#include "mgs5vr/log.hpp"
#include "mgs5vr/scene_capture.hpp"
#include "mgs5vr/opening_selector.hpp"
#include "mgs5vr/wrist_selector.hpp"
#include "mgs5vr/cabin_studio_store.hpp"
#include "mgs5vr/native_text_input.hpp"
#include <windows.h>
#include "retail_model.hpp"
#include "cabin_models.hpp"
#include <d3d11_1.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <map>
#include "pouch_models.hpp"
#include "prop_lighting.hpp"
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <type_traits>
#include <tuple>
#include <vector>

namespace {
using Microsoft::WRL::ComPtr;

using mgs5vr::retail::Vertex;
using mgs5vr::retail::RetailModel;
using mgs5vr::retail::RetailTexture;
using mgs5vr::retail::readRetailDds;
using mgs5vr::retail::readRetailFmdl;
using mgs5vr::retail::ownedAssetDigest;

struct Constants {
    float mvp[16]{};
    float world[16]{};
    float baseColor[4]{};
    float eyeAndLight[4]{};
};
struct NativeMaterialConstants {
    float mvp[16]{};
    float worldView[16]{};
};

struct IdroidVertex {
    float position[3]{};
    float normal[3]{};
    float color[4]{};
};

struct IdroidConstants {
    float mvp[16]{};
    float world[16]{};
    float baseColor[4]{};
};

struct LensVertex {
    float position[3]{};
    float aperture[2]{};
};

struct LensConstants {
    float mvp[16]{};
    float sampleCenter[4]{}; // source UV center, magnification, weapon reticle
    float viewport[4]{}; // target width, height, unused, unused
};

struct MarkerVertex {float x{},y{};float r{},g{},b{},a{1};};

// Center of the large, front-facing ocular recess on the imported retail FMDL.
// The runtime reflects FMDL X on import; this is the exact post-reflection
// socket measured from the +Z rim, with a small forward relief bias.
constexpr auto ocularCenter=mgs5vr::binocularOcularCenter;
constexpr float ocularRadius=mgs5vr::binocularOcularRadius;

struct RetailGpuAsset {
    ComPtr<ID3D11Buffer> vertices;
    ComPtr<ID3D11Buffer> indices;
    ComPtr<ID3D11ShaderResourceView> diffuse;
    std::filesystem::path modelPath;
    std::filesystem::path diffusePath;
    UINT indexCount{};
    bool ready{};
    bool molded{};
    float minZ{},maxZ{};
    std::vector<Vertex> bindVertices;
    ComPtr<ID3D11Buffer> doorVertices,doorIndices;
    UINT doorIndexCount{};
    mgs5vr::Vec3 hinge{};
    float lid{-1};
};

std::filesystem::path gameRoot(){
    std::array<wchar_t,32768> path{};
    const auto count=GetModuleFileNameW(nullptr,path.data(),static_cast<DWORD>(path.size()));
    if(!count||count>=path.size())return {};
    return std::filesystem::path(path.data()).parent_path();
}

std::filesystem::path retailBinocularPath(){
    const auto root=gameRoot();
    if(root.empty())return {};
    std::array<wchar_t,32768> configured{};
    const auto ini=root/L"mgs5vr.ini";
    const auto length=GetPrivateProfileStringW(L"optics",L"binocular_fmdl",
        L"retail-assets\\Assets\\tpp\\item\\tel\\Scenes\\tel0_main0_def.fmdl",
        configured.data(),static_cast<DWORD>(configured.size()),ini.c_str());
    if(!length||length>=configured.size())return {};
    std::filesystem::path path(configured.data());
    if(path.is_relative())path=root/path;
    return path;
}

std::filesystem::path retailBinocularDiffusePath(){
    const auto root=gameRoot();
    if(root.empty())return {};
    std::array<wchar_t,32768> configured{};
    const auto ini=root/L"mgs5vr.ini";
    const auto length=GetPrivateProfileStringW(L"optics",L"binocular_diffuse_dds",
        L"retail-assets\\Assets\\tpp\\item\\tel\\Pictures\\tel0_main0_def_c00_bsm.dds",
        configured.data(),static_cast<DWORD>(configured.size()),ini.c_str());
    if(!length||length>=configured.size())return {};
    std::filesystem::path path(configured.data());
    if(path.is_relative())path=root/path;
    return path;
}

std::filesystem::path retailBinocularMaterialPath(const wchar_t* key,const wchar_t* filename){
    const auto root=gameRoot();if(root.empty())return {};
    const auto fallback=retailBinocularDiffusePath().parent_path()/filename;
    std::array<wchar_t,32768> configured{};
    const auto length=GetPrivateProfileStringW(L"optics",key,fallback.c_str(),configured.data(),
        static_cast<DWORD>(configured.size()),(root/L"mgs5vr.ini").c_str());
    if(!length||length>=configured.size())return {};
    std::filesystem::path path(configured.data());return path.is_relative()?root/path:path;
}

std::filesystem::path openingAssetPath(const wchar_t* key,const wchar_t* fallback){
    const auto root=gameRoot();
    if(root.empty())return {};
    std::array<wchar_t,32768> configured{};
    const auto ini=root/L"mgs5vr.ini";
    const auto length=GetPrivateProfileStringW(L"opening",key,fallback,configured.data(),
        static_cast<DWORD>(configured.size()),ini.c_str());
    if(!length||length>=configured.size())return {};
    std::filesystem::path path(configured.data());
    if(path.is_relative())path=root/path;
    return path;
}

bool createRetailDiffuseView(ID3D11Device* device,const RetailTexture& diffuse,
    ComPtr<ID3D11ShaderResourceView>& output,bool srgb=true){
    if(!device||!diffuse.width||!diffuse.height||diffuse.mipData.empty())return false;
    D3D11_TEXTURE2D_DESC description{};description.Width=diffuse.width;description.Height=diffuse.height;
    description.MipLevels=static_cast<UINT>(diffuse.mipData.size());description.ArraySize=1;
    description.Format=srgb?(diffuse.format==DXGI_FORMAT_BC1_UNORM?DXGI_FORMAT_BC1_UNORM_SRGB:DXGI_FORMAT_BC3_UNORM_SRGB)
        :diffuse.format;
    description.SampleDesc.Count=1;description.Usage=D3D11_USAGE_IMMUTABLE;description.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    std::vector<D3D11_SUBRESOURCE_DATA> data;data.reserve(diffuse.mipData.size());
    uint32_t width=diffuse.width;
    for(const auto& mip:diffuse.mipData){
        D3D11_SUBRESOURCE_DATA level{};level.pSysMem=mip.data();
        const uint32_t blockBytes=diffuse.format==DXGI_FORMAT_BC1_UNORM?8u:16u;
        level.SysMemPitch=std::max<uint32_t>(1,(width+3)/4)*blockBytes;
        data.push_back(level);width=std::max<uint32_t>(1,width/2);
    }
    ComPtr<ID3D11Texture2D> texture;
    if(FAILED(device->CreateTexture2D(&description,data.data(),texture.GetAddressOf())))return false;
    D3D11_SHADER_RESOURCE_VIEW_DESC view{};view.Format=description.Format;
    view.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;view.Texture2D.MostDetailedMip=0;
    view.Texture2D.MipLevels=static_cast<UINT>(diffuse.mipData.size());
    return SUCCEEDED(device->CreateShaderResourceView(texture.Get(),&view,output.ReleaseAndGetAddressOf()));
}

bool createRetailGpuAsset(ID3D11Device* device,RetailGpuAsset& asset,
    const std::filesystem::path& modelPath,const std::filesystem::path& diffusePath,const char* label,
    std::string_view attachedModel={}){
    if(!device||modelPath.empty()||diffusePath.empty())return false;
    std::string failure;const auto model=readRetailFmdl(modelPath,failure,-1,!attachedModel.empty());
    if(model&&!attachedModel.empty()&&model->sha256!=attachedModel)return false;
    if(!model){mgs5vr::log(std::string("Opening ")+label+" FMDL load failed: "+failure);return false;}
    const auto diffuse=readRetailDds(diffusePath,failure);
    if(!diffuse){mgs5vr::log(std::string("Opening ")+label+" diffuse load failed: "+failure);return false;}
    if(model->vertices.empty()||model->indices.empty()
       ||model->vertices.size()>std::numeric_limits<UINT>::max()/sizeof(Vertex)
       ||model->indices.size()>std::numeric_limits<UINT>::max()/sizeof(uint16_t))return false;
    D3D11_BUFFER_DESC vertexDescription{};vertexDescription.ByteWidth=static_cast<UINT>(model->vertices.size()*sizeof(Vertex));
    vertexDescription.Usage=D3D11_USAGE_IMMUTABLE;
    vertexDescription.BindFlags=D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vertexData{};vertexData.pSysMem=model->vertices.data();
    if(FAILED(device->CreateBuffer(&vertexDescription,&vertexData,asset.vertices.ReleaseAndGetAddressOf())))return false;
    auto bodyIndices=model->indices;std::vector<uint16_t> doorIndices;
    if(model->sha256=="26fa26a4814aa3271e06392a1bdf96bd2120b597bd89de79b7ff588b8d8dbea7"){
        bodyIndices.clear();
        // The owned player has a static front cover. Its control bone is a
        // small lever, not a door. Separate complete cover triangles and add
        // a VR hinge at the authored upper cover edge; retain its native UVs.
        for(size_t face=0;face<model->indices.size();face+=3){
            bool front=true;float normal{};
            for(size_t i=0;i<3;++i){const auto& vertex=model->vertices[model->indices[face+i]];
                front=front&&vertex.position[2]>=.010f;normal+=vertex.normal[2];}
            auto& target=front&&normal>1.8f?doorIndices:bodyIndices;
            target.insert(target.end(),model->indices.begin()+face,model->indices.begin()+face+3);
        }
        if(!doorIndices.empty()){
            asset.bindVertices=model->vertices;asset.hinge={0,.040f,model->max[2]};
            auto doorDescription=vertexDescription;doorDescription.Usage=D3D11_USAGE_DYNAMIC;
            doorDescription.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
            if(FAILED(device->CreateBuffer(&doorDescription,&vertexData,&asset.doorVertices)))return false;
            D3D11_BUFFER_DESC indices{};indices.ByteWidth=static_cast<UINT>(doorIndices.size()*sizeof(uint16_t));
            indices.Usage=D3D11_USAGE_IMMUTABLE;indices.BindFlags=D3D11_BIND_INDEX_BUFFER;
            D3D11_SUBRESOURCE_DATA data{};data.pSysMem=doorIndices.data();
            if(FAILED(device->CreateBuffer(&indices,&data,&asset.doorIndices)))return false;
            asset.doorIndexCount=static_cast<UINT>(doorIndices.size());
        }
    }
    D3D11_BUFFER_DESC indexDescription{};indexDescription.ByteWidth=static_cast<UINT>(bodyIndices.size()*sizeof(uint16_t));
    indexDescription.Usage=D3D11_USAGE_IMMUTABLE;indexDescription.BindFlags=D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA indexData{};indexData.pSysMem=bodyIndices.data();
    if(FAILED(device->CreateBuffer(&indexDescription,&indexData,asset.indices.ReleaseAndGetAddressOf()))
       ||!createRetailDiffuseView(device,*diffuse,asset.diffuse))return false;
    asset.minZ=model->min[2];asset.maxZ=model->max[2];
    asset.modelPath=modelPath;asset.diffusePath=diffusePath;asset.indexCount=static_cast<UINT>(bodyIndices.size());asset.ready=true;
    std::ostringstream message;message<<"Opening "<<label<<" FMDL loaded path="<<modelPath.string()
        <<" bytes="<<std::filesystem::file_size(modelPath)<<" vertices="<<model->vertices.size()
        <<" triangles="<<model->indices.size()/3<<" bounds="<<model->min[0]<<","<<model->min[1]<<","<<model->min[2]<<".."
        <<model->max[0]<<","<<model->max[1]<<","<<model->max[2];mgs5vr::log(message.str());
    return true;
}

const char* vertexShaderSource=R"HLSL(
cbuffer ViewModel : register(b0) {
    row_major float4x4 mvp;
    row_major float4x4 world;
    float4 baseColor;
    float4 eyeAndLight;
};
struct VSIn { float3 position : POSITION; float3 normal : NORMAL; float2 uv : TEXCOORD0; };
struct VSOut { float4 position : SV_POSITION; float3 normal : NORMAL0; float2 uv : TEXCOORD0; float3 toEye : TEXCOORD1; };
VSOut main(VSIn input) {
    VSOut output;
    output.position = mul(float4(input.position, 1.0), mvp);
    output.normal = mul(float4(input.normal, 0.0), world).xyz;
    output.uv = input.uv;
    output.toEye = eyeAndLight.xyz - mul(float4(input.position,1),world).xyz;
    return output;
}
)HLSL";

const char* pixelShaderSource=R"HLSL(
cbuffer ViewModel : register(b0) {
    row_major float4x4 mvp;
    row_major float4x4 world;
    float4 baseColor;
    float4 eyeAndLight;
};
Texture2D retailDiffuse : register(t0);
Texture2D<float4> sceneLight : register(t1);
SamplerState retailSampler : register(s0);
struct PSIn { float4 position : SV_POSITION; float3 normal : NORMAL0; float2 uv : TEXCOORD0; float3 toEye : TEXCOORD1; };
float4 main(PSIn input) : SV_TARGET {
    float3 albedo=retailDiffuse.Sample(retailSampler,input.uv).rgb;
    if(baseColor.x<0)return float4(albedo,1);
    const bool molded=baseColor.x==2;
    float3 n=input.normal*rsqrt(max(1.e-6,dot(input.normal,input.normal)));
    float3 v=input.toEye*rsqrt(max(1.e-6,dot(input.toEye,input.toEye)));
    float4 sky=float4(1,1,1,molded?.42:.22);
    float4 key=float4(normalize(float3(-.45,.75,-.55)),molded?.54:.78);
    if(eyeAndLight.w>.5){
        sky=sceneLight.Load(int3(0,0,0));
        key=sceneLight.Load(int3(1,0,0));
    }
    // Shared, scene-referred lighting. Skin-side shadow, cool upward fill,
    // warm ground bounce and the softer reflection on worn metal all scale
    // with the same native radiance. Only display faces bypass the meter.
    float up=saturate(n.y*.5+.5);
    float3 bounce=lerp(float3(.72,.63,.56),float3(.98,1.04,1.13),up);
    float nl=saturate(dot(n,key.xyz));
    float nv=saturate(abs(dot(n,v)));
    float3 h=v+key.xyz;
    h*=rsqrt(max(1.e-5,dot(h,h)));
    float gloss=molded?saturate(input.uv.y):.32;
    float fresnel=.038+.16*pow(1-nv,4);
    float spec=pow(saturate(dot(n,h)),lerp(12,80,gloss));
    float3 lit=albedo*(sky.a*bounce+key.w*nl);
    lit+=gloss*(fresnel*spec*nl*key.w*3.8+sky.a*.17*fresnel*(.2+up));
    return float4(sky.rgb*lit,1);
}
)HLSL";

// This emits the exact native 4MT PS input signature. Its material/normal
// response remains in the verified native pixel shader, not a custom light.
const char* nativeMaterialVertexSource=R"HLSL(
cbuffer NativeOpticView : register(b0) {
    row_major float4x4 mvp;
    row_major float4x4 worldView;
};
struct VSIn {float3 position:POSITION;float3 normal:NORMAL;float4 tangent:TANGENT;float2 uv:TEXCOORD0;};
struct VSOut {
    float4 position:SV_POSITION;
    float4 color:COLOR0;
    float2 uv:TEXCOORD0;
    float3 tangent:TEXCOORD5;
    float3 binormal:TEXCOORD6;
    float3 normal:TEXCOORD7;
};
VSOut main(VSIn input) {
    VSOut output;
    output.position=mul(float4(input.position,1),mvp);
    output.normal=normalize(mul(float4(input.normal,0),worldView).xyz);
    output.tangent=normalize(mul(float4(input.tangent.xyz,0),worldView).xyz);
    output.binormal=normalize(cross(output.normal,output.tangent))*input.tangent.w;
    output.color=float4(1,1,1,1);
    output.uv=input.uv;
    return output;
}
)HLSL";

const char* idroidVertexShaderSource=R"HLSL(
cbuffer IdroidView : register(b0) {
    row_major float4x4 mvp;
    row_major float4x4 world;
    float4 baseColor;
};
struct VSIn { float3 position : POSITION; float3 normal : NORMAL; float4 color : COLOR; };
struct VSOut { float4 position : SV_POSITION; float3 normal : NORMAL0; float4 color : COLOR0; };
VSOut main(VSIn input) {
    VSOut output;
    output.position=mul(float4(input.position,1.0),mvp);
    output.normal=mul(float4(input.normal,0.0),world).xyz;
    output.color=input.color;
    return output;
}
)HLSL";

const char* idroidPixelShaderSource=R"HLSL(
cbuffer IdroidView : register(b0) {
    row_major float4x4 mvp;
    row_major float4x4 world;
    float4 baseColor;
};
struct PSIn { float4 position : SV_POSITION; float3 normal : NORMAL0; float4 color : COLOR0; };
float4 main(PSIn input) : SV_TARGET {
    float3 n=normalize(input.normal);
    float light=.35+.65*saturate(dot(n,normalize(float3(-.35,.8,-.5))));
    return float4(input.color.rgb*light*baseColor.rgb,input.color.a*baseColor.a);
}
)HLSL";

const char* lensVertexShaderSource=R"HLSL(
cbuffer LensView : register(b0) {
    row_major float4x4 mvp;
    float4 sampleCenter;
    float4 viewport;
};
struct VSIn { float3 position : POSITION; float2 aperture : APERTURE; };
struct VSOut { float4 position : SV_POSITION; float2 aperture : APERTURE; };
VSOut main(VSIn input) {
    VSOut output;
    output.position = mul(float4(input.position, 1.0), mvp);
    output.aperture = input.aperture;
    // The lens stays on the physical ocular at every distance. Expanding it
    // into screen space covered the normal world and reversed its X direction
    // on approach, creating a changing zoom/mirror transition.
    return output;
}
)HLSL";

const char* lensPixelShaderSource=R"HLSL(
cbuffer LensView : register(b0) {
    row_major float4x4 mvp;
    float4 sampleCenter;
    float4 viewport;
};
Texture2D nativeScene : register(t0);
SamplerState sceneSampler : register(s0);
struct PSIn { float4 position : SV_POSITION; float2 aperture : APERTURE; };
float4 main(PSIn input) : SV_TARGET {
    if (dot(input.aperture,input.aperture)>1.0) discard;
    if(sampleCenter.w>2.5) {
        // A 1x collimator retains the native transparent glass and stereo
        // scene. Only its sight point emits light; no copied lens image.
        float edgeWidth=max(length(fwidth(input.aperture)),0.0001);
        float dotMask=1.0-smoothstep(0.018-edgeWidth,0.018+edgeWidth,length(input.aperture-viewport.zw));
        if(dotMask<=0.001) discard;
        return float4(1.0,0.035,0.015,dotMask);
    }
    // Perspective-correct coordinates on the physical ocular, independent
    // of its size or position in either HMD eye. Zoom is rendered by the
    // device camera, never manufactured by cropping the HMD image.
    float2 sourceUv=float2(0.5+0.5*input.aperture.x,0.5-0.5*input.aperture.y);
    float4 color=nativeScene.SampleLevel(sceneSampler,saturate(sourceUv),0.0);
    if(sampleCenter.w>1.5) {
        float edgeWidth=max(length(fwidth(input.aperture)),0.0001);
        float dotMask=1.0-smoothstep(0.018-edgeWidth,0.018+edgeWidth,length(input.aperture));
        color.rgb=lerp(color.rgb,float3(1.0,0.035,0.015),dotMask);
    } else if(sampleCenter.w>0.5) {
        // A world-scale weapon reticle: never a head-locked aiming overlay.
        float2 pixelWidth=max(fwidth(input.aperture),float2(0.0001,0.0001));
        float2 stroke=1.0-smoothstep(pixelWidth*0.65,pixelWidth*1.35,abs(input.aperture));
        float cross=max(stroke.x,stroke.y);
        color.rgb=lerp(color.rgb,float3(0.01,0.01,0.01),cross);
    }
    float edge=1.0-smoothstep(0.92,1.0,length(input.aperture));
    color.rgb*=edge;
    return color;
}
)HLSL";

const char* wristHintPixelShaderSource=R"HLSL(
Texture2D hint : register(t0);
SamplerState hintSampler : register(s0);
struct PSIn { float4 position : SV_POSITION; float2 aperture : APERTURE; };
float4 main(PSIn input) : SV_TARGET { return hint.Sample(hintSampler,input.aperture); }
)HLSL";

thread_local const mgs5vr::EyeFrame* activePropEye{};
struct Resources {
    ComPtr<ID3D11Device> device;
    mgs5vr::prop_light::Meter meter;
    ComPtr<ID3D11Texture2D> lightCopy;
    ComPtr<ID3D11ShaderResourceView> lightCopyView;
    bool meterLogged{};
    ComPtr<ID3D11Buffer> vertices;
    ComPtr<ID3D11Buffer> indices;
    ComPtr<ID3D11Buffer> constants;
    ComPtr<ID3D11Buffer> lensVertices;
    ComPtr<ID3D11Buffer> lensConstants;
    ComPtr<ID3D11VertexShader> vertexShader;
    ComPtr<ID3D11PixelShader> pixelShader;
    ComPtr<ID3D11VertexShader> lensVertexShader;
    ComPtr<ID3D11PixelShader> lensPixelShader;
    ComPtr<ID3D11ShaderResourceView> diffuse;
    ComPtr<ID3D11ShaderResourceView> nativeNormal,nativeSpecular,nativeMaterialMap;
    ComPtr<ID3D11VertexShader> nativeMaterialVertexShader;
    ComPtr<ID3D11PixelShader> nativeMaterialPixelShader;
    ComPtr<ID3D11InputLayout> nativeMaterialInputLayout;
    ComPtr<ID3D11Buffer> nativeMaterialView,nativeMaterialParameters;
    std::array<float,4> nativeMaterialIndices{};
    bool nativeMaterialRecognized{},nativeMaterialAttempted{},nativeMaterialReady{},nativeMaterialReported{};
    ComPtr<ID3D11Texture2D> sceneCopy;
    ComPtr<ID3D11ShaderResourceView> scene;
    ComPtr<ID3D11RenderTargetView> sceneOverlayTarget;
    ComPtr<ID3D11Buffer> markerVertices;
    ComPtr<ID3D11VertexShader> markerVertexShader;
    ComPtr<ID3D11PixelShader> markerPixelShader;
    ComPtr<ID3D11InputLayout> markerInputLayout;
    ComPtr<ID3D11RasterizerState> markerRasterizer;
    ComPtr<ID3D11DepthStencilState> markerDepth;
    ComPtr<ID3D11BlendState> eyepatchBlend;
    RetailGpuAsset eyepatch;
    ComPtr<ID3D11VertexShader> eyepatchVs;
    ComPtr<ID3D11PixelShader> eyepatchPs;
    ComPtr<ID3D11InputLayout> eyepatchLayout;
    ComPtr<ID3D11SamplerState> eyepatchSampler;
    bool eyepatchAttempted{};
    ComPtr<ID3D11DepthStencilState> markerMaskWrite,markerMaskRead;
    ComPtr<ID3D11Texture2D> markerMaskTexture;
    ComPtr<ID3D11DepthStencilView> markerMask;
    ComPtr<ID3D11SamplerState> sampler;
    ComPtr<ID3D11SamplerState> lensSampler;
    ComPtr<ID3D11InputLayout> inputLayout;
    ComPtr<ID3D11InputLayout> lensInputLayout;
    ComPtr<ID3D11RasterizerState> rasterizer;
    ComPtr<ID3D11RasterizerState> lensRasterizer;
    ComPtr<ID3D11DepthStencilState> depthStencil;
    ComPtr<ID3D11DepthStencilState> reversedDepthStencil;
    ComPtr<ID3D11DepthStencilState> lensDepthStencil;
    ComPtr<ID3D11DepthStencilState> reversedLensDepthStencil;
    ComPtr<ID3D11BlendState> blend;
    ComPtr<ID3D11BlendState> nativeHousingDepthOnlyBlend;
    std::array<mgs5vr::OpticNativeLightingSource,2> nativeInsertedSources;
    std::array<bool,2> nativeInsertedValid{};
    std::array<uint64_t,2> nativeInsertedGeneration{};
    ComPtr<ID3D11Buffer> idroidVertices;
    ComPtr<ID3D11Buffer> idroidCursorVertices;
    ComPtr<ID3D11Buffer> idroidConstants;
    ComPtr<ID3D11VertexShader> idroidVertexShader;
    ComPtr<ID3D11PixelShader> idroidPixelShader;
    ComPtr<ID3D11InputLayout> idroidInputLayout;
    ComPtr<ID3D11RasterizerState> idroidRasterizer;
    ComPtr<ID3D11DepthStencilState> idroidDepthStencil;
    ComPtr<ID3D11DepthStencilState> idroidReversedDepthStencil;
    ComPtr<ID3D11BlendState> idroidBlend;
    ComPtr<ID3D11Texture2D> housingDepth;
    ComPtr<ID3D11DepthStencilView> housingDepthView;
    RetailGpuAsset studioCamera,studioShutter,studioKeycap,studioKeyboard;
    RetailGpuAsset studioMarker,studioNotes,studioStickyBack,studioPhotoBack,studioViewfinder,studioFocus;
    RetailGpuAsset cameraTouch,markerTouch,notesTouch;
    std::array<RetailGpuAsset,2> paperTouch,pinPreview;
    RetailGpuAsset idroidGuidance,rocketGuidanceRim;
    float idroidGuidanceWidth{},idroidGuidanceAspect{};
    std::array<RetailGpuAsset,44> studioKeys;
    std::array<RetailGpuAsset,6> studioButtonFaces,studioDisabledFaces;
    RetailGpuAsset studioButtonHover,studioResume,studioConfirmControl,studioCancelControl,studioCameraStatus,studioGallery,studioPaperConfirmation,
        studioCancel,studioDelete,studioChoiceHover,studioCaption,studioKeyHover;
    mgs5vr::StudioPhotoSurface studioGalleryPhoto;
    std::string studioStatusText,studioCaptionText;
    struct PaperGpu {RetailGpuAsset face;mgs5vr::StudioPhotoSurface surface;};
    std::map<uint32_t,PaperGpu> studioPapers;
    bool studioReady{};
    RetailGpuAsset openingCassette;
    RetailGpuAsset stowedIdroid;
    std::map<std::string,RetailGpuAsset> pouchAssets;
    RetailGpuAsset pouchSleeve;
    struct SidearmAssets {RetailGpuAsset holster,receiver,light;};
    std::map<std::pair<uint64_t,bool>,SidearmAssets> sidearmAssets;
    struct ReloadAssets {RetailGpuAsset dock,dryDock,ammo;};
    std::map<uint64_t,ReloadAssets> reloadAssets;
    bool pouchSleeveAttempted{};
    bool stowedIdroidAttempted{};
    std::array<RetailGpuAsset,6> openingLabels;
    std::array<RetailGpuAsset,3> deckRails;
    RetailGpuAsset tapeHighlight,deckKey,deckHighlight,deckEject,deckPlay,deckHold;
    ComPtr<ID3D11Buffer> wristHintVertices;
    ComPtr<ID3D11PixelShader> wristHintPixelShader;
    ComPtr<ID3D11ShaderResourceView> wristHintTexture;
    std::string wristHintBinding;
    mgs5vr::WristKitFrame wristKit{};
    bool wristHintReported{};
    UINT depthWidth{},depthHeight{},depthSamples{};
    D3D11_TEXTURE2D_DESC sceneDescription{};
    UINT indexCount{};
    UINT idroidVertexCount{};
    UINT idroidCursorVertexCount{};
    bool attempted{};
    bool ready{};
    bool lensReady{};
    bool lensAttempted{};
    bool reported{};
    bool lensReported{};
    bool lensFailureReported{};
    bool idroidReady{};
    bool idroidAttempted{};
    bool idroidReported{};
    bool sourceReported{};
    bool depthReported{};
    bool markerReported{};
    bool openingAttempted{};
    bool openingReady{};
    bool openingReported{};
    uint64_t lensTraceCalls{};
};

std::mutex rendererMutex;
Resources resources;

void logHresult(const char* what,HRESULT result,ID3DBlob* errors){
    std::string message=what;message+=" hr=0x";char hex[16]{};
    std::snprintf(hex,sizeof(hex),"%08lx",static_cast<unsigned long>(result));message+=hex;
    if(errors&&errors->GetBufferPointer()&&errors->GetBufferSize()){
        const auto* errorText=static_cast<const char*>(errors->GetBufferPointer());
        auto errorBytes=errors->GetBufferSize();while(errorBytes&&errorText[errorBytes-1]=='\0')--errorBytes;
        message+=" ";message.append(errorText,errorBytes);
    }
    mgs5vr::log(message);
}

bool compile(ID3D11Device* device,const char* source,const char* profile,ID3DBlob** bytecode){
    (void)device;ComPtr<ID3DBlob> errors;
    const auto result=D3DCompile(source,std::strlen(source),"mgs5vr-retail-optic",nullptr,nullptr,
        "main",profile,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,bytecode,errors.GetAddressOf());
    if(FAILED(result)){logHresult("Retail optic shader compile failed",result,errors.Get());return false;}
    return device&&*bytecode;
}

bool createLensResources(ID3D11Device* device){
    if(resources.lensReady)return true;
    if(!device||resources.lensAttempted)return false;
    resources.lensAttempted=true;
    const std::array<LensVertex,4> vertices{{
        {{ocularCenter.x-ocularRadius,ocularCenter.y-ocularRadius,ocularCenter.z},{-1,-1}},
        {{ocularCenter.x-ocularRadius,ocularCenter.y+ocularRadius,ocularCenter.z},{-1,1}},
        {{ocularCenter.x+ocularRadius,ocularCenter.y-ocularRadius,ocularCenter.z},{1,-1}},
        {{ocularCenter.x+ocularRadius,ocularCenter.y+ocularRadius,ocularCenter.z},{1,1}}
    }};
    D3D11_BUFFER_DESC vb{};vb.ByteWidth=sizeof(vertices);vb.Usage=D3D11_USAGE_IMMUTABLE;vb.BindFlags=D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA data{};data.pSysMem=vertices.data();
    D3D11_BUFFER_DESC cb{};cb.ByteWidth=sizeof(LensConstants);cb.Usage=D3D11_USAGE_DEFAULT;cb.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    ComPtr<ID3DBlob> vs,ps;
    if(!compile(device,lensVertexShaderSource,"vs_4_0",vs.GetAddressOf())
       ||!compile(device,lensPixelShaderSource,"ps_4_0",ps.GetAddressOf()))return false;
    const std::array<D3D11_INPUT_ELEMENT_DESC,2> elements{{
        {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"APERTURE",0,DXGI_FORMAT_R32G32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0}}};
    D3D11_RASTERIZER_DESC raster{};raster.FillMode=D3D11_FILL_SOLID;raster.CullMode=D3D11_CULL_NONE;raster.DepthClipEnable=TRUE;
    D3D11_DEPTH_STENCIL_DESC depth{};depth.DepthEnable=TRUE;depth.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;depth.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
    D3D11_BLEND_DESC blend{};blend.RenderTarget[0].RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    D3D11_SAMPLER_DESC sampler{};sampler.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU=sampler.AddressV=sampler.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.ComparisonFunc=D3D11_COMPARISON_NEVER;sampler.MaxLOD=D3D11_FLOAT32_MAX;
    if(FAILED(device->CreateBuffer(&vb,&data,resources.lensVertices.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateBuffer(&cb,nullptr,resources.lensConstants.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,resources.lensVertexShader.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,resources.lensPixelShader.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateInputLayout(elements.data(),static_cast<UINT>(elements.size()),vs->GetBufferPointer(),vs->GetBufferSize(),resources.lensInputLayout.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateRasterizerState(&raster,resources.lensRasterizer.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateDepthStencilState(&depth,resources.lensDepthStencil.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateBlendState(&blend,resources.blend.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateSamplerState(&sampler,resources.lensSampler.ReleaseAndGetAddressOf())))return false;
    D3D11_BLEND_DESC depthOnly{};
    if(FAILED(device->CreateBlendState(&depthOnly,resources.nativeHousingDepthOnlyBlend.ReleaseAndGetAddressOf())))return false;
    depth.DepthFunc=D3D11_COMPARISON_GREATER_EQUAL;
    if(FAILED(device->CreateDepthStencilState(&depth,resources.reversedLensDepthStencil.ReleaseAndGetAddressOf())))return false;
    resources.lensReady=true;return true;
}

bool createWristResources(ID3D11Device* device,std::string_view binding,const mgs5vr::WristKitFrame& kit){
    if(!createLensResources(device))return false;
    if(!resources.wristHintPixelShader){
        ComPtr<ID3DBlob> ps;
        if(!compile(device,wristHintPixelShaderSource,"ps_4_0",ps.GetAddressOf())
            ||FAILED(device->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,resources.wristHintPixelShader.ReleaseAndGetAddressOf())))return false;
    }
    const bool interactive=kit.page!=mgs5vr::KitPage::hidden;
    if(resources.wristHintVertices&&resources.wristHintTexture&&resources.wristHintBinding==binding
       &&resources.wristKit==kit)return true;
    ComPtr<ID3D11Buffer> geometry=resources.wristHintVertices;
    if(!geometry||resources.wristKit.page!=kit.page){
        // X runs along the forearm toward the palm. Keep this help toward the
        // elbow, behind the compact status readout, with the authored 4:1
        // pixel aspect unchanged: 14 cm by 3.5 cm. The old far edge was
        // 30 cm behind the wrist (including its mount setback), past the
        // native forearm and into the sleeve when the elbow bent.
        const auto screen=mgs5vr::kitPanel(kit.page,{},{});
        const float l=interactive?-.5f*screen.widthMeters:-.225f,r=interactive?-l:-.085f;
        const float y=interactive?.5f*screen.heightMeters:.0175f,z=interactive?0.f:.001f;
        const std::array<LensVertex,4> vertices{{
            {{l,-y,z},{0,1}},{{l,y,z},{0,0}},{{r,-y,z},{1,1}},{{r,y,z},{1,0}}}};
        D3D11_BUFFER_DESC vb{};vb.ByteWidth=sizeof(vertices);vb.Usage=D3D11_USAGE_IMMUTABLE;vb.BindFlags=D3D11_BIND_VERTEX_BUFFER;
        D3D11_SUBRESOURCE_DATA data{};data.pSysMem=vertices.data();
        if(FAILED(device->CreateBuffer(&vb,&data,geometry.ReleaseAndGetAddressOf())))return false;
    }
    const auto image=interactive?mgs5vr::makeWristKitImage(kit):mgs5vr::makeAccWristHintImage(binding);
    if(!image.width||!image.height||image.bgra.size()!=size_t(image.width)*image.height)return false;
    D3D11_TEXTURE2D_DESC texture{};texture.Width=image.width;texture.Height=image.height;
    texture.MipLevels=texture.ArraySize=texture.SampleDesc.Count=1;
    texture.Format=DXGI_FORMAT_B8G8R8A8_UNORM;texture.Usage=D3D11_USAGE_IMMUTABLE;texture.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA pixels{};pixels.pSysMem=image.bgra.data();pixels.SysMemPitch=image.width*4;
    ComPtr<ID3D11Texture2D> surface;ComPtr<ID3D11ShaderResourceView> view;
    if(FAILED(device->CreateTexture2D(&texture,&pixels,surface.GetAddressOf()))
        ||FAILED(device->CreateShaderResourceView(surface.Get(),nullptr,view.GetAddressOf())))return false;
    resources.wristHintVertices=std::move(geometry);resources.wristKit=kit;
    resources.wristHintTexture=std::move(view);resources.wristHintBinding=binding;return true;
}

void appendIdroidFace(std::vector<IdroidVertex>& vertices,mgs5vr::Vec3 a,mgs5vr::Vec3 b,
    mgs5vr::Vec3 c,mgs5vr::Vec3 d,mgs5vr::Vec3 normal,const std::array<float,4>& color){
    const auto make=[&](mgs5vr::Vec3 p){return IdroidVertex{{p.x,p.y,p.z},{normal.x,normal.y,normal.z},
        {color[0],color[1],color[2],color[3]}};};
    const auto v0=make(a),v1=make(b),v2=make(c),v3=make(d);
    for(const auto& v:{v0,v1,v2,v2,v1,v3})vertices.push_back(v);
}

void appendIdroidBox(std::vector<IdroidVertex>& vertices,mgs5vr::Vec3 minimum,mgs5vr::Vec3 maximum,
    const std::array<float,4>& color){
    const auto& a=minimum;const auto& b=maximum;
    appendIdroidFace(vertices,{a.x,a.y,b.z},{b.x,a.y,b.z},{a.x,b.y,b.z},{b.x,b.y,b.z},{0,0,1},color);
    appendIdroidFace(vertices,{b.x,a.y,a.z},{a.x,a.y,a.z},{b.x,b.y,a.z},{a.x,b.y,a.z},{0,0,-1},color);
    appendIdroidFace(vertices,{b.x,a.y,b.z},{b.x,a.y,a.z},{b.x,b.y,b.z},{b.x,b.y,a.z},{1,0,0},color);
    appendIdroidFace(vertices,{a.x,a.y,a.z},{a.x,a.y,b.z},{a.x,b.y,a.z},{a.x,b.y,b.z},{-1,0,0},color);
    appendIdroidFace(vertices,{a.x,b.y,b.z},{b.x,b.y,b.z},{a.x,b.y,a.z},{b.x,b.y,a.z},{0,1,0},color);
    appendIdroidFace(vertices,{a.x,a.y,a.z},{b.x,a.y,a.z},{a.x,a.y,b.z},{b.x,a.y,b.z},{0,-1,0},color);
}

bool createIdroidResources(ID3D11Device* device){
    if(resources.idroidReady)return true;
    if(!device||resources.idroidAttempted)return false;
    resources.idroidAttempted=true;
    // The native display is the iDroid's emitted front. Do not add a bezel or
    // a backplate here: even a thin opaque frame masks the arm during the
    // first menu frame. The real device/body remains native; this pass only
    // supplies the tracked projection cursor below.
    std::vector<IdroidVertex> vertices(1);
    const std::array<float,4> pointer{.18f,.95f,.76f,1.f};
    std::vector<IdroidVertex> cursor;cursor.reserve(72);
    // Keep the hit marker legible without swallowing the native map details.
    constexpr float cursorArm=.007f,cursorThickness=.0007f,cursorDepth=.0015f;
    appendIdroidBox(cursor,{-cursorArm,-cursorThickness,0},{cursorArm,cursorThickness,cursorDepth},pointer);
    appendIdroidBox(cursor,{-cursorThickness,-cursorArm,0},{cursorThickness,cursorArm,cursorDepth},pointer);
    if(vertices.empty()||cursor.empty()
       ||vertices.size()>std::numeric_limits<UINT>::max()/sizeof(IdroidVertex)
       ||cursor.size()>std::numeric_limits<UINT>::max()/sizeof(IdroidVertex))return false;
    D3D11_BUFFER_DESC vertexDesc{};vertexDesc.ByteWidth=static_cast<UINT>(vertices.size()*sizeof(IdroidVertex));
    vertexDesc.Usage=D3D11_USAGE_IMMUTABLE;vertexDesc.BindFlags=D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vertexData{};vertexData.pSysMem=vertices.data();
    D3D11_BUFFER_DESC cursorDesc{};cursorDesc.ByteWidth=static_cast<UINT>(cursor.size()*sizeof(IdroidVertex));
    cursorDesc.Usage=D3D11_USAGE_IMMUTABLE;cursorDesc.BindFlags=D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA cursorData{};cursorData.pSysMem=cursor.data();
    D3D11_BUFFER_DESC constantsDesc{};constantsDesc.ByteWidth=sizeof(IdroidConstants);
    constantsDesc.Usage=D3D11_USAGE_DEFAULT;constantsDesc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    ComPtr<ID3DBlob> vs,ps;
    if(!compile(device,idroidVertexShaderSource,"vs_4_0",vs.GetAddressOf())
       ||!compile(device,idroidPixelShaderSource,"ps_4_0",ps.GetAddressOf()))return false;
    const std::array<D3D11_INPUT_ELEMENT_DESC,3> elements{{
        {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0}}};
    D3D11_RASTERIZER_DESC raster{};raster.FillMode=D3D11_FILL_SOLID;raster.CullMode=D3D11_CULL_NONE;raster.DepthClipEnable=FALSE;
    D3D11_DEPTH_STENCIL_DESC depth{};depth.DepthEnable=TRUE;depth.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;depth.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
    D3D11_BLEND_DESC blend{};blend.RenderTarget[0].RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    if(FAILED(device->CreateBuffer(&vertexDesc,&vertexData,resources.idroidVertices.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateBuffer(&cursorDesc,&cursorData,resources.idroidCursorVertices.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateBuffer(&constantsDesc,nullptr,resources.idroidConstants.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,resources.idroidVertexShader.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,resources.idroidPixelShader.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateInputLayout(elements.data(),static_cast<UINT>(elements.size()),vs->GetBufferPointer(),vs->GetBufferSize(),resources.idroidInputLayout.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateRasterizerState(&raster,resources.idroidRasterizer.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateDepthStencilState(&depth,resources.idroidDepthStencil.ReleaseAndGetAddressOf()))
       ||FAILED(device->CreateBlendState(&blend,resources.idroidBlend.ReleaseAndGetAddressOf())))return false;
    depth.DepthFunc=D3D11_COMPARISON_GREATER_EQUAL;
    if(FAILED(device->CreateDepthStencilState(&depth,resources.idroidReversedDepthStencil.ReleaseAndGetAddressOf())))return false;
    // No overlay bezel is drawn. Keep the buffer allocated for ABI-stable
    // renderer resources while the live native pixels remain unobstructed.
    resources.idroidVertexCount=0;
    resources.idroidCursorVertexCount=static_cast<UINT>(cursor.size());
    resources.idroidReady=true;return true;
}

bool createResources(ID3D11Device* device){
    resources.attempted=true;resources.ready=false;resources.reported=false;
    if(!device)return false;
    std::string failure;const auto model=readRetailFmdl(retailBinocularPath(),failure);
    if(!model){mgs5vr::log("Retail binocular FMDL load failed; binocular rendering remains failed closed: "+failure);return false;}
    const auto diffuse=readRetailDds(retailBinocularDiffusePath(),failure);
    if(!diffuse){mgs5vr::log("Retail binocular diffuse texture load failed; binocular rendering remains failed closed: "+failure);return false;}
    if(model->vertices.size()>std::numeric_limits<UINT>::max()/sizeof(Vertex)
       ||model->indices.size()>std::numeric_limits<UINT>::max()/sizeof(uint16_t))return false;
    D3D11_BUFFER_DESC vertexDesc{};vertexDesc.ByteWidth=static_cast<UINT>(model->vertices.size()*sizeof(Vertex));
    vertexDesc.Usage=D3D11_USAGE_IMMUTABLE;vertexDesc.BindFlags=D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vertexData{};vertexData.pSysMem=model->vertices.data();
    if(FAILED(device->CreateBuffer(&vertexDesc,&vertexData,resources.vertices.GetAddressOf())))return false;
    D3D11_BUFFER_DESC indexDesc{};indexDesc.ByteWidth=static_cast<UINT>(model->indices.size()*sizeof(uint16_t));
    indexDesc.Usage=D3D11_USAGE_IMMUTABLE;indexDesc.BindFlags=D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA indexData{};indexData.pSysMem=model->indices.data();
    if(FAILED(device->CreateBuffer(&indexDesc,&indexData,resources.indices.GetAddressOf())))return false;
    D3D11_TEXTURE2D_DESC diffuseDesc{};diffuseDesc.Width=diffuse->width;diffuseDesc.Height=diffuse->height;
    diffuseDesc.MipLevels=static_cast<UINT>(diffuse->mipData.size());diffuseDesc.ArraySize=1;
    const auto colorFormat=diffuse->format==DXGI_FORMAT_BC1_UNORM?DXGI_FORMAT_BC1_UNORM_SRGB:DXGI_FORMAT_BC3_UNORM_SRGB;
    diffuseDesc.Format=colorFormat;
    diffuseDesc.SampleDesc.Count=1;diffuseDesc.Usage=D3D11_USAGE_IMMUTABLE;diffuseDesc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    std::vector<D3D11_SUBRESOURCE_DATA> diffuseData;diffuseData.reserve(diffuse->mipData.size());
    uint32_t levelWidth=diffuse->width;
    for(const auto& mip:diffuse->mipData){
        D3D11_SUBRESOURCE_DATA data{};data.pSysMem=mip.data();data.SysMemPitch=std::max<uint32_t>(1,(levelWidth+3)/4)*16u; // BC1 is corrected below.
        if(diffuse->format==DXGI_FORMAT_BC1_UNORM)data.SysMemPitch=std::max<uint32_t>(1,(levelWidth+3)/4)*8u;
        diffuseData.push_back(data);levelWidth=std::max<uint32_t>(1,levelWidth/2);
    }
    ComPtr<ID3D11Texture2D> diffuseTexture;
    if(FAILED(device->CreateTexture2D(&diffuseDesc,diffuseData.data(),diffuseTexture.GetAddressOf())))return false;
    D3D11_SHADER_RESOURCE_VIEW_DESC diffuseView{};diffuseView.Format=colorFormat;diffuseView.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;
    diffuseView.Texture2D.MostDetailedMip=0;diffuseView.Texture2D.MipLevels=static_cast<UINT>(diffuse->mipData.size());
    if(FAILED(device->CreateShaderResourceView(diffuseTexture.Get(),&diffuseView,resources.diffuse.GetAddressOf())))return false;
    D3D11_SAMPLER_DESC sampler{};sampler.Filter=D3D11_FILTER_ANISOTROPIC;sampler.AddressU=D3D11_TEXTURE_ADDRESS_WRAP;
    sampler.AddressV=D3D11_TEXTURE_ADDRESS_WRAP;sampler.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;sampler.MaxAnisotropy=8;sampler.ComparisonFunc=D3D11_COMPARISON_NEVER;
    sampler.MinLOD=0;sampler.MaxLOD=D3D11_FLOAT32_MAX;
    if(FAILED(device->CreateSamplerState(&sampler,resources.sampler.GetAddressOf())))return false;
    D3D11_BUFFER_DESC constantDesc{};constantDesc.ByteWidth=sizeof(Constants);constantDesc.Usage=D3D11_USAGE_DEFAULT;constantDesc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    if(FAILED(device->CreateBuffer(&constantDesc,nullptr,resources.constants.GetAddressOf())))return false;
    if(!createLensResources(device))return false;
    ComPtr<ID3DBlob> vs,ps;
    if(!compile(device,vertexShaderSource,"vs_4_0",vs.GetAddressOf())||!compile(device,pixelShaderSource,"ps_4_0",ps.GetAddressOf()))return false;
    if(FAILED(device->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,resources.vertexShader.GetAddressOf()))
       ||FAILED(device->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,resources.pixelShader.GetAddressOf())))return false;
    const std::array<D3D11_INPUT_ELEMENT_DESC,3> elements{{
        {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0}}};
    if(FAILED(device->CreateInputLayout(elements.data(),static_cast<UINT>(elements.size()),vs->GetBufferPointer(),vs->GetBufferSize(),resources.inputLayout.GetAddressOf())))return false;
    D3D11_RASTERIZER_DESC rasterizer{};rasterizer.FillMode=D3D11_FILL_SOLID;rasterizer.CullMode=D3D11_CULL_NONE;
    // The tracked scene already uses its close near plane. Clip housing
    // triangles that cross the eye rather than projecting a near/behind-eye
    // face across the surrounding world.
    rasterizer.DepthClipEnable=TRUE;
    if(FAILED(device->CreateRasterizerState(&rasterizer,resources.rasterizer.GetAddressOf())))return false;
    D3D11_DEPTH_STENCIL_DESC depth{};depth.DepthEnable=TRUE;depth.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;depth.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
    if(FAILED(device->CreateDepthStencilState(&depth,resources.depthStencil.GetAddressOf())))return false;
    depth.DepthFunc=D3D11_COMPARISON_GREATER_EQUAL;
    if(FAILED(device->CreateDepthStencilState(&depth,resources.reversedDepthStencil.GetAddressOf())))return false;
    resources.indexCount=static_cast<UINT>(model->indices.size());resources.ready=true;
    resources.nativeMaterialRecognized=model->nativeBinocularMaterial
        &&diffuse->sha256=="7cb40d536f37faa66d8153ef04afe6a23331d5bce45908dc7aa3f63558f566b3";
    resources.nativeMaterialIndices=model->nativeMaterialIndices;
    std::ostringstream message;message<<"Retail binocular FMDL loaded path="<<model->path.string()
        <<" bytes="<<std::filesystem::file_size(model->path)<<" vertices="<<model->vertices.size()
        <<" triangles="<<model->indices.size()/3<<" bounds="<<model->min[0]<<","<<model->min[1]<<","<<model->min[2]<<".."
        <<model->max[0]<<","<<model->max[1]<<","<<model->max[2]
        <<" authored_tangents="<<model->authoredTangents<<" native_material_recognized="<<resources.nativeMaterialRecognized;mgs5vr::log(message.str());
    std::ostringstream textureMessage;textureMessage<<"Retail binocular diffuse loaded path="<<diffuse->path.string()
        <<" size="<<diffuse->width<<"x"<<diffuse->height<<" mips="<<diffuse->mipData.size()
        <<" format="<<(diffuse->format==DXGI_FORMAT_BC1_UNORM?"BC1_SRGB":"BC3_SRGB");mgs5vr::log(textureMessage.str());
    return true;
}

bool createCabinSurface(ID3D11Device* device,RetailGpuAsset& asset,
    const std::vector<Vertex>& vertices,const std::vector<uint16_t>& indices,
    const std::vector<uint32_t>& pixels,UINT width,UINT height){
    if(vertices.empty()||indices.empty()||pixels.size()!=size_t(width)*height)return false;
    D3D11_BUFFER_DESC vb{};vb.ByteWidth=static_cast<UINT>(vertices.size()*sizeof(Vertex));
    vb.Usage=D3D11_USAGE_IMMUTABLE;vb.BindFlags=D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA data{};data.pSysMem=vertices.data();
    if(FAILED(device->CreateBuffer(&vb,&data,&asset.vertices)))return false;
    vb.ByteWidth=static_cast<UINT>(indices.size()*sizeof(uint16_t));vb.BindFlags=D3D11_BIND_INDEX_BUFFER;data.pSysMem=indices.data();
    if(FAILED(device->CreateBuffer(&vb,&data,&asset.indices)))return false;
    // Full mip chain keeps the printed label sharp at hand distance without
    // turning small text into shimmer when it rests farther away on the bench.
    std::vector<std::vector<uint32_t>> levels{pixels};UINT w=width,h=height;
    while(w>1||h>1){const UINT nw=std::max(1u,w/2),nh=std::max(1u,h/2);std::vector<uint32_t> next(size_t(nw)*nh);
        for(UINT y=0;y<nh;++y)for(UINT x=0;x<nw;++x){uint32_t value=0xff000000;
            for(unsigned c=0;c<3;++c){unsigned sum{};for(UINT dy=0;dy<2;++dy)for(UINT dx=0;dx<2;++dx)
                sum+=(levels.back()[size_t(std::min(y*2+dy,h-1))*w+std::min(x*2+dx,w-1)]>>(c*8))&255;
                value|=(sum/4)<<(c*8);}next[size_t(y)*nw+x]=value;}
        levels.push_back(std::move(next));w=nw;h=nh;
    }
    std::vector<D3D11_SUBRESOURCE_DATA> mips;w=width;
    for(const auto& level:levels){D3D11_SUBRESOURCE_DATA mip{};mip.pSysMem=level.data();mip.SysMemPitch=w*4;
        mips.push_back(mip);w=std::max(1u,w/2);}
    D3D11_TEXTURE2D_DESC desc{};desc.Width=width;desc.Height=height;desc.MipLevels=static_cast<UINT>(levels.size());
    desc.ArraySize=desc.SampleDesc.Count=1;desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    ComPtr<ID3D11Texture2D> texture;
    if(FAILED(device->CreateTexture2D(&desc,mips.data(),&texture))
       ||FAILED(device->CreateShaderResourceView(texture.Get(),nullptr,&asset.diffuse)))return false;
    asset.indexCount=static_cast<UINT>(indices.size());asset.ready=true;return true;
}
bool studioBox(ID3D11Device* device,RetailGpuAsset& asset,mgs5vr::Vec3 half,uint32_t color,
    mgs5vr::Vec3 center={}){
    std::vector<IdroidVertex> geometry;appendIdroidBox(geometry,center-half,center+half,{1,1,1,1});
    std::vector<Vertex> vertices;std::vector<uint16_t> indices;
    for(const auto& source:geometry){Vertex vertex{};std::copy(std::begin(source.position),std::end(source.position),vertex.position);
        std::copy(std::begin(source.normal),std::end(source.normal),vertex.normal);
        indices.push_back(static_cast<uint16_t>(vertices.size()));vertices.push_back(vertex);}
    return createCabinSurface(device,asset,vertices,indices,{color},1,1);
}
bool createProp(ID3D11Device* device,RetailGpuAsset& asset,const mgs5vr::cabin_model::Mesh& mesh){
    asset.molded=true;
    return !mesh.palette.empty()&&createCabinSurface(device,asset,mesh.vertices,mesh.indices,
        mesh.palette,static_cast<UINT>(mesh.palette.size()),1);
}
bool studioQuad(ID3D11Device* device,RetailGpuAsset& asset,mgs5vr::Vec3 half,
    const std::vector<uint32_t>& pixels,UINT width,UINT height,float z=.001f){
    std::vector<Vertex> vertices;const std::vector<uint16_t> indices{0,1,2,2,1,3};
    for(const auto p:std::array<std::array<float,4>,4>{{{-half.x,-half.y,0,1},{half.x,-half.y,1,1},
        {-half.x,half.y,0,0},{half.x,half.y,1,0}}}){
        Vertex v{};v.position[0]=p[0];v.position[1]=p[1];v.position[2]=z;v.normal[2]=1;
        v.uv[0]=p[2];v.uv[1]=p[3];vertices.push_back(v);}
    return createCabinSurface(device,asset,vertices,indices,pixels,width,height);
}
bool rocketOval(ID3D11Device* device,RetailGpuAsset& face,RetailGpuAsset& rim,float width,float aspect){
    constexpr uint16_t segments=64;
    const float a=width*.5f,b=a/aspect;
    std::vector<Vertex> vertices;std::vector<uint16_t> indices;
    Vertex center{};center.position[2]=.001f;center.normal[2]=1;center.uv[0]=center.uv[1]=.5f;
    vertices.push_back(center);
    for(uint16_t i=0;i<segments;++i){
        const float angle=6.28318530718f*i/segments,c=std::cos(angle),s=std::sin(angle);
        Vertex v{};v.position[0]=a*.94f*c;v.position[1]=b*.94f*s;v.position[2]=.001f;v.normal[2]=1;
        v.uv[0]=.5f+.5f*c;v.uv[1]=.5f-.5f*s;vertices.push_back(v);
        indices.insert(indices.end(),{0,static_cast<uint16_t>(i+1),static_cast<uint16_t>((i+1)%segments+1)});
    }
    if(!createCabinSurface(device,face,vertices,indices,{0xffffffffu},1,1))return false;
    vertices.clear();indices.clear();
    const auto triangle=[&](mgs5vr::Vec3 p,mgs5vr::Vec3 q,mgs5vr::Vec3 r){
        const auto u=q-p,v=r-p;
        auto n=mgs5vr::Vec3{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
        n=n*(1.f/std::max(.000001f,std::sqrt(mgs5vr::dot(n,n))));
        for(const auto point:{p,q,r}){Vertex vertex{};
            vertex.position[0]=point.x;vertex.position[1]=point.y;vertex.position[2]=point.z;
            vertex.normal[0]=n.x;vertex.normal[1]=n.y;vertex.normal[2]=n.z;
            indices.push_back(static_cast<uint16_t>(vertices.size()));vertices.push_back(vertex);}
    };
    // Shallow graphite housing, raised shoulder and sloped inner bevel.
    constexpr std::array<std::array<float,2>,4> rings{{{1.f,-.003f},{1.f,.001f},{.97f,.004f},{.94f,.001f}}};
    for(size_t ring=0;ring+1<rings.size();++ring)for(uint16_t i=0;i<segments;++i){
        const auto point=[&](size_t k,unsigned j){const float angle=6.28318530718f*j/segments;
            return mgs5vr::Vec3{a*rings[k][0]*std::cos(angle),b*rings[k][0]*std::sin(angle),rings[k][1]};};
        const auto p=point(ring,i),q=point(ring,i+1),r=point(ring+1,i),s=point(ring+1,i+1);
        triangle(p,q,r);triangle(r,q,s);
    }
    return createCabinSurface(device,rim,vertices,indices,{0xff56616au},1,1);
}
const mgs5vr::StudioPhotoPixels& unavailableStudioPhoto();
std::vector<uint32_t> studioPaperPixels(const mgs5vr::StudioPaper& paper,UINT size,
    const mgs5vr::StudioPhotoPixels* image=nullptr){
    static const bool fontLoaded=[](){const auto path=openingAssetPath(L"studio_font",
        L"assets\\fonts\\permanent-marker\\PermanentMarker-Regular.ttf");return AddFontResourceExW(path.c_str(),FR_PRIVATE,nullptr)>0;}();
    BITMAPINFO bitmap{};bitmap.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bitmap.bmiHeader.biWidth=size;
    bitmap.bmiHeader.biHeight=-static_cast<LONG>(size);bitmap.bmiHeader.biPlanes=1;bitmap.bmiHeader.biBitCount=32;
    HDC dc=CreateCompatibleDC(nullptr);void* raw{};HBITMAP surface=CreateDIBSection(dc,&bitmap,DIB_RGB_COLORS,&raw,nullptr,0);
    if(!dc||!surface||!raw){if(surface)DeleteObject(surface);if(dc)DeleteDC(dc);return {};}
    const auto old=SelectObject(dc,surface);auto* bits=static_cast<uint32_t*>(raw);
    const bool photo=paper.photo!=0;std::fill(bits,bits+size_t(size)*size,photo?0xfff4f0e7:0xfff8e885);
    if(photo&&!image)image=&unavailableStudioPhoto();
    if(image&&image->width&&image->height){
        // The texture is square, the paper is 88 x 107 mm. Reserve a real
        // caption margin and preserve the complete square lens composition.
        const UINT inset=size/17,w=size-2*inset,h=w*88/107;
        for(UINT y=0;y<h;++y)for(UINT x=0;x<w;++x)
            bits[size_t(y+inset)*size+x+inset]=image->bgra[size_t(y)*image->height/h*image->width+size_t(x)*image->width/w];
    }
    const auto& ink=*paper.ink;
    const auto letters=ink.text.size();
    const float lettering=photo?(letters<=16?.09f:.047f)
        :letters<=8?.25f:letters<=24?.18f:letters<=48?.135f:.10f;
    HFONT font=CreateFontW(-static_cast<int>(size*lettering),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,
        fontLoaded?L"Permanent Marker":L"Segoe Print");
    const auto oldFont=SelectObject(dc,font);SetTextColor(dc,RGB(22,23,24));SetBkMode(dc,TRANSPARENT);
    RECT rect{static_cast<LONG>(size/18),static_cast<LONG>(photo?size*83/100:size/15),
        static_cast<LONG>(size-size/18),static_cast<LONG>(size-size/24)};
    const std::wstring caption(ink.text.begin(),ink.text.end());
    DrawTextW(dc,caption.c_str(),static_cast<int>(caption.size()),&rect,DT_WORDBREAK|DT_NOPREFIX);
    const int nib=std::max(2,static_cast<int>(size/130));
    HPEN pen=CreatePen(PS_SOLID,nib,RGB(18,18,20));const auto oldPen=SelectObject(dc,pen);
    for(const auto& stroke:ink.strokes)if(!stroke.points.empty()){
        MoveToEx(dc,static_cast<int>(stroke.points.front().u*size),static_cast<int>(stroke.points.front().v*size),nullptr);
        if(stroke.points.size()==1)LineTo(dc,static_cast<int>(stroke.points.front().u*size)+1,
            static_cast<int>(stroke.points.front().v*size));
        for(const auto point:stroke.points)LineTo(dc,static_cast<int>(point.u*size),static_cast<int>(point.v*size));}
    SelectObject(dc,oldPen);DeleteObject(pen);SelectObject(dc,oldFont);DeleteObject(font);
    std::vector<uint32_t> pixels(bits,bits+size_t(size)*size);for(auto& p:pixels)p|=0xff000000;
    SelectObject(dc,old);DeleteObject(surface);DeleteDC(dc);return pixels;
}
std::vector<uint32_t> studioTextPixels(std::string_view text,UINT width=512,UINT height=160,
    uint32_t background=0xff182023,COLORREF color=RGB(240,240,230)){
    BITMAPINFO bitmap{};bitmap.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bitmap.bmiHeader.biWidth=width;
    bitmap.bmiHeader.biHeight=-static_cast<LONG>(height);bitmap.bmiHeader.biPlanes=1;bitmap.bmiHeader.biBitCount=32;
    HDC dc=CreateCompatibleDC(nullptr);void* raw{};HBITMAP surface=CreateDIBSection(dc,&bitmap,DIB_RGB_COLORS,&raw,nullptr,0);
    if(!dc||!surface||!raw){if(surface)DeleteObject(surface);if(dc)DeleteDC(dc);return {};}
    const auto old=SelectObject(dc,surface);auto* bits=static_cast<uint32_t*>(raw);
    std::fill(bits,bits+size_t(width)*height,background);
    const bool multiline=text.find('\n')!=std::string_view::npos;
    const auto makeFont=[](int pixels){return CreateFontW(-pixels,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Bahnschrift");};
    const int fontHeight=static_cast<int>(height*(multiline?.35f:.65f));
    HFONT font=makeFont(fontHeight);const auto oldFont=SelectObject(dc,font);
    const std::wstring label(text.begin(),text.end());LONG widest{};size_t start{};
    while(start<label.size()){
        const auto end=label.find(L'\n',start);const auto length=(end==std::wstring::npos?label.size():end)-start;
        SIZE size{};GetTextExtentPoint32W(dc,label.data()+start,static_cast<int>(length),&size);widest=std::max(widest,size.cx);
        if(end==std::wstring::npos)break;start=end+1;
    }
    if(widest>static_cast<LONG>(width)-12){
        SelectObject(dc,oldFont);DeleteObject(font);
        font=makeFont(std::max(8,static_cast<int>(fontHeight*static_cast<float>(width-12)/widest*.96f)));
        SelectObject(dc,font);
    }
    SetTextColor(dc,color);SetBkMode(dc,TRANSPARENT);
    RECT rect{4,multiline?static_cast<LONG>(height/8):0,static_cast<LONG>(width)-4,static_cast<LONG>(height)};
    DrawTextW(dc,label.c_str(),static_cast<int>(label.size()),&rect,DT_CENTER|DT_NOPREFIX|(multiline?0:DT_VCENTER|DT_SINGLELINE));
    std::vector<uint32_t> pixels(bits,bits+size_t(width)*height);for(auto& p:pixels)p|=0xff000000;
    SelectObject(dc,oldFont);DeleteObject(font);SelectObject(dc,old);DeleteObject(surface);DeleteDC(dc);return pixels;
}
// Keep the display inside the housing. The centre row doubles as the name
// of the exact physical button under the free hand.
std::array<std::string,3> cameraReadout(const mgs5vr::CabinStudioFrame& frame){
    using namespace mgs5vr;
    if(frame.confirmPhoto)return {"DELETE","PHOTO?","CHECK / X"};
    std::array<std::string,3> lines{frame.review?"GALLERY":"LIVE","",std::to_string(frame.photos.size())+" SAVED"};
    if(frame.review){
        const auto it=std::find(frame.photos.begin(),frame.photos.end(),frame.selectedPhoto);
        lines[1]=it==frame.photos.end()?"EMPTY":std::to_string(it-frame.photos.begin()+1)+" / "+std::to_string(frame.photos.size());
    }else lines[1]=frame.cameraHand<0?"READY":frame.shutterDown?"SHUTTER":"PHOTO";
    if(frame.freezeState==StudioFreeze::frozen)lines[0]="FROZEN";
    else if(frame.freezeState==StudioFreeze::pending)lines[0]="WAIT";
    else if(frame.freezeState==StudioFreeze::unavailable)lines[0]="NO FREEZE";
    if(frame.outputPaper)lines[2]=frame.filmFeed<1?"PRINTING":"TAKE PRINT";
    if(frame.capacityReached)lines[2]="PAPER FULL";
    if(frame.photos.size()>=studioPhotoLimit)lines[2]="LIBRARY FULL";
    if(frame.hoverControl>=0){
        const auto control=static_cast<StudioControl>(frame.hoverControl);
        lines[1]=control==StudioControl::freeze&&frame.freezeRequested?"RESUME":studioControlLabel(control);
        if(!studioControlEnabled(frame,control))lines[2]="UNAVAILABLE";
    }
    return lines;
}
std::vector<uint32_t> readoutPixels(const std::array<std::string,3>& lines){
    constexpr UINT width=320,height=416;
    const bool caution=lines[0]=="DELETE";
    std::vector<uint32_t> panel(width*height,0xff0b1619);
    constexpr std::array<UINT,3> y{16,124,306},h{84,158,84};
    for(size_t i=0;i<3;++i){
        const auto band=studioTextPixels(lines[i],width-18,h[i],i==0?(caution?0xff96352f:0xff1a5d55):0xff0b1619,
            i==1?RGB(255,228,151):RGB(205,244,226));
        if(band.empty())return {};
        for(UINT row=0;row<h[i];++row)
            std::copy_n(&band[size_t(row)*(width-18)],width-18,&panel[size_t(y[i]+row)*width+9]);
    }
    return panel;
}
enum class StudioIcon { back,next,print,erase,live,freeze,resume,confirm,cancel,space,backspace };
std::vector<uint32_t> studioIconPixels(StudioIcon icon,UINT width=512,UINT height=160,
    uint32_t background=0xff182023){
    // Small, font-independent symbols. Supersampling keeps their strokes clean
    // before the existing texture mip chain handles distance in the headset.
    constexpr UINT samples=4;
    const UINT rasterWidth=width*samples,rasterHeight=height*samples;
    BITMAPINFO bitmap{};bitmap.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bitmap.bmiHeader.biWidth=rasterWidth;
    bitmap.bmiHeader.biHeight=-static_cast<LONG>(rasterHeight);bitmap.bmiHeader.biPlanes=1;bitmap.bmiHeader.biBitCount=32;
    HDC dc=CreateCompatibleDC(nullptr);void* raw{};HBITMAP surface=CreateDIBSection(dc,&bitmap,DIB_RGB_COLORS,&raw,nullptr,0);
    if(!dc||!surface||!raw){if(surface)DeleteObject(surface);if(dc)DeleteDC(dc);return {};}
    const auto old=SelectObject(dc,surface);auto* bits=static_cast<uint32_t*>(raw);
    std::fill(bits,bits+size_t(rasterWidth)*rasterHeight,background);
    const float unit=static_cast<float>(rasterHeight)*.68f/100.f;
    const auto point=[&](float x,float y){return POINT{static_cast<LONG>(std::lround(rasterWidth*.5f+x*unit)),
        static_cast<LONG>(std::lround(rasterHeight*.5f+y*unit))};};
    LOGBRUSH ink{BS_SOLID,RGB(240,240,230),0};
    HPEN pen=ExtCreatePen(PS_GEOMETRIC|PS_SOLID|PS_ENDCAP_ROUND|PS_JOIN_ROUND,
        std::max(1L,std::lround(7.f*unit)),&ink,0,nullptr);
    HBRUSH fill=CreateSolidBrush(ink.lbColor);
    const auto oldPen=SelectObject(dc,pen),oldBrush=SelectObject(dc,GetStockObject(NULL_BRUSH));
    const auto line=[&](float x,float y,float xx,float yy){
        const auto a=point(x,y),b=point(xx,yy);MoveToEx(dc,a.x,a.y,nullptr);LineTo(dc,b.x,b.y);};
    const auto box=[&](float x,float y,float xx,float yy){
        const auto a=point(x,y),b=point(xx,yy);Rectangle(dc,a.x,a.y,b.x,b.y);};
    switch(icon){
    case StudioIcon::back:case StudioIcon::next:{
        const float direction=icon==StudioIcon::back?1.f:-1.f;
        const POINT points[]{point(16.f*direction,-34),point(-16.f*direction,0),point(16.f*direction,34)};
        Polyline(dc,points,3);break;}
    case StudioIcon::print:
        box(-25,-43,25,-17);box(-40,-17,40,24);
        SelectObject(dc,fill);box(-25,10,25,43);SelectObject(dc,GetStockObject(NULL_BRUSH));
        line(-15,24,15,24);line(25,-3,25,-3);break;
    case StudioIcon::erase:
        line(-32,-25,32,-25);box(-12,-40,12,-25);
        line(-26,-16,-22,41);line(-22,41,22,41);line(22,41,26,-16);
        line(-8,-9,-8,27);line(8,-9,8,27);break;
    case StudioIcon::live:{
        const auto a=point(-42,-23),b=point(42,36);
        RoundRect(dc,a.x,a.y,b.x,b.y,static_cast<int>(14*unit),static_cast<int>(14*unit));
        line(-22,-23,-16,-40);line(-16,-40,13,-40);line(13,-40,20,-23);
        const auto lensA=point(-17,-10),lensB=point(17,24);
        Ellipse(dc,lensA.x,lensA.y,lensB.x,lensB.y);break;}
    case StudioIcon::freeze:
        SelectObject(dc,fill);box(-25,-35,-11,35);box(11,-35,25,35);break;
    case StudioIcon::resume:{
        SelectObject(dc,fill);const POINT points[]{point(-23,-37),point(35,0),point(-23,37)};
        Polygon(dc,points,3);break;}
    case StudioIcon::confirm:{
        const POINT points[]{point(-35,1),point(-11,27),point(36,-29)};Polyline(dc,points,3);break;}
    case StudioIcon::cancel:
        line(-28,-28,28,28);line(-28,28,28,-28);break;
    case StudioIcon::space:
        line(-35,-12,-35,16);line(-35,16,35,16);line(35,16,35,-12);break;
    case StudioIcon::backspace:{
        const POINT points[]{point(-42,0),point(-18,-29),point(40,-29),point(40,29),point(-18,29),point(-42,0)};
        Polyline(dc,points,6);line(-2,-12,22,12);line(-2,12,22,-12);break;}
    }
    GdiFlush();
    std::vector<uint32_t> pixels(size_t(width)*height);
    for(UINT y=0;y<height;++y)for(UINT x=0;x<width;++x){
        UINT blue{},green{},red{};
        for(UINT yy=0;yy<samples;++yy)for(UINT xx=0;xx<samples;++xx){
            const auto p=bits[size_t(y*samples+yy)*rasterWidth+x*samples+xx];
            blue+=p&255;green+=(p>>8)&255;red+=(p>>16)&255;}
        pixels[size_t(y)*width+x]=0xff000000|(red/(samples*samples)<<16)
            |(green/(samples*samples)<<8)|blue/(samples*samples);
    }
    SelectObject(dc,oldBrush);DeleteObject(fill);SelectObject(dc,oldPen);DeleteObject(pen);
    SelectObject(dc,old);DeleteObject(surface);DeleteDC(dc);return pixels;
}
// A missing PNG used to look like a fresh sheet of white paper. Keep its
// frame, handwriting and wall position while StudioPhotoSurface retries.
// This is display-only and never enters the collection or the shutter path.
const mgs5vr::StudioPhotoPixels& unavailableStudioPhoto(){
    static const auto image=[]{
        constexpr UINT size=384;
        constexpr uint32_t paper=0xff202b2e;
        mgs5vr::StudioPhotoPixels out{size,size,std::vector<uint32_t>(size*size,paper)};
        const auto icon=studioIconPixels(StudioIcon::live,size,178,paper);
        if(!icon.empty())std::copy(icon.begin(),icon.end(),out.bgra.begin()+size*49);
        for(int i=0;i<134;++i){
            auto* row=out.bgra.data()+size*(71+i)+258-i;
            std::fill(row-14,row+15,paper);
            std::fill(row-8,row+9,0xffedb768u);
        }
        const auto text=studioTextPixels("PHOTO OFFLINE",size-36,72,paper,RGB(246,206,137));
        if(!text.empty())for(UINT y=0;y<72;++y)
            std::copy_n(text.data()+y*(size-36),size-36,out.bgra.data()+(y+235)*size+18);
        return out;
    }();
    return image;
}
std::vector<uint32_t> studioChoicePixels(bool remove){
    constexpr UINT size=240,width=720;
    const uint32_t background=remove?0xff8f382b:0xff225e54;
    const auto icon=studioIconPixels(remove?StudioIcon::confirm:StudioIcon::cancel,size,size,background);
    const auto title=studioTextPixels(remove?"DELETE":"KEEP",width-size-24,144,background);
    if(icon.empty()||title.empty())return {};
    std::vector<uint32_t> pixels(width*size,background);
    for(UINT y=0;y<size;++y){
        auto* row=&pixels[y*width];
        std::copy_n(&icon[y*size],size,row);
        if(y>=48&&y<192)std::copy_n(&title[(y-48)*(width-size-24)],width-size-24,row+size);
    }
    return pixels;
}
bool createStudioResources(ID3D11Device* device){
    if(resources.studioReady)return true;
    using namespace mgs5vr;
    namespace model=cabin_model;
    constexpr uint32_t amber=0xfff7b746;
    if(!createProp(device,resources.studioCamera,model::instantCamera())
        ||!createProp(device,resources.studioShutter,model::shutter())
        ||!createProp(device,resources.studioMarker,model::marker())
        ||!createProp(device,resources.studioNotes,model::notepad())
        ||!createProp(device,resources.studioKeycap,model::keycap())
        ||!createProp(device,resources.studioKeyboard,model::keyboard())
        ||!createProp(device,resources.cameraTouch,model::corners({.054f,.033f,0},amber,.037f))
        ||!createProp(device,resources.markerTouch,model::markerBands())
        ||!createProp(device,resources.notesTouch,model::corners({.036f,.036f,0},amber,.0036f))
        ||!studioBox(device,resources.studioStickyBack,studioPaperHalf(false),0xffe6cc6b)
        ||!studioBox(device,resources.studioPhotoBack,studioPaperHalf(true),0xffe5dfcf)
        ||!studioBox(device,resources.studioFocus,{.023f,.023f,.0004f},amber))return false;
    for(size_t i=0;i<2;++i){
        const auto half=studioPaperHalf(i!=0);
        if(!createProp(device,resources.paperTouch[i],model::corners(half,amber,.0014f))
            ||!createProp(device,resources.pinPreview[i],model::corners(half+Vec3{.005f,.005f,0},0xff66efb7)))return false;
    }
    // A square finder and the gallery show the complete square native lens.
    if(!studioQuad(device,resources.studioViewfinder,{studioFinderHalf,studioFinderHalf,0},
        {0xff101819},1,1,0))return false;
    resources.studioGallery=resources.studioViewfinder;
    for(size_t i=0;i<44;++i){
        const auto text=studioKey(i);
        const auto background=i==36?0xff225e54u:i==43?0xff893d36u:i>=33?0xff39444au:0xffe1dfceu;
        const auto pixels=i==33?studioIconPixels(StudioIcon::space,256,256,background):
            i==34?studioIconPixels(StudioIcon::backspace,256,256,background):
            i==43?studioIconPixels(StudioIcon::erase,256,256,background):
            i==36?studioIconPixels(StudioIcon::confirm,256,256,background):
            studioTextPixels(text,256,256,background,i>=33?RGB(250,250,235):RGB(24,28,29));
        if(!studioQuad(device,resources.studioKeys[i],studioKeyHalf,pixels,256,256))return false;
    }
    constexpr std::array<StudioIcon,6> buttonIcons{StudioIcon::back,StudioIcon::next,StudioIcon::print,
        StudioIcon::erase,StudioIcon::live,StudioIcon::freeze};
    for(size_t i=0;i<6;++i){
        auto pixels=studioIconPixels(buttonIcons[i],512,160,i==3?0xff6b2d27:i==4?0xff184d47:0xff182023);
        if(!studioQuad(device,resources.studioButtonFaces[i],studioControlHalf,pixels,512,160))return false;
        for(auto& color:pixels)color=0xff101010u+((color&0x00fcfcfcu)>>2);
        if(!studioQuad(device,resources.studioDisabledFaces[i],studioControlHalf,pixels,512,160))return false;
    }
    if(!studioQuad(device,resources.studioResume,mgs5vr::studioControlHalf,studioIconPixels(StudioIcon::resume),512,160)
        ||!studioQuad(device,resources.studioConfirmControl,mgs5vr::studioControlHalf,studioIconPixels(StudioIcon::confirm,512,160,0xff7c3028),512,160)
        ||!studioQuad(device,resources.studioCancelControl,mgs5vr::studioControlHalf,studioIconPixels(StudioIcon::cancel),512,160)
        ||!createProp(device,resources.studioButtonHover,model::corners({.0258f,.0083f,0},amber,.0012f))
        ||!createProp(device,resources.studioKeyHover,model::corners(studioKeyHalf,amber,.0015f))
        ||!createProp(device,resources.studioChoiceHover,model::corners(studioChoiceHalf,amber,.0015f))
        ||!studioQuad(device,resources.studioCancel,studioChoiceHalf,studioChoicePixels(false),720,240)
        ||!studioQuad(device,resources.studioDelete,studioChoiceHalf,studioChoicePixels(true),720,240)
        ||!studioQuad(device,resources.studioPaperConfirmation,{.244f,.042f,0},
            studioTextPixels("DELETE THIS SHEET?",1024,176,0xff582619),1024,176))return false;
    resources.studioReady=true;return true;
}
bool createCabinLabels(ID3D11Device* device){
    namespace model=mgs5vr::cabin_model;
    constexpr UINT width=1024,height=208,tag=168;
    constexpr std::array<uint32_t,6> stripes{0xff176450,0xff855429,0xff315578,0xff485163,0xffad3026,0xff583941};
    for(size_t tape=0;tape<6;++tape){
        // Each face is typeset right-reading, with a side letter, catalogue
        // number and coloured edge stripe. Leave the original reels exposed.
        const auto name=tape==1?std::string_view{"DOWNLOAD MGSV: GZ\nSAVE DATA"}:mgs5vr::openingTapeLabels[tape];
        const auto label=studioTextPixels(name,width-tag-28,height-36,0xffefe9d7,RGB(22,28,29));
        if(label.empty())return false;
        std::vector<uint32_t> pixels(width*height*2,0xffefe9d7);
        std::vector<Vertex> vertices;std::vector<uint16_t> indices;
        for(UINT side=0;side<2;++side){
            const auto number=studioTextPixels("0"+std::to_string(tape+1)+(side?"\nB":"\nA"),tag,height,
                stripes[tape],RGB(255,248,226));
            if(number.empty())return false;
            auto* face=pixels.data()+size_t(side)*width*height;
            for(UINT y=0;y<height;++y){
                auto* row=face+size_t(y)*width;
                std::copy_n(number.data()+size_t(y)*tag,tag,row);
                if(y<12||y>=height-6)std::fill(row+tag,row+width,stripes[tape]);
                if(y>=20&&y<height-16)std::copy_n(label.data()+size_t(y-20)*(width-tag-28),width-tag-28,row+tag+14);
            }
            const float sign=side?-1.f:1.f;
            const uint16_t first=static_cast<uint16_t>(vertices.size());
            for(const auto& p:std::array<std::array<float,4>,4>{{{-.046f,.010f,0,1},{.046f,.010f,1,1},
                    {-.046f,.029f,0,0},{.046f,.029f,1,0}}}){
                Vertex v{};v.position[0]=p[0];v.position[1]=p[1];v.position[2]=sign*.00569f;
                v.normal[2]=sign;v.uv[0]=side?1-p[2]:p[2];v.uv[1]=(float(side)+p[3])*.5f;vertices.push_back(v);
            }
            for(const auto i:{0,1,2,2,1,3})indices.push_back(first+static_cast<uint16_t>(i));
        }
        if(!createCabinSurface(device,resources.openingLabels[tape],vertices,indices,pixels,width,height*2))return false;
    }
    constexpr mgs5vr::Vec3 key{.0155f,.0052f,0};
    return createProp(device,resources.deckRails[0],model::carrierGuides(0xff798588))
        &&createProp(device,resources.deckRails[1],model::carrierGuides(0xffffb840))
        &&createProp(device,resources.deckRails[2],model::carrierGuides(0xff48efae))
        &&createProp(device,resources.tapeHighlight,model::tapeCorners())
        &&createProp(device,resources.deckKey,model::deckKey())
        &&createProp(device,resources.deckHighlight,model::corners({.016f,.0058f,0},0xffffb840,.0012f))
        &&studioQuad(device,resources.deckPlay,key,studioTextPixels("PLAY",384,128,0xff166049),384,128)
        &&studioQuad(device,resources.deckHold,key,studioTextPixels("PANEL",384,128,0xff833628),384,128)
        &&studioQuad(device,resources.deckEject,key,studioTextPixels("EJECT",384,128,0xff303b42),384,128);
}
bool createOpeningResources(ID3D11Device* device){
    if(resources.openingReady)return true;
    if(!device||resources.openingAttempted||!resources.ready)return false;
    resources.openingAttempted=true;
    const auto cassetteModel=openingAssetPath(L"cassette_fmdl",
        L"retail-assets\\Assets\\tpp\\item\\cct\\Scenes\\cct0_main1_def.fmdl");
    const auto cassetteDiffuse=openingAssetPath(L"cassette_diffuse_dds",
        L"retail-assets\\Assets\\tpp\\item\\cct\\Pictures\\cct0_main1_def_c00_bsm.dds");
    const bool cassette=createRetailGpuAsset(device,resources.openingCassette,cassetteModel,cassetteDiffuse,"cassette");
    resources.openingReady=cassette&&createCabinLabels(device);
    if(!resources.openingReady)
        mgs5vr::log("Opening title props unavailable; native title panel remains the fallback");
    return resources.openingReady;
}

bool createNativeMaterialResources(ID3D11Device* device){
    if(!mgs5vr::opticNativeBinocularMaterialEnabled())return false;
    if(resources.nativeMaterialReady)return true;
    if(!device||!resources.ready||!resources.nativeMaterialRecognized||resources.nativeMaterialAttempted)return false;
    resources.nativeMaterialAttempted=true;
    const auto shaderUnavailable=[](const char* reason){mgs5vr::log(std::string("Native binocular material unavailable; late housing retained: ")+reason);return false;};
    // The installer imports this one exact owned shader locally. Its bytes
    // are never packaged with the runtime or replaced by a custom light.
    const auto shaderPath=gameRoot()/L"retail-assets/shaders/dx11/fox3ddf_blin_4mt-ps.dxbc";
    std::ifstream shaderInput(shaderPath,std::ios::binary|std::ios::ate);
    if(!shaderInput||shaderInput.tellg()!=std::streamoff{233604})return shaderUnavailable("owned canonical PS asset missing/size mismatch");
    std::vector<uint8_t> nativeShader(233604);shaderInput.seekg(0);
    if(!shaderInput.read(reinterpret_cast<char*>(nativeShader.data()),static_cast<std::streamsize>(nativeShader.size()))
        ||ownedAssetDigest(nativeShader)!="cabc964687cd259e0189b33968b090980aab7e12a9c603e8560536ae2a9e64fe")return shaderUnavailable("owned canonical PS SHA256 mismatch");
    ComPtr<ID3D11ShaderReflection> reflection;D3D11_SHADER_DESC description{};
    if(FAILED(D3DReflect(nativeShader.data(),nativeShader.size(),IID_PPV_ARGS(&reflection)))
        ||FAILED(reflection->GetDesc(&description))||D3D11_SHVER_GET_TYPE(description.Version)!=D3D11_SHVER_PIXEL_SHADER
        ||D3D11_SHVER_GET_MAJOR(description.Version)!=5||description.InputParameters!=6||description.OutputParameters!=3)return shaderUnavailable("owned canonical PS reflection/profile mismatch");
    for(const auto& expected:std::array<std::tuple<const char*,UINT,UINT>,2>{{{"cPSSystem",0,64},{"cPSMaterial",4,128}}}){
        D3D11_SHADER_INPUT_BIND_DESC binding{};D3D11_SHADER_BUFFER_DESC block{};
        if(FAILED(reflection->GetResourceBindingDescByName(std::get<0>(expected),&binding))
            ||binding.Type!=D3D_SIT_CBUFFER||binding.BindPoint!=std::get<1>(expected)||binding.BindCount!=1
            ||FAILED(reflection->GetConstantBufferByName(std::get<0>(expected))->GetDesc(&block))
            ||block.Size!=std::get<2>(expected))return shaderUnavailable("owned canonical PS typed material/system block mismatch");
    }
    for(UINT i=0;i<3;++i){D3D11_SIGNATURE_PARAMETER_DESC output{};
        if(FAILED(reflection->GetOutputParameterDesc(i,&output))||output.SystemValueType!=D3D_NAME_TARGET
            ||output.SemanticIndex!=i||output.Register!=i||output.Mask!=15||output.ComponentType!=D3D_REGISTER_COMPONENT_FLOAT32)return shaderUnavailable("owned canonical PS output signature mismatch");}
    if(FAILED(device->CreatePixelShader(nativeShader.data(),nativeShader.size(),nullptr,resources.nativeMaterialPixelShader.GetAddressOf())))return shaderUnavailable("owned canonical PS device creation failed");
    const std::array<const wchar_t*,3> keys{L"binocular_normal_dds",L"binocular_specular_dds",L"binocular_material_dds"};
    const std::array<const wchar_t*,3> names{L"tel0_main0_def_nrm.dds",L"tel0_main0_def_srm.dds",L"tel0_main0_def_mtm.dds"};
    const std::array<const char*,3> identities{
        "285c9a61b02b5798e79a5013b49ce3344b1f196ae2a56814ab7db6bfb9028eb4",
        "20f1d6b3c6e13c149a79fc3526a524f442fc3457bceaa5ce775579bd0d43b61d",
        "88c9679a783ece860f6182d4444b0ad07b59771be2d1b0eedab166e4f18b3e13"};
    std::array<ComPtr<ID3D11ShaderResourceView>,3> maps;
    for(size_t i=0;i<maps.size();++i){
        std::string failure;const auto texture=readRetailDds(retailBinocularMaterialPath(keys[i],names[i]),failure);
        if(!texture||texture->sha256!=identities[i]||!createRetailDiffuseView(device,*texture,maps[i],false)){
            mgs5vr::log("Native binocular material unavailable; late housing retained: "+
                (failure.empty()?std::string("owned map identity/resource mismatch"):failure));return false;}
    }
    ComPtr<ID3DBlob> vertex;
    if(!compile(device,nativeMaterialVertexSource,"vs_5_0",vertex.GetAddressOf()))return false;
    constexpr std::array<D3D11_INPUT_ELEMENT_DESC,4> elements{{
        {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"TANGENT",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,32,D3D11_INPUT_PER_VERTEX_DATA,0}}};
    D3D11_BUFFER_DESC view{};view.ByteWidth=sizeof(NativeMaterialConstants);view.Usage=D3D11_USAGE_DEFAULT;
    view.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    D3D11_BUFFER_DESC parameters=view;parameters.ByteWidth=128;
    std::array<float,32> authored{};std::copy(resources.nativeMaterialIndices.begin(),resources.nativeMaterialIndices.end(),authored.begin());
    D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=authored.data();
    if(FAILED(device->CreateVertexShader(vertex->GetBufferPointer(),vertex->GetBufferSize(),nullptr,resources.nativeMaterialVertexShader.GetAddressOf()))
        ||FAILED(device->CreateInputLayout(elements.data(),static_cast<UINT>(elements.size()),vertex->GetBufferPointer(),vertex->GetBufferSize(),resources.nativeMaterialInputLayout.GetAddressOf()))
        ||FAILED(device->CreateBuffer(&view,nullptr,resources.nativeMaterialView.GetAddressOf()))
        ||FAILED(device->CreateBuffer(&parameters,&initial,resources.nativeMaterialParameters.GetAddressOf())))return false;
    resources.nativeNormal=maps[0];resources.nativeSpecular=maps[1];resources.nativeMaterialMap=maps[2];
    resources.nativeMaterialReady=true;return true;
}

// This state is independent of the late single-target overlay state. The
// three native MRTs and writable DSV remain bound throughout; retaining all
// views locally proves their lifetime and avoids clearing unrelated OM UAVs.
struct NativeMaterialState {
    ID3D11DeviceContext* context{};
    ComPtr<ID3D11DeviceContext1> context1;
    std::array<ComPtr<ID3D11RenderTargetView>,8> targets;
    ComPtr<ID3D11DepthStencilView> depth;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11Buffer> vertex,index,viewParameters,materialParameters,systemParameters;
    ComPtr<ID3D11VertexShader> vertexShader;
    ComPtr<ID3D11PixelShader> pixelShader;
    ComPtr<ID3D11GeometryShader> geometryShader;
    ComPtr<ID3D11HullShader> hullShader;
    ComPtr<ID3D11DomainShader> domainShader;
    std::array<ComPtr<ID3D11ClassInstance>,256> vertexClasses;
    std::array<ComPtr<ID3D11ClassInstance>,256> pixelClasses;
    std::array<ComPtr<ID3D11ShaderResourceView>,4> maps;
    ComPtr<ID3D11ShaderResourceView> meshMask;
    std::array<ComPtr<ID3D11SamplerState>,4> samplers;
    ComPtr<ID3D11RasterizerState> rasterizer;
    ComPtr<ID3D11DepthStencilState> depthState;
    ComPtr<ID3D11BlendState> blend;
    std::array<D3D11_VIEWPORT,D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE> viewports{};
    UINT stride{},offset{},indexOffset{},vertexClassCount{},pixelClassCount{},viewportCount{},stencil{},sampleMask{};
    UINT viewFirst{},viewCount{},materialFirst{},materialCount{};
    DXGI_FORMAT indexFormat{};D3D11_PRIMITIVE_TOPOLOGY topology{};
    FLOAT factors[4]{};bool changed{};
    explicit NativeMaterialState(ID3D11DeviceContext* value):context(value){
        std::array<ID3D11RenderTargetView*,8> rawTargets{};ID3D11DepthStencilView* rawDepth{};
        context->OMGetRenderTargets(8,rawTargets.data(),&rawDepth);depth.Attach(rawDepth);
        for(size_t i=0;i<targets.size();++i)targets[i].Attach(rawTargets[i]);
        context->IAGetInputLayout(layout.GetAddressOf());context->IAGetVertexBuffers(0,1,vertex.GetAddressOf(),&stride,&offset);
        context->IAGetIndexBuffer(index.GetAddressOf(),&indexFormat,&indexOffset);context->IAGetPrimitiveTopology(&topology);
        std::array<ID3D11ClassInstance*,256> rawClasses{};vertexClassCount=static_cast<UINT>(rawClasses.size());
        context->VSGetShader(vertexShader.GetAddressOf(),rawClasses.data(),&vertexClassCount);
        vertexClassCount=std::min(vertexClassCount,static_cast<UINT>(rawClasses.size()));
        for(size_t i=0;i<rawClasses.size();++i)vertexClasses[i].Attach(rawClasses[i]);
        rawClasses={};pixelClassCount=static_cast<UINT>(rawClasses.size());
        context->PSGetShader(pixelShader.GetAddressOf(),rawClasses.data(),&pixelClassCount);
        pixelClassCount=std::min(pixelClassCount,static_cast<UINT>(rawClasses.size()));
        for(size_t i=0;i<rawClasses.size();++i)pixelClasses[i].Attach(rawClasses[i]);
        context->GSGetShader(geometryShader.GetAddressOf(),nullptr,nullptr);context->HSGetShader(hullShader.GetAddressOf(),nullptr,nullptr);
        context->DSGetShader(domainShader.GetAddressOf(),nullptr,nullptr);
        if(SUCCEEDED(context->QueryInterface(IID_PPV_ARGS(&context1)))){
            context1->VSGetConstantBuffers1(0,1,viewParameters.GetAddressOf(),&viewFirst,&viewCount);
            context1->PSGetConstantBuffers1(4,1,materialParameters.GetAddressOf(),&materialFirst,&materialCount);
        }else{
            context->VSGetConstantBuffers(0,1,viewParameters.GetAddressOf());context->PSGetConstantBuffers(4,1,materialParameters.GetAddressOf());
        }
        context->PSGetConstantBuffers(0,1,systemParameters.GetAddressOf());
        std::array<ID3D11ShaderResourceView*,4> rawMaps{};context->PSGetShaderResources(0,4,rawMaps.data());
        for(size_t i=0;i<maps.size();++i)maps[i].Attach(rawMaps[i]);context->PSGetShaderResources(15,1,meshMask.GetAddressOf());
        for(size_t i=0;i<samplers.size();++i)context->PSGetSamplers(i==3?8:static_cast<UINT>(i),1,samplers[i].GetAddressOf());
        context->RSGetState(rasterizer.GetAddressOf());context->OMGetDepthStencilState(depthState.GetAddressOf(),&stencil);
        context->OMGetBlendState(blend.GetAddressOf(),factors,&sampleMask);
        viewportCount=static_cast<UINT>(viewports.size());context->RSGetViewports(&viewportCount,viewports.data());
    }
    ~NativeMaterialState(){if(!changed)return;
        context->IASetInputLayout(layout.Get());ID3D11Buffer* originalVertex=vertex.Get();
        context->IASetVertexBuffers(0,1,&originalVertex,&stride,&offset);context->IASetIndexBuffer(index.Get(),indexFormat,indexOffset);
        context->IASetPrimitiveTopology(topology);
        std::array<ID3D11ClassInstance*,256> classes{};for(size_t i=0;i<vertexClassCount;++i)classes[i]=vertexClasses[i].Get();
        context->VSSetShader(vertexShader.Get(),classes.data(),vertexClassCount);
        classes={};for(size_t i=0;i<pixelClassCount;++i)classes[i]=pixelClasses[i].Get();
        context->PSSetShader(pixelShader.Get(),classes.data(),pixelClassCount);
        ID3D11Buffer* originalView=viewParameters.Get();ID3D11Buffer* originalMaterial=materialParameters.Get();
        if(context1){context1->VSSetConstantBuffers1(0,1,&originalView,&viewFirst,&viewCount);
            context1->PSSetConstantBuffers1(4,1,&originalMaterial,&materialFirst,&materialCount);
        }else{context->VSSetConstantBuffers(0,1,&originalView);context->PSSetConstantBuffers(4,1,&originalMaterial);}
        std::array<ID3D11ShaderResourceView*,4> originalMaps{};for(size_t i=0;i<maps.size();++i)originalMaps[i]=maps[i].Get();
        context->PSSetShaderResources(0,4,originalMaps.data());context->RSSetState(rasterizer.Get());
        context->OMSetDepthStencilState(depthState.Get(),stencil);context->OMSetBlendState(blend.Get(),factors,sampleMask);
    }
    bool exactGeometryBinding(ID3D11PixelShader* verified) const{
        if(pixelShader.Get()!=verified||geometryShader||hullShader||domainShader||!depth||!systemParameters||!meshMask
            ||viewportCount!=1||!targets[0]||!targets[1]||!targets[2])return false;
        for(size_t i=3;i<targets.size();++i)if(targets[i])return false;
        for(const auto& sampler:samplers)if(!sampler)return false;
        D3D11_SHADER_RESOURCE_VIEW_DESC meshView{};meshMask->GetDesc(&meshView);
        if(meshView.ViewDimension!=D3D11_SRV_DIMENSION_TEXTURE2D)return false;
        D3D11_DEPTH_STENCIL_DESC nativeDepth{};
        if(depthState)depthState->GetDesc(&nativeDepth);
        else {nativeDepth.DepthEnable=TRUE;nativeDepth.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;
            nativeDepth.DepthFunc=D3D11_COMPARISON_LESS;}
        if(!mgs5vr::opticNativeMaterialDepthEligible(nativeDepth.DepthEnable!=FALSE,
            nativeDepth.DepthWriteMask==D3D11_DEPTH_WRITE_MASK_ALL,static_cast<uint32_t>(nativeDepth.DepthFunc)))return false;
        D3D11_BLEND_DESC nativeBlend{};
        if(blend)blend->GetDesc(&nativeBlend);
        else {nativeBlend.RenderTarget[0].RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;}
        for(size_t i=0;i<3;++i){const auto& target=nativeBlend.RenderTarget[nativeBlend.IndependentBlendEnable?i:0];
            if(target.BlendEnable||target.RenderTargetWriteMask!=D3D11_COLOR_WRITE_ENABLE_ALL)return false;}
        D3D11_DEPTH_STENCIL_VIEW_DESC depthView{};depth->GetDesc(&depthView);
        if((depthView.Flags&D3D11_DSV_READ_ONLY_DEPTH)||depthView.ViewDimension!=D3D11_DSV_DIMENSION_TEXTURE2D
            ||depthView.Texture2D.MipSlice!=0)return false;
        ComPtr<ID3D11Resource> depthResource;depth->GetResource(depthResource.GetAddressOf());
        ComPtr<ID3D11Texture2D> depthTexture;if(FAILED(depthResource.As(&depthTexture)))return false;
        D3D11_TEXTURE2D_DESC depthDescription{};depthTexture->GetDesc(&depthDescription);
        const auto& viewport=viewports[0];
        if(!std::isfinite(viewport.Width)||!std::isfinite(viewport.Height)||viewport.Width<=0||viewport.Height<=0
            ||viewport.TopLeftX!=0||viewport.TopLeftY!=0||viewport.Width!=static_cast<float>(depthDescription.Width)
            ||viewport.Height!=static_cast<float>(depthDescription.Height)||depthDescription.ArraySize!=1||depthDescription.SampleDesc.Count!=1)return false;
        for(const auto& target:targets){if(!target)continue;
            D3D11_RENDER_TARGET_VIEW_DESC targetView{};target->GetDesc(&targetView);
            if(targetView.ViewDimension!=D3D11_RTV_DIMENSION_TEXTURE2D||targetView.Texture2D.MipSlice!=0)return false;
            ComPtr<ID3D11Resource> object;target->GetResource(object.GetAddressOf());ComPtr<ID3D11Texture2D> texture;
            if(FAILED(object.As(&texture)))return false;D3D11_TEXTURE2D_DESC description{};texture->GetDesc(&description);
            if(description.Width!=depthDescription.Width||description.Height!=depthDescription.Height
                ||description.ArraySize!=1||description.SampleDesc.Count!=1)return false;
        }
        D3D11_BUFFER_DESC system{};systemParameters->GetDesc(&system);return system.ByteWidth>=64&&system.ByteWidth<=65536;
    }
};
struct SavedState {
    ComPtr<ID3D11RenderTargetView> renderTarget;ComPtr<ID3D11DepthStencilView> depthTarget;ComPtr<ID3D11InputLayout> inputLayout;
    ComPtr<ID3D11Buffer> vertexBuffer;ComPtr<ID3D11Buffer> indexBuffer;ComPtr<ID3D11Buffer> vertexConstants;ComPtr<ID3D11Buffer> pixelConstants;
    ComPtr<ID3D11VertexShader> vertexShader;ComPtr<ID3D11PixelShader> pixelShader;ComPtr<ID3D11ShaderResourceView> diffuse,lighting;ComPtr<ID3D11SamplerState> sampler;ComPtr<ID3D11RasterizerState> rasterizer;
    ComPtr<ID3D11DepthStencilState> depthStencil;ComPtr<ID3D11BlendState> blend;UINT stride{},offset{},indexOffset{},sampleMask{};
    DXGI_FORMAT indexFormat{DXGI_FORMAT_UNKNOWN};D3D11_PRIMITIVE_TOPOLOGY topology{D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED};
    D3D11_VIEWPORT viewport{};UINT viewportCount{};FLOAT blendFactor[4]{};UINT stencilRef{};
};

void save(ID3D11DeviceContext* context,SavedState& state){
    context->OMGetRenderTargets(1,state.renderTarget.GetAddressOf(),state.depthTarget.GetAddressOf());context->IAGetInputLayout(state.inputLayout.GetAddressOf());
    context->IAGetVertexBuffers(0,1,state.vertexBuffer.GetAddressOf(),&state.stride,&state.offset);context->IAGetIndexBuffer(state.indexBuffer.GetAddressOf(),&state.indexFormat,&state.indexOffset);
    context->IAGetPrimitiveTopology(&state.topology);context->VSGetShader(state.vertexShader.GetAddressOf(),nullptr,nullptr);context->PSGetShader(state.pixelShader.GetAddressOf(),nullptr,nullptr);
    context->VSGetConstantBuffers(0,1,state.vertexConstants.GetAddressOf());context->PSGetConstantBuffers(0,1,state.pixelConstants.GetAddressOf());context->PSGetShaderResources(0,1,state.diffuse.GetAddressOf());context->PSGetShaderResources(1,1,state.lighting.GetAddressOf());context->PSGetSamplers(0,1,state.sampler.GetAddressOf());context->RSGetState(state.rasterizer.GetAddressOf());context->OMGetDepthStencilState(state.depthStencil.GetAddressOf(),&state.stencilRef);
    context->OMGetBlendState(state.blend.GetAddressOf(),state.blendFactor,&state.sampleMask);state.viewportCount=1;context->RSGetViewports(&state.viewportCount,&state.viewport);
}

void restore(ID3D11DeviceContext* context,const SavedState& state){
    ID3D11RenderTargetView* renderTarget=state.renderTarget.Get();ID3D11DepthStencilView* depthTarget=state.depthTarget.Get();context->OMSetRenderTargets(1,&renderTarget,depthTarget);
    ID3D11Buffer* vertexBuffer=state.vertexBuffer.Get();context->IASetInputLayout(state.inputLayout.Get());context->IASetVertexBuffers(0,1,&vertexBuffer,&state.stride,&state.offset);
    context->IASetIndexBuffer(state.indexBuffer.Get(),state.indexFormat,state.indexOffset);context->IASetPrimitiveTopology(state.topology);context->VSSetShader(state.vertexShader.Get(),nullptr,0);context->PSSetShader(state.pixelShader.Get(),nullptr,0);
    ID3D11Buffer* constants=state.vertexConstants.Get();context->VSSetConstantBuffers(0,1,&constants);ID3D11Buffer* pixelConstants=state.pixelConstants.Get();context->PSSetConstantBuffers(0,1,&pixelConstants);ID3D11ShaderResourceView* diffuse=state.diffuse.Get();context->PSSetShaderResources(0,1,&diffuse);context->PSSetShaderResources(1,1,state.lighting.GetAddressOf());ID3D11SamplerState* sampler=state.sampler.Get();context->PSSetSamplers(0,1,&sampler);context->RSSetState(state.rasterizer.Get());context->OMSetDepthStencilState(state.depthStencil.Get(),state.stencilRef);
    context->OMSetBlendState(state.blend.Get(),state.blendFactor,state.sampleMask);if(state.viewportCount)context->RSSetViewports(1,&state.viewport);
}

std::array<float,16> matrixProduct(const std::array<float,16>& a,const std::array<float,16>& b);

void applyPropLight(ID3D11DeviceContext* context,Constants& constants,const std::array<float,16>& view){
    for(unsigned i=0;i<3;++i)
        constants.eyeAndLight[i]=-(view[12]*view[4*i]+view[13]*view[4*i+1]+view[14]*view[4*i+2]);
    const auto& meter=resources.meter;
    ID3D11ShaderResourceView* light=nullptr;
    if(activePropEye&&meter.matches(*activePropEye)){
        light=meter.samples[meter.active].view.Get();
        constants.eyeAndLight[3]=1;
    }
    context->PSSetShaderResources(1,1,&light);
}
bool drawOpeningAsset(ID3D11DeviceContext* context,const RetailGpuAsset& asset,
    ID3D11RenderTargetView* target,ID3D11DepthStencilView* depth,
    const std::array<float,16>& world,const std::array<float,16>& view,
    const std::array<float,16>& projection,bool emissive=false,ID3D11ShaderResourceView* diffuseOverride=nullptr){
    if(!context||!asset.ready||!target||!depth)return false;
    const auto mvp=matrixProduct(matrixProduct(world,view),projection);
    for(const auto value:mvp)if(!std::isfinite(value))return false;
    Constants constants{};std::copy(mvp.begin(),mvp.end(),std::begin(constants.mvp));
    std::copy(world.begin(),world.end(),std::begin(constants.world));
    constants.baseColor[0]=constants.baseColor[1]=constants.baseColor[2]=constants.baseColor[3]=1.f;
    if(emissive)constants.baseColor[0]=-1.f;
    else if(asset.molded)constants.baseColor[0]=2.f;
    applyPropLight(context,constants,view);
    context->UpdateSubresource(resources.constants.Get(),0,nullptr,&constants,0,0);
    ID3D11RenderTargetView* renderTarget=target;context->OMSetRenderTargets(1,&renderTarget,depth);
    const UINT stride=sizeof(Vertex),offset=0;ID3D11Buffer* vertexBuffer=asset.vertices.Get();
    context->IASetInputLayout(resources.inputLayout.Get());context->IASetVertexBuffers(0,1,&vertexBuffer,&stride,&offset);
    context->IASetIndexBuffer(asset.indices.Get(),DXGI_FORMAT_R16_UINT,0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->VSSetShader(resources.vertexShader.Get(),nullptr,0);
    ID3D11Buffer* constantBuffer=resources.constants.Get();context->VSSetConstantBuffers(0,1,&constantBuffer);
    context->PSSetConstantBuffers(0,1,&constantBuffer);context->PSSetShader(resources.pixelShader.Get(),nullptr,0);
    ID3D11ShaderResourceView* diffuse=diffuseOverride?diffuseOverride:asset.diffuse.Get();
    context->PSSetShaderResources(0,1,&diffuse);
    ID3D11SamplerState* sampler=resources.sampler.Get();context->PSSetSamplers(0,1,&sampler);
    context->RSSetState(resources.rasterizer.Get());context->OMSetDepthStencilState(
        projection[14]>0?resources.reversedDepthStencil.Get():resources.depthStencil.Get(),0);
    const FLOAT blendFactor[4]{0,0,0,0};context->OMSetBlendState(resources.blend.Get(),blendFactor,0xffffffffu);
    context->DrawIndexed(asset.indexCount,0,0);return true;
}

bool bindHousingDepth(ID3D11DeviceContext* context,ID3D11Device* device,
    const SavedState& state,bool reversed,ComPtr<ID3D11DepthStencilView>& target,
    const mgs5vr::EyeFrame* eye=nullptr){
    const char* source="native writable depth";
    if(eye&&mgs5vr::nativeEyeDepthView(*eye,device,target.GetAddressOf())){
        ComPtr<ID3D11Resource> depthResource,colorResource;target->GetResource(&depthResource);
        state.renderTarget->GetResource(&colorResource);
        ComPtr<ID3D11Texture2D> depthTexture,colorTexture;
        if(FAILED(depthResource.As(&depthTexture))||FAILED(colorResource.As(&colorTexture)))return false;
        D3D11_TEXTURE2D_DESC a{},b{};depthTexture->GetDesc(&a);colorTexture->GetDesc(&b);
        if(a.Width!=b.Width||a.Height!=b.Height||a.SampleDesc.Count!=b.SampleDesc.Count)return false;
        source="matched native eye depth";
    }else if(state.depthTarget){
        D3D11_DEPTH_STENCIL_VIEW_DESC view{};state.depthTarget->GetDesc(&view);
        if(view.Flags&D3D11_DSV_READ_ONLY_DEPTH){
            ComPtr<ID3D11Resource> texture;state.depthTarget->GetResource(texture.GetAddressOf());
            view.Flags&=~D3D11_DSV_READ_ONLY_DEPTH;
            if(FAILED(device->CreateDepthStencilView(texture.Get(),&view,target.GetAddressOf())))return false;
            source="native depth with writable housing view";
        }else target=state.depthTarget;
    }else{
        // FOX's final color pass can leave no depth target bound. A depth
        // state alone then does nothing: rear caps paint through front faces
        // and look like a broken UV atlas. Give the housing and lens one real
        // depth surface for their mutual occlusion in this eye.
        ComPtr<ID3D11Resource> resource;state.renderTarget->GetResource(resource.GetAddressOf());
        ComPtr<ID3D11Texture2D> color;if(FAILED(resource.As(&color)))return false;
        D3D11_TEXTURE2D_DESC desc{};color->GetDesc(&desc);
        if(!resources.housingDepthView||resources.depthWidth!=desc.Width
            ||resources.depthHeight!=desc.Height||resources.depthSamples!=desc.SampleDesc.Count){
            resources.housingDepthView.Reset();resources.housingDepth.Reset();
            desc.Format=DXGI_FORMAT_D32_FLOAT;desc.MipLevels=1;desc.ArraySize=1;
            desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_DEPTH_STENCIL;
            desc.CPUAccessFlags=0;desc.MiscFlags=0;
            if(FAILED(device->CreateTexture2D(&desc,nullptr,resources.housingDepth.GetAddressOf()))
                ||FAILED(device->CreateDepthStencilView(resources.housingDepth.Get(),nullptr,resources.housingDepthView.GetAddressOf())))return false;
            resources.depthWidth=desc.Width;resources.depthHeight=desc.Height;resources.depthSamples=desc.SampleDesc.Count;
        }
        target=resources.housingDepthView;
        context->ClearDepthStencilView(target.Get(),D3D11_CLEAR_DEPTH,reversed?0.f:1.f,0);
        source="dedicated housing depth; native final pass has no DSV";
    }
    ID3D11RenderTargetView* color=state.renderTarget.Get();context->OMSetRenderTargets(1,&color,target.Get());
    if(!resources.depthReported){resources.depthReported=true;mgs5vr::log(std::string("Retail optic depth: ")+source);}
    return true;
}

struct ClipPoint {float x{},y{},z{},w{};};

ClipPoint transformPoint(const std::array<float,16>& matrix,mgs5vr::Vec3 point){
    return {
        point.x*matrix[0]+point.y*matrix[4]+point.z*matrix[8]+matrix[12],
        point.x*matrix[1]+point.y*matrix[5]+point.z*matrix[9]+matrix[13],
        point.x*matrix[2]+point.y*matrix[6]+point.z*matrix[10]+matrix[14],
        point.x*matrix[3]+point.y*matrix[7]+point.z*matrix[11]+matrix[15]
    };
}

bool sameSceneDescription(const D3D11_TEXTURE2D_DESC& a,const D3D11_TEXTURE2D_DESC& b){
    return a.Width==b.Width&&a.Height==b.Height&&a.MipLevels==b.MipLevels&&a.ArraySize==b.ArraySize
        &&a.Format==b.Format&&a.SampleDesc.Count==b.SampleDesc.Count&&a.SampleDesc.Quality==b.SampleDesc.Quality;
}

DXGI_FORMAT shaderResourceFormat(DXGI_FORMAT format){
    switch(format){
    case DXGI_FORMAT_R8G8B8A8_TYPELESS:return DXGI_FORMAT_R8G8B8A8_UNORM;
    case DXGI_FORMAT_B8G8R8A8_TYPELESS:return DXGI_FORMAT_B8G8R8A8_UNORM;
    case DXGI_FORMAT_B8G8R8X8_TYPELESS:return DXGI_FORMAT_B8G8R8X8_UNORM;
    default:return format;
    }
}

// The native lens copy already owns a matching shader view. Reuse it in
// both eyes, checking texture identity so an independent source cannot
// accidentally sample the cached viewfinder or the preceding scene.
ComPtr<ID3D11ShaderResourceView> lensSceneView(ID3D11Device* device,ID3D11Texture2D* source){
    if(!device||!source)return {};
    if(source==resources.sceneCopy.Get()&&resources.device.Get()==device)return resources.scene;
    ComPtr<ID3D11Device> owner;source->GetDevice(&owner);
    if(owner.Get()!=device)return {};
    D3D11_TEXTURE2D_DESC desc{};source->GetDesc(&desc);
    const auto format=shaderResourceFormat(desc.Format);
    if(!desc.Width||!desc.Height||desc.ArraySize!=1||desc.MipLevels!=1
       ||desc.SampleDesc.Count!=1||format==DXGI_FORMAT_UNKNOWN)return {};
    D3D11_SHADER_RESOURCE_VIEW_DESC srv{};srv.Format=format;
    srv.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;srv.Texture2D.MipLevels=1;
    ComPtr<ID3D11ShaderResourceView> image;
    if(FAILED(device->CreateShaderResourceView(source,&srv,&image)))return {};
    return image;
}

bool prepareSceneCopy(ID3D11DeviceContext* context,ID3D11Device* device,const SavedState& state,const char*& failure){
    failure=nullptr;
    if(!context||!device){failure="missing D3D11 context or device";return false;}
    ComPtr<ID3D11Texture2D> source;
    if(!mgs5vr::sceneSourceTexture(context,source.GetAddressOf())){
        failure="native optic scene output unavailable";return false;
    }
    D3D11_TEXTURE2D_DESC sourceDescription{};source->GetDesc(&sourceDescription);
    if(!sourceDescription.Width||!sourceDescription.Height||sourceDescription.MipLevels!=1||sourceDescription.ArraySize!=1
       ||sourceDescription.SampleDesc.Count!=1||shaderResourceFormat(sourceDescription.Format)==DXGI_FORMAT_UNKNOWN){failure="native scene source has unsupported texture description";return false;}
    if(!resources.sourceReported){
        resources.sourceReported=true;
        ComPtr<ID3D11Texture2D> swapSource;mgs5vr::sceneSourceTexture(context,swapSource.GetAddressOf());
        std::ostringstream message;message<<"Retail optic scene target="<<reinterpret_cast<uintptr_t>(source.Get())
            <<" swapchain="<<reinterpret_cast<uintptr_t>(swapSource.Get())
            <<" size="<<sourceDescription.Width<<"x"<<sourceDescription.Height
            <<" format=0x"<<std::hex<<static_cast<unsigned>(sourceDescription.Format)<<std::dec;
        mgs5vr::log(message.str());
    }
    if(!resources.sceneCopy||!sameSceneDescription(resources.sceneDescription,sourceDescription)){
        resources.scene.Reset();resources.sceneOverlayTarget.Reset();resources.sceneCopy.Reset();resources.sceneDescription={};
        auto destination=sourceDescription;destination.Usage=D3D11_USAGE_DEFAULT;destination.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
        destination.CPUAccessFlags=0;destination.MiscFlags=0;
        if(FAILED(device->CreateTexture2D(&destination,nullptr,resources.sceneCopy.GetAddressOf()))){failure="scene copy texture creation failed";return false;}
        D3D11_SHADER_RESOURCE_VIEW_DESC view{};view.Format=shaderResourceFormat(destination.Format);view.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;
        view.Texture2D.MostDetailedMip=0;view.Texture2D.MipLevels=1;
        if(FAILED(device->CreateShaderResourceView(resources.sceneCopy.Get(),&view,resources.scene.GetAddressOf()))){resources.sceneCopy.Reset();failure="scene copy shader-resource creation failed";return false;}
        D3D11_RENDER_TARGET_VIEW_DESC target{};target.Format=view.Format;target.ViewDimension=D3D11_RTV_DIMENSION_TEXTURE2D;
        if(FAILED(device->CreateRenderTargetView(resources.sceneCopy.Get(),&target,resources.sceneOverlayTarget.GetAddressOf())))return false;
        resources.sceneDescription=sourceDescription;
    }
    ID3D11ShaderResourceView* none=nullptr;context->PSSetShaderResources(0,1,&none);
    // D3D11 rejects or drops a copy whose source is still bound as an output
    // on some deferred contexts.  The native scene remains intact; restore
    // the exact eye target immediately after the copy for the optic passes.
    context->OMSetRenderTargets(0,nullptr,nullptr);
    context->CopyResource(resources.sceneCopy.Get(),source.Get());
    ID3D11RenderTargetView* renderTarget=state.renderTarget.Get();
    context->OMSetRenderTargets(1,&renderTarget,state.depthTarget.Get());
    if(state.viewportCount)context->RSSetViewports(1,&state.viewport);
    return true;
}

std::array<float,16> matrixProduct(const std::array<float,16>& a,const std::array<float,16>& b){
    std::array<float,16> out{};
    for(size_t row=0;row<4;++row)for(size_t column=0;column<4;++column){double value=0;
        for(size_t k=0;k<4;++k)value+=static_cast<double>(a[row*4+k])*b[k*4+column];out[row*4+column]=static_cast<float>(value);
    }
    return out;
}

bool createMarkerResources(ID3D11Device* device){
    if(resources.markerVertices)return true;
    constexpr auto vs=R"(
struct V {float2 position:POSITION;float4 color:COLOR;};
struct O {float4 position:SV_POSITION;float4 color:COLOR;};
O main(V v){O o;o.position=float4(v.position,0,1);o.color=v.color;return o;})";
    constexpr auto ps=R"(
float4 main(float4 position:SV_POSITION,float4 color:COLOR):SV_TARGET{return color;})";
    ComPtr<ID3DBlob> vertex,pixel;
    if(!compile(device,vs,"vs_5_0",&vertex)||!compile(device,ps,"ps_5_0",&pixel))return false;
    if(FAILED(device->CreateVertexShader(vertex->GetBufferPointer(),vertex->GetBufferSize(),nullptr,&resources.markerVertexShader))
        ||FAILED(device->CreatePixelShader(pixel->GetBufferPointer(),pixel->GetBufferSize(),nullptr,&resources.markerPixelShader)))return false;
    const D3D11_INPUT_ELEMENT_DESC elements[]{
        {"POSITION",0,DXGI_FORMAT_R32G32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,8,D3D11_INPUT_PER_VERTEX_DATA,0}};
    if(FAILED(device->CreateInputLayout(elements,2,vertex->GetBufferPointer(),vertex->GetBufferSize(),&resources.markerInputLayout)))return false;
    D3D11_RASTERIZER_DESC raster{};raster.FillMode=D3D11_FILL_SOLID;raster.CullMode=D3D11_CULL_NONE;raster.DepthClipEnable=TRUE;
    D3D11_DEPTH_STENCIL_DESC depth{};
    if(FAILED(device->CreateRasterizerState(&raster,&resources.markerRasterizer))
        ||FAILED(device->CreateDepthStencilState(&depth,&resources.markerDepth)))return false;
    depth.StencilEnable=TRUE;depth.StencilReadMask=depth.StencilWriteMask=255;
    depth.FrontFace={D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_REPLACE,D3D11_COMPARISON_ALWAYS};
    depth.BackFace=depth.FrontFace;
    if(FAILED(device->CreateDepthStencilState(&depth,&resources.markerMaskWrite)))return false;
    depth.StencilWriteMask=0;depth.FrontFace.StencilPassOp=D3D11_STENCIL_OP_KEEP;
    depth.FrontFace.StencilFunc=D3D11_COMPARISON_EQUAL;depth.BackFace=depth.FrontFace;
    if(FAILED(device->CreateDepthStencilState(&depth,&resources.markerMaskRead)))return false;
    D3D11_BUFFER_DESC buffer{};buffer.ByteWidth=16384*sizeof(MarkerVertex);buffer.Usage=D3D11_USAGE_DYNAMIC;
    buffer.BindFlags=D3D11_BIND_VERTEX_BUFFER;buffer.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    return SUCCEEDED(device->CreateBuffer(&buffer,nullptr,&resources.markerVertices));
}

// Small atlas-free glyphs remain sharp in the independently rendered lens.
// These are native waypoint letters and measured distances, plus the exact
// semantic labels attached to the physical opening tapes.
std::array<uint8_t,7> markerGlyph(char c){
    static constexpr std::array<std::array<uint8_t,7>,36> glyphs{{
        {{14,17,19,21,25,17,14}},{{4,12,4,4,4,4,14}},{{14,17,1,2,4,8,31}},
        {{30,1,1,14,1,1,30}},{{2,6,10,18,31,2,2}},{{31,16,16,30,1,1,30}},
        {{14,16,16,30,17,17,14}},{{31,1,2,4,8,8,8}},{{14,17,17,14,17,17,14}},
        {{14,17,17,15,1,1,14}},{{14,17,17,31,17,17,17}},{{30,17,17,30,17,17,30}},
        {{14,17,16,16,16,17,14}},{{30,17,17,17,17,17,30}},{{31,16,16,30,16,16,31}},
        {{31,16,16,30,16,16,16}},{{14,17,16,23,17,17,15}},{{17,17,17,31,17,17,17}},
        {{14,4,4,4,4,4,14}},{{7,2,2,2,2,18,12}},{{17,18,20,24,20,18,17}},
        {{16,16,16,16,16,16,31}},{{17,27,21,21,17,17,17}},{{17,25,21,19,17,17,17}},
        {{14,17,17,17,17,17,14}},{{30,17,17,30,16,16,16}},{{14,17,17,17,21,18,13}},
        {{30,17,17,30,20,18,17}},{{15,16,16,14,1,1,30}},{{31,4,4,4,4,4,4}},
        {{17,17,17,17,17,17,14}},{{17,17,17,17,17,10,4}},{{17,17,17,21,21,21,10}},
        {{17,17,10,4,10,17,17}},{{17,17,10,4,4,4,4}},{{31,1,2,4,8,16,31}}
    }};
    if(c==':')return {{0,0,4,0,0,4,0}};
    if(c>='0'&&c<='9')return glyphs[c-'0'];
    if(c>='A'&&c<='Z')return glyphs[10+c-'A'];
    return {};
}

void drawWaypoints(ID3D11DeviceContext* context,ID3D11Device* device,
    const std::array<float,16>& view,const std::array<float,16>& projection,mgs5vr::Vec3 camera,
    const mgs5vr::OpticWaypoints& points,ID3D11RenderTargetView* target,const D3D11_VIEWPORT& viewport,bool lens,
    ID3D11DepthStencilView* housingMask=nullptr,float enemyMarkerScale=.6f){
    const auto status=mgs5vr::headCamera().status();
    const auto now=mgs5vr::steadyMilliseconds();
    if(!target||!status.active||points.activation!=status.activation
        ||now<points.sampleTime||now-points.sampleTime>150||!createMarkerResources(device))return;
    std::vector<MarkerVertex> vertices;vertices.reserve(8192);
    using Color=std::array<float,3>;
    constexpr Color amber{1.f,.72f,.18f},red{1.f,.18f,.10f},black{.015f,.02f,.025f},white{.8f,.9f,.85f};
    const auto quad=[&](float x0,float y0,float x1,float y1,Color color){
        const auto v=[&](float x,float y){return MarkerVertex{x,y,color[0],color[1],color[2],1};};
        for(const auto vertex:{v(x0,y0),v(x1,y0),v(x0,y1),v(x0,y1),v(x1,y0),v(x1,y1)})vertices.push_back(vertex);
    };
    const auto line=[&](float x0,float y0,float x1,float y1,float thickness,Color color){
        const float dx=x1-x0,dy=y1-y0,length=std::sqrt(dx*dx+dy*dy);
        if(length<.00001f)return;
        const float px=-dy*thickness/length,py=dx*thickness/length;
        const auto v=[&](float x,float y){return MarkerVertex{x,y,color[0],color[1],color[2],1};};
        const auto a=v(x0+px,y0+py),b=v(x1+px,y1+py),c=v(x0-px,y0-py),d=v(x1-px,y1-py);
        for(const auto vertex:{a,b,c,c,b,d})vertices.push_back(vertex);
    };
    // Four short ticks leave the exact native marking ray unobstructed.
    if(lens)for(const auto color:{black,white}){
        const float width=color==black?.006f:.0025f;
        line(-.05f,0,-.022f,0,width,color);line(.022f,0,.05f,0,width,color);
        line(0,-.05f,0,-.022f,width,color);line(0,.022f,0,.05f,width,color);
    }
    const auto vp=matrixProduct(view,projection);unsigned visible{};
    for(size_t i=0;i<std::min(points.count,points.points.size());++i){
        const auto& point=points.points[i];const auto clip=transformPoint(vp,point.position);
        if(!std::isfinite(clip.w)||clip.w<=.01f)continue;
        const float x=clip.x/clip.w,y=clip.y/clip.w;
        if(!std::isfinite(x)||!std::isfinite(y)||(lens?x*x+y*y>.90f*.90f:std::abs(x)>.95f||std::abs(y)>.9f))continue;
        const auto delta=point.position-camera;const float distance=std::sqrt(mgs5vr::dot(delta,delta));
        if(!std::isfinite(distance)||distance>99999.f)continue;
        ++visible;
        const bool compact=!lens&&!point.letter;
        // Scale acquired-person glyphs, never their world anchor, waypoints or marking ray.
        const float scale=point.letter?1.f:std::clamp(std::isfinite(enemyMarkerScale)?enemyMarkerScale:.6f,.25f,1.5f);
        const float radius=(compact?.009f:.032f)*scale;
        const auto markerColor=point.letter?amber:red;
        for(const auto color:{black,markerColor}){
            const float width=(color==black?(compact?.0018f:.005f):(compact?.0008f:.002f))*scale;
            line(x,y+radius,x+radius,y,width,color);line(x+radius,y,x,y-radius,width,color);
            line(x,y-radius,x-radius,y,width,color);line(x-radius,y,x,y+radius,width,color);
        }
        char label[24]{};
        if(point.letter)std::snprintf(label,sizeof(label),"%c %uM",'A'+point.letter-1,static_cast<unsigned>(std::lround(distance)));
        else std::snprintf(label,sizeof(label),"%uM",static_cast<unsigned>(std::lround(distance)));
        const float pixel=(lens?.0075f:compact?.0025f:.0035f)*scale;const float length=static_cast<float>(std::strlen(label));
        // Keep nearby waypoint and person labels on opposite sides of the
        // marker, leaving the person and the exact aiming point visible.
        const float left=x-(length*6-1)*pixel*.5f,top=y+(point.letter?-.052f:compact?.036f:.112f)*scale;
        const float padding=(compact?.003f:.008f)*scale;
        quad(left-padding,top+padding,left+(length*6-1)*pixel+padding,top-7*pixel-padding,black);
        for(size_t n=0;label[n];++n){const auto glyph=markerGlyph(label[n]);
            for(size_t row=0;row<7;++row)for(size_t col=0;col<5;++col)if(glyph[row]&(1u<<(4-col))){
                const float gx=left+static_cast<float>(n*6+col)*pixel,gy=top-static_cast<float>(row)*pixel;
                quad(gx,gy,gx+pixel,gy-pixel,markerColor);
            }
        }
    }
    if(vertices.empty())return;
    ID3D11ShaderResourceView* none=nullptr;context->PSSetShaderResources(0,1,&none);
    context->OMSetRenderTargets(1,&target,housingMask);
    context->RSSetViewports(1,&viewport);context->RSSetState(resources.markerRasterizer.Get());
    context->OMSetDepthStencilState(housingMask?resources.markerMaskRead.Get():resources.markerDepth.Get(),0);
    context->OMSetBlendState(nullptr,nullptr,0xffffffffu);
    ID3D11Buffer* buffer=resources.markerVertices.Get();const UINT stride=sizeof(MarkerVertex),offset=0;
    context->IASetVertexBuffers(0,1,&buffer,&stride,&offset);context->IASetInputLayout(resources.markerInputLayout.Get());
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->VSSetShader(resources.markerVertexShader.Get(),nullptr,0);context->PSSetShader(resources.markerPixelShader.Get(),nullptr,0);
    // A busy outpost must not lose every label when it exceeds one upload.
    // Split only at triangle boundaries and keep each upload bounded.
    for(size_t first=0;first<vertices.size();first+=16383){
        const auto count=std::min(size_t{16383},vertices.size()-first);
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if(FAILED(context->Map(resources.markerVertices.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped)))return;
        std::memcpy(mapped.pData,vertices.data()+first,count*sizeof(MarkerVertex));context->Unmap(resources.markerVertices.Get(),0);
        context->Draw(static_cast<UINT>(count),0);
    }
    if(visible&&!resources.markerReported){resources.markerReported=true;mgs5vr::log("Native acquired markers reprojected from world positions");}
}

ID3D11DepthStencilView* binocularMarkerMask(ID3D11DeviceContext* context,ID3D11Device* device,
    const SavedState& state,const std::array<float,16>& world,
    const std::array<float,16>& view,const std::array<float,16>& projection){
    if(!resources.ready&&!createResources(device))return nullptr;
    if(!createMarkerResources(device)||!state.renderTarget)return nullptr;
    ComPtr<ID3D11Resource> resource;state.renderTarget->GetResource(&resource);
    ComPtr<ID3D11Texture2D> color;if(FAILED(resource.As(&color)))return nullptr;
    D3D11_TEXTURE2D_DESC desc{},old{};color->GetDesc(&desc);
    if(resources.markerMaskTexture)resources.markerMaskTexture->GetDesc(&old);
    if(!resources.markerMask||desc.Width!=old.Width||desc.Height!=old.Height
       ||desc.SampleDesc.Count!=old.SampleDesc.Count||desc.SampleDesc.Quality!=old.SampleDesc.Quality){
        resources.markerMask.Reset();resources.markerMaskTexture.Reset();
        desc.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;desc.MipLevels=desc.ArraySize=1;
        desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_DEPTH_STENCIL;
        desc.CPUAccessFlags=desc.MiscFlags=0;
        if(FAILED(device->CreateTexture2D(&desc,nullptr,&resources.markerMaskTexture))
           ||FAILED(device->CreateDepthStencilView(resources.markerMaskTexture.Get(),nullptr,&resources.markerMask)))return nullptr;
    }
    context->ClearDepthStencilView(resources.markerMask.Get(),D3D11_CLEAR_STENCIL,1,0);
    context->OMSetRenderTargets(0,nullptr,resources.markerMask.Get());
    context->OMSetDepthStencilState(resources.markerMaskWrite.Get(),1);
    const auto mvp=matrixProduct(matrixProduct(world,view),projection);Constants constants{};
    std::copy(mvp.begin(),mvp.end(),constants.mvp);std::copy(world.begin(),world.end(),constants.world);
    context->UpdateSubresource(resources.constants.Get(),0,nullptr,&constants,0,0);
    const UINT stride=sizeof(Vertex),offset=0;ID3D11Buffer* vertices=resources.vertices.Get();
    context->IASetInputLayout(resources.inputLayout.Get());context->IASetVertexBuffers(0,1,&vertices,&stride,&offset);
    context->IASetIndexBuffer(resources.indices.Get(),DXGI_FORMAT_R16_UINT,0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->VSSetShader(resources.vertexShader.Get(),nullptr,0);context->PSSetShader(nullptr,nullptr,0);
    ID3D11Buffer* buffer=resources.constants.Get();context->VSSetConstantBuffers(0,1,&buffer);
    context->RSSetState(resources.rasterizer.Get());if(state.viewportCount)context->RSSetViewports(1,&state.viewport);
    context->DrawIndexed(resources.indexCount,0,0);
    return resources.markerMask.Get();
}

bool drawLensPortal(ID3D11DeviceContext* context,const std::array<float,16>& world,
    const std::array<float,16>& view,const std::array<float,16>& projection,float magnification,
    const SavedState& state,ID3D11DepthStencilView* depthTarget,ID3D11ShaderResourceView* sceneSource,float reticle=0.f){
    if(magnification<1.f)return false;
    const bool trace=(++resources.lensTraceCalls%120u)==0u;
    const char* failure=nullptr;
    if((!sceneSource&&reticle<2.5f)||!state.renderTarget||!state.viewport.Width||!state.viewport.Height){
        failure=sceneSource?"lens target state unavailable":"native per-eye scene copy unavailable";
        if(trace)mgs5vr::log(std::string("Retail optic lens trace unavailable: ")+failure);
        if(!resources.lensFailureReported){resources.lensFailureReported=true;mgs5vr::log(std::string("Retail optic lens portal failed: ")+failure);}
        return false;
    }
    const auto mvp=matrixProduct(matrixProduct(world,view),projection);const auto clip=transformPoint(mvp,ocularCenter);
    if(!std::isfinite(clip.x)||!std::isfinite(clip.y)||!std::isfinite(clip.w)||clip.w<=.0001f){
        if(trace){std::ostringstream message;message<<"Retail optic lens trace clip="<<clip.x<<","<<clip.y<<","<<clip.z<<","<<clip.w;mgs5vr::log(message.str());}
        if(!resources.lensFailureReported){resources.lensFailureReported=true;std::ostringstream message;message<<"Retail optic lens portal failed: ocular clip="<<clip.x<<","<<clip.y<<","<<clip.z<<","<<clip.w;mgs5vr::log(message.str());}
        return false;
    }
    const float centerX=.5f*(clip.x/clip.w+1.f),centerY=.5f*(1.f-clip.y/clip.w);
    if(!std::isfinite(centerX)||!std::isfinite(centerY)){
        if(trace){std::ostringstream message;message<<"Retail optic lens trace center="<<centerX<<","<<centerY<<" clip="<<clip.x<<","<<clip.y<<","<<clip.z<<","<<clip.w;mgs5vr::log(message.str());}
        if(!resources.lensFailureReported){resources.lensFailureReported=true;std::ostringstream message;message<<"Retail optic lens portal failed: ocular center projects outside eye image center="<<centerX<<","<<centerY<<" clip="<<clip.x<<","<<clip.y<<","<<clip.z<<","<<clip.w;mgs5vr::log(message.str());}
        return false;
    }
    LensConstants constants{};std::copy(mvp.begin(),mvp.end(),std::begin(constants.mvp));
    constants.sampleCenter[0]=centerX;constants.sampleCenter[1]=centerY;constants.sampleCenter[2]=magnification;
    constants.sampleCenter[3]=reticle;
    const auto worldView=matrixProduct(world,view);const auto ocular=transformPoint(worldView,ocularCenter);
    const float distance=std::sqrt(ocular.x*ocular.x+ocular.y*ocular.y+ocular.z*ocular.z);
    const float facing=-(ocular.x*worldView[8]+ocular.y*worldView[9]+ocular.z*worldView[10])/std::max(distance,.001f);
    // Never show the portal through its back face or from inside the housing.
    if(facing<=mgs5vr::binocularMinimumFacing)return false;
    constants.viewport[0]=state.viewport.Width;constants.viewport[1]=state.viewport.Height;
    if(reticle>2.5f){
        // A collimated dot is viewed along the optic axis, not painted at
        // the centre of the glass. Project this eye onto the aperture plane
        // along that axis. worldView includes the aperture's uniform scale.
        const float scaleSquared=worldView[0]*worldView[0]+worldView[1]*worldView[1]+worldView[2]*worldView[2];
        if(!std::isfinite(scaleSquared)||scaleSquared<1e-8f)return false;
        constants.viewport[2]=-(ocular.x*worldView[0]+ocular.y*worldView[1]+ocular.z*worldView[2])/(scaleSquared*ocularRadius);
        constants.viewport[3]=-(ocular.x*worldView[4]+ocular.y*worldView[5]+ocular.z*worldView[6])/(scaleSquared*ocularRadius);
    }
    context->UpdateSubresource(resources.lensConstants.Get(),0,nullptr,&constants,0,0);
    ID3D11RenderTargetView* renderTarget=state.renderTarget.Get();
    context->OMSetRenderTargets(1,&renderTarget,depthTarget);
    if(state.viewportCount)context->RSSetViewports(1,&state.viewport);
    const UINT stride=sizeof(LensVertex),offset=0;ID3D11Buffer* vertexBuffer=resources.lensVertices.Get();
    context->IASetInputLayout(resources.lensInputLayout.Get());context->IASetVertexBuffers(0,1,&vertexBuffer,&stride,&offset);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    context->VSSetShader(resources.lensVertexShader.Get(),nullptr,0);ID3D11Buffer* constantBuffer=resources.lensConstants.Get();context->VSSetConstantBuffers(0,1,&constantBuffer);context->PSSetConstantBuffers(0,1,&constantBuffer);
    context->PSSetShader(resources.lensPixelShader.Get(),nullptr,0);ID3D11ShaderResourceView* scene=sceneSource;context->PSSetShaderResources(0,1,&scene);
    ID3D11SamplerState* sampler=resources.lensSampler.Get();context->PSSetSamplers(0,1,&sampler);
    context->RSSetState(resources.lensRasterizer.Get());context->OMSetDepthStencilState(
        projection[14]>0?resources.reversedLensDepthStencil.Get():resources.lensDepthStencil.Get(),0);
    const FLOAT blendFactor[4]{0,0,0,0};context->OMSetBlendState(resources.blend.Get(),blendFactor,0xffffffffu);
    context->Draw(4,0);
    if(trace){std::ostringstream message;message<<"Retail optic lens trace rendered center="<<centerX<<","<<centerY<<" magnification="<<magnification;mgs5vr::log(message.str());}
    return true;
}
}

namespace mgs5vr {
PropLightScope::PropLightScope(ID3D11DeviceContext* context,const EyeFrame& eye,
        const std::array<float,16>& view,bool indoors) noexcept :prior_(activePropEye){
    activePropEye=nullptr;
    if(!context||!eye.projected||!eye.sourceSequence||eye.eye>1)return;
    try{
        std::lock_guard lock(rendererMutex);
        ComPtr<ID3D11Device> device;context->GetDevice(&device);
        if(!device)return;
        if(resources.device.Get()!=device.Get()){resources=Resources{};resources.device=device;}
        auto& meter=resources.meter;
        if(meter.matches(eye)){activePropEye=&eye;return;}
        if(eye.eye!=0)return;
        if(!meter.attempted){
            meter.attempted=true;
            ComPtr<ID3DBlob> code;
            if(!compile(device.Get(),prop_light::meter,"cs_5_0",&code)
               ||!meter.initialize(device.Get(),code->GetBufferPointer(),code->GetBufferSize())){
                log("Scene prop light meter unavailable");return;
            }
        }
        if(!meter.ready)return;
        ComPtr<ID3D11Texture2D> source;
        if(!sceneSourceTexture(context,&source))return;
        D3D11_TEXTURE2D_DESC desc{};source->GetDesc(&desc);
        const auto format=shaderResourceFormat(desc.Format);
        if(format==DXGI_FORMAT_UNKNOWN)return;
        const bool encoded=format==DXGI_FORMAT_R8G8B8A8_UNORM||format==DXGI_FORMAT_B8G8R8A8_UNORM
            ||format==DXGI_FORMAT_B8G8R8X8_UNORM;
        ComPtr<ID3D11ShaderResourceView> image;
        if(desc.BindFlags&D3D11_BIND_SHADER_RESOURCE)image=lensSceneView(device.Get(),source.Get());
        // Never retain a reference to the swap chain. Some game output
        // textures lack SRV binding. Give those a private copy independent
        // of the viewfinder, lens and stereo delivery textures.
        const bool copy=!image;
        if(copy){
            D3D11_TEXTURE2D_DESC old{};
            if(resources.lightCopy)resources.lightCopy->GetDesc(&old);
            if(!resources.lightCopyView||!sameSceneDescription(desc,old)){
                resources.lightCopyView.Reset();resources.lightCopy.Reset();
                desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
                desc.MiscFlags=desc.CPUAccessFlags=0;
                if(FAILED(device->CreateTexture2D(&desc,nullptr,&resources.lightCopy)))return;
                resources.lightCopyView=lensSceneView(device.Get(),resources.lightCopy.Get());
            }
            image=resources.lightCopyView;
            if(!image)return;
        }
        ComPtr<ID3D11RenderTargetView> color;
        ComPtr<ID3D11DepthStencilView> depth;
        context->OMGetRenderTargets(1,&color,&depth);
        context->OMSetRenderTargets(0,nullptr,nullptr);
        if(copy)context->CopyResource(resources.lightCopy.Get(),source.Get());
        const bool metered=meter.update(context,image.Get(),eye,view,indoors,encoded);
        context->OMSetRenderTargets(1,color.GetAddressOf(),depth.Get());
        if(metered){
            activePropEye=&eye;
            if(!resources.meterLogged){
                log(std::string("Scene prop lighting active, shared stereo sample from ")+(copy?"copied":"direct")
                    +" native color, format "+std::to_string(format));
                resources.meterLogged=true;
            }
        }
    }catch(...){}
}
PropLightScope::~PropLightScope(){activePropEye=prior_;}

bool capturePhysicalOpticScene(ID3D11DeviceContext* context,const std::array<float,16>& view,
    const std::array<float,16>& projection,Vec3 cameraPosition,ID3D11Texture2D** output,bool waypoints,
    const OpticWaypoints* markers,float enemyMarkerScale) noexcept{
    if(output)*output=nullptr;
    if(!context||!output)return false;
    try{
        std::lock_guard lock(rendererMutex);
        ComPtr<ID3D11Device> device;context->GetDevice(device.GetAddressOf());
        if(!device)return false;
        if(resources.device.Get()!=device.Get()){resources=Resources{};resources.device=device;}
        SavedState state;save(context,state);
        const char* failure=nullptr;
        const bool copied=prepareSceneCopy(context,device.Get(),state,failure);
        if(copied&&waypoints){
            const auto points=markers?*markers:opticWaypoints();
            const D3D11_VIEWPORT viewport{0,0,static_cast<float>(resources.sceneDescription.Width),static_cast<float>(resources.sceneDescription.Height),0,1};
            drawWaypoints(context,device.Get(),view,projection,cameraPosition,points,resources.sceneOverlayTarget.Get(),viewport,true,nullptr,enemyMarkerScale);
        }
        restore(context,state);
        if(!copied)return false;
        *output=resources.sceneCopy.Get();(*output)->AddRef();
        return true;
    }catch(...){return false;}
}
void drawWorldWaypoints(ID3D11DeviceContext* context,const std::array<float,16>& view,
    const std::array<float,16>& projection,Vec3 cameraPosition,const OpticWaypoints& markers,
    HudMode mode,bool enemyMarkers,const std::array<float,16>* binocularWorld,float enemyMarkerScale) noexcept{
    if(!context||!markers.count)return;
    try{
        std::lock_guard lock(rendererMutex);
        ComPtr<ID3D11Device> device;context->GetDevice(&device);if(!device)return;
        if(resources.device.Get()!=device.Get()){resources=Resources{};resources.device=device;}
        SavedState state;save(context,state);
        OpticWaypoints visible=markers;visible.count=0;
        for(size_t i=0;i<std::min(markers.count,markers.points.size());++i)
            if(worldMarkerVisible(mode,enemyMarkers,markers.points[i].letter))
                visible.points[visible.count++]=markers.points[i];
        if(state.renderTarget&&state.viewportCount){
            auto* mask=binocularWorld?binocularMarkerMask(context,device.Get(),state,*binocularWorld,view,projection):nullptr;
            drawWaypoints(context,device.Get(),view,projection,cameraPosition,visible,state.renderTarget.Get(),state.viewport,false,mask,enemyMarkerScale);
        }
        restore(context,state);
    }catch(...){}
}
bool drawPhysicalWeaponScope(ID3D11DeviceContext* context,const std::array<float,16>& ocularWorld,
    const std::array<float,16>& view,const std::array<float,16>& projection,float radius,float magnification,
    ID3D11Texture2D* sceneSource,bool dotReticle,bool opaqueAtOnePower) noexcept {
    const bool collimator=dotReticle&&magnification==1.f&&!opaqueAtOnePower;
    if(!context||(!sceneSource&&!collimator)||!std::isfinite(radius)||radius<.003f||radius>.06f
       ||!std::isfinite(magnification)||magnification<1.f||magnification>16.f)return false;
    try{
        std::lock_guard lock(rendererMutex);ComPtr<ID3D11Device> device;
        context->GetDevice(&device);if(!device)return false;
        if(resources.device.Get()!=device.Get()){resources={};resources.device=device;}
        if(!createLensResources(device.Get()))return false;
        const auto image=collimator?ComPtr<ID3D11ShaderResourceView>{}:lensSceneView(device.Get(),sceneSource);
        if(!collimator&&!image)return false;
        // Reuse the aperture mesh, not the binocular housing or its sockets.
        // Translate its local centre to zero, scale its radius, then apply the
        // current native scope's ocular transform from the same weapon frame.
        const float scale=radius/ocularRadius;
        std::array<float,16> fit{scale,0,0,0,0,scale,0,0,0,0,scale,0,
            -ocularCenter.x*scale,-ocularCenter.y*scale,-ocularCenter.z*scale,1};
        const auto world=matrixProduct(fit,ocularWorld);
        for(const auto value:world)if(!std::isfinite(value))return false;
        SavedState state;save(context,state);if(!state.renderTarget){restore(context,state);return false;}
        ComPtr<ID3D11DepthStencilView> depth;
        if(!bindHousingDepth(context,device.Get(),state,projection[14]>0,depth)){restore(context,state);return false;}
        const bool drawn=drawLensPortal(context,world,view,projection,magnification,state,depth.Get(),image.Get(),collimator?3.f:dotReticle?2.f:1.f);
        restore(context,state);return drawn;
    }catch(...){return false;}
}
namespace {
bool drawBinocularMaterial(ID3D11DeviceContext* context,
    const OpticNativeLightingSource& source,ID3D11PixelShader* exactNativeShader,
    bool nativeProgramGpuJoinVerified,const OpticNativeGeometryPass* ownedPass=nullptr) noexcept{
    if(!context||nativeBinocularMaterialDrawing()||!nativeProgramGpuJoinVerified
        ||!opticLightingHousingSourceEligible(source)
        ||(!ownedPass&&!opticNativeBinocularMaterialShaderVerified(exactNativeShader)))return false;
    if(ownedPass&&(!ownedPass->nativePairVerified||!ownedPass->materialFamilyVerified))return false;
    try{
        const auto fresh=[&]{const auto now=steadyMilliseconds();
            return now>=source.eye.sampleTime&&now-source.eye.sampleTime<=150;};
        if(!fresh())return false;
        std::unique_lock lock(rendererMutex,std::try_to_lock);if(!lock)return false;
        ComPtr<ID3D11Device> device;context->GetDevice(device.GetAddressOf());if(!device)return false;
        if(resources.device.Get()!=device.Get())resources=Resources{};
        const auto eye=source.eye.eye;
        const auto generation=nativeBinocularMaterialGeneration();
        // The scope also covers shader binds and RAII restoration so our
        // temporary material never becomes a cached native binding identity.
        OpticNativeMaterialDrawScope drawing;
        NativeMaterialState state(context);if(!state.exactGeometryBinding(exactNativeShader))return false;
        if(ownedPass){
            if(ownedPass->pixelShader!=reinterpret_cast<uintptr_t>(state.pixelShader.Get())
                ||ownedPass->vertexShader!=reinterpret_cast<uintptr_t>(state.vertexShader.Get())
                ||!opticNativeSceneUploadVerified(context,source,*ownedPass))return false;
            ComPtr<ID3D11Buffer> scene;UINT first{},count=4096;
            if(state.context1)state.context1->VSGetConstantBuffers1(2,1,scene.GetAddressOf(),&first,&count);
            else context->VSGetConstantBuffers(2,1,scene.GetAddressOf());
            if(reinterpret_cast<uintptr_t>(scene.Get())!=ownedPass->sceneBuffer
                ||first!=ownedPass->firstConstant||count!=ownedPass->constantCount)return false;
        }
        if(resources.nativeInsertedValid[eye]&&resources.nativeInsertedGeneration[eye]==generation){const auto& previous=resources.nativeInsertedSources[eye];
            // The callback reports actual new draws, not cache hits; the late
            // housing independently reads the same exact-source success.
            if(opticLightingSameEye(previous.eye,source.eye))return !ownedPass&&previous.nativeCamera==source.nativeCamera
                &&opticLightingMatrixError(previous.binocularWorld,source.binocularWorld)==0
                &&opticLightingMatrixError(previous.view,source.view)==0&&opticLightingMatrixError(previous.projection,source.projection)==0;}
        if(!resources.attempted){resources.device=device;if(!createResources(device.Get()))return false;}
        if(!resources.ready||!createNativeMaterialResources(device.Get())||!fresh())return false;
        const auto worldView=matrixProduct(source.binocularWorld,source.view);
        const auto mvp=matrixProduct(worldView,source.projection);
        for(const auto value:mvp)if(!std::isfinite(value))return false;
        NativeMaterialConstants constants{};
        std::copy(mvp.begin(),mvp.end(),std::begin(constants.mvp));
        std::copy(worldView.begin(),worldView.end(),std::begin(constants.worldView));
        context->UpdateSubresource(resources.nativeMaterialView.Get(),0,nullptr,&constants,0,0);
        // No render target, DSV, native system buffer, mesh mask,
        // sampler, viewport or scissor binding is changed by this insertion.
        state.changed=true;
        const UINT stride=sizeof(Vertex),offset=0;ID3D11Buffer* vertices=resources.vertices.Get();
        context->IASetInputLayout(resources.nativeMaterialInputLayout.Get());context->IASetVertexBuffers(0,1,&vertices,&stride,&offset);
        context->IASetIndexBuffer(resources.indices.Get(),DXGI_FORMAT_R16_UINT,0);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(resources.nativeMaterialVertexShader.Get(),nullptr,0);
        if(ownedPass)context->PSSetShader(resources.nativeMaterialPixelShader.Get(),nullptr,0);
        ID3D11Buffer* view=resources.nativeMaterialView.Get();context->VSSetConstantBuffers(0,1,&view);
        ID3D11Buffer* parameters=resources.nativeMaterialParameters.Get();context->PSSetConstantBuffers(4,1,&parameters);
        const std::array<ID3D11ShaderResourceView*,4> maps{resources.diffuse.Get(),resources.nativeNormal.Get(),
            resources.nativeSpecular.Get(),resources.nativeMaterialMap.Get()};
        context->PSSetShaderResources(0,4,maps.data());context->RSSetState(resources.rasterizer.Get());
        // Use the proven writable native geometry pass's depth comparison,
        // stencil operations/reference and opaque MRT writes unchanged.
        context->DrawIndexed(resources.indexCount,0,0);
        resources.nativeInsertedSources[eye]=source;resources.nativeInsertedValid[eye]=true;
        resources.nativeInsertedGeneration[eye]=generation;
        if(!resources.nativeMaterialReported){resources.nativeMaterialReported=true;
            std::ostringstream message;message<<"Native binocular material inserted source="<<source.eye.sourceSequence
                <<" tracking="<<source.eye.trackingSequence<<" activation="<<source.eye.activation<<" eye="<<source.eye.eye
                <<" native_camera=0x"<<std::hex<<source.nativeCamera<<" native_ps=0x"<<reinterpret_cast<uintptr_t>(exactNativeShader)
                <<" owned_ps=0x"<<reinterpret_cast<uintptr_t>(ownedPass?resources.nativeMaterialPixelShader.Get():exactNativeShader)
                <<std::dec<<" exact_owned_shader=1 program_gpu_join_verified=1"
                <<" source_owned_ps="<<(ownedPass!=nullptr)<<" camera_cpu_upload_verified="<<(ownedPass!=nullptr)
                <<" native_gpu_pair_verified="<<(ownedPass?ownedPass->nativePairVerified:true)
                <<" native_vs_family_verified="<<(ownedPass?ownedPass->materialFamilyVerified:true)
                <<" original_ps_code_verified="<<(!ownedPass)
                <<" authored_maps=4 native_mrt_count=3 writable_native_depth=1";
            log(message.str());}
        return true;
    }catch(...){return false;}
}
bool drawOwnedBinocularMaterial(ID3D11DeviceContext* context,const OpticNativeLightingSource& source,
    const OpticNativeGeometryPass& pass) noexcept {
    return opticLightingGeometryPassEligible(pass)
        &&drawBinocularMaterial(context,source,reinterpret_cast<ID3D11PixelShader*>(pass.pixelShader),true,&pass);
}
}
bool drawNativeBinocularMaterialGBuffer(ID3D11DeviceContext* context,const OpticNativeLightingSource& source,
    ID3D11PixelShader* exactNativeShader,bool nativeProgramGpuJoinVerified) noexcept {
    return drawBinocularMaterial(context,source,exactNativeShader,nativeProgramGpuJoinVerified);
}

bool drawPhysicalBinoculars(ID3D11DeviceContext* context,const std::array<float,16>& world,const std::array<float,16>& view,
    const std::array<float,16>& projection,float magnification,ID3D11Texture2D* sceneSource,bool lensVisible,
    const EyeFrame* sourceEye) noexcept{
    if(!context)return false;
    try{
        std::lock_guard lock(rendererMutex);ComPtr<ID3D11Device> device;context->GetDevice(device.GetAddressOf());if(!device)return false;
        if(resources.device.Get()!=device.Get())resources=Resources{};
        if(!resources.attempted){resources.device=device;if(!createResources(device.Get()))return false;}
        if(!resources.ready||!std::isfinite(magnification)||magnification<1||magnification>4)return false;
        if(createNativeMaterialResources(device.Get()))setOpticNativeMaterialDrawCallback(&drawOwnedBinocularMaterial);
        SavedState state;save(context,state);if(!state.renderTarget){restore(context,state);return false;}
        bool nativeHousing=false;
        if(opticNativeBinocularMaterialEnabled()&&sourceEye&&sourceEye->eye<2&&resources.nativeInsertedValid[sourceEye->eye]
            &&resources.nativeInsertedGeneration[sourceEye->eye]==nativeBinocularMaterialGeneration()){
            const auto& inserted=resources.nativeInsertedSources[sourceEye->eye];
            nativeHousing=opticLightingSameEye(inserted.eye,*sourceEye)
                &&opticLightingMatrixError(inserted.binocularWorld,world)==0
                &&opticLightingMatrixError(inserted.view,view)==0&&opticLightingMatrixError(inserted.projection,projection)==0;}
        // The native eye remains the user's full stereo view. Optical
        // magnification is composited through the actual retail ocular; the
        // housing itself is always projected at world scale.
        const auto mvp=matrixProduct(matrixProduct(world,view),projection);for(float value:mvp)if(!std::isfinite(value)){restore(context,state);return false;}
        // The owned retail asset is a single monocular/telescope. Keep its
        // physical housing in both native stereo eyes, but show the optical
        // portal only through the eye that is actually behind its one ocular.
        // Copy the native scene before drawing the housing; the portal is
        // composited after the housing so its pixels survive the housing's
        // depth pass and remain confined to the real aperture.
        const bool needsLens=lensVisible&&magnification>1.0001f&&sceneSource;
        const auto sceneSourceView=needsLens?lensSceneView(device.Get(),sceneSource):ComPtr<ID3D11ShaderResourceView>{};
        if(needsLens&&!sceneSourceView){
            restore(context,state);
            if(!resources.lensFailureReported){resources.lensFailureReported=true;
                mgs5vr::log("Retail optic lens portal failed: scene copy view unavailable");}
            return false;
        }
        Constants constants{};std::copy(mvp.begin(),mvp.end(),std::begin(constants.mvp));std::copy(world.begin(),world.end(),std::begin(constants.world));
        ComPtr<ID3D11DepthStencilView> housingDepth;
        if(!bindHousingDepth(context,device.Get(),state,projection[14]>0,housingDepth,sourceEye)){restore(context,state);return false;}
        constants.baseColor[0]=1.f;constants.baseColor[1]=1.f;constants.baseColor[2]=1.f;constants.baseColor[3]=1.f;
        applyPropLight(context,constants,view);
        context->UpdateSubresource(resources.constants.Get(),0,nullptr,&constants,0,0);const UINT stride=sizeof(Vertex),offset=0;ID3D11Buffer* vertexBuffer=resources.vertices.Get();
        context->IASetInputLayout(resources.inputLayout.Get());context->IASetVertexBuffers(0,1,&vertexBuffer,&stride,&offset);context->IASetIndexBuffer(resources.indices.Get(),DXGI_FORMAT_R16_UINT,0);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);context->VSSetShader(resources.vertexShader.Get(),nullptr,0);ID3D11Buffer* constantsBuffer=resources.constants.Get();context->VSSetConstantBuffers(0,1,&constantsBuffer);
        context->PSSetShader(resources.pixelShader.Get(),nullptr,0);ID3D11ShaderResourceView* diffuse=resources.diffuse.Get();context->PSSetShaderResources(0,1,&diffuse);ID3D11SamplerState* sampler=resources.sampler.Get();context->PSSetSamplers(0,1,&sampler);context->RSSetState(resources.rasterizer.Get());context->OMSetDepthStencilState(projection[14]>0?resources.reversedDepthStencil.Get():resources.depthStencil.Get(),0);const FLOAT blendFactor[4]{0,0,0,0};
        // Once this exact eye/body was inserted into native lighting, retain
        // only its physical depth here for the ocular portal. Writing the old
        // fixed-light color would overwrite the native material result.
        context->OMSetBlendState(nativeHousing?resources.nativeHousingDepthOnlyBlend.Get():resources.blend.Get(),blendFactor,0xffffffffu);
        context->DrawIndexed(resources.indexCount,0,0);
        if(needsLens&&!drawLensPortal(context,world,view,projection,magnification,state,housingDepth.Get(),sceneSourceView.Get())){
            restore(context,state);if(!resources.lensReported){resources.lensReported=true;mgs5vr::log("Retail optic lens portal unavailable; optical rendering remains failed closed");}return false;
        }
        restore(context,state);if(!resources.reported){resources.reported=true;mgs5vr::log("Retail binocular FMDL rendered in both native stereo eyes");}return true;
    }catch(...){return false;}
}
bool drawPhysicalIdroid(ID3D11DeviceContext* context,const std::array<float,16>& world,
    const std::array<float,16>& view,const std::array<float,16>& projection) noexcept{
    if(!context)return false;
    try{
        std::lock_guard lock(rendererMutex);ComPtr<ID3D11Device> device;context->GetDevice(device.GetAddressOf());
        if(!device)return false;
        if(resources.device.Get()!=device.Get()){resources=Resources{};resources.device=device;}
        if(!createIdroidResources(device.Get()))return false;
        const auto mvp=matrixProduct(matrixProduct(world,view),projection);
        for(float value:mvp)if(!std::isfinite(value))return false;
        SavedState state;save(context,state);if(!state.renderTarget){restore(context,state);return false;}
        ComPtr<ID3D11DepthStencilView> depth;
        if(!bindHousingDepth(context,device.Get(),state,projection[14]>0,depth)){restore(context,state);return false;}
        IdroidConstants constants{};std::copy(mvp.begin(),mvp.end(),std::begin(constants.mvp));
        std::copy(world.begin(),world.end(),std::begin(constants.world));
        constants.baseColor[0]=constants.baseColor[1]=constants.baseColor[2]=1.f;constants.baseColor[3]=1.f;
        context->UpdateSubresource(resources.idroidConstants.Get(),0,nullptr,&constants,0,0);
        const UINT stride=sizeof(IdroidVertex),offset=0;ID3D11Buffer* vertexBuffer=resources.idroidVertices.Get();
        context->IASetInputLayout(resources.idroidInputLayout.Get());context->IASetVertexBuffers(0,1,&vertexBuffer,&stride,&offset);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(resources.idroidVertexShader.Get(),nullptr,0);
        ID3D11Buffer* constantBuffer=resources.idroidConstants.Get();context->VSSetConstantBuffers(0,1,&constantBuffer);context->PSSetConstantBuffers(0,1,&constantBuffer);
        context->PSSetShader(resources.idroidPixelShader.Get(),nullptr,0);
        context->RSSetState(resources.idroidRasterizer.Get());
        context->OMSetDepthStencilState(projection[14]>0?resources.idroidReversedDepthStencil.Get():resources.idroidDepthStencil.Get(),0);
        const FLOAT blendFactor[4]{0,0,0,0};context->OMSetBlendState(resources.idroidBlend.Get(),blendFactor,0xffffffffu);
        if(resources.idroidVertexCount)context->Draw(resources.idroidVertexCount,0);
        restore(context,state);
        if(!resources.idroidReported){resources.idroidReported=true;mgs5vr::log("Native iDroid front display bound to palm; overlay bezel disabled");}
        return true;
    }catch(...){return false;}
}
bool drawPhysicalIdroidCursor(ID3D11DeviceContext* context,const std::array<float,16>& world,
    const std::array<float,16>& view,const std::array<float,16>& projection) noexcept{
    if(!context)return false;
    try{
        std::lock_guard lock(rendererMutex);ComPtr<ID3D11Device> device;context->GetDevice(device.GetAddressOf());
        if(!device)return false;
        if(resources.device.Get()!=device.Get()){resources=Resources{};resources.device=device;}
        if(!createIdroidResources(device.Get()))return false;
        const auto mvp=matrixProduct(matrixProduct(world,view),projection);
        for(float value:mvp)if(!std::isfinite(value))return false;
        SavedState state;save(context,state);if(!state.renderTarget){restore(context,state);return false;}
        ComPtr<ID3D11DepthStencilView> depth;
        if(!bindHousingDepth(context,device.Get(),state,projection[14]>0,depth)){restore(context,state);return false;}
        IdroidConstants constants{};std::copy(mvp.begin(),mvp.end(),std::begin(constants.mvp));
        std::copy(world.begin(),world.end(),std::begin(constants.world));
        // The cursor is a projection marker, not a lit housing surface. Keep
        // it emissive enough to remain readable over the native blue map.
        constants.baseColor[0]=constants.baseColor[1]=constants.baseColor[2]=3.f;constants.baseColor[3]=1.f;
        context->UpdateSubresource(resources.idroidConstants.Get(),0,nullptr,&constants,0,0);
        const UINT stride=sizeof(IdroidVertex),offset=0;ID3D11Buffer* vertexBuffer=resources.idroidCursorVertices.Get();
        context->IASetInputLayout(resources.idroidInputLayout.Get());context->IASetVertexBuffers(0,1,&vertexBuffer,&stride,&offset);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(resources.idroidVertexShader.Get(),nullptr,0);
        ID3D11Buffer* constantBuffer=resources.idroidConstants.Get();context->VSSetConstantBuffers(0,1,&constantBuffer);context->PSSetConstantBuffers(0,1,&constantBuffer);
        context->PSSetShader(resources.idroidPixelShader.Get(),nullptr,0);
        context->RSSetState(resources.idroidRasterizer.Get());
        context->OMSetDepthStencilState(projection[14]>0?resources.idroidReversedDepthStencil.Get():resources.idroidDepthStencil.Get(),0);
        const FLOAT blendFactor[4]{0,0,0,0};context->OMSetBlendState(resources.idroidBlend.Get(),blendFactor,0xffffffffu);
        context->Draw(resources.idroidCursorVertexCount,0);restore(context,state);return true;
    }catch(...){return false;}
}
// A scored, rounded tablet traced in profile from the three retail inventory
// images. Dimensions and the folded presentation of the carton are VR fits.
bool createPouchTablet(ID3D11Device* device,RetailGpuAsset& asset){
    constexpr float pi=3.14159265f;
    constexpr std::array<float,11> xs{-.010f,-.0095f,-.0084f,-.006f,-.0006f,0,.0006f,.006f,.0084f,.0095f,.010f};
    constexpr std::array<float,11> widths{.04f,.48f,.80f,1,1,.92f,1,1,.80f,.48f,.04f};
    std::vector<Vertex> vertices;std::vector<uint16_t> indices;
    for(size_t j=0;j<xs.size();++j){
        for(int i=0;i<16;++i){
            const float a=2*pi*i/16,c=std::cos(a),s=std::sin(a);
            Vertex v{};v.position[0]=xs[j];v.position[1]=.003f*widths[j]*c;
            v.position[2]=.004f*widths[j]*s;v.normal[0]=j<3?-.6f:j>7?.6f:0;v.normal[1]=c;v.normal[2]=s*.75f;
            vertices.push_back(v);
            if(j){
                const auto prev=static_cast<uint16_t>((j-1)*16+i),next=static_cast<uint16_t>((j-1)*16+(i+1)%16);
                const auto cur=static_cast<uint16_t>(prev+16),end=static_cast<uint16_t>(next+16);
                indices.insert(indices.end(),{prev,next,cur,cur,next,end});
            }
        }
    }
    return createCabinSurface(device,asset,vertices,indices,{0xffe5e2d8},1,1);
}
// Open webbing sleeve. The lip folds back into the cavity so it also reads
// from above when the player removes the contents.
bool createPouchSleeve(ID3D11Device* device,RetailGpuAsset& asset){
    constexpr int segments=24;
    constexpr std::array<float,7> heights{-.074f,-.066f,-.009f,-.004f,-.004f,-.012f,-.064f};
    constexpr std::array<float,7> radii{.1f,.88f,1.f,1.035f,.94f,.91f,.80f};
    std::vector<Vertex> vertices;
    std::vector<uint16_t> indices;
    for(size_t j=0;j<heights.size();++j){
        for(int n=0;n<=segments;++n){
            const float a=n*(6.2831853f/segments),x=std::cos(a),z=std::sin(a);
            Vertex v{};
            v.position[0]=.044f*radii[j]*x;
            v.position[1]=heights[j];
            v.position[2]=.035f*radii[j]*z;
            v.normal[0]=j>3?-x:x;v.normal[1]=j==3?1.f:.12f;v.normal[2]=j>3?-z:z;
            v.uv[0]=float(n)/segments;v.uv[1]=(heights[j]+.074f)/.070f;
            vertices.push_back(v);
            if(j&&n){
                const auto d=static_cast<uint16_t>(vertices.size()-1);
                const uint16_t c=d-1,b=d-segments-1,a0=b-1;
                indices.insert(indices.end(),{a0,c,b,b,c,d});
            }
        }
    }
    std::vector<uint32_t> weave(64*32);
    for(size_t i=0;i<weave.size();++i){
        const size_t x=i%64,y=i/64;
        weave[i]=y>28||y<2?0xff2a3433u:((x/2+y)%2?0xff394742u:0xff424f49u);
    }
    return createCabinSurface(device,asset,vertices,indices,weave,64,32);
}
bool createFoldedCarton(ID3D11Device* device,RetailGpuAsset& asset,const std::filesystem::path& texture){
    std::vector<Vertex> vertices;std::vector<uint16_t> indices;
    for(int fold=0;fold<3;++fold){
        const float edge=fold*.0015f,y=fold*.0045f;
        std::vector<IdroidVertex> panel;
        appendIdroidBox(panel,{-.096f+edge,y,-.055f},{.096f-edge,y+.0038f,.055f},{1,1,1,1});
        for(const auto& p:panel){
            Vertex v{};std::copy_n(p.position,3,v.position);std::copy_n(p.normal,3,v.normal);
            v.uv[0]=.07f+(p.position[0]+.096f)*1.6f;v.uv[1]=.04f+(p.position[2]+.055f)*2.1f;
            indices.push_back(static_cast<uint16_t>(vertices.size()));vertices.push_back(v);
        }
    }
    std::string error;const auto diffuse=readRetailDds(texture,error);
    if(!diffuse||!createCabinSurface(device,asset,vertices,indices,{0xffffffffu},1,1))return false;
    asset.diffuse.Reset();
    asset.ready=createRetailDiffuseView(device,*diffuse,asset.diffuse);
    return asset.ready;
}
void drawPouchContents(ID3D11DeviceContext* context,const PouchRenderList& items,
    const std::array<float,16>& view,const std::array<float,16>& projection,const EyeFrame& eye) noexcept{
    if(!context)return;
    try{
        std::lock_guard lock(rendererMutex);
        ComPtr<ID3D11Device> device;context->GetDevice(device.GetAddressOf());
        if(!device)return;
        if(resources.device.Get()!=device.Get()){resources=Resources{};resources.device=device;}
        if(!resources.attempted&&!createResources(device.Get()))return;
        if(!resources.ready)return;
        // Finish all allocation and disk access before modifying the game's pipeline.
        if(!items.closedCompartments&&!resources.pouchSleeveAttempted){
            resources.pouchSleeveAttempted=true;
            createPouchSleeve(device.Get(),resources.pouchSleeve);
        }
        const Resources::SidearmAssets* sidearm=nullptr;
        if(items.hasHolster){
            if(const auto* profile=sidearmProfile(items.sidearmCode)){
                auto [entry,fresh]=resources.sidearmAssets.try_emplace(std::pair{profile->code,items.lightChannel});
                auto& pair=entry->second;
                if(fresh){
                    const auto dir=gameRoot()/L"retail-assets";
                    createProp(device.Get(),pair.holster,cabin_model::pistolHolster(profile->width,profile->depth,items.lightChannel));
                    if(items.lightChannel)createRetailGpuAsset(device.Get(),pair.light,dir/lightFL01Path,
                        dir/lightFL01Diffuse,"holstered rail light",lightFL01Digest);
                    createRetailGpuAsset(device.Get(),pair.receiver,dir/profile->path,dir/profile->diffuse,
                        "holstered sidearm",profile->digest);
                }
                if(pair.holster.ready&&pair.receiver.ready)sidearm=&pair;
            }
        }
        const auto loadAmmo=[&](uint64_t code)->const Resources::ReloadAssets*{
            const auto* profile=code?findAmmo(code):nullptr;
            if(!profile)return nullptr;
            auto [entry,fresh]=resources.reloadAssets.try_emplace(code);
            auto& pair=entry->second;
            if(fresh){
                const auto dir=gameRoot()/L"retail-assets";
                if(!createRetailGpuAsset(device.Get(),pair.ammo,dir/profile->path,dir/profile->diffuse,
                                         "reload part",profile->digest))return nullptr;
                const auto fit=cabin_model::fitDock(*profile,pair.ammo.minZ,pair.ammo.maxZ);
                createProp(device.Get(),pair.dock,cabin_model::reloadDock(fit));
                createProp(device.Get(),pair.dryDock,cabin_model::reloadDock(fit,true));
            }
            return pair.dock.ready&&pair.ammo.ready?&pair:nullptr;
        };
        const auto* reload=loadAmmo(items.ammoCode);
        const auto* attached=sidearm&&items.hasSidearm?loadAmmo(items.sidearmAmmoCode):nullptr;
        std::array<const RetailGpuAsset*,16> meshes{};
        for(size_t i=0;i<items.equipment.size();++i){
            const auto asset=pouchAsset(items.equipment[i]);
            if(!asset.diffuse)continue;
            auto [it,fresh]=resources.pouchAssets.try_emplace(asset.diffuse);
            if(fresh){
                const auto dir=gameRoot()/L"retail-assets";
                if(asset.shape==CarryShape::tablet)createPouchTablet(device.Get(),it->second);
                else if(asset.shape==CarryShape::foldedCarton)createFoldedCarton(device.Get(),it->second,dir/asset.diffuse);
                else createRetailGpuAsset(device.Get(),it->second,dir/asset.model,dir/asset.diffuse,"field pouch");
            }
            if(it->second.ready)meshes[i]=&it->second;
        }
        SavedState state;save(context,state);
        ComPtr<ID3D11DepthStencilView> depth;
        if(state.renderTarget&&bindHousingDepth(context,device.Get(),state,projection[14]>0,depth,&eye)){
            if(reload){
                const auto& dock=items.dry&&reload->dryDock.ready?reload->dryDock:reload->dock;
                drawOpeningAsset(context,dock,state.renderTarget.Get(),depth.Get(),items.ammoDock,view,projection);
                if(items.showParkedAmmo)
                    drawOpeningAsset(context,reload->ammo,state.renderTarget.Get(),depth.Get(),items.parkedAmmo,view,projection);
                if(items.showLooseAmmo)
                    drawOpeningAsset(context,reload->ammo,state.renderTarget.Get(),depth.Get(),items.looseAmmo,view,projection);
            }
            if(sidearm){
                drawOpeningAsset(context,sidearm->holster,state.renderTarget.Get(),depth.Get(),items.holster,view,projection);
                if(items.hasSidearm)
                    drawOpeningAsset(context,sidearm->receiver,state.renderTarget.Get(),depth.Get(),items.sidearm,view,projection);
                if(items.hasSidearm&&items.hasLight&&sidearm->light.ready)
                    drawOpeningAsset(context,sidearm->light,state.renderTarget.Get(),depth.Get(),items.sidearmLight,view,projection);
                if(attached)
                    drawOpeningAsset(context,attached->ammo,state.renderTarget.Get(),depth.Get(),items.sidearmMagazine,view,projection);
            }
            if(!items.closedCompartments&&resources.pouchSleeve.ready){
                for(size_t i=0;i<items.equipment.size();++i)if(items.equipment[i])
                    drawOpeningAsset(context,resources.pouchSleeve,state.renderTarget.Get(),depth.Get(),items.compartments[i],view,projection);
            }
            for(size_t i=0;i<items.equipment.size();++i)if(meshes[i])
                drawOpeningAsset(context,*meshes[i],state.renderTarget.Get(),depth.Get(),items.worlds[i],view,projection);
        }
        restore(context,state);
    }catch(...){}
}
bool drawStowedIdroid(ID3D11DeviceContext* context,const std::array<float,16>& world,
    const std::array<float,16>& view,const std::array<float,16>& projection,const EyeFrame& eye) noexcept{
    if(!context)return false;
    try{
        std::lock_guard lock(rendererMutex);
        ComPtr<ID3D11Device> device;context->GetDevice(device.GetAddressOf());
        if(!device)return false;
        if(resources.device.Get()!=device.Get()){resources=Resources{};resources.device=device;}
        if(!resources.attempted&&!createResources(device.Get()))return false;
        if(!resources.ready)return false;
        if(!resources.stowedIdroidAttempted){
            resources.stowedIdroidAttempted=true;
            const auto dir=gameRoot()/L"retail-assets/Assets/tpp/item/idr";
            createRetailGpuAsset(device.Get(),resources.stowedIdroid,dir/L"Scenes/idr0_main0_def.fmdl",
                dir/L"Pictures/idr0_main0_def_c00_bsm.dds","stowed iDroid");
        }
        if(!resources.stowedIdroid.ready)return false;
        SavedState state;save(context,state);
        ComPtr<ID3D11DepthStencilView> depth;
        const bool drawn=state.renderTarget&&bindHousingDepth(context,device.Get(),state,projection[14]>0,depth,&eye)
            &&drawOpeningAsset(context,resources.stowedIdroid,state.renderTarget.Get(),depth.Get(),world,view,projection);
        restore(context,state);
        return drawn;
    }catch(...){return false;}
}
bool drawOpeningProps(ID3D11DeviceContext* context,const CabinBenchFrame& bench,const CabinDeckMatrices& deck,
    const std::array<float,16>& view,const std::array<float,16>& projection,const EyeFrame& eye) noexcept{
    if(!context)return false;
    try{
        std::lock_guard lock(rendererMutex);ComPtr<ID3D11Device> device;context->GetDevice(device.GetAddressOf());
        if(!device)return false;
        if(resources.device.Get()!=device.Get()){resources=Resources{};resources.device=device;}
        if(!resources.attempted){if(!createResources(device.Get()))return false;}
        if(!resources.ready||!createOpeningResources(device.Get())||!resources.openingReady)return false;
        SavedState state;save(context,state);if(!state.renderTarget){restore(context,state);return false;}
        ComPtr<ID3D11DepthStencilView> depth;
        if(!bindHousingDepth(context,device.Get(),state,projection[14]>0,depth,&eye)){restore(context,state);return false;}
        const auto draw=[&](const RetailGpuAsset& part,const std::array<float,16>& world,bool lit=false){
            return drawOpeningAsset(context,part,state.renderTarget.Get(),depth.Get(),world,view,projection,lit);
        };
        bool cassettes=true;
        size_t cue=0;
        for(size_t i=0;i<bench.tapes.size();++i){
            const auto& tape=bench.tapes[i];
            const auto& world=deck.tapes[i];
            cassettes=draw(resources.openingCassette,world)&&draw(resources.openingLabels[i],world,true)&&cassettes;
            if(bench.nearTape[0]==int(i)||bench.nearTape[1]==int(i)||tape.state==CabinTapeState::presented)
                draw(resources.tapeHighlight,world,true);
            if(tape.state==CabinTapeState::guiding)cue=std::max(cue,size_t(cabinTapeAtLatch(tape,bench.layout)?2:1));
        }
        if(bench.lidOpen>.1f)draw(resources.deckRails[cue],deck.slot,cue!=0);
        if(bench.inserted>=0||bench.ejectTravel>0){
            draw(resources.deckKey,deck.eject);
            draw(resources.deckEject,deck.eject,true);
            if(bench.nearEject)draw(resources.deckHighlight,deck.eject,true);
            if(bench.playReady||bench.blocked||bench.playTravel>0){
                draw(resources.deckKey,deck.play);
                draw(bench.playReady||bench.playTravel>0?resources.deckPlay:resources.deckHold,deck.play,true);
                if(bench.playReady&&bench.nearPlay)draw(resources.deckHighlight,deck.play,true);
            }
        }
        restore(context,state);
        if(cassettes&&!resources.openingReported){
            resources.openingReported=true;mgs5vr::log("Physical labelled cassettes use the existing native cabin player; native depth join reported separately");
        }
        return cassettes;
    }catch(...){return false;}
}

bool drawFirstPersonEyepatch(ID3D11DeviceContext* context,Pose head,Pose rightEye,const EyeView& eye) noexcept {
    if(!context)return false;
    try {
        std::lock_guard lock(rendererMutex);
        ComPtr<ID3D11Device> device;context->GetDevice(&device);if(!device)return false;
        if(resources.device.Get()!=device.Get()){resources=Resources{};resources.device=device;}
        if(!createMarkerResources(device.Get()))return false;
        if(!resources.eyepatchBlend){
            D3D11_BLEND_DESC blend{};auto& target=blend.RenderTarget[0];
            target.BlendEnable=TRUE;target.SrcBlend=D3D11_BLEND_SRC_ALPHA;
            target.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;target.BlendOp=D3D11_BLEND_OP_ADD;
            target.SrcBlendAlpha=D3D11_BLEND_ONE;target.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;
            target.BlendOpAlpha=D3D11_BLEND_OP_ADD;target.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
            if(FAILED(device->CreateBlendState(&blend,&resources.eyepatchBlend)))return false;
        }
        struct PatchVertex {float clip[4];float uv[3];};
        if(!resources.eyepatch.ready){
            if(resources.eyepatchAttempted)return false;
            resources.eyepatchAttempted=true;
            const auto root=gameRoot()/L"retail-assets/Assets/tpp/chara/sna";
            std::string failure;
            const auto model=readRetailFmdl(root/L"Scenes/sna0_face0_cov.fmdl",failure,20);
            const auto texture=readRetailDds(root/L"Pictures/sna0_face1_def_bsm.dds",failure);
            if(!model||!texture||model->sha256!="7fd7f6e5c981a957ede9f8113d334c67f5ef706766be7f84a79a41e6fb9bfdd5"
               ||texture->sha256!="adf9bcee7dd55b3d5ebe524f0aa6e0d060cfca8dec540223014f9df5c4299ade"
               ||model->vertices.size()!=142||model->indices.size()!=411){
                log("Native first-person eyepatch unavailable: "+failure);return false;
            }
            constexpr auto vs=R"(
struct V {float4 clip:POSITION;float3 uv:TEXCOORD;};
struct O {float4 position:SV_POSITION;float3 uv:TEXCOORD;};
O main(V v){O o;o.position=v.clip;o.uv=v.uv;return o;})";
            constexpr auto ps=R"(
Texture2D nativeFace:register(t0);SamplerState nativeSampler:register(s0);
float4 main(float4 position:SV_POSITION,float3 uv:TEXCOORD):SV_TARGET{
 // The hidden head still occludes the rear wrapping straps. Keep the actual
 // native front surface; do not expose inside-head straps through the face.
 clip(uv.z-.105);
 // Matte black cloth: the face atlas contains baked highlights that look like
 // reflections at this near-eye distance. Preserve geometry, not that lighting.
 return float4(.012,.014,.018,.72);})";
            ComPtr<ID3DBlob> vertex,pixel;
            if(!compile(device.Get(),vs,"vs_5_0",&vertex)||!compile(device.Get(),ps,"ps_5_0",&pixel))return false;
            if(FAILED(device->CreateVertexShader(vertex->GetBufferPointer(),vertex->GetBufferSize(),nullptr,&resources.eyepatchVs))
               ||FAILED(device->CreatePixelShader(pixel->GetBufferPointer(),pixel->GetBufferSize(),nullptr,&resources.eyepatchPs)))return false;
            const D3D11_INPUT_ELEMENT_DESC elements[]{
                {"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
                {"TEXCOORD",0,DXGI_FORMAT_R32G32B32_FLOAT,0,16,D3D11_INPUT_PER_VERTEX_DATA,0}};
            if(FAILED(device->CreateInputLayout(elements,2,vertex->GetBufferPointer(),vertex->GetBufferSize(),&resources.eyepatchLayout)))return false;
            D3D11_BUFFER_DESC vb{};vb.ByteWidth=static_cast<UINT>(model->vertices.size()*sizeof(PatchVertex));
            vb.Usage=D3D11_USAGE_DYNAMIC;vb.BindFlags=D3D11_BIND_VERTEX_BUFFER;vb.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
            D3D11_BUFFER_DESC ib{};ib.ByteWidth=static_cast<UINT>(model->indices.size()*sizeof(uint16_t));
            ib.Usage=D3D11_USAGE_IMMUTABLE;ib.BindFlags=D3D11_BIND_INDEX_BUFFER;
            D3D11_SUBRESOURCE_DATA indices{model->indices.data(),0,0};
            D3D11_SAMPLER_DESC sampler{};sampler.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
            sampler.AddressU=sampler.AddressV=sampler.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sampler.MaxLOD=D3D11_FLOAT32_MAX;
            if(FAILED(device->CreateBuffer(&vb,nullptr,&resources.eyepatch.vertices))
               ||FAILED(device->CreateBuffer(&ib,&indices,&resources.eyepatch.indices))
               ||FAILED(device->CreateSamplerState(&sampler,&resources.eyepatchSampler))
               ||!createRetailDiffuseView(device.Get(),*texture,resources.eyepatch.diffuse))return false;
            resources.eyepatch.bindVertices=model->vertices;resources.eyepatch.indexCount=411;resources.eyepatch.ready=true;
            log("Native first-person eyepatch loaded: owned face0 mesh20, 142 vertices, 137 triangles, native diffuse/UVs");
        }
        std::vector<PatchVertex> vertices;vertices.reserve(resources.eyepatch.bindVertices.size());
        for(const auto& native:resources.eyepatch.bindVertices){
            const auto clip=projectEyepatch(head,rightEye,eye,eyepatchHeadPoint({native.position[0],native.position[1],native.position[2]}));
            if(!clip)return false;
            vertices.push_back({{(*clip)[0],(*clip)[1],(*clip)[2],(*clip)[3]},{native.uv[0],native.uv[1],native.position[2]}});
        }
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if(FAILED(context->Map(resources.eyepatch.vertices.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped)))return false;
        std::memcpy(mapped.pData,vertices.data(),vertices.size()*sizeof(PatchVertex));context->Unmap(resources.eyepatch.vertices.Get(),0);
        SavedState saved;save(context,saved);if(!saved.renderTarget){restore(context,saved);return false;}
        ID3D11RenderTargetView* target=saved.renderTarget.Get();context->OMSetRenderTargets(1,&target,nullptr);
        context->RSSetState(resources.markerRasterizer.Get());context->OMSetDepthStencilState(resources.markerDepth.Get(),0);
        context->OMSetBlendState(resources.eyepatchBlend.Get(),nullptr,0xffffffffu);
        const UINT stride=sizeof(PatchVertex),offset=0;ID3D11Buffer* buffer=resources.eyepatch.vertices.Get();
        context->IASetVertexBuffers(0,1,&buffer,&stride,&offset);context->IASetInputLayout(resources.eyepatchLayout.Get());
        context->IASetIndexBuffer(resources.eyepatch.indices.Get(),DXGI_FORMAT_R16_UINT,0);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(resources.eyepatchVs.Get(),nullptr,0);context->PSSetShader(resources.eyepatchPs.Get(),nullptr,0);
        ID3D11ShaderResourceView* texture=resources.eyepatch.diffuse.Get();context->PSSetShaderResources(0,1,&texture);
        ID3D11SamplerState* sampler=resources.eyepatchSampler.Get();context->PSSetSamplers(0,1,&sampler);
        context->DrawIndexed(resources.eyepatch.indexCount,0,0);restore(context,saved);return true;
    }catch(...){return false;}
}

static bool drawWristSurface(ID3D11DeviceContext* context,const std::array<float,16>& world,
    const std::array<float,16>& view,const std::array<float,16>& projection,
    std::string_view idroidBinding,const WristKitFrame& kit,const EyeFrame* eye=nullptr) noexcept{
    if(!context)return false;
    try{
        std::lock_guard lock(rendererMutex);ComPtr<ID3D11Device> device;context->GetDevice(device.GetAddressOf());
        if(!device)return false;
        if(resources.device.Get()!=device.Get()){resources=Resources{};resources.device=device;}
        if(!createWristResources(device.Get(),idroidBinding,kit))return false;
        const auto mvp=matrixProduct(matrixProduct(world,view),projection);
        for(float value:mvp)if(!std::isfinite(value))return false;
        SavedState state;save(context,state);if(!state.renderTarget){restore(context,state);return false;}
        ComPtr<ID3D11DepthStencilView> depth;
        if(!bindHousingDepth(context,device.Get(),state,projection[14]>0,depth,eye)){restore(context,state);return false;}
        LensConstants constants{};std::copy(mvp.begin(),mvp.end(),std::begin(constants.mvp));
        context->UpdateSubresource(resources.lensConstants.Get(),0,nullptr,&constants,0,0);
        ID3D11RenderTargetView* target=state.renderTarget.Get();context->OMSetRenderTargets(1,&target,depth.Get());
        const UINT stride=sizeof(LensVertex),offset=0;ID3D11Buffer* vertices=resources.wristHintVertices.Get();
        context->IASetInputLayout(resources.lensInputLayout.Get());context->IASetVertexBuffers(0,1,&vertices,&stride,&offset);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
        context->VSSetShader(resources.lensVertexShader.Get(),nullptr,0);
        ID3D11Buffer* buffer=resources.lensConstants.Get();context->VSSetConstantBuffers(0,1,&buffer);
        context->PSSetShader(resources.wristHintPixelShader.Get(),nullptr,0);
        ID3D11ShaderResourceView* texture=resources.wristHintTexture.Get();context->PSSetShaderResources(0,1,&texture);
        ID3D11SamplerState* sampler=resources.lensSampler.Get();context->PSSetSamplers(0,1,&sampler);
        context->RSSetState(resources.lensRasterizer.Get());context->OMSetDepthStencilState(
            projection[14]>0?resources.reversedLensDepthStencil.Get():resources.lensDepthStencil.Get(),0);
        const FLOAT factors[4]{};context->OMSetBlendState(resources.blend.Get(),factors,0xffffffffu);
        context->Draw(4,0);restore(context,state);
        if(kit.page==KitPage::hidden&&!resources.wristHintReported){resources.wristHintReported=true;log("ACC deployment guidance drawn on source LEFT forearm");}
        return true;
    }catch(...){return false;}
}
bool drawAccWristHint(ID3D11DeviceContext* context,const std::array<float,16>& world,
    const std::array<float,16>& view,const std::array<float,16>& projection,std::string_view idroidBinding) noexcept{
    if(idroidBinding.empty()||idroidBinding=="UNBOUND"||idroidBinding.size()>512)return false;
    return drawWristSurface(context,world,view,projection,idroidBinding,{});
}
bool drawWristKit(ID3D11DeviceContext* context,const std::array<float,16>& world,
    const std::array<float,16>& view,const std::array<float,16>& projection,const WristKitFrame& kit,
    const EyeFrame& eye) noexcept{
    return kit.page!=KitPage::hidden&&drawWristSurface(context,world,view,projection,{},kit,&eye);
}

bool drawCabinStudio(ID3D11DeviceContext* context,const CabinStudioFrame& frame,const CabinStudioMatrices& worlds,
    const std::array<float,16>& view,const std::array<float,16>& projection,const EyeFrame& eye,
    ID3D11Texture2D* cameraScene) noexcept{
    if(!context||!frame.available)return false;
    try{
        std::lock_guard lock(rendererMutex);ComPtr<ID3D11Device> device;context->GetDevice(&device);if(!device)return false;
        if(resources.device.Get()!=device.Get()){resources=Resources{};resources.device=device;}
        if(!resources.attempted&&!createResources(device.Get()))return false;
        if(!resources.ready||!createStudioResources(device.Get()))return false;
        SavedState saved;save(context,saved);if(!saved.renderTarget){restore(context,saved);return false;}
        ComPtr<ID3D11DepthStencilView> depth;
        if(!bindHousingDepth(context,device.Get(),saved,projection[14]>0,depth,&eye)){restore(context,saved);return false;}
        const auto draw=[&](RetailGpuAsset& asset,const std::array<float,16>& world){
            return drawOpeningAsset(context,asset,saved.renderTarget.Get(),depth.Get(),world,view,projection);};
        if(frame.keyboardOnly){
            if(frame.hoverKey>=0&&nativeTextKeyEnabled(static_cast<size_t>(frame.hoverKey)))
                draw(resources.studioFocus,worlds.keys[static_cast<size_t>(frame.hoverKey)]);
            for(size_t key=0;key<44;++key)if(nativeTextKeyEnabled(key))draw(resources.studioKeys[key],worlds.keys[key]);
            restore(context,saved);return true;
        }
        const auto studioTime=GetTickCount64();
        const auto lit=[&](const RetailGpuAsset& asset,const std::array<float,16>& world){
            return drawOpeningAsset(context,asset,saved.renderTarget.Get(),depth.Get(),world,view,projection,true);
        };
        const auto nearProp=[&](CabinPropKind kind,uint32_t id=0){
            const CabinPropId target{kind,id};
            return frame.nearby[0]==target||frame.nearby[1]==target;
        };
        if(worlds.showCamera){
            draw(resources.studioCamera,worlds.camera);
            for(const auto& shutter:worlds.shutters)draw(resources.studioShutter,shutter);
            if(nearProp(CabinPropKind::camera))lit(resources.cameraTouch,worlds.camera);
            if(frame.review){
                const bool ready=frame.selectedPhoto&&resources.studioGalleryPhoto.update(
                    frame.selectedPhoto,0,studioTime,[&](const StudioPhotoPixels* pixels){
                        if(!pixels)pixels=&unavailableStudioPhoto();
                        D3D11_TEXTURE2D_DESC desc{};desc.Width=pixels->width;desc.Height=pixels->height;
                        desc.MipLevels=desc.ArraySize=1;desc.SampleDesc.Count=1;desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
                        desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
                        const D3D11_SUBRESOURCE_DATA initial{pixels->bgra.data(),pixels->width*4,0};
                        ComPtr<ID3D11Texture2D> texture;
                        return SUCCEEDED(device->CreateTexture2D(&desc,&initial,&texture))
                            &&SUCCEEDED(device->CreateShaderResourceView(texture.Get(),nullptr,
                                resources.studioGallery.diffuse.ReleaseAndGetAddressOf()));
                    });
                if(ready)lit(resources.studioGallery,worlds.finder);
                else lit(resources.studioViewfinder,worlds.finder);
            }else{
                auto* finder=studioViewfinderSource(cameraScene,resources.sceneCopy.Get(),
                    resources.scene.Get(),resources.studioViewfinder.diffuse.Get());
                if(finder)drawOpeningAsset(context,resources.studioViewfinder,saved.renderTarget.Get(),depth.Get(),
                    worlds.finder,view,projection,true,finder);
            }
            for(size_t i=0;i<6;++i){
                const bool enabled=studioControlEnabled(frame,static_cast<StudioControl>(i));
                draw(resources.studioKeycap,worlds.controls[i]);
                auto& face=!enabled?resources.studioDisabledFaces[i]
                    :frame.confirmPhoto&&i==3?resources.studioConfirmControl
                    :frame.confirmPhoto&&i==4?resources.studioCancelControl
                    :i==5&&frame.freezeRequested?resources.studioResume:resources.studioButtonFaces[i];
                lit(face,worlds.controls[i]);
                if(enabled&&frame.hoverControl==static_cast<int>(i))lit(resources.studioButtonHover,worlds.controls[i]);
            }
            const auto lines=cameraReadout(frame);
            const auto status=lines[0]+"|"+lines[1]+"|"+lines[2];
            if(status!=resources.studioStatusText||!resources.studioCameraStatus.ready){
                RetailGpuAsset label;
                if(studioQuad(device.Get(),label,studioStatusHalf,readoutPixels(lines),320,416,0)){
                    resources.studioCameraStatus=std::move(label);resources.studioStatusText=status;
                }
            }
            if(resources.studioCameraStatus.ready)lit(resources.studioCameraStatus,worlds.cameraStatus);
        }
        if(frame.cabin){
            draw(resources.studioNotes,worlds.notes);
            draw(resources.studioMarker,worlds.marker);
            if(nearProp(CabinPropKind::notes))lit(resources.notesTouch,worlds.padFace);
            if(nearProp(CabinPropKind::marker)||frame.writingOn)lit(resources.markerTouch,worlds.marker);
        }
        for(auto it=resources.studioPapers.begin();it!=resources.studioPapers.end();){
            if(std::none_of(frame.papers.begin(),frame.papers.end(),[&](const auto& p){return p.id==it->first;}))
                it=resources.studioPapers.erase(it);else ++it;
        }
        for(size_t index=0;index<frame.papers.size()&&index<worlds.papers.size();++index){
            const auto& paper=frame.papers[index];const auto& world=worlds.papers[index];
            if(!frame.cabin&&!paper.field)continue;
            draw(paper.photo?resources.studioPhotoBack:resources.studioStickyBack,world);
            auto& gpu=resources.studioPapers[paper.id];
            const bool ready=gpu.surface.update(paper.photo,paper.ink->revision,studioTime,
                [&](const StudioPhotoPixels* image){
                    RetailGpuAsset face;
                    const UINT size=paper.photo?1024:512;
                    const auto pixels=studioPaperPixels(paper,size,image);
                    if(!studioQuad(device.Get(),face,studioPaperHalf(paper.photo!=0),pixels,size,size,.001f))
                        return false;
                    gpu.face=std::move(face);
                    return true;
                });
            if(ready)draw(gpu.face,world);
            const auto kind=paper.photo?1:0;
            if(nearProp(CabinPropKind::paper,paper.id))lit(resources.paperTouch[kind],world);
            if(paper.hand>=0&&paper.hand<2&&frame.pinTarget[paper.hand])
                lit(resources.pinPreview[kind],worlds.placement[paper.hand]);
        }
        if(frame.editor>=0){
            draw(resources.studioKeyboard,worlds.keyboard);
            const auto sheet=std::find_if(frame.papers.begin(),frame.papers.end(),
                [&](const auto& p){return p.id==static_cast<uint32_t>(frame.editor);});
            std::string caption=sheet!=frame.papers.end()&&sheet->ink?sheet->ink->text:"";
            if(caption.size()>26)caption="..."+caption.substr(caption.size()-23);
            if(caption.empty())caption="TYPE A CAPTION";
            if(caption!=resources.studioCaptionText||!resources.studioCaption.ready){
                RetailGpuAsset label;
                if(studioQuad(device.Get(),label,{.242f,.026f,0},
                    studioTextPixels(caption,1024,112,0xff152625,RGB(208,241,220)),1024,112)){
                    resources.studioCaption=std::move(label);resources.studioCaptionText=caption;
                }
            }
            if(resources.studioCaptionText==caption)lit(resources.studioCaption,worlds.caption);
            if(frame.confirmPaper){
                lit(resources.studioPaperConfirmation,worlds.paperConfirmation);
                lit(resources.studioCancel,worlds.keys[33]);lit(resources.studioDelete,worlds.keys[43]);
            }else for(size_t key=0;key<44;++key)lit(resources.studioKeys[key],worlds.keys[key]);
            if(frame.hoverKey>=0)lit(frame.confirmPaper?resources.studioChoiceHover:resources.studioKeyHover,
                worlds.keys[static_cast<size_t>(frame.hoverKey)]);
        }
        restore(context,saved);return true;
    }catch(...){return false;}
}
bool drawIdroidGuidance(ID3D11DeviceContext* context,const std::array<float,16>& world,
    const std::array<float,16>& view,const std::array<float,16>& projection,
    float width,float aspect,ID3D11Texture2D* source,const EyeFrame& eye) noexcept {
    if(!context||!source||!std::isfinite(width)||width<.1f||width>.6f
       ||!std::isfinite(aspect)||aspect<.5f||aspect>3.f)return false;
    try{
        std::lock_guard lock(rendererMutex);ComPtr<ID3D11Device> device;context->GetDevice(&device);
        if(!device)return false;
        if(resources.device.Get()!=device.Get()){resources=Resources{};resources.device=device;}
        if(!resources.attempted&&!createResources(device.Get()))return false;
        if(!resources.ready)return false;
        if(!resources.idroidGuidance.ready||resources.idroidGuidanceWidth!=width||resources.idroidGuidanceAspect!=aspect){
            RetailGpuAsset surface,rim;
            if(!rocketOval(device.Get(),surface,rim,width,aspect))return false;
            resources.idroidGuidance=std::move(surface);
            resources.rocketGuidanceRim=std::move(rim);
            resources.idroidGuidanceWidth=width;resources.idroidGuidanceAspect=aspect;
        }
        // Never keep a preceding flight/frame's SRV after a missing capture.
        resources.idroidGuidance.diffuse.Reset();
        if(FAILED(device->CreateShaderResourceView(source,nullptr,&resources.idroidGuidance.diffuse)))return false;
        SavedState saved;save(context,saved);
        ComPtr<ID3D11DepthStencilView> depth;
        const bool ready=saved.renderTarget&&bindHousingDepth(context,device.Get(),saved,projection[14]>0,depth,&eye);
        const bool drawn=ready&&drawOpeningAsset(context,resources.rocketGuidanceRim,saved.renderTarget.Get(),depth.Get(),world,view,projection)
            &&drawOpeningAsset(context,resources.idroidGuidance,saved.renderTarget.Get(),depth.Get(),world,view,projection,true);
        restore(context,saved);return drawn;
    }catch(...){return false;}
}
void stopPhysicalOpticRenderer() noexcept{setOpticNativeMaterialDrawCallback(nullptr);
    std::lock_guard lock(rendererMutex);resources=Resources{};}
}
