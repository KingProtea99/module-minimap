// Minimap module tests: projection, rotation, edge handling, backdrop placement.
#include "minimap/view/Minimap.h"

#include <cmath>
#include <cstdio>

static int g_failed = 0;
#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            std::printf("%s(%d): FAIL %s\n", __FILE__, __LINE__, #x);                                                  \
            ++g_failed;                                                                                                \
        }                                                                                                              \
    } while (0)

static bool near(float a, float b, float eps = 1.0e-3f) { return std::fabs(a - b) <= eps; }

int main() {
    using minimap::Mark;
    using minimap::Setup;
    using mealkit::Vec2;

    Setup s;
    s.mapSize = 200.0f; // 100 units from the center to the edge...
    s.range = 50.0f;    // ...for 50 world units: 2 logical units per world unit
    s.margin = 0.0f;
    CHECK(near(minimap::pixelsPerUnit(s), 2.0f));

    // North-up: +z is up (negative y), +x is right
    Mark m;
    CHECK(minimap::place(s, {10.0f, 10.0f}, 0.0f, {10.0f, 10.0f}, m) && near(m.offsetX, 0.0f) && near(m.offsetY, 0.0f) && !m.atEdge);
    CHECK(minimap::place(s, {10.0f, 10.0f}, 5.0f, {20.0f, 30.0f}, m) && near(m.offsetX, 20.0f) && near(m.offsetY, -40.0f)); // heading ignored
    CHECK(minimap::place(s, {0.0f, 0.0f}, 0.0f, {-10.0f, -5.0f}, m) && near(m.offsetX, -20.0f) && near(m.offsetY, 10.0f));

    // Rotating: the top is where the heading points. Facing +x, a point ahead (+x) is up, one at -z is to the right.
    s.rotate = true;
    CHECK(minimap::place(s, {0.0f, 0.0f}, minimap::kPi * 0.5f, {10.0f, 0.0f}, m) && near(m.offsetX, 0.0f) && near(m.offsetY, -20.0f));
    CHECK(minimap::place(s, {0.0f, 0.0f}, minimap::kPi * 0.5f, {0.0f, -10.0f}, m) && near(m.offsetX, 20.0f) && near(m.offsetY, 0.0f));
    CHECK(minimap::place(s, {0.0f, 0.0f}, 0.0f, {0.0f, 10.0f}, m) && near(m.offsetX, 0.0f) && near(m.offsetY, -20.0f)); // facing +z
    // Facing away (heading pi): a point behind (+z) is down
    CHECK(minimap::place(s, {0.0f, 0.0f}, minimap::kPi, {0.0f, 10.0f}, m) && near(m.offsetX, 0.0f) && near(m.offsetY, 20.0f));
    s.rotate = false;

    // Out of range: stuck to the edge in the same direction (circle: at the radius)
    CHECK(minimap::place(s, {0.0f, 0.0f}, 0.0f, {60.0f, 80.0f}, m) && m.atEdge && m.opacity < 1.0f);
    CHECK(near(std::sqrt(m.offsetX * m.offsetX + m.offsetY * m.offsetY), 100.0f) && near(m.offsetX / -m.offsetY, 0.75f));
    // Square: stuck to the border, direction kept
    s.circle = false;
    CHECK(minimap::place(s, {0.0f, 0.0f}, 0.0f, {100.0f, 50.0f}, m) && m.atEdge && near(m.offsetX, 100.0f) && near(m.offsetY, -50.0f));
    CHECK(minimap::place(s, {0.0f, 0.0f}, 0.0f, {40.0f, 49.0f}, m) && !m.atEdge); // inside the square, outside a circle's radius is fine
    s.circle = true;
    // The margin keeps markers off the border
    s.margin = 10.0f;
    CHECK(minimap::place(s, {0.0f, 0.0f}, 0.0f, {0.0f, 500.0f}, m) && near(m.offsetY, -90.0f));
    s.margin = 0.0f;

    // Edge marks off: hidden when out of range
    s.edgeMarks = false;
    m.shown = true;
    CHECK(!minimap::place(s, {0.0f, 0.0f}, 0.0f, {0.0f, 80.0f}, m) && !m.shown);
    CHECK(minimap::place(s, {0.0f, 0.0f}, 0.0f, {0.0f, 40.0f}, m) && m.shown);
    s.edgeMarks = true;

    // A marker exactly on the focus never divides by zero even with a zero margin and range
    Setup zero;
    zero.range = 0.0f;
    CHECK(minimap::place(zero, {1.0f, 1.0f}, 0.0f, {1.0f, 1.0f}, m) || !m.shown);

    // North letter on the ring
    s.rotate = true;
    Vec2 n = minimap::northOffset(s, 0.0f, 90.0f);
    CHECK(near(n.x, 0.0f) && near(n.y, -90.0f)); // facing north: N at the top
    n = minimap::northOffset(s, minimap::kPi * 0.5f, 90.0f); // facing east: north is to the left
    CHECK(near(n.x, -90.0f) && near(n.y, 0.0f));
    s.rotate = false;

    // Backdrop: a 400x400 unit level shown with a 512 unit picture; the focus at the level's center puts the picture at the center
    minimap::Backdrop b;
    minimap::backdrop(s, {0.0f, 0.0f}, {0.0f, 0.0f}, {400.0f, 400.0f}, {512.0f, 512.0f}, b);
    CHECK(near(b.offsetX, 0.0f) && near(b.offsetY, 0.0f) && near(b.scale, 400.0f * 2.0f / 512.0f));
    minimap::backdrop(s, {50.0f, 10.0f}, {0.0f, 0.0f}, {400.0f, 400.0f}, {512.0f, 512.0f}, b); // moved east and north: the picture slides west and down
    CHECK(near(b.offsetX, -100.0f) && near(b.offsetY, 20.0f));

    std::printf(g_failed ? "minimap tests: %d failed\n" : "minimap tests: all passed\n", g_failed);
    return g_failed ? 1 : 0;
}
