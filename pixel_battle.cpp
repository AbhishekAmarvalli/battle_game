/**
 * PixelBattle Arena - A Visual Turn-Based RPG
 * Built with Windows GDI for rendering pixel art
 * Full OOP: Inheritance, Polymorphism, Encapsulation, Abstraction, Factory Pattern
 *
 * Sprites redesigned to match reference pixel art:
 *   main_c.png  -> Dark Swordsman (Hero) - black/gold armor, greatsword, dark cape
 *   noob.jfif   -> Grey Goblin (Newbie enemy) - small grey creature
 *   medium.png  -> Death Knight (Medium enemy) - skeleton knight on horseback
 *   final_boss.png -> Void Reaver (Boss) - purple demonic armored figure
 *
 * Compile:
 *   g++ -O2 -std=c++17 pixel_battle.cpp -o pixel_battle.exe -mwindows
 */

#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <string>
#include <memory>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <fstream>
#include <sstream>
#include <functional>
#include <algorithm>

// ─────────────────────────────────────────────
//  CONSTANTS & ENUMS
// ─────────────────────────────────────────────
constexpr int WINDOW_W  = 900;
constexpr int WINDOW_H  = 600;
constexpr int SCALE     = 4;    // Upscale factor for pixel art

enum class GameState   { MAIN_MENU, MODE_SELECT, BATTLE, WIN, LOSE };
enum class BattleAction{ NONE, ATTACK, DEFEND, SPECIAL, HEAL, QUIT };
enum class AnimPhase   { IDLE, ATTACKING, HIT, DEAD };

// ─────────────────────────────────────────────
//  COLOR PALETTE  (Dark Fantasy / Berserk-inspired)
// ─────────────────────────────────────────────
namespace Palette {
    // Background / environment
    constexpr COLORREF BG_DARK      = RGB(12, 8, 28);
    constexpr COLORREF BG_MID       = RGB(30, 18, 55);
    constexpr COLORREF GROUND       = RGB(28, 55, 22);
    constexpr COLORREF GROUND_DARK  = RGB(18, 40, 14);
    constexpr COLORREF GROUND_LINE  = RGB(22, 45, 18);
    constexpr COLORREF SKY_PURPLE   = RGB(50, 25, 80);
    constexpr COLORREF CLOUD_PINK   = RGB(130, 50, 100);
    constexpr COLORREF CLOUD_PURPLE = RGB(80, 40, 90);
    constexpr COLORREF MOUNTAIN     = RGB(35, 20, 60);
    constexpr COLORREF MOON_GLOW    = RGB(200, 220, 240);
    constexpr COLORREF MOON_BODY    = RGB(220, 235, 245);
    constexpr COLORREF SUNSET_ORANGE= RGB(200, 120, 40);

    // Hero (Dark Swordsman) - based on main_c.png
    constexpr COLORREF HERO_ARMOR   = RGB(30, 25, 20);       // Black armor
    constexpr COLORREF HERO_GOLD    = RGB(180, 155, 50);      // Gold trim
    constexpr COLORREF HERO_SKIN    = RGB(210, 175, 130);     // Skin tone
    constexpr COLORREF HERO_HAIR    = RGB(25, 20, 15);        // Dark spiky hair
    constexpr COLORREF HERO_CAPE    = RGB(60, 20, 30);        // Dark red/maroon cape
    constexpr COLORREF HERO_CAPE_DARK= RGB(35, 12, 20);       // Cape shadow
    constexpr COLORREF HERO_SWORD   = RGB(50, 45, 40);        // Dark greatsword blade
    constexpr COLORREF HERO_SWORD_EDGE= RGB(180, 190, 200);   // Sword edge highlight
    constexpr COLORREF HERO_BOOT    = RGB(100, 60, 30);       // Brown boots
    constexpr COLORREF HERO_BELT    = RGB(90, 55, 25);        // Leather belt

    // Goblin (Noob enemy) - based on noob.jfif
    constexpr COLORREF GOBLIN_BODY  = RGB(80, 75, 65);        // Grey body
    constexpr COLORREF GOBLIN_DARK  = RGB(55, 50, 45);        // Darker grey
    constexpr COLORREF GOBLIN_LIGHT = RGB(110, 100, 90);      // Lighter grey
    constexpr COLORREF GOBLIN_EYE   = RGB(200, 200, 180);     // Pale eyes
    constexpr COLORREF GOBLIN_PUPIL = RGB(30, 30, 25);        // Dark pupil

    // Death Knight (Medium enemy) - based on medium.png
    constexpr COLORREF KNIGHT_ARMOR = RGB(160, 160, 170);     // Silver armor
    constexpr COLORREF KNIGHT_DARK  = RGB(100, 95, 105);      // Dark silver
    constexpr COLORREF KNIGHT_BONE  = RGB(200, 195, 180);     // Bone white
    constexpr COLORREF KNIGHT_EYE   = RGB(220, 40, 20);       // Red eye glow
    constexpr COLORREF KNIGHT_SWORD = RGB(180, 185, 190);     // Silver sword
    constexpr COLORREF KNIGHT_GOLD  = RGB(180, 155, 40);      // Gold accents
    constexpr COLORREF HORSE_BODY   = RGB(40, 35, 30);        // Dark horse
    constexpr COLORREF HORSE_GRAY   = RGB(70, 65, 60);        // Horse mid tone
    constexpr COLORREF HORSE_TATTER = RGB(60, 30, 20);        // Tattered cloth
    constexpr COLORREF HORSE_EYE    = RGB(200, 30, 20);       // Horse red eye

    // Void Reaver / Boss - based on final_boss.png
    constexpr COLORREF BOSS_BODY    = RGB(90, 40, 130);        // Purple body armor
    constexpr COLORREF BOSS_DARK    = RGB(50, 20, 80);         // Dark purple
    constexpr COLORREF BOSS_LIGHT   = RGB(130, 70, 170);       // Light purple
    constexpr COLORREF BOSS_CAPE    = RGB(30, 12, 50);         // Very dark cape
    constexpr COLORREF BOSS_EYE     = RGB(255, 50, 30);        // Red glowing eye
    constexpr COLORREF BOSS_GLOW    = RGB(180, 80, 255);       // Purple energy glow
    constexpr COLORREF BOSS_SKIN    = RGB(140, 90, 160);       // Exposed skin purple

    // HUD
    constexpr COLORREF HP_RED       = RGB(220, 50, 50);
    constexpr COLORREF HP_GREEN     = RGB(50, 220, 80);
    constexpr COLORREF HP_YELLOW    = RGB(220, 200, 50);
    constexpr COLORREF HP_BG        = RGB(40, 40, 40);
    constexpr COLORREF WHITE        = RGB(255, 255, 255);
    constexpr COLORREF GOLD         = RGB(255, 215, 0);
    constexpr COLORREF SHADOW       = RGB(0, 0, 0);

    // Particles
    constexpr COLORREF PARTICLE_HIT = RGB(255, 100, 40);
    constexpr COLORREF PARTICLE_HEAL= RGB(100, 255, 150);
    constexpr COLORREF PARTICLE_SPEC= RGB(200, 100, 255);
    constexpr COLORREF PARTICLE_BLOOD= RGB(180, 20, 20);

    // UI
    constexpr COLORREF BTN_NORMAL   = RGB(30, 18, 55);
    constexpr COLORREF BTN_HOVER    = RGB(55, 35, 90);
    constexpr COLORREF BTN_BORDER   = RGB(100, 60, 140);
    constexpr COLORREF BTN_TEXT     = RGB(220, 210, 240);
    constexpr COLORREF LOG_BG       = RGB(12, 8, 28);
    constexpr COLORREF LOG_BORDER   = RGB(60, 35, 90);
}

// ─────────────────────────────────────────────
//  DRAWING CONTEXT HELPER
// ─────────────────────────────────────────────
struct Ctx {
    HDC hdc;

    void fillRect(int x, int y, int w, int h, COLORREF c) const {
        HBRUSH br = CreateSolidBrush(c);
        RECT r = { x, y, x + w, y + h };
        FillRect(hdc, &r, br);
        DeleteObject(br);
    }

    void drawText(int x, int y, const std::wstring& txt, COLORREF col,
                  int fontSize = 16, bool bold = false) const {
        HFONT font = CreateFontW(fontSize, 0, 0, 0,
                                 bold ? FW_BOLD : FW_NORMAL,
                                 FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                 CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 DEFAULT_PITCH | FF_DONTCARE, L"Consolas");
        HFONT old = (HFONT)SelectObject(hdc, font);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, col);
        TextOutW(hdc, x, y, txt.c_str(), (int)txt.size());
        SelectObject(hdc, old);
        DeleteObject(font);
    }

    void drawTextCentered(int cx, int y, const std::wstring& txt, COLORREF col,
                          int fontSize = 16, bool bold = false) const {
        HFONT font = CreateFontW(fontSize, 0, 0, 0,
                                 bold ? FW_BOLD : FW_NORMAL,
                                 FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                 CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 DEFAULT_PITCH | FF_DONTCARE, L"Consolas");
        HFONT old = (HFONT)SelectObject(hdc, font);
        SIZE sz;
        GetTextExtentPoint32W(hdc, txt.c_str(), (int)txt.size(), &sz);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, col);
        TextOutW(hdc, cx - sz.cx / 2, y, txt.c_str(), (int)txt.size());
        SelectObject(hdc, old);
        DeleteObject(font);
    }

    void drawRect(int x, int y, int w, int h, COLORREF col, int thickness = 2) const {
        fillRect(x, y, w, thickness, col);
        fillRect(x, y + h - thickness, w, thickness, col);
        fillRect(x, y, thickness, h, col);
        fillRect(x + w - thickness, y, thickness, h, col);
    }

    void roundRect(int x, int y, int w, int h, COLORREF fill, COLORREF border) const {
        HBRUSH br  = CreateSolidBrush(fill);
        HPEN   pen = CreatePen(PS_SOLID, 2, border);
        HBRUSH oldbr  = (HBRUSH)SelectObject(hdc, br);
        HPEN   oldpen = (HPEN)SelectObject(hdc, pen);
        ::RoundRect(hdc, x, y, x + w, y + h, 14, 14);
        SelectObject(hdc, oldbr);
        SelectObject(hdc, oldpen);
        DeleteObject(br);
        DeleteObject(pen);
    }
};

// ─────────────────────────────────────────────
//  PARTICLE SYSTEM (Encapsulation example)
// ─────────────────────────────────────────────
struct Particle {
    float x = 0, y = 0, vx = 0, vy = 0;
    float life = 0, maxLife = 1;
    COLORREF color = RGB(255,255,255);
    int size = 4;
    bool active = false;
};

class ParticleSystem {
    std::vector<Particle> pool;
public:
    ParticleSystem() : pool(200) {}

    void emit(float cx, float cy, COLORREF col, int count, float speed = 3.f) {
        int spawned = 0;
        for (auto& p : pool) {
            if (!p.active && spawned < count) {
                float angle = (float)(rand() % 628) / 100.f;
                float sp    = speed * (0.5f + (float)(rand() % 100) / 100.f);
                p.x = cx; p.y = cy;
                p.vx = cosf(angle) * sp;
                p.vy = sinf(angle) * sp - 2.f;
                p.life = p.maxLife = 0.6f + (float)(rand() % 40) / 100.f;
                p.color = col;
                p.size  = 3 + rand() % 5;
                p.active = true;
                ++spawned;
            }
        }
    }

    void update(float dt) {
        for (auto& p : pool) {
            if (!p.active) continue;
            p.x += p.vx; p.y += p.vy;
            p.vy += 0.2f;
            p.life -= dt;
            if (p.life <= 0) p.active = false;
        }
    }

    void draw(const Ctx& ctx) const {
        for (const auto& p : pool) {
            if (!p.active) continue;
            float alpha = p.life / p.maxLife;
            int a = (int)(alpha * 255);
            int r = GetRValue(p.color) * a / 255;
            int g = GetGValue(p.color) * a / 255;
            int b = GetBValue(p.color) * a / 255;
            ctx.fillRect((int)p.x - p.size/2, (int)p.y - p.size/2,
                          p.size, p.size, RGB(r,g,b));
        }
    }
};

// ─────────────────────────────────────────────
//  SPRITE RENDERER  (Pixel art drawn with GDI rectangles)
//  All sprites redesigned to match reference PNG images
// ─────────────────────────────────────────────
class SpriteRenderer {
public:
    // ── Dark Swordsman Hero (based on main_c.png) ──
    // A muscular warrior in black armor with gold trim,
    // dark spiky hair, maroon cape, massive greatsword
    static void drawHero(const Ctx& ctx, int ox, int oy,
                         int S, AnimPhase phase, int frame) {
        int bob = 0;
        if (phase == AnimPhase::IDLE) bob = (frame / 12) % 2;
        int dy = oy + bob;

        // ── Cape (behind body, flowing) ──
        int capeWave = (int)(sinf(frame * 0.08f) * S);
        for (int row = 3; row < 16; ++row) {
            int cw = 3 + (row > 8 ? (row - 8) : 0);
            int cx = ox + 1*S - (row > 10 ? (row-10)*S/2 : 0) + capeWave/2;
            ctx.fillRect(cx, dy + row*S, cw*S, S, Palette::HERO_CAPE);
        }
        // Cape shadow edge
        for (int row = 10; row < 16; ++row) {
            ctx.fillRect(ox - S + capeWave/2, dy + row*S, S, S, Palette::HERO_CAPE_DARK);
        }

        // ── Spiky Hair (dark, Guts-style) ──
        ctx.fillRect(ox + 3*S, dy - 3*S, 7*S, 2*S, Palette::HERO_HAIR);
        ctx.fillRect(ox + 2*S, dy - 2*S, 9*S, S, Palette::HERO_HAIR);
        // Spikes going up
        ctx.fillRect(ox + 4*S, dy - 5*S, S, 2*S, Palette::HERO_HAIR);
        ctx.fillRect(ox + 6*S, dy - 4*S, S, S, Palette::HERO_HAIR);
        ctx.fillRect(ox + 8*S, dy - 4*S, S, S, Palette::HERO_HAIR);
        ctx.fillRect(ox + 9*S, dy - 3*S, S, S, Palette::HERO_HAIR);
        ctx.fillRect(ox + 3*S, dy - 4*S, S, S, Palette::HERO_HAIR);

        // ── Head (skin) ──
        ctx.fillRect(ox + 3*S, dy - S, 7*S, 5*S, Palette::HERO_SKIN);

        // ── Face details ──
        // Eyes (fierce)
        ctx.fillRect(ox + 4*S, dy + S, S, S, RGB(20, 15, 10));
        ctx.fillRect(ox + 8*S, dy + S, S, S, RGB(20, 15, 10));
        // Eyebrows (angry)
        ctx.fillRect(ox + 4*S, dy, 2*S, S, Palette::HERO_HAIR);
        ctx.fillRect(ox + 7*S, dy, 2*S, S, Palette::HERO_HAIR);
        // Mouth (stern)
        ctx.fillRect(ox + 5*S, dy + 3*S, 3*S, S, RGB(160, 120, 90));

        // ── Neck ──
        ctx.fillRect(ox + 5*S, dy + 4*S, 3*S, S, Palette::HERO_SKIN);

        // ── Body Armor (black with gold trim) ──
        ctx.fillRect(ox + 3*S, dy + 5*S, 7*S, 7*S, Palette::HERO_ARMOR);
        // Gold trim lines on armor
        ctx.fillRect(ox + 3*S, dy + 5*S, 7*S, S, Palette::HERO_GOLD);    // Top trim
        ctx.fillRect(ox + 6*S, dy + 6*S, S, 6*S, Palette::HERO_GOLD);     // Center line
        ctx.fillRect(ox + 3*S, dy + 8*S, 7*S, S, Palette::HERO_GOLD);    // Mid trim
        ctx.fillRect(ox + 3*S, dy + 11*S, 7*S, S, Palette::HERO_GOLD);   // Bottom trim

        // ── Shoulder pads (large, dark with gold) ──
        ctx.fillRect(ox + S, dy + 5*S, 3*S, 3*S, Palette::HERO_ARMOR);
        ctx.fillRect(ox + 9*S, dy + 5*S, 3*S, 3*S, Palette::HERO_ARMOR);
        ctx.fillRect(ox + S, dy + 5*S, 3*S, S, Palette::HERO_GOLD);
        ctx.fillRect(ox + 9*S, dy + 5*S, 3*S, S, Palette::HERO_GOLD);

        // ── Arms ──
        int armOff = (phase == AnimPhase::ATTACKING) ? -3*S : 0;

        // Left arm (shield side)
        ctx.fillRect(ox + S, dy + 8*S, 2*S, 5*S, Palette::HERO_ARMOR);
        ctx.fillRect(ox, dy + 10*S, 2*S, 3*S, Palette::HERO_SKIN);

        // Right arm (sword arm)
        ctx.fillRect(ox + 10*S, dy + 8*S + armOff, 2*S, 5*S, Palette::HERO_ARMOR);
        ctx.fillRect(ox + 11*S, dy + 12*S + armOff, S, 2*S, Palette::HERO_SKIN);

        // ── GREATSWORD (massive, dark blade with bright edge) ──
        if (phase == AnimPhase::ATTACKING) {
            // Sword swinging forward - horizontal slash
            ctx.fillRect(ox + 10*S, dy + 2*S, 2*S, S, Palette::HERO_GOLD); // Guard
            ctx.fillRect(ox + 10*S, dy - 8*S, 2*S, 10*S, Palette::HERO_SWORD); // Blade
            ctx.fillRect(ox + 12*S, dy - 8*S, S, 10*S, Palette::HERO_SWORD_EDGE); // Edge
            ctx.fillRect(ox + 10*S, dy - 9*S, 3*S, S, Palette::HERO_SWORD_EDGE); // Tip
            // Sparkle at tip
            if (frame % 4 < 2)
                ctx.fillRect(ox + 11*S, dy - 10*S, S, S, Palette::WHITE);
        } else {
            // Sword resting on shoulder
            ctx.fillRect(ox + 10*S, dy + 4*S, 2*S, S, Palette::HERO_GOLD); // Guard
            ctx.fillRect(ox + 9*S, dy - 8*S, 2*S, 12*S, Palette::HERO_SWORD); // Blade
            ctx.fillRect(ox + 11*S, dy - 8*S, S, 12*S, Palette::HERO_SWORD_EDGE); // Edge
            ctx.fillRect(ox + 9*S, dy - 9*S, 3*S, S, Palette::HERO_SWORD_EDGE); // Tip
            // Sparkle at tip (twinkling)
            if (frame % 20 < 5)
                ctx.fillRect(ox + 10*S, dy - 10*S, S, S, Palette::WHITE);
        }

        // ── Belt ──
        ctx.fillRect(ox + 3*S, dy + 12*S, 7*S, S, Palette::HERO_BELT);

        // ── Legs (armored) ──
        int legL = 0, legR = 0;
        if (phase == AnimPhase::IDLE) {
            legL = (frame / 8) % 2 == 0 ? S : 0;
            legR = (frame / 8) % 2 == 0 ? 0 : S;
        }
        ctx.fillRect(ox + 3*S, dy + 13*S, 3*S, 5*S, Palette::HERO_ARMOR);
        ctx.fillRect(ox + 7*S, dy + 13*S, 3*S, 5*S, Palette::HERO_ARMOR);
        // Gold knee guards
        ctx.fillRect(ox + 3*S, dy + 15*S, 3*S, S, Palette::HERO_GOLD);
        ctx.fillRect(ox + 7*S, dy + 15*S, 3*S, S, Palette::HERO_GOLD);

        // ── Boots ──
        ctx.fillRect(ox + 3*S, dy + 18*S + legL, 3*S, 2*S, Palette::HERO_BOOT);
        ctx.fillRect(ox + 7*S, dy + 18*S + legR, 3*S, 2*S, Palette::HERO_BOOT);

        // ── Hit flash (red overlay) ──
        if (phase == AnimPhase::HIT && (frame % 4 < 2)) {
            HBRUSH bFlash = CreateSolidBrush(RGB(255, 60, 60));
            RECT rr = { ox - S, dy - 10*S, ox + 14*S, dy + 20*S };
            BLENDFUNCTION bf = { AC_SRC_OVER, 0, 100, 0 };
            FillRect(ctx.hdc, &rr, bFlash);
            DeleteObject(bFlash);
        }
    }

    // ── Grey Goblin (Newbie) - based on noob.jfif ──
    // A small, hunched grey creature with big pale eyes
    static void drawGoblin(const Ctx& ctx, int ox, int oy,
                           int S, AnimPhase phase, int frame) {
        int squish = 0;
        if (phase == AnimPhase::IDLE) squish = (frame / 12) % 2;
        if (phase == AnimPhase::ATTACKING) squish = -2;

        int dy = oy + squish;

        // ── Body (rounded grey blob) ──
        ctx.fillRect(ox + 3*S, dy + 3*S, 8*S, 7*S, Palette::GOBLIN_BODY);
        ctx.fillRect(ox + 2*S, dy + 5*S, 10*S, 5*S, Palette::GOBLIN_BODY);
        ctx.fillRect(ox + 4*S, dy + 2*S, 6*S, 2*S, Palette::GOBLIN_BODY);

        // ── Lighter belly ──
        ctx.fillRect(ox + 4*S, dy + 6*S, 6*S, 3*S, Palette::GOBLIN_LIGHT);

        // ── Darker back ──
        ctx.fillRect(ox + 3*S, dy + 3*S, 2*S, 4*S, Palette::GOBLIN_DARK);
        ctx.fillRect(ox + 9*S, dy + 3*S, 2*S, 4*S, Palette::GOBLIN_DARK);

        // ── Head bump ──
        ctx.fillRect(ox + 5*S, dy + S, 4*S, 2*S, Palette::GOBLIN_BODY);
        ctx.fillRect(ox + 6*S, dy, 2*S, S, Palette::GOBLIN_DARK);

        // ── Big pale eyes ──
        ctx.fillRect(ox + 4*S, dy + 3*S, 2*S, 2*S, Palette::GOBLIN_EYE);
        ctx.fillRect(ox + 8*S, dy + 3*S, 2*S, 2*S, Palette::GOBLIN_EYE);
        // Pupils
        ctx.fillRect(ox + 5*S, dy + 4*S, S, S, Palette::GOBLIN_PUPIL);
        ctx.fillRect(ox + 8*S, dy + 4*S, S, S, Palette::GOBLIN_PUPIL);
        // Eye shine
        ctx.fillRect(ox + 4*S, dy + 3*S, S, S, Palette::WHITE);
        ctx.fillRect(ox + 9*S, dy + 3*S, S, S, Palette::WHITE);

        // ── Mouth (jagged) ──
        ctx.fillRect(ox + 5*S, dy + 6*S, 4*S, S, Palette::GOBLIN_DARK);
        // Little teeth
        ctx.fillRect(ox + 6*S, dy + 6*S, S, S, Palette::GOBLIN_EYE);
        ctx.fillRect(ox + 8*S, dy + 6*S, S, S, Palette::GOBLIN_EYE);

        // ── Stubby legs ──
        int legAnim = (phase == AnimPhase::IDLE) ? (frame / 8) % 2 : 0;
        ctx.fillRect(ox + 3*S, dy + 10*S + legAnim, 3*S, 2*S, Palette::GOBLIN_DARK);
        ctx.fillRect(ox + 8*S, dy + 10*S - legAnim, 3*S, 2*S, Palette::GOBLIN_DARK);

        // ── Little arms ──
        int armOff = (phase == AnimPhase::ATTACKING) ? -S : 0;
        ctx.fillRect(ox + S, dy + 6*S + armOff, 2*S, 3*S, Palette::GOBLIN_BODY);
        ctx.fillRect(ox + 11*S, dy + 6*S + armOff, 2*S, 3*S, Palette::GOBLIN_BODY);

        // ── Tail ──
        ctx.fillRect(ox + S, dy + 9*S, 2*S, S, Palette::GOBLIN_DARK);
        ctx.fillRect(ox, dy + 8*S, S, S, Palette::GOBLIN_DARK);

        // ── Hit flash ──
        if (phase == AnimPhase::HIT && (frame % 4 < 2)) {
            HBRUSH b = CreateSolidBrush(RGB(255,100,100));
            RECT rr  = { ox, dy, ox + 14*S, dy + 13*S };
            FillRect(ctx.hdc, &rr, b);
            DeleteObject(b);
        }
    }

    // ── Death Knight on Horseback (Medium) - based on medium.png ──
    // Skeleton knight in silver armor on a dark horse with tattered cloth
    static void drawDeathKnight(const Ctx& ctx, int ox, int oy,
                                int S, AnimPhase phase, int frame) {
        int bob = (phase == AnimPhase::IDLE) ? (frame / 10) % 2 : 0;

        // ═══ HORSE ═══
        int hy = oy + 8*S;

        // Horse body (dark)
        ctx.fillRect(ox + 2*S, hy + 2*S, 14*S, 6*S, Palette::HORSE_BODY);
        ctx.fillRect(ox + S,   hy + 3*S, 16*S, 4*S, Palette::HORSE_BODY);

        // Horse lighter underside
        ctx.fillRect(ox + 3*S, hy + 6*S, 12*S, 2*S, Palette::HORSE_GRAY);

        // Tattered cloth/barding hanging down
        for (int i = 0; i < 14; ++i) {
            int len = 2 + (int)(sinf(i * 0.8f + frame * 0.06f) * 1);
            ctx.fillRect(ox + (i+2)*S, hy + 8*S, S, len*S, Palette::HORSE_TATTER);
        }

        // Horse head (front)
        ctx.fillRect(ox + 15*S, hy - S, 4*S, 5*S, Palette::HORSE_BODY);
        ctx.fillRect(ox + 18*S, hy - 2*S, 2*S, 3*S, Palette::HORSE_BODY);
        // Horse ear
        ctx.fillRect(ox + 17*S, hy - 3*S, S, 2*S, Palette::HORSE_BODY);
        ctx.fillRect(ox + 19*S, hy - 3*S, S, 2*S, Palette::HORSE_BODY);
        // Horse eye (red glow)
        ctx.fillRect(ox + 18*S, hy, S, S, Palette::HORSE_EYE);
        // Horse nose
        ctx.fillRect(ox + 19*S, hy + 2*S, S, S, Palette::HORSE_GRAY);

        // Horse legs (animated)
        int legF = (phase == AnimPhase::IDLE) ? ((frame / 6) % 2) * S : 0;
        int legB = (phase == AnimPhase::IDLE) ? ((frame / 6 + 1) % 2) * S : 0;
        // Front legs
        ctx.fillRect(ox + 14*S, hy + 8*S + legF, 2*S, 5*S, Palette::HORSE_BODY);
        ctx.fillRect(ox + 16*S, hy + 8*S - legF, 2*S, 5*S, Palette::HORSE_BODY);
        // Back legs
        ctx.fillRect(ox + 2*S, hy + 8*S - legB, 2*S, 5*S, Palette::HORSE_BODY);
        ctx.fillRect(ox + 4*S, hy + 8*S + legB, 2*S, 5*S, Palette::HORSE_BODY);
        // Hooves
        ctx.fillRect(ox + 14*S, hy + 13*S + legF, 2*S, S, Palette::HORSE_GRAY);
        ctx.fillRect(ox + 16*S, hy + 13*S - legF, 2*S, S, Palette::HORSE_GRAY);
        ctx.fillRect(ox + 2*S,  hy + 13*S - legB, 2*S, S, Palette::HORSE_GRAY);
        ctx.fillRect(ox + 4*S,  hy + 13*S + legB, 2*S, S, Palette::HORSE_GRAY);

        // Horse tail (flowing)
        int tailWave = (int)(sinf(frame * 0.1f) * S);
        ctx.fillRect(ox, hy + 2*S, 2*S, S, Palette::HORSE_BODY);
        ctx.fillRect(ox - S + tailWave, hy + S, 2*S, S, Palette::HORSE_BODY);
        ctx.fillRect(ox - 2*S + tailWave, hy, 2*S, S, Palette::HORSE_BODY);

        // ═══ RIDER (Skeleton Knight) ═══
        int ry = oy + bob;

        // Armored torso
        ctx.fillRect(ox + 7*S, ry + 2*S, 6*S, 6*S, Palette::KNIGHT_ARMOR);
        ctx.fillRect(ox + 8*S, ry + 3*S, 4*S, 4*S, Palette::KNIGHT_DARK);
        // Gold chest accent
        ctx.fillRect(ox + 9*S, ry + 4*S, 2*S, S, Palette::KNIGHT_GOLD);
        ctx.fillRect(ox + 9*S, ry + 3*S, S, 3*S, RGB(200, 30, 30)); // Red gem

        // Skull head
        ctx.fillRect(ox + 8*S, ry - 2*S, 4*S, 4*S, Palette::KNIGHT_BONE);
        ctx.fillRect(ox + 7*S, ry - S, 6*S, 3*S, Palette::KNIGHT_BONE);
        // Helmet top
        ctx.fillRect(ox + 8*S, ry - 3*S, 4*S, 2*S, Palette::KNIGHT_ARMOR);
        ctx.fillRect(ox + 9*S, ry - 4*S, 2*S, S, Palette::KNIGHT_ARMOR);
        // Crown/crest
        ctx.fillRect(ox + 9*S, ry - 5*S, S, 2*S, Palette::KNIGHT_ARMOR);
        ctx.fillRect(ox + 11*S, ry - 5*S, S, 2*S, Palette::KNIGHT_ARMOR);

        // Skull eye sockets (glowing red)
        ctx.fillRect(ox + 8*S, ry - S, 2*S, 2*S, RGB(20, 10, 10));
        ctx.fillRect(ox + 11*S, ry - S, 2*S, 2*S, RGB(20, 10, 10));
        // Glowing eyes
        ctx.fillRect(ox + 9*S, ry, S, S, Palette::KNIGHT_EYE);
        ctx.fillRect(ox + 11*S, ry, S, S, Palette::KNIGHT_EYE);
        // Eye glow pulse
        if (frame % 10 < 5) {
            ctx.fillRect(ox + 8*S, ry - S, S, S, RGB(120, 20, 10));
            ctx.fillRect(ox + 12*S, ry - S, S, S, RGB(120, 20, 10));
        }

        // Jaw
        ctx.fillRect(ox + 8*S, ry + S, 4*S, S, Palette::KNIGHT_BONE);
        ctx.fillRect(ox + 9*S, ry + 2*S, 2*S, S, Palette::KNIGHT_BONE);

        // Shoulder plates
        ctx.fillRect(ox + 5*S, ry + 2*S, 3*S, 2*S, Palette::KNIGHT_ARMOR);
        ctx.fillRect(ox + 12*S, ry + 2*S, 3*S, 2*S, Palette::KNIGHT_ARMOR);

        // Arms
        int swordOff = (phase == AnimPhase::ATTACKING) ? -3*S : 0;
        // Left arm
        ctx.fillRect(ox + 5*S, ry + 4*S, 2*S, 4*S, Palette::KNIGHT_DARK);
        // Right arm (sword arm)
        ctx.fillRect(ox + 13*S, ry + 4*S + swordOff, 2*S, 4*S, Palette::KNIGHT_DARK);

        // ── Sword (silver with gold guard) ──
        if (phase == AnimPhase::ATTACKING) {
            // Sword raised high and slashing
            ctx.fillRect(ox + 13*S, ry - 10*S, S, 12*S, Palette::KNIGHT_SWORD);
            ctx.fillRect(ox + 14*S, ry - 10*S, S, 12*S, RGB(220,225,230)); // Bright edge
            ctx.fillRect(ox + 12*S, ry + S, 4*S, S, Palette::KNIGHT_GOLD); // Guard
        } else {
            // Sword held up at angle
            ctx.fillRect(ox + 14*S, ry - 6*S, S, 10*S, Palette::KNIGHT_SWORD);
            ctx.fillRect(ox + 15*S, ry - 6*S, S, 10*S, RGB(220,225,230));
            ctx.fillRect(ox + 13*S, ry + 3*S, 4*S, S, Palette::KNIGHT_GOLD);
            // Sword tip sparkle
            if (frame % 16 < 4)
                ctx.fillRect(ox + 14*S, ry - 7*S, 2*S, S, Palette::WHITE);
        }

        // ── Hit flash ──
        if (phase == AnimPhase::HIT && (frame % 4 < 2)) {
            HBRUSH b = CreateSolidBrush(RGB(255,80,80));
            RECT rr  = { ox, oy - 5*S, ox + 22*S, oy + 22*S };
            FillRect(ctx.hdc, &rr, b);
            DeleteObject(b);
        }
    }

    // ── Void Reaver Boss (based on final_boss.png) ──
    // A tall, imposing purple demonic armored figure with flowing cape,
    // glowing red eye, arm outstretched, radiating dark energy
    static void drawVoidReaver(const Ctx& ctx, int ox, int oy,
                               int S, AnimPhase phase, int frame) {
        // Levitation hover
        int hov = (int)(sinf(frame * 0.06f) * 3);
        int oy2 = oy + hov;

        // ── Dark energy aura (pulsing) ──
        float pulse = 0.5f + 0.5f * sinf(frame * 0.08f);
        int auraSize = (int)(pulse * 3 * S);
        COLORREF auraCol = RGB((int)(50*pulse), (int)(15*pulse), (int)(80*pulse));
        ctx.fillRect(ox - auraSize, oy2 - auraSize, 20*S + auraSize*2,
                     28*S + auraSize*2, auraCol);

        // ── Cape (very long, flowing behind) ──
        for (int i = 2; i < 18; ++i) {
            int h = 10 + (int)(sinf(i * 0.4f + frame * 0.04f) * 3);
            int capeX = ox + i*S - (int)(sinf(frame * 0.03f + i * 0.2f) * S);
            ctx.fillRect(capeX, oy2 + 16*S, S, h*S, Palette::BOSS_CAPE);
        }

        // ── Legs (armored, purple) ──
        ctx.fillRect(ox + 5*S, oy2 + 18*S, 4*S, 8*S, Palette::BOSS_BODY);
        ctx.fillRect(ox + 11*S, oy2 + 18*S, 4*S, 8*S, Palette::BOSS_BODY);
        // Knee armor
        ctx.fillRect(ox + 5*S, oy2 + 21*S, 4*S, S, Palette::BOSS_LIGHT);
        ctx.fillRect(ox + 11*S, oy2 + 21*S, 4*S, S, Palette::BOSS_LIGHT);
        // Feet/claws
        ctx.fillRect(ox + 4*S, oy2 + 26*S, 5*S, 2*S, Palette::BOSS_DARK);
        ctx.fillRect(ox + 11*S, oy2 + 26*S, 5*S, 2*S, Palette::BOSS_DARK);

        // ── Body armor (purple, segmented) ──
        ctx.fillRect(ox + 4*S, oy2 + 6*S, 12*S, 12*S, Palette::BOSS_BODY);
        ctx.fillRect(ox + 3*S, oy2 + 8*S, 14*S, 8*S, Palette::BOSS_BODY);
        // Armor segments
        ctx.fillRect(ox + 5*S, oy2 + 8*S, 10*S, S, Palette::BOSS_DARK);
        ctx.fillRect(ox + 5*S, oy2 + 11*S, 10*S, S, Palette::BOSS_DARK);
        ctx.fillRect(ox + 5*S, oy2 + 14*S, 10*S, S, Palette::BOSS_DARK);
        // Center chest piece (lighter)
        ctx.fillRect(ox + 7*S, oy2 + 7*S, 6*S, 4*S, Palette::BOSS_LIGHT);
        ctx.fillRect(ox + 8*S, oy2 + 8*S, 4*S, 2*S, Palette::BOSS_BODY);

        // ── Shoulders (massive) ──
        ctx.fillRect(ox + S, oy2 + 5*S, 5*S, 4*S, Palette::BOSS_BODY);
        ctx.fillRect(ox + 14*S, oy2 + 5*S, 5*S, 4*S, Palette::BOSS_BODY);
        // Shoulder spikes
        ctx.fillRect(ox, oy2 + 4*S, 3*S, 2*S, Palette::BOSS_LIGHT);
        ctx.fillRect(ox + 17*S, oy2 + 4*S, 3*S, 2*S, Palette::BOSS_LIGHT);

        // ── Head (helmeted, angular) ──
        ctx.fillRect(ox + 6*S, oy2, 8*S, 6*S, Palette::BOSS_BODY);
        ctx.fillRect(ox + 5*S, oy2 + S, 10*S, 4*S, Palette::BOSS_BODY);
        // Helmet crest
        ctx.fillRect(ox + 8*S, oy2 - 2*S, 4*S, 3*S, Palette::BOSS_BODY);
        ctx.fillRect(ox + 9*S, oy2 - 3*S, 2*S, 2*S, Palette::BOSS_LIGHT);

        // ── Single glowing eye (under visor) ──
        COLORREF eyeCol = (phase == AnimPhase::ATTACKING)
            ? RGB(255, 80, 40) : Palette::BOSS_EYE;
        ctx.fillRect(ox + 7*S, oy2 + 2*S, 2*S, 2*S, RGB(15, 5, 25)); // Eye socket
        ctx.fillRect(ox + 11*S, oy2 + 2*S, 2*S, 2*S, RGB(15, 5, 25));
        ctx.fillRect(ox + 8*S, oy2 + 2*S, S, S, eyeCol);     // Left eye glow

        // Visor slit
        ctx.fillRect(ox + 6*S, oy2 + 2*S, S, 2*S, Palette::BOSS_DARK);
        ctx.fillRect(ox + 13*S, oy2 + 2*S, S, 2*S, Palette::BOSS_DARK);

        // ── Chin / jaw ──
        ctx.fillRect(ox + 7*S, oy2 + 4*S, 6*S, 2*S, Palette::BOSS_SKIN);
        ctx.fillRect(ox + 8*S, oy2 + 5*S, 4*S, S, Palette::BOSS_DARK);

        // ── Arms ──
        // Left arm (at side / commanding)
        ctx.fillRect(ox + 2*S, oy2 + 9*S, 3*S, 8*S, Palette::BOSS_BODY);
        ctx.fillRect(ox + S, oy2 + 16*S, 3*S, 2*S, Palette::BOSS_SKIN);

        // Right arm (outstretched, pointing, with energy)
        if (phase == AnimPhase::ATTACKING) {
            // Arm fully extended
            ctx.fillRect(ox + 15*S, oy2 + 6*S, 8*S, 3*S, Palette::BOSS_BODY);
            ctx.fillRect(ox + 22*S, oy2 + 6*S, 3*S, 3*S, Palette::BOSS_SKIN);
            // Dark energy ball at hand
            COLORREF orbCol = (frame / 3 % 2) ? RGB(180, 60, 255) : RGB(120, 30, 200);
            ctx.fillRect(ox + 24*S, oy2 + 5*S, 4*S, 4*S, orbCol);
            ctx.fillRect(ox + 25*S, oy2 + 4*S, 2*S, 6*S, orbCol);
            // Energy sparks
            for (int i = 0; i < 6; ++i) {
                float ang = (float)i / 6.f * 6.28f + frame * 0.15f;
                int px = ox + 26*S + (int)(cosf(ang) * 3*S);
                int py = oy2 + 7*S + (int)(sinf(ang) * 3*S);
                ctx.fillRect(px, py, S, S, Palette::BOSS_GLOW);
            }
        } else {
            // Arm outstretched at angle
            ctx.fillRect(ox + 15*S, oy2 + 7*S, 6*S, 3*S, Palette::BOSS_BODY);
            ctx.fillRect(ox + 20*S, oy2 + 7*S, 2*S, 2*S, Palette::BOSS_SKIN);
            // Pulsing energy at fingertips
            if (frame % 8 < 4) {
                ctx.fillRect(ox + 21*S, oy2 + 6*S, 2*S, 2*S, Palette::BOSS_GLOW);
            }
        }

        // ── Orbiting dark energy particles ──
        for (int i = 0; i < 10; ++i) {
            float ang = (float)i / 10.f * 6.28f + frame * 0.07f;
            int px = ox + 10*S + (int)(cosf(ang) * 10*S);
            int py = oy2 + 14*S + (int)(sinf(ang) * 5*S);
            COLORREF ac = (i % 3 == 0) ? RGB(180, 80, 255)
                        : (i % 3 == 1) ? RGB(100, 30, 180)
                        : RGB(60, 20, 120);
            ctx.fillRect(px, py, 2*S, 2*S, ac);
        }

        // ── Ground shadow ──
        ctx.fillRect(ox + 2*S, oy2 + 27*S, 16*S, S, RGB(8, 4, 18));

        // ── Hit flash ──
        if (phase == AnimPhase::HIT && (frame % 4 < 2)) {
            HBRUSH b = CreateSolidBrush(RGB(255, 80, 200));
            RECT rr  = { ox - 2*S, oy2 - 4*S, ox + 28*S, oy2 + 28*S };
            FillRect(ctx.hdc, &rr, b);
            DeleteObject(b);
        }
    }
};

// ─────────────────────────────────────────────
//  BASE CHARACTER CLASS  (Abstraction + Encapsulation)
// ─────────────────────────────────────────────
class Character {
protected:
    int hp, maxHp, atk;
    std::wstring name;
    AnimPhase phase  = AnimPhase::IDLE;
    int animFrame    = 0;
    int flashTimer   = 0;

public:
    Character(int h, int a, const std::wstring& n)
        : hp(h), maxHp(h), atk(a), name(n) {}
    virtual ~Character() = default;

    // Getters (Encapsulation)
    int  getHp()    const { return hp; }
    int  getMaxHp() const { return maxHp; }
    bool isAlive()  const { return hp > 0; }
    std::wstring getName()  const { return name; }
    AnimPhase    getPhase() const { return phase; }
    int          getFrame() const { return animFrame; }

    void setHp(int h)    { hp = std::min(h, maxHp); if (hp < 0) hp = 0; }
    void setMaxHp(int h) { maxHp = h; }

    void takeDamage(int dmg) {
        hp -= dmg;
        if (hp < 0) hp = 0;
        phase      = AnimPhase::HIT;
        flashTimer = 15;
    }

    void heal(int amt) {
        hp = std::min(hp + amt, maxHp);
    }

    void tick() {
        ++animFrame;
        if (flashTimer > 0) {
            --flashTimer;
            if (flashTimer == 0) phase = AnimPhase::IDLE;
        }
    }

    void triggerAttack() {
        phase      = AnimPhase::ATTACKING;
        flashTimer = 20;
    }

    // Pure virtual / virtual interface  (Polymorphism)
    virtual int  attack()        = 0;
    virtual int  specialAttack() = 0;
    virtual int  defend(int dmg) = 0;
    virtual void drawSprite(const Ctx& ctx, int x, int y, int S) const = 0;
    virtual std::wstring getType() const = 0;
};

// ─────────────────────────────────────────────
//  PLAYER CLASS  (Inheritance from Character)
// ─────────────────────────────────────────────
class Player : public Character {
    int healCount;
    int mana;
public:
    Player() : Character(100, 20, L"Dark Swordsman"), healCount(3), mana(60) {}

    int getHealCount() const { return healCount; }
    int getMana()      const { return mana; }
    void setHealCount(int h) { healCount = h; }
    void setMana(int m)      { mana = m; }

    int attack() override {
        return atk + rand() % 6;
    }

    int specialAttack() override {
        if (mana < 20) return -1;   // signal: not enough mana
        mana -= 20;
        if (rand() % 2) return 2 * atk + rand() % 10;
        return 0;                   // miss
    }

    int defend(int dmg) override { return dmg / 2; }

    bool useHeal() {
        if (healCount > 0 && hp < maxHp) {
            heal(25);
            --healCount;
            return true;
        }
        return false;
    }

    void drawSprite(const Ctx& ctx, int x, int y, int S) const override {
        SpriteRenderer::drawHero(ctx, x, y, S, phase, animFrame);
    }

    std::wstring getType() const override { return L"Player"; }
};

// ─────────────────────────────────────────────
//  ENEMY HIERARCHY  (Inheritance + Polymorphism)
// ─────────────────────────────────────────────
class Enemy : public Character {
public:
    Enemy(int h, int a, const std::wstring& n) : Character(h, a, n) {}
    int defend(int dmg) override { return dmg; }
    int specialAttack() override { return attack(); }
};

class NewbieEnemy : public Enemy {
public:
    NewbieEnemy() : Enemy(80, 10, L"Grey Goblin") {}
    int attack() override { return atk + rand() % 5; }
    void drawSprite(const Ctx& ctx, int x, int y, int S) const override {
        SpriteRenderer::drawGoblin(ctx, x, y, S, phase, animFrame);
    }
    std::wstring getType() const override { return L"Newbie"; }
};

class MediumEnemy : public Enemy {
public:
    MediumEnemy() : Enemy(110, 15, L"Death Knight") {}
    int attack() override { return 10 + rand() % 12; }
    void drawSprite(const Ctx& ctx, int x, int y, int S) const override {
        SpriteRenderer::drawDeathKnight(ctx, x, y, S, phase, animFrame);
    }
    std::wstring getType() const override { return L"Medium"; }
};

class BossEnemy : public Enemy {
public:
    BossEnemy() : Enemy(160, 25, L"Void Reaver") {}
    int attack() override {
        if (rand() % 5 == 0)       // Critical hit!
            return 2 * atk + rand() % 10;
        return atk + rand() % 8;
    }
    void drawSprite(const Ctx& ctx, int x, int y, int S) const override {
        SpriteRenderer::drawVoidReaver(ctx, x, y, S, phase, animFrame);
    }
    std::wstring getType() const override { return L"Boss"; }
};

// ─────────────────────────────────────────────
//  ENEMY FACTORY  (Factory Design Pattern)
// ─────────────────────────────────────────────
class EnemyFactory {
public:
    static std::unique_ptr<Enemy> create(int level) {
        switch (level) {
            case 1:  return std::make_unique<NewbieEnemy>();
            case 2:  return std::make_unique<MediumEnemy>();
            default: return std::make_unique<BossEnemy>();
        }
    }
};

// ─────────────────────────────────────────────
//  BATTLE LOG  (Encapsulation)
// ─────────────────────────────────────────────
class BattleLog {
    std::vector<std::wstring> lines;
    static constexpr int MAX = 7;
public:
    void add(const std::wstring& msg) {
        lines.push_back(msg);
        if ((int)lines.size() > MAX)
            lines.erase(lines.begin());
    }
    void clear() { lines.clear(); }

    void draw(const Ctx& ctx, int x, int y, int w, int h) const {
        ctx.roundRect(x, y, w, h, Palette::LOG_BG, Palette::LOG_BORDER);
        ctx.drawText(x + 10, y + 8, L"[ Battle Log ]", Palette::GOLD, 14, true);
        for (int i = 0; i < (int)lines.size(); ++i) {
            COLORREF col = (i == (int)lines.size()-1)
                           ? Palette::WHITE : RGB(140,120,180);
            ctx.drawText(x + 10, y + 30 + i * 18, lines[i], col, 13);
        }
    }
};

// ─────────────────────────────────────────────
//  UI BUTTON
// ─────────────────────────────────────────────
struct Button {
    int x, y, w, h;
    std::wstring label;
    bool hovered = false;

    bool contains(int mx, int my) const {
        return mx >= x && mx < x+w && my >= y && my < y+h;
    }

    void draw(const Ctx& ctx, bool disabled = false) const {
        COLORREF fill   = disabled ? RGB(20,12,35)
                        : hovered  ? Palette::BTN_HOVER : Palette::BTN_NORMAL;
        COLORREF border = disabled ? RGB(40,25,60) : Palette::BTN_BORDER;
        COLORREF text   = disabled ? RGB(70,50,90) : Palette::BTN_TEXT;
        ctx.roundRect(x, y, w, h, fill, border);
        ctx.drawTextCentered(x + w/2, y + h/2 - 9, label, text, 16, true);
    }
};

// ─────────────────────────────────────────────
//  HUD HELPERS
// ─────────────────────────────────────────────
static void drawHealthBar(const Ctx& ctx, int x, int y, int w,
                          int hp, int maxHp, const std::wstring& label) {
    ctx.fillRect(x, y, w, 18, Palette::HP_BG);
    float ratio = maxHp > 0 ? (float)hp / (float)maxHp : 0;
    COLORREF col = ratio > 0.5f ? Palette::HP_GREEN
                 : ratio > 0.25f? Palette::HP_YELLOW
                 : Palette::HP_RED;
    ctx.fillRect(x, y, (int)(w * ratio), 18, col);
    ctx.drawRect(x, y, w, 18, Palette::SHADOW, 2);
    std::wstring txt = label + L"  " + std::to_wstring(hp) + L"/" + std::to_wstring(maxHp);
    ctx.drawText(x + 4, y + 2, txt, Palette::WHITE, 13, true);
}

static void drawManaBar(const Ctx& ctx, int x, int y, int w, int mana) {
    ctx.fillRect(x, y, w, 12, Palette::HP_BG);
    float ratio = (float)mana / 60.f;
    ctx.fillRect(x, y, (int)(w * ratio), 12, RGB(100, 50, 200));
    ctx.drawRect(x, y, w, 12, Palette::SHADOW, 1);
    ctx.drawText(x + 4, y, L"MP " + std::to_wstring(mana) + L"/60",
                 RGB(180, 150, 240), 11);
}

// ─────────────────────────────────────────────
//  SAVE / LOAD
// ─────────────────────────────────────────────
static void saveGame(const Player& p, int level) {
    std::ofstream f("pixel_save.dat");
    if (!f) return;
    f << p.getHp() << "\n" << p.getHealCount() << "\n"
      << p.getMana() << "\n" << level << "\n";
}

static bool loadGame(Player& p, int& level) {
    std::ifstream f("pixel_save.dat");
    if (!f) return false;
    int h, hc, m, lv;
    if (!(f >> h >> hc >> m >> lv)) return false;
    p.setHp(h); p.setHealCount(hc); p.setMana(m);
    level = lv;
    return true;
}

// ─────────────────────────────────────────────
//  MAIN GAME CLASS  (Controller / Facade)
// ─────────────────────────────────────────────
class Game {
    // Rendering
    HWND hwnd     = nullptr;
    HDC  memDC    = nullptr;
    HBITMAP memBmp = nullptr;

    // Game state
    GameState    state      = GameState::MAIN_MENU;
    BattleAction pendingAct = BattleAction::NONE;
    bool         gameMode   = false;   // false=manual, true=creative
    int          level      = 1;
    int          animTick   = 0;
    std::wstring resultMsg;

    // Entities
    Player                   player;
    std::unique_ptr<Enemy>   enemy;

    // Sub-systems
    ParticleSystem particles;
    BattleLog      log;

    // UI
    std::vector<Button> buttons;
    POINT mousePos = {0, 0};

    // Starfield
    struct Star { int x, y, bright, speed; };
    std::vector<Star> stars;

public:
    Game() {
        srand((unsigned)time(nullptr));
        initStars();
    }

    ~Game() {
        if (memBmp) DeleteObject(memBmp);
        if (memDC)  DeleteDC(memDC);
    }

    void initStars() {
        stars.resize(150);
        for (auto& s : stars) {
            s.x = rand() % WINDOW_W;
            s.y = rand() % (WINDOW_H / 2);
            s.bright = 60 + rand() % 196;
            s.speed  = 1 + rand() % 2;
        }
    }

    void setWindow(HWND h) {
        hwnd = h;
        HDC hdc = GetDC(h);
        memDC  = CreateCompatibleDC(hdc);
        memBmp = CreateCompatibleBitmap(hdc, WINDOW_W, WINDOW_H);
        SelectObject(memDC, memBmp);
        ReleaseDC(h, hdc);
        buildMainMenu();
    }

    // ── INPUT ──────────────────────────────────
    void onMouseMove(int x, int y) {
        mousePos = { x, y };
        for (auto& b : buttons) b.hovered = b.contains(x, y);
    }

    void onLButton(int x, int y) {
        for (int i = 0; i < (int)buttons.size(); ++i)
            if (buttons[i].contains(x, y)) { handleClick(i); break; }
    }

    void handleClick(int idx) {
        switch (state) {
        case GameState::MAIN_MENU:
            if (idx == 0) {               // New Game
                player = Player(); level = 1;
                state = GameState::MODE_SELECT;
                buildModeSelect();
            } else if (idx == 1) {        // Load Game
                Player tmp; int lv = 1;
                if (loadGame(tmp, lv)) { player = tmp; level = lv; }
                state = GameState::MODE_SELECT;
                buildModeSelect();
            } else if (idx == 2) {        // Quit
                PostQuitMessage(0);
            }
            break;

        case GameState::MODE_SELECT:
            if (idx == 0) { gameMode = false; startBattle(); }
            if (idx == 1) { gameMode = true;  startBattle(); }
            break;

        case GameState::BATTLE:
            if      (idx == 0) pendingAct = BattleAction::ATTACK;
            else if (idx == 1) pendingAct = BattleAction::DEFEND;
            else if (idx == 2) pendingAct = BattleAction::SPECIAL;
            else if (idx == 3) pendingAct = BattleAction::HEAL;
            else if (idx == 4) pendingAct = BattleAction::QUIT;
            processTurn();
            break;

        case GameState::WIN:
        case GameState::LOSE:
            if (idx == 0) {
                player = Player(); level = 1;
                log.clear();
                state = GameState::MAIN_MENU;
                buildMainMenu();
            }
            break;

        default: break;
        }
    }

    // ── GAME FLOW ──────────────────────────────
    void startBattle() {
        if (gameMode) level = 1 + rand() % 3;
        enemy = EnemyFactory::create(level);
        log.clear();
        log.add(L"A wild " + enemy->getName() + L" appeared!");
        state = GameState::BATTLE;
        buildBattleButtons();
    }

    void processTurn() {
        if (!enemy || !enemy->isAlive() || !player.isAlive()) return;

        bool defending = false;
        std::wstring msg;

        switch (pendingAct) {
        case BattleAction::ATTACK: {
            int dmg = player.attack();
            enemy->takeDamage(dmg);
            player.triggerAttack();
            particles.emit(630, 280, Palette::PARTICLE_HIT, 14, 4.f);
            msg = L"Swordsman strikes for " + std::to_wstring(dmg) + L" dmg!";
            break;
        }
        case BattleAction::DEFEND:
            defending = true;
            msg = L"Swordsman braces for impact!";
            break;

        case BattleAction::SPECIAL: {
            int dmg = player.specialAttack();
            if (dmg == -1)  { msg = L"Not enough MP!"; break; }
            if (dmg == 0)   { msg = L"Berserk missed!"; break; }
            enemy->takeDamage(dmg);
            player.triggerAttack();
            particles.emit(630, 280, Palette::PARTICLE_SPEC, 22, 6.f);
            msg = L"** BERSERK! " + std::to_wstring(dmg) + L" damage! **";
            break;
        }
        case BattleAction::HEAL: {
            if (player.useHeal()) {
                particles.emit(160, 280, Palette::PARTICLE_HEAL, 18, 3.f);
                msg = L"Healed! (" + std::to_wstring(player.getHealCount()) + L" left)";
            } else {
                msg = L"Can't heal right now!";
            }
            break;
        }
        case BattleAction::QUIT:
            state = GameState::MAIN_MENU;
            buildMainMenu();
            return;

        default: return;
        }

        log.add(msg);
        pendingAct = BattleAction::NONE;

        // Enemy dead?
        if (!enemy->isAlive()) {
            log.add(enemy->getName() + L" defeated!");
            particles.emit(630, 250, Palette::GOLD, 30, 5.f);
            saveGame(player, level);

            if (!gameMode) {          // Manual: advance levels
                if (level < 3) {
                    ++level;
                    player.heal(15);
                    log.add(L"Levelling up! HP restored +15");
                    enemy = EnemyFactory::create(level);
                    log.add(L"A wild " + enemy->getName() + L" appeared!");
                } else {
                    resultMsg = L"You conquered all three levels!";
                    state = GameState::WIN;
                    buildResultButton();
                }
            } else {                  // Creative: random new enemy
                player.heal(10);
                level = 1 + rand() % 3;
                enemy = EnemyFactory::create(level);
                log.add(L"A wild " + enemy->getName() + L" appeared!");
            }
            return;
        }

        // Enemy's turn
        int eDmg = enemy->attack();
        enemy->triggerAttack();
        if (defending) {
            eDmg = player.defend(eDmg);
            log.add(enemy->getName() + L" blocked! " + std::to_wstring(eDmg) + L" dmg");
        } else {
            log.add(enemy->getName() + L" strikes for " + std::to_wstring(eDmg) + L"!");
        }
        player.takeDamage(eDmg);
        particles.emit(160, 280, Palette::PARTICLE_HIT, 10, 3.f);

        if (!player.isAlive()) {
            log.add(L"You were defeated...");
            resultMsg = L"The darkness consumed you.";
            state = GameState::LOSE;
            buildResultButton();
        }
    }

    // ── BUTTON BUILDERS ────────────────────────
    void buildMainMenu() {
        buttons.clear();
        int cx = WINDOW_W / 2;
        buttons.push_back({ cx-120, 290, 240, 52, L"New Game" });
        buttons.push_back({ cx-120, 355, 240, 52, L"Load Game" });
        buttons.push_back({ cx-120, 420, 240, 52, L"Quit" });
    }
    void buildModeSelect() {
        buttons.clear();
        int cx = WINDOW_W / 2;
        buttons.push_back({ cx-140, 330, 270, 55, L"Manual Mode" });
        buttons.push_back({ cx-140, 400, 270, 55, L"Creative Mode" });
    }
    void buildBattleButtons() {
        buttons.clear();
        int bx = 20, by = 478, bw = 156, bh = 50, gap = 7;
        buttons.push_back({ bx + 0*(bw+gap), by, bw, bh, L"Attack" });
        buttons.push_back({ bx + 1*(bw+gap), by, bw, bh, L"Defend" });
        buttons.push_back({ bx + 2*(bw+gap), by, bw, bh, L"Berserk" });
        buttons.push_back({ bx + 3*(bw+gap), by, bw, bh, L"Heal" });
        buttons.push_back({ bx + 4*(bw+gap), by, bw, bh, L"Quit" });
    }
    void buildResultButton() {
        buttons.clear();
        buttons.push_back({ WINDOW_W/2-120, 430, 240, 55, L"Play Again" });
    }

    // ── UPDATE ─────────────────────────────────
    void update() {
        ++animTick;
        player.tick();
        if (enemy) enemy->tick();
        particles.update(1.f / 30.f);

        // Scroll parallax stars
        for (auto& s : stars) {
            s.x -= s.speed;
            if (s.x < 0) { s.x = WINDOW_W; s.y = rand() % (WINDOW_H / 2); }
        }
    }

    // ── DRAW ───────────────────────────────────
    void draw(HDC targetDC) {
        Ctx ctx{ memDC };
        drawBackground(ctx);

        switch (state) {
        case GameState::MAIN_MENU:   drawMainMenu(ctx);     break;
        case GameState::MODE_SELECT: drawModeSelect(ctx);   break;
        case GameState::BATTLE:      drawBattle(ctx);       break;
        case GameState::WIN:         drawResult(ctx, true); break;
        case GameState::LOSE:        drawResult(ctx, false);break;
        }

        // Double-buffer blit
        BitBlt(targetDC, 0, 0, WINDOW_W, WINDOW_H, memDC, 0, 0, SRCCOPY);
    }

    void drawBackground(const Ctx& ctx) {
        // ── Dark purple sky gradient ──
        for (int y = 0; y < WINDOW_H * 2/3; ++y) {
            float t = (float)y / (WINDOW_H * 2.f / 3.f);
            int r = (int)(12 + t * 35);
            int g = (int)(8  + t * 15);
            int b = (int)(28 + t * 55);
            ctx.fillRect(0, y, WINDOW_W, 1, RGB(r, g, b));
        }

        // ── Distant mountains (purple silhouettes) ──
        for (int x = 0; x < WINDOW_W; x += 2) {
            float h1 = 80 + 60 * sinf(x * 0.005f) + 30 * sinf(x * 0.012f);
            float h2 = 60 + 40 * sinf(x * 0.008f + 2.f) + 20 * sinf(x * 0.015f + 1.f);
            int groundY = WINDOW_H * 2 / 3;
            // Far mountains
            ctx.fillRect(x, groundY - (int)h1, 2, (int)h1, Palette::MOUNTAIN);
            // Near mountains
            ctx.fillRect(x, groundY - (int)h2, 2, (int)h2, RGB(25, 14, 45));
        }

        // ── Sunset glow on horizon ──
        for (int x = WINDOW_W / 2 - 100; x < WINDOW_W / 2 + 100; ++x) {
            float dist = fabsf((float)(x - WINDOW_W / 2)) / 100.f;
            int alpha = (int)((1.f - dist) * 60);
            int groundY = WINDOW_H * 2 / 3;
            ctx.fillRect(x, groundY - 30, 1, 30,
                         RGB(alpha * 3, alpha, alpha / 3));
        }

        // ── Pink/purple clouds ──
        for (int i = 0; i < 8; ++i) {
            int cx = ((i * 137 + animTick / 3) % (WINDOW_W + 200)) - 100;
            int cy = 60 + (i * 47) % 120;
            int cw = 60 + (i * 31) % 80;
            int ch = 10 + (i * 13) % 15;
            COLORREF cc = (i % 2) ? Palette::CLOUD_PINK : Palette::CLOUD_PURPLE;
            ctx.fillRect(cx, cy, cw, ch, cc);
            ctx.fillRect(cx + 10, cy - 5, cw - 20, ch + 10, cc);
        }

        // ── Crescent moon ──
        int moonX = WINDOW_W - 180, moonY = 40;
        // Moon body
        ctx.fillRect(moonX, moonY, 60, 60, Palette::MOON_BODY);
        ctx.fillRect(moonX - 5, moonY + 10, 70, 40, Palette::MOON_BODY);
        // Shadow to create crescent
        ctx.fillRect(moonX + 15, moonY - 5, 55, 65, Palette::BG_DARK);
        ctx.fillRect(moonX + 10, moonY + 5, 55, 50, Palette::BG_DARK);
        // Glow
        ctx.fillRect(moonX - 8, moonY + 15, 10, 30,
                     RGB(100, 110, 130));

        // ── Ground (dark grass) ──
        ctx.fillRect(0, WINDOW_H * 2/3, WINDOW_W, WINDOW_H/3, Palette::GROUND);
        // Grass tufts
        for (int x = 0; x < WINDOW_W; x += 15) {
            int gh = 3 + rand() % 5;
            ctx.fillRect(x, WINDOW_H*2/3 - gh, 3, gh, RGB(20, 50, 15));
        }
        // Ground texture lines
        for (int x = 0; x < WINDOW_W; x += 30)
            ctx.fillRect(x, WINDOW_H*2/3 + 2, 15, 2, Palette::GROUND_LINE);

        // ── Scrolling stars (twinkling) ──
        for (const auto& s : stars) {
            float twinkle = sinf(animTick * 0.05f + s.x * 0.1f + s.y * 0.07f);
            int b = s.bright + (int)(twinkle * 50);
            b = std::max(0, std::min(255, b));
            int sz = (b > 200) ? 3 : 2;
            ctx.fillRect(s.x, s.y, sz, sz, RGB(b, b, (int)(b * 0.9f)));
            // Cross sparkle on bright stars
            if (b > 220) {
                ctx.fillRect(s.x - 1, s.y + 1, 1, 1, RGB(b/2, b/2, b/2));
                ctx.fillRect(s.x + sz, s.y + 1, 1, 1, RGB(b/2, b/2, b/2));
            }
        }
    }

    void drawMainMenu(const Ctx& ctx) {
        // ── Idle hero preview (larger, centered) ──
        SpriteRenderer::drawHero(ctx, WINDOW_W/2 - 6*SCALE, 60,
                                 SCALE, AnimPhase::IDLE, animTick);

        // ── Glow layers behind title ──
        for (int i = 4; i >= 0; --i) {
            int gR = 80 + i*15, gG = 30 + i*10, gB = 20 + i*5;
            ctx.drawTextCentered(WINDOW_W/2, 208+i, L"PIXEL BATTLE ARENA",
                                 RGB(gR, gG, gB), 38+i, true);
        }
        ctx.drawTextCentered(WINDOW_W/2, 208, L"PIXEL BATTLE ARENA",
                             Palette::GOLD, 38, true);

        ctx.drawTextCentered(WINDOW_W/2, 255,
                             L"Struggle against the darkness",
                             RGB(140, 100, 170), 16);

        for (auto& b : buttons) b.draw(ctx);

        ctx.drawTextCentered(WINDOW_W/2, WINDOW_H-24,
                             L"Click buttons to play  |  ESC to quit",
                             RGB(60, 40, 80), 13);
    }

    void drawModeSelect(const Ctx& ctx) {
        ctx.drawTextCentered(WINDOW_W/2, 55, L"CHOOSE YOUR PATH",
                             Palette::GOLD, 30, true);
        ctx.drawTextCentered(WINDOW_W/2, 100, L"How will you face the darkness?",
                             RGB(140, 100, 170), 16);

        // Info boxes
        ctx.roundRect(WINDOW_W/2-310, 155, 270, 150, RGB(12,8,28), RGB(50,90,50));
        ctx.drawTextCentered(WINDOW_W/2-175, 170, L"Manual Mode",
                             RGB(80, 200, 80), 18, true);
        const wchar_t* ml[] = {
            L"> Level 1 -> 2 -> 3 progression",
            L"> +15 HP bonus between battles",
            L"> Auto-save after each fight",
            L"> Clear all 3 to WIN the game!"
        };
        for (int i = 0; i < 4; ++i)
            ctx.drawText(WINDOW_W/2-295, 200+i*22, ml[i], RGB(140, 170, 140), 13);

        ctx.roundRect(WINDOW_W/2+40, 155, 270, 150, RGB(12,8,28), RGB(90,40,90));
        ctx.drawTextCentered(WINDOW_W/2+175, 170, L"Creative Mode",
                             RGB(200, 80, 200), 18, true);
        const wchar_t* cr[] = {
            L"> Fight any enemy anytime",
            L"> Endless battles until defeat",
            L"> +10 HP after every win",
            L"> Test your limits!"
        };
        for (int i = 0; i < 4; ++i)
            ctx.drawText(WINDOW_W/2+55, 200+i*22, cr[i], RGB(170, 140, 170), 13);

        for (auto& b : buttons) b.draw(ctx);

        // Enemy previews
        int sy = 400;
        SpriteRenderer::drawGoblin(ctx, 150, sy, 3, AnimPhase::IDLE, animTick);
        ctx.drawTextCentered(175, sy + 48, L"Grey Goblin", RGB(150, 140, 130), 13);

        SpriteRenderer::drawDeathKnight(ctx, WINDOW_W/2 - 50, sy - 30, 2,
                                        AnimPhase::IDLE, animTick);
        ctx.drawTextCentered(WINDOW_W/2, sy + 45, L"Death Knight",
                             RGB(180, 180, 190), 13);

        SpriteRenderer::drawVoidReaver(ctx, WINDOW_W - 260, sy - 40, 2,
                                       AnimPhase::IDLE, animTick);
        ctx.drawTextCentered(WINDOW_W - 210, sy + 40, L"Void Reaver",
                             RGB(160, 80, 220), 13);
    }

    void drawBattle(const Ctx& ctx) {
        if (!enemy) return;

        // Arena divider
        ctx.fillRect(0, WINDOW_H*2/3 - 2, WINDOW_W, 4, RGB(30, 15, 55));

        // ── Hero (left)
        int S = SCALE;
        player.drawSprite(ctx, 50, 230, S);

        // ── Enemy (right, sized by type)
        if (enemy->getType() == L"Boss")
            enemy->drawSprite(ctx, 520, 150, S);
        else if (enemy->getType() == L"Medium")
            enemy->drawSprite(ctx, 540, 180, S);
        else
            enemy->drawSprite(ctx, 600, 260, S);

        // ── Particles
        particles.draw(ctx);

        // ── HUD bar top
        ctx.fillRect(0, 0, WINDOW_W, 82, RGB(6, 4, 16));
        ctx.fillRect(0, 80, WINDOW_W, 2, RGB(40, 25, 65));

        drawHealthBar(ctx, 20, 8,  300, player.getHp(), player.getMaxHp(), L"SWORDSMAN");
        drawManaBar  (ctx, 20, 32, 300, player.getMana());
        ctx.drawText(20, 50, L"Heals: " + std::to_wstring(player.getHealCount()),
                     RGB(80, 220, 120), 13);

        drawHealthBar(ctx, WINDOW_W-320, 8, 300,
                      enemy->getHp(), enemy->getMaxHp(), enemy->getName());

        // Level badge
        ctx.roundRect(WINDOW_W/2-50, 8, 100, 28, RGB(30, 18, 55), Palette::BTN_BORDER);
        ctx.drawTextCentered(WINDOW_W/2, 14,
                             L"LVL " + std::to_wstring(level), Palette::GOLD, 14, true);

        // ── Battle log panel
        log.draw(ctx, 698, 88, 195, 175);

        // ── Action buttons
        for (int i = 0; i < (int)buttons.size(); ++i) {
            bool disabled = (i == 2 && player.getMana() < 20) ||
                            (i == 3 && player.getHealCount() == 0);
            buttons[i].draw(ctx, disabled);
        }

        // ── Turn label
        ctx.drawTextCentered(WINDOW_W/2, 450, L"── YOUR TURN ──",
                             Palette::GOLD, 14, true);

        // ── Mode label
        ctx.drawText(WINDOW_W-148, WINDOW_H-20,
                     gameMode ? L"Creative Mode" : L"Manual Mode",
                     RGB(60, 40, 80), 13);
    }

    void drawResult(const Ctx& ctx, bool won) {
        ctx.fillRect(0, 0, WINDOW_W, WINDOW_H, RGB(5, 3, 15));

        if (won) {
            // Gold victory rays
            for (int i = 0; i < 20; ++i) {
                float ang = (float)i/20.f*6.28f + animTick*0.012f;
                int px = WINDOW_W/2 + (int)(cosf(ang)*250);
                int py = 200 + (int)(sinf(ang)*100);
                HPEN pen = CreatePen(PS_SOLID, 1, Palette::GOLD);
                HPEN old = (HPEN)SelectObject(ctx.hdc, pen);
                MoveToEx(ctx.hdc, WINDOW_W/2, 200, nullptr);
                LineTo(ctx.hdc, px, py);
                SelectObject(ctx.hdc, old);
                DeleteObject(pen);
            }
            SpriteRenderer::drawHero(ctx, WINDOW_W/2-6*SCALE, 100,
                                     SCALE, AnimPhase::IDLE, animTick);
        } else {
            SpriteRenderer::drawHero(ctx, WINDOW_W/2-6*SCALE, 100,
                                     SCALE, AnimPhase::HIT, animTick);
        }

        COLORREF titleCol = won ? Palette::GOLD : Palette::HP_RED;
        std::wstring title = won ? L"VICTORY!" : L"DEFEATED!";

        // Shadow layers for depth
        for (int i = 4; i >= 0; --i)
            ctx.drawTextCentered(WINDOW_W/2, 284+i, title,
                                 RGB(GetRValue(titleCol)/3,
                                     GetGValue(titleCol)/3,
                                     GetBValue(titleCol)/3), 50+i, true);
        ctx.drawTextCentered(WINDOW_W/2, 284, title, titleCol, 50, true);

        ctx.drawTextCentered(WINDOW_W/2, 355, resultMsg, Palette::WHITE, 18);
        if (!won)
            ctx.drawTextCentered(WINDOW_W/2, 385,
                                 L"The darkness claims another soul...",
                                 RGB(140, 50, 50), 15);

        particles.draw(ctx);
        for (auto& b : buttons) b.draw(ctx);
    }
};

// ─────────────────────────────────────────────
//  WINDOW PROCEDURE
// ─────────────────────────────────────────────
static Game* g_game = nullptr;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        SetTimer(hwnd, 1, 33, nullptr);   // ~30 FPS
        return 0;
    case WM_TIMER:
        if (g_game) { g_game->update(); InvalidateRect(hwnd,nullptr,FALSE); }
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (g_game) g_game->draw(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE:
        if (g_game) g_game->onMouseMove(LOWORD(lParam), HIWORD(lParam));
        return 0;
    case WM_LBUTTONDOWN:
        if (g_game) g_game->onLButton(LOWORD(lParam), HIWORD(lParam));
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) PostQuitMessage(0);
        return 0;
    case WM_DESTROY:
        KillTimer(hwnd, 1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ─────────────────────────────────────────────
//  ENTRY POINT
// ─────────────────────────────────────────────
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    const wchar_t* CLS = L"PixelBattleArena";

    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = CLS;
    wc.hIcon         = LoadIcon(nullptr, IDI_APPLICATION);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    RegisterClassExW(&wc);

    // Center on screen (fixed size, no resize)
    RECT r = { 0, 0, WINDOW_W, WINDOW_H };
    DWORD style = WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX;
    AdjustWindowRect(&r, style, FALSE);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    int sx = GetSystemMetrics(SM_CXSCREEN);
    int sy = GetSystemMetrics(SM_CYSCREEN);

    HWND hwnd = CreateWindowExW(0, CLS,
        L"Pixel Battle Arena  |  Dark Fantasy RPG",
        style,
        (sx-ww)/2, (sy-wh)/2, ww, wh,
        nullptr, nullptr, hInst, nullptr);

    Game game;
    g_game = &game;
    game.setWindow(hwnd);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    g_game = nullptr;
    return (int)msg.wParam;
}
