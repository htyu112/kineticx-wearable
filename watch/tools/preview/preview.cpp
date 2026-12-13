// Renders the real watch screens (src/ui.cpp + LVGL) to image files on a Mac,
// so the firmware's own drawing can be checked before the board arrives.
// Build + run: ./build.sh <output folder>
#include <lvgl.h>
#include <cstdio>
#include <string>

#include "buzzer.h"
#include "display.h"
#include "ui.h"

extern "C" uint32_t g_now;
uint32_t g_now = 0;
static std::string outDir = ".";

bool getLocalTime(struct tm* t, uint32_t) {
  memset(t, 0, sizeof(*t));
  t->tm_hour = 10; t->tm_min = 42; t->tm_mday = 9; t->tm_mon = 11; t->tm_year = 126; t->tm_wday = 3;
  return true;
}

static lv_disp_drv_t drv;
static lv_disp_draw_buf_t dbuf;
static lv_color_t buf[320 * 320];
static uint16_t fb[320 * 320];
static int W = 170, H = 320;

static void flush(lv_disp_drv_t* d, const lv_area_t* a, lv_color_t* p) {
  for (int y = a->y1; y <= a->y2; y++)
    for (int x = a->x1; x <= a->x2; x++) fb[y * W + x] = (p++)->full;
  lv_disp_flush_ready(d);
}

void displaySetRotation(uint8_t r) {
  W = (r == 0) ? 170 : 320;
  H = (r == 0) ? 320 : 170;
  drv.hor_res = W;
  drv.ver_res = H;
  lv_disp_drv_update(lv_disp_get_default(), &drv);
}
bool displayTouchFound() { return true; }
void buzzerBegin() {}
void buzzerLoop() {}
void buzzerBeep(uint16_t hz, uint16_t ms) { printf("  [beep %u Hz, %u ms at t=%u ms]\n", hz, ms, g_now); }

static int tx = 0, ty = 0;
static bool pressed = false;
static void readTouch(lv_indev_drv_t*, lv_indev_data_t* d) {
  d->point.x = tx; d->point.y = ty;
  d->state = pressed ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL;
}

static void run(int ms) { for (int t = 0; t < ms; t += 5) { g_now += 5; lv_timer_handler(); } }
static void tap(int x, int y) { tx = x; ty = y; pressed = true; run(60); pressed = false; run(60); }

// 24-bit BMP at 3x, nearest-neighbour, so every real pixel stays visible.
static void save(const char* name) {
  lv_refr_now(NULL);
  const int S = 3, w = W * S, h = H * S, row = (w * 3 + 3) & ~3;
  std::string path = outDir + "/" + name;
  FILE* f = fopen(path.c_str(), "wb");
  uint32_t fileSize = 54 + row * h;
  uint8_t hdr[54] = {'B', 'M'};
  memcpy(hdr + 2, &fileSize, 4); hdr[10] = 54; hdr[14] = 40;
  memcpy(hdr + 18, &w, 4); memcpy(hdr + 22, &h, 4); hdr[26] = 1; hdr[28] = 24;
  fwrite(hdr, 1, 54, f);
  std::string line(row, '\0');
  for (int y = h - 1; y >= 0; y--) {
    for (int x = 0; x < w; x++) {
      uint16_t c = fb[(y / S) * W + (x / S)];
      uint8_t r = ((c >> 11) & 0x1F) * 255 / 31, g = ((c >> 5) & 0x3F) * 255 / 63, b = (c & 0x1F) * 255 / 31;
      line[x * 3] = b; line[x * 3 + 1] = g; line[x * 3 + 2] = r;
    }
    fwrite(line.data(), 1, row, f);
  }
  fclose(f);
  printf("wrote %s\n", path.c_str());
}

int main(int argc, char** argv) {
  if (argc > 1) outDir = argv[1];
  lv_init();
  lv_disp_draw_buf_init(&dbuf, buf, NULL, 320 * 320);
  lv_disp_drv_init(&drv);
  drv.hor_res = 170; drv.ver_res = 320; drv.flush_cb = flush; drv.draw_buf = &dbuf;
  lv_disp_drv_register(&drv);
  static lv_indev_drv_t id;
  lv_indev_drv_init(&id);
  id.type = LV_INDEV_TYPE_POINTER; id.read_cb = readTouch;
  lv_indev_drv_register(&id);

  uiBegin();                 run(50);   save("A_home.bmp");
  run(950);                             save("A_home_twisted.bmp");   // icon mid-twist
  uiOnOrientation(Orient::LandscapeRight); run(300); save("B_picker.bmp");
  tap(300, 71); run(300);                                          // tap the run peeking on the right
  tap(160, 71); run(100);               save("B_picker_picked.bmp"); // tap the middle run to pick it
  uiOnOrientation(Orient::Portrait); run(100); save("C_marks.bmp");
  run(3000);                            save("E_set.bmp");          // SET at 3.0 s (renders use the minimum delays)
  run(1500);                            save("F_go.bmp");           // GO 1.5 s later
  run(1730);                            save("D_clock_running.bmp");
  tap(85, 160); run(100);               save("D_clock_stopped.bmp"); // tap = finish gate for now
  return 0;
}
