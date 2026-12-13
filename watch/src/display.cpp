#include "display.h"

#include <Wire.h>
#include <Arduino_GFX_Library.h>
#include <lvgl.h>
#include <TouchDrvCSTXXX.hpp>

#include "board_pins.h"
#include "config.h"

// Panel wiring exactly as LilyGO's Arduino_GFXDemo example: 8-bit parallel ST7789,
// 170x320, IPS, 35px column offset.
static Arduino_DataBus* bus = new Arduino_ESP32PAR8Q(
    PIN_LCD_DC, PIN_LCD_CS, PIN_LCD_WR, PIN_LCD_RD,
    PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2, PIN_LCD_D3,
    PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7);
static Arduino_GFX* gfx = new Arduino_ST7789(
    bus, PIN_LCD_RES, 0 /* rotation */, true /* IPS */,
    LCD_NATIVE_W, LCD_NATIVE_H, 35, 0, 35, 0);

static TouchDrvCSTXXX touch;
static bool touchOk = false;
static uint8_t currentRotation = 0;

static const uint32_t BUF_PX = 320 * 40;  // partial-render buffer, 2 of them
static lv_disp_draw_buf_t drawBuf;
static lv_disp_drv_t dispDrv;
static lv_indev_drv_t indevDrv;
static lv_disp_t* disp = nullptr;

#if LCD_EXTRA_INIT
// LilyGO's touch_test example: newer T-Display-S3 panels need this ST7789
// sequence after the normal init ("LCD_MODULE_CMD_1").
struct LcdCmd { uint8_t cmd; uint8_t data[14]; uint8_t len; };
static const LcdCmd LCD_ST7789V_INIT[] = {
    {0x11, {0}, 0 | 0x80},
    {0x3A, {0x05}, 1},
    {0xB2, {0x0B, 0x0B, 0x00, 0x33, 0x33}, 5},
    {0xB7, {0x75}, 1},
    {0xBB, {0x28}, 1},
    {0xC0, {0x2C}, 1},
    {0xC2, {0x01}, 1},
    {0xC3, {0x1F}, 1},
    {0xC6, {0x13}, 1},
    {0xD0, {0xA7}, 1},
    {0xD0, {0xA4, 0xA1}, 2},
    {0xD6, {0xA1}, 1},
    {0xE0, {0xF0, 0x05, 0x0A, 0x06, 0x06, 0x03, 0x2B, 0x32, 0x43, 0x36, 0x11, 0x10, 0x2B, 0x32}, 14},
    {0xE1, {0xF0, 0x08, 0x0C, 0x0B, 0x09, 0x24, 0x2B, 0x22, 0x43, 0x38, 0x15, 0x16, 0x2F, 0x37}, 14},
};

static void sendExtraInit() {
  for (const LcdCmd& c : LCD_ST7789V_INIT) {
    bus->beginWrite();
    bus->writeCommand(c.cmd);
    for (uint8_t j = 0; j < (c.len & 0x7F); j++) bus->write(c.data[j]);
    bus->endWrite();
    if (c.len & 0x80) delay(120);
  }
}
#endif

static void flushCb(lv_disp_drv_t* drv, const lv_area_t* area, lv_color_t* px) {
  uint32_t w = area->x2 - area->x1 + 1;
  uint32_t h = area->y2 - area->y1 + 1;
  gfx->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t*)&px->full, w, h);
  lv_disp_flush_ready(drv);
}

// The touch chip reports points in the panel's native portrait frame.
// Map them into whatever rotation the screen is drawn in right now.
// NOTE: unverified until real hardware; flip TOUCH_DEBUG on to check.
static void touchReadCb(lv_indev_drv_t*, lv_indev_data_t* data) {
  int16_t x[1], y[1];
  if (!touchOk || touch.getPoint(x, y, 1) == 0) {
    data->state = LV_INDEV_STATE_REL;
    return;
  }
  int16_t lx = x[0], ly = y[0];
  if (currentRotation == 1) {
    lx = y[0];
    ly = (LCD_NATIVE_W - 1) - x[0];
  } else if (currentRotation == 3) {
    lx = (LCD_NATIVE_H - 1) - y[0];
    ly = x[0];
  }
#if TOUCH_DEBUG
  Serial.printf("touch raw=(%d,%d) rot=%u -> (%d,%d)\n", x[0], y[0], currentRotation, lx, ly);
#endif
  data->point.x = lx;
  data->point.y = ly;
  data->state = LV_INDEV_STATE_PR;
}

static void touchBegin() {
  // Reset the touch chip the way LilyGO's example does.
  pinMode(PIN_TOUCH_RES, OUTPUT);
  digitalWrite(PIN_TOUCH_RES, LOW);
  delay(50);
  digitalWrite(PIN_TOUCH_RES, HIGH);
  delay(50);

  // Early boards use a CST328 (0x1A), newer ones a CST816 (0x15). Ask the bus.
  uint8_t addr = 0;
  for (uint8_t candidate : {(uint8_t)CST816_SLAVE_ADDRESS, (uint8_t)CST328_SLAVE_ADDRESS}) {
    Wire.beginTransmission(candidate);
    if (Wire.endTransmission() == 0) { addr = candidate; break; }
  }
  if (addr == 0) {
    Serial.println("Touch chip not found on I2C");
    return;
  }
  touch.setPins(PIN_TOUCH_RES, PIN_TOUCH_INT);
  touchOk = touch.begin(Wire, addr, PIN_IIC_SDA, PIN_IIC_SCL);
  Serial.printf("Touch at 0x%02X: %s (%s)\n", addr, touchOk ? "ok" : "init failed",
                touchOk ? touch.getModelName() : "-");
}

void displayBegin() {
  gfx->begin();
#if LCD_EXTRA_INIT
  sendExtraInit();
#endif
  gfx->setRotation(0);
  gfx->fillScreen(0x0000);
  pinMode(PIN_LCD_BL, OUTPUT);
  digitalWrite(PIN_LCD_BL, HIGH);

  lv_init();
  lv_color_t* buf1 = (lv_color_t*)heap_caps_malloc(BUF_PX * sizeof(lv_color_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  lv_color_t* buf2 = (lv_color_t*)heap_caps_malloc(BUF_PX * sizeof(lv_color_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  lv_disp_draw_buf_init(&drawBuf, buf1, buf2, BUF_PX);

  lv_disp_drv_init(&dispDrv);
  dispDrv.hor_res = LCD_NATIVE_W;
  dispDrv.ver_res = LCD_NATIVE_H;
  dispDrv.flush_cb = flushCb;
  dispDrv.draw_buf = &drawBuf;
  disp = lv_disp_drv_register(&dispDrv);

  touchBegin();
  lv_indev_drv_init(&indevDrv);
  indevDrv.type = LV_INDEV_TYPE_POINTER;
  indevDrv.read_cb = touchReadCb;
  lv_indev_drv_register(&indevDrv);
}

void displaySetRotation(uint8_t rotation) {
  if (rotation == currentRotation) return;
  currentRotation = rotation;
  gfx->setRotation(rotation);
  dispDrv.hor_res = gfx->width();
  dispDrv.ver_res = gfx->height();
  lv_disp_drv_update(disp, &dispDrv);
}

bool displayTouchFound() { return touchOk; }
