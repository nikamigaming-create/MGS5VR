#pragma once
#include "core.hpp"

namespace mgs5vr {
enum class KitPage : uint8_t { hidden,tab,settings };
enum class KitKey : uint8_t { none,open,close,holsters,reload,chamber,throwing };
struct KitSettings {
    bool holsters{};
    int reload{};
    bool throwing{},picker{};
    bool operator==(const KitSettings&) const = default;
};
struct WristKitFrame {
    KitPage page{};
    KitKey focus{};
    KitSettings settings{};
    bool pressed{},pending{},saveFailed{};
    bool operator==(const WristKitFrame&) const = default;
};
// All dimensions and hit regions are shared with the actual stereo quad.
// The input uses completed hand geometry in OpenXR LOCAL, in metres.
struct KitRectangle {int left,top,right,bottom;};
inline constexpr int kitWidth=1200,kitHeight=800;
KitRectangle kitButton(KitKey key);
Panel kitPanel(KitPage page,Pose wrist,Pose head);
struct KitInput {
    bool available{};
    uint64_t owner{},epoch{},time{};
    Pose wrist,head;
    std::array<Pose,2> eyes;
    Vec3 tip;
    KitSettings settings;
    bool pending{};
};
struct KitInteraction {
    WristKitFrame frame{};
    KitKey change{};
    int value{};
    bool pulse{};
    float pointing{};
};
class WristKit {
public:
    KitInteraction update(const KitInput& input);
    KitInteraction betweenSamples(uint64_t now,KitSettings settings,bool pending);
    void saveFailed(uint64_t now){errorUntil_=now+2300;}
    void interruptTouch();
    void close();
private:
    KitPage page_{};
    KitKey target_{};
    uint64_t owner_{},epoch_{},time_{},raisedAt_{},approachAt_{},errorUntil_{};
    int preferred_{1};
    float pointing_{};
    bool retracted_{},pressed_{};
};
}
