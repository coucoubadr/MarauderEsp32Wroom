#include "OledMenu.h"
#include "lang_var.h"

#ifdef HAS_OLED_SSD1306

OledMenuSystem oled_menu_obj;

OledMenuSystem::OledMenuSystem() {
  menuActive = true;
  scanRunning = false;
  lastInputTime = 0;
  lastStatusUpdate = 0;
  currentScanMode = WIFI_SCAN_OFF;
  lastBtnUpState = HIGH;
  lastBtnDownState = HIGH;
  lastBtnSelectState = HIGH;
  lastBtnBackState = HIGH;
  btnSelectPressTime = 0;
}

OledMenuSystem::~OledMenuSystem() {
  clearMenuItems(&mainMenu);
  clearMenuItems(&wifiMenu);
  clearMenuItems(&wifiSnifferMenu);
  clearMenuItems(&wifiAttackMenu);
  clearMenuItems(&btMenu);
  clearMenuItems(&deviceMenu);
  clearMenuItems(&infoMenu);
}

void OledMenuSystem::clearMenuItems(OledMenu* menu) {
  if (menu && menu->items) {
    menu->items->clear();
    delete menu->items;
    menu->items = nullptr;
  }
}

void OledMenuSystem::addMenuItem(OledMenu* menu, const String& name, std::function<void()> action) {
  if (!menu) return;
  if (!menu->items) {
    menu->items = new LinkedList<OledMenuItem>();
  }

  OledMenuItem item;
  item.name = name;
  item.icon = 0;
  item.action = action;
  menu->items->add(item);
}

void OledMenuSystem::createMainMenu() {
  mainMenu.title = "ESP32 Marauder";
  mainMenu.parent = nullptr;
  mainMenu.selected = 0;
  mainMenu.scrollOffset = 0;
  mainMenu.items = new LinkedList<OledMenuItem>();

  addMenuItem(&mainMenu, "WiFi", [this]() {
    oled_display_obj.setMenu(&wifiMenu);
  });

  #ifdef HAS_BT
  addMenuItem(&mainMenu, "Bluetooth", [this]() {
    oled_display_obj.setMenu(&btMenu);
  });
  #endif

  addMenuItem(&mainMenu, "Device", [this]() {
    oled_display_obj.setMenu(&deviceMenu);
  });

  addMenuItem(&mainMenu, "Info", [this]() {
    showDeviceInfo();
  });

  addMenuItem(&mainMenu, "Reboot", [this]() {
    actionReboot();
  });
}

void OledMenuSystem::createWifiMenu() {
  wifiMenu.title = "WiFi";
  wifiMenu.parent = &mainMenu;
  wifiMenu.selected = 0;
  wifiMenu.scrollOffset = 0;
  wifiMenu.items = new LinkedList<OledMenuItem>();

  addMenuItem(&wifiMenu, "Sniffers", [this]() {
    oled_display_obj.setMenu(&wifiSnifferMenu);
  });

  addMenuItem(&wifiMenu, "Attacks", [this]() {
    oled_display_obj.setMenu(&wifiAttackMenu);
  });

  addMenuItem(&wifiMenu, "Scan APs", [this]() {
    menuActive = false;
    oled_display_obj.showMessage("Scanning APs...", "Please wait", "");
    wifi_scan_obj.StartScan(WIFI_SCAN_TARGET_AP, 0);
    currentScanMode = WIFI_SCAN_TARGET_AP;
    scanRunning = true;
  });

  addMenuItem(&wifiMenu, "Scan Stations", [this]() {
    menuActive = false;
    oled_display_obj.showMessage("Scanning STAs...", "Please wait", "");
    wifi_scan_obj.StartScan(WIFI_SCAN_AP_STA, 0);
    currentScanMode = WIFI_SCAN_AP_STA;
    scanRunning = true;
  });

  addMenuItem(&wifiMenu, "<- Back", [this]() {
    oled_display_obj.setMenu(&mainMenu);
  });
}

void OledMenuSystem::createWifiSnifferMenu() {
  wifiSnifferMenu.title = "WiFi Sniffers";
  wifiSnifferMenu.parent = &wifiMenu;
  wifiSnifferMenu.selected = 0;
  wifiSnifferMenu.scrollOffset = 0;
  wifiSnifferMenu.items = new LinkedList<OledMenuItem>();

  addMenuItem(&wifiSnifferMenu, "Probe Sniff", [this]() { actionWifiProbeSniff(); });
  addMenuItem(&wifiSnifferMenu, "Beacon Sniff", [this]() { actionWifiBeaconSniff(); });
  addMenuItem(&wifiSnifferMenu, "Deauth Sniff", [this]() { actionWifiDeauthSniff(); });
  addMenuItem(&wifiSnifferMenu, "Raw Capture", [this]() { actionWifiRawSniff(); });
  addMenuItem(&wifiSnifferMenu, "Pwnagotchi", [this]() { actionWifiPwnagotchi(); });
  addMenuItem(&wifiSnifferMenu, "EAPOL/PMKID", [this]() {
    menuActive = false;
    oled_display_obj.showMessage("EAPOL Sniffing...", "PMKID capture", "BTN=Stop");
    wifi_scan_obj.StartScan(WIFI_SCAN_EAPOL, 0);
    currentScanMode = WIFI_SCAN_EAPOL;
    scanRunning = true;
  });
  addMenuItem(&wifiSnifferMenu, "<- Back", [this]() {
    oled_display_obj.setMenu(&wifiMenu);
  });
}

void OledMenuSystem::createWifiAttackMenu() {
  wifiAttackMenu.title = "WiFi Attacks";
  wifiAttackMenu.parent = &wifiMenu;
  wifiAttackMenu.selected = 0;
  wifiAttackMenu.scrollOffset = 0;
  wifiAttackMenu.items = new LinkedList<OledMenuItem>();

  addMenuItem(&wifiAttackMenu, "Beacon Spam", [this]() { actionWifiBeaconSpam(); });
  addMenuItem(&wifiAttackMenu, "Rick Roll", [this]() { actionWifiRickRoll(); });
  addMenuItem(&wifiAttackMenu, "Random Spam", [this]() { actionWifiRandomSpam(); });
  addMenuItem(&wifiAttackMenu, "Deauth Flood", [this]() { actionWifiDeauthFlood(); });
  addMenuItem(&wifiAttackMenu, "<- Back", [this]() {
    oled_display_obj.setMenu(&wifiMenu);
  });
}

void OledMenuSystem::createBtMenu() {
  btMenu.title = "Bluetooth";
  btMenu.parent = &mainMenu;
  btMenu.selected = 0;
  btMenu.scrollOffset = 0;
  btMenu.items = new LinkedList<OledMenuItem>();

  #ifdef HAS_BT
  addMenuItem(&btMenu, "BT Scan All", [this]() { actionBtScanAll(); });
  addMenuItem(&btMenu, "Skimmer Scan", [this]() { actionBtScanSkimmers(); });
  addMenuItem(&btMenu, "BLE Spam", [this]() {
    menuActive = false;
    oled_display_obj.showMessage("BLE Spam Active", "Advertising...", "BTN=Stop");
    wifi_scan_obj.StartScan(BT_ATTACK_SOUR_APPLE, 0);
    currentScanMode = BT_ATTACK_SOUR_APPLE;
    scanRunning = true;
  });
  #endif

  addMenuItem(&btMenu, "<- Back", [this]() {
    oled_display_obj.setMenu(&mainMenu);
  });
}

void OledMenuSystem::createDeviceMenu() {
  deviceMenu.title = "Device";
  deviceMenu.parent = &mainMenu;
  deviceMenu.selected = 0;
  deviceMenu.scrollOffset = 0;
  deviceMenu.items = new LinkedList<OledMenuItem>();

  addMenuItem(&deviceMenu, "Device Info", [this]() { showDeviceInfo(); });

  #ifdef HAS_SD
  addMenuItem(&deviceMenu, "SD Info", [this]() {
    LinkedList<String>* lines = new LinkedList<String>();
    if (sd_obj.supported) {
      lines->add("SD: Present");
      lines->add("Size: " + String(SD.totalBytes() / (1024*1024)) + " MB");
      lines->add("Used: " + String(SD.usedBytes() / (1024*1024)) + " MB");
    } else {
      lines->add("SD: Not found");
    }
    oled_display_obj.showInfo("SD Card", lines);
    delete lines;
    menuActive = false;
  });
  #endif

  #ifdef HAS_GPS
  addMenuItem(&deviceMenu, "GPS Status", [this]() {
    LinkedList<String>* lines = new LinkedList<String>();
    if (gps_obj.getGpsModuleStatus()) {
      lines->add("GPS: Active");
      lines->add("Sats: " + String(gps_obj.getNumSats()));
      lines->add("Lat: " + String(gps_obj.getLat(), 6));
      lines->add("Lon: " + String(gps_obj.getLon(), 6));
    } else {
      lines->add("GPS: No fix");
    }
    oled_display_obj.showInfo("GPS Status", lines);
    delete lines;
    menuActive = false;
  });
  #endif

  addMenuItem(&deviceMenu, "Reboot", [this]() { actionReboot(); });

  addMenuItem(&deviceMenu, "<- Back", [this]() {
    oled_display_obj.setMenu(&mainMenu);
  });
}

void OledMenuSystem::createInfoMenu() {
  infoMenu.title = "Info";
  infoMenu.parent = &mainMenu;
  infoMenu.selected = 0;
  infoMenu.scrollOffset = 0;
  infoMenu.items = new LinkedList<OledMenuItem>();
}

void OledMenuSystem::init() {
  // Initialize display
  if (!oled_display_obj.init()) {
    Serial.println(F("OLED Menu: Display init failed"));
    return;
  }

  // Show splash screen
  oled_display_obj.showSplash("ESP32 Marauder", MARAUDER_VERSION);
  delay(2000);

  // Create all menus
  createMainMenu();
  createWifiMenu();
  createWifiSnifferMenu();
  createWifiAttackMenu();
  createBtMenu();
  createDeviceMenu();
  createInfoMenu();

  // Set initial menu
  oled_display_obj.setMenu(&mainMenu);

  // Setup joystick/button pins
  #ifdef HAS_JOYSTICK
    Serial.println(F("Initializing joystick..."));
    if (JOYSTICK_UP_PIN >= 0) {
      pinMode(JOYSTICK_UP_PIN, JOYSTICK_ACTIVE_LOW ? INPUT_PULLUP : INPUT_PULLDOWN);
      Serial.println("  UP pin: " + String(JOYSTICK_UP_PIN));
    }
    if (JOYSTICK_DOWN_PIN >= 0) {
      pinMode(JOYSTICK_DOWN_PIN, JOYSTICK_ACTIVE_LOW ? INPUT_PULLUP : INPUT_PULLDOWN);
      Serial.println("  DOWN pin: " + String(JOYSTICK_DOWN_PIN));
    }
    if (JOYSTICK_LEFT_PIN >= 0) {
      pinMode(JOYSTICK_LEFT_PIN, JOYSTICK_ACTIVE_LOW ? INPUT_PULLUP : INPUT_PULLDOWN);
      Serial.println("  LEFT pin: " + String(JOYSTICK_LEFT_PIN));
    }
    if (JOYSTICK_RIGHT_PIN >= 0) {
      pinMode(JOYSTICK_RIGHT_PIN, JOYSTICK_ACTIVE_LOW ? INPUT_PULLUP : INPUT_PULLDOWN);
      Serial.println("  RIGHT pin: " + String(JOYSTICK_RIGHT_PIN));
    }
    if (JOYSTICK_SEL_PIN >= 0) {
      pinMode(JOYSTICK_SEL_PIN, JOYSTICK_ACTIVE_LOW ? INPUT_PULLUP : INPUT_PULLDOWN);
      Serial.println("  SELECT pin: " + String(JOYSTICK_SEL_PIN));
    }
  #else
    // Fallback: just BOOT button
    if (JOYSTICK_SEL_PIN >= 0) {
      pinMode(JOYSTICK_SEL_PIN, INPUT_PULLUP);
    }
  #endif

  menuActive = true;
  showMainMenu();

  Serial.println(F("OLED Menu system initialized"));
  Serial.println(F("Joystick: UP/DOWN/LEFT/RIGHT + CENTER"));
  Serial.println(F("Serial: u=up, d=down, l=back, r=select, s=select, b=back"));
}

void OledMenuSystem::update(uint32_t currentTime) {
  // Update status bar periodically
  if (currentTime - lastStatusUpdate > 2000) {
    lastStatusUpdate = currentTime;
    refreshStatusBar();
  }

  // Determine active state based on pull configuration
  bool activeState = JOYSTICK_ACTIVE_LOW ? LOW : HIGH;
  bool inactiveState = JOYSTICK_ACTIVE_LOW ? HIGH : LOW;

  // Handle joystick inputs
  bool btnSelectPressed = false;
  bool btnSelectHeld = false;
  bool btnRightPressed = false;
  bool btnLeftPressed = false;

  // Check SELECT/CENTER button
  if (JOYSTICK_SEL_PIN >= 0) {
    bool currentState = digitalRead(JOYSTICK_SEL_PIN);

    if (currentState == activeState && lastBtnSelectState == inactiveState) {
      // Button just pressed
      btnSelectPressTime = currentTime;
    }
    else if (currentState == activeState && lastBtnSelectState == activeState) {
      // Button held
      if (currentTime - btnSelectPressTime > 1500) {
        btnSelectHeld = true;
      }
    }
    else if (currentState == inactiveState && lastBtnSelectState == activeState) {
      // Button just released
      if (currentTime - btnSelectPressTime < 1500) {
        btnSelectPressed = true;
      }
    }

    lastBtnSelectState = currentState;
  }

  // Handle UP
  if (JOYSTICK_UP_PIN >= 0) {
    bool currentState = digitalRead(JOYSTICK_UP_PIN);
    if (currentState == activeState && lastBtnUpState == inactiveState) {
      navigateUp();
    }
    lastBtnUpState = currentState;
  }

  // Handle DOWN
  if (JOYSTICK_DOWN_PIN >= 0) {
    bool currentState = digitalRead(JOYSTICK_DOWN_PIN);
    if (currentState == activeState && lastBtnDownState == inactiveState) {
      navigateDown();
    }
    lastBtnDownState = currentState;
  }

  // Handle LEFT (back)
  if (JOYSTICK_LEFT_PIN >= 0) {
    static bool lastLeftState = inactiveState;
    bool currentState = digitalRead(JOYSTICK_LEFT_PIN);
    if (currentState == activeState && lastLeftState == inactiveState) {
      btnLeftPressed = true;
    }
    lastLeftState = currentState;
  }

  // Handle RIGHT (select/enter submenu)
  if (JOYSTICK_RIGHT_PIN >= 0) {
    static bool lastRightState = inactiveState;
    bool currentState = digitalRead(JOYSTICK_RIGHT_PIN);
    if (currentState == activeState && lastRightState == inactiveState) {
      btnRightPressed = true;
    }
    lastRightState = currentState;
  }

  // Process joystick actions
  if (btnSelectHeld) {
    // Long press CENTER = stop scan
    if (scanRunning) {
      actionStopScan();
    } else {
      navigateBack();
    }
    btnSelectPressTime = currentTime; // Prevent repeat
  }
  else if (btnSelectPressed || btnRightPressed) {
    // CENTER or RIGHT = select
    if (menuActive) {
      navigateSelect();
    } else if (scanRunning) {
      showScanStatus();
    } else {
      showMainMenu();
    }
  }
  else if (btnLeftPressed) {
    // LEFT = back
    if (scanRunning) {
      actionStopScan();
    } else {
      navigateBack();
    }
  }

  // Serial navigation fallback (always available)
  if (Serial.available()) {
    char c = Serial.read();
    switch (c) {
      case 'u': case 'U': navigateUp(); break;
      case 'd': case 'D': navigateDown(); break;
      case 'l': case 'L': case 'b': case 'B': case 27: navigateBack(); break; // LEFT or ESC = back
      case 'r': case 'R': case 's': case 'S': case '\r': case '\n': navigateSelect(); break; // RIGHT or ENTER = select
      case 'x': case 'X': actionStopScan(); break;
      case 'm': case 'M': showMainMenu(); break;
    }
  }

  // Redraw menu if active
  if (menuActive && oled_display_obj.getCurrentMenu()) {
    oled_display_obj.clear();
    oled_display_obj.setMenu(oled_display_obj.getCurrentMenu()); // Refresh display

    OledMenu* menu = oled_display_obj.getCurrentMenu();

    // Draw title
    oled_display_obj.getDisplay()->setTextSize(1);
    oled_display_obj.getDisplay()->setTextColor(OLED_WHITE);
    oled_display_obj.getDisplay()->setCursor(2, 1);
    oled_display_obj.getDisplay()->print(menu->title);
    oled_display_obj.getDisplay()->drawFastHLine(0, 10, OLED_WIDTH, OLED_WHITE);

    // Draw menu items
    int y = 12;
    int startIdx = menu->scrollOffset;
    int endIdx = min(startIdx + OLED_VISIBLE_ITEMS, menu->items->size());

    for (int i = startIdx; i < endIdx; i++) {
      bool selected = (i == menu->selected);

      if (selected) {
        oled_display_obj.getDisplay()->fillRect(0, y, OLED_WIDTH, OLED_LINE_HEIGHT, OLED_WHITE);
        oled_display_obj.getDisplay()->setTextColor(OLED_BLACK);
      } else {
        oled_display_obj.getDisplay()->setTextColor(OLED_WHITE);
      }

      oled_display_obj.getDisplay()->setCursor(2, y + 1);

      String name = menu->items->get(i).name;
      int maxChars = OLED_WIDTH / OLED_CHAR_WIDTH - 1;
      if (name.length() > maxChars) {
        name = name.substring(0, maxChars - 2) + "..";
      }
      oled_display_obj.getDisplay()->print(name);

      y += OLED_LINE_HEIGHT;
    }

    // Draw scroll indicators if needed
    if (menu->scrollOffset > 0) {
      oled_display_obj.getDisplay()->setCursor(OLED_WIDTH - 8, 12);
      oled_display_obj.getDisplay()->setTextColor(OLED_WHITE);
      oled_display_obj.getDisplay()->print("^");
    }
    if (endIdx < menu->items->size()) {
      oled_display_obj.getDisplay()->setCursor(OLED_WIDTH - 8, OLED_HEIGHT - 10);
      oled_display_obj.getDisplay()->setTextColor(OLED_WHITE);
      oled_display_obj.getDisplay()->print("v");
    }

    oled_display_obj.update();
  }
}

void OledMenuSystem::navigateUp() {
  if (menuActive) {
    oled_display_obj.selectPrev();
  }
}

void OledMenuSystem::navigateDown() {
  if (menuActive) {
    oled_display_obj.selectNext();
  }
}

void OledMenuSystem::navigateSelect() {
  if (menuActive) {
    oled_display_obj.selectItem();
  }
}

void OledMenuSystem::navigateBack() {
  if (scanRunning) {
    actionStopScan();
  } else if (menuActive) {
    oled_display_obj.goBack();
    if (!oled_display_obj.getCurrentMenu()) {
      oled_display_obj.setMenu(&mainMenu);
    }
  } else {
    showMainMenu();
  }
}

void OledMenuSystem::showMainMenu() {
  menuActive = true;
  oled_display_obj.setMenu(&mainMenu);
}

void OledMenuSystem::showScanStatus() {
  if (!scanRunning) return;

  String status = "Scan Active";
  String mode = "";
  String count = "";

  switch (currentScanMode) {
    case WIFI_SCAN_PROBE:
      mode = "Probe Sniff";
      count = "Probes: " + String(wifi_scan_obj.req_frames);
      break;
    case WIFI_SCAN_AP:
      mode = "Beacon Sniff";
      count = "Beacons: " + String(wifi_scan_obj.beacon_frames);
      break;
    case WIFI_SCAN_DEAUTH:
      mode = "Deauth Sniff";
      count = "Deauths: " + String(wifi_scan_obj.deauth_frames);
      break;
    case WIFI_SCAN_EAPOL:
      mode = "EAPOL Sniff";
      count = "EAPOL: " + String(wifi_scan_obj.eapol_frames);
      break;
    case WIFI_ATTACK_BEACON_SPAM:
      mode = "Beacon Spam";
      count = "Beacons: " + String(wifi_scan_obj.beacon_frames);
      break;
    case WIFI_ATTACK_RICK_ROLL:
      mode = "Rick Roll";
      count = "Beacons: " + String(wifi_scan_obj.beacon_frames);
      break;
    default:
      mode = "Running...";
      break;
  }

  oled_display_obj.showMessage(status, mode, count);
}

void OledMenuSystem::showDeviceInfo() {
  LinkedList<String>* lines = new LinkedList<String>();

  lines->add("HW: " + String(HARDWARE_NAME));
  lines->add("FW: " + String(MARAUDER_VERSION));
  lines->add("Heap: " + String(ESP.getFreeHeap() / 1024) + "KB");
  lines->add("MAC: " + WiFi.macAddress());

  #ifdef HAS_BATTERY
    lines->add("Bat: " + String(battery_obj.battery_level) + "%");
  #endif

  oled_display_obj.showInfo("Device Info", lines);
  delete lines;
  menuActive = false;
}

void OledMenuSystem::refreshStatusBar() {
  #ifdef HAS_SD
    oled_display_obj.setSdStatus(sd_obj.supported);
  #endif

  #ifdef HAS_GPS
    oled_display_obj.setGpsStatus(gps_obj.getGpsModuleStatus());
  #endif

  #ifdef HAS_BATTERY
    oled_display_obj.setBatteryLevel(battery_obj.battery_level);
  #endif

  oled_display_obj.setWifiStatus(wifi_scan_obj.currentScanMode != WIFI_SCAN_OFF);
}

// Action implementations
void OledMenuSystem::actionWifiProbeSniff() {
  menuActive = false;
  oled_display_obj.showMessage("Probe Sniffing...", "Capturing probes", "BTN=Stop");
  wifi_scan_obj.StartScan(WIFI_SCAN_PROBE, 0);
  currentScanMode = WIFI_SCAN_PROBE;
  scanRunning = true;
}

void OledMenuSystem::actionWifiBeaconSniff() {
  menuActive = false;
  oled_display_obj.showMessage("Beacon Sniffing...", "Capturing APs", "BTN=Stop");
  wifi_scan_obj.StartScan(WIFI_SCAN_AP, 0);
  currentScanMode = WIFI_SCAN_AP;
  scanRunning = true;
}

void OledMenuSystem::actionWifiDeauthSniff() {
  menuActive = false;
  oled_display_obj.showMessage("Deauth Sniffing...", "Detecting attacks", "BTN=Stop");
  wifi_scan_obj.StartScan(WIFI_SCAN_DEAUTH, 0);
  currentScanMode = WIFI_SCAN_DEAUTH;
  scanRunning = true;
}

void OledMenuSystem::actionWifiRawSniff() {
  menuActive = false;
  oled_display_obj.showMessage("Raw Capture...", "All packets", "BTN=Stop");
  wifi_scan_obj.StartScan(WIFI_SCAN_RAW_CAPTURE, 0);
  currentScanMode = WIFI_SCAN_RAW_CAPTURE;
  scanRunning = true;
}

void OledMenuSystem::actionWifiPwnagotchi() {
  menuActive = false;
  oled_display_obj.showMessage("Pwnagotchi Scan...", "Searching...", "BTN=Stop");
  wifi_scan_obj.StartScan(WIFI_SCAN_PWN, 0);
  currentScanMode = WIFI_SCAN_PWN;
  scanRunning = true;
}

void OledMenuSystem::actionWifiBeaconSpam() {
  menuActive = false;
  oled_display_obj.showMessage("Beacon Spam...", "Spamming SSIDs", "BTN=Stop");
  wifi_scan_obj.StartScan(WIFI_ATTACK_BEACON_SPAM, 0);
  currentScanMode = WIFI_ATTACK_BEACON_SPAM;
  scanRunning = true;
}

void OledMenuSystem::actionWifiRickRoll() {
  menuActive = false;
  oled_display_obj.showMessage("Rick Roll...", "Never gonna...", "BTN=Stop");
  wifi_scan_obj.StartScan(WIFI_ATTACK_RICK_ROLL, 0);
  currentScanMode = WIFI_ATTACK_RICK_ROLL;
  scanRunning = true;
}

void OledMenuSystem::actionWifiRandomSpam() {
  menuActive = false;
  oled_display_obj.showMessage("Random Spam...", "Random SSIDs", "BTN=Stop");
  wifi_scan_obj.StartScan(WIFI_ATTACK_BEACON_SPAM, 0);
  currentScanMode = WIFI_ATTACK_BEACON_SPAM;
  scanRunning = true;
}

void OledMenuSystem::actionWifiDeauthFlood() {
  menuActive = false;
  oled_display_obj.showMessage("Deauth Flood...", "Broadcasting", "BTN=Stop");
  wifi_scan_obj.StartScan(WIFI_ATTACK_DEAUTH, 0);
  currentScanMode = WIFI_ATTACK_DEAUTH;
  scanRunning = true;
}

void OledMenuSystem::actionBtScanAll() {
  #ifdef HAS_BT
  menuActive = false;
  oled_display_obj.showMessage("BT Scan...", "All devices", "BTN=Stop");
  wifi_scan_obj.StartScan(BT_SCAN_ALL, 0);
  currentScanMode = BT_SCAN_ALL;
  scanRunning = true;
  #endif
}

void OledMenuSystem::actionBtScanSkimmers() {
  #ifdef HAS_BT
  menuActive = false;
  oled_display_obj.showMessage("Skimmer Scan...", "Detecting...", "BTN=Stop");
  wifi_scan_obj.StartScan(BT_SCAN_SKIMMERS, 0);
  currentScanMode = BT_SCAN_SKIMMERS;
  scanRunning = true;
  #endif
}

void OledMenuSystem::actionShowInfo() {
  showDeviceInfo();
}

void OledMenuSystem::actionReboot() {
  oled_display_obj.showMessage("Rebooting...", "", "");
  delay(1000);
  ESP.restart();
}

void OledMenuSystem::actionStopScan() {
  if (scanRunning) {
    wifi_scan_obj.StopScan(currentScanMode);
    scanRunning = false;
    currentScanMode = WIFI_SCAN_OFF;
    oled_display_obj.showMessage("Scan Stopped", "", "");
    delay(500);
    showMainMenu();
  }
}

void OledMenuSystem::actionUpdateStatus() {
  refreshStatusBar();
}

#endif // HAS_OLED_SSD1306


