#pragma once
#include <stdint.h>

// State-driven pet poses as in Clawdmeter PR #288, selected at runtime.
namespace bit {
constexpr int W = 24, H = 16;
enum class Pose : uint8_t {
    Idle, Blink, Left, Right, Busy, Think, Alert, Joy, Wave, Sleep, Limit, Step,
    Crouch, Spring, Leap, Land, Spot, Catch, Stars, Wink, Laptop, Type, Solved, Doze,
    Listen, RockLeft, Nod, RockRight, Bubble, Breathe, Dream, Pop, Hat, Hide, Wizard, Magic,
    Count
};

struct Frame {
    Pose pose;
    int lift;  // cells above the actor's feet
};

Pose seated(uint32_t ms, bool live, bool busy, bool full, bool animate);
Frame act(const char* name, unsigned frame, bool attention);
Frame scene(const char* name, uint32_t ms);

// A cleared, planar RGB565A8 drawing surface. Clip at all four edges
// so a step offstage and a peek use the same drawing as the idle pose.
struct Canvas {
    uint16_t* color;
    uint8_t* alpha;
    int width, height;
};
void draw(Canvas dst, int x, int y, int cell, Pose pose, bool mirror);
}
