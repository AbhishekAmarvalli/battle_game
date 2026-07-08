/**
 * sprite_gif.hpp
 * -----------------------------------------------------------------
 * Drop-in replacement for the procedural SpriteRenderer.
 * Loads animated GIFs per character per action (idle/attack/hit/death)
 * using GDI+ and plays them back with correct per-frame timing.
 *
 * Folder layout expected (relative to the .exe, or pass an absolute path):
 *   assets/hero/idle.gif    assets/hero/attack.gif
 *   assets/hero/hit.gif     assets/hero/death.gif
 *   assets/goblin/idle.gif  ... etc
 *   assets/knight/...
 *   assets/boss/...
 *
 * Link with: -lgdiplus
 * Call GdiplusInit::init() once at program start (WinMain) and
 * GdiplusInit::shutdown() once at exit.
 * -----------------------------------------------------------------
 */
#pragma once
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define GDIPVER 0x0110

#include <windows.h>
#include <objidl.h>   // PROPID, GUID_NULL, IStream — stripped out by WIN32_LEAN_AND_MEAN otherwise
#include <gdiplus.h>
#include <string>
#include <unordered_map>
#include <vector>
#include <memory>
#include <algorithm>

#pragma comment(lib, "gdiplus.lib")

// ─────────────────────────────────────────────
//  GDI+ lifecycle (call once from WinMain)
// ─────────────────────────────────────────────
struct GdiplusInit {
    static ULONG_PTR token;
    static void init() {
        Gdiplus::GdiplusStartupInput input;
        Gdiplus::GdiplusStartup(&token, &input, nullptr);
    }
    static void shutdown() {
        Gdiplus::GdiplusShutdown(token);
    }
};
inline ULONG_PTR GdiplusInit::token = 0;

// ─────────────────────────────────────────────
//  GifClip: one loaded multi-frame GIF with timing
// ─────────────────────────────────────────────
class GifClip {
public:
    bool load(const std::wstring& path) {
        image = std::make_unique<Gdiplus::Image>(path.c_str());
        if (!image || image->GetLastStatus() != Gdiplus::Ok) {
            image.reset();
            return false;
        }

        UINT count = image->GetFrameDimensionsCount();
        if (count == 0) { frameCount = 1; delaysMs = { 100 }; return true; }

        GUID dimensionIDs[1];
        image->GetFrameDimensionsList(dimensionIDs, 1);
        frameCount = image->GetFrameCount(&dimensionIDs[0]);
        if (frameCount == 0) frameCount = 1;
        dimensionId = dimensionIDs[0];

        // Read per-frame delay times (in 1/100 sec units) from property item
        delaysMs.assign(frameCount, 100);
        UINT propSize = image->GetPropertyItemSize(PropertyTagFrameDelay);
        if (propSize > 0) {
            std::vector<BYTE> buf(propSize);
            Gdiplus::PropertyItem* item = reinterpret_cast<Gdiplus::PropertyItem*>(buf.data());
            if (image->GetPropertyItem(PropertyTagFrameDelay, propSize, item) == Gdiplus::Ok) {
                UINT n = item->length / sizeof(UINT32);
                UINT32* raw = reinterpret_cast<UINT32*>(item->value);
                for (UINT i = 0; i < n && i < frameCount; ++i) {
                    UINT ms = raw[i] * 10; // GIF delay units are 1/100s -> ms
                    delaysMs[i] = (ms == 0) ? 80 : ms; // guard against 0-delay frames
                }
            }
        }
        return true;
    }

    bool valid() const { return image != nullptr; }
    UINT getFrameCount() const { return frameCount; }
    UINT getDelayMs(UINT frame) const {
        if (delaysMs.empty()) return 100;
        return delaysMs[frame % delaysMs.size()];
    }

    // Selects the active frame inside the underlying Image object.
    void selectFrame(UINT frame) {
        if (!image || frameCount <= 1) return;
        image->SelectActiveFrame(&dimensionId, frame % frameCount);
    }

    Gdiplus::Image* get() const { return image.get(); }

private:
    std::unique_ptr<Gdiplus::Image> image;
    GUID dimensionId = { 0 };
    UINT frameCount = 1;
    std::vector<UINT> delaysMs;
};

// ─────────────────────────────────────────────
//  AnimAction: mirrors AnimPhase (IDLE/ATTACKING/HIT/DEAD)
// ─────────────────────────────────────────────
enum class AnimAction { IDLE, ATTACK, HIT, DEATH };

inline const wchar_t* animActionFile(AnimAction a) {
    switch (a) {
        case AnimAction::IDLE:   return L"idle.gif";
        case AnimAction::ATTACK: return L"attack.gif";
        case AnimAction::HIT:    return L"hit.gif";
        case AnimAction::DEATH:  return L"death.gif";
    }
    return L"idle.gif";
}

// ─────────────────────────────────────────────
//  CharacterSprite: holds all 4 clips for one character
//  and plays back the correct one based on current phase.
// ─────────────────────────────────────────────
class CharacterSprite {
public:
    // folder e.g. L"assets/hero"
    bool loadAll(const std::wstring& folder) {
        bool ok = true;
        ok &= clips[(int)AnimAction::IDLE].load(folder + L"\\idle.gif");
        ok &= clips[(int)AnimAction::ATTACK].load(folder + L"\\attack.gif");
        ok &= clips[(int)AnimAction::HIT].load(folder + L"\\hit.gif");
        ok &= clips[(int)AnimAction::DEATH].load(folder + L"\\death.gif");
        loadedOk = ok;
        return ok;
    }

    bool isLoaded() const { return loadedOk; }

    // Call every tick (~33ms per your WM_TIMER) with elapsed ms.
    // action: which clip should be playing right now.
    // Returns true once a non-looping clip (ATTACK/HIT/DEATH) has finished.
    bool update(AnimAction action, int elapsedMs) {
        if (action != currentAction) {
            currentAction = action;
            frameIndex = 0;
            accumMs = 0;
            finished = false;
        }
        GifClip& clip = clips[(int)currentAction];
        if (!clip.valid() || clip.getFrameCount() <= 1) return finished;

        accumMs += elapsedMs;
        UINT delay = clip.getDelayMs(frameIndex);
        while (accumMs >= (int)delay) {
            accumMs -= (int)delay;
            ++frameIndex;
            bool loop = (currentAction == AnimAction::IDLE);
            if (frameIndex >= clip.getFrameCount()) {
                if (loop) {
                    frameIndex = 0;
                } else {
                    frameIndex = clip.getFrameCount() - 1; // hold last frame
                    finished = true;
                    break;
                }
            }
            delay = clip.getDelayMs(frameIndex);
        }
        return finished;
    }

    // Draw at (x,y) scaled to (w,h). Flip horizontally if facingLeft.
    void draw(Gdiplus::Graphics& g, int x, int y, int w, int h, bool facingLeft = false) const {
        const GifClip& clip = clips[(int)currentAction];
        if (!clip.valid()) return;
        const_cast<GifClip&>(clip).selectFrame(frameIndex);

        g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor); // keep pixel-art crisp
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

        if (facingLeft) {
            Gdiplus::GraphicsState state = g.Save();
            g.TranslateTransform((Gdiplus::REAL)(x + w), (Gdiplus::REAL)y);
            g.ScaleTransform(-1.0f, 1.0f);
            g.DrawImage(clip.get(), 0, 0, w, h);
            g.Restore(state);
        } else {
            g.DrawImage(clip.get(), x, y, w, h);
        }
    }

    bool isFinished() const { return finished; }

private:
    GifClip clips[4];
    AnimAction currentAction = AnimAction::IDLE;
    UINT frameIndex = 0;
    int accumMs = 0;
    bool finished = false;
    bool loadedOk = false;
};

// ─────────────────────────────────────────────
//  StaticImage: single PNG, loaded once, drawn stretched
//  to any rectangle (used for full-screen scene backdrops
//  and small result icons like won.png).
// ─────────────────────────────────────────────
class StaticImage {
public:
    bool load(const std::wstring& path) {
        image = std::make_unique<Gdiplus::Image>(path.c_str());
        return image && image->GetLastStatus() == Gdiplus::Ok;
    }
    bool valid() const { return image != nullptr; }
    Gdiplus::Image* get() const { return image.get(); }
private:
    std::unique_ptr<Gdiplus::Image> image;
};

// ─────────────────────────────────────────────
//  BackdropRenderer: draws a full-scene PNG stretched to the
//  window, with a subtle "alive" bob + an attack/hit punch-zoom.
//  Since the whole image is one baked scene (no separate sprite),
//  motion is expressed as a gentle scale/translate on the WHOLE
//  frame rather than moving a character independently.
// ─────────────────────────────────────────────
class BackdropRenderer {
public:
    void update(AnimAction action, int elapsedMs) {
        timeMs += elapsedMs;
        if (action != lastAction) {
            lastAction = action;
            if (action == AnimAction::ATTACK || action == AnimAction::HIT) {
                punchTimer = 220;
            }
        }
        if (punchTimer > 0) punchTimer = std::max(0, punchTimer - elapsedMs);
    }

    void draw(Gdiplus::Graphics& g, const StaticImage& img, int x, int y, int w, int h) const {
        if (!img.valid()) return;

        float breathe = 1.0f + 0.012f * sinf(timeMs * 0.0015f);
        float punch   = 1.0f + 0.05f * (punchTimer / 220.0f);
        float scale   = breathe * punch;

        float cx = x + w / 2.0f;
        float cy = y + h / 2.0f;

        Gdiplus::GraphicsState state = g.Save();
        g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
        g.TranslateTransform(cx, cy);
        g.ScaleTransform(scale, scale);
        g.TranslateTransform(-cx, -cy);
        g.DrawImage(img.get(), x, y, w, h);
        g.Restore(state);
    }

private:
    int timeMs = 0;
    int punchTimer = 0;
    AnimAction lastAction = AnimAction::IDLE;
};

// ─────────────────────────────────────────────
//  SceneBank: loads full-scene PNGs once, shared across the game.
//  Keys expected: "hero", "goblin", "knight", "boss", "won"
// ─────────────────────────────────────────────
class SceneBank {
public:
    static SceneBank& instance() { static SceneBank b; return b; }

    StaticImage& get(const std::wstring& key, const std::wstring& baseFolder = L"assets") {
        auto it = images.find(key);
        if (it != images.end()) return *it->second;
        auto img = std::make_unique<StaticImage>();
        img->load(baseFolder + L"\\" + key + L".png");
        auto& ref = *img;
        images[key] = std::move(img);
        return ref;
    }
private:
    std::unordered_map<std::wstring, std::unique_ptr<StaticImage>> images;
};

// ─────────────────────────────────────────────
//  SpriteBank: loads each character folder once, shared across
//  the game (avoids re-decoding GIFs on every battle).
// ─────────────────────────────────────────────
class SpriteBank {
public:
    static SpriteBank& instance() {
        static SpriteBank bank;
        return bank;
    }

    // key examples: "hero", "goblin", "knight", "boss"
    CharacterSprite& get(const std::wstring& key, const std::wstring& baseFolder = L"assets") {
        auto it = sprites.find(key);
        if (it != sprites.end()) return *it->second;

        auto sprite = std::make_unique<CharacterSprite>();
        sprite->loadAll(baseFolder + L"\\" + key);
        auto& ref = *sprite;
        sprites[key] = std::move(sprite);
        return ref;
    }

private:
    std::unordered_map<std::wstring, std::unique_ptr<CharacterSprite>> sprites;
};
