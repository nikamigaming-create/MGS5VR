#pragma once
#include "retail_model.hpp"
#include "mgs5vr/core.hpp"
#include "mgs5vr/manual_reload.hpp"

namespace mgs5vr::cabin_model {
// Fixed, indexed geometry in the existing prop shader's vertex format.
// U selects a colour texel, V controls the finish. Each rigid part is one draw.
struct Mesh {
    std::vector<retail::Vertex> vertices;
    std::vector<uint16_t> indices;
    std::vector<uint32_t> palette;
};
Mesh instantCamera();
Mesh shutter();
Mesh marker();
Mesh markerBands();
Mesh tapeCorners();
Mesh notepad();
Mesh keycap();
Mesh keyboard();
Mesh corners(Vec3 half,uint32_t color,float z=0.f);
Mesh carrierGuides(uint32_t color);
Mesh deckKey();
Mesh pistolHolster(float width=1.f,float depth=1.f,bool lightChannel=false);
PouchShape fitDock(const AmmoProfile& profile,float minZ,float maxZ);
Mesh reloadDock(PouchShape shape,bool dry=false);
}
