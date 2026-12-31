#pragma once

namespace PocketUi {
constexpr int Width = 240;
constexpr int Height = 135;
constexpr int BodyTop = 20;
constexpr int FooterTop = 120;
constexpr int MainRows = 4;
constexpr int MainColumns = 2;
constexpr int MainItems = MainRows * MainColumns;
struct Rect { int x, y, w, h; };

// Column-major order preserves the pre-grid up/down menu sequence.
inline Rect mainTile(int item) {
    return {4 + (item / MainRows) * 118, 23 + (item % MainRows) * 24, 114, 21};
}
inline Rect sectionRow(int visibleRow) {
    return {4, 23 + visibleRow * 19, 232, 17};
}
inline int moveMain(int item, int step) {
    return (item + step + MainItems) % MainItems;
}
inline int otherColumn(int item) {
    return (item + MainRows) % MainItems;
}
inline bool inBody(Rect r) {
    return r.x >= 0 && r.y >= BodyTop && r.w > 0 && r.h > 0 &&
           r.x + r.w <= Width && r.y + r.h <= FooterTop;
}
inline bool overlaps(Rect a, Rect b) {
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

// Do not assume an odd rotation is landscape. Preserve the board library's
// native orientation if already correct; otherwise search the four rotations.
template <typename Display> bool isLandscape(Display &d) {
    return d.width() == Width && d.height() == Height;
}
template <typename Display> bool ensureLandscape(Display &d) {
    if (isLandscape(d)) return true;
    for (int rotation = 0; rotation < 4; ++rotation) {
        d.setRotation(rotation);
        if (isLandscape(d)) return true;
    }
    return false;
}
template <typename Display> bool flipLandscape(Display &d) {
    if (!isLandscape(d)) return false;
    const auto old = d.getRotation();
    d.setRotation((old + 2) % 4);
    if (isLandscape(d)) return true;
    d.setRotation(old);
    return false;
}
}
