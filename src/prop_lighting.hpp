#pragma once
#include "mgs5vr/stereo.hpp"
#include <d3d11_1.h>
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace mgs5vr::prop_light {
// Use the native scene before any late objects or panels. A single GPU
// reduction supplies both eyes. No CPU readback or game exposure edits.
inline constexpr char meter[]=R"HLSL(
Texture2D<float4> scene : register(t0);
Texture2D<float4> previous : register(t1);
RWTexture2D<float4> result : register(u0);
cbuffer Frame : register(b0) {
    float4 rightAxis;
    float4 upAxis;
    float4 settings; // history weight, cabin, encoded source, unused
};
groupshared float4 radiance[256];
groupshared float4 moment[256];

[numthreads(16,16,1)]
void main(uint3 index : SV_GroupThreadID, uint id : SV_GroupIndex){
    uint w,h;
    scene.GetDimensions(w,h);
    float4 sum=0, gradient=0;
    // Stay inside the eye. Ignore the extrema of the overscan and make
    // single-pixel glints, sun and muzzle flashes poor exposure meters.
    [unroll] for(int i=0;i<4;++i){
        float2 uv=(float2(index.xy)*2+float2(i&1,i>>1)+.5)/32;
        float2 disk=2*uv-1;
        float weight=saturate((1.13-dot(disk,disk))*4);
        float3 rgb=saturate(scene.Load(int3(uint2((uv*.90+.05)*float2(w,h)),0)).rgb);
        if(settings.z>.5)rgb=lerp(rgb/12.92,pow((rgb+.055)/1.055,2.4),step(.04045,rgb));
        float y=dot(rgb,float3(.2126,.7152,.0722));
        float l=min(y,.36);
        float3 light=rgb*l/max(.0001,y);
        sum+=weight*float4(light,1);
        gradient+=weight*float4(disk.x*l,-disk.y*l,log2(.002+l),sqrt(l));
    }
    radiance[id]=sum;moment[id]=gradient;
    GroupMemoryBarrierWithGroupSync();
    [unroll] for(uint stepSize=128;stepSize;stepSize>>=1){
        if(id<stepSize){
            radiance[id]+=radiance[id+stepSize];
            moment[id]+=moment[id+stepSize];
        }
        GroupMemoryBarrierWithGroupSync();
    }
    if(id!=0)return;
    float3 rgb=radiance[0].rgb/radiance[0].a;
    float4 m=moment[0]/radiance[0].a;
    float mean=dot(rgb,float3(.2126,.7152,.0722));
    float geometric=max(0,exp2(m.z)-.002);
    float y=lerp(geometric,mean,.78);
    float day=smoothstep(.012,.080,y);
    // The BSM is already decoded to linear values. Scale the diffuse
    // response in that space, with a separate bounce floor inside the ACC.
    float gain=clamp(y*11.0,.115,1.48);
    float3 tint=lerp(float3(.92,.98,1.13),1,day)*lerp(1,clamp(rgb/max(mean,.001),.47,1.65),.47);
    float3 key=float3(-.42,.84,-.37);
    float3 bias=rightAxis.xyz*m.x+upAxis.xyz*m.y;
    key+=clamp(bias/max(mean,.005),-.38,.38)*float3(1.12,.28,1.12);
    float ambient=.19+.05*day;
    float diffuse=.26+.61*day;
    if(settings.y>.5){
        gain=clamp(.40+4*y,.43,1.16);
        tint=lerp(float3(1.09,1,.89),tint,.53);
        ambient=.43;diffuse=.56;
    }
    float4 a=float4(tint*gain,ambient);
    float4 b=float4(normalize(key),diffuse);
    if(settings.x>0){
        a=lerp(a,previous.Load(int3(0,0,0)),settings.x);
        b=lerp(b,previous.Load(int3(1,0,0)),settings.x);
        b.xyz=normalize(b.xyz);
    }
    result[uint2(0,0)]=a;
    result[uint2(1,0)]=b;
}
)HLSL";

struct Meter {
    template<class T>using Ptr=Microsoft::WRL::ComPtr<T>;
    struct Frame {float right[4],up[4],settings[4];};
    Ptr<ID3D11ComputeShader> shader;
    Ptr<ID3D11Buffer> parameters;
    struct Sample {
        Ptr<ID3D11ShaderResourceView> view;
        Ptr<ID3D11UnorderedAccessView> target;
    };
    std::array<Sample,2> samples;
    uint64_t activation{},sequence{},time{};
    unsigned active{};
    bool cabin{},attempted{},ready{};

    bool initialize(ID3D11Device* device,const void* code,SIZE_T size){
        if(!device||!code||!size)return false;
        if(FAILED(device->CreateComputeShader(code,size,nullptr,&shader)))return false;
        D3D11_BUFFER_DESC buffer{};buffer.ByteWidth=sizeof(Frame);
        buffer.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        if(FAILED(device->CreateBuffer(&buffer,nullptr,&parameters)))return false;
        D3D11_TEXTURE2D_DESC desc{};desc.Width=2;desc.Height=desc.MipLevels=desc.ArraySize=1;
        desc.Format=DXGI_FORMAT_R32G32B32A32_FLOAT;desc.SampleDesc.Count=1;
        desc.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_UNORDERED_ACCESS;
        for(auto& s:samples){
            Ptr<ID3D11Texture2D> image;
            if(FAILED(device->CreateTexture2D(&desc,nullptr,&image))
               ||FAILED(device->CreateShaderResourceView(image.Get(),nullptr,&s.view))
               ||FAILED(device->CreateUnorderedAccessView(image.Get(),nullptr,&s.target)))return false;
        }
        return ready=true;
    }
    bool matches(const EyeFrame& eye) const {
        return ready&&sequence&&activation==eye.activation&&sequence==eye.sourceSequence&&time==eye.sampleTime;
    }
    bool update(ID3D11DeviceContext* context,ID3D11ShaderResourceView* scene,const EyeFrame& eye,
                const std::array<float,16>& view,bool indoors,bool encoded){
        if(!ready||!context||!scene||!eye.projected||!eye.sourceSequence||eye.eye>1)return false;
        if(matches(eye))return true;
        for(float v:view)if(!std::isfinite(v))return false;
        const bool history=sequence&&activation==eye.activation&&indoors==cabin&&eye.sourceSequence>sequence
            &&eye.sampleTime>=time&&eye.sampleTime-time<=250;
        const float weight=history?std::exp(-float(std::max<uint64_t>(1,eye.sampleTime-time))*.009f):0.f;
        const Frame frame{{view[0],view[4],view[8],0},{view[1],view[5],view[9],0},{weight,float(indoors),float(encoded),0}};
        Ptr<ID3D11ComputeShader> oldShader;
        UINT classes=0;
        context->CSGetShader(&oldShader,nullptr,&classes);
        if(classes)return false;
        Ptr<ID3D11Buffer> oldBuffer;
        Ptr<ID3D11DeviceContext1> context1;
        UINT first=0,count=4096;
        if(SUCCEEDED(context->QueryInterface(IID_PPV_ARGS(&context1))))
            context1->CSGetConstantBuffers1(0,1,&oldBuffer,&first,&count);
        else context->CSGetConstantBuffers(0,1,&oldBuffer);
        Ptr<ID3D11UnorderedAccessView> oldOutput;
        context->CSGetUnorderedAccessViews(0,1,&oldOutput);
        ID3D11ShaderResourceView* oldMaps[2]{};
        context->CSGetShaderResources(0,2,oldMaps);
        const unsigned next=1-active;
        ID3D11ShaderResourceView* maps[]{scene,history?samples[active].view.Get():nullptr};
        context->UpdateSubresource(parameters.Get(),0,nullptr,&frame,0,0);
        context->CSSetShader(shader.Get(),nullptr,0);
        context->CSSetConstantBuffers(0,1,parameters.GetAddressOf());
        context->CSSetShaderResources(0,2,maps);
        context->CSSetUnorderedAccessViews(0,1,samples[next].target.GetAddressOf(),nullptr);
        context->Dispatch(1,1,1);
        context->CSSetUnorderedAccessViews(0,1,oldOutput.GetAddressOf(),nullptr);
        context->CSSetShaderResources(0,2,oldMaps);
        for(auto* original:oldMaps)if(original)original->Release();
        if(context1)context1->CSSetConstantBuffers1(0,1,oldBuffer.GetAddressOf(),&first,&count);
        else context->CSSetConstantBuffers(0,1,oldBuffer.GetAddressOf());
        context->CSSetShader(oldShader.Get(),nullptr,0);
        active=next;sequence=eye.sourceSequence;activation=eye.activation;time=eye.sampleTime;cabin=indoors;
        return true;
    }
};
}
