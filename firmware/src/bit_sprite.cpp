#include "bit_sprite.h"
#include "bit_art.h"
#include <string.h>

namespace bit {
static_assert(sizeof(frames) / sizeof(*frames) == (int)Pose::Count, "Missing Bit pose");
static_assert(ArtW * H == ArtH * W, "Bit sheet does not fit the stage");

static inline uint16_t rgb565(uint32_t rgb) {
    return ((rgb >> 8) & 0xf800) | ((rgb >> 5) & 0x07e0) | ((rgb >> 3) & 0x001f);
}

// Scale an indexed sprite straight into the existing planar buffer.
// Centre sampling keeps both eyes visible even in the smallest slot.
void draw(Canvas dst, int x, int y, int cell, Pose pose, bool mirror) {
    const uint8_t* rect = frames[(int)pose];
    const int left = rect[0], top = rect[1], width = rect[2], height = rect[3];
    const uint8_t* pixels = rect + 4;
    const int w = W * cell, h = H * cell;
    for (int v = 0; v < h; ++v) {
        if (y + v < 0 || y + v >= dst.height) continue;
        const int row = (2*v + 1) * ArtH / (2*h) - top;
        for (int u = 0; u < w; ++u) {
            const int dx = x + (mirror ? w - 1 - u : u);
            if (dx < 0 || dx >= dst.width) continue;
            const int col = (2*u + 1) * ArtW / (2*w) - left;
            const bool inside = row >= 0 && row < height && col >= 0 && col < width;
            const uint32_t argb = inside ? palette[pixels[row * width + col]] : 0;
            const int i = (y + v) * dst.width + dx;
            dst.color[i] = rgb565(argb);
            dst.alpha[i] = argb >> 24;
        }
    }
}

template <unsigned N>
static Pose sample(const uint8_t (&clip)[N], uint32_t ms) {
    return (Pose)clip[(ms / 100) % N];
}

Pose seated(uint32_t ms, bool live, bool busy, bool full, bool animate) {
    if (!live) return animate ? sample(Nap, ms) : Pose::Sleep;
    if (full) return Pose::Limit;
    if (!animate) return Pose::Idle;
    return busy ? sample(Work, ms) : sample(Rest, ms);
}

static Frame dance(uint32_t ms) {
    const Pose p = sample(Dance, ms);
    return {p, p == Pose::RockLeft || p == Pose::RockRight ? 1 : 0};
}

// Lock landings and steps to the director even on a fast walk or tap.
Frame act(const char* name, unsigned f, bool attention) {
    using P = Pose;
    if (!strcmp(name, "walking") || !strcmp(name, "crab walking")) {
        static constexpr Frame walk[] = {
            {P::Idle,0}, {P::Land,0}, {P::Step,0}, {P::Right,1}, {P::Idle,2},
            {P::Step,1}, {P::Land,0}, {P::Idle,0}, {P::Right,1}
        };
        return walk[f % 9];
    }
    if (!strcmp(name, "lurking")) return {f % 9 == 6 ? P::Blink : P::Right, 0};
    if (!strcmp(name, "jumping") || !strcmp(name, "jumping happy")) {
        static constexpr Frame jump[] = {
            {P::Idle,0}, {P::Land,0}, {P::Crouch,0}, {P::Spring,1}, {P::Leap,5},
            {P::Leap,8}, {P::Joy,10}, {P::Leap,10}, {P::Leap,8}, {P::Spring,5},
            {P::Land,1}, {P::Crouch,0}, {P::Land,0}, {P::Wink,0}
        };
        return jump[f % 14];
    }
    if (!strcmp(name, "dancing")) return dance(f * 150);
    if (!strcmp(name, "waving")) {
        static constexpr Frame wave[] = {
            {P::Idle,0}, {P::Land,0}, {P::Wave,1}, {P::Joy,2}, {P::Wave,1}, {P::Wink,0}, {P::Idle,0}
        };
        return wave[f % 7];
    }
    if (attention) return f % 13 == 8 ? Frame{P::Blink,0} : Frame{P::Alert,1};
    if (!strcmp(name, "pointing")) return {sample(Stargaze, f * 150), 0};
    return {P::Idle,0};
}

// Scene loops can be as short as two source frames. Sample the whole
// performance by elapsed time, independently of those loop boundaries.
Frame scene(const char* name, uint32_t ms) {
    if (!strcmp(name, "laptop")) return {sample(Focus, ms), 0};
    if (!strcmp(name, "book")) return {sample(Nap, ms), 0};
    if (!strcmp(name, "magnifier")) return {sample(Stargaze, ms), 0};
    if (!strcmp(name, "cloud") || !strcmp(name, "sailing scene")) return {sample(Drift, ms), 0};
    if (!strcmp(name, "trumpet") || !strcmp(name, "skateboard")) return {sample(Conjure, ms), 0};
    if (!strcmp(name, "dancing") || !strcmp(name, "racing car")) return dance(ms);
    if (!strcmp(name, "waving")) return act(name, ms / 115, false);
    const unsigned beat = (ms / 100) % 40;
    if (beat < 14) return act("jumping happy", beat, false);
    return {sample(Stargaze, (beat - 14) * 100), 0};
}
}
