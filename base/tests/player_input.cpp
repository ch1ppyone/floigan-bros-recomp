#include "../src/save_picker.h"
#include <cassert>
#include <numbers>

int main() {
    using namespace dream;
    auto& input = host::host_controls();
    maple::ControllerState raw;
    raw.joy_y = 32;
    raw.rtrigger = 200;
    raw.buttons = static_cast<std::uint16_t>(~maple::kUp);
    input.movement_yaw = std::numbers::pi_v<float> / 2;
    const auto right = input.player_input(raw, true);
    assert(right.joy_x == 224 && right.joy_y == 128);
    assert(right.buttons == raw.buttons && right.rtrigger == 200 && input.turning_camera);
    input.movement_yaw *= -1;
    assert(input.player_input(raw, true).joy_x == 32);
    input.movement_yaw = std::numbers::pi_v<float>;
    assert(input.player_input(raw, true).joy_y == 224);
    assert(input.player_input({}, true).joy_y == 128);
    input.movement_yaw = 0;
    assert(input.player_input(raw, true).joy_y == 32);

    floigan::SavePicker picker{true, true};
    input.save_names = {"First", "Second"};
    input.mount_save = [](std::size_t index) { return index == 1; };
    const auto a = static_cast<std::uint16_t>(~maple::kA);
    raw = {};
    raw.buttons = a;
    input.player_input(raw, true); // A held while entering Options → VMU.
    picker.visible = true;
    picker.tick();
    assert(picker.ticks == 0 && !picker.failed);
    input.player_input({}, true);
    picker.tick();
    raw.buttons = static_cast<std::uint16_t>(~(maple::kB | maple::kDown));
    raw.joy_y = 255;
    const auto quiet = input.player_input(raw, true);
    assert(quiet.buttons == 0xffff && quiet.joy_y == 128);
    picker.tick();
    assert(picker.selected == 1);
    input.player_input({}, true);
    picker.tick();
    raw = {};
    raw.buttons = a;
    assert(input.player_input(raw, true).buttons == 0xffff);
    picker.tick();
    assert(picker.ticks == 1);
    for (int i = 0; i < 120 && !input.confirm_save; ++i) picker.tick();
    assert(input.player_input({}, true).buttons == a);
    assert(input.player_input({}, true).buttons == a); // SDL repoll before software DMA.
    assert(input.player_input({}, false).buttons == 0xffff);
    picker.visible = false;
    picker.tick();
    assert(input.player_input({}, true).buttons == 0xffff);
}
