#include "WindowManager.h"

#include <algorithm>
#include <cmath>

namespace ECSEngine {

// creates the window, with the camera centered on world (0, 0) at 1 world unit per pixel
WindowManager::WindowManager(unsigned int width, unsigned int height, const std::string& title)
    : mWindow(std::make_shared<sf::RenderWindow>(sf::VideoMode({width, height}), title,
                                                 sf::Style::Titlebar | sf::Style::Close)) {
    InitCamera();
    // all movement is per frame, so cap the frame rate to keep game speed the same on every machine
    mWindow->setFramerateLimit(60);
}

// shares a window that already exists; the frame rate limit was set when it was created
WindowManager::WindowManager(std::shared_ptr<sf::RenderWindow> window)
    : mWindow(std::move(window)) {
    InitCamera();
}

void WindowManager::InitCamera() {
    mWorldCenter = Point2D(0, 0);
    mWorldUnitsPerPixel = 1.f;
}

// the shared_ptr keeps the window alive for as long as someone holds it
std::shared_ptr<sf::RenderWindow> WindowManager::GetWindow() const { return mWindow; }

// the part of the world the window currently shows, in world coordinates
Rect WindowManager::GetWindowBounds() const {
    return WindowToWorld(
        Rect{Point2D(0, 0), (float)mWindow->getSize().x, (float)mWindow->getSize().y});
}

// draws a filled rectangle given in world coordinates
void WindowManager::DebugDrawRect(const Rect& r, int red, int green, int blue, int alpha) {
    Rect wr = WorldToWindow(r);
    sf::RectangleShape shape({wr.width, wr.height});
    shape.setPosition({wr.topLeft.x, wr.topLeft.y});
    shape.setFillColor(sf::Color(red, green, blue, alpha));
    mWindow->draw(shape);
}

// draws only the outline of a rectangle given in world coordinates
void WindowManager::DebugFrameRect(const Rect& r, int red, int green, int blue, int alpha) {
    Rect wr = WorldToWindow(r);
    sf::RectangleShape shape({wr.width, wr.height});
    shape.setPosition({wr.topLeft.x, wr.topLeft.y});
    shape.setFillColor(sf::Color::Transparent);
    shape.setOutlineColor(sf::Color(red, green, blue, alpha));
    shape.setOutlineThickness(1.f);
    mWindow->draw(shape);
}

// window rect -> world rect: convert the corner, then scale the size up to world units
Rect WindowManager::WindowToWorld(const Rect& rect) const {
    Point2D tl = WindowToWorld(rect.topLeft);
    return Rect{tl, rect.width * mWorldUnitsPerPixel, rect.height * mWorldUnitsPerPixel};
}

// window point -> world point
// the window center shows mWorldCenter, so measure from the window center,
// scale pixels to world units, then add the world center
Point2D WindowManager::WindowToWorld(const Point2D& pt) const {
    float halfW = mWindow->getSize().x / 2.f, halfH = mWindow->getSize().y / 2.f;
    return Point2D((pt.x - halfW) * mWorldUnitsPerPixel + mWorldCenter.x,
                   (pt.y - halfH) * mWorldUnitsPerPixel + mWorldCenter.y);
}

// how much a layer is squeezed relative to the gameplay layer (128)
float WindowManager::Parallax(int layer) const {
    layer = std::clamp(layer, 0, 255);
    return std::pow(1.03f, static_cast<float>(128 - layer));
}

// world rect -> window rect on a parallax layer
// the size shrinks by the same factor, so tiled backgrounds stay edge to edge
Rect WindowManager::WorldToWindow(const Rect& rect, int layer) const {
    float scale = mWorldUnitsPerPixel * Parallax(layer);
    return Rect{WorldToWindow(rect.topLeft, layer), rect.width / scale, rect.height / scale};
}

// world point -> window point on a parallax layer
Point2D WindowManager::WorldToWindow(const Point2D& pt, int layer) const {
    float halfW = mWindow->getSize().x / 2.f, halfH = mWindow->getSize().y / 2.f;
    float scale = mWorldUnitsPerPixel * Parallax(layer);
    return Point2D((pt.x - mWorldCenter.x) / scale + halfW,
                   (pt.y - mWorldCenter.y) / scale + halfH);
}

// world rect -> window rect: convert the corner, then scale the size down to pixels
Rect WindowManager::WorldToWindow(const Rect& rect) const {
    Point2D tl = WorldToWindow(rect.topLeft);
    return Rect{tl, rect.width / mWorldUnitsPerPixel, rect.height / mWorldUnitsPerPixel};
}

// world point -> window point (the reverse of WindowToWorld)
// measure from the world center, scale world units to pixels, then add the window center
Point2D WindowManager::WorldToWindow(const Point2D& pt) const {
    float halfW = mWindow->getSize().x / 2.f, halfH = mWindow->getSize().y / 2.f;
    return Point2D((pt.x - mWorldCenter.x) / mWorldUnitsPerPixel + halfW,
                   (pt.y - mWorldCenter.y) / mWorldUnitsPerPixel + halfH);
}

// moves the camera so that worldPt is shown at screenPt (scale stays the same)
void WindowManager::SetCamera(const Point2D& worldPt, const Point2D& screenPt) {
    // find what world point is under screenPt now, then shift the center by the difference
    Point2D currentWorldAtScreenPt = WindowToWorld(screenPt);
    mWorldCenter.x += worldPt.x - currentWorldAtScreenPt.x;
    mWorldCenter.y += worldPt.y - currentWorldAtScreenPt.y;
}

Point2D WindowManager::GetWorldCenter() const { return mWorldCenter; }

float WindowManager::GetWorldScale() const { return mWorldUnitsPerPixel; }

// the world point shown at the center of the window
void WindowManager::SetWorldCenter(const Point2D& worldCenter) { mWorldCenter = worldCenter; }

// world units per pixel: bigger values zoom out, smaller values zoom in
void WindowManager::SetWorldScale(float worldUnitsPerPixel) {
    mWorldUnitsPerPixel = worldUnitsPerPixel;
}

// makes the window show the given world rectangle
void WindowManager::SetWorldRect(const Rect& worldCameraRect) {
    // use the larger of the two ratios so the whole rect fits (the other axis shows extra)
    mWorldUnitsPerPixel = std::max(worldCameraRect.width / mWindow->getSize().x,
                                   worldCameraRect.height / mWindow->getSize().y);
    // center the camera on the middle of the rect
    mWorldCenter = Point2D(worldCameraRect.topLeft.x + worldCameraRect.width / 2.f,
                           worldCameraRect.topLeft.y + worldCameraRect.height / 2.f);
}

// converts a single length (not a position) between window pixels and world units
float WindowManager::WindowToWorld(float x) const { return x * mWorldUnitsPerPixel; }

float WindowManager::WorldToWindow(float x) const { return x / mWorldUnitsPerPixel; }

}  // namespace ECSEngine
