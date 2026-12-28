// balatro_solver - exact hand scoring and Monte Carlo play/discard advice for Balatro.
// Build:  c++ -O3 -std=c++17 -pthread -o balatro_solver balatro_solver.cpp
// Usage:  ./balatro_solver help
// Copyright (C) 2026 the balatro-autoplay-skill authors
// SPDX-License-Identifier: GPL-3.0-only
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <mutex>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
using namespace std;
typedef mt19937 Rng;

// ---------------------------------------------------------------- cards
enum Enh { NONE, BONUS, MULTC, WILD, GLASS, STEEL, STONE, GOLD, LUCKY };
enum Ed { BASE, FOIL, HOLO, POLY, NEGA };
enum Seal { NOSEAL, RED, GOLDS, OTHERS };
struct Card {
  int rank = 0;  // 2..14 (J 11, Q 12, K 13, A 14)
  int suit = 0;  // 0 S, 1 H, 2 C, 3 D
  Enh enh = NONE; Ed ed = BASE; Seal seal = NOSEAL;
  double extra = 0;    // permanent bonus chips (Hiker)
  bool deb = false;    // debuffed by the boss
  int worth = 0;       // rough keep value, used only to pick filler cards
  string name;
};
typedef vector<const Card*> Hand;
static inline double nominal(int r) { return r == 14 ? 11 : r > 10 ? 10 : r; }

// ---------------------------------------------------------------- poker hands
enum Type { HC, PR, TP, K3, ST, FL, FH, K4, SF, K5, FHS, FL5, NT };
static const char* TNAME[NT] = {"High Card", "Pair", "Two Pair", "Three of a Kind", "Straight", "Flush",
  "Full House", "Four of a Kind", "Straight Flush", "Five of a Kind", "Flush House", "Flush Five"};
static const char* TCODE[NT] = {"HC", "PR", "2P", "3K", "ST", "FL", "FH", "4K", "SF", "5K", "FHS", "FF"};
static const double BC[NT] = {5, 10, 20, 30, 30, 35, 40, 60, 100, 120, 140, 160};
static const double BM[NT] = {1, 2, 2, 3, 4, 4, 4, 7, 8, 12, 14, 16};
static const double IC[NT] = {10, 15, 20, 20, 30, 15, 25, 30, 40, 35, 40, 50};
static const double IM[NT] = {1, 1, 1, 2, 3, 2, 2, 3, 4, 3, 4, 3};

// ---------------------------------------------------------------- jokers
enum JId {
  J_NOEFFECT, J_X, J_MULT, J_CHIPS, J_JOKER, J_GREEDY, J_LUSTY, J_WRATHFUL, J_GLUTTONOUS, J_JOLLY, J_ZANY, J_MAD,
  J_CRAZY, J_DROLL, J_SLY, J_WILY, J_CLEVER, J_DEVIOUS, J_CRAFTY, J_HALF, J_STENCIL, J_FOUR, J_MIME, J_BANNER,
  J_SUMMIT, J_LOYALTY, J_MISPRINT, J_DUSK, J_FIST, J_FIB, J_SCARY, J_ABSTRACT, J_HACK, J_PAREIDOLIA, J_GROS,
  J_EVEN, J_ODD, J_SCHOLAR, J_SUPERNOVA, J_BUS, J_BLACKBOARD, J_RUNNER, J_ICE, J_BLUE, J_CARDSHARP, J_GREEN,
  J_SQUARE, J_SHORTCUT, J_BARON, J_PHOTO, J_BULL, J_TROUSERS, J_ANCIENT, J_RAMEN, J_WALKIE, J_SELTZER, J_SMILEY,
  J_CAVENDISH, J_ACROBAT, J_SOCK, J_CHAD, J_SMEARED, J_ROUGHGEM, J_BLOODSTONE, J_ARROWHEAD, J_ONYX, J_FLOWER,
  J_BLUEPRINT, J_WEE, J_IDOL, J_SEEING, J_HITROAD, J_DUO, J_TRIO, J_FAMILY, J_ORDER, J_TRIBE, J_STUNTMAN,
  J_BRAINSTORM, J_SHOOTMOON, J_BOOTSTRAPS, J_TRIBOULET, J_SPLASH, J_BASEBALL
};
struct JDef { const char* name; JId id; double def; int rarity; const char* val; };
static const JDef JD[] = {
  {"X", J_X, 1, 0, "generic xMult, e.g. X:2.5 (also for a planet boosted by Observatory)"},
  {"Mult", J_MULT, 0, 0, "generic +Mult, e.g. Mult:23"}, {"Chips", J_CHIPS, 0, 0, "generic +Chips, e.g. Chips:120"},
  {"Hologram", J_X, 1, 2, "current xMult"}, {"Throwback", J_X, 1, 2, "current xMult"},
  {"Constellation", J_X, 1, 2, "current xMult"}, {"Campfire", J_X, 1, 3, "current xMult"},
  {"Obelisk", J_X, 1, 3, "current xMult"}, {"Steel Joker", J_X, 1, 2, "current xMult"}, {"Madness", J_X, 1, 2, "current xMult"},
  {"Vampire", J_X, 1, 2, "current xMult"}, {"Lucky Cat", J_X, 1, 2, "current xMult"}, {"Glass Joker", J_X, 1, 2, "current xMult"},
  {"Driver's License", J_X, 1, 3, "3 once active"}, {"Canio", J_X, 1, 4, "current xMult"}, {"Yorick", J_X, 1, 4, "current xMult"},
  {"Popcorn", J_MULT, 20, 1, "current +Mult"}, {"Flash Card", J_MULT, 0, 2, "current +Mult"},
  {"Red Card", J_MULT, 0, 1, "current +Mult"}, {"Fortune Teller", J_MULT, 0, 1, "current +Mult"},
  {"Swashbuckler", J_MULT, 0, 1, "current +Mult"}, {"Ceremonial Dagger", J_MULT, 0, 2, "current +Mult"},
  {"Erosion", J_MULT, 0, 2, "current +Mult"}, {"Castle", J_CHIPS, 0, 2, "current +Chips"},
  {"Stone Joker", J_CHIPS, 0, 2, "current +Chips"},
  {"Joker", J_JOKER, 0, 1, ""}, {"Greedy Joker", J_GREEDY, 0, 1, ""}, {"Lusty Joker", J_LUSTY, 0, 1, ""},
  {"Wrathful Joker", J_WRATHFUL, 0, 1, ""}, {"Gluttonous Joker", J_GLUTTONOUS, 0, 1, ""},
  {"Jolly Joker", J_JOLLY, 0, 1, ""}, {"Zany Joker", J_ZANY, 0, 1, ""}, {"Mad Joker", J_MAD, 0, 1, ""},
  {"Crazy Joker", J_CRAZY, 0, 1, ""}, {"Droll Joker", J_DROLL, 0, 1, ""}, {"Sly Joker", J_SLY, 0, 1, ""},
  {"Wily Joker", J_WILY, 0, 1, ""}, {"Clever Joker", J_CLEVER, 0, 1, ""}, {"Devious Joker", J_DEVIOUS, 0, 1, ""},
  {"Crafty Joker", J_CRAFTY, 0, 1, ""}, {"Half Joker", J_HALF, 0, 1, ""},
  {"Joker Stencil", J_STENCIL, 0, 2, "uses --slots"}, {"Four Fingers", J_FOUR, 0, 2, ""}, {"Mime", J_MIME, 0, 2, ""},
  {"Banner", J_BANNER, 0, 1, ""}, {"Mystic Summit", J_SUMMIT, 0, 1, ""},
  {"Loyalty Card", J_LOYALTY, 5, 2, "hands still to play before the x4 hand (0 = active now)"},
  {"Misprint", J_MISPRINT, 11.5, 1, "average is used"}, {"Dusk", J_DUSK, 0, 2, ""}, {"Raised Fist", J_FIST, 0, 1, ""},
  {"Fibonacci", J_FIB, 0, 2, ""}, {"Scary Face", J_SCARY, 0, 1, ""}, {"Abstract Joker", J_ABSTRACT, 0, 1, ""},
  {"Hack", J_HACK, 0, 2, ""}, {"Pareidolia", J_PAREIDOLIA, 0, 2, ""}, {"Gros Michel", J_GROS, 0, 1, ""},
  {"Even Steven", J_EVEN, 0, 1, ""}, {"Odd Todd", J_ODD, 0, 1, ""}, {"Scholar", J_SCHOLAR, 0, 1, ""},
  {"Supernova", J_SUPERNOVA, 0, 1, "uses --played"}, {"Ride the Bus", J_BUS, 0, 1, "current +Mult"},
  {"Blackboard", J_BLACKBOARD, 0, 2, ""}, {"Runner", J_RUNNER, 0, 1, "current +Chips"},
  {"Ice Cream", J_ICE, 100, 1, "current +Chips"}, {"Blue Joker", J_BLUE, 0, 1, ""},
  {"Card Sharp", J_CARDSHARP, 0, 2, "uses --used"}, {"Green Joker", J_GREEN, 0, 1, "current +Mult"},
  {"Square Joker", J_SQUARE, 0, 1, "current +Chips"}, {"Shortcut", J_SHORTCUT, 0, 2, ""}, {"Baron", J_BARON, 0, 3, ""},
  {"Photograph", J_PHOTO, 0, 1, ""}, {"Bull", J_BULL, 0, 2, "uses --money"},
  {"Spare Trousers", J_TROUSERS, 0, 2, "current +Mult"}, {"Ancient Joker", J_ANCIENT, 0, 3, "suit of the round: S H C or D"},
  {"Ramen", J_RAMEN, 2, 2, "current xMult"}, {"Walkie Talkie", J_WALKIE, 0, 1, ""},
  {"Seltzer", J_SELTZER, 10, 2, "hands left"}, {"Smiley Face", J_SMILEY, 0, 1, ""}, {"Cavendish", J_CAVENDISH, 0, 1, ""},
  {"Acrobat", J_ACROBAT, 0, 2, ""}, {"Sock and Buskin", J_SOCK, 0, 2, ""}, {"Hanging Chad", J_CHAD, 0, 1, ""},
  {"Smeared Joker", J_SMEARED, 0, 2, ""}, {"Rough Gem", J_ROUGHGEM, 0, 2, ""},
  {"Bloodstone", J_BLOODSTONE, 0, 2, "average is used"}, {"Arrowhead", J_ARROWHEAD, 0, 2, ""}, {"Onyx Agate", J_ONYX, 0, 2, ""},
  {"Flower Pot", J_FLOWER, 0, 2, ""}, {"Blueprint", J_BLUEPRINT, 0, 3, ""}, {"Wee Joker", J_WEE, 0, 3, "current +Chips"},
  {"The Idol", J_IDOL, 0, 2, "card of the round, e.g. 6H"}, {"Seeing Double", J_SEEING, 0, 2, ""},
  {"Hit the Road", J_HITROAD, 1, 3, "current xMult"}, {"The Duo", J_DUO, 0, 3, ""}, {"The Trio", J_TRIO, 0, 3, ""},
  {"The Family", J_FAMILY, 0, 3, ""}, {"The Order", J_ORDER, 0, 3, ""}, {"The Tribe", J_TRIBE, 0, 3, ""},
  {"Stuntman", J_STUNTMAN, 0, 3, ""}, {"Brainstorm", J_BRAINSTORM, 0, 3, ""},
  {"Shoot the Moon", J_SHOOTMOON, 0, 1, ""}, {"Bootstraps", J_BOOTSTRAPS, 0, 2, "uses --money"},
  {"Triboulet", J_TRIBOULET, 0, 4, ""}, {"Splash", J_SPLASH, 0, 1, ""}, {"Baseball Card", J_BASEBALL, 0, 3, ""}};
// Uncommon jokers without a modelled effect: only their rarity matters (Baseball Card).
static const char* UNCOMMON[] = {"Marble Joker", "Space Joker", "Burglar", "Sixth Sense", "Hiker", "Seance", "Cloud 9",
  "Rocket", "Midas Mask", "Luchador", "Gift Card", "Turtle Bean", "To the Moon", "Diet Cola", "Trading Card", "Mr. Bones",
  "Troubadour", "Certificate", "Showman", "Merry Andy", "Oops! All 6s", "Matador", "Satellite", "Cartomancer", "Astronomer"};

enum Boss { B_NONE, B_FLINT, B_PSYCHIC, B_EYE, B_MOUTH, B_ARM, B_HOOK, B_SERPENT, B_TOOTH, B_CRIMSON, B_BELL, B_OTHER };

struct Joker { JId id = J_NOEFFECT; Ed ed = BASE; int rarity = 1; bool off = false; int suit = -1, rank = 0; string name; };
static const int MAXJ = 10;
struct State {
  double need = 0; int H = 4, D = 3; double money = 0; int deckLeft = 0;
  unsigned used = 0;                 // hand types already played this round
  int dis = -1;                      // joker disabled by Crimson Heart
  const Card* force = nullptr;       // card forced by Cerulean Bell
  array<double, MAXJ> v{};           // changing joker values
  array<int, NT> lv{}, plays{};
};
static vector<Joker> JK;
static int SLOTS = -1, HS = 8;
static Boss BOSS = B_NONE;
static string BOSSNAME;
static bool PLASMA = false, FOURF, SHORTC, SMEAR, SPLASH, PAREI, HASCHAD, HASPHOTO, HELDJ, SMALLJ;
static int SRC[MAXJ];  // which joker's effect a joker uses (Blueprint / Brainstorm)

static void linkJokers(int dis) {
  int n = JK.size();
  for (int i = 0; i < n; i++) {
    int k = i, hops = 0;
    while (k >= 0 && k < n && hops++ <= n) {
      if (JK[k].off || k == dis) { k = -1; break; }
      if (JK[k].id == J_BLUEPRINT) k = k + 1;
      else if (JK[k].id == J_BRAINSTORM) k = 0;
      else break;
    }
    if (k < 0 || k >= n || hops > n || JK[k].id == J_BLUEPRINT || JK[k].id == J_BRAINSTORM) k = -1;
    SRC[i] = k;
  }
}
struct Links { array<int, MAXJ> s; };
static vector<Links> LINK;  // index dis+1

static inline bool isFace(const Card& c) { return PAREI || (c.rank >= 11 && c.rank <= 13 && c.enh != STONE); }
static inline bool suitIs(const Card& c, int s, bool ignoreDebuff) {
  if (c.enh == STONE) return false;
  if (c.deb && !ignoreDebuff) return false;
  if (c.enh == WILD && !c.deb) return true;
  if (SMEAR && ((c.suit ^ s) & 1) == 0) return true;  // S/C are 0/2, H/D are 1/3
  return c.suit == s;
}

// ---------------------------------------------------------------- scoring
struct Eval { int type = HC; unsigned scoring = 0; unsigned contains = 0; double chips = 0, mult = 0, score = 0; bool legal = true; };

static void classify(const Card* const* p, int k, Eval& e) {
  int cnt[15] = {0}; unsigned byRank[15] = {0};
  for (int i = 0; i < k; i++) if (p[i]->enh != STONE) { cnt[p[i]->rank]++; byRank[p[i]->rank] |= 1u << i; }
  int need = FOURF ? 4 : 5;
  unsigned flush = 0, straight = 0;
  if (k >= need) {
    for (int s = 0; s < 4 && !flush; s++) {
      unsigned m = 0; int n = 0;
      for (int i = 0; i < k; i++) if (suitIs(*p[i], s, true)) { m |= 1u << i; n++; }
      if (n >= need) flush = m;
    }
    int len = 0; bool skipped = false, ok = false; unsigned m = 0;
    for (int j = 1; j <= 14; j++) {
      int r = j == 1 ? 14 : j;
      if (cnt[r]) { len++; skipped = false; m |= byRank[r]; }
      else if (SHORTC && !skipped && j != 14) skipped = true;
      else { if (ok) break; len = 0; skipped = false; m = 0; }
      if (len >= need) ok = true;
    }
    if (ok) straight = m;
  }
  int r5 = 0, r4 = 0, r3 = 0, r2 = 0, r2b = 0, hi = 0;
  for (int r = 14; r >= 2; r--) {
    if (cnt[r] && !hi) hi = r;
    if (cnt[r] >= 5) r5 = r;
    else if (cnt[r] == 4) r4 = r;
    else if (cnt[r] == 3 && !r3) r3 = r;
    else if (cnt[r] == 2) { if (!r2) r2 = r; else if (!r2b) r2b = r; }
  }
  bool fh = r3 && r2, tp = r2 && r2b;
  unsigned c = 1u << HC;
  if (r5 || r4 || r3 || r2) c |= 1u << PR;
  if (r5 || r4 || r3) c |= 1u << K3;
  if (r5 || r4) c |= 1u << K4;
  if (r5) c |= 1u << K5;
  if (tp || fh) c |= 1u << TP;
  if (fh) c |= 1u << FH;
  if (flush) c |= 1u << FL;
  if (straight) c |= 1u << ST;
  if (flush && straight) c |= 1u << SF;
  int t; unsigned s;
  if (r5 && flush) { t = FL5; s = byRank[r5]; }
  else if (fh && flush) { t = FHS; s = byRank[r3] | byRank[r2]; }
  else if (r5) { t = K5; s = byRank[r5]; }
  else if (flush && straight) { t = SF; s = flush | straight; }
  else if (r4) { t = K4; s = byRank[r4]; }
  else if (fh) { t = FH; s = byRank[r3] | byRank[r2]; }
  else if (flush) { t = FL; s = flush; }
  else if (straight) { t = ST; s = straight; }
  else if (r3) { t = K3; s = byRank[r3]; }
  else if (tp) { t = TP; s = byRank[r2] | byRank[r2b]; }
  else if (r2) { t = PR; s = byRank[r2]; }
  else { t = HC; s = hi ? (byRank[hi] & -byRank[hi]) : 0; }
  for (int i = 0; i < k; i++) if (p[i]->enh == STONE || SPLASH) s |= 1u << i;
  e.type = t; e.scoring = s; e.contains = c | 1u << t;
}

static Eval evalHand(const Card* const* p, int k, const Card* const* held, int hk, const State& S) {
  Eval e; classify(p, k, e);
  int t = e.type;
  if ((BOSS == B_PSYCHIC && k < 5) || (BOSS == B_EYE && (S.used >> t & 1)) || (BOSS == B_MOUTH && S.used && !(S.used >> t & 1))) {
    e.legal = false; return e;
  }
  int lv = S.lv[t] - (BOSS == B_ARM && S.lv[t] > 1 ? 1 : 0);
  double ch = BC[t] + IC[t] * (lv - 1), mu = BM[t] + IM[t] * (lv - 1), money = S.money;
  if (BOSS == B_TOOTH) money -= k;
  int nj = JK.size(); const int* src = LINK[S.dis + 1].s.data();
  if (BOSS == B_FLINT) { mu = max(floor(mu * 0.5 + 0.5), 1.0); ch = max(floor(ch * 0.5 + 0.5), 0.0); }
  int firstScored = -1, firstFace = -1;
  for (int i = 0; i < k; i++) if (e.scoring >> i & 1) {
    if (firstScored < 0) firstScored = i;
    if (firstFace < 0 && !p[i]->deb && isFace(*p[i])) firstFace = i;
  }
  double wee = 0;
  for (int i = 0; i < k; i++) if ((e.scoring >> i & 1) && !p[i]->deb) {
    const Card& c = *p[i]; int reps = 1 + (c.seal == RED); bool stone = c.enh == STONE; bool face = isFace(c); int r = stone ? 0 : c.rank;
    for (int j = 0; j < nj; j++) if (src[j] >= 0) switch (JK[src[j]].id) {
      case J_HACK: reps += r >= 2 && r <= 5; break;
      case J_DUSK: reps += S.H == 1; break;
      case J_SELTZER: reps += S.v[src[j]] > 0; break;
      case J_SOCK: reps += face; break;
      case J_CHAD: reps += i == firstScored ? 2 : 0; break;
      default: break;
    }
    while (reps--) {
      ch += (stone ? 50 : nominal(r)) + (c.enh == BONUS ? 30 : 0) + c.extra;
      if (c.enh == MULTC) mu += 4; else if (c.enh == LUCKY) mu += 4;  // lucky: 1 in 5 for +20
      if (c.seal == GOLDS) money += 3;
      if (c.enh == GLASS) mu *= 2;
      if (c.ed == FOIL) ch += 50; else if (c.ed == HOLO) mu += 10; else if (c.ed == POLY) mu *= 1.5;
      for (int j = 0; j < nj; j++) if (src[j] >= 0) { const Joker& q = JK[src[j]]; switch (q.id) {
        case J_GREEDY: if (suitIs(c, 3, false)) mu += 3; break;
        case J_LUSTY: if (suitIs(c, 1, false)) mu += 3; break;
        case J_WRATHFUL: if (suitIs(c, 0, false)) mu += 3; break;
        case J_GLUTTONOUS: if (suitIs(c, 2, false)) mu += 3; break;
        case J_ROUGHGEM: if (suitIs(c, 3, false)) money += 1; break;
        case J_ARROWHEAD: if (suitIs(c, 0, false)) ch += 50; break;
        case J_ONYX: if (suitIs(c, 2, false)) mu += 7; break;
        case J_BLOODSTONE: if (suitIs(c, 1, false)) mu *= 1.25; break;
        case J_ANCIENT: if (q.suit >= 0 && suitIs(c, q.suit, false)) mu *= 1.5; break;
        case J_IDOL: if (r == q.rank && suitIs(c, q.suit, false)) mu *= 2; break;
        case J_FIB: if (r == 14 || r == 2 || r == 3 || r == 5 || r == 8) mu += 8; break;
        case J_EVEN: if (r <= 10 && r >= 2 && r % 2 == 0) mu += 4; break;
        case J_ODD: if (r == 14 || (r <= 9 && r % 2 == 1)) ch += 31; break;
        case J_SCHOLAR: if (r == 14) { ch += 20; mu += 4; } break;
        case J_WALKIE: if (r == 10 || r == 4) { ch += 10; mu += 4; } break;
        case J_SCARY: if (face) ch += 30; break;
        case J_SMILEY: if (face) mu += 5; break;
        case J_PHOTO: if (i == firstFace) mu *= 2; break;
        case J_TRIBOULET: if (r == 13 || r == 12) mu *= 2; break;
        case J_WEE: if (r == 2 && src[j] == j) wee += 8; break;
        default: break;
      } }
    }
  }
  int low = -1;
  if (HELDJ) for (int i = 0; i < hk; i++) if (held[i]->enh != STONE && (low < 0 || held[i]->rank <= held[low]->rank)) low = i;
  for (int i = 0; i < hk; i++) if (!held[i]->deb) {
    const Card& c = *held[i];
    if (c.enh != STEEL && !HELDJ) continue;
    int reps = 1 + (c.seal == RED);
    for (int j = 0; j < nj; j++) if (src[j] >= 0 && JK[src[j]].id == J_MIME) reps++;
    while (reps--) {
      if (c.enh == STEEL) mu *= 1.5;
      if (c.enh != STONE) for (int j = 0; j < nj; j++) if (src[j] >= 0) switch (JK[src[j]].id) {
        case J_BARON: if (c.rank == 13) mu *= 1.5; break;
        case J_SHOOTMOON: if (c.rank == 12) mu += 13; break;
        case J_FIST: if (i == low) mu += 2 * nominal(c.rank); break;
        default: break;
      }
    }
  }
  auto has = [&](int x) { return e.contains >> x & 1; };
  int stencils = 0; for (int j = 0; j < nj; j++) stencils += JK[j].id == J_STENCIL;
  for (int j = 0; j < nj; j++) {
    bool on = !JK[j].off && j != S.dis;
    if (on) { if (JK[j].ed == FOIL) ch += 50; else if (JK[j].ed == HOLO) mu += 10; }
    if (src[j] >= 0) { int q = src[j]; double v = S.v[q]; switch (JK[q].id) {
      case J_X: mu *= v; break;
      case J_MULT: case J_MISPRINT: mu += v; break;
      case J_CHIPS: ch += v; break;
      case J_JOKER: mu += 4; break;
      case J_JOLLY: if (has(PR)) mu += 8; break;
      case J_ZANY: if (has(K3)) mu += 12; break;
      case J_MAD: if (has(TP)) mu += 10; break;
      case J_CRAZY: if (has(ST)) mu += 12; break;
      case J_DROLL: if (has(FL)) mu += 10; break;
      case J_SLY: if (has(PR)) ch += 50; break;
      case J_WILY: if (has(K3)) ch += 100; break;
      case J_CLEVER: if (has(TP)) ch += 80; break;
      case J_DEVIOUS: if (has(ST)) ch += 100; break;
      case J_CRAFTY: if (has(FL)) ch += 80; break;
      case J_HALF: if (k <= 3) mu += 20; break;
      case J_STENCIL: { double x = SLOTS - nj + stencils; if (x > 1) mu *= x; break; }
      case J_BANNER: ch += 30 * S.D; break;
      case J_SUMMIT: if (S.D == 0) mu += 15; break;
      case J_LOYALTY: if (v <= 0) mu *= 4; break;
      case J_ABSTRACT: mu += 3 * nj; break;
      case J_GROS: mu += 15; break;
      case J_SUPERNOVA: mu += S.plays[t] + 1; break;
      case J_BUS: { bool f = false; for (int i = 0; i < k; i++) if ((e.scoring >> i & 1) && isFace(*p[i])) f = true; mu += f ? 0 : v + 1; break; }
      case J_BLACKBOARD: { bool ok = true; for (int i = 0; i < hk; i++) if (!suitIs(*held[i], 0, true) && !suitIs(*held[i], 2, true)) ok = false; if (ok) mu *= 3; break; }
      case J_RUNNER: ch += v + (has(ST) ? 15 : 0); break;
      case J_ICE: case J_STUNTMAN: ch += JK[q].id == J_STUNTMAN ? 250 : max(0.0, v); break;
      case J_BLUE: ch += 2 * S.deckLeft; break;
      case J_CARDSHARP: if (S.used >> t & 1) mu *= 3; break;
      case J_GREEN: mu += v + 1; break;
      case J_SQUARE: ch += v + (k == 4 ? 4 : 0); break;
      case J_BULL: ch += 2 * max(0.0, money); break;
      case J_TROUSERS: mu += v + (has(TP) ? 2 : 0); break;
      case J_RAMEN: case J_HITROAD: if (v > 1) mu *= v; break;
      case J_CAVENDISH: mu *= 3; break;
      case J_ACROBAT: if (S.H == 1) mu *= 3; break;
      case J_FLOWER: { int need = 15; int wild = 0; for (int i = 0; i < k; i++) if (e.scoring >> i & 1) { const Card& c = *p[i]; if (c.enh == STONE) continue; if (c.enh == WILD && !c.deb) { wild++; continue; } for (int s = 0; s < 4; s++) if ((need >> s & 1) && suitIs(c, s, true)) { need &= ~(1 << s); break; } } if (__builtin_popcount(need) <= wild) mu *= 3; break; }
      case J_WEE: ch += v + wee; break;
      case J_SEEING: { bool club = false, other = false; for (int i = 0; i < k; i++) if (e.scoring >> i & 1) { bool c = suitIs(*p[i], 2, false); if (c && !club) { club = true; continue; } if (suitIs(*p[i], 0, false) || suitIs(*p[i], 1, false) || suitIs(*p[i], 3, false)) other = true; } if (club && other) mu *= 2; break; }
      case J_DUO: if (has(PR)) mu *= 2; break;
      case J_TRIO: if (has(K3)) mu *= 3; break;
      case J_FAMILY: if (has(K4)) mu *= 4; break;
      case J_ORDER: if (has(ST)) mu *= 3; break;
      case J_TRIBE: if (has(FL)) mu *= 2; break;
      case J_BOOTSTRAPS: mu += 2 * floor(max(0.0, money) / 5); break;
      default: break;
    } }
    if (JK[j].rarity == 2) for (int q = 0; q < nj; q++) if (src[q] >= 0 && JK[src[q]].id == J_BASEBALL) mu *= 1.5;
    if (on && JK[j].ed == POLY) mu *= 1.5;
  }
  if (PLASMA) { double a = floor((ch + mu) / 2); ch = mu = a; }
  e.chips = ch; e.mult = mu; e.score = floor(ch * mu + 1e-7);
  return e;
}

// Changing joker values, hand levels and the like after a play / discard.
static void afterDiscard(State& S, const Card* const* d, int k) {
  for (size_t j = 0; j < JK.size(); j++) switch (JK[j].id) {
    case J_RAMEN: S.v[j] -= 0.01 * k; break;
    case J_GREEN: S.v[j] = max(0.0, S.v[j] - 1); break;
    case J_HITROAD: for (int i = 0; i < k; i++) if (d[i]->rank == 11) S.v[j] += 0.5; break;
    default: break;
  }
}
static void afterPlay(State& S, const Card* const* p, int k, const Eval& e) {
  if (BOSS == B_TOOTH) S.money -= k;
  S.H--; if (!e.legal) return;
  S.need -= e.score; S.used |= 1u << e.type; S.plays[e.type]++;
  if (BOSS == B_ARM && S.lv[e.type] > 1) S.lv[e.type]--;
  for (int i = 0; i < k; i++) if ((e.scoring >> i & 1) && !p[i]->deb && p[i]->seal == GOLDS) S.money += 3;
  for (size_t j = 0; j < JK.size(); j++) switch (JK[j].id) {
    case J_RUNNER: if (e.contains >> ST & 1) S.v[j] += 15; break;
    case J_TROUSERS: if (e.contains >> TP & 1) S.v[j] += 2; break;
    case J_SQUARE: if (k == 4) S.v[j] += 4; break;
    case J_GREEN: S.v[j] += 1; break;
    case J_ICE: S.v[j] -= 5; break;
    case J_SELTZER: S.v[j] -= 1; break;
    case J_LOYALTY: S.v[j] = S.v[j] <= 0 ? 5 : S.v[j] - 1; break;
    case J_WEE: for (int i = 0; i < k; i++) if ((e.scoring >> i & 1) && p[i]->rank == 2) S.v[j] += 8; break;
    case J_BUS: { bool f = false; for (int i = 0; i < k; i++) if ((e.scoring >> i & 1) && isFace(*p[i])) f = true; S.v[j] = f ? 0 : S.v[j] + 1; break; }
    default: break;
  }
}

// ---------------------------------------------------------------- search helpers
static double SCALE = 1;  // fewer samples when hands are large
static int scaled(int n, int least) { return max(least, (int)(n * SCALE)); }
static vector<unsigned> MASKS[17], MASKS5[17];
static void initMasks() {
  for (int n = 1; n <= 16; n++) for (unsigned m = 1; m < (1u << n); m++) {
    int k = __builtin_popcount(m); if (k > 5) continue;
    MASKS[n].push_back(m); if (k == min(5, n)) MASKS5[n].push_back(m);
  }
}
static inline int split(const Hand& h, unsigned m, const Card** p, const Card** q, int& nq) {
  int k = 0; nq = 0;
  for (size_t i = 0; i < h.size(); i++) if (m >> i & 1) p[k++] = h[i]; else q[nq++] = h[i];
  return k;
}
static inline bool isX(const Card* c) { return !c->deb && (c->enh == GLASS || c->ed == POLY); }
// Put the cards in the order that scores best (xMult cards last; best card first with Hanging Chad / Photograph).
static Eval arrange(const Card** p, int k, const Card* const* q, int nq, const State& S) {
  bool anyX = false; for (int i = 0; i < k; i++) if (isX(p[i])) anyX = true;
  if (!anyX && !HASCHAD && !HASPHOTO) return evalHand(p, k, q, nq, S);
  Eval b = evalHand(p, k, q, nq, S); const Card* o[5]; const Card* bo[5]; copy(p, p + k, bo);
  auto tryIt = [&]() { Eval e = evalHand(o, k, q, nq, S); if (e.score > b.score) { b = e; copy(o, o + k, bo); } };
  copy(p, p + k, o); stable_partition(o, o + k, [](const Card* c) { return !isX(c); }); tryIt();
  if (HASCHAD || HASPHOTO) for (int f = 0; f < k; f++) {
    int w = 0; o[w++] = p[f]; for (int i = 0; i < k; i++) if (i != f) o[w++] = p[i];
    stable_partition(o + 1, o + k, [](const Card* c) { return !isX(c); }); tryIt();
  }
  copy(bo, bo + k, p); return b;
}
static double bestPlay(const Hand& h, const State& S, unsigned* bm = nullptr) {
  int n = h.size(); if (!n) return 0;
  bool all = SMALLJ || HELDJ; if (!all) for (auto c : h) if (c->enh == STEEL) { all = true; break; }
  unsigned fm = 0; if (S.force) for (int i = 0; i < n; i++) if (h[i] == S.force) fm = 1u << i;
  double b = -1; const Card* p[16] = {}; const Card* q[16] = {}; int nq;
  const vector<unsigned>& masks = all ? MASKS[min(n, 16)] : MASKS5[min(n, 16)];
  for (unsigned m : masks) {
    if (fm && !(m & fm)) continue;
    int k = split(h, m, p, q, nq); double s = arrange(p, k, q, nq, S).score;
    if (s > b) { b = s; if (bm) *bm = m; }
  }
  return max(b, 0.0);
}
static void draw(Hand& h, Hand& pile, State& S, Rng& g, bool first = false) {
  int want = BOSS == B_SERPENT && !first ? 3 : max(0, HS - (int)h.size());
  while (want-- > 0 && !pile.empty() && h.size() < 16) { size_t i = g() % pile.size(); h.push_back(pile[i]); pile[i] = pile.back(); pile.pop_back(); }
  S.deckLeft = pile.size();
  if (BOSS == B_BELL && !h.empty()) { bool in = false; for (auto c : h) in |= c == S.force; if (!in) S.force = h[g() % h.size()]; }
}

// Value table: chance to still win with H hands and D discards, assuming typical improved hands.
static const int GRID = 300; static double STEP = 1; static vector<float> W[9][9];
static inline double wt(int H, int D, double need) {
  if (need <= 0) return 1; if (H <= 0) return 0;
  double z = need / STEP; int i = (int)z; if (i >= GRID - 1) return 0;
  double f = z - i; const auto& w = W[min(H, 8)][min(max(D, 0), 8)]; return w[i] * (1 - f) + w[i + 1] * f;
}
static double value(const Hand& h, const State& S) {
  if (S.need <= 0) return 1; if (S.H <= 0) return 0;
  double b = bestPlay(h, S), v = wt(S.H - 1, S.D, S.need - b);
  if (S.D > 0) v = max(v, wt(S.H, S.D - 1, S.need));
  return v + 1e-3 * b / (b + S.need);
}
// Average value after refilling the kept cards from the pile.
static double look(const Hand& keep, Hand& pile, const State& S, Rng& g, int N) {
  if (S.need <= 0) return 1; if (S.H <= 0) return 0;
  int n = pile.size(), want = BOSS == B_SERPENT ? 3 : max(0, HS - (int)keep.size()), k = min({want, n, 16 - (int)keep.size()});
  Hand h = keep; h.resize(keep.size() + k); State T = S; T.deckLeft = n - k; double a = 0;
  for (int s = 0; s < N; s++) {
    for (int i = 0; i < k; i++) { int j = i + g() % (n - i); swap(pile[i], pile[j]); h[keep.size() + i] = pile[i]; }
    if (BOSS == B_BELL && !h.empty()) { bool in = false; for (auto c : h) in |= c == T.force; if (!in) T.force = h[g() % h.size()]; }
    a += value(h, T);
  }
  return a / N;
}
static Hand rest(const Hand& h, unsigned m) { Hand k; for (size_t i = 0; i < h.size(); i++) if (!(m >> i & 1)) k.push_back(h[i]); return k; }

// Sensible sets of cards to keep: suits, straights, straight flushes, pairs and better.
static void discardMasks(const Hand& h, const State& S, vector<unsigned>& out) {
  int n = h.size(); vector<unsigned> keep; unsigned byR[15] = {0}, byS[4] = {0};
  for (int i = 0; i < n; i++) if (h[i]->enh != STONE) { byR[h[i]->rank] |= 1u << i; for (int s = 0; s < 4; s++) if (suitIs(*h[i], s, true)) byS[s] |= 1u << i; }
  int need = FOURF ? 4 : 5;
  auto top = [&](unsigned m, int k) { while (__builtin_popcount(m) > k) { int w = -1; for (int i = 0; i < n; i++) if ((m >> i & 1) && (w < 0 || h[i]->worth < h[w]->worth)) w = i; m &= ~(1u << w); } return m; };
  for (int s = 0; s < 4; s++) if (__builtin_popcount(byS[s]) >= 2) { keep.push_back(byS[s]); if (__builtin_popcount(byS[s]) > 5) keep.push_back(top(byS[s], 5)); }
  for (int lo = 1; lo + need - 1 <= 14; lo++) {
    unsigned m = 0; int c = 0; int span = need + (SHORTC ? 2 : 0);
    for (int j = lo; j < lo + span && j <= 14; j++) { unsigned r = byR[j == 1 ? 14 : j]; if (r) { m |= top(r, 1); c++; } }
    if (c >= need - 2 && c >= 2) keep.push_back(m);
    for (int s = 0; s < 4; s++) { unsigned f = 0; for (int j = lo; j < lo + span && j <= 14; j++) f |= byR[j == 1 ? 14 : j] & byS[s]; if (__builtin_popcount(f) >= need - 2 && __builtin_popcount(f) >= 2) keep.push_back(f); }
  }
  unsigned groups = 0, big = 0; int bc = 1;
  for (int r = 14; r >= 2; r--) { int c = __builtin_popcount(byR[r]); if (c >= 2) { groups |= byR[r]; keep.push_back(byR[r]); if (c > bc) { bc = c; big = byR[r]; } } }
  if (groups) keep.push_back(groups); if (big) keep.push_back(big);
  unsigned special = 0; for (int i = 0; i < n; i++) if (h[i]->worth >= 40) special |= 1u << i;
  if (special) { size_t z = keep.size(); keep.push_back(special); for (size_t i = 0; i < z; i++) keep.push_back(keep[i] | special); }
  unsigned hi = 0; for (int i = 0; i < n; i++) hi |= 1u << i; keep.push_back(top(hi, max(1, n - 5)));
  unsigned full = (1u << n) - 1, fm = 0; if (S.force) for (int i = 0; i < n; i++) if (h[i] == S.force) fm = 1u << i;
  set<unsigned> seen;
  for (unsigned k : keep) {
    unsigned d = full & ~k; if (!d) continue;
    while (__builtin_popcount(d) > 5) { int w = -1; for (int i = 0; i < n; i++) if ((d >> i & 1) && (1u << i) != fm && (w < 0 || h[i]->worth > h[w]->worth)) w = i; d &= ~(1u << w); }
    if (fm && !(d & fm)) { if (__builtin_popcount(d) == 5) d &= d - 1; d |= fm; }
    if (seen.insert(d).second) out.push_back(d);
  }
}
struct Act { unsigned m = 0; bool disc = false; Eval e; double v = 0; array<const Card*, 5> order{}; int k = 0; };
static Act makePlay(const Hand& h, unsigned m, const State& S) {
  Act a; a.m = m; const Card* p[16] = {}; const Card* q[16] = {}; int nq; a.k = split(h, m, p, q, nq); a.e = arrange(p, a.k, q, nq, S); copy(p, p + a.k, a.order.begin()); return a;
}
// Apply an action; returns true when the blind is beaten.
static void apply(Hand& h, Hand& pile, State& S, const Act& a, Rng& g) {
  if (a.disc) { const Card* p[16] = {}; const Card* q[16] = {}; int nq; int k = split(h, a.m, p, q, nq); afterDiscard(S, p, k); S.D--; h = rest(h, a.m); }
  else {
    Act b = a; h = rest(h, a.m);
    if (BOSS == B_HOOK && !h.empty()) {
      const Card* p[2]; int k = 0; while (k < 2 && !h.empty()) { size_t i = g() % h.size(); p[k++] = h[i]; h.erase(h.begin() + i); }
      afterDiscard(S, p, k); b.e = evalHand(b.order.data(), b.k, h.data(), h.size(), S);
    }
    afterPlay(S, b.order.data(), b.k, b.e);
    if (BOSS == B_CRIMSON && JK.size() > 1) { int d; do d = g() % JK.size(); while (d == S.dis); S.dis = d; }
  }
  if (S.need > 0 && S.H > 0) draw(h, pile, S, g);
}
static State peek(const Hand& h, const State& S, const Act& a) {  // state after the action, without drawing
  State T = S; const Card* p[16] = {}; const Card* q[16] = {}; int nq;
  if (a.disc) { int k = split(h, a.m, p, q, nq); afterDiscard(T, p, k); T.D--; } else afterPlay(T, a.order.data(), a.k, a.e);
  return T;
}
static Act decide(const Hand& h, Hand& pile, const State& S, Rng& g) {
  unsigned bm = 0; bestPlay(h, S, &bm); Act best = makePlay(h, bm, S);
  if (best.e.score >= S.need || (S.H == 1 && S.D == 0)) return best;
  vector<Act> c; c.push_back(best);
  unsigned sm = 0; for (int i = 0; i < best.k; i++) if (best.e.scoring >> i & 1) for (size_t x = 0; x < h.size(); x++) if (h[x] == best.order[i]) sm |= 1u << x;
  bool fok = true; if (S.force) { fok = false; for (size_t x = 0; x < h.size(); x++) if (h[x] == S.force && (sm >> x & 1)) fok = true; }
  if (sm && sm != bm && fok) c.push_back(makePlay(h, sm, S));
  vector<unsigned> d; discardMasks(h, S, d);
  for (unsigned m : d) { if (S.D > 0) { Act a; a.m = m; a.disc = true; c.push_back(a); } else if (S.H > 1) c.push_back(makePlay(h, m, S)); }
  for (auto& a : c) a.v = look(rest(h, a.m), pile, peek(h, S, a), g, 4);
  size_t K = min<size_t>(6, c.size()); partial_sort(c.begin(), c.begin() + K, c.end(), [](const Act& x, const Act& y) { return x.v > y.v; }); c.resize(K);
  for (auto& a : c) a.v = look(rest(h, a.m), pile, peek(h, S, a), g, scaled(24, 8));
  return *max_element(c.begin(), c.end(), [](const Act& x, const Act& y) { return x.v < y.v; });
}
static bool rollout(Hand h, Hand pile, State S, Rng& g) {
  int guard = 0; while (S.need > 0 && S.H > 0 && !h.empty() && guard++ < 30) { Act a = decide(h, pile, S, g); apply(h, pile, S, a, g); }
  return S.need <= 0;
}
static int threads() { int t = thread::hardware_concurrency(); return max(1, min(t, 16)); }
template <class F> static void parallel(size_t n, F f) {
  atomic<size_t> ix(0); vector<thread> th; int T = threads();
  for (int t = 0; t < T; t++) th.emplace_back([&, t] { Rng g(1234567u * (t + 1) + (unsigned)n); while (true) { size_t i = ix++; if (i >= n) break; f(i, g); } });
  for (auto& x : th) x.join();
}
static void buildTable(const Hand& all, const State& S0) {
  STEP = max(1.0, S0.need / (GRID - 10)); int H0 = min(S0.H, 8), D0 = min(S0.D, 8), M = scaled(400, 120), NS = scaled(8, 3);
  vector<Hand> hs(M); vector<Rng> gs; for (int i = 0; i < M; i++) gs.emplace_back(99 + i);
  parallel(M, [&](size_t i, Rng&) {  // one good discard from a random hand
    Rng& g = gs[i]; Hand h, pile = all; State S = S0; S.force = nullptr; draw(h, pile, S, g, true); vector<unsigned> d; discardMasks(h, S, d); double b = -1; unsigned bm = 0;
    for (unsigned m : d) { Hand k = rest(h, m); int n = pile.size(), w = min({HS - (int)k.size(), n}); if (w < 0) w = 0; Hand z = k; z.resize(k.size() + w); double a = 0;
      for (int s = 0; s < NS; s++) { for (int x = 0; x < w; x++) { int y = x + g() % (n - x); swap(pile[x], pile[y]); z[k.size() + x] = pile[x]; } a += min(bestPlay(z, S), S0.need); }
      if (a > b) { b = a; bm = m; } }
    if (bm) { h = rest(h, bm); draw(h, pile, S, g); } hs[i] = h; });
  vector<vector<double>> sc(9 * 9, vector<double>(M, 0));
  parallel(M, [&](size_t i, Rng&) { for (int H = 1; H <= H0; H++) for (int D = 0; D <= D0; D++) { State S = S0; S.H = H; S.D = D; S.force = nullptr; if (H < H0 && BOSS != B_EYE && BOSS != B_MOUTH) S.used = (1u << NT) - 1; S.deckLeft = max(0, (int)all.size() - HS - 5); sc[H * 9 + D][i] = bestPlay(hs[i], S); } });
  for (auto& r : W) for (auto& w : r) w.assign(GRID, 0);
  for (int D = 0; D < 9; D++) W[0][D][0] = 1;
  for (int H = 1; H <= H0; H++) for (int D = 0; D <= D0; D++) for (int i = 0; i < GRID; i++) {
    double nd = i * STEP; if (i == 0) { W[H][D][i] = 1; continue; }
    double dv = D > 0 ? W[H][D - 1][i] : 0, a = 0; for (double b : sc[H * 9 + D]) a += max(dv, wt(H - 1, D, nd - b)); W[H][D][i] = a / M;
  }
}

// ---------------------------------------------------------------- parsing
static string low(const string& s) { string r; for (char c : s) if (isalnum((unsigned char)c)) r += tolower(c); return r; }
static vector<string> splitList(const string& s, const char* sep) { vector<string> v; string t; for (char c : s) { if (strchr(sep, c)) { if (!t.empty()) v.push_back(t); t = ""; } else t += c; } if (!t.empty()) v.push_back(t); return v; }
[[noreturn]] static void die(const string& m) { fprintf(stderr, "error: %s\n", m.c_str()); exit(2); }
static string trim(string s) { while (!s.empty() && isspace((unsigned char)s.back())) s.pop_back(); size_t i = 0; while (i < s.size() && isspace((unsigned char)s[i])) i++; return s.substr(i); }
static const string RANKS = "23456789TJQKA", SUITS = "SHCD";
static bool parseRS(string t, int& r, int& s) {
  for (auto& c : t) c = toupper(c);
  if (t.size() == 3 && t.substr(0, 2) == "10") t = "T" + t.substr(2);
  if (t.size() != 2) return false; size_t a = RANKS.find(t[0]), b = SUITS.find(t[1]); if (a == string::npos || b == string::npos) return false; r = a + 2; s = b; return true;
}
static Card parseCard(const string& tok) {
  Card c; auto p = splitList(tok, "+"); if (p.empty()) die("empty card"); string n;
  if (low(p[0]) == "stone") { c.enh = STONE; c.rank = 2; n = "stone"; }
  else { if (!parseRS(p[0], c.rank, c.suit)) die("bad card '" + tok + "' (use e.g. TS, AH+glass+red)"); n = string() + RANKS[c.rank - 2] + SUITS[c.suit]; }
  for (size_t i = 1; i < p.size(); i++) {
    string m = low(p[i]); n += "+" + m;
    if (m == "bonus") c.enh = BONUS; else if (m == "mult") c.enh = MULTC; else if (m == "wild") c.enh = WILD; else if (m == "glass") c.enh = GLASS;
    else if (m == "steel") c.enh = STEEL; else if (m == "stone") c.enh = STONE; else if (m == "gold") c.enh = GOLD; else if (m == "lucky") c.enh = LUCKY;
    else if (m == "foil") c.ed = FOIL; else if (m == "holo") c.ed = HOLO; else if (m == "poly") c.ed = POLY;
    else if (m == "red") c.seal = RED; else if (m == "goldseal") c.seal = GOLDS; else if (m == "blue" || m == "purple") c.seal = OTHERS;
    else if (m == "debuffed") c.deb = true;
    else if (m.size() > 5 && m.substr(m.size() - 5) == "chips") c.extra = atof(m.c_str());
    else die("unknown card modifier '" + p[i] + "' in " + tok);
  }
  c.name = n; c.worth = (int)nominal(c.rank) + (c.enh == GLASS || c.ed == POLY ? 60 : 0) + (c.enh == STEEL ? 45 : 0) + (c.enh == WILD ? 12 : 0) + (c.enh == MULTC || c.enh == LUCKY || c.ed == HOLO ? 15 : 0) + (c.enh == BONUS || c.ed == FOIL ? 10 : 0) + (c.seal == RED ? 25 : 0) + (c.enh == STONE ? 12 : 0);
  return c;
}
static vector<Card> parseCards(const string& s) { vector<Card> v; for (auto& t : splitList(s, ", \n\t\r;")) v.push_back(parseCard(t)); return v; }
static vector<Card> namedDeck(const string& n) {
  vector<Card> v; string k = low(n);
  if (k == "checkered") { for (int i = 0; i < 2; i++) for (char s : string("SH")) for (char r : RANKS) v.push_back(parseCard(string() + r + s)); return v; }
  if (k != "standard" && k != "abandoned") return v;
  for (char s : SUITS) for (char r : RANKS) if (k == "standard" || !strchr("JQK", r)) v.push_back(parseCard(string() + r + s));
  return v;
}
static void parseJokers(const string& s, State& S) {
  for (auto tok : splitList(s, ",;")) {
    tok = trim(tok); if (tok.empty()) continue; auto p = splitList(tok, "/"); string name = trim(p[0]), val; size_t c = name.find(':');
    if (c != string::npos) { val = trim(name.substr(c + 1)); name = trim(name.substr(0, c)); }
    Joker j; j.name = name; const JDef* d = nullptr; string k = low(name);
    for (auto& x : JD) if (low(x.name) == k || "the" + k == low(x.name)) d = &x;
    double v = 0;
    if (d) {
      j.id = d->id; j.rarity = d->rarity; v = d->def;
      if (j.id == J_ANCIENT) { if (val.empty()) die("Ancient Joker needs a suit, e.g. Ancient Joker:H"); size_t q = SUITS.find(toupper(val[0])); if (q == string::npos) die("bad suit " + val); j.suit = q; }
      else if (j.id == J_IDOL) { if (!parseRS(val, j.rank, j.suit)) die("The Idol needs a card, e.g. The Idol:6H"); }
      else if (!val.empty()) v = atof(val.c_str());
      else if (d->rarity && (d->id == J_X || d->id == J_MULT || d->id == J_CHIPS) && d->id != J_NOEFFECT && !(d->def > 1)) die(string(d->name) + " needs its current value, e.g. " + d->name + (d->id == J_X ? ":1.5" : ":12"));
    } else {
      bool u = false; for (auto x : UNCOMMON) if (low(x) == k) { u = true; j.rarity = 2; }
      if (!val.empty()) die("no value is known for joker '" + name + "'. Use X:, Mult: or Chips: with its current bonus");
      fprintf(stderr, "note: '%s' has no modelled effect; it only counts as a joker%s\n", name.c_str(), u ? " (uncommon)" : "");
    }
    for (size_t i = 1; i < p.size(); i++) { string m = low(p[i]); if (m == "foil") j.ed = FOIL; else if (m == "holo") j.ed = HOLO; else if (m == "poly") j.ed = POLY; else if (m == "neg" || m == "negative") j.ed = NEGA; else if (m == "off") j.off = true; else if (m == "uncommon") j.rarity = 2; else die("unknown joker tag '" + p[i] + "'"); }
    if (JK.size() >= MAXJ) die("too many jokers"); S.v[JK.size()] = v; JK.push_back(j);
  }
}
static int typeOf(const string& s) { string k = low(s); for (int i = 0; i < NT; i++) if (low(TCODE[i]) == k || low(TNAME[i]) == k) return i; if (k == "tp") return TP; die("unknown hand type '" + s + "'"); }
static void setBoss(const string& s) {
  string k = low(s); if (k.rfind("the", 0) == 0) k = k.substr(3); BOSSNAME = s;
  static const map<string, Boss> m = {{"", B_NONE}, {"none", B_NONE}, {"flint", B_FLINT}, {"psychic", B_PSYCHIC}, {"eye", B_EYE}, {"mouth", B_MOUTH}, {"arm", B_ARM}, {"hook", B_HOOK}, {"serpent", B_SERPENT}, {"tooth", B_TOOTH}, {"crimsonheart", B_CRIMSON}, {"ceruleanbell", B_BELL}};
  auto i = m.find(k); if (i != m.end()) { BOSS = i->second; return; }
  BOSS = B_OTHER; static const set<string> ok = {"goad", "head", "club", "window", "plant", "verdantleaf"}; if (ok.count(k)) return;
  fprintf(stderr, "note: boss '%s' has no modelled rule; give the hands, discards, hand size and target shown on screen\n", s.c_str());
}
static void debuff(Card& c) {
  string k = low(BOSSNAME); if (k.rfind("the", 0) == 0) k = k.substr(3); int s = k == "goad" ? 0 : k == "head" ? 1 : k == "club" ? 2 : k == "window" ? 3 : -1;
  if (s >= 0 && suitIs(c, s, true)) c.deb = true; if (k == "plant" && isFace(c)) c.deb = true; if (k == "verdantleaf") c.deb = true;
}
static const char* HELP = R"(balatro_solver: exact scoring and play advice for Balatro

  balatro_solver score  --play CARDS [--held CARDS] [options]     exact score of one play, cards in the order played
  balatro_solver advise --hand CARDS --target N [options]         ranks plays and discards by chance to beat the blind
  balatro_solver odds   --target N [options]                      chance to beat a blind before the hand is dealt
  balatro_solver jokers                                           lists the modelled jokers and their :value

Cards    TS = ten of spades (S H C D). Modifiers with +: bonus mult wild glass steel stone gold lucky / foil holo poly /
         red goldseal blue purple / debuffed / 15chips (Hiker). Example: "KH+glass+red,7C+goldseal,stone"
Options  --jokers "Ramen:1.73,Joker Stencil/neg,Blueprint,Bootstraps/holo"   left to right; /foil /holo /poly /neg /off
         --slots N        joker slots shown on screen (default 5, +1 per negative joker)
         --levels "ST3,FL2"   hand levels, default 1   (HC PR 2P 3K ST FL FH 4K SF 5K FHS FF)
         --deck standard|abandoned|checkered|FILE|"CARDS"   full deck; --add CARDS / --remove CARDS change it
         --out CARDS      cards of the deck already played or discarded this round
         --hands N (4)  --discards N (3)  --hand-size N (8)  --money N (0)   as shown on screen, this hand included
         --boss "The Hook"    debuffs and rules are applied (see references/bosses.md for what is modelled)
         --used "FL,PR"   hand types already played this round (Card Sharp, The Eye, The Mouth)
         --played "FL7"   times each hand type was played this run (Supernova)
         --force CARD     card locked by Cerulean Bell       --plasma    Plasma Deck balancing
         --time SECONDS (20)   --top N (8)
)";

int main(int argc, char** argv) {
  string cmd = argc > 1 ? argv[1] : "help"; if (cmd == "help" || cmd == "--help" || cmd == "-h") { fputs(HELP, stdout); return 0; }
  if (cmd == "jokers") { for (auto& d : JD) printf("%-18s %s\n", d.name, d.val); return 0; }
  if (cmd != "score" && cmd != "advise" && cmd != "odds") die("unknown command '" + cmd + "' (try help)");
  map<string, string> o; static const set<string> known = {"play", "held", "hand", "target", "jokers", "slots", "levels", "deck", "add", "remove", "out", "hands", "discards", "hand-size", "money", "boss", "used", "played", "force", "time", "top"};
  for (int i = 2; i < argc; i++) { string a = argv[i]; if (a.rfind("--", 0) != 0) die("unexpected '" + a + "'"); a = a.substr(2); if (a == "plasma") { PLASMA = true; continue; } if (!known.count(a)) die("unknown option --" + a); if (i + 1 >= argc) die("--" + a + " needs a value"); o[a] = argv[++i]; }
  auto num = [&](const char* k, double d) { if (!o.count(k)) return d; string s; for (char c : o[k]) if (c != ',') s += c; char* e; double v = strtod(s.c_str(), &e); if (*e || s.empty()) die(string("--") + k + " needs a number"); return v; };
  State S; S.H = num("hands", 4); S.D = num("discards", 3); S.money = num("money", 0); HS = num("hand-size", 8); S.need = num("target", 0); S.lv.fill(1);
  if (S.H < 1 || S.H > 8) die("--hands must be 1 to 8"); if (S.D < 0 || S.D > 8) die("--discards must be 0 to 8"); if (HS < 1 || HS > 16) die("--hand-size must be 1 to 16");
  for (auto& t : splitList(o["levels"], ", ")) { size_t e = t.size(); while (e > 0 && isdigit((unsigned char)t[e - 1])) e--; if (e == t.size()) die("bad level '" + t + "'"); string n = t.substr(0, e); int lv = atoi(t.c_str() + e); S.lv[typeOf(n)] = max(1, lv); }
  for (auto& t : splitList(o["played"], ", ")) { size_t e = t.size(); while (e > 0 && isdigit((unsigned char)t[e - 1])) e--; S.plays[typeOf(t.substr(0, e))] = atoi(t.c_str() + e); }
  for (auto& t : splitList(o["used"], ",")) S.used |= 1u << typeOf(trim(t));
  parseJokers(o["jokers"], S); if (o.count("boss")) setBoss(o["boss"]);
  int neg = 0; for (size_t i = 0; i < JK.size(); i++) { neg += JK[i].ed == NEGA; if (JK[i].off && BOSS == B_CRIMSON) { S.dis = i; JK[i].off = false; } }
  SLOTS = num("slots", 5 + neg);
  for (int d = -1; d < (int)JK.size(); d++) { linkJokers(d); Links L; copy(SRC, SRC + MAXJ, L.s.begin()); LINK.push_back(L); }
  auto owns = [&](JId id) { for (size_t j = 0; j < JK.size(); j++) if (JK[j].id == id && !JK[j].off) return true; return false; };
  FOURF = owns(J_FOUR); SHORTC = owns(J_SHORTCUT); SMEAR = owns(J_SMEARED); SPLASH = owns(J_SPLASH); PAREI = owns(J_PAREIDOLIA); HASCHAD = owns(J_CHAD); HASPHOTO = owns(J_PHOTO);
  HELDJ = owns(J_BARON) || owns(J_SHOOTMOON) || owns(J_FIST); SMALLJ = owns(J_HALF) || owns(J_SQUARE); initMasks();

  if (cmd == "score") {
    auto pv = parseCards(o["play"]), hv = parseCards(o["held"]); if (pv.empty() || pv.size() > 5) die("--play needs 1 to 5 cards");
    for (auto& c : pv) debuff(c); for (auto& c : hv) debuff(c); Hand p, h; for (auto& c : pv) p.push_back(&c); for (auto& c : hv) h.push_back(&c);
    if (o.count("deck") || o.count("out")) { auto d = namedDeck(o.count("deck") ? o["deck"] : "standard"); if (d.empty()) d = parseCards(o["deck"]); S.deckLeft = (int)d.size() - (int)parseCards(o["out"]).size() - (int)p.size() - (int)h.size(); }
    if (BOSS == B_HOOK) fprintf(stderr, "note: The Hook discards 2 held cards before scoring; pass --held and joker values as they are after that\n");
    Eval e = evalHand(p.data(), p.size(), h.data(), h.size(), S); if (!e.legal) { printf("%s: not allowed by this boss, scores 0\n", TNAME[e.type]); return 0; }
    printf("%s level %d: %.10g chips x %.10g mult = %.0f\n", TNAME[e.type], S.lv[e.type], e.chips, e.mult, e.score); return 0;
  }
  if (S.need <= 0) die("--target is required (points still needed)");
  vector<Card> deck; string dn = o.count("deck") ? o["deck"] : "standard"; deck = namedDeck(dn);
  if (deck.empty()) { ifstream f(dn); if (f) { stringstream b; string line; while (getline(f, line)) { size_t c = line.find('#'); b << (c == string::npos ? line : line.substr(0, c)) << "\n"; } deck = parseCards(b.str()); } else deck = parseCards(dn); }
  bool named = !namedDeck(dn).empty();  // with a named deck, "AH+glass" stands for the ace of hearts after it was enhanced
  auto take = [&](const Card& c) {
    for (int pass = 0; pass < (named ? 2 : 1); pass++) for (size_t i = 0; i < deck.size(); i++) if (deck[i].name == (pass ? c.name.substr(0, 2) : c.name)) { deck.erase(deck.begin() + i); return true; }
    return false;
  };
  for (auto& c : parseCards(o["remove"])) if (!take(c)) die("--remove: " + c.name + " is not in the deck"); for (auto& c : parseCards(o["add"])) deck.push_back(c);
  for (auto& c : parseCards(o["out"])) if (!take(c)) die("--out: " + c.name + " is not in the deck (write its modifiers exactly as in the deck)");
  vector<Card> hv = parseCards(o["hand"]); for (auto& c : hv) { bool d = c.deb; Card x = c; if (!take(x)) { if (d) { size_t q = x.name.find("+debuffed"); if (q != string::npos) x.name.erase(q, 9); } if (!d || !take(x)) die("--hand: " + c.name + " is not in the deck (write its modifiers exactly as in the deck)"); } }
  if (hv.size() > 16) die("at most 16 cards in hand"); for (auto& c : deck) debuff(c); for (auto& c : hv) debuff(c);
  Hand pile, hand; for (auto& c : deck) pile.push_back(&c); for (auto& c : hv) hand.push_back(&c); S.deckLeft = pile.size();
  if (o.count("force")) { string f = parseCard(o["force"]).name; for (auto c : hand) if (c->name == f) S.force = c; if (!S.force) die("--force card is not in the hand"); }
  Hand all = pile; all.insert(all.end(), hand.begin(), hand.end()); if ((int)all.size() < HS) HS = all.size();
  { bool every = SMALLJ || HELDJ; for (auto x : all) every |= x->enh == STEEL; int big = min(16, max(HS, (int)hand.size())); SCALE = min(1.0, 300.0 / (every ? MASKS[big].size() : MASKS5[big].size())); }
  buildTable(all, S);
  double TL = num("time", 20); auto t0 = chrono::steady_clock::now(); auto el = [&] { return chrono::duration<double>(chrono::steady_clock::now() - t0).count(); };
  if (cmd == "odds") {
    if (!hand.empty()) die("odds takes no --hand; use advise"); atomic<int> w(0), n(0);
    parallel(20000, [&](size_t, Rng& g) { if (el() > TL || n >= 4000) return; Hand h, p = pile; State T = S; draw(h, p, T, g, true); bool ok = rollout(h, p, T, g); w += ok; n++; });
    double p = (double)w / max(1, (int)n); printf("chance to win: %.1f%% (+-%.1f, %d simulated rounds)\n", 100 * p, 196 * sqrt(max(p * (1 - p), 1.0 / n) / n), (int)n); return 0;
  }
  if (hand.empty()) die("advise needs --hand");
  vector<Act> c; int n = hand.size(); unsigned fm = 0; if (S.force) for (int i = 0; i < n; i++) if (hand[i] == S.force) fm = 1u << i;
  if (n <= 10) for (unsigned m : MASKS[n]) { if (fm && !(m & fm)) continue; c.push_back(makePlay(hand, m, S)); if (S.D > 0) { Act a; a.m = m; a.disc = true; c.push_back(a); } }
  else { vector<unsigned> d; discardMasks(hand, S, d); for (unsigned m : d) { if (S.D > 0) { Act a; a.m = m; a.disc = true; c.push_back(a); } c.push_back(makePlay(hand, m, S)); } vector<Act> q; for (unsigned m : MASKS5[n]) if (!fm || (m & fm)) q.push_back(makePlay(hand, m, S)); size_t K = min<size_t>(40, q.size()); partial_sort(q.begin(), q.begin() + K, q.end(), [](const Act& a, const Act& b) { return a.e.score > b.e.score; }); c.insert(c.end(), q.begin(), q.begin() + K); }
  { set<string> seen; vector<Act> u; for (auto& a : c) { vector<string> z; for (int i = 0; i < n; i++) if (a.m >> i & 1) z.push_back(hand[i]->name); sort(z.begin(), z.end()); string key = a.disc ? "d" : "p"; for (auto& x : z) key += " " + x; if (seen.insert(key).second) u.push_back(a); } c.swap(u); }
  auto better = [](const Act& a, const Act& b) { return a.v > b.v; };
  vector<Act> sure; for (auto& a : c) if (!a.disc && a.e.score >= S.need && BOSS != B_HOOK) sure.push_back(a);
  auto show = [&](const Act& a) { string z; if (a.disc) { for (int i = 0; i < n; i++) if (a.m >> i & 1) z += (z.empty() ? "" : " ") + hand[i]->name; } else for (int i = 0; i < a.k; i++) z += (z.empty() ? "" : " ") + a.order[i]->name; return z; };
  auto moved = [&](const Act& a) { if (a.disc) return false; int i = 0; for (int x = 0; x < n; x++) if (a.m >> x & 1) { if (hand[x] != a.order[i]) return true; i++; } return false; };
  int TOP = num("top", 8);
  if (!sure.empty()) {  // a play that wins now: show the ones with the largest margin
    sort(sure.begin(), sure.end(), [](const Act& a, const Act& b) { if (a.e.score != b.e.score) return a.e.score > b.e.score; return a.k < b.k; }); printf("These plays win now:\n");
    for (int i = 0; i < (int)sure.size() && i < min(TOP, 5); i++) printf("PLAY     %-34s %-15s scores %.0f%s\n", show(sure[i]).c_str(), TNAME[sure[i].e.type], sure[i].e.score, moved(sure[i]) ? "  (drag into this order)" : ""); return 0;
  }
  auto pass = [&](int N) { parallel(c.size(), [&](size_t i, Rng& g) { Hand p = pile; c[i].v = look(rest(hand, c[i].m), p, peek(hand, S, c[i]), g, N); }); sort(c.begin(), c.end(), better); };
  pass(scaled(12, 4)); if (c.size() > 120) c.resize(120); pass(scaled(80, 20)); if (c.size() > 40) c.resize(40); pass(scaled(400, 60));
  vector<Act> top; int np = 0, nd = 0; for (auto& a : c) { if (a.disc ? nd >= 8 : np >= 8) continue; (a.disc ? nd : np)++; top.push_back(a); }
  vector<int> w(top.size(), 0), k(top.size(), 0), act(top.size()); for (size_t i = 0; i < act.size(); i++) act[i] = i; mutex mu;
  auto rate = [&](int i) { return (w[i] + 1.0) / (k[i] + 2.0); };
  for (int round = 0; round < 5 && el() < TL; round++) {
    double end = TL * (round + 1) / 5; int per = 1200; vector<int> jobs; for (int q = 0; q < per; q++) for (int i : act) jobs.push_back(i);
    parallel(jobs.size(), [&](size_t q, Rng& g) { if (el() > end) return; g.discard(q % 7 + round); int i = jobs[q]; Hand h = hand, p = pile; State T = S; apply(h, p, T, top[i], g); bool ok = T.need <= 0 || rollout(h, p, T, g); lock_guard<mutex> l(mu); w[i] += ok; k[i]++; });
    sort(act.begin(), act.end(), [&](int a, int b) { return rate(a) > rate(b); }); act.resize(max<size_t>(2, act.size() * 6 / 10));
  }
  vector<int> ord(top.size()); for (size_t i = 0; i < ord.size(); i++) ord[i] = i;
  auto lower = [&](int i) { double p = rate(i); return p - sqrt(p * (1 - p) / max(1, k[i])); };  // prefer well-tested options
  sort(ord.begin(), ord.end(), [&](int a, int b) { return lower(a) > lower(b); });
  for (int x = 0; x < (int)ord.size() && x < TOP; x++) {
    int i = ord[x]; bool sim = k[i] > 0; double p = sim ? (double)w[i] / k[i] : min(1.0, top[i].v); char sc[96] = "", pm[32] = "(quick estimate)";
    if (sim) snprintf(pm, sizeof pm, "(+-%.1f)", 196 * sqrt(max(p * (1 - p), 1.0 / k[i]) / k[i])); if (!top[i].disc) snprintf(sc, sizeof sc, "%s, scores %.0f%s", TNAME[top[i].e.type], top[i].e.score, moved(top[i]) ? "  (drag into this order)" : "");
    printf("%s  %-34s win %5.1f%% %-8s %s\n", top[i].disc ? "DISCARD" : "PLAY   ", show(top[i]).c_str(), 100 * p, pm, sc);
  }
  return 0;
}
