#include "MapLayout.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

using namespace geode::prelude;

// Map shapes (Theme::layout). "rows" fits any campaign; the others are made for one chapter
// count (8 + a finale; 7 + a finale for soundwave and steps) and fall back to rows otherwise.
//   rows:       rows snaking across the screen, up or down.
//   funnel:     rows narrowing and sagging as they go down into a pit, the goal at the bottom (Inferno).
//   switchback: diagonal trails zigzagging up a narrowing mountain to the peak (Altitude).
//   soundwave:  rows whose road is one long sound wave, a smooth arc up or down between each
//               pair of chapters (Breakpoint).
//   flow:       two rows, each a gentle curve like a liquid surface, joined by a round turn (Red Tide).
//   steps:      two straight, level rows like the treads of a stair, the upper one narrower,
//               climbing to the temple at the top (Sanctum).
namespace ascent {

namespace {

using Road = std::vector<std::pair<CCPoint, size_t>>;

constexpr float PI = std::numbers::pi_v<float>;

CCPoint at(CCSize win, float fx, float fy) {
    return { win.width * fx, win.height * fy };
}

// The goal sits alone at the far end, centered.
CCPoint goalSpot(CCSize win, bool up) {
    return at(win, .5f, up ? .72f : .17f);
}

// Rows of chapters snaking across the screen. Rows are balanced (7 = 4 + 3), alternate rows sit
// a little to the side so labels never cover the node below, and nodes bob up and down so the
// road winds.
std::vector<CCPoint> rowNodes(CCSize win, size_t regular, bool up, bool finale) {
    size_t rows = regular <= 4 ? 1 : regular <= 8 ? 2 : 3;
    // Vertical band for the rows; with a finale the far end belongs to the goal.
    float top = win.height * (finale && up ? .48f : .72f);
    float bottom = win.height * (finale && !up ? .45f : .17f);
    float rowGap = rows > 1 ? (top - bottom) / (rows - 1) : 0.f;
    float left = win.width * .08f, right = win.width * .92f;

    std::vector<CCPoint> out;
    for (size_t row = 0; row < rows; row++) {
        size_t n = regular / rows + (row < regular % rows ? 1 : 0);
        float spacing = (right - left) / n;
        float shift = (row % 2 ? 1.f : -1.f) * spacing * .15f;
        float y = rows == 1 ? (top + bottom) / 2 : up ? bottom + rowGap * row : top - rowGap * row;
        for (size_t k = 0; k < n; k++) {
            size_t col = row % 2 ? n - 1 - k : k;
            float bob = (k % 2 ? 1.f : -1.f) * 4.f; // a gentle wave: more makes the road wiggle
            out.push_back({ left + spacing * (col + .5f) + shift, y + bob });
        }
    }
    return out;
}

struct Row {
    size_t count;
    float halfWidth; // fraction of the screen width, each side of the center
    float y;         // fraction of the screen height
};

// Rows centered on the screen, the first traveled left to right, the next right to left, and so
// on. shape(u) moves each node up or down, u going from -1 at the row's start to 1 at its end.
template <class Shape>
std::vector<CCPoint> shapedRows(CCSize win, std::vector<Row> const& rows, Shape shape) {
    std::vector<CCPoint> out;
    for (size_t r = 0; r < rows.size(); r++) {
        float dir = r % 2 ? -1.f : 1.f;
        auto const& row = rows[r];
        for (size_t k = 0; k < row.count; k++) {
            float u = row.count > 1 ? -1.f + 2.f * k / (row.count - 1) : 0.f;
            out.push_back({ win.width * (.5f + dir * u * row.halfWidth), win.height * row.y + shape(u) });
        }
    }
    return out;
}

// From a row's last node to the next row: a U-turn swinging out past the side, about as far
// out as the rows are apart (a wide swing between close rows makes a sharp hairpin).
void addUTurn(Road& road, CCPoint a, CCPoint b, size_t i, float center) {
    float side = a.x > center ? 1.f : -1.f;
    float edge = side > 0 ? std::max(a.x, b.x) : std::min(a.x, b.x);
    float swing = std::clamp(std::abs(b.y - a.y) * .55f, 18.f, 50.f);
    road.push_back({ { edge + side * swing, (a.y + b.y) / 2 }, i });
}

// From a row's last node to the next row: a round half-circle out past the side, its diameter
// the gap between the rows.
void addRoundTurn(Road& road, CCPoint a, CCPoint b, size_t i, float center) {
    float side = a.x > center ? 1.f : -1.f;
    float edge = side > 0 ? std::max(a.x, b.x) : std::min(a.x, b.x);
    float radius = std::abs(b.y - a.y) / 2;
    float mid = (a.y + b.y) / 2;
    float up = b.y > a.y ? 1.f : -1.f;
    for (float deg : { -60.f, -25.f, 0.f, 25.f, 60.f }) {
        float rad = deg * PI / 180.f;
        road.push_back({ { edge + side * radius * std::cos(rad), mid + up * radius * std::sin(rad) }, i });
    }
}

// The way into the goal (b) from the last chapter (a).
void addGoalApproach(Road& road, CCPoint a, CCPoint b, size_t i) {
    if (b.y > a.y) {
        // Going up: labels hang under the nodes, so climb first.
        road.push_back({ { a.x + (b.x - a.x) * .25f, a.y + (b.y - a.y) * .7f }, i });
    }
    else {
        // Going down: swing out around the last node's label on the outer side, then sweep into
        // the goal from its side (cutting across the row would run under the other labels).
        float side = a.x < b.x ? -1.f : 1.f;
        road.push_back({ { a.x + side * 45.f, (a.y + b.y) / 2 + 8.f }, i });
        road.push_back({ { b.x + side * 70.f, b.y }, i });
    }
}

// One half of a sound wave between two nodes: a smooth arc bulging up (sign 1) or down (-1).
// Alternating them from chapter to chapter makes the road one long, even wave through the nodes.
void addSoundWave(Road& road, CCPoint a, CCPoint b, size_t i, float sign) {
    for (float t : { .2f, .35f, .5f, .65f, .8f }) {
        road.push_back({ a + (b - a) * t + CCPoint { 0.f, sign * 16.f * std::sin(t * PI) }, i });
    }
}

// The road through every node: U-turns where the row changes, the goal approach at the end, and
// (soundwave) half a sound wave between nodes on the same row, up and down in turn.
Road rowRoad(std::vector<CCPoint> const& nodes, bool finale, float center, bool soundwave = false) {
    Road road;
    for (size_t i = 0; i < nodes.size(); i++) {
        road.push_back({ nodes[i], i });
        if (i + 1 == nodes.size()) break;
        auto a = nodes[i], b = nodes[i + 1];
        if (finale && i + 2 == nodes.size()) addGoalApproach(road, a, b, i);
        else if (std::abs(a.y - b.y) > 30.f) addUTurn(road, a, b, i, center);
        else if (soundwave) addSoundWave(road, a, b, i, i % 2 ? -1.f : 1.f);
    }
    return road;
}

}

MapLayout layoutMap(Campaign const& c, CCSize win) {
    size_t count = c.chapters.size();
    bool finale = count > 1 && c.chapters.back().finale;
    bool up = c.theme.ascending;
    size_t regular = finale ? count - 1 : count;
    auto const& shape = c.theme.layout;
    float center = win.width / 2;

    MapLayout out;
    if (shape == "funnel" && finale && regular == 8) {
        // Rings of a pit seen from above: each row narrower and lower, sagging in the middle.
        out.nodes = shapedRows(win, { { 3, .36f, .72f }, { 3, .25f, .53f }, { 2, .15f, .34f } },
            [](float u) { return -12.f * (1.f - u * u); });
        out.nodes.push_back(at(win, .5f, .15f));
        out.road = rowRoad(out.nodes, true, center);
    }
    else if (shape == "switchback" && finale && regular == 8) {
        // A trail up a mountain: each row climbs a little as it crosses, and the rows narrow to
        // the peak. The bottom row sits a little lower so Camp V's label clears it.
        out.nodes = shapedRows(win, { { 3, .32f, .18f }, { 3, .24f, .39f }, { 2, .14f, .56f } },
            [](float u) { return 6.f * u; });
        out.nodes.push_back(goalSpot(win, true));
        out.road = rowRoad(out.nodes, true, center);
    }
    else if (shape == "soundwave" && finale && regular == 7) {
        out.nodes = rowNodes(win, regular, true, true);
        out.nodes.push_back(goalSpot(win, true));
        out.road = rowRoad(out.nodes, true, center, true);
    }
    else if (shape == "steps" && finale && regular == 7) {
        // Stairs up to a temple: two level treads, no bobbing (solemn, like stone), then the goal.
        // The goal sits lower than usual so the temple behind it clears the header.
        out.nodes = shapedRows(win, { { 4, .34f, .2f }, { 3, .24f, .42f } }, [](float) { return 0.f; });
        out.nodes.push_back(at(win, .5f, .64f));
        out.road = rowRoad(out.nodes, true, center);
    }
    else if (shape == "flow" && finale && regular == 8) {
        // Two rows, each one gentle curve like a liquid surface, joined by a round half-circle.
        out.nodes = shapedRows(win, { { 4, .34f, .25f }, { 4, .34f, .5f } }, [](float u) { return 7.f * u * u; });
        out.nodes.push_back(goalSpot(win, true));
        for (size_t i = 0; i < out.nodes.size(); i++) {
            out.road.push_back({ out.nodes[i], i });
            if (i == 3) addRoundTurn(out.road, out.nodes[3], out.nodes[4], i, center);
            // Into the goal: round out past the side like the turn between the rows, then glide
            // in level with it.
            if (i == 7) addRoundTurn(out.road, out.nodes[7], { out.nodes[7].x, out.nodes[8].y }, i, center);
        }
    }
    else {
        out.nodes = rowNodes(win, regular, up, finale);
        if (finale) out.nodes.push_back(goalSpot(win, up));
        out.road = rowRoad(out.nodes, finale, center);
    }
    // Narrow screens (16:10 is fine, 4:3 is not): squeeze everything a little to the right, so
    // the leftmost nodes and their labels clear the Achievements / Progress / Coins buttons.
    if (win.width < 540.f) {
        float left = std::min(34.f, (540.f - win.width) * .3f);
        float k = (win.width - left - 4.f) / win.width;
        auto squeeze = [&](CCPoint p) { return CCPoint { left + p.x * k, p.y }; };
        for (auto& p : out.nodes) p = squeeze(p);
        for (auto& [p, i] : out.road) p = squeeze(p);
    }
    return out;
}

MapLayout layoutPagedMap(Campaign const& c, CCSize win) {
    MapLayout out;
    float center = win.width / 2;
    size_t pages = std::max<size_t>(c.pages.size(), 1);
    for (size_t p = 0; p < pages; p++) {
        std::vector<size_t> onPage;
        for (size_t i = 0; i < c.chapters.size(); i++) if (c.chapters[i].page == p) onPage.push_back(i);
        float base = win.height * p;
        bool goalPage = onPage.size() == 1 && c.chapters[onPage.front()].finale;
        std::vector<CCPoint> nodes;
        if (goalPage) nodes.push_back({ center, base + win.height * .46f });
        else if (onPage.size() == 5) {
            // Five chapters always climbing (each one higher than the last, from .16 to .70 of
            // the page: the page name sits under the header), in a different shape on every
            // page: a wave, switchbacks, a curl, then a straight stairway toward the light.
            static constexpr std::array<std::array<std::array<float, 2>, 5>, 4> SHAPES = { {
                { { { .20f, .16f }, { .47f, .29f }, { .78f, .43f }, { .58f, .57f }, { .28f, .70f } } }, // wave
                { { { .70f, .16f }, { .30f, .29f }, { .68f, .43f }, { .32f, .57f }, { .62f, .70f } } }, // switchbacks
                { { { .50f, .16f }, { .80f, .30f }, { .62f, .46f }, { .25f, .52f }, { .42f, .70f } } }, // curl
                { { { .17f, .16f }, { .34f, .29f }, { .51f, .43f }, { .67f, .57f }, { .80f, .70f } } }, // stairway
            } };
            for (auto [fx, fy] : SHAPES[p % SHAPES.size()]) nodes.push_back({ win.width * fx, base + win.height * fy });
        }
        else {
            // Any other count: rows, a little lower than usual (.17 to .66 instead of .72).
            nodes = rowNodes(win, onPage.size(), true, false);
            float low = win.height * .17f;
            for (auto& n : nodes) n.y = low + (n.y - low) * (.49f / .55f) + base;
        }
        for (size_t k = 0; k < onPage.size() && k < nodes.size(); k++) {
            size_t i = onPage[k];
            if (out.nodes.size() <= i) out.nodes.resize(i + 1);
            out.nodes[i] = nodes[k];
        }
    }
    // One smooth road through every chapter in order (the map draws a spline through these
    // points). Every stretch between two chapters bows out into a gentle arc, the side
    // alternating, so the road flows in S-curves instead of running straight from node to node.
    // Rows (other chapter counts) still need their U-turns where the road doubles back.
    auto arc = [&](CCPoint a, CCPoint b, size_t i) {
        CCPoint d = b - a;
        float len = std::max(d.getLength(), 1.f);
        float bow = std::clamp(len * .22f, 14.f, 48.f) * (i % 2 ? 1.f : -1.f);
        CCPoint mid = (a + b) / 2 + CCPoint { -d.y / len, d.x / len } * bow;
        mid.x = std::clamp(mid.x, 24.f, win.width - 52.f); // clear of the page arrows
        return mid;
    };
    for (size_t i = 0; i < out.nodes.size(); i++) {
        out.road.push_back({ out.nodes[i], i });
        if (i + 1 == out.nodes.size()) break;
        auto a = out.nodes[i], b = out.nodes[i + 1];
        bool doublesBack = b.y < a.y || (std::abs(a.y - b.y) > 30.f && std::abs(a.x - b.x) < 60.f);
        if (doublesBack && c.chapters[i + 1].page == c.chapters[i].page) addUTurn(out.road, a, b, i, center);
        else out.road.push_back({ arc(a, b, i), i });
    }
    return out;
}

}
