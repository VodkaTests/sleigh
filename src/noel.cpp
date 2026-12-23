// SLEIGH's own pages: Christmas, Gifts, Advent Calendar, and Jason & Lucia's status.
//
// Everything here goes through helpers the rest of the menu already uses (weather.cpp's snow, vcustom's paint, the
// wallet's own transaction, weapons::giveMe, vehicles::spawnWith, the relationship and criminal profile setters), so
// this file holds no game address of its own. UI fiber, except the jobs it posts (worker fiber).
#include "kerosene.h"

#include <algorithm>
#include <cmath>
#include <deque>

namespace noel {
namespace {
constexpr const char* kNew = KEROSENE_VERSION_STRING;
int rnd(int n) { return n > 0 ? rand() % n : 0; }
float rndf(float lo, float hi) { return lo + (hi - lo) * float(rand() % 10001) / 10000.f; }
float frac(float v) { return v - std::floor(v); }
float hash(int i) { return frac(std::sin(float(i) * 12.9898f) * 43758.5453f); }
bool ready() {
    const Ped me = game::me();
    if (game::exists(me) && !ENTITY::IS_ENTITY_DEAD(me)) return true;
    util::notify("You need to be in control of your character first");
    return false;
}

// ---- dates (the PC's clock) ----
SYSTEMTIME today() { SYSTEMTIME t; GetLocalTime(&t); return t; }
int64_t seconds(const SYSTEMTIME& t) {
    FILETIME f;
    if (!SystemTimeToFileTime(&t, &f)) return 0;
    return int64_t((uint64_t(f.dwHighDateTime) << 32 | f.dwLowDateTime) / 10000000ull);
}
std::string countdownText() {
    const SYSTEMTIME t = today();
    if (t.wMonth == 12 && t.wDay == 25) return i18n::tr("Merry Christmas!");
    if (t.wMonth == 1 && t.wDay == 1) return i18n::tr("Happy New Year!");
    SYSTEMTIME to{};
    const bool newYear = t.wMonth == 12 && t.wDay > 25;
    to.wYear = WORD(newYear ? t.wYear + 1 : t.wYear);
    to.wMonth = newYear ? 1 : 12;
    to.wDay = newYear ? 1 : 25;
    const int64_t s = std::max<int64_t>(0, seconds(to) - seconds(t));
    const std::string left = s >= 86400 ? util::fmt("%dd %02dh %02dm", int(s / 86400), int(s / 3600 % 24), int(s / 60 % 60))
                                        : util::fmt("%02d:%02d:%02d", int(s / 3600), int(s / 60 % 60), int(s % 60));
    return i18n::tr(newYear ? "New Year in" : "Christmas in") + " " + left;
}

// ============================================================================================
//  Christmas: snow, lights, the countdown, paint and the sleigh
// ============================================================================================
int g_snowPick = 0;
bool g_flakes = false, g_frost = false, g_lights = false, g_count = false;
int g_flakeCount = 70;
float g_wind = 0.15f;
int g_lightMode = 0;
const char* const kLightModes[] = {"Mix", "Twinkle", "Chase", "Breathe", "Steady"};

struct Coat { const char* name; uint32_t a, b; };
const Coat kCoats[] = {{"Santa Red & White", 0xC01420, 0xF2F2F2}, {"Elf Green & Gold", 0x0F6B34, 0xE0B040},
                       {"Candy Cane", 0xF2F2F2, 0xC01420},        {"Snow White & Silver", 0xF4F6FA, 0xA8B0BA},
                       {"Midnight & Gold", 0x101830, 0xE0B040},   {"Gingerbread", 0x6B3A1C, 0xF0E0C8}};
int g_coat = 0;
void paintNow(int i, bool say) {
    const Vehicle v = game::vehicle();
    if (!game::exists(v)) { if (say) util::notify("Get in a vehicle first"); return; }
    const Coat& c = kCoats[std::clamp(i, 0, int(std::size(kCoats)) - 1)];
    const bool ok = vcustom::paintBoth(v, c.a, c.b);
    if (say) util::notify(ok ? "Painted: %s" : "%s: this vehicle can't be painted", i18n::tr(c.name).c_str());
}

bool g_carLights = false;
float g_carEvery = 2.5f;
double g_carNext = 0;
int g_carStep = 0;
void carLightsTick(double now) {
    if (!g_carLights || now < g_carNext) return;
    g_carNext = now + std::max(1.5f, g_carEvery);
    const Vehicle v = game::vehicle();
    if (!game::exists(v) || !game::driverSeat()) return;
    static const uint32_t kCycle[][2] = {{0xC01420, 0x0F6B34}, {0x0F6B34, 0xE0B040}, {0xE0B040, 0xF2F2F2}, {0xF2F2F2, 0xC01420}};
    const auto& c = kCycle[g_carStep++ % 4];
    vcustom::paintBoth(v, c[0], c[1]);
}

// Santa's Sleigh: an open car or a golf cart, painted red and gold, that flies.
struct Ride { const char* model; const char* name; };
const Ride kRides[] = {{"caddy", "Caddy"}, {"banshee", "Banshee"}, {"cheetah2", "Cheetah Classic"}, {"infernus2", "Infernus Classic"}, {"sandkingxt", "Sandking XT"}};
int g_ride = 0;
// Set by the spawn's job, finished on the UI fiber (paint belongs there). Both are script fibers of one thread.
Vehicle g_sleigh;
double g_sleighUntil = 0, g_sleighPaint = 0;
void callSleigh(const char* model) {
    if (!ready()) return;
    vehicles::spawnWith(util::modelKey(model), i18n::tr("Santa's Sleigh"), "", [](const Vehicle& v) {
        g_sleigh = v;
        g_sleighPaint = util::now() + 1.2;  // once its parts are there
        g_sleighUntil = util::now() + 10.0;
    });
}
void sleighTick(double now) {
    if (!g_sleigh.valid() || now < g_sleighPaint) return;
    const bool there = game::exists(g_sleigh);
    if (there && vcustom::paintBoth(g_sleigh, 0xB0101C, 0xE0B040)) {
        tricks::setFlyingCar(true);
        util::notify("Santa's Sleigh is ready: hold Shift (A) to take off");
        g_sleigh = Vehicle{};
    } else if (!there || now > g_sleighUntil) {
        if (there) { tricks::setFlyingCar(true); util::notify("Santa's Sleigh is ready, in its own colours"); }
        g_sleigh = Vehicle{};
    } else {
        g_sleighPaint = now + 0.5;
    }
}

void deckTheHalls() {
    if (!ready()) return;
    weather::setSnow(4);
    g_snowPick = weather::snowLevel();
    g_lights = g_count = g_frost = true;
    paintNow(0, false);
    util::notify("The halls are decked: snow, lights and frost");
}
void packAway() {
    weather::setSnow(0);
    g_snowPick = 0;
    g_lights = g_count = g_frost = g_flakes = g_carLights = false;
    util::notify("Decorations packed away until next year");
}

// ============================================================================================
//  Presents: boxes that fall round you, with cash to pick up beside them
// ============================================================================================
const char* const kBoxes[] = {"prop_am_box_cardboard_01a", "prop_am_box_cardboard_02a", "prop_am_box_cardboard_04a", "prop_am_box_cardboard_06a",
                              "prop_am_box_cardboard_09a"};
constexpr const char* kCashRoll = "prop_am_com_cash_roll_pocket_01a";
std::deque<Object> g_boxes;
int g_boxCount = 6, g_boxKeep = 30;
bool g_boxCash = true, g_boxRain = false;
float g_boxEvery = 4.f;
double g_boxNext = 0;
int g_boxOwed = 0;
bool g_boxBusy = false;
int g_boxRun = 0;  // Clean Up moves it on: a job in progress stops there

void trimBoxes(size_t keep) {
    g_boxes.erase(std::remove_if(g_boxes.begin(), g_boxes.end(), [](const Object& o) { return !game::exists(o); }), g_boxes.end());
    while (g_boxes.size() > keep) {
        Entity e = g_boxes.front();
        g_boxes.pop_front();
        game::deleteEntity(e);
    }
}
void clearBoxes() {
    ++g_boxRun;
    g_boxOwed = 0;
    trimBoxes(0);
}
bool dropObject(const char* model, Vector3 at, Vector3 vel) {
    const uint64_t key = util::modelKey(model);
    if (!game::loadModel(key, 3000)) return false;
    Object o;
    const bool ok = game::createObject(key, at, &o) && game::exists(o);
    if (ok) {
        ENTITY::FREEZE_ENTITY_POSITION(o, FALSE);
        ENTITY::SET_ENTITY_DYNAMIC(o, TRUE);
        ENTITY::SET_ENTITY_VELOCITY(o, vel);
        g_boxes.push_back(o);
    }
    game::releaseModel(key);
    return ok;
}
void dropPresents(int n) {
    g_boxOwed = std::min(g_boxOwed + n, 40);
    if (g_boxBusy) return;
    g_boxBusy = true;
    const int run = g_boxRun;
    if (!jobs::post("Dropping presents", [run] {
            int made = 0, failed = 0;
            while (g_boxOwed > 0 && run == g_boxRun && failed < 4) {
                --g_boxOwed;
                const Ped me = game::me();
                if (!game::exists(me)) break;
                const Vector3 c = game::coords(me);
                const float a = rndf(0.f, 6.283f), r = rndf(3.f, 9.f);
                const Vector3 at = game::vec(c.x + std::cos(a) * r, c.y + std::sin(a) * r, c.z + rndf(7.f, 11.f));
                if (dropObject(kBoxes[rnd(int(std::size(kBoxes)))], at, game::vec(0, 0, -2.f))) ++made;
                else ++failed;
                if (g_boxCash && run == g_boxRun) dropObject(kCashRoll, game::vec(at.x + 0.5f, at.y, at.z), game::vec(0, 0, -2.f));
                trimBoxes(size_t(std::max(4, g_boxKeep)));
                WAIT(60);
            }
            if (failed >= 4) { g_boxOwed = 0; g_boxRain = false; }
            if (!made && failed) util::notify("The presents didn't load here. Try again outside");
            util::log("noel: %d presents dropped, %d failed", made, failed);
            g_boxBusy = false;
        }))
        g_boxBusy = false;
}
void rainTick(double now) {
    if (!g_boxRain || now < g_boxNext) return;
    g_boxNext = now + std::max(1.f, g_boxEvery);
    if (g_boxOwed == 0) dropPresents(1);
}

// ============================================================================================
//  Gifts
// ============================================================================================
enum class G : uint8_t { Cash, Weapon, Car, Heal, Armour, Clean, Snow, Paint, Dance, Boxes, Love, Coal, Sleigh, Grand };
struct Gift { G kind; int n; const char* what; const char* model; };
constexpr int kWeaponRifle = 0x7537DA1A, kWeaponSmg = 0x4BEF5D10, kWeaponBar = 0x7B806ACE;

void giveCash(int amount) {
    jobs::post("Wrapping your cash", [amount] {
        const Ped me = game::me();
        int64_t before = 0, after = 0;
        const wallet::Result r = game::exists(me) ? wallet::credit(me, amount, &before, &after) : wallet::Result::NoPlayer;
        util::log("noel: cash gift %d: %s (%lld -> %lld)", amount, wallet::text(r), (long long)before, (long long)after);
        if (r == wallet::Result::Ok) util::notify("$%d in your wallet", int(after > before ? after - before : amount));
        else util::notify("The cash couldn't be paid in: %s", i18n::tr(wallet::text(r)).c_str());
    });
}
void open(const Gift& g) {
    switch (g.kind) {
        case G::Cash: giveCash(g.n); break;
        case G::Weapon: weapons::giveMe(uint32_t(g.n)); break;
        case G::Car: vehicles::spawnWith(util::modelKey(g.model), g.what, "", [](const Vehicle&) {}); break;
        case G::Heal: player::giftHeal(); util::notify("Hot chocolate: full health"); break;
        case G::Armour: player::giftArmour(); break;
        case G::Clean: player::giftClearWanted(); break;
        case G::Snow: weather::setSnow(std::clamp(g.n, 1, weather::snowLevels() - 1)); g_snowPick = weather::snowLevel(); util::notify("Let it snow"); break;
        case G::Paint: paintNow(g.n < 0 ? rnd(int(std::size(kCoats))) : g.n, true); break;
        case G::Dance: tricks::dance(g.n); break;
        case G::Boxes: dropPresents(g.n); util::notify("Look up!"); break;
        case G::Love: if (relation::supported()) relation::setTo(int(std::lround(std::max(0.f, relation::current()))) + g.n); else giveCash(500); break;
        case G::Coal: util::notify("A lump of coal. Try being nicer"); break;
        case G::Sleigh: callSleigh(kRides[1].model); break;
        case G::Grand:
            player::giftHeal();
            giveCash(20000);
            dropPresents(12);
            callSleigh(kRides[1].model);
            util::notify("Merry Christmas from SLEIGH!");
            break;
    }
}
// Secret Santa's sack. Coal is rare, and Love changes the story, so it isn't in it.
const Gift kSack[] = {{G::Cash, 250, "Pocket money", nullptr},  {G::Cash, 1000, "A Christmas bonus", nullptr}, {G::Cash, 5000, "A fat envelope", nullptr},
                      {G::Weapon, kWeaponSmg, "VF5 SMG", nullptr}, {G::Weapon, kWeaponRifle, "W-14 Rifle", nullptr},
                      {G::Weapon, kWeaponBar, "Tennis Racket", nullptr}, {G::Car, 0, "Banshee", "banshee"}, {G::Car, 0, "Sandking XT", "sandkingxt"},
                      {G::Heal, 0, "Hot chocolate", nullptr},   {G::Armour, 0, "A knitted armour vest", nullptr}, {G::Boxes, 5, "Falling presents", nullptr},
                      {G::Dance, 1, "A Christmas party", nullptr}, {G::Coal, 0, "Coal", nullptr}};
std::string g_lastGift;
void secretSanta() {
    if (!ready()) return;
    const Gift& g = kSack[rnd(int(std::size(kSack)))];
    g_lastGift = g.what;
    util::notify("Secret Santa brought: %s", i18n::tr(g.what).c_str());
    open(g);
}

// Naughty or Nice: the person you aim at, or everyone on foot around you.
bool judgeable(const Ped& p) {
    return p.valid() && game::exists(p) && ENTITY::IS_ENTITY_A_PED(p) && !ENTITY::IS_ENTITY_DEAD(p) && !PED::IS_PED_A_PLAYER(p) &&
           !wardrobe::isStoryCharacter(p) && !PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE);
}
float g_naughtyPush = 9.f;
void naughty(const Ped& p) {
    PED::SET_PED_CAN_RAGDOLL(p, TRUE);
    engine::entity::push(toHandle(p), {rndf(-2.f, 2.f), rndf(-2.f, 2.f), g_naughtyPush});
}
void nice(const std::vector<Ped>& who) {
    std::vector<Vector3> at;
    for (const Ped& p : who) at.push_back(game::coords(p));
    if (at.empty()) return;
    const int run = g_boxRun;
    jobs::post("Nice list", [at, run] {
        for (const Vector3& v : at) {
            if (run != g_boxRun) return;
            dropObject(kCashRoll, game::vec(v.x + 0.6f, v.y, v.z + 1.2f), game::vec(0, 0, 1.f));
            trimBoxes(size_t(std::max(4, g_boxKeep)));
            WAIT(0);
        }
    });
}
void judgeAimed(bool good) {
    const Ped p = game::recentAimedPed(3.0);
    if (!judgeable(p)) return util::notify("Aim at someone on foot first (not Jason or Lucia)");
    if (good) nice({p}); else naughty(p);
    util::notify(good ? "On the nice list: cash for them" : "On the naughty list!");
}
void judgeAll() {
    if (!ready()) return;
    std::vector<Ped> good;
    int bad = 0;
    for (const Ped& p : game::nearbyPeds(30.f, 24)) {
        if (!judgeable(p)) continue;
        if (rnd(2) && good.size() < 8) good.push_back(p);
        else { naughty(p); ++bad; }
    }
    nice(good);
    if (good.empty() && !bad) util::notify("Nobody on foot near you");
    else util::notify("Santa checked his list: %d nice, %d naughty", int(good.size()), bad);
}

// The Twelve Days: one gift every few seconds, twelve in all.
int g_day12 = 0;
double g_day12Next = 0;
const Gift kTwelve[12] = {{G::Heal, 0, "a cup of hot chocolate", nullptr}, {G::Snow, 2, "two hours of snow", nullptr}, {G::Cash, 300, "three hundred dollars", nullptr},
                          {G::Armour, 0, "a knitted vest", nullptr}, {G::Boxes, 5, "five falling presents", nullptr}, {G::Dance, 6, "a dance", nullptr},
                          {G::Weapon, kWeaponBar, "a tennis racket", nullptr}, {G::Cash, 800, "eight hundred dollars", nullptr}, {G::Dance, 1, "a street party", nullptr},
                          {G::Boxes, 10, "ten falling presents", nullptr}, {G::Snow, 4, "a proper snowfall", nullptr}, {G::Sleigh, 0, "Santa's Sleigh", nullptr}};
void twelveTick(double now) {
    if (g_day12 <= 0 || now < g_day12Next) return;
    const Ped me = game::me();
    if (!game::exists(me) || ENTITY::IS_ENTITY_DEAD(me)) { g_day12 = 0; return; }
    const int i = g_day12 - 1;
    util::notify("Day %d of Christmas: %s", i + 1, i18n::tr(kTwelve[i].what).c_str());
    open(kTwelve[i]);
    g_day12 = g_day12 >= 12 ? 0 : g_day12 + 1;
    g_day12Next = now + 7.0;
}

// Santa's Surprises: something festive every so often while it's on.
bool g_surprise = false;
int g_surpriseEvery = 60;
double g_surpriseNext = 0;
void surpriseTick(double now) {
    if (!g_surprise) { g_surpriseNext = 0; return; }
    if (g_surpriseNext <= 0) { g_surpriseNext = now + g_surpriseEvery; return; }
    if (now < g_surpriseNext) return;
    g_surpriseNext = now + g_surpriseEvery;
    const Ped me = game::me();
    if (!game::exists(me) || ENTITY::IS_ENTITY_DEAD(me)) return;
    switch (rnd(6)) {
        case 0: weather::setSnow(1 + rnd(weather::snowLevels() - 1)); g_snowPick = weather::snowLevel(); util::notify("Surprise: the weather turned"); break;
        case 1: util::notify("Surprise: presents!"); dropPresents(6); break;
        case 2: util::notify("Surprise: everybody dance"); tricks::dance(1 + rnd(5)); break;
        case 3: judgeAll(); break;
        case 4: if (game::vehicle().valid()) paintNow(rnd(int(std::size(kCoats))), true); else secretSanta(); break;
        default: secretSanta(); break;
    }
}

// ============================================================================================
//  Advent Calendar: 25 doors, one gift each; what's open is kept in advent.ini
// ============================================================================================
const Gift kDoors[25] = {
    {G::Cash, 100, "$100", nullptr}, {G::Heal, 0, "Hot chocolate", nullptr}, {G::Weapon, kWeaponBar, "Tennis Racket", nullptr}, {G::Snow, 1, "Flurries", nullptr},
    {G::Cash, 500, "$500", nullptr}, {G::Boxes, 4, "Four falling presents", nullptr}, {G::Armour, 0, "Knitted armour vest", nullptr}, {G::Car, 0, "Caddy", "caddy"},
    {G::Dance, 5, "Latin night", nullptr}, {G::Cash, 1000, "$1,000", nullptr}, {G::Weapon, kWeaponSmg, "VF5 SMG", nullptr}, {G::Snow, 3, "A snowy day", nullptr},
    {G::Clean, 0, "A pardon: no stars", nullptr}, {G::Car, 0, "Sandking XT", "sandkingxt"}, {G::Cash, 2000, "$2,000", nullptr}, {G::Boxes, 8, "Eight falling presents", nullptr},
    {G::Dance, 1, "Street party", nullptr}, {G::Weapon, kWeaponRifle, "W-14 Rifle", nullptr}, {G::Cash, 3000, "$3,000", nullptr}, {G::Car, 0, "Banshee", "banshee"},
    {G::Snow, 5, "A blizzard", nullptr}, {G::Cash, 5000, "$5,000", nullptr}, {G::Car, 0, "Infernus Classic", "infernus2"}, {G::Sleigh, 0, "Santa's Sleigh", nullptr},
    {G::Grand, 0, "The big one", nullptr}};
uint32_t g_opened = 0;
int g_openYear = 0;
bool g_early = false;
std::wstring adventPath() { return util::dataDir() + L"advent.ini"; }
int calendarYear() { const SYSTEMTIME t = today(); return t.wMonth == 12 ? t.wYear : t.wYear - (t.wMonth < 12 ? 1 : 0); }
void saveAdvent() {
    util::Ini ini;
    ini.seti("year", g_openYear);
    ini.seti("opened", int(g_opened));
    ini.saveSoon(adventPath(), "# SLEIGH: the advent calendar's open doors (one bit a door)\n");
}
bool canOpen(int door) {  // 1..25; from January on, last December's calendar stays open
    const SYSTEMTIME t = today();
    return g_early || t.wMonth != 12 || int(t.wDay) >= door;
}
bool isOpen(int door) { return (g_opened >> (door - 1)) & 1u; }
void openDoor(int door) {
    if (isOpen(door)) return util::notify("Door %d is already open", door);
    if (!canOpen(door)) return util::notify("No peeking! Door %d opens on December %d", door, door);
    if (!ready()) return;
    g_opened |= 1u << (door - 1);
    saveAdvent();
    util::notify("Door %d: %s", door, i18n::tr(kDoors[door - 1].what).c_str());
    open(kDoors[door - 1]);
}

// ============================================================================================
//  Jason & Lucia: the relationship as a status, and their criminal profiles together
// ============================================================================================
// SLEIGH's names for spots on the game's 0-100 scale; the game itself keeps four grades (under 21, 61, 86, and above).
struct Status { const char* name; int points; };
const Status kStatus[] = {{"Broken Up", 0},   {"Strangers", 12},  {"On the Rocks", 24}, {"Just Friends", 38}, {"Partners in Crime", 52},
                          {"Dating", 66},     {"In Love", 78},    {"Engaged", 90},      {"Ride or Die", 100}};
int g_status = 4;
int statusAt(float v) {
    int best = 0;
    for (int i = 1; i < int(std::size(kStatus)); ++i)
        if (std::fabs(v - float(kStatus[i].points)) < std::fabs(v - float(kStatus[best].points))) best = i;
    return best;
}
std::string statusNow() {
    const float v = relation::current();
    if (!std::isfinite(v) || v < 0.f) return "?";
    return util::fmt("%s (%.0f)", i18n::tr(kStatus[statusAt(v)].name).c_str(), v);
}
int g_drift = 0, g_driftEvery = 60;
double g_driftNext = 0;
void driftTick(double now) {
    if (!g_drift) { g_driftNext = 0; return; }
    if (g_driftNext <= 0) { g_driftNext = now + g_driftEvery; return; }
    if (now < g_driftNext) return;
    g_driftNext = now + g_driftEvery;
    relation::nudge(g_drift == 1 ? 1 : -1);
}
int g_both = 0;
const std::vector<std::string> kProfiles = {"Professional", "Hardened", "Violent", "Psycho", "Irredeemable"};
void profiles(int jason, int lucia) {
    criminal::setProfile(0, jason);
    criminal::setProfile(1, lucia);
}

// ============================================================================================
//  Drawing: over the game, under the menu
// ============================================================================================
struct Art { int dot = -1, bulb[5] = {-1, -1, -1, -1, -1}, glow[5] = {-1, -1, -1, -1, -1}, cap = -1; bool ok = false; };
const Art& art() {
    static Art a;
    static bool tried = false;
    if (tried) return a;
    tried = true;
    static const char* const c[5] = {"red", "gold", "green", "blue", "white"};
    a.ok = true;
    auto get = [&](const std::string& n) { const int t = ui::picture("xmas\\" + n + ".png"); if (t < 0) a.ok = false; return t; };
    a.dot = get("dot");
    a.cap = get("snowcap");
    for (int i = 0; i < 5; ++i) { a.bulb[i] = get(std::string("bulb_") + c[i]); a.glow[i] = get(std::string("glow_") + c[i]); }
    if (!a.ok) util::log("noel: some pictures are missing from the xmas folder: no screen decorations");
    return a;
}
bool overMenu(float x) {
    const ui::Settings& s = ui::settings;
    return ui::isOpen() && x > s.x - 0.012f && x < s.x + s.width + 0.012f;
}
// The overlay repaints when what's drawn changes, so everything here moves in steps: 15 a second for snow, 4 for lights.
void drawFlakes(double now, float asp) {
    const float t = float(std::fmod(std::floor(now * 15.0) / 15.0, 3600.0));
    for (int i = 0; i < g_flakeCount; ++i) {
        const float depth = hash(i + 11), size = 0.004f + depth * 0.009f, fall = 0.05f + depth * 0.10f;
        const float y = frac(hash(i) + t * fall) * 1.06f - 0.03f;
        const float x = frac(hash(i * 7 + 2) + t * g_wind * (0.05f + depth * 0.10f) + 0.012f * std::sin(t * (0.5f + hash(i + 5)) + float(i)));
        if (overMenu(x)) continue;
        drawImage(art().dot, x, y, size / asp, size, 0.35f + depth * 0.55f);
    }
}
void drawFrost(float asp) {
    drawImage(art().cap, 0.f, 0.f, 0.5f, 0.045f, 0.9f);
    drawImage(art().cap, 0.5f, 0.f, 0.5f, 0.045f, 0.9f);
    constexpr int kSteps = 10;
    const float band = 0.0042f;
    for (int i = 0; i < kSteps; ++i) {  // a pale edge, fading inwards
        const uint32_t c = 0xDCEEFF00u | uint32_t(50 - i * 5);
        const float bx = band / asp;
        drawRect(0.f, 1.f - band * float(i + 1), 1.f, band, c);
        drawRect(bx * float(i), 0.f, bx, 1.f, c);
        drawRect(1.f - bx * float(i + 1), 0.f, bx, 1.f, c);
    }
}
float lit(int i, float t) {
    const int mode = g_lightMode == 0 ? 1 + int(t / 8.f) % 3 : g_lightMode;
    switch (mode) {
        case 1: return hash(i * 13 + int(t * 2.f) * 7) > 0.35f ? 1.f : 0.2f;
        case 2: return (i + 300 - int(t * 4.f) % 300) % 3 == 0 ? 1.f : 0.25f;
        case 3: return 0.6f + 0.4f * std::sin(t * 1.6f + float(i) * 0.5f);
        default: return 1.f;
    }
}
void drawLights(double now, float asp) {
    const float t = float(std::fmod(std::floor(now * 4.0) / 4.0, 3600.0));
    constexpr int kSwags = 7, kPer = 6;
    int n = 0;
    for (int s = 0; s < kSwags; ++s) {
        const float x0 = float(s) / kSwags, w = 1.f / kSwags;
        auto drop = [](float u) { return 0.004f + 0.030f * 4.f * u * (1.f - u); };
        constexpr int kWire = 48;
        for (int j = 0; j < kWire; ++j) {
            const float u = (float(j) + 0.5f) / kWire, h = 0.0022f + std::fabs(drop(float(j + 1) / kWire) - drop(float(j) / kWire));
            drawRect(x0 + w * float(j) / kWire, drop(u) - h * 0.5f, w / kWire + 0.0003f, h, 0x0E3A1CF0);
        }
        for (int j = 0; j < kPer; ++j, ++n) {
            const float u = (float(j) + 0.5f) / kPer, x = x0 + w * u, y = drop(u), on = lit(n, t);
            const int c = n % 5;
            const float bh = 0.024f, bw = bh * 28.f / 44.f / asp, gh = 0.062f, gw = gh / asp;
            drawImage(art().glow[c], x - gw * 0.5f, y + bh * 0.6f - gh * 0.5f, gw, gh, 0.85f * on);
            drawImage(art().bulb[c], x - bw * 0.5f, y, bw, bh, 0.5f + 0.5f * on);
        }
    }
}
void drawCountdown() {
    const std::string s = countdownText();
    const float y = g_lights ? 0.062f : 0.022f, size = 0.024f;
    if (ui::settings.x + ui::settings.width > 0.40f && ui::settings.x < 0.60f && ui::isOpen()) return;
    drawText(s.c_str(), 0.5f + 0.0008f, y + 0.0016f, size, 0x000000C0, 1);
    drawText(s.c_str(), 0.5f, y, size, 0xFFE9B8FF, 1);
}
}  // namespace

// ============================================================================================
//  Pages
// ============================================================================================
int buildChristmas() {
    const int id = ui::create("Christmas");
    std::vector<std::string> snow, coats, rides, modes(std::begin(kLightModes), std::end(kLightModes));
    for (int i = 0; i < weather::snowLevels(); ++i) snow.push_back(weather::snowName(i));
    for (const Coat& c : kCoats) coats.push_back(c.name);
    for (const Ride& r : kRides) rides.push_back(r.name);
    ui::Menu& m = ui::get(id);
    m.section("One Press")
        .action("Deck the Halls", "Everything at once: heavy snow, lights along the top of the screen, frost, the countdown, and Santa's colours on your car.",
                deckTheHalls).markNew(kNew)
        .action("Pack It All Away", "Takes down the snow and every decoration.", packAway)
        .section("Weather")
        .list("Snowfall", &g_snowPick, snow, "Snow in the world, from flurries to a blizzard. The game has no snowfall of its own, so this is its white hail on a "
              "rainy sky with its snow level raised. Off brings back the weather from before.", [] { weather::setSnow(g_snowPick); })
        .noSave().exp().markNew(kNew)
        .action("White Christmas Night", "Heavy snow at eleven in the evening.", [] {
            weather::setSnow(4);
            g_snowPick = weather::snowLevel();
            CLOCK::SET_CLOCK_TIME(23, 0, 0, FALSE);
            util::notify("Silent night");
        })
        .section("On Screen")
        .toggle("Falling Snowflakes", &g_flakes, "Snowflakes drift down your screen, whatever the weather. The number is how many: fewer is easier on a slow PC.")
        .with(&g_flakeCount, 20, 160, 10, "%d").markNew(kNew)
        .real("Snowflake Wind", &g_wind, -1.f, 1.f, 0.05f, "%.2f", "Which way the snowflakes blow, and how hard.")
        .toggle("Frosted Screen", &g_frost, "Snow and icicles along the top, and frost at the edges.").markNew(kNew)
        .toggle("Christmas Lights", &g_lights, "A string of lights along the top of the screen.").markNew(kNew)
        .list("Light Pattern", &g_lightMode, modes, "How the string of lights blinks.")
        .toggle("Christmas Countdown", &g_count, "Days, hours and minutes to Christmas by your PC's clock, and then to New Year.").markNew(kNew)
        .section("Festive Garage")
        .list("Santa's Sleigh", &g_ride, rides, "Pick a ride and press Enter: it's spawned in red and gold, and it flies. Hold Shift (A) to take off, "
              "steer with the camera, Ctrl (X) to come down.").onEnter([] { callSleigh(kRides[std::clamp(g_ride, 0, int(std::size(kRides)) - 1)].model); })
        .exp().markNew(kNew)
        .list("Festive Paint", &g_coat, coats, "Pick a pair of colours and press Enter to paint the vehicle you're in.").onEnter([] { paintNow(g_coat, true); }).markNew(kNew)
        .toggle("Fairy Light Paint", &g_carLights, "The car you drive keeps changing between red, green, gold and white. The number is the seconds between colours.")
        .with(&g_carEvery, 1.5f, 10.f, 0.5f, "%.1f s").noSave().exp().markNew(kNew);
    return id;
}

int buildGifts() {
    const int id = ui::create("Gifts");
    ui::get(id)
        .section("Santa's Sack")
        .action("Secret Santa", "One surprise from the sack: cash, a weapon, a car, armour, a party... or coal.", secretSanta)
        .val([] { return i18n::tr(g_lastGift); }).markNew(kNew)
        .action("The Twelve Days", "Twelve gifts, one every seven seconds, ending with Santa's Sleigh. Press again to stop.", [] {
            if (g_day12) { g_day12 = 0; return util::notify("The twelve days are over early"); }
            if (ready()) { g_day12 = 1; g_day12Next = 0; }
        }).val([] { return g_day12 ? util::fmt("%d / 12", g_day12) : std::string(); }).markNew(kNew)
        .toggle("Santa's Surprises", &g_surprise, "While it's on, something festive happens every so often: presents, a dance, new weather, a gift.")
        .with(&g_surpriseEvery, 15, 600, 15, "%d s").noSave().markNew(kNew)
        .acts("Pick a Gift", {
            {"$1,000", "Paid into your wallet, like story money.", [] { if (ready()) giveCash(1000); }},
            {"$5,000", "Paid into your wallet, like story money.", [] { if (ready()) giveCash(5000); }},
            {"Hot Chocolate", "Full health.", [] { if (ready()) open({G::Heal, 0, "", nullptr}); }},
            {"Knitted Armour Vest", "Armour, filled up.", [] { if (ready()) open({G::Armour, 0, "", nullptr}); }},
            {"A Pardon", "Your stars and the police search are gone.", [] { if (ready()) open({G::Clean, 0, "", nullptr}); }}},
            "Choose what's in the box.")
        .section("Presents")
        .integer("Drop Presents", &g_boxCount, 1, 25, 1, "%d", "Press Enter: this many boxes fall from the sky around you.")
        .onEnter([] { if (ready()) dropPresents(g_boxCount); }).exp().markNew(kNew)
        .toggle("Present Rain", &g_boxRain, "A present falls near you every few seconds.").with(&g_boxEvery, 1.f, 20.f, 1.f, "%.0f s").noSave().exp().markNew(kNew)
        .toggle("Cash Inside", &g_boxCash, "A roll of cash you can pick up falls beside every present.")
        .integer("Keep At Most", &g_boxKeep, 10, 80, 5, "%d", "The oldest presents disappear past this many.")
        .action("Clean Up the Wrapping", "Removes every present that's lying around.", [] { g_boxRain = false; clearBoxes(); util::notify("All tidied up"); })
        .section("Naughty or Nice")
        .acts("Judge Someone", {
            {"Nice", "The person you aim at gets cash.", [] { judgeAimed(true); }},
            {"Naughty", "The person you aim at goes flying.", [] { judgeAimed(false); }}},
            "Aim at someone, then put them on a list.").markNew(kNew)
        .action("Check the List Twice", "Judges everyone on foot near you: some get cash, some go flying. Never Jason or Lucia.", judgeAll).markNew(kNew)
        .real("Naughty Launch", &g_naughtyPush, 3.f, 40.f, 1.f, "%.0f", "How hard the naughty ones are thrown.")
        .section("Party")
        .acts("Christmas Party", {
            {"Start the Party", "Everyone near you dances, presents fall, and the lights go on.", [] {
                if (!ready()) return;
                g_lights = true;
                tricks::dance(1);
                dropPresents(5);
            }},
            {"Party's Over", "The dancing stops.", [] { tricks::dance(0); }}},
            "Get the whole street dancing.").markNew(kNew);
    return id;
}

int buildAdvent() {
    const int id = ui::create("Advent Calendar");
    ui::Menu& m = ui::get(id);
    m.remember = false;
    m.info("Opened", "Doors you've opened this year. The calendar starts again every December.", [] {
        int n = 0;
        for (int d = 1; d <= 25; ++d) n += isOpen(d);
        return util::fmt("%d / 25", n);
    }).section("Doors");
    for (int d = 1; d <= 25; ++d)
        m.action(util::fmt(i18n::tr("Door %d").c_str(), d), d == 25 ? "The big one: full health, $20,000, a pile of presents and Santa's Sleigh." :
                 "One gift, once a year. It opens on its day in December.", [d] { openDoor(d); })
            .val([d] { return isOpen(d) ? i18n::tr(kDoors[d - 1].what) : i18n::tr(canOpen(d) ? "Open me" : "Locked"); });
    m.section("Calendar")
        .toggle("Open Early", &g_early, "Every door opens today, whatever the date. Santa will know.")
        .action("Close All Doors", "Starts the calendar again.", [] { g_opened = 0; saveAdvent(); util::notify("All doors closed again"); });
    return id;
}

int buildStory() {
    const int id = ui::create("Jason & Lucia");
    std::vector<std::string> names;
    for (const Status& s : kStatus) names.push_back(s.name);
    ui::Menu& m = ui::get(id);
    m.remember = false;  // the story's own progress: never set back at a start
    const bool rel = relation::supported(), crim = criminal::supported();
    m.section("Relationship")
        .info("Status Now", "Where Jason and Lucia stand, on the game's own 0 to 100 scale. The names are this menu's.", statusNow);
    m.list("Relationship Status", &g_status, names, "Pick a status and press Enter: the game's relationship value is set to match, from Broken Up (0) to Ride or Die (100). "
           "It's part of your save, so back that up first.")
        .noWrap().onEnter([] {
            if (relation::setTo(kStatus[g_status].points)) util::log("noel: status %s (%d)", kStatus[g_status].name, kStatus[g_status].points);
        }).markNew(kNew);
    if (!rel) m.na();
    relation::row(m);  // the exact value, with its lock
    m.list("Over Time", &g_drift, {"Stay As They Are", "Growing Closer", "Drifting Apart"}, "Moves the relationship one point at a time while you play.", [] { g_driftNext = 0; }).markNew(kNew);
    if (!rel) m.na();
    m.integer("One Point Every", &g_driftEvery, 10, 600, 10, "%d s", "How fast they grow closer or drift apart.", [] { g_driftNext = 0; });
    m.section("Criminal Profile")
        .info("Jason", "His criminal profile now, and the score behind it.", [] { return criminal::current(0); })
        .info("Lucia", "Her criminal profile now, and the score behind it.", [] { return criminal::current(1); });
    m.list("Set Both To", &g_both, kProfiles, "Pick a profile and press Enter: Jason and Lucia both have it at once.").noWrap()
        .onEnter([] { profiles(g_both, g_both); }).markNew(kNew);
    if (!crim) m.na();
    m.acts("Santa's Lists", {
            {"Nice List", "Both Professional.", [] { profiles(0, 0); }},
            {"Naughty List", "Both Psycho.", [] { profiles(3, 3); }},
            {"Coal for Christmas", "Both Irredeemable. Picking another profile takes it away again.", [] { profiles(4, 4); }},
            {"Only Jason Is Nice", "Jason Professional, Lucia Psycho.", [] { profiles(0, 3); }},
            {"Only Lucia Is Nice", "Jason Psycho, Lucia Professional.", [] { profiles(3, 0); }},
            {"Swap Profiles", "Jason gets Lucia's profile and score, and Lucia gets his.", [] { criminal::swapBoth(); }}},
        "Both profiles in one go, or swapped.").markNew(kNew);
    if (!crim) m.na();
    m.link("Fine-Tune Each One", criminal::menu(), "Each one's exact score, a lock that holds it, and how much crimes change it.");
    return id;
}

void load() {
    util::Ini ini;
    ini.load(adventPath());
    g_openYear = calendarYear();
    g_opened = ini.geti("year", 0) == g_openYear ? uint32_t(ini.geti("opened", 0)) & 0x1FFFFFFu : 0;
}

void tick(double now) {
    if (!game::exists(game::me())) return;
    carLightsTick(now);
    sleighTick(now);
    rainTick(now);
    twelveTick(now);
    surpriseTick(now);
    driftTick(now);
    static double s_sync = 0;
    if (now >= s_sync) {  // the snow can be changed on World > Time & Weather too
        s_sync = now + 1.0;
        g_snowPick = weather::snowLevel();
    }
}

void draw() {
    if ((!g_flakes && !g_frost && !g_lights && !g_count) || (ui::settings.cleanMode && !ui::isOpen()) || !game::exists(game::me())) return;
    const double now = util::now();
    const float asp = std::max(0.5f, ui::windowAspect());
    if (art().ok) {
        if (g_flakes) drawFlakes(now, asp);
        if (g_frost) drawFrost(asp);
        if (g_lights) drawLights(now, asp);
    }
    if (g_count) drawCountdown();
}

void reset() {
    g_flakes = g_frost = g_lights = g_count = g_carLights = g_boxRain = g_surprise = false;
    g_drift = 0;
    g_day12 = 0;
    g_snowPick = 0;  // the weather itself: world::reset
    g_sleigh = Vehicle{};
    clearBoxes();
}
}  // namespace noel
