#include "ns/input/input_frame.hpp"

#include <cmath>
#include <cstdio>

namespace
{

int g_failures = 0;

void check(bool condition, const char* name)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", name);
        ++g_failures;
    }
}

bool near(float a, float b, float eps = 1e-4f)
{
    return std::fabs(a - b) <= eps;
}

void test_floating_joystick_deadzone_and_clamp()
{
    ns::input::TouchInputProcessor proc;
    const ns::input::TouchLayout layout = ns::input::TouchLayout::for_screen(1600.0f, 720.0f);

    // Touch lands in left 40% (x=250 < 640).
    const ns::input::TouchSample down[] = {{1, 250.0f, 480.0f}};
    ns::input::InputFrame f0 = proc.update(down, 1, layout);
    check(f0.joystick.active, "joystick activates on left-zone touch");
    check(f0.joystick.touch_id == 1, "joystick binds touch ID 1");
    check(near(f0.move_vec.x, 0.0f) && near(f0.move_vec.y, 0.0f),
          "initial joystick touch inside deadzone gives zero move_vec");
    check(f0.look_touch_id == -1, "left-zone touch does not bind camera look");

    // Tiny movement within deadzone remains zero.
    const ns::input::TouchSample tiny[] = {{1, 255.0f, 476.0f}};
    ns::input::InputFrame f1 = proc.update(tiny, 1, layout);
    check(near(f1.move_vec.x, 0.0f) && near(f1.move_vec.y, 0.0f),
          "tiny offset stays in deadzone");

    // Drag upward past radius -> clamped to unit vector (0, +1).
    const ns::input::TouchSample up_far[] = {{1, 250.0f, 200.0f}};
    ns::input::InputFrame f2 = proc.update(up_far, 1, layout);
    check(near(f2.move_vec.x, 0.0f) && near(f2.move_vec.y, 1.0f),
          "upward drag clamps move_vec.y to +1");

    // Release touch ID 1 -> joystick resets cleanly.
    ns::input::InputFrame f3 = proc.update(nullptr, 0, layout);
    check(!f3.joystick.active, "joystick deactivates on release");
    check(near(f3.move_vec.x, 0.0f) && near(f3.move_vec.y, 0.0f),
          "move_vec resets to zero on release");
}

void test_multitouch_id_tracking_across_index_shift()
{
    ns::input::TouchInputProcessor proc;
    const ns::input::TouchLayout layout = ns::input::TouchLayout::for_screen(1600.0f, 720.0f);

    // Frame 1: Finger A (ID=10) on left joystick, Finger B (ID=20) on right look zone.
    const ns::input::TouchSample two_fingers_0[] = {
        {10, 240.0f, 450.0f},
        {20, 960.0f, 360.0f},
    };
    ns::input::InputFrame f0 = proc.update(two_fingers_0, 2, layout);
    check(f0.joystick.active && f0.joystick.touch_id == 10, "finger 10 bound to joystick");
    check(f0.look_touch_id == 20, "finger 20 bound to camera look");
    check(near(f0.look_delta.x, 0.0f) && near(f0.look_delta.y, 0.0f),
          "initial look touch produces zero jump delta");

    // Frame 2: Both fingers move simultaneously.
    const ns::input::TouchSample two_fingers_1[] = {
        {10, 240.0f + layout.joystick_radius, 450.0f},
        {20, 1005.0f, 330.0f},
    };
    ns::input::InputFrame f1 = proc.update(two_fingers_1, 2, layout);
    check(near(f1.move_vec.x, 1.0f) && near(f1.move_vec.y, 0.0f),
          "joystick right drag produces +x=1");
    check(near(f1.look_delta.x, 45.0f) && near(f1.look_delta.y, -30.0f),
          "look drag reports exact delta while joystick is active");

    // Frame 3: Finger A (ID=10) lifts! Finger B (ID=20) shifts to array index 0.
    // Camera look MUST remain bound to ID 20 without jumping to Finger A's position.
    const ns::input::TouchSample shifted_remaining[] = {
        {20, 1020.0f, 335.0f},
    };
    ns::input::InputFrame f2 = proc.update(shifted_remaining, 1, layout);
    check(!f2.joystick.active, "joystick released when ID 10 lifted");
    check(f2.look_touch_id == 20, "look stays bound to ID 20 after index shift");
    check(near(f2.look_delta.x, 15.0f) && near(f2.look_delta.y, 5.0f),
          "look_delta remains accurate after array index shift");
}

void test_buttons_hit_and_multitouch_isolation()
{
    ns::input::TouchInputProcessor proc;
    const ns::input::TouchLayout layout = ns::input::TouchLayout::for_screen(1600.0f, 720.0f);

    check(layout.interact_button.w >= 80.0f && layout.interact_button.h >= 80.0f,
          "interact button >= 80px");
    check(layout.run_button.w >= 80.0f && layout.run_button.h >= 80.0f, "run button >= 80px");
    check(layout.retest_button.w >= 80.0f && layout.retest_button.h >= 80.0f,
          "retest button >= 80px");

    const float ix = layout.interact_button.x + layout.interact_button.w * 0.5f;
    const float iy = layout.interact_button.y + layout.interact_button.h * 0.5f;
    const float rx = layout.run_button.x + layout.run_button.w * 0.5f;
    const float ry = layout.run_button.y + layout.run_button.h * 0.5f;

    // Frame 1: Left joystick (ID=1) + Interact tap (ID=2) + Run tap (ID=3).
    const ns::input::TouchSample press_all[] = {
        {1, 200.0f, 500.0f},
        {2, ix, iy},
        {3, rx, ry},
    };
    ns::input::InputFrame f0 = proc.update(press_all, 3, layout);
    check(f0.joystick.active, "joystick works while tapping buttons");
    check(f0.look_touch_id == -1, "button touches do not trigger camera look");
    check(f0.just_pressed(ns::input::InputButton::Interact), "interact just_pressed on frame 0");
    check(f0.is_down(ns::input::InputButton::Interact), "interact down on frame 0");
    check(f0.interact_press_count == 1U, "interact counter incremented");
    check(f0.just_pressed(ns::input::InputButton::Run), "run just_pressed on frame 0");
    check(f0.run_toggled, "run toggled ON");

    // Frame 2: Interact still held -> just_pressed must be false, down stays true.
    ns::input::InputFrame f1 = proc.update(press_all, 3, layout);
    check(!f1.just_pressed(ns::input::InputButton::Interact),
          "interact just_pressed is edge-triggered");
    check(f1.is_down(ns::input::InputButton::Interact), "interact remains down while held");
    check(f1.run_toggled && f1.is_down(ns::input::InputButton::Run), "run stays ON");

    // Release buttons, tap Run again -> toggles OFF.
    const ns::input::TouchSample release_btns[] = {{1, 200.0f, 500.0f}};
    (void)proc.update(release_btns, 1, layout);
    const ns::input::TouchSample tap_run_again[] = {{1, 200.0f, 500.0f}, {4, rx, ry}};
    ns::input::InputFrame f2 = proc.update(tap_run_again, 2, layout);
    check(!f2.run_toggled && !f2.is_down(ns::input::InputButton::Run), "run toggles OFF");
}

void test_reset_prevents_stuck_touches()
{
    ns::input::TouchInputProcessor proc;
    const ns::input::TouchLayout layout = ns::input::TouchLayout::for_screen(1600.0f, 720.0f);

    const ns::input::TouchSample held[] = {
        {5, 220.0f, 400.0f},
        {6, 1000.0f, 350.0f},
    };
    (void)proc.update(held, 2, layout);
    proc.reset();

    ns::input::InputFrame cleared = proc.update(nullptr, 0, layout);
    check(!cleared.joystick.active, "reset clears active joystick");
    check(cleared.look_touch_id == -1, "reset clears look touch id");
    check(near(cleared.move_vec.x, 0.0f) && near(cleared.move_vec.y, 0.0f),
          "reset clears move_vec");
    check(near(cleared.look_delta.x, 0.0f) && near(cleared.look_delta.y, 0.0f),
          "reset clears look_delta");
}

void test_safe_area_margins_and_debug_visibility()
{
    ns::input::SafeAreaInsets safe;
    safe.right = 120.0f;
    safe.bottom = 72.0f;
    const ns::input::TouchLayout layout =
        ns::input::TouchLayout::for_screen(1600.0f, 720.0f, safe);

    check(layout.interact_button.x + layout.interact_button.w <= 1600.0f - 120.0f + 0.1f,
          "interact button respects right safe area");
    check(layout.run_button.y + layout.run_button.h <= 720.0f - 72.0f + 0.1f,
          "run button respects bottom safe area");
    check(layout.debug_button.w >= 80.0f && layout.debug_button.h >= 80.0f,
          "debug button >= 80px");

    // When debug_buttons_enabled == false, tapping hidden retest_button triggers look instead.
    ns::input::TouchInputProcessor proc;
    const float rtx = layout.retest_button.x + layout.retest_button.w * 0.5f;
    const float rty = layout.retest_button.y + layout.retest_button.h * 0.5f;
    const ns::input::TouchSample tap_hidden[] = {{7, rtx, rty}};
    const ns::input::InputFrame f = proc.update(tap_hidden, 1, layout, false);
    check(!f.just_pressed(ns::input::InputButton::StorageRetest),
          "hidden R/W test button does not trigger when debug mode is closed");
    check(f.look_touch_id == 7, "touch on hidden R/W area falls through to camera look");
}

void test_model_test_buttons_gating_and_sizes()
{
    const ns::input::TouchLayout layout = ns::input::TouchLayout::for_screen(1600.0f, 720.0f);
    const ns::input::Rect* model_rects[] = {
        &layout.model_test_button,
        &layout.model_glb_button,
        &layout.model_iqm_button,
        &layout.model_anim_button,
        &layout.model_dec_button,
        &layout.model_inc_button,
    };
    for (const ns::input::Rect* r : model_rects)
    {
        check(r->w >= 80.0f && r->h >= 80.0f, "model test button >= 80px");
        check(r->x + r->w <= layout.screen_w - layout.safe_area.right + 0.1f,
              "model test button respects right safe area");
        check(r->y + r->h < layout.interact_button.y,
              "model test buttons stay cleanly above interact button");
    }

    ns::input::TouchInputProcessor proc;
    const float gx = layout.model_glb_button.x + layout.model_glb_button.w * 0.5f;
    const float gy = layout.model_glb_button.y + layout.model_glb_button.h * 0.5f;

    // Debug open, model test closed -> ModelLoadGlb must fall through to camera look.
    const ns::input::TouchSample tap_hidden_glb[] = {{8, gx, gy}};
    const ns::input::InputFrame f0 = proc.update(tap_hidden_glb, 1, layout, true, false);
    check(!f0.just_pressed(ns::input::InputButton::ModelLoadGlb),
          "ModelLoadGlb ignored when model_test_buttons_enabled is false");
    check(f0.look_touch_id == 8, "hidden GLB button falls through to camera look");

    // Release, then tap with both debug_buttons_enabled && model_test_buttons_enabled == true.
    (void)proc.update(nullptr, 0, layout, true, true);
    const ns::input::TouchSample tap_visible_glb[] = {{9, gx, gy}};
    const ns::input::InputFrame f1 = proc.update(tap_visible_glb, 1, layout, true, true);
    check(f1.just_pressed(ns::input::InputButton::ModelLoadGlb),
          "ModelLoadGlb triggers when debug & model test modes are enabled");
    check(f1.look_touch_id == -1, "visible ModelLoadGlb consumes touch without camera look");
}

void test_blocked_rects_prevent_joystick_activation()
{
    ns::input::TouchInputProcessor proc;
    const ns::input::TouchLayout layout = ns::input::TouchLayout::for_screen(1600.0f, 720.0f);
    const ns::input::Rect top_bar_btn{24.0f, 24.0f, 168.0f, 80.0f};

    // Touch inside left 40% zone, but inside top_bar_btn -> must NOT activate joystick.
    const ns::input::TouchSample tap_bar[] = {{12, 80.0f, 50.0f}};
    const ns::input::InputFrame f0 = proc.update(tap_bar, 1, layout, false, false, &top_bar_btn, 1);
    check(!f0.joystick.active, "blocked top-bar rect prevents floating joystick activation");
}

} // namespace

int main()
{
    test_floating_joystick_deadzone_and_clamp();
    test_multitouch_id_tracking_across_index_shift();
    test_buttons_hit_and_multitouch_isolation();
    test_reset_prevents_stuck_touches();
    test_safe_area_margins_and_debug_visibility();
    test_model_test_buttons_gating_and_sizes();
    test_blocked_rects_prevent_joystick_activation();

    if (g_failures != 0)
    {
        std::fprintf(stderr, "Input processor tests failed: %d failure(s)\n", g_failures);
        return 1;
    }

    std::printf("All Phase 2 input processor host tests passed.\n");
    return 0;
}
