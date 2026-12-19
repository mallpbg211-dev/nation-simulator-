# Input and Camera (Landscape Touch)

## Screen Assumptions
Redmi 9A native panel: 720x1600; in landscape: **1600x720** (reference layout resolution). UI scales from this reference. Safe-area insets are queried at runtime. Orientation is locked to landscape (`ANDROID_BUILD_GUIDE.md`).

## Touch Layout (Ground View)

```text
+-------------------------------------------------------------+
| [Date/Speed]   [Stats bar]                      [Alerts][II] |
|                                                             |
|                                          drag area = camera |
|   (Joystick)                                   [Interact]   |
|    left 30%                                [Run] [Action]   |
+-------------------------------------------------------------+
```
- Left side: floating virtual joystick (appears where the thumb lands in the left 40% of the screen).
- Right side: free-drag area for camera look; two-finger pinch for zoom.
- Buttons: Interact (primary), Run (toggle/hold), Menu/Pause, Build/Map. Min touch target 48 dp, minimum spacing 8 dp.
- Multi-touch: joystick and camera drag must work simultaneously (track touch IDs).

## raylib Input APIs (verify in pinned version)
Touch points (`GetTouchPointCount`, `GetTouchPosition`, `GetTouchPointId`) and gestures (`SetGesturesEnabled`, `GetGestureDetected`). Gesture detection is basic; implement joystick and drag logic on raw touch points for reliability.

## Action Mapping
Raw touch -> `InputFrame { move_vec, look_delta, buttons[], pointer events }` -> game actions. Gameplay code reads `InputFrame` only, so keyboard/gamepad (debug builds) can feed the same structure.

## Cameras

| Camera | Controls | Behavior |
|---|---|---|
| Third-person orbit | Drag to orbit, pinch distance | Spring arm with ground/building collision; follows with smoothing; pitch clamp -10 to 60 degrees |
| City (RTS) | One-finger pan, two-finger pinch zoom + rotate | Tilted top-down, bounded by city extents; tap to select/place |
| Strategic/Global | UI map pan/zoom | 2D transform |
Transitions: 0.4 s blend between modes; no input lock beyond the blend.

## Camera Rules
- Field of view 60 degrees (tunable); near 0.3 m, far per render distance.
- Collision: sphere cast from target to desired position; shorten arm on hit.
- Avoid motion sickness: no head bob; smoothing exposed as a setting.
- Frustum data shared with `graphics` for culling.

## UI Interaction
Tap, long-press (details), drag (scroll lists with inertia), pinch. Text input is minimal (save names); use Android soft keyboard in landscape fullscreen mode and test (U-20).

## Settings
Camera sensitivity, joystick size/opacity, left-handed layout swap, UI scale, invert Y.

## Accessibility
Colorblind-safe palette for indicators; scalable fonts; optional button sizes.

## Testing
Touch test scene in Phase 2 with multi-touch logging; acceptance in `TESTING_AND_QA.md`.
