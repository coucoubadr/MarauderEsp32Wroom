#pragma once

#ifndef OledMenu_h
#define OledMenu_h

#include "configs.h"

#ifdef HAS_OLED_SSD1306

#include "OledDisplay.h"
#include "WiFiScan.h"
#include "settings.h"

#ifdef HAS_SD
  #include "SDInterface.h"
#endif

#ifdef HAS_GPS
  #include "GpsInterface.h"
#endif

#ifdef HAS_BATTERY
  #include "BatteryInterface.h"
#endif

// Forward declarations
extern WiFiScan wifi_scan_obj;
extern Settings settings_obj;
extern OledDisplay oled_display_obj;

#ifdef HAS_SD
  extern SDInterface sd_obj;
#endif

#ifdef HAS_GPS
  extern GpsInterface gps_obj;
#endif

#ifdef HAS_BATTERY
  extern BatteryInterface battery_obj;
#endif

// Button definitions for navigation
// These are configured in configs.h for ESP32_WROOM32_OLED_SSD1306
#ifdef HAS_JOYSTICK
  #ifndef JOYSTICK_UP_PIN
    #define JOYSTICK_UP_PIN    -1
  #endif
  #ifndef JOYSTICK_DOWN_PIN
    #define JOYSTICK_DOWN_PIN  -1
  #endif
  #ifndef JOYSTICK_LEFT_PIN
    #define JOYSTICK_LEFT_PIN  -1
  #endif
  #ifndef JOYSTICK_RIGHT_PIN
    #define JOYSTICK_RIGHT_PIN -1
  #endif
  #ifndef JOYSTICK_SEL_PIN
    #define JOYSTICK_SEL_PIN   0  // Default to BOOT button
  #endif
  #ifndef JOYSTICK_ACTIVE_LOW
    #define JOYSTICK_ACTIVE_LOW true
  #endif
#else
  // Fallback to single button mode
  #define JOYSTICK_UP_PIN    -1
  #define JOYSTICK_DOWN_PIN  -1
  #define JOYSTICK_LEFT_PIN  -1
  #define JOYSTICK_RIGHT_PIN -1
  #define JOYSTICK_SEL_PIN   0  // BOOT button
  #define JOYSTICK_ACTIVE_LOW true
#endif

class OledMenuSystem {
private:
  // Menu structures
  OledMenu mainMenu;
  OledMenu wifiMenu;
  OledMenu wifiSnifferMenu;
  OledMenu wifiAttackMenu;
  OledMenu btMenu;
  OledMenu deviceMenu;
  OledMenu infoMenu;

  // State tracking
  bool menuActive;
  bool scanRunning;
  unsigned long lastInputTime;
  unsigned long lastStatusUpdate;
  int currentScanMode;

  // Button state tracking
  bool lastBtnUpState;
  bool lastBtnDownState;
  bool lastBtnSelectState;
  bool lastBtnBackState;
  unsigned long btnSelectPressTime;

  // Internal helpers
  void createMainMenu();
  void createWifiMenu();
  void createWifiSnifferMenu();
  void createWifiAttackMenu();
  void createBtMenu();
  void createDeviceMenu();
  void createInfoMenu();

  void clearMenuItems(OledMenu* menu);
  void addMenuItem(OledMenu* menu, const String& name, std::function<void()> action);

  // Action handlers
  void actionWifiProbeSniff();
  void actionWifiBeaconSniff();
  void actionWifiDeauthSniff();
  void actionWifiRawSniff();
  void actionWifiPwnagotchi();
  void actionWifiBeaconSpam();
  void actionWifiRickRoll();
  void actionWifiRandomSpam();
  void actionWifiDeauthFlood();
  void actionBtScanAll();
  void actionBtScanSkimmers();
  void actionShowInfo();
  void actionReboot();
  void actionStopScan();
  void actionUpdateStatus();

public:
  OledMenuSystem();
  ~OledMenuSystem();

  void init();
  void update(uint32_t currentTime);

  // Navigation (can be called from button handlers or serial)
  void navigateUp();
  void navigateDown();
  void navigateSelect();
  void navigateBack();

  // Direct menu access
  void showMainMenu();
  void showScanStatus();
  void showDeviceInfo();

  // For external status updates
  void refreshStatusBar();

  // Check if menu is active vs showing scan output
  bool isMenuActive() { return menuActive; }
};

extern OledMenuSystem oled_menu_obj;

#endif // HAS_OLED_SSD1306
#endif // OledMenu_h

