#pragma once
// ---------------------------------------------------------------------------
// mock_ssd1306.h — Adafruit_SSD1306 stub for native tests
// Place in test/mocks/
// ---------------------------------------------------------------------------
#include <cstdint>
#include <cstring>

#define SSD1306_WHITE 1
#define SSD1306_BLACK 0
#define SSD1306_SWITCHCAPVCC 0x2

class TwoWire {};
static TwoWire Wire;

class Adafruit_SSD1306
{
private:
    /* data */
public:
    Adafruit_SSD1306(uint8_t w, uint8_t h, TwoWire*, int8_t) {}
    bool begin(uint8_t, uint8_t)        { return true; };
    void    clearDisplay()              {}
    void    display()                   {}
    void    setTextSize(uint8_t)        {}
    void    setTextColor(uint8_t)       {}
    void    setCursor(int16_t, int16_t) {}
    void    print(const char*)          {}
    void    print(char)                 {}
    void    print(int, int = 10)        {}
    void    print(float, int = 2)       {}
    void    print(unsigned long, int = 10) {}
    void    println(const char*)        {}
    void    drawFastHLine(int16_t,int16_t,int16_t,uint16_t)     {}
    void    fillRect(int16_t,int16_t,int16_t,int16_t,uint16_t)  {}
    void    fillCircle(int16_t,int16_t,int16_t,uint16_t)        {}
    void    drawCircle(int16_t,int16_t,int16_t,uint16_t)        {}
};
