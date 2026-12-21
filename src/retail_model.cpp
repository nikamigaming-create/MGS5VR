#include "retail_model.hpp"
#include "mgs5vr/optic_native_lighting_probe.hpp"
#include <windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <type_traits>

namespace mgs5vr::retail {
namespace {
struct Section0Info { uint16_t type{}, count{}; uint32_t offset{}; };
struct Section1Info { uint32_t type{}, offset{}, length{}; };
struct MeshFormat { uint8_t bufferOffset{}, vertexFormatCount{}, length{}, type{}; uint32_t offset{}; };
struct VertexFormat { uint8_t type{}, dataType{}; uint16_t offset{}; };

template<class T>
bool readAt(const std::vector<uint8_t>& bytes,size_t offset,T& value){
    static_assert(std::is_trivially_copyable_v<T>);
    if(offset>bytes.size()||sizeof(T)>bytes.size()-offset)return false;
    std::memcpy(&value,bytes.data()+offset,sizeof(T));
    return true;
}

constexpr float halfToFloat(uint16_t value){
    const uint32_t sign=(static_cast<uint32_t>(value&0x8000u))<<16;
    const uint32_t exponent=(value>>10)&0x1fu;
    uint32_t mantissa=value&0x3ffu;
    uint32_t bits{};
    if(exponent==0){
        if(mantissa==0)bits=sign;
        else{
            int shift=0;
            while((mantissa&0x400u)==0){mantissa<<=1;++shift;}
            mantissa&=0x3ffu;
            bits=sign|static_cast<uint32_t>(127-14-shift)<<23|(mantissa<<13);
        }
    }else if(exponent==0x1fu)bits=sign|0x7f800000u|(mantissa<<13);
    else bits=sign|((exponent+112u)<<23)|(mantissa<<13);
    return std::bit_cast<float>(bits);
}

static_assert(halfToFloat(0x0001)==0x1p-24f && halfToFloat(0x8001)==-0x1p-24f);
static_assert(halfToFloat(0x03ff)==1023*0x1p-24f && halfToFloat(0x0400)==0x1p-14f);

bool finiteVertex(const Vertex& vertex){
    for(float value:vertex.position)if(!std::isfinite(value))return false;
    for(float value:vertex.normal)if(!std::isfinite(value))return false;
    for(float value:vertex.uv)if(!std::isfinite(value))return false;
    for(float value:vertex.tangent)if(!std::isfinite(value))return false;
    return true;
}
}

std::string ownedAssetDigest(const std::vector<uint8_t>& bytes){
    struct Provider {BCRYPT_ALG_HANDLE value{};~Provider(){if(value)BCryptCloseAlgorithmProvider(value,0);}} provider;
    struct Hash {BCRYPT_HASH_HANDLE value{};~Hash(){if(value)BCryptDestroyHash(value);}} hash;
    if(bytes.empty()||bytes.size()>std::numeric_limits<ULONG>::max()
        ||BCryptOpenAlgorithmProvider(&provider.value,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0
        ||BCryptCreateHash(provider.value,&hash.value,nullptr,0,nullptr,0,0)<0
        ||BCryptHashData(hash.value,const_cast<PUCHAR>(bytes.data()),static_cast<ULONG>(bytes.size()),0)<0)return {};
    std::array<UCHAR,32> result{};
    if(BCryptFinishHash(hash.value,result.data(),static_cast<ULONG>(result.size()),0)<0)return {};
    std::ostringstream text;text<<std::hex<<std::setfill('0');
    for(const auto value:result)text<<std::setw(2)<<static_cast<unsigned>(value);
    return text.str();
}

std::optional<RetailModel> readRetailFmdl(const std::filesystem::path& path,std::string& failure,int selectedMesh,bool nativeAxes){
    if(path.empty()){failure="game module path unavailable";return {};}
    std::ifstream input(path,std::ios::binary|std::ios::ate);
    if(!input){failure="file not found: "+path.string();return {};}
    const auto size=input.tellg();
    if(size<=0||size>static_cast<std::streamoff>(64*1024*1024)){
        failure="invalid file size: "+path.string();return {};
    }
    std::vector<uint8_t> bytes(static_cast<size_t>(size));
    input.seekg(0);
    if(!input.read(reinterpret_cast<char*>(bytes.data()),size)){
        failure="file read failed: "+path.string();return {};
    }

    uint32_t signature{},section0Offset{},section1Offset{},section0Count{},section1Count{};
    float version{};uint64_t sectionInfoOffset{};
    if(!readAt(bytes,0,signature)||!readAt(bytes,4,version)||!readAt(bytes,8,sectionInfoOffset)
       ||!readAt(bytes,0x20,section0Count)||!readAt(bytes,0x24,section1Count)
       ||!readAt(bytes,0x28,section0Offset)||!readAt(bytes,0x30,section1Offset)
       ||signature!=0x4c444d46u||!std::isfinite(version)||std::abs(version-2.04f)>.02f){
        failure="not a supported retail FMDL: "+path.string();return {};
    }
    if(section0Count>64||section1Count>16||sectionInfoOffset>bytes.size()
       ||section0Count>(bytes.size()-static_cast<size_t>(sectionInfoOffset))/8u
       ||section1Count>(bytes.size()-static_cast<size_t>(sectionInfoOffset)-section0Count*8u)/12u){
        failure="invalid FMDL section table: "+path.string();return {};
    }
    std::array<std::optional<Section0Info>,32> sections{};
    for(uint32_t i=0;i<section0Count;++i){
        Section0Info info{};
        if(!readAt(bytes,static_cast<size_t>(sectionInfoOffset)+i*8,info)){
            failure="truncated FMDL section table: "+path.string();return {};
        }
        if(info.type<sections.size())sections[info.type]=info;
    }
    std::optional<Section1Info> bufferSection,parameterSection;
    const auto section1Table=static_cast<size_t>(sectionInfoOffset)+section0Count*8u;
    for(uint32_t i=0;i<section1Count;++i){
        Section1Info info{};
        if(!readAt(bytes,section1Table+i*12,info)){
            failure="truncated FMDL section table: "+path.string();return {};
        }
        if(info.type==2)bufferSection=info;
        if(info.type==0)parameterSection=info;
    }
    const auto need=[&](uint16_t type)->std::optional<Section0Info>{
        if(type>=sections.size()||!sections[type])return {};
        return sections[type];
    };
    const auto meshInfo=need(3),meshFormatInfo=need(9),meshFormats=need(10),vertexFormats=need(11),bufferOffsets=need(14);
    if(!meshInfo||!meshFormatInfo||!meshFormats||!vertexFormats||!bufferOffsets||!bufferSection){
        failure="retail FMDL is missing mesh buffer sections: "+path.string();return {};
    }
    const auto sectionBase=[&](uint32_t base,uint32_t offset,size_t length)->bool{
        return base<=bytes.size()&&offset<=bytes.size()-base&&length<=bytes.size()-base-offset;
    };
    if(meshInfo->count==0||meshInfo->count>64
       ||!sectionBase(section0Offset,meshInfo->offset,static_cast<size_t>(meshInfo->count)*0x30u)
       ||!sectionBase(section0Offset,meshFormatInfo->offset,static_cast<size_t>(meshInfo->count)*8u)
       ||!sectionBase(section0Offset,meshFormats->offset,static_cast<size_t>(meshFormats->count)*8u)
       ||!sectionBase(section0Offset,vertexFormats->offset,static_cast<size_t>(vertexFormats->count)*4u)
       ||!sectionBase(section0Offset,bufferOffsets->offset,static_cast<size_t>(bufferOffsets->count)*16u)
       ||!sectionBase(section1Offset,bufferSection->offset,bufferSection->length)){
        failure="retail FMDL section bounds failed: "+path.string();return {};
    }
    std::vector<std::array<uint32_t,3>> buffers;
    for(uint16_t i=0;i<bufferOffsets->count;++i){
        uint32_t unknown{},length{},offset{};
        const auto at=static_cast<size_t>(section0Offset)+bufferOffsets->offset+i*16u;
        if(!readAt(bytes,at,unknown)||!readAt(bytes,at+4,length)||!readAt(bytes,at+8,offset)
           ||!sectionBase(section1Offset+bufferSection->offset,offset,length)){
            failure="retail FMDL buffer bounds failed: "+path.string();return {};
        }
        buffers.push_back({unknown,length,offset});
    }
    const auto bufferBase=static_cast<size_t>(section1Offset)+bufferSection->offset;
    RetailModel model;model.path=path;model.sha256=ownedAssetDigest(bytes);
    // The physical cassette uses the same local X as its two printed action
    // labels. On its A face the authored U increases toward +X. Reflecting
    // the shell here reverses the SONY/BHF print on both sides of the tape.
    const bool preserveCassetteX=model.sha256=="58512a084176bbbc4a2f496d7d36d70aa1f33f4b67455120bb2328bff7ee1a98";
    const float xSign=(preserveCassetteX||nativeAxes)?1.f:-1.f;
    for(uint16_t meshIndex=0;meshIndex<meshInfo->count;++meshIndex){
        if(selectedMesh>=0&&meshIndex!=selectedMesh)continue;
        const auto meshAt=static_cast<size_t>(section0Offset)+meshInfo->offset+meshIndex*0x30u;
        uint16_t vertexCount{};uint32_t firstFaceVertexIndex{},faceVertexCount{};
        if(!readAt(bytes,meshAt+0x0a,vertexCount)||!readAt(bytes,meshAt+0x10,firstFaceVertexIndex)
           ||!readAt(bytes,meshAt+0x14,faceVertexCount)||vertexCount==0||faceVertexCount==0||faceVertexCount%3!=0){
            failure="retail FMDL mesh counts invalid: "+path.string();return {};
        }
        uint8_t meshFormatCount{},vertexFormatCount{};uint16_t firstMeshFormat{},firstVertexFormat{};
        const auto formatAt=static_cast<size_t>(section0Offset)+meshFormatInfo->offset+meshIndex*8u;
        if(!readAt(bytes,formatAt,meshFormatCount)||!readAt(bytes,formatAt+1,vertexFormatCount)
           ||!readAt(bytes,formatAt+4,firstMeshFormat)||!readAt(bytes,formatAt+6,firstVertexFormat)
           ||meshFormatCount<2||firstMeshFormat>meshFormats->count-meshFormatCount
           ||firstVertexFormat>vertexFormats->count-vertexFormatCount){
            failure="retail FMDL vertex formats invalid: "+path.string();return {};
        }
        std::vector<MeshFormat> formats(meshFormatCount);std::vector<VertexFormat> attributes(vertexFormatCount);
        for(uint8_t i=0;i<meshFormatCount;++i){
            const auto at=static_cast<size_t>(section0Offset)+meshFormats->offset+(firstMeshFormat+i)*8u;
            if(!readAt(bytes,at,formats[i].bufferOffset)||!readAt(bytes,at+1,formats[i].vertexFormatCount)
               ||!readAt(bytes,at+2,formats[i].length)||!readAt(bytes,at+3,formats[i].type)
               ||!readAt(bytes,at+4,formats[i].offset)||formats[i].bufferOffset>=buffers.size()
               ||formats[i].offset>buffers[formats[i].bufferOffset][1]
               ||formats[i].length>buffers[formats[i].bufferOffset][1]-formats[i].offset){
                failure="retail FMDL mesh format bounds failed: "+path.string();return {};
            }
        }
        for(uint8_t i=0;i<vertexFormatCount;++i){
            const auto at=static_cast<size_t>(section0Offset)+vertexFormats->offset+(firstVertexFormat+i)*4u;
            if(!readAt(bytes,at,attributes[i].type)||!readAt(bytes,at+1,attributes[i].dataType)
               ||!readAt(bytes,at+2,attributes[i].offset)){
                failure="retail FMDL attribute format read failed: "+path.string();return {};
            }
        }
        const auto& positionFormat=formats[0];
        const auto& attributeFormat=formats[1];
        if(positionFormat.length<12||attributeFormat.length==0||positionFormat.bufferOffset>=buffers.size()
           ||attributeFormat.bufferOffset>=buffers.size()){
            failure="retail FMDL position/attribute streams invalid: "+path.string();return {};
        }
        const auto positionBase=bufferBase+buffers[positionFormat.bufferOffset][2]+positionFormat.offset;
        const auto attributeBase=bufferBase+buffers[attributeFormat.bufferOffset][2]+attributeFormat.offset;
        if(positionFormat.length>std::numeric_limits<size_t>::max()/vertexCount
           ||attributeFormat.length>std::numeric_limits<size_t>::max()/vertexCount
           ||positionBase>bytes.size()-static_cast<size_t>(positionFormat.length)*vertexCount
           ||attributeBase>bytes.size()-static_cast<size_t>(attributeFormat.length)*vertexCount){
            failure="retail FMDL vertex stream bounds failed: "+path.string();return {};
        }
        const auto firstVertex=static_cast<uint32_t>(model.vertices.size());
        if(model.vertices.size()>std::numeric_limits<uint16_t>::max()-vertexCount){
            failure="retail FMDL is too large for its index format: "+path.string();return {};
        }
        for(uint16_t vertexIndex=0;vertexIndex<vertexCount;++vertexIndex){
            Vertex vertex{};const auto positionAt=positionBase+static_cast<size_t>(vertexIndex)*positionFormat.length;
            bool tangentPresent=false;
            float x{},y{},z{};
            if(!readAt(bytes,positionAt,x)||!readAt(bytes,positionAt+4,y)||!readAt(bytes,positionAt+8,z)){
                failure="retail FMDL position read failed: "+path.string();return {};
            }
            vertex.position[0]=xSign*x;vertex.position[1]=y;vertex.position[2]=z;
            const auto attributeAt=attributeBase+static_cast<size_t>(vertexIndex)*attributeFormat.length;
            for(const auto& attribute:attributes){
                const auto at=attributeAt+attribute.offset;
                if(attribute.type==2){
                    uint16_t h0{},h1{},h2{};
                    if(static_cast<size_t>(attribute.offset)+6>attributeFormat.length||!readAt(bytes,at,h0)||!readAt(bytes,at+2,h1)||!readAt(bytes,at+4,h2)){
                        failure="retail FMDL normal read failed: "+path.string();return {};
                    }
                    vertex.normal[0]=xSign*halfToFloat(h0);vertex.normal[1]=halfToFloat(h1);vertex.normal[2]=halfToFloat(h2);
                }else if(attribute.type==14){
                    uint16_t h[4]{};
                    // Other existing model paths do not use this attribute.
                    // An unknown tangent encoding only disables native material
                    // eligibility; it does not replace their legacy loader.
                    if(attribute.dataType!=6)continue;
                    if(static_cast<size_t>(attribute.offset)+sizeof(h)>attributeFormat.length
                        ||!readAt(bytes,at,h)){
                        failure="retail FMDL tangent read failed: "+path.string();return {};
                    }
                    // X reflection reverses the tangent-frame determinant.
                    // Flip handedness so cross(N,T)*w remains the reflected
                    // authored binormal used by the native 4MT shader.
                    vertex.tangent[0]=xSign*halfToFloat(h[0]);vertex.tangent[1]=halfToFloat(h[1]);
                    vertex.tangent[2]=halfToFloat(h[2]);vertex.tangent[3]=xSign*halfToFloat(h[3]);
                    tangentPresent=true;
                    // Some FOX receiver seams have an undefined tangent direction.
                    // The diffuse-only attachment shader needs positions, normals
                    // and UVs. Never feed an invalid tangent to a normal map.
                    if(nativeAxes&&std::isnan(vertex.tangent[0])&&std::isnan(vertex.tangent[1])
                        &&std::isnan(vertex.tangent[2])&&std::abs(vertex.tangent[3])==1.f){
                        for(auto& component:vertex.tangent)component=0;
                        tangentPresent=false;
                    }
                }else if(attribute.type==8){
                    uint16_t h0{},h1{};
                    if(static_cast<size_t>(attribute.offset)+4>attributeFormat.length||!readAt(bytes,at,h0)||!readAt(bytes,at+2,h1)){
                        failure="retail FMDL UV read failed: "+path.string();return {};
                    }
            // FMDL and DDS already use D3D's texture origin. Blender's import
            // conversion flips V for its own UV convention; doing that here
            // maps the decals, lens and side panels onto unrelated faces.
            vertex.uv[0]=halfToFloat(h0);vertex.uv[1]=halfToFloat(h1);
                }
            }
            model.authoredTangents=model.authoredTangents&&tangentPresent;
            if(!finiteVertex(vertex)){failure="retail FMDL contains non-finite vertex data: "+path.string();return {};}
            for(int axis=0;axis<3;++axis){
                model.min[axis]=std::min(model.min[axis],vertex.position[axis]);
                model.max[axis]=std::max(model.max[axis],vertex.position[axis]);
            }
            model.vertices.push_back(vertex);
        }
        const auto indexBuffer=static_cast<uint16_t>(buffers.size()-1);
        const auto indexBase=bufferBase+buffers[indexBuffer][2];
        const auto indexAt=indexBase+static_cast<size_t>(firstFaceVertexIndex)*2u;
        if(indexAt>bytes.size()-static_cast<size_t>(faceVertexCount)*2u){
            failure="retail FMDL index stream bounds failed: "+path.string();return {};
        }
        for(uint32_t index=0;index<faceVertexCount;++index){
            uint16_t value{};
            if(!readAt(bytes,indexAt+static_cast<size_t>(index)*2u,value)||value>=vertexCount){
                failure="retail FMDL index value invalid: "+path.string();return {};
            }
            model.indices.push_back(static_cast<uint16_t>(firstVertex+value));
        }
        if(preserveCassetteX||nativeAxes){
            const size_t first=model.indices.size()-faceVertexCount;
            for(size_t i=first;i<model.indices.size();i+=3)std::swap(model.indices[i+1],model.indices[i+2]);
        }
    }
    if(model.vertices.empty()||model.indices.empty()||model.indices.size()%3!=0){
        failure="retail FMDL produced no drawable triangles: "+path.string();return {};
    }
    // Bind the native material only to the exact supported owned FMDL.
    // Read its typed hashes/references and vectors; no filename inference.
    if(model.sha256=="935739377e6e0b14eb7186e778e265e65c8e2f66d97b8909d74725800eb21011"
        &&model.authoredTangents&&parameterSection){
        const auto instances=need(4),textures=need(6),parameters=need(7),materials=need(8),paths=need(21),names=need(22);
        constexpr std::array<uint64_t,4> parameterNames{0xcab8e38487ffull,0x7bbd89662077ull,0xe715065f2f0eull,0xc9e199a419a6ull};
        bool valid=instances&&textures&&parameters&&materials&&paths&&names&&instances->count==1&&materials->count==1
            &&textures->count==4&&parameters->count==8&&paths->count==4;
        uint16_t materialIndex{},typeIndex{},firstTexture{},firstParameter{};uint8_t textureCount{},parameterCount{};
        const auto hashName=[&](uint16_t index,uint64_t expected){uint64_t actual{};
            return names&&index<names->count&&readAt(bytes,static_cast<size_t>(section0Offset)+names->offset+index*8u,actual)
                &&(actual&0xffffffffffffull)==expected;};
        if(valid){const auto at=static_cast<size_t>(section0Offset)+instances->offset;
            valid=readAt(bytes,at+4,materialIndex)&&materialIndex==0&&readAt(bytes,at+6,textureCount)&&textureCount==4
                &&readAt(bytes,at+7,parameterCount)&&parameterCount==4&&readAt(bytes,at+8,firstTexture)&&firstTexture==0
                &&readAt(bytes,at+10,firstParameter)&&firstParameter==4&&readAt(bytes,static_cast<size_t>(section0Offset)+materials->offset+2,typeIndex)
                &&hashName(typeIndex,0x7f9271882430ull);}
        for(size_t i=0;valid&&i<4;++i){
            uint16_t nameIndex{},referenceIndex{},textureTypeIndex{},typeBindingIndex{};
            mgs5vr::OpticBinocularTextureRecord textureRecord;
            const auto textureIndex=static_cast<size_t>(firstTexture)+i;
            valid=textureIndex<textures->count
                &&readAt(bytes,static_cast<size_t>(section0Offset)+textures->offset+textureIndex*4,nameIndex)
                &&readAt(bytes,static_cast<size_t>(section0Offset)+textures->offset+textureIndex*4+2,referenceIndex)
                &&nameIndex<names->count&&referenceIndex<paths->count
                &&readAt(bytes,static_cast<size_t>(section0Offset)+names->offset+nameIndex*8u,textureRecord.bindingName)
                &&readAt(bytes,static_cast<size_t>(section0Offset)+paths->offset+referenceIndex*8u,textureRecord.path)
                &&readAt(bytes,static_cast<size_t>(section0Offset)+parameters->offset+i*4,textureTypeIndex)
                &&readAt(bytes,static_cast<size_t>(section0Offset)+parameters->offset+i*4+2,typeBindingIndex)
                &&textureTypeIndex<names->count
                &&readAt(bytes,static_cast<size_t>(section0Offset)+names->offset+textureTypeIndex*8u,textureRecord.typeName);
            textureRecord.bindingName&=0xffffffffffffull;textureRecord.typeName&=0xffffffffffffull;
            textureRecord.typeBindingIndex=typeBindingIndex;textureRecord.pathIndex=referenceIndex;
            valid=valid&&mgs5vr::opticBinocularTextureRecordEligible(i,textureRecord);
            const auto parameterIndex=static_cast<size_t>(firstParameter)+i;
            std::array<float,4> vector{};
            valid=valid&&parameterIndex<parameters->count
                &&readAt(bytes,static_cast<size_t>(section0Offset)+parameters->offset+parameterIndex*4,nameIndex)
                &&readAt(bytes,static_cast<size_t>(section0Offset)+parameters->offset+parameterIndex*4+2,referenceIndex)
                &&hashName(nameIndex,parameterNames[i])&&referenceIndex<parameterSection->length/16u
                &&readAt(bytes,static_cast<size_t>(section1Offset)+parameterSection->offset+referenceIndex*16u,vector)
                &&std::all_of(vector.begin(),vector.end(),[](float value){return std::isfinite(value);});
            if(valid)model.nativeMaterialIndices[i]=mgs5vr::opticNativeMaterialIndex(vector[0]);
        }
        model.nativeBinocularMaterial=valid;
    }
    return model;
}

std::optional<RetailTexture> readRetailDds(const std::filesystem::path& path,std::string& failure){
    if(path.empty()){failure="texture path unavailable";return {};}
    std::ifstream input(path,std::ios::binary|std::ios::ate);
    if(!input){failure="file not found: "+path.string();return {};}
    const auto size=input.tellg();
    if(size<128||size>static_cast<std::streamoff>(128*1024*1024)){
        failure="invalid DDS file size: "+path.string();return {};
    }
    std::vector<uint8_t> bytes(static_cast<size_t>(size));
    input.seekg(0);
    if(!input.read(reinterpret_cast<char*>(bytes.data()),size)){
        failure="DDS file read failed: "+path.string();return {};
    }
    uint32_t magic{},headerSize{},height{},width{},mipCount{},pixelFormatSize{},pixelFormatFlags{},fourcc{};
    if(!readAt(bytes,0,magic)||!readAt(bytes,4,headerSize)||!readAt(bytes,12,height)||!readAt(bytes,16,width)
       ||!readAt(bytes,28,mipCount)||!readAt(bytes,76,pixelFormatSize)||!readAt(bytes,80,pixelFormatFlags)
       ||!readAt(bytes,84,fourcc)||magic!=0x20534444u||headerSize!=124||pixelFormatSize!=32||pixelFormatFlags!=4u
       ||!width||!height||mipCount==0||mipCount>16){
        failure="not a supported DDS texture: "+path.string();return {};
    }
    DXGI_FORMAT format=DXGI_FORMAT_UNKNOWN;uint32_t blockBytes{};
    if(fourcc==0x31545844u){format=DXGI_FORMAT_BC1_UNORM;blockBytes=8;}
    else if(fourcc==0x35545844u){format=DXGI_FORMAT_BC3_UNORM;blockBytes=16;}
    else {failure="retail binocular texture is not DXT1/DXT5: "+path.string();return {};}
    RetailTexture texture;texture.path=path;texture.sha256=ownedAssetDigest(bytes);
    texture.format=format;texture.width=width;texture.height=height;
    size_t dataAt=128;uint32_t levelWidth=width,levelHeight=height;
    for(uint32_t level=0;level<mipCount;++level){
        const auto blocksX=std::max<uint32_t>(1,(levelWidth+3)/4),blocksY=std::max<uint32_t>(1,(levelHeight+3)/4);
        const uint64_t levelBytes=static_cast<uint64_t>(blocksX)*blocksY*blockBytes;
        if(levelBytes>std::numeric_limits<size_t>::max()||dataAt>bytes.size()||levelBytes>bytes.size()-dataAt){
            failure="retail binocular DDS mip bounds failed: "+path.string();return {};
        }
        texture.mipData.emplace_back(bytes.begin()+static_cast<std::ptrdiff_t>(dataAt),
            bytes.begin()+static_cast<std::ptrdiff_t>(dataAt+static_cast<size_t>(levelBytes)));
        dataAt+=static_cast<size_t>(levelBytes);levelWidth=std::max<uint32_t>(1,levelWidth/2);levelHeight=std::max<uint32_t>(1,levelHeight/2);
    }
    if(dataAt!=bytes.size()){
        failure="retail binocular DDS has trailing or missing mip data: "+path.string();return {};
    }
    return texture;
}
}
