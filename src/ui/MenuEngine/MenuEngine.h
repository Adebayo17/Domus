#ifndef MENUENGINE_H
#define MENUENGINE_H

#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include "mock_arduino.h"
#endif

#ifdef ARDUINO
    #include <Adafruit_SSD1306.h>
#else
    #include "mock_ssd1306.h"
#endif


static constexpr uint8_t MENU_MAX_ITEMS    = 8;
static constexpr uint8_t MENU_VISIBLE_ROWS = 4;  // rows visible at once on 128x64
static constexpr uint8_t MENU_ROW_HEIGHT   = 11; // px per row at textSize=1
static constexpr uint8_t MENU_TITLE_H      = 13; // px reserved for title + separator

// Callback types
using ActionCallback = void (*)();           // simple action
using BoolGetter     = bool (*)();           // for toggle display

struct MenuItem {
    const char*    label;           // static string — max ~18 chars at size 1
    ActionCallback onConfirm;       // called when '#' pressed on this item
    BoolGetter     getState;        // optional: if non-null, shows [ON]/[OFF] suffix
};

class MenuEngine 
{
    private:
        Adafruit_SSD1306* _display;

        const char*       _title;
        const MenuItem*   _items;
        uint8_t           _count;
        uint8_t           _cursor;
        uint8_t           _scrollOffset;   // first visible item index
        ActionCallback    _onBack;

        void _clampScroll();

    public:
        MenuEngine();

        // Attach display — call before any draw
        void setDisplay(Adafruit_SSD1306* display);

        // Load a new menu — resets cursor to 0
        void load(const char* title, const MenuItem* items, uint8_t count,
                ActionCallback onBack = nullptr);

        // Navigation — call from UIManager key handler
        void onUp();
        void onDown();
        void onConfirm();
        void onBack();

        // Render current menu to display buffer — call display.display() after
        void draw();

        uint8_t cursor()    const;
        uint8_t itemCount() const;
        bool    hasMenu()   const;  
};

#endif // MENUENGINE_H