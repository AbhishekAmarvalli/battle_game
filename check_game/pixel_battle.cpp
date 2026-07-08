/**
 * PixelBattle Arena - A Visual Turn-Based RPG
 * Now rendered with real GDI+ image assets (PNG/GIF) instead of
 * procedural rectangle art. See sprite_gif.hpp for the loader.
 *
 * Asset layout required next to the .exe:
 *   assets/hero.png     assets/goblin.png
 *   assets/knight.png   assets/boss.png
 *   assets/won.png      assets/lost.gif
 *
 * Compile:
 *   g++ -O2 -std=c++17 pixel_battle.cpp -o pixel_battle.exe -mwindows -lgdiplus -lgdi32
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
#include <algorithm>

#include "sprite_gif.hpp"

// ─────────────────────────────────────────────
//  CONSTANTS & ENUMS
// ─────────────────────────────────────────────
constexpr int WINDOW_W  = 900;
constexpr int WINDOW_H  = 600;

enum class GameState   { MAIN_MENU, MODE_SELECT, BATTLE, WIN, LOSE };
enum class BattleAction{ NONE, ATTACK, DEFEND, SPECIAL, HEAL, QUIT };
enum class AnimPhase   { IDLE, ATTACKING, HIT, DEAD };

// ─────────────────────────────────────────────
//  COLOR PALETTE (HUD / UI only now — character art comes from images)
// ─────────────────────────────────────────────
namespace Palette {
    constexpr COLORREF HP_RED       = RGB(220, 50, 50);
    constexpr COLORREF HP_GREEN     = RGB(50, 220, 80);
    constexpr COLORREF HP_YELLOW    = RGB(220, 200, 50);
    constexpr COLORREF HP_BG        = RGB(40, 40, 40);
    constexpr COLORREF WHITE        = RGB(255, 255, 255);
    constexpr COLORREF GOLD         = RGB(255, 215, 0);
    constexpr COLORREF SHADOW       = RGB(0, 0, 0);

    constexpr COLORREF PARTICLE_HIT  = RGB(255, 100, 40);
    constexpr COLORREF PARTICLE_HEAL = RGB(100, 255, 150);
    constexpr COLORREF PARTICLE_SPEC = RGB(200, 100, 255);

    constexpr COLORREF BTN_NORMAL   = RGB(30, 18, 55);
    constexpr COLORREF BTN_HOVER    = RGB(55, 35, 90);
    constexpr COLORREF BTN_BORDER   = RGB(100, 60, 140);
    constexpr COLORREF BTN_TEXT     = RGB(220, 210, 240);
    constexpr COLORREF LOG_BG       = RGB(12, 8, 28);
    constexpr COLORREF LOG_BORDER   = RGB(60, 35, 90);
}

// ─────────────────────────────────────────────
//  DRAWING CONTEXT HELPER (GDI, for HUD/text/buttons)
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
//  PARTICLE SYSTEM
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
//  BASE CHARACTER CLASS
//  (No more per-pixel drawSprite — art comes from the shared
//   scene backdrop. Character still owns stats + phase/animation
//   state so combat logic and the backdrop punch-zoom stay in sync.)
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
        phase      = isAlive() ? AnimPhase::HIT : AnimPhase::DEAD;
        flashTimer = 15;
    }

    void heal(int amt) { hp = std::min(hp + amt, maxHp); }

    void tick() {
        ++animFrame;
        if (flashTimer > 0) {
            --flashTimer;
            if (flashTimer == 0 && phase != AnimPhase::DEAD) phase = AnimPhase::IDLE;
        }
    }

    void triggerAttack() {
        if (phase == AnimPhase::DEAD) return;
        phase      = AnimPhase::ATTACKING;
        flashTimer = 20;
    }

    static AnimAction toAnimAction(AnimPhase p) {
        switch (p) {
            case AnimPhase::IDLE:      return AnimAction::IDLE;
            case AnimPhase::ATTACKING: return AnimAction::ATTACK;
            case AnimPhase::HIT:       return AnimAction::HIT;
            case AnimPhase::DEAD:      return AnimAction::DEATH;
        }
        return AnimAction::IDLE;
    }

    virtual int  attack()        = 0;
    virtual int  specialAttack() = 0;
    virtual int  defend(int dmg) = 0;
    virtual std::wstring getType() const = 0;
};

// ─────────────────────────────────────────────
//  PLAYER CLASS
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

    int attack() override { return atk + rand() % 6; }

    int specialAttack() override {
        if (mana < 20) return -1;
        mana -= 20;
        if (rand() % 2) return 2 * atk + rand() % 10;
        return 0;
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

    std::wstring getType() const override { return L"Player"; }
};

// ─────────────────────────────────────────────
//  ENEMY HIERARCHY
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
    std::wstring getType() const override { return L"Newbie"; }
};

class MediumEnemy : public Enemy {
public:
    MediumEnemy() : Enemy(110, 15, L"Death Knight") {}
    int attack() override { return 10 + rand() % 12; }
    std::wstring getType() const override { return L"Medium"; }
};

class BossEnemy : public Enemy {
public:
    BossEnemy() : Enemy(160, 25, L"Void Reaver") {}
    int attack() override {
        if (rand() % 5 == 0) return 2 * atk + rand() % 10;
        return atk + rand() % 8;
    }
    std::wstring getType() const override { return L"Boss"; }
};

// ─────────────────────────────────────────────
//  ENEMY FACTORY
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
//  BATTLE LOG
// ─────────────────────────────────────────────
class BattleLog {
    std::vector<std::wstring> lines;
    static constexpr int MAX = 7;
public:
    void add(const std::wstring& msg) {
        lines.push_back(msg);
        if ((int)lines.size() > MAX) lines.erase(lines.begin());
    }
    void clear() { lines.clear(); }

    void draw(const Ctx& ctx, int x, int y, int w, int h) const {
        ctx.roundRect(x, y, w, h, Palette::LOG_BG, Palette::LOG_BORDER);
        ctx.drawText(x + 10, y + 8, L"[ Battle Log ]", Palette::GOLD, 14, true);
        for (int i = 0; i < (int)lines.size(); ++i) {
            COLORREF col = (i == (int)lines.size()-1) ? Palette::WHITE : RGB(140,120,180);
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
        COLORREF fill   = disabled ? RGB(20,12,35) : hovered ? Palette::BTN_HOVER : Palette::BTN_NORMAL;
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
    ctx.drawText(x + 4, y, L"MP " + std::to_wstring(mana) + L"/60", RGB(180, 150, 240), 11);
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
//  MAIN GAME CLASS
// ─────────────────────────────────────────────
class Game {
    HWND hwnd     = nullptr;
    HDC  memDC    = nullptr;
    HBITMAP memBmp = nullptr;

    GameState    state      = GameState::MAIN_MENU;
    BattleAction pendingAct = BattleAction::NONE;
    bool         gameMode   = false;
    int          level      = 1;
    int          animTick   = 0;
    std::wstring resultMsg;

    Player                   player;
    std::unique_ptr<Enemy>   enemy;

    ParticleSystem particles;
    BattleLog      log;

    std::vector<Button> buttons;
    POINT mousePos = {0, 0};

    // Image-driven rendering
    BackdropRenderer backdrop;
    GifClip lostClip;
    UINT    lostFrame    = 0;
    int     lostAccumMs  = 0;

public:
    Game() { srand((unsigned)time(nullptr)); }

    ~Game() {
        if (memBmp) DeleteObject(memBmp);
        if (memDC)  DeleteDC(memDC);
    }

    void loadAssets() {
        SceneBank::instance().get(L"hero");
        SceneBank::instance().get(L"goblin");
        SceneBank::instance().get(L"knight");
        SceneBank::instance().get(L"boss");
        SceneBank::instance().get(L"won");
        lostClip.load(L"assets\\lost.gif");
    }

    void setWindow(HWND h) {
        hwnd = h;
        HDC hdc = GetDC(h);
        memDC  = CreateCompatibleDC(hdc);
        memBmp = CreateCompatibleBitmap(hdc, WINDOW_W, WINDOW_H);
        SelectObject(memDC, memBmp);
        ReleaseDC(h, hdc);
        loadAssets();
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
            if (idx == 0) { player = Player(); level = 1; state = GameState::MODE_SELECT; buildModeSelect(); }
            else if (idx == 1) {
                Player tmp; int lv = 1;
                if (loadGame(tmp, lv)) { player = tmp; level = lv; }
                state = GameState::MODE_SELECT;
                buildModeSelect();
            } else if (idx == 2) { PostQuitMessage(0); }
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
            if (dmg == -1) { msg = L"Not enough MP!"; break; }
            if (dmg == 0)  { msg = L"Berserk missed!"; break; }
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

        if (!enemy->isAlive()) {
            log.add(enemy->getName() + L" defeated!");
            particles.emit(630, 250, Palette::GOLD, 30, 5.f);
            saveGame(player, level);

            if (!gameMode) {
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
            } else {
                player.heal(10);
                level = 1 + rand() % 3;
                enemy = EnemyFactory::create(level);
                log.add(L"A wild " + enemy->getName() + L" appeared!");
            }
            return;
        }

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
        const int elapsedMs = 33;
        ++animTick;
        player.tick();
        if (enemy) enemy->tick();
        particles.update(1.f / 30.f);

        AnimAction curAction = AnimAction::IDLE;
        if (state == GameState::BATTLE) {
            bool anyAttacking = (player.getPhase() == AnimPhase::ATTACKING) ||
                                 (enemy && enemy->getPhase() == AnimPhase::ATTACKING);
            bool anyHit       = (player.getPhase() == AnimPhase::HIT) ||
                                 (enemy && enemy->getPhase() == AnimPhase::HIT);
            if (anyAttacking) curAction = AnimAction::ATTACK;
            else if (anyHit)  curAction = AnimAction::HIT;
        }
        backdrop.update(curAction, elapsedMs);

        if (lostClip.valid() && lostClip.getFrameCount() > 1) {
            lostAccumMs += elapsedMs;
            UINT delay = lostClip.getDelayMs(lostFrame);
            while (lostAccumMs >= (int)delay) {
                lostAccumMs -= (int)delay;
                lostFrame = (lostFrame + 1) % lostClip.getFrameCount();
                delay = lostClip.getDelayMs(lostFrame);
            }
        }
    }

    // ── DRAW ───────────────────────────────────
    void draw(HDC targetDC) {
        Ctx ctx{ memDC };
        Gdiplus::Graphics g(memDC);

        drawSceneBackdrop(g);

        switch (state) {
        case GameState::MAIN_MENU:   drawMainMenu(ctx);        break;
        case GameState::MODE_SELECT: drawModeSelect(ctx);      break;
        case GameState::BATTLE:      drawBattle(ctx, g);       break;
        case GameState::WIN:         drawResult(ctx, g, true); break;
        case GameState::LOSE:        drawResult(ctx, g, false);break;
        }

        BitBlt(targetDC, 0, 0, WINDOW_W, WINDOW_H, memDC, 0, 0, SRCCOPY);
    }

    // Chooses which full-scene image is "in view" and draws it stretched
    // to the window, with a subtle breathing pulse and an attack/hit punch-zoom.
    void drawSceneBackdrop(Gdiplus::Graphics& g) {
        std::wstring key = L"hero";
        if (state == GameState::BATTLE && enemy) {
            if      (enemy->getType() == L"Newbie") key = L"goblin";
            else if (enemy->getType() == L"Medium") key = L"knight";
            else if (enemy->getType() == L"Boss")   key = L"boss";
        }
        backdrop.draw(g, SceneBank::instance().get(key), 0, 0, WINDOW_W, WINDOW_H);
    }

    void drawMainMenu(const Ctx& ctx) {
        for (int i = 4; i >= 0; --i) {
            int gR = 80 + i*15, gG = 30 + i*10, gB = 20 + i*5;
            ctx.drawTextCentered(WINDOW_W/2, 40+i, L"PIXEL BATTLE ARENA",
                                 RGB(gR, gG, gB), 38+i, true);
        }
        ctx.drawTextCentered(WINDOW_W/2, 40, L"PIXEL BATTLE ARENA", Palette::GOLD, 38, true);
        ctx.drawTextCentered(WINDOW_W/2, 88, L"Struggle against the darkness", RGB(220,210,240), 16);

        for (auto& b : buttons) b.draw(ctx);

        ctx.drawTextCentered(WINDOW_W/2, WINDOW_H-24,
                             L"Click buttons to play  |  ESC to quit", RGB(230,220,240), 13);
    }

    void drawModeSelect(const Ctx& ctx) {
        // Dark translucent panel so text is readable over the hero backdrop
        ctx.fillRect(0, 0, WINDOW_W, WINDOW_H, RGB(0,0,0)); // fallback if no image loaded
        ctx.roundRect(WINDOW_W/2-360, 40, 720, 420, RGB(8,6,20), RGB(70,45,100));

        ctx.drawTextCentered(WINDOW_W/2, 60, L"CHOOSE YOUR PATH", Palette::GOLD, 30, true);
        ctx.drawTextCentered(WINDOW_W/2, 105, L"How will you face the darkness?", RGB(200,180,220), 16);

        ctx.roundRect(WINDOW_W/2-330, 160, 300, 150, RGB(12,8,28), RGB(50,90,50));
        ctx.drawTextCentered(WINDOW_W/2-180, 175, L"Manual Mode", RGB(80, 200, 80), 18, true);
        const wchar_t* ml[] = {
            L"> Level 1 -> 2 -> 3 progression",
            L"> +15 HP bonus between battles",
            L"> Auto-save after each fight",
            L"> Clear all 3 to WIN the game!"
        };
        for (int i = 0; i < 4; ++i)
            ctx.drawText(WINDOW_W/2-315, 205+i*22, ml[i], RGB(160, 190, 160), 13);

        ctx.roundRect(WINDOW_W/2+30, 160, 300, 150, RGB(12,8,28), RGB(90,40,90));
        ctx.drawTextCentered(WINDOW_W/2+180, 175, L"Creative Mode", RGB(210, 100, 210), 18, true);
        const wchar_t* cr[] = {
            L"> Fight any enemy anytime",
            L"> Endless battles until defeat",
            L"> +10 HP after every win",
            L"> Test your limits!"
        };
        for (int i = 0; i < 4; ++i)
            ctx.drawText(WINDOW_W/2+45, 205+i*22, cr[i], RGB(190, 160, 190), 13);

        for (auto& b : buttons) b.draw(ctx);
    }

    void drawBattle(const Ctx& ctx, Gdiplus::Graphics& g) {
        if (!enemy) return;

        particles.draw(ctx);

        // Translucent HUD strip so text stays legible over the painted scene
        Gdiplus::SolidBrush hudBrush(Gdiplus::Color(190, 6, 4, 16));
        g.FillRectangle(&hudBrush, 0, 0, WINDOW_W, 82);
        ctx.fillRect(0, 80, WINDOW_W, 2, RGB(40, 25, 65));

        drawHealthBar(ctx, 20, 8,  300, player.getHp(), player.getMaxHp(), L"SWORDSMAN");
        drawManaBar  (ctx, 20, 32, 300, player.getMana());
        ctx.drawText(20, 50, L"Heals: " + std::to_wstring(player.getHealCount()), RGB(80,220,120), 13);

        drawHealthBar(ctx, WINDOW_W-320, 8, 300, enemy->getHp(), enemy->getMaxHp(), enemy->getName());

        ctx.roundRect(WINDOW_W/2-50, 8, 100, 28, RGB(30,18,55), Palette::BTN_BORDER);
        ctx.drawTextCentered(WINDOW_W/2, 14, L"LVL " + std::to_wstring(level), Palette::GOLD, 14, true);

        log.draw(ctx, 698, 88, 195, 175);

        for (int i = 0; i < (int)buttons.size(); ++i) {
            bool disabled = (i == 2 && player.getMana() < 20) ||
                            (i == 3 && player.getHealCount() == 0);
            buttons[i].draw(ctx, disabled);
        }

        ctx.drawTextCentered(WINDOW_W/2, 450, L"── YOUR TURN ──", Palette::GOLD, 14, true);
        ctx.drawText(WINDOW_W-148, WINDOW_H-20,
                     gameMode ? L"Creative Mode" : L"Manual Mode", RGB(230,220,240), 13);
    }

    void drawResult(const Ctx& ctx, Gdiplus::Graphics& g, bool won) {
        ctx.fillRect(0, 0, WINDOW_W, WINDOW_H, RGB(5, 3, 15));

        g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
        if (won) {
            StaticImage& wonImg = SceneBank::instance().get(L"won");
            if (wonImg.valid())
                g.DrawImage(wonImg.get(), WINDOW_W/2 - 90, 90, 180, 180);
        } else {
            if (lostClip.valid()) {
                lostClip.selectFrame(lostFrame);
                g.DrawImage(lostClip.get(), WINDOW_W/2 - 90, 90, 180, 180);
            }
        }

        COLORREF titleCol = won ? Palette::GOLD : Palette::HP_RED;
        std::wstring title = won ? L"VICTORY!" : L"DEFEATED!";
        for (int i = 4; i >= 0; --i)
            ctx.drawTextCentered(WINDOW_W/2, 300+i, title,
                RGB(GetRValue(titleCol)/3, GetGValue(titleCol)/3, GetBValue(titleCol)/3), 50+i, true);
        ctx.drawTextCentered(WINDOW_W/2, 300, title, titleCol, 50, true);

        ctx.drawTextCentered(WINDOW_W/2, 370, resultMsg, Palette::WHITE, 18);
        if (!won)
            ctx.drawTextCentered(WINDOW_W/2, 398,
                                 L"The darkness claims another soul...", RGB(220,120,120), 15);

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
        SetTimer(hwnd, 1, 33, nullptr);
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
    GdiplusInit::init();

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
    GdiplusInit::shutdown();
    return (int)msg.wParam;
}
