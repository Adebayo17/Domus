#include "MenuEngine.h"

MenuEngine::MenuEngine()
    : _display(nullptr)
    , _title(nullptr)
    , _items(nullptr)
    , _count(0)
    , _cursor(0)
    , _scrollOffset(0)
    , _onBack(nullptr)
{}

void MenuEngine::setDisplay(Adafruit_SSD1306* display) {
    _display = display;
}

void MenuEngine::load(const char* title, const MenuItem* items,
                      uint8_t count, ActionCallback onBack) {
    _title        = title;
    _items        = items;
    _count        = (count > MENU_MAX_ITEMS) ? MENU_MAX_ITEMS : count;
    _cursor       = 0;
    _scrollOffset = 0;
    _onBack       = onBack;
}

// ---------------------------------------------------------------------------
// Navigation
// ---------------------------------------------------------------------------

void MenuEngine::onUp() {
    if (_count == 0) return;
    if (_cursor > 0) _cursor--;
    _clampScroll();
}

void MenuEngine::onDown() {
    if (_count == 0) return;
    if (_cursor < _count - 1) _cursor++;
    _clampScroll();
}

void MenuEngine::onConfirm() {
    if (!_items || _cursor >= _count) return;
    if (_items[_cursor].onConfirm) _items[_cursor].onConfirm();
}

void MenuEngine::onBack() {
    if (_onBack) _onBack();
}

uint8_t MenuEngine::cursor()    const { return _cursor; }
uint8_t MenuEngine::itemCount() const { return _count; }
bool    MenuEngine::hasMenu()   const { return _items != nullptr && _count > 0; }

// ---------------------------------------------------------------------------
// Draw
// ---------------------------------------------------------------------------

void MenuEngine::draw() {
    if (!_display || !_items) return;

    _display->clearDisplay();
    _display->setTextColor(SSD1306_WHITE);

    // --- Title ---
    _display->setTextSize(1);
    _display->setCursor(0, 0);
    _display->print(_title ? _title : "");
    _display->drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // --- Items ---
    uint8_t end = _scrollOffset + MENU_VISIBLE_ROWS;
    if (end > _count) end = _count;

    for (uint8_t i = _scrollOffset; i < end; i++) {
        uint8_t row = i - _scrollOffset;
        uint8_t y   = MENU_TITLE_H + row * MENU_ROW_HEIGHT;

        bool selected = (i == _cursor);

        if (selected) {
            // Highlighted row — inverted
            _display->fillRect(0, y - 1, 128, MENU_ROW_HEIGHT, SSD1306_WHITE);
            _display->setTextColor(SSD1306_BLACK);
        } else {
            _display->setTextColor(SSD1306_WHITE);
        }

        _display->setCursor(4, y);
        _display->print(_items[i].label);

        // Optional state suffix [ON] / [OFF]
        if (_items[i].getState) {
            bool on = _items[i].getState();
            // Right-align suffix
            _display->setCursor(90, y);
            _display->print(on ? "[ON] " : "[OFF]");
        }
    }

    // --- Scroll indicator (right edge) ---
    if (_count > MENU_VISIBLE_ROWS) {
        uint8_t barH   = 64 - MENU_TITLE_H;
        uint8_t thumbH = barH / _count * MENU_VISIBLE_ROWS;
        if (thumbH < 4) thumbH = 4;
        uint8_t thumbY = MENU_TITLE_H + (_cursor * (barH - thumbH)) / (_count - 1);
        _display->fillRect(126, thumbY, 2, thumbH, SSD1306_WHITE);
    }

    _display->setTextColor(SSD1306_WHITE); // restore default
}

// ---------------------------------------------------------------------------
// Private
// ---------------------------------------------------------------------------

void MenuEngine::_clampScroll() {
    // Keep cursor inside visible window
    if (_cursor < _scrollOffset) {
        _scrollOffset = _cursor;
    }
    if (_cursor >= _scrollOffset + MENU_VISIBLE_ROWS) {
        _scrollOffset = _cursor - MENU_VISIBLE_ROWS + 1;
    }
}