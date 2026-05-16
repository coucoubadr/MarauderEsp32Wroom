#pragma once

#ifndef OledDisplay_h
#define OledDisplay_h

#include "configs.h"

#ifdef HAS_OLED_SSD1306

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <LinkedList.h>

// Menu colors mapping (monochrome: WHITE or inverse)
#define OLED_WHITE SSD1306_WHITE
#define OLED_BLACK SSD1306_BLACK
#define OLED_INVERSE SSD1306_INVERSE

// UI Layout constants for 128x64
#define OLED_HEADER_HEIGHT    10
#define OLED_FOOTER_HEIGHT    10
#define OLED_MENU_AREA_HEIGHT (OLED_HEIGHT - OLED_HEADER_HEIGHT - OLED_FOOTER_HEIGHT)
#define OLED_LINE_HEIGHT      10
#define OLED_VISIBLE_ITEMS    (OLED_MENU_AREA_HEIGHT / OLED_LINE_HEIGHT)
#define OLED_CHAR_WIDTH       6

// Forward declarations
struct OledMenuItem;
struct OledMenu;

struct OledMenuItem {
  String name;
  uint8_t icon;  // Icon index (optional, for future)
  std::function<void()> action;
};

struct OledMenu {
  String title;
  LinkedList<OledMenuItem>* items;
  OledMenu* parent;
  int selected;
  int scrollOffset;
};

class OledDisplay {
private:
  Adafruit_SSD1306* display;
  bool initialized;

  // Status indicators
  bool wifiActive;
  bool btActive;
  bool sdPresent;
  bool gpsActive;
  int batteryPercent;

  // Current menu state
  OledMenu* currentMenu;
  OledMenu* mainMenu;

  // Animation/scroll state
  unsigned long lastUpdate;
  int marqueeOffset;

  void drawHeader();
  void drawFooter(const String& hint);
  void drawMenuItem(int index, int y, bool selected);
  void drawProgressBar(int x, int y, int w, int h, int percent);
  void drawIcon(int x, int y, uint8_t iconId);

public:
  OledDisplay();
  ~OledDisplay();

  bool init();
  void clear();
  void update();

  // Status setters
  void setWifiStatus(bool active);
  void setBtStatus(bool active);
  void setSdStatus(bool present);
  void setGpsStatus(bool active);
  void setBatteryLevel(int percent);

  // Menu management
  void setMenu(OledMenu* menu);
  OledMenu* getCurrentMenu();
  void selectNext();
  void selectPrev();
  void selectItem();
  void goBack();

  // Display functions
  void showSplash(const String& title, const String& version);
  void showMessage(const String& line1, const String& line2 = "", const String& line3 = "");
  void showProgress(const String& title, int percent);
  void showList(const String& title, LinkedList<String>* items, int selected);
  void showInfo(const String& title, LinkedList<String>* lines);
  void showGraph(const String& title, int* values, int count, int maxVal);

  // Direct text output (for CLI output display)
  void printLine(const String& text);
  void scrollUp();

  // Screen buffer for scrolling text
  LinkedList<String>* screenBuffer;
  int bufferScrollPos;

  // Access to raw display for advanced use
  Adafruit_SSD1306* getDisplay() { return display; }
};

extern OledDisplay oled_display_obj;

#endif // HAS_OLED_SSD1306
#endif // OledDisplay_h

