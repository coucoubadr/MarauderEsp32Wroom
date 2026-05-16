#include "OledDisplay.h"

#ifdef HAS_OLED_SSD1306

OledDisplay oled_display_obj;

OledDisplay::OledDisplay() {
  display = nullptr;
  initialized = false;
  wifiActive = false;
  btActive = false;
  sdPresent = false;
  gpsActive = false;
  batteryPercent = -1;
  currentMenu = nullptr;
  mainMenu = nullptr;
  lastUpdate = 0;
  marqueeOffset = 0;
  screenBuffer = nullptr;
  bufferScrollPos = 0;
}

OledDisplay::~OledDisplay() {
  if (display) {
    delete display;
  }
  if (screenBuffer) {
    delete screenBuffer;
  }
}

bool OledDisplay::init() {
  if (initialized) return true;

  display = new Adafruit_SSD1306(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

  if (!display->begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    delete display;
    display = nullptr;
    return false;
  }

  display->clearDisplay();
  display->setTextSize(1);
  display->setTextColor(OLED_WHITE);
  display->setCursor(0, 0);
  display->display();

  screenBuffer = new LinkedList<String>();

  initialized = true;
  Serial.println(F("OLED SSD1306 initialized successfully"));
  return true;
}

void OledDisplay::clear() {
  if (!initialized) return;
  display->clearDisplay();
}

void OledDisplay::update() {
  if (!initialized) return;
  display->display();
}

void OledDisplay::drawHeader() {
  if (!initialized) return;

  // Draw header background line
  display->drawFastHLine(0, OLED_HEADER_HEIGHT - 1, OLED_WIDTH, OLED_WHITE);

  int x = 2;
  display->setTextSize(1);
  display->setTextColor(OLED_WHITE);

  // WiFi indicator
  if (wifiActive) {
    display->setCursor(x, 1);
    display->print("W");
    x += 8;
  }

  // Bluetooth indicator
  if (btActive) {
    display->setCursor(x, 1);
    display->print("B");
    x += 8;
  }

  // GPS indicator
  if (gpsActive) {
    display->setCursor(x, 1);
    display->print("G");
    x += 8;
  }

  // SD indicator
  if (sdPresent) {
    display->setCursor(x, 1);
    display->print("SD");
    x += 14;
  }

  // Battery on right side
  if (batteryPercent >= 0) {
    String batStr = String(batteryPercent) + "%";
    int batWidth = batStr.length() * OLED_CHAR_WIDTH;
    display->setCursor(OLED_WIDTH - batWidth - 2, 1);
    display->print(batStr);
  }
}

void OledDisplay::drawFooter(const String& hint) {
  if (!initialized) return;

  int footerY = OLED_HEIGHT - OLED_FOOTER_HEIGHT;

  // Draw footer separator line
  display->drawFastHLine(0, footerY, OLED_WIDTH, OLED_WHITE);

  // Draw hint text centered
  display->setTextSize(1);
  display->setTextColor(OLED_WHITE);

  int textWidth = hint.length() * OLED_CHAR_WIDTH;
  int textX = (OLED_WIDTH - textWidth) / 2;
  if (textX < 0) textX = 0;

  display->setCursor(textX, footerY + 2);
  display->print(hint);
}

void OledDisplay::drawMenuItem(int index, int y, bool selected) {
  if (!initialized || !currentMenu || !currentMenu->items) return;
  if (index < 0 || index >= currentMenu->items->size()) return;

  OledMenuItem item = currentMenu->items->get(index);

  if (selected) {
    // Invert colors for selected item
    display->fillRect(0, y, OLED_WIDTH, OLED_LINE_HEIGHT, OLED_WHITE);
    display->setTextColor(OLED_BLACK);
  } else {
    display->setTextColor(OLED_WHITE);
  }

  // Draw selection indicator
  display->setCursor(2, y + 1);
  if (selected) {
    display->print(">");
  } else {
    display->print(" ");
  }

  // Draw item name (truncate if too long)
  display->setCursor(10, y + 1);
  String displayName = item.name;
  int maxChars = (OLED_WIDTH - 12) / OLED_CHAR_WIDTH;
  if (displayName.length() > maxChars) {
    displayName = displayName.substring(0, maxChars - 2) + "..";
  }
  display->print(displayName);
}

void OledDisplay::drawProgressBar(int x, int y, int w, int h, int percent) {
  if (!initialized) return;

  display->drawRect(x, y, w, h, OLED_WHITE);
  int fillWidth = ((w - 2) * percent) / 100;
  if (fillWidth > 0) {
    display->fillRect(x + 1, y + 1, fillWidth, h - 2, OLED_WHITE);
  }
}

void OledDisplay::setWifiStatus(bool active) { wifiActive = active; }
void OledDisplay::setBtStatus(bool active) { btActive = active; }
void OledDisplay::setSdStatus(bool present) { sdPresent = present; }
void OledDisplay::setGpsStatus(bool active) { gpsActive = active; }
void OledDisplay::setBatteryLevel(int percent) { batteryPercent = percent; }

void OledDisplay::setMenu(OledMenu* menu) {
  currentMenu = menu;
  if (menu) {
    menu->selected = 0;
    menu->scrollOffset = 0;
  }
}

OledMenu* OledDisplay::getCurrentMenu() {
  return currentMenu;
}

void OledDisplay::selectNext() {
  if (!currentMenu || !currentMenu->items) return;

  int itemCount = currentMenu->items->size();
  if (itemCount == 0) return;

  currentMenu->selected++;
  if (currentMenu->selected >= itemCount) {
    currentMenu->selected = 0;
    currentMenu->scrollOffset = 0;
  }

  // Adjust scroll if needed
  if (currentMenu->selected >= currentMenu->scrollOffset + OLED_VISIBLE_ITEMS) {
    currentMenu->scrollOffset = currentMenu->selected - OLED_VISIBLE_ITEMS + 1;
  }
  if (currentMenu->selected < currentMenu->scrollOffset) {
    currentMenu->scrollOffset = currentMenu->selected;
  }
}

void OledDisplay::selectPrev() {
  if (!currentMenu || !currentMenu->items) return;

  int itemCount = currentMenu->items->size();
  if (itemCount == 0) return;

  currentMenu->selected--;
  if (currentMenu->selected < 0) {
    currentMenu->selected = itemCount - 1;
    currentMenu->scrollOffset = max(0, itemCount - OLED_VISIBLE_ITEMS);
  }

  // Adjust scroll if needed
  if (currentMenu->selected < currentMenu->scrollOffset) {
    currentMenu->scrollOffset = currentMenu->selected;
  }
  if (currentMenu->selected >= currentMenu->scrollOffset + OLED_VISIBLE_ITEMS) {
    currentMenu->scrollOffset = currentMenu->selected - OLED_VISIBLE_ITEMS + 1;
  }
}

void OledDisplay::selectItem() {
  if (!currentMenu || !currentMenu->items) return;

  int sel = currentMenu->selected;
  if (sel < 0 || sel >= currentMenu->items->size()) return;

  OledMenuItem item = currentMenu->items->get(sel);
  if (item.action) {
    item.action();
  }
}

void OledDisplay::goBack() {
  if (!currentMenu) return;

  if (currentMenu->parent) {
    currentMenu = currentMenu->parent;
  }
}

void OledDisplay::showSplash(const String& title, const String& version) {
  if (!initialized) return;

  clear();

  display->setTextSize(1);
  display->setTextColor(OLED_WHITE);

  // Title centered
  int titleWidth = title.length() * OLED_CHAR_WIDTH;
  int titleX = (OLED_WIDTH - titleWidth) / 2;
  display->setCursor(titleX, 20);
  display->print(title);

  // Version centered below
  int verWidth = version.length() * OLED_CHAR_WIDTH;
  int verX = (OLED_WIDTH - verWidth) / 2;
  display->setCursor(verX, 35);
  display->print(version);

  // Draw a simple border
  display->drawRect(0, 0, OLED_WIDTH, OLED_HEIGHT, OLED_WHITE);

  update();
}

void OledDisplay::showMessage(const String& line1, const String& line2, const String& line3) {
  if (!initialized) return;

  clear();
  drawHeader();

  display->setTextSize(1);
  display->setTextColor(OLED_WHITE);

  int y = OLED_HEADER_HEIGHT + 5;

  if (line1.length() > 0) {
    display->setCursor(2, y);
    display->print(line1);
    y += 12;
  }

  if (line2.length() > 0) {
    display->setCursor(2, y);
    display->print(line2);
    y += 12;
  }

  if (line3.length() > 0) {
    display->setCursor(2, y);
    display->print(line3);
  }

  update();
}

void OledDisplay::showProgress(const String& title, int percent) {
  if (!initialized) return;

  clear();

  display->setTextSize(1);
  display->setTextColor(OLED_WHITE);

  // Title
  int titleWidth = title.length() * OLED_CHAR_WIDTH;
  int titleX = (OLED_WIDTH - titleWidth) / 2;
  if (titleX < 0) titleX = 0;
  display->setCursor(titleX, 15);
  display->print(title);

  // Progress bar
  drawProgressBar(10, 30, OLED_WIDTH - 20, 12, percent);

  // Percentage text
  String percentStr = String(percent) + "%";
  int pctWidth = percentStr.length() * OLED_CHAR_WIDTH;
  display->setCursor((OLED_WIDTH - pctWidth) / 2, 48);
  display->print(percentStr);

  update();
}

void OledDisplay::showList(const String& title, LinkedList<String>* items, int selected) {
  if (!initialized || !items) return;

  clear();
  drawHeader();

  // Draw title
  display->setTextSize(1);
  display->setTextColor(OLED_WHITE);
  display->setCursor(2, OLED_HEADER_HEIGHT + 1);
  display->print(title);

  // Calculate visible range
  int startIdx = 0;
  int visibleCount = (OLED_HEIGHT - OLED_HEADER_HEIGHT - 12) / OLED_LINE_HEIGHT;

  if (selected >= visibleCount) {
    startIdx = selected - visibleCount + 1;
  }

  // Draw items
  int y = OLED_HEADER_HEIGHT + 12;
  for (int i = startIdx; i < items->size() && (y + OLED_LINE_HEIGHT) <= OLED_HEIGHT; i++) {
    bool isSel = (i == selected);

    if (isSel) {
      display->fillRect(0, y, OLED_WIDTH, OLED_LINE_HEIGHT, OLED_WHITE);
      display->setTextColor(OLED_BLACK);
    } else {
      display->setTextColor(OLED_WHITE);
    }

    display->setCursor(2, y + 1);
    String itemText = items->get(i);
    int maxChars = OLED_WIDTH / OLED_CHAR_WIDTH - 1;
    if (itemText.length() > maxChars) {
      itemText = itemText.substring(0, maxChars - 2) + "..";
    }
    display->print(itemText);

    y += OLED_LINE_HEIGHT;
  }

  update();
}

void OledDisplay::showInfo(const String& title, LinkedList<String>* lines) {
  if (!initialized || !lines) return;

  clear();

  display->setTextSize(1);
  display->setTextColor(OLED_WHITE);

  // Title with underline
  display->setCursor(2, 2);
  display->print(title);
  display->drawFastHLine(0, 11, OLED_WIDTH, OLED_WHITE);

  // Info lines
  int y = 14;
  int maxLines = (OLED_HEIGHT - 14) / 10;

  for (int i = 0; i < lines->size() && i < maxLines; i++) {
    display->setCursor(2, y);
    String line = lines->get(i);
    int maxChars = OLED_WIDTH / OLED_CHAR_WIDTH - 1;
    if (line.length() > maxChars) {
      line = line.substring(0, maxChars);
    }
    display->print(line);
    y += 10;
  }

  update();
}

void OledDisplay::showGraph(const String& title, int* values, int count, int maxVal) {
  if (!initialized || !values || count <= 0) return;

  clear();

  display->setTextSize(1);
  display->setTextColor(OLED_WHITE);

  // Title
  display->setCursor(2, 2);
  display->print(title);

  // Graph area
  int graphX = 15;
  int graphY = 14;
  int graphW = OLED_WIDTH - graphX - 2;
  int graphH = OLED_HEIGHT - graphY - 2;

  // Draw axes
  display->drawFastVLine(graphX, graphY, graphH, OLED_WHITE);
  display->drawFastHLine(graphX, graphY + graphH - 1, graphW, OLED_WHITE);

  // Draw bars
  if (maxVal <= 0) maxVal = 1;
  int barWidth = graphW / count;
  if (barWidth < 1) barWidth = 1;

  for (int i = 0; i < count && i * barWidth < graphW; i++) {
    int barHeight = (values[i] * (graphH - 2)) / maxVal;
    if (barHeight < 0) barHeight = 0;
    if (barHeight > graphH - 2) barHeight = graphH - 2;

    int barX = graphX + 1 + i * barWidth;
    int barY = graphY + graphH - 1 - barHeight;

    display->fillRect(barX, barY, max(1, barWidth - 1), barHeight, OLED_WHITE);
  }

  update();
}

void OledDisplay::printLine(const String& text) {
  if (!initialized || !screenBuffer) return;

  // Add to buffer
  screenBuffer->add(text);

  // Keep buffer size reasonable
  while (screenBuffer->size() > 50) {
    screenBuffer->remove(0);
  }

  // Redraw screen
  clear();

  int maxLines = OLED_HEIGHT / 8;
  int startLine = max(0, screenBuffer->size() - maxLines);

  display->setTextSize(1);
  display->setTextColor(OLED_WHITE);

  int y = 0;
  for (int i = startLine; i < screenBuffer->size() && y < OLED_HEIGHT; i++) {
    display->setCursor(0, y);
    String line = screenBuffer->get(i);
    int maxChars = OLED_WIDTH / OLED_CHAR_WIDTH;
    if (line.length() > maxChars) {
      line = line.substring(0, maxChars);
    }
    display->print(line);
    y += 8;
  }

  update();
}

void OledDisplay::scrollUp() {
  if (!screenBuffer || screenBuffer->size() == 0) return;

  bufferScrollPos = max(0, bufferScrollPos - 1);
}

#endif // HAS_OLED_SSD1306

