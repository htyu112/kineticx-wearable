#include "ui.h"

#include <lvgl.h>
#include <math.h>
#include <time.h>

#include "board_pins.h"
#include "buzzer.h"
#include "config.h"
#include "display.h"

// ---- Look (matches the mockup) ----
static const uint32_t C_BG     = 0x000000;
static const uint32_t C_TEXT   = 0xF5F5F7;
static const uint32_t C_MUTED  = 0x86868B;
static const uint32_t C_LEMON  = 0xFFF176;
static const uint32_t C_GOLD   = 0xD4AF37;
static const uint32_t C_DOT    = 0x3A3A3C;

// ---- Runs, in wheel order ----
// One timing program for every run. Every gate crossing comes in through the
// same path (uiGateCrossed); a run only says where its clock starts and how
// many gates it uses.
enum class ClockStart : uint8_t {
  AtGo,          // blocks: clock starts at the GO beep, stops at the finish gate
  AtFirstGate,   // flys: GO starts the run-in, clock runs gate 1 -> gate 2
};
// Gate positions in metres. Blocks runs: measured from the start line (the
// last gate is the finish; any earlier ones are splits). Flys: measured from
// gate 1, so the first entry is 0.
// A splits run is just a longer list, e.g. {10, 20, 30, 60, 100} for a 100 m
// with 10/20/30/60 m splits (its on-screen splits view is still to design).
static const float G_10[] = {10}, G_20[] = {20}, G_30[] = {30};
static const float G_FLY10[] = {0, 10}, G_FLY20[] = {0, 20}, G_FLY30[] = {0, 30};
static const float G_40YD[] = {36.576f}, G_60[] = {60}, G_100[] = {100};
#define GATES(a) a, (uint8_t)(sizeof(a) / sizeof(a[0]))

struct Run {
  const char* dist; const char* shortType; const char* longType;
  ClockStart start; const float* gateM; uint8_t gateCount;
};
static const Run RUNS[] = {
    {"10m", "ACCEL", "ACCELERATION", ClockStart::AtGo, GATES(G_10)},
    {"20m", "ACCEL", "ACCELERATION", ClockStart::AtGo, GATES(G_20)},
    {"30m", "ACCEL", "ACCELERATION", ClockStart::AtGo, GATES(G_30)},
    {"10m", "FLY", "FLY", ClockStart::AtFirstGate, GATES(G_FLY10)},
    {"20m", "FLY", "FLY", ClockStart::AtFirstGate, GATES(G_FLY20)},
    {"30m", "FLY", "FLY", ClockStart::AtFirstGate, GATES(G_FLY30)},
    {"40yd", "DASH", "DASH", ClockStart::AtGo, GATES(G_40YD)},
    {"60m", "SPRINT", "SPRINT", ClockStart::AtGo, GATES(G_60)},
    {"100m", "SPRINT", "SPRINT", ClockStart::AtGo, GATES(G_100)},
};
static const int RUN_COUNT = sizeof(RUNS) / sizeof(RUNS[0]);

static uint32_t typeColor(const Run& r) {
  if (strcmp(r.shortType, "ACCEL") == 0) return C_LEMON;
  if (strcmp(r.shortType, "FLY") == 0) return C_GOLD;
  return C_TEXT;
}

// ---- State ----
enum class Screen { Home, Picker, Marks, Set, Go, Clock };
static Screen screen = Screen::Home;
static int picked = -1;   // index into RUNS, -1 = nothing picked yet
static int wheelIdx = 0;  // run in the middle of the wheel

static lv_obj_t* clockLabel = nullptr;
static lv_obj_t* dateLabel = nullptr;
static lv_obj_t* pickBox = nullptr;
static lv_obj_t* wheelItems[RUN_COUNT];
static lv_obj_t* wheelDist[RUN_COUNT];
static lv_obj_t* wheelType[RUN_COUNT];
static lv_obj_t* wheelDots[RUN_COUNT];
static lv_timer_t* seqTimer = nullptr;   // marks -> set -> go -> clock
static lv_timer_t* clockTick = nullptr;  // live time while running

// Clock for the current run. Times are micros() from the watch's own clock.
enum class ClockState { WaitingFirstGate, Running, Stopped };
static ClockState clockState = ClockState::Stopped;
static uint32_t clockStartUs = 0;
static uint32_t clockResultUs = 0;
static const int MAX_GATES = 8;
static uint32_t gateUs[MAX_GATES];  // each gate's crossing time, micros()
static uint8_t gatesCrossed = 0;
static lv_obj_t* timeLabel = nullptr;
static lv_obj_t* subLabel = nullptr;
static lv_obj_t* hintLabel = nullptr;
static const int ICON_BOX = 40;  // line objects are 40x40, icon centered in them
static lv_point_t iconPts[5];
static lv_obj_t* iconGlow = nullptr;
static lv_obj_t* iconLine = nullptr;

// Picker geometry (landscape 320x170), from the mockup.
static const int BOX_X = 50, BOX_Y = 30, BOX_W = 220, BOX_H = 82;
static const int WHEEL_STEP = 150;

// ---- Helpers ----
static lv_obj_t* newScreen() {
  lv_obj_t* scr = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scr, lv_color_hex(C_BG), 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
  return scr;
}

static void showScreen(lv_obj_t* scr, Screen s) {
  if (seqTimer) { lv_timer_del(seqTimer); seqTimer = nullptr; }
  if (clockTick) { lv_timer_del(clockTick); clockTick = nullptr; }
  timeLabel = subLabel = hintLabel = nullptr;
  clockLabel = dateLabel = pickBox = nullptr;
  iconGlow = iconLine = nullptr;
  screen = s;
  lv_scr_load_anim(scr, LV_SCR_LOAD_ANIM_NONE, 0, 0, true);  // deletes the old screen
}

static lv_obj_t* label(lv_obj_t* parent, const char* text, const lv_font_t* font, uint32_t color,
                       int letterSpace = 0) {
  lv_obj_t* l = lv_label_create(parent);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  if (letterSpace) lv_obj_set_style_text_letter_space(l, letterSpace, 0);
  return l;
}

// Full-width, centered text whose top sits at y.
static lv_obj_t* centered(lv_obj_t* parent, const char* text, const lv_font_t* font, uint32_t color,
                          int y, int letterSpace = 0, int lineSpace = 0) {
  lv_obj_t* l = label(parent, text, font, color, letterSpace);
  lv_obj_set_width(l, LV_PCT(100));
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  if (lineSpace) lv_obj_set_style_text_line_space(l, lineSpace, 0);
  lv_obj_set_pos(l, 0, y);
  return l;
}

static void glow(lv_obj_t* o, int width, lv_opa_t opa) {
  lv_obj_set_style_shadow_color(o, lv_color_hex(C_LEMON), 0);
  lv_obj_set_style_shadow_width(o, width, 0);
  lv_obj_set_style_shadow_opa(o, opa, 0);
  lv_obj_set_style_shadow_spread(o, 0, 0);
}

// Pill with the picked run, top of screens C and D.
static void runPill(lv_obj_t* parent) {
  if (picked < 0) return;
  const Run& r = RUNS[picked];
  lv_obj_t* pill = lv_obj_create(parent);
  lv_obj_set_size(pill, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_style_bg_opa(pill, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_color(pill, lv_color_hex(C_LEMON), 0);
  lv_obj_set_style_border_width(pill, 2, 0);
  lv_obj_set_style_radius(pill, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_pad_hor(pill, 12, 0);
  lv_obj_set_style_pad_ver(pill, 6, 0);
  lv_obj_set_style_pad_column(pill, 6, 0);
  lv_obj_set_flex_flow(pill, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(pill, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_clear_flag(pill, LV_OBJ_FLAG_SCROLLABLE);
  label(pill, r.dist, &lv_font_montserrat_14, C_TEXT);
  label(pill, r.shortType, &lv_font_montserrat_12, typeColor(r), 1);
  lv_obj_align(pill, LV_ALIGN_TOP_MID, 0, 16);
}

static void changeRunHint(lv_obj_t* parent) {
  centered(parent, "Turn sideways\nto change run", &lv_font_montserrat_12, C_MUTED, 272, 0, 3);
}

// ---- A: Home ----
static void updateClock(lv_timer_t*) {
  if (!clockLabel) return;
  struct tm t;
  if (!getLocalTime(&t, 0)) {
    lv_label_set_text(clockLabel, "--:--");
    lv_label_set_text(dateLabel, "");
    return;
  }
  static const char* DAYS[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  static const char* MONTHS[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  lv_label_set_text_fmt(clockLabel, "%02d:%02d", t.tm_hour, t.tm_min);
  lv_label_set_text_fmt(dateLabel, "%s %d %s", DAYS[t.tm_wday], t.tm_mday, MONTHS[t.tm_mon]);
}

// A4 icon: a 12x22 watch outline, redrawn at each angle (0-90 degrees) as a
// line loop. A wide, faint line underneath is the glow. No LVGL transforms:
// LVGL 8.3's software renderer drops transformed widgets (seen in the desktop render).

static void setIconAngle(int32_t tenthsDeg) {
  float a = tenthsDeg * 3.14159265f / 1800.0f;
  float c = cosf(a), s = sinf(a);
  const float hw = 6, hh = 11, mid = ICON_BOX / 2.0f;
  const float corners[4][2] = {{-hw, -hh}, {hw, -hh}, {hw, hh}, {-hw, hh}};
  for (int i = 0; i < 4; i++) {
    iconPts[i].x = (lv_coord_t)lroundf(mid + corners[i][0] * c - corners[i][1] * s);
    iconPts[i].y = (lv_coord_t)lroundf(mid + corners[i][0] * s + corners[i][1] * c);
  }
  iconPts[4] = iconPts[0];
  if (iconGlow) lv_line_set_points(iconGlow, iconPts, 5);
  if (iconLine) lv_line_set_points(iconLine, iconPts, 5);
}

static void twistAnim(void*, int32_t v) { setIconAngle(v); }

static lv_obj_t* iconLineObj(lv_obj_t* parent, int width, lv_opa_t opa, int x, int y) {
  lv_obj_t* l = lv_line_create(parent);
  lv_obj_set_size(l, ICON_BOX, ICON_BOX);
  lv_obj_set_pos(l, x, y);
  lv_obj_set_style_line_color(l, lv_color_hex(C_LEMON), 0);
  lv_obj_set_style_line_width(l, width, 0);
  lv_obj_set_style_line_opa(l, opa, 0);
  lv_obj_set_style_line_rounded(l, true, 0);
  return l;
}

static void showHome() {
  displaySetRotation(0);
  lv_obj_t* scr = newScreen();
  centered(scr, "KINETICX", &lv_font_montserrat_12, C_MUTED, 18, 2);
  lv_obj_t* clk = centered(scr, "--:--", &lv_font_montserrat_48, C_TEXT, 105);
  lv_obj_t* date = centered(scr, "", &lv_font_montserrat_14, C_MUTED, 160, 1);

  // A4: glowing watch outline that keeps twisting sideways and back.
  const int iconX = (LCD_NATIVE_W - ICON_BOX) / 2, iconY = 246 - ICON_BOX / 2;
  iconGlow = iconLineObj(scr, 7, LV_OPA_30, iconX, iconY);
  iconLine = iconLineObj(scr, 2, LV_OPA_COVER, iconX, iconY);
  setIconAngle(0);
  lv_obj_t* icon = iconLine;

  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, icon);
  lv_anim_set_exec_cb(&a, twistAnim);
  lv_anim_set_values(&a, 0, 900);  // 0.1 degree units: 0 -> 90 degrees
  lv_anim_set_time(&a, 600);
  lv_anim_set_playback_time(&a, 600);
  lv_anim_set_playback_delay(&a, 600);
  lv_anim_set_repeat_delay(&a, 600);
  lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
  lv_anim_start(&a);

  centered(scr, "Turn sideways\nto pick a run", &lv_font_montserrat_14, C_TEXT, 266, 0, 3);

  lv_obj_t* glowObj = iconGlow;
  showScreen(scr, Screen::Home);
  iconGlow = glowObj;
  iconLine = icon;
  clockLabel = clk;
  dateLabel = date;
  updateClock(nullptr);
}

// ---- B: Run picker ----
static void setX(void* obj, int32_t v) { lv_obj_set_x((lv_obj_t*)obj, v); }

static void refreshWheel(bool animate) {
  bool centerPicked = (picked == wheelIdx);
  for (int i = 0; i < RUN_COUNT; i++) {
    int d = i - wheelIdx;
    int ad = abs(d);
    int targetX = BOX_X + d * WHEEL_STEP;
    lv_obj_t* item = wheelItems[i];
    if (animate) {
      lv_anim_t a;
      lv_anim_init(&a);
      lv_anim_set_var(&a, item);
      lv_anim_set_exec_cb(&a, setX);
      lv_anim_set_values(&a, lv_obj_get_x(item), targetX);
      lv_anim_set_time(&a, 220);
      lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
      lv_anim_start(&a);
    } else {
      lv_obj_set_x(item, targetX);
    }
    // Neighbours: smaller type (~0.7x) and 35% opacity, as in the mockup.
    lv_obj_set_style_text_font(wheelDist[i], ad == 0 ? &lv_font_montserrat_44 : &lv_font_montserrat_30, 0);
    lv_obj_set_style_text_font(wheelType[i], ad == 0 ? &lv_font_montserrat_12 : &lv_font_montserrat_10, 0);
    lv_obj_set_style_opa(item, ad == 0 ? LV_OPA_COVER : 89, 0);  // 89/255 = 0.35
    lv_obj_set_style_text_color(wheelDist[i], lv_color_hex(ad == 0 && i == picked ? C_LEMON : C_TEXT), 0);

    bool active = (i == wheelIdx);
    lv_obj_set_width(wheelDots[i], active ? 14 : 5);
    lv_obj_set_style_bg_color(wheelDots[i], lv_color_hex(active ? C_LEMON : C_DOT), 0);
  }
  // B7: lay the dots out left to right (the active one is wider).
  int dx = (LCD_NATIVE_H - ((RUN_COUNT - 1) * 10 + 14)) / 2;
  for (int i = 0; i < RUN_COUNT; i++) {
    lv_obj_set_x(wheelDots[i], dx);
    dx += (i == wheelIdx ? 14 : 5) + 5;
  }
  // B5: brighter glow + faint fill once the middle run is picked.
  glow(pickBox, centerPicked ? 22 : 14, centerPicked ? LV_OPA_80 : LV_OPA_40);
  lv_obj_set_style_bg_color(pickBox, lv_color_hex(C_LEMON), 0);
  lv_obj_set_style_bg_opa(pickBox, centerPicked ? 20 : LV_OPA_TRANSP, 0);
}

static void spinWheel(int step) {
  int next = wheelIdx + step;
  if (next < 0 || next >= RUN_COUNT) return;  // stops at the ends, no wrap
  wheelIdx = next;
  refreshWheel(true);
}

static void itemClicked(lv_event_t* e) {
  int i = (int)(intptr_t)lv_event_get_user_data(e);
  if (i == wheelIdx) {
    picked = i;
    refreshWheel(false);
  } else {
    spinWheel(i > wheelIdx ? 1 : -1);
  }
}

static void pickerGesture(lv_event_t*) {
  lv_indev_t* indev = lv_indev_get_act();
  if (!indev) return;
  lv_dir_t dir = lv_indev_get_gesture_dir(indev);
  if (dir == LV_DIR_LEFT) spinWheel(1);
  else if (dir == LV_DIR_RIGHT) spinWheel(-1);
  else return;
  lv_indev_wait_release(indev);  // a swipe is not also a tap
}

static void showPicker(uint8_t rotation) {
  displaySetRotation(rotation);
  if (picked >= 0) wheelIdx = picked;
  lv_obj_t* scr = newScreen();
  lv_obj_add_event_cb(scr, pickerGesture, LV_EVENT_GESTURE, nullptr);

  centered(scr, "KINETICX", &lv_font_montserrat_12, C_MUTED, 8, 2);

  lv_obj_t* box = lv_obj_create(scr);
  lv_obj_set_pos(box, BOX_X, BOX_Y);
  lv_obj_set_size(box, BOX_W, BOX_H);
  lv_obj_set_style_border_color(box, lv_color_hex(C_LEMON), 0);
  lv_obj_set_style_border_width(box, 2, 0);
  lv_obj_set_style_radius(box, 10, 0);
  lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

  for (int i = 0; i < RUN_COUNT; i++) {
    lv_obj_t* item = lv_obj_create(scr);
    lv_obj_set_size(item, BOX_W, BOX_H);
    lv_obj_set_pos(item, BOX_X + (i - wheelIdx) * WHEEL_STEP, BOX_Y);
    lv_obj_set_style_bg_opa(item, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(item, 0, 0);
    lv_obj_set_style_pad_all(item, 0, 0);
    lv_obj_set_style_pad_row(item, 6, 0);
    lv_obj_set_flex_flow(item, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(item, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(item, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(item, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(item, itemClicked, LV_EVENT_CLICKED, (void*)(intptr_t)i);

    lv_obj_t* dist = label(item, RUNS[i].dist, &lv_font_montserrat_44, C_TEXT);
    lv_obj_t* type = label(item, RUNS[i].longType, &lv_font_montserrat_12, typeColor(RUNS[i]), 1);
    lv_obj_add_flag(dist, LV_OBJ_FLAG_GESTURE_BUBBLE | LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_add_flag(type, LV_OBJ_FLAG_GESTURE_BUBBLE | LV_OBJ_FLAG_EVENT_BUBBLE);
    wheelItems[i] = item;
    wheelDist[i] = dist;
    wheelType[i] = type;
  }

  // B7: position dots under the box (x is set in refreshWheel).
  for (int i = 0; i < RUN_COUNT; i++) {
    lv_obj_t* dot = lv_obj_create(scr);
    lv_obj_set_size(dot, 5, 5);
    lv_obj_set_pos(dot, 0, 122);
    lv_obj_set_style_radius(dot, 3, 0);
    lv_obj_set_style_border_width(dot, 0, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    wheelDots[i] = dot;
  }

  // B2: "PICK A RUN · tap, then turn upright"
  lv_obj_t* hint = lv_obj_create(scr);
  lv_obj_set_size(hint, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_style_bg_opa(hint, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(hint, 0, 0);
  lv_obj_set_style_pad_all(hint, 0, 0);
  lv_obj_set_style_pad_column(hint, 6, 0);
  lv_obj_set_flex_flow(hint, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(hint, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_clear_flag(hint, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  label(hint, "PICK A RUN", &lv_font_montserrat_12, C_LEMON, 1);
  lv_obj_t* sep = lv_obj_create(hint);
  lv_obj_set_size(sep, 3, 3);
  lv_obj_set_style_radius(sep, 2, 0);
  lv_obj_set_style_border_width(sep, 0, 0);
  lv_obj_set_style_bg_color(sep, lv_color_hex(C_MUTED), 0);
  label(hint, "tap, then turn upright", &lv_font_montserrat_12, C_MUTED);
  lv_obj_align(hint, LV_ALIGN_TOP_MID, 0, 136);

  showScreen(scr, Screen::Picker);
  pickBox = box;
  refreshWheel(false);
}

static void oneShot(lv_timer_cb_t cb, uint32_t ms) {
  seqTimer = lv_timer_create(cb, ms, nullptr);
  lv_timer_set_repeat_count(seqTimer, 1);
}

// Official format: hundredths, rounded UP to the next 1/100 s (World Athletics
// fully-automatic timing rule), minutes only past 60 s. e.g. 6.4312 s -> 06.44.
static void formatTime(char* buf, size_t n, uint32_t us) {
  uint32_t cs = (us + 9999) / 10000;
  uint32_t sec = cs / 100, hund = cs % 100;
  if (sec >= 60) snprintf(buf, n, "%u:%02u.%02u", (unsigned)(sec / 60), (unsigned)(sec % 60), (unsigned)hund);
  else snprintf(buf, n, "%02u.%02u", (unsigned)sec, (unsigned)hund);
}

static void showMarks();

// ---- D: Clock ----
static void refreshClock() {
  if (!timeLabel) return;
  const Run& r = RUNS[picked];
  char buf[16];
  uint32_t shown = clockState == ClockState::Running ? micros() - clockStartUs
                 : clockState == ClockState::Stopped ? clockResultUs : 0;
  formatTime(buf, sizeof(buf), shown);
  lv_label_set_text(timeLabel, buf);
  lv_obj_set_style_text_color(timeLabel, lv_color_hex(clockState == ClockState::Stopped ? C_LEMON : C_TEXT), 0);

  bool waiting = clockState == ClockState::WaitingFirstGate;
  lv_label_set_text(subLabel, waiting ? "RUN IN" : "SECONDS");
  lv_obj_set_style_text_color(subLabel, lv_color_hex(waiting ? C_LEMON : C_MUTED), 0);

  const char* hint =
      clockState == ClockState::Stopped ? "Tap to run again\nTurn sideways: new run"
      : waiting                          ? "Tap at the first gate"
      : r.start == ClockStart::AtFirstGate ? "Tap at the second gate"
                                         : "Tap at the finish";
  lv_label_set_text(hintLabel, hint);
}

static void clockTickCb(lv_timer_t*) {
  if (clockState == ClockState::Running) refreshClock();
}

// A gate crossing at time `atUs`. For now a screen tap stands in for the
// magnet gates; the waist unit's gate detection will call this same path.
void uiGateCrossed(uint32_t atUs) {
  if (screen != Screen::Clock || clockState == ClockState::Stopped) return;
  const Run& r = RUNS[picked];
  if (gatesCrossed < MAX_GATES) gateUs[gatesCrossed] = atUs;
  gatesCrossed++;

  if (clockState == ClockState::WaitingFirstGate) {  // fly: gate 1 starts the clock
    clockStartUs = atUs;
    clockState = ClockState::Running;
  } else if (gatesCrossed >= r.gateCount) {          // last gate: finish
    clockResultUs = atUs - clockStartUs;
    clockState = ClockState::Stopped;
    Serial.printf("Run %s %s: %.4f s\n", r.dist, r.shortType, clockResultUs / 1e6);
    // Splits (gates before the finish), relative to the clock start.
    for (uint8_t i = 0; i + 1 < gatesCrossed && i < MAX_GATES; i++) {
      if (r.start == ClockStart::AtFirstGate && i == 0) continue;
      Serial.printf("  split %.3f m: %.4f s\n", r.gateM[i], (gateUs[i] - clockStartUs) / 1e6);
    }
  }
  refreshClock();
}

static void clockTapped(lv_event_t*) {
  if (clockState == ClockState::Stopped) showMarks();  // run it again
  else uiGateCrossed(micros());
}

static void showClock() {
  displaySetRotation(0);
  lv_obj_t* scr = newScreen();
  runPill(scr);
  lv_obj_t* t = centered(scr, "00.00", &lv_font_montserrat_48, C_TEXT, 116);
  lv_obj_t* sub = centered(scr, "SECONDS", &lv_font_montserrat_12, C_MUTED, 172, 2);
  lv_obj_t* hint = centered(scr, "", &lv_font_montserrat_12, C_MUTED, 262, 0, 3);
  lv_obj_add_event_cb(scr, clockTapped, LV_EVENT_PRESSED, nullptr);  // finger down = the moment
  showScreen(scr, Screen::Clock);
  timeLabel = t;
  subLabel = sub;
  hintLabel = hint;
  clockTick = lv_timer_create(clockTickCb, 30, nullptr);
  refreshClock();
}

// ---- F: GO ----
static void goFlashDone(lv_timer_t*) { seqTimer = nullptr; showClock(); }

static void showGo() {
  // The beep and the clock's zero are taken in the same instant.
  buzzerBeep(GO_TONE_HZ, GO_TONE_MS);
  uint32_t goUs = micros();
  gatesCrossed = 0;
  if (RUNS[picked].start == ClockStart::AtGo) {
    clockStartUs = goUs;
    clockState = ClockState::Running;
  } else {
    clockState = ClockState::WaitingFirstGate;
  }
  displaySetRotation(0);
  lv_obj_t* scr = newScreen();
  lv_obj_set_style_bg_color(scr, lv_color_hex(C_LEMON), 0);
  centered(scr, "GO", &lv_font_montserrat_48, C_BG, 136);
  showScreen(scr, Screen::Go);
  oneShot(goFlashDone, GO_FLASH_MS);
}

static void setDone(lv_timer_t*) { seqTimer = nullptr; showGo(); }

// ---- E: SET ----
static void showSet() {
  buzzerBeep(SET_TONE_HZ, SET_TONE_MS);
  displaySetRotation(0);
  lv_obj_t* scr = newScreen();
  runPill(scr);
  centered(scr, "SET", &lv_font_montserrat_48, C_LEMON, 116);
  centered(scr, "Hold still.", &lv_font_montserrat_14, C_TEXT, 180);
  centered(scr, "Turn sideways\nto cancel", &lv_font_montserrat_12, C_MUTED, 272, 0, 3);
  showScreen(scr, Screen::Set);
  oneShot(setDone, GO_MIN_MS + random(0, GO_RANDOM_MS + 1));
}

static void marksDone(lv_timer_t*) { seqTimer = nullptr; showSet(); }

// ---- C: On your marks ----
static void showMarks() {
  displaySetRotation(0);
  lv_obj_t* scr = newScreen();
  runPill(scr);
  centered(scr, "ON YOUR\nMARKS", &lv_font_montserrat_26, C_LEMON, 108, 1, 2);
  centered(scr, "Walk to your blocks\nand get set up.", &lv_font_montserrat_14, C_TEXT, 186, 0, 4);
  changeRunHint(scr);
  showScreen(scr, Screen::Marks);
  // SET lands 3.0-5.0 s after this screen appears (random() uses the S3's hardware RNG).
  oneShot(marksDone, SET_MIN_MS + random(0, SET_RANDOM_MS + 1));
}

// ---- Flow ----
void uiBegin() {
  lv_timer_create(updateClock, 1000, nullptr);
  showHome();
}

void uiOnOrientation(Orient o) {
  if (o == Orient::Portrait) {
    if (screen != Screen::Picker) return;  // already upright
    if (picked >= 0) showMarks();
    else showHome();
  } else {
    showPicker(o == Orient::LandscapeLeft ? 3 : 1);
  }
}
