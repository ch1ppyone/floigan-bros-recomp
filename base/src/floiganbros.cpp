#include "camera_collision.h"
#include "geometry_smoothing.h"
#include "materials.h"
#include "wordmark.h"
#include "save_picker.h"
#include "release_page.h"
#include "monthly_dlc.h"
#include "dream/runtime/system.h"
#include "prompts.h"
#include "dreamcomp/hook.h"
#include "dreamcomp/port.h"
#include "dreamcomp/settings.h"
#include "dream/runtime/host_ext.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace {

using floigan::button_side;
using floigan::Prompts;
constexpr std::uint32_t titleFence = 0xd00dc488u;

void place_edge_hud(dream::render::Frame& frame, float offset) {
    bool left = false, right = false;
    for (const auto& list : frame.lists) {
        for (const auto& strip : list) {
            const int side = button_side(strip, frame.vertices[strip.first]);
            left |= side < 0;
            right |= side > 0;
        }
    }
    if (!left && !right)
        return;

    for (const auto& list : frame.lists) {
        for (const auto& strip : list) {
            auto* vertices = frame.vertices.data() + strip.first;
            const auto& v = vertices[0];
            int side = button_side(strip, v);
            if (strip.tcw == 0x100edb5cu && strip.count == 4 && v.z >= 9.f &&
                v.z <= 10.f && v.y >= 0.f && v.y < 180.f) {
                if (right && v.x >= 400.f)
                    side = 1;
                if (left && v.x <= 240.f)
                    side = -1;
            }
            if (side)
                for (std::uint32_t i = 0; i < strip.count; ++i)
                    vertices[i].x += side > 0 ? offset : -offset;
        }
    }
}

struct Camera {
    floigan::collision::World world;
    bool enabled = false;
    float yaw = 0, pitch = 0;
    std::optional<float> follow_yaw;
    unsigned gameplay = 0;
    std::uint32_t eye = 0, aim = 0;
    std::array<float, 3> saved_target{};
    std::array<float, 3> saved{};

    void tick() {
        auto& input = dream::host::host_controls();
        if (!enabled) {
            input.movement_yaw = 0;
            return;
        }
        if (gameplay)
            --gameplay;
        if (!gameplay || input.center_camera) {
            world.reset();
            yaw = pitch = 0;
        } else {
            // Fixed Dreamcast vblank rate, independent of host interpolation.
            yaw = std::remainder(yaw + input.look_x * 0.045f, 6.2831853f);
            pitch = std::clamp(pitch + input.look_y * 0.025f, -0.5f, 0.85f);
        }
        if (yaw == 0) follow_yaw.reset();
        input.movement_yaw = yaw;
    }
} camera;

Prompts prompts = Prompts::Dreamcast;
bool hdHud = false;
bool enhanced = false, graphicsHeld = false;
dream::render::SceneEffects effects;
unsigned sceneTicks = 0;
bool globalSmoothing = false;
bool recompiledLogo = false;
floigan::SavePicker savePicker;
floigan::MonthlyDLC monthly;
bool unlockMonths = false;
unsigned pendingMonth = 0;
bool smoothingKeyHeld = false;

void customize(dream::render::Frame& frame);

const dreamcomp::PortInfo kInfo = [] {
    dreamcomp::PortInfo p;
    p.id = "floiganbros";
    p.title = "Floigan Bros. Episode 1 \xE2\x80\x94 Recompiled";
    p.on_start = [](dream::System&, dreamcomp::Settings& settings) {
        camera.enabled = settings.get_bool("orbit_camera", false);
        monthly = {};
        unlockMonths = settings.get_bool("monthly_dlc", false);
        savePicker = {settings.get_bool("auto_select_save", false)};
        hdHud = settings.get_bool("hd_hud", false);
        enhanced = settings.get_bool("enhanced_graphics", true);
        using Effects = dream::render::SceneEffects;
        const auto quality = [&](const char* key) {
            const auto value = settings.get(key, "high");
            return value == "off" ? Effects::Off : value == "low" ? Effects::Low : Effects::High;
        };
        effects.shadows = quality("dynamic_shadows");
        effects.ssao = quality("ssao");
        effects.lighting = settings.get_bool("enhanced_lighting", true);
        effects.grass = settings.get_bool("animated_grass", true);
        effects.water = settings.get_bool("enhanced_water", true);
        graphicsHeld = false;
        sceneTicks = 0;
        globalSmoothing = settings.get_bool("global_smoothing", true);
        recompiledLogo = settings.get_bool("recompiled_logo", false);
        smoothingKeyHeld = false;
        const auto style = settings.get("button_prompts", "dc");
        prompts = style == "ps" ? Prompts::PlayStation :
                  style == "xbox" ? Prompts::Xbox : Prompts::Dreamcast;
        const auto& host = dream::host::host_controls();
        savePicker.interactive = settings.get_bool("file_picker", false) && !host.save_names.empty();
        savePicker.enabled |= savePicker.interactive;
        if (settings.get_bool("skip_intro", false))
            dream::host::host_controls().fast_boot_until_texture = titleFence;
    };
    p.on_vblank = [](dream::System& sys, dreamcomp::Settings&) {
#ifdef DREAM_WITH_RENDERER
        const bool pressed = dream::host::host_controls().smoothing_held;
        if (pressed && !smoothingKeyHeld)
            globalSmoothing = !globalSmoothing;
        smoothingKeyHeld = pressed;
#endif
        const bool graphics = dream::host::host_controls().graphics_held;
        if (graphics && !graphicsHeld)
            enhanced = !enhanced;
        graphicsHeld = graphics;
        ++sceneTicks;
        camera.tick();
        savePicker.tick();
        if (unlockMonths) monthly.apply({sys.memory.ram(), dream::mem::DcMemory::kRamSize});
    };
    p.decorate_frame = [](dream::render::Frame& frame) {
        savePicker.decorate(frame);
        floigan::release_page::relabel(frame);
        customize(frame);
        if (recompiledLogo)
            floigan::wordmark::replace(frame);
        frame.effects = effects;
        frame.effects.original_textures = !enhanced;
        if (enhanced) {
            if (effects.shadows || effects.ssao || effects.lighting || effects.grass || effects.water)
                frame.effects.classify = floigan::material;
            frame.effects.seconds = float(sceneTicks) / 60.f;
            if (globalSmoothing)
                floigan::smoothing::apply(frame);
        }
    };
    p.expand_projected_frame = true;
    p.place_edge_hud = place_edge_hud;
    // The US title/menu fence ends just beyond the original viewport.
    p.pillarbox_texture = titleFence;
    p.max_aspect = 21.0f / 9.0f;
    return p;
}();
dreamcomp::RegisterPort g_register(kInfo);

}  // namespace

// Orbit the original look-at point while the game builds its view matrix. Keep
// the game's follow camera intact for the next update and for scripted shots.
DC_HOOK_ENTRY(floigan_view) {
    if (!camera.enabled || !camera.gameplay || (camera.yaw == 0 && camera.pitch == 0) ||
        c.r[4] != 0x0c132e60u || c.pr != 0x0c0b4712u)
        return false;
    std::array<float, 3> target{};
    for (unsigned i = 0; i < 3; ++i) {
        camera.saved[i] = dreamcomp::read_f32(m, c.r[5] + i * 4);
        target[i] = dreamcomp::read_f32(m, c.r[6] + i * 4);
    }
    const float x = camera.saved[0] - target[0], y = camera.saved[1] - target[1];
    const float z = camera.saved[2] - target[2];
    const float radius = std::hypot(x, y, z);
    if (!(radius > 1 && radius < 10000))
        return false;
    const float follow = std::atan2(z, x);
    // Keep a steady heading as the follow camera catches up, but let L/R steer.
    if (camera.yaw != 0 && camera.follow_yaw && !dream::host::host_controls().turning_camera)
        camera.yaw = std::remainder(camera.yaw + (*camera.follow_yaw - follow), 6.2831853f);
    camera.follow_yaw = follow;
    const float yaw = follow + camera.yaw;
    const float pitch = std::clamp(std::asin(y / radius) + camera.pitch, -0.15f, 1.25f);
    using floigan::collision::Vec;
    const Vec pivot{target[0], target[1], target[2]};
    const Vec direction{std::cos(pitch)*std::cos(yaw), std::sin(pitch),
                        std::cos(pitch)*std::sin(yaw)};
    const Vec desired = pivot + direction*radius;
    if (!m.fast_ram)
        return false;
    const auto [eye, aim] = camera.world.constrain({m.fast_ram, 0x01000000u}, pivot, desired);
    camera.aim = c.r[6];
    camera.saved_target = target;
    dreamcomp::write_f32(m, camera.aim, aim.x);
    dreamcomp::write_f32(m, camera.aim + 4, aim.y);
    dreamcomp::write_f32(m, camera.aim + 8, aim.z);
    camera.eye = c.r[5];
    dreamcomp::write_f32(m, camera.eye, eye.x);
    dreamcomp::write_f32(m, camera.eye + 4, eye.y);
    dreamcomp::write_f32(m, camera.eye + 8, eye.z);
    return false;
}

DC_HOOK_EXIT(floigan_view) {
    if (!camera.eye)
        return;
    for (unsigned i = 0; i < 3; ++i)
        dreamcomp::write_f32(m, camera.eye + i * 4, camera.saved[i]);
    for (unsigned i = 0; i < 3; ++i)
        dreamcomp::write_f32(m, camera.aim + i * 4, camera.saved_target[i]);
    camera.eye = camera.aim = 0;
}

namespace {
void customize(dream::render::Frame& frame) {
    const auto& input = dream::host::host_controls();
    const auto* keys = input.keyboard_active ? input.face_keys : nullptr;
    if (!keys && !camera.enabled && !hdHud && prompts == Prompts::Dreamcast)
        return;
    bool menu = false;
    float center = 0;
    for (const auto& list : frame.lists)
        for (const auto& p : list) {
            menu |= p.tcw == titleFence;
            const auto& v = frame.vertices[p.first];
            if (p.tcw == 0xc80f7f4cu && p.count == 27 && button_side(p, v))
                center = v.x - 6.f;
        }
    // Let brief gaps between draws pass, then drop the offset for scripted views.
    if (menu)
        camera.gameplay = 0;
    else if (center != 0.f)
        camera.gameplay = 4;
    if (keys) floigan::dialog_keys(frame, keys);
    if (center != 0.f && (keys || hdHud || prompts != Prompts::Dreamcast))
        floigan::captions(frame, center, prompts, input.face_buttons, hdHud && enhanced, keys);
}
}

// Restrict the override to the monthly file, before the game computes its
// checksums. The progress and Moigle files use this same boolean writer.
DC_HOOK_ENTRY(floigan_save_bool) {
    pendingMonth = 0;
    if (!unlockMonths) return false;
    const auto stream = m.read32(m.read32(c.r[4] + 24));
    const auto cursor = m.read32(stream + 68);
    if (cursor < 4 || cursor >= 16 || m.read32(stream + 60) != 0x0c0eabec) return false;
    const auto name = m.read32(stream + 56);
    if (m.read32(name) == 0x494f4c46 && m.read32(name+4) == 0x5f4e4147 &&
        m.read32(name+8) == 0x3130442e)
        pendingMonth = cursor;
    return false;
}

DC_HOOK_EXIT(floigan_save_bool) {
    if (!pendingMonth) return;
    auto& host = dream::host::host_controls();
    m.write8(0x0c0eabec + pendingMonth, floigan::MonthlyDLC::original(host.mounted_image, pendingMonth-4));
    pendingMonth = 0;
}

// The US front-end polls FrontEnd_GetState from 0x0c052f06. Only the
// confirmed Go Online action changes that state to the onlineMenu hash.
#ifdef DREAM_WITH_RENDERER
#include "floiganbros.h"
#include <SDL3/SDL.h>
#include <cstdio>

namespace {
void SDLCALL open_release_page(void*) {
    constexpr auto url = floigan::release_page::url;
    if (!SDL_OpenURL(url))
        std::fprintf(stderr, "Release Page: cannot open %s: %s\n", url, SDL_GetError());
}
}
#endif

DC_HOOK_EXIT(floigan_menu_state) {
#ifdef DREAM_WITH_RENDERER
    constexpr std::uint32_t onlineMenu = 0x124aca91u, mainMenu = 0x3397800au;
    if (c.pr != 0x0c052f0au || c.r[0] != onlineMenu || !SDL_WasInit(SDL_INIT_VIDEO))
        return;

    // Use the same FrontEnd_SetState("mainMenu") as the game's Back action.
    // Return the new state to this poll, before the modem handlers get installed.
    c.r[4] = 0x0c0d420cu;
    dream::gen::fn_0c053000(c, m);
    c.r[0] = mainMenu;
    if (!SDL_RunOnMainThread(open_release_page, nullptr, false))
        std::fprintf(stderr, "Release Page: cannot queue browser request: %s\n", SDL_GetError());
#endif
}
