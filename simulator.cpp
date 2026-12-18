#include <cstdint>
#include <cstdio>
#include <cstdlib>

using Draw = void (*)(int,int,int,int,int,int,const char*);
using Read = int (*)(int);
using Wait = void (*)(unsigned);
using Clock = uint32_t (*)();
using Write = void (*)(int,int);
static Draw draw;
static Read button, load;
static Wait wait;
static Clock clockMs;
static Write save;
constexpr int LOW=0, INPUT_PULLUP=2, INITR_BLACKTAB=0;
constexpr int ST7735_BLACK=0, ST7735_WHITE=1, ST7735_RED=2,
              ST7735_GREEN=3, ST7735_BLUE=4, ST7735_YELLOW=5;
void pinMode(int,int) {}
int digitalRead(int pin) { return button(pin); }
void delay(unsigned ms) { wait(ms); }
uint32_t millis() { return clockMs(); }
long random(long low,long high) {
    static uint32_t state=1;
    state=1664525u*state+1013904223u;
    return high>low ? low+state%static_cast<uint32_t>(high-low) : low;
}
long random(long high) { return random(0,high); }
template<class T> T constrain(T value,T low,T high) {
    return value<low ? low : value>high ? high : value;
}
struct {
    int read(int address) { return load(address); }
    void write(int address,int value) { save(address,value & 255); }
} EEPROM;
class Adafruit_ST7735 {
    int x=0,y=0,color=1,size=1;
public:
    Adafruit_ST7735(int,int,int) {}
    void initR(int) {}
    int width() { return 128; }
    int height() { return 160; }
    void fillScreen(int c) { draw(0,0,0,0,0,c,nullptr); }
    void fillRect(int x,int y,int w,int h,int c) { draw(1,x,y,w,h,c,nullptr); }
    void drawRect(int x,int y,int w,int h,int c) { draw(2,x,y,w,h,c,nullptr); }
    void drawLine(int x,int y,int endX,int endY,int c) { draw(3,x,y,endX,endY,c,nullptr); }
    void drawCircle(int x,int y,int r,int c) { draw(4,x,y,r,0,c,nullptr); }
    void setCursor(int left,int top) { x=left; y=top; }
    void setTextColor(int c) { color=c; }
    void setTextSize(int scale) { size=scale; }
    void print(const char* message) {
        char glyph[2]={0,0};
        for (;*message;++message) {
            if (x+6*size>width()) { x=0; y+=8*size; }
            glyph[0]=*message;
            draw(5,x,y,size,0,color,glyph);
            x+=6*size;
        }
    }
    void print(unsigned long value) {
        char buffer[16];
        std::snprintf(buffer,sizeof buffer,"%lu",value);
        print(buffer);
    }
};

void showMenu();
void resetFlappyBird(); void playFlappyBird();
void resetPong(); void playPong();
void resetBreakout(); void playBreakout();
void resetCarGame(); void playCarGame();
void resetSpaceGame(); void playSpaceGame();
void resetTacGame(); void playTacGame();
void drawBoard();
bool checkWin(char);
bool isBoardFull();
void showGameOverScreen(const char*);

#include "SketchBody.inc"

extern "C" __declspec(dllexport)
void arcade_start(Draw graphics,Read input,Wait sleep,Clock timer,Read get,Write put) {
    draw=graphics; button=input; wait=sleep; clockMs=timer; load=get; save=put;
    setup();
}
extern "C" __declspec(dllexport) void arcade_step() { loop(); }
