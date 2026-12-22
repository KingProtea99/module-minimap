// A small world beside its minimap.
#include "minimap/view/Minimap.h"

#include "mealkit/editor/ModuleDemo.h"

#include <cmath>

namespace {

using mealkit::f32;
using mealkit::Vec2;

struct Thing {
    Vec2 at; // x and z
    ImU32 color;
    const char* name;
};
constexpr Thing kThings[] = {{{-30, 20}, IM_COL32(214, 92, 76, 255), "camp"},   {{25, 30}, IM_COL32(214, 92, 76, 255), "camp"}, {{45, -10}, IM_COL32(224, 176, 64, 255), "shop"},
                             {{-10, -28}, IM_COL32(110, 200, 120, 255), "ally"}, {{8, 9}, IM_COL32(110, 200, 120, 255), "ally"}, {{-52, -20}, IM_COL32(224, 176, 64, 255), "gate"}};
constexpr f32 kHalfWide = 60.0f, kHalfDeep = 40.0f; // the world, seen from above

} // namespace

MEALKIT_MODULE_DEMO(minimap_demo, "minimap", "Walk around a world and compare it with its minimap") {
    static mealkit::editor::ModuleDemo demo(60.0f);
    static minimap::Setup setup;
    static Vec2 player, aim;
    static f32 heading = 0.0f, time = 0.0f;
    static bool follow = false;

    const mealkit::u32 steps = demo.begin(window, "Turns places in the world into places on a small map: how far it shows, whether it turns with the player, and what happens to things "
                                                  "out of range.");
    if (demo.restarted()) setup = {}, setup.range = 30.0f, player = {}, aim = {}, heading = 0.0f, time = 0.0f, follow = false;
    for (mealkit::u32 i = 0; i < steps; ++i) {
        (void)demo.nextTick();
        time += 1.0f / 60.0f;
        if (!follow) aim = {std::sin(time * 0.35f) * 42.0f, std::cos(time * 0.5f) * 26.0f}; // walks by itself until the mouse leads
        const Vec2 to{aim.x - player.x, aim.y - player.y};
        const f32 far = std::sqrt(to.x * to.x + to.y * to.y);
        if (far < 0.5f) continue;
        const f32 walk = std::min(22.0f / 60.0f, far);
        player = {player.x + to.x / far * walk, player.y + to.y / far * walk};
        const f32 turn = std::remainder(std::atan2(to.x, to.y) - heading, 2.0f * minimap::kPi);
        heading += turn * 0.12f;
    }

    demo.beginMain();
    demo.section("The world, north is up");
    const f32 px = ImGui::GetContentRegionAvail().x / (kHalfWide * 2.0f);
    const auto c = demo.canvas("##world", 0.0f, kHalfDeep * 2.0f * px);
    follow = c.hovered;
    if (c.hovered) aim = {c.mouse.x / px - kHalfWide, kHalfDeep - c.mouse.y / px};
    const auto at = [&](Vec2 p) { return c((p.x + kHalfWide) * px, (kHalfDeep - p.y) * px); };
    const ImU32 text = ImGui::GetColorU32(ImGuiCol_Text), dim = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const auto arrow = [&](ImDrawList* draw, ImVec2 p, f32 angle, f32 size) { // angle from up, clockwise
        const auto point = [&](f32 a, f32 r) { return ImVec2(p.x + std::sin(angle + a) * r, p.y - std::cos(angle + a) * r); };
        draw->AddTriangleFilled(point(0.0f, size), point(2.5f, size), point(-2.5f, size), text);
    };
    const f32 reach = setup.range * px;
    if (setup.circle) c.draw->AddCircle(at(player), reach, dim);
    else if (!setup.rotate) c.draw->AddRect(ImVec2(at(player).x - reach, at(player).y - reach), ImVec2(at(player).x + reach, at(player).y + reach), dim);
    for (const Thing& t : kThings) {
        c.draw->AddCircleFilled(at(t.at), 6.0f, t.color);
        c.draw->AddText(ImVec2(at(t.at).x + 9.0f, at(t.at).y - ImGui::GetTextLineHeight() * 0.5f), dim, t.name);
    }
    arrow(c.draw, at(player), heading, 10.0f);
    demo.endCanvas(c);
    demo.endMain();

    demo.beginSide();
    demo.section("The minimap");
    const f32 half = setup.mapSize * 0.5f;
    const ImVec2 corner = ImGui::GetCursorScreenPos(), middle(corner.x + half, corner.y + half);
    ImGui::Dummy(ImVec2(setup.mapSize, setup.mapSize));
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImU32 ground = ImGui::GetColorU32(ImGuiCol_FrameBg);
    if (setup.circle) draw->AddCircleFilled(middle, half, ground), draw->AddCircle(middle, half, dim);
    else draw->AddRectFilled(corner, ImVec2(corner.x + setup.mapSize, corner.y + setup.mapSize), ground), draw->AddRect(corner, ImVec2(corner.x + setup.mapSize, corner.y + setup.mapSize), dim);
    int shown = 0, edge = 0;
    for (const Thing& t : kThings) {
        minimap::Mark mark;
        if (!minimap::place(setup, player, heading, t.at, mark)) continue;
        ++shown, edge += mark.atEdge ? 1 : 0;
        const ImU32 color = (t.color & ~IM_COL32_A_MASK) | (static_cast<ImU32>(mark.opacity * 255.0f) << IM_COL32_A_SHIFT);
        draw->AddCircleFilled(ImVec2(middle.x + mark.offsetX, middle.y + mark.offsetY), mark.atEdge ? 4.0f : 5.0f, color);
    }
    const Vec2 north = minimap::northOffset(setup, heading, half - 10.0f);
    const ImVec2 n = ImGui::CalcTextSize("N");
    draw->AddText(ImVec2(middle.x + north.x - n.x * 0.5f, middle.y + north.y - n.y * 0.5f), text, "N");
    arrow(draw, middle, setup.rotate ? 0.0f : heading, 8.0f);
    ImGui::TextDisabled("%d markers, %d of them at the edge", shown, edge);
    demo.section("Settings");
    ImGui::PushItemWidth(-FLT_MIN);
    ImGui::SliderFloat("##range", &setup.range, 10.0f, 80.0f, "shows %.0f m around");
    ImGui::SliderFloat("##margin", &setup.margin, 0.0f, 40.0f, "edge marks %.0f from the rim");
    ImGui::PopItemWidth();
    mkkit::checkbox("Turns with the player", &setup.rotate);
    mkkit::checkbox("Round", &setup.circle);
    mkkit::checkbox("Things out of range stick to the edge", &setup.edgeMarks);
    demo.endSide();

    demo.lookFor({{"Move the mouse over the world", "The player follows it; the map keeps them in the middle."},
                  {"Turn on \"Turns with the player\"", "Up is where they face, and the N walks around the rim."},
                  {"Turn the edge marks off", "Far things vanish instead of pointing the way."}});
    demo.code("MEALKIT_LIST(minimap::Mark, marks, 32, \"Map markers\");            // in your HUD view model\n"
              "\n"
              "vm.marksCount = 0;                                               // view, every frame\n"
              "for (const Pawn& p : state.pawns)\n"
              "    if (minimap::place(setup, {me.x, me.z}, me.heading, {p.position.x, p.position.z}, vm.marks[vm.marksCount])) ++vm.marksCount;\n"
              "// modules/minimap/ui/minimap.ui draws the list");
}
