#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <EEPROM.h>


// Initialize Sainsmart 1.8" TFT screen
#define TFT_DC    9
#define TFT_RST   8
#define TFT_CS   10
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

const int GAME_COUNT = 16;
#ifdef ARDUINO
using MiniText = const __FlashStringHelper*;
#define MINI_TEXT(text) F(text)
#else
using MiniText = const char*;
#define MINI_TEXT(text) text
#endif
const uint8_t LEFT_BUTTON = 1, ACTION_BUTTON = 2, RIGHT_BUTTON = 4;
const uint16_t INK = 0x18C6, PANEL = 0x2190, AQUA = 0x5FFF, GOLD = 0xFE66;
const uint16_t MINT = 0x47F1, CORAL = 0xFAAC, VIOLET = 0xACDF, ROAD = 0x2124;
const int FIELD_TOP = 18, PADDLE_Y = 149, BALL = 4;
const int BIRD_X = 27, BIRD_SIZE = 8, PIPE_WIDTH = 18, GAP = 55;
const int CAR_Y = 133, CAR_W = 13, CAR_H = 18;
const int SHIP_Y = 145, SHIP_W = 13;

unsigned long score;
bool gameStarted = false;
int selectedGame = 0;
uint8_t heldButtons = 0, pressedButtons = 0;
bool blockUntilRelease = false;
int birdY, birdVelocity, pipeX, gapY;
bool pipeScored;
int paddleX, paddleWidth, ballX, ballY, ballDX, ballDY;
bool ballServed;
uint8_t bricks[5], bricksLeft;
int carLane, carX, trafficY[3];
uint8_t trafficLane[3];
int fleetX, fleetY, fleetDirection, shipX, shotX, shotY;
uint16_t aliens, wave;
unsigned long nextFleetStep;
char board[3][3];
uint8_t cursorX, cursorY;
bool playerTurn;
unsigned long computerAt;

void resetMiniGame();
void playMiniGame();
void miniHeader(MiniText title);
void miniEnd(MiniText title, unsigned long value, MiniText units);

#ifdef ARDUINO
int __attribute__((noinline)) arcadeRandom(int low,int high) {
  static uint16_t rng=0x3A5D;
  rng^=rng<<7; rng^=rng>>9; rng^=rng<<8;
  return low+rng%(high-low);
}
void __attribute__((noinline)) printNumber(unsigned long number) {
  char digits[11];
  char *p=digits+10;
  *p=0;
  do {
    unsigned long q=number/10;
    *--p='0'+(number-q*10);
    number=q;
  } while(number);
  tft.print(p);
}
#else
int arcadeRandom(int low,int high) {return random(low,high);}
void printNumber(unsigned long number) {tft.print(number);}
#endif
int arcadeRandom(int high) {return arcadeRandom(0,high);}

void __attribute__((noinline,noclone)) setCursor(int x,int y) { tft.setCursor(x,y); }
void __attribute__((noinline,noclone)) setTextColor(uint16_t color) { tft.setTextColor(color); }
void __attribute__((noinline,noclone)) fillRect(int x,int y,int w,int h,uint16_t color) { tft.fillRect(x,y,w,h,color); }
uint8_t readButtons() {
  return (digitalRead(2) == LOW ? LEFT_BUTTON : 0) |
         (digitalRead(3) == LOW ? ACTION_BUTTON : 0) |
         (digitalRead(4) == LOW ? RIGHT_BUTTON : 0);
}

int steer() {
  return bool(heldButtons & RIGHT_BUTTON) - bool(heldButtons & LEFT_BUTTON);
}

bool overlaps(int a, int sizeA, int b, int sizeB) {
  return a < b + sizeB && b < a + sizeA;
}

bool reached(unsigned long deadline) {
  return (int32_t)(millis() - deadline) >= 0;
}

void toMenu() {
  gameStarted = false;
  blockUntilRelease = true;
  showMenu();
}

void setup() {
  tft.initR(INITR_BLACKTAB);
  pinMode(2, INPUT_PULLUP);
  pinMode(3, INPUT_PULLUP);
  pinMode(4, INPUT_PULLUP);
  showMenu();
}

void loop() {
  uint8_t buttons = readButtons();
#ifdef ARDUINO
  // Require a stable sample before accepting a physical switch transition.
  static uint8_t rawButtons;
  static unsigned long changedAt;
  if (buttons != rawButtons) {
    rawButtons = buttons;
    changedAt = millis();
  }
  if (millis() - changedAt < 12) buttons = heldButtons;
#endif
  pressedButtons = buttons & ~heldButtons;
  heldButtons = buttons;
  if (blockUntilRelease) {
    if (!buttons) blockUntilRelease = false;
    return;
  }

  if (!gameStarted) {
    if (pressedButtons & ACTION_BUTTON) {
      gameStarted = true;
      score = 0;
      switch (selectedGame) {
        case 0: resetFlappyBird(); break;
        case 1: resetPong(); break;
        case 2: resetBreakout(); break;
        case 3: resetCarGame(); break;
        case 4: resetSpaceGame(); break;
        case 5: resetTacGame(); break;
        default: resetMiniGame(); break;
      }
    } else if (pressedButtons & (LEFT_BUTTON | RIGHT_BUTTON)) {
      selectedGame = (selectedGame + GAME_COUNT + steer()) % GAME_COUNT;
      showMenu();
    }
    return;
  }

  if ((buttons & (LEFT_BUTTON | RIGHT_BUTTON)) == (LEFT_BUTTON | RIGHT_BUTTON)) {
    toMenu();
    return;
  }

  switch (selectedGame) {
    case 0: playFlappyBird(); break;
    case 1: playPong(); break;
    case 2: playBreakout(); break;
    case 3: playCarGame(); break;
    case 4: playSpaceGame(); break;
    case 5: playTacGame(); break;
    default: playMiniGame(); break;
  }
}

void printGameTitle(int game) {
  switch (game) {
    case 0: tft.print(MINI_TEXT("Flappy Bird")); break;
    case 1: tft.print(MINI_TEXT("Pong")); break;
    case 2: tft.print(MINI_TEXT("Breakout")); break;
    case 3: tft.print(MINI_TEXT("Car Game")); break;
    case 4: tft.print(MINI_TEXT("Space Invaders")); break;
    case 5: tft.print(MINI_TEXT("Tic Tac Toe")); break;
    case 6: tft.print(MINI_TEXT("Snake")); break;
    case 7: tft.print(MINI_TEXT("Dino Runner")); break;
    case 8: tft.print(MINI_TEXT("Simon Says")); break;
    case 9: tft.print(MINI_TEXT("Crossy Road")); break;
    case 10: tft.print(MINI_TEXT("Memory Match")); break;
    case 11: tft.print(MINI_TEXT("Lights Out")); break;
    case 12: tft.print(MINI_TEXT("Reaction Timer")); break;
    case 13: tft.print(MINI_TEXT("Stacker")); break;
    case 14: tft.print(MINI_TEXT("Tetris")); break;
    case 15: tft.print(MINI_TEXT("Pac-Man")); break;
  }
}

void showMenu() {
  tft.fillScreen(INK);
  fillRect(0, 0, 128, 30, PANEL);
  fillRect(0, 28, 128, 2, AQUA);
  tft.setTextSize(2);
  setTextColor(AQUA);
  setCursor(7, 6);
  tft.print(MINI_TEXT("ARCADE"));
  tft.setTextSize(1);
  setTextColor(GOLD);
  setCursor(6, 34);
  tft.print(MINI_TEXT("Select Game:"));
  setCursor(98, 34);
  printNumber((selectedGame + 1));
  tft.print(MINI_TEXT("/16"));

  int first = selectedGame / 6 * 6;
  for (int i = first; i < GAME_COUNT && i < first + 6; ++i) {
    int y = 49 + (i - first) * 15;
    bool selected = i == selectedGame;
    if (selected) {
      fillRect(4, y - 3, 120, 14, PANEL);
      fillRect(4, y - 3, 2, 14, GOLD);
    }
    setCursor(10, y);
    setTextColor(selected ? GOLD : ST7735_WHITE);
    tft.print(selected ? MINI_TEXT("> ") : MINI_TEXT("  "));
    printGameTitle(i);
  }
  tft.drawLine(5, 142, 122, 142, PANEL);
  setCursor(7, 148);
  setTextColor(AQUA);
  tft.print(MINI_TEXT("L/R Browse   A Play"));
}

void arcadeField() {
  tft.fillScreen(INK);
  fillRect(0, 0, 128, FIELD_TOP - 2, PANEL);
  tft.drawLine(0, FIELD_TOP - 2, 127, FIELD_TOP - 2, AQUA);
  setCursor(4, 5);
  tft.setTextSize(1);
  setTextColor(ST7735_WHITE);
  printGameTitle(selectedGame);
}

void arcadeScore(unsigned long points) {
  fillRect(90, 1, 38, 13, PANEL);
  setCursor(92, 5);
  setTextColor(GOLD);
  printNumber(points > 99999 ? 99999UL : points);
}

void birdSprite(int y, bool clear) {
  fillRect(BIRD_X, y, BIRD_SIZE, BIRD_SIZE, clear ? INK : GOLD);
  if (!clear) {
    fillRect(BIRD_X + 1, y + 4, 4, 2, CORAL);
    fillRect(BIRD_X + 5, y + 1, 2, 2, INK);
  }
}

void drawPipe(int x, uint16_t color) {
  fillRect(x, FIELD_TOP, PIPE_WIDTH, gapY - FIELD_TOP, color);
  fillRect(x, gapY + GAP, PIPE_WIDTH, 154 - gapY - GAP, color);
}

void resetFlappyBird() {
  birdY = 77;
  birdVelocity = 0;
  pipeX = 128;
  gapY = 56;
  pipeScored = false;
  ballServed = false;
  arcadeField();
  arcadeScore(0);
  fillRect(0, 154, 128, 6, PANEL);
  birdSprite(birdY, false);
  setCursor(22, 117);
  tft.print(MINI_TEXT("A to flap"));
}

void playFlappyBird() {
  if (!ballServed) {
    if (!(pressedButtons & ACTION_BUTTON)) return;
    ballServed = true;
    fillRect(20, 116, 75, 10, INK);
  }
  birdSprite(birdY, true);
  drawPipe(pipeX, INK);
  if (pressedButtons & ACTION_BUTTON) birdVelocity = -13;
  else if (birdVelocity < 14) birdVelocity += 2;
  birdY += birdVelocity / 3;
  pipeX -= 2;
  if (pipeX <= -PIPE_WIDTH) {
    pipeX = 128;
    gapY = constrain(gapY + (int)arcadeRandom(-22, 23), 35, 83);
    pipeScored = false;
  }
  if (birdY < FIELD_TOP || birdY + BIRD_SIZE > 154 ||
      (overlaps(BIRD_X, BIRD_SIZE, pipeX, PIPE_WIDTH) &&
       (birdY < gapY || birdY + BIRD_SIZE > gapY + GAP))) {
    miniEnd(MINI_TEXT("Flight over"), score, MINI_TEXT(" pipes"));
    return;
  }
  if (!pipeScored && pipeX + PIPE_WIDTH <= BIRD_X) {
    pipeScored = true;
    arcadeScore(++score);
  }
  drawPipe(pipeX, MINT);
  fillRect(pipeX, gapY - 3, PIPE_WIDTH, 3, AQUA);
  fillRect(pipeX, gapY + GAP, PIPE_WIDTH, 3, AQUA);
  birdSprite(birdY, false);
  delay(25);
}

uint16_t brickColor(int row) {
  switch (row) {
    case 0: return CORAL;
    case 1: return GOLD;
    case 2: return MINT;
    case 3: return AQUA;
    default: return VIOLET;
  }
}

void drawBat() {
  fillRect(paddleX, PADDLE_Y, paddleWidth, 5, AQUA);
  fillRect(paddleX + 3, PADDLE_Y + 3, paddleWidth - 6, 2, PANEL);
  fillRect(ballX, ballY, BALL, BALL, GOLD);
}

void resetBat(bool breakout) {
  paddleWidth = breakout ? 28 : 31;
  paddleX = (128 - paddleWidth) / 2;
  ballX = paddleX + paddleWidth / 2;
  ballY = PADDLE_Y - BALL - 2;
  ballDX = 2;
  ballDY = -2;
  ballServed = false;
  arcadeField();
  arcadeScore(0);
  setCursor(35, 110);
  tft.print(MINI_TEXT("A to serve"));
  drawBat();
}

void resetPong() {
  resetBat(false);
}

void resetBreakout() {
  resetBat(true);
  bricksLeft = 40;
  for (int row = 0; row < 5; ++row) {
    bricks[row] = 255;
    for (int col = 0; col < 8; ++col) {
      fillRect(4 + 15 * col, 26 + row * 9, 13, 7, brickColor(row));
    }
  }
}

void playBat(bool breakout) {
  if (!ballServed && !steer() && !(pressedButtons & ACTION_BUTTON)) return;
  fillRect(paddleX, PADDLE_Y, paddleWidth, 5, INK);
  fillRect(ballX, ballY, BALL, BALL, INK);
  paddleX = constrain(paddleX + steer() * 4, 0, 128 - paddleWidth);
  if (!ballServed) {
    ballX = paddleX + (paddleWidth - BALL) / 2;
    if (!(pressedButtons & ACTION_BUTTON)) { drawBat(); delay(23); return; }
    ballServed = true;
    fillRect(34, 108, 62, 12, INK);
  }
  int oldX = ballX, oldY = ballY;
  ballX += ballDX;
  ballY += ballDY;
  if (ballX <= 0 || ballX >= 128 - BALL) {
    ballX = constrain(ballX, 0, 128 - BALL);
    ballDX = -ballDX;
  }
  if (ballY < FIELD_TOP) { ballY = FIELD_TOP; ballDY = -ballDY; }

  if (ballDY > 0 && oldY + BALL <= PADDLE_Y && ballY + BALL >= PADDLE_Y &&
      overlaps(ballX, BALL, paddleX, paddleWidth)) {
    int offset = ballX + BALL / 2 - paddleX - paddleWidth / 2;
    ballX = constrain(ballX, 0, 128 - BALL);
    ballY = PADDLE_Y - BALL;
    ballDX = offset < -7 ? -3 : offset > 7 ? 3 : offset < 0 ? -1 : 1;
    if (!breakout) arcadeScore(++score);
    ballDY = !breakout && score >= 6 ? -3 : -2;
  }

  if (breakout && ballY < 71) {
    bool hit = false;
    for (int row = 0; row < 5 && !hit; ++row) {
      for (int col = 0; col < 8; ++col) {
        int x = 4 + col * 15, y = 26 + row * 9;
        uint8_t bit = 1 << col;
        if (!(bricks[row] & bit) || !overlaps(ballX, BALL, x, 13) ||
            !overlaps(ballY, BALL, y, 7)) continue;
        bricks[row] &= ~bit;
        fillRect(x, y, 13, 7, INK);
        if (!overlaps(oldY, BALL, y, 7)) { ballY = oldY; ballDY = -ballDY; }
        else { ballX = oldX; ballDX = -ballDX; }
        arcadeScore(++score);
        if (--bricksLeft == 0) { miniEnd(MINI_TEXT("Board cleared!"), score, MINI_TEXT(" bricks")); return; }
        hit = true;
        break;
      }
    }
  }
  if (ballY >= 160) {
    miniEnd(MINI_TEXT("Ball missed"), score, breakout ? MINI_TEXT(" bricks") : MINI_TEXT(" returns"));
    return;
  }
  drawBat();
  delay(23);
}

void playPong() { playBat(false); }
void playBreakout() { playBat(true); }

int laneX(int lane) { return 22 + lane * 35; }

void drawCar(int x, int y, uint16_t body) {
  if (y < FIELD_TOP || y >= 160) return;
  fillRect(x + 2, y, 9, CAR_H, body);
  fillRect(x + 3, y + 4, 7, 4, PANEL);
  fillRect(x, y + 4, 2, 4, ST7735_BLACK);
  fillRect(x + 11, y + 4, 2, 4, ST7735_BLACK);
  fillRect(x, y + 12, 2, 4, ST7735_BLACK);
  fillRect(x + 11, y + 12, 2, 4, ST7735_BLACK);
  fillRect(x + 3, y + 15, 2, 2, GOLD);
  fillRect(x + 8, y + 15, 2, 2, GOLD);
}

void resetCarGame() {
  carLane = 1;
  carX = laneX(carLane);
  for (int i = 0; i < 3; ++i) {
    trafficY[i] = -34 - i * 61;
    trafficLane[i] = arcadeRandom(3);
  }
  arcadeField();
  arcadeScore(0);
  fillRect(10, FIELD_TOP, 108, 160 - FIELD_TOP, ROAD);
  tft.drawLine(10, FIELD_TOP, 10, 159, CORAL);
  tft.drawLine(117, FIELD_TOP, 117, 159, CORAL);
  drawCar(carX, CAR_Y, AQUA);
}

void playCarGame() {
  fillRect(carX, CAR_Y, CAR_W, CAR_H, ROAD);
  if (pressedButtons & (LEFT_BUTTON | RIGHT_BUTTON)) carLane = constrain(carLane + steer(), 0, 2);
  int target = laneX(carLane);
  carX += constrain(target - carX, -6, 6);
  int speed = 2 + (score < 12 ? score / 4 : 3);
  for (int i = 0; i < 3; ++i) {
    int y = trafficY[i], x = laneX(trafficLane[i]);
    if (y >= FIELD_TOP) fillRect(x, y, CAR_W, CAR_H, ROAD);
    trafficY[i] += speed;
    if (trafficY[i] >= 160) {
      trafficY[i] -= 183;
      trafficLane[i] = arcadeRandom(3);
      arcadeScore(++score);
    } else if (overlaps(carX, CAR_W, x, CAR_W) && overlaps(CAR_Y, CAR_H, trafficY[i], CAR_H)) {
      miniEnd(MINI_TEXT("Race over"), score, MINI_TEXT(" passed"));
      return;
    }
  }
  int dash = (millis() / 15) % 22;
  for (int x = 45; x <= 80; x += 35) {
    tft.drawLine(x, FIELD_TOP, x, 159, ROAD);
    for (int y = FIELD_TOP + dash - 22; y < 160; y += 22) {
      int top = y < FIELD_TOP ? FIELD_TOP : y;
      if (y + 8 >= top) tft.drawLine(x, top, x, y + 8, PANEL);
    }
  }
  for (int i = 0; i < 3; ++i) drawCar(laneX(trafficLane[i]), trafficY[i], CORAL);
  drawCar(carX, CAR_Y, AQUA);
  delay(24);
}

void alienSprite(int x, int y, uint16_t color) {
  if (color == INK) { fillRect(x, y, 11, 9, INK); return; }
  fillRect(x, y + 2, 11, 6, color);
  fillRect(x + 2, y, 7, 2, color);
  fillRect(x + 1, y + 8, 2, 1, color);
  fillRect(x + 8, y + 8, 2, 1, color);
  fillRect(x + 3, y + 3, 1, 2, INK);
  fillRect(x + 7, y + 3, 1, 2, INK);
}

void drawFleet(uint16_t color) {
  for (int i = 0; i < 10; ++i) {
    if (aliens & (1u << i)) alienSprite(fleetX + i % 5 * 16, fleetY + i / 5 * 15, color);
  }
}

void drawShip() {
  fillRect(shipX, SHIP_Y + 5, SHIP_W, 5, AQUA);
  fillRect(shipX + 4, SHIP_Y + 2, 5, 7, AQUA);
  fillRect(shipX + 6, SHIP_Y, 1, 6, GOLD);
}

void startWave() {
  fleetX = 20;
  fleetY = 25;
  fleetDirection = 3;
  aliens = 1023;
  shotY = 0;
  nextFleetStep = millis() + 330;
  drawFleet(MINT);
}

void resetSpaceGame() {
  shipX = 57;
  wave = 1;
  arcadeField();
  arcadeScore(0);
  startWave();
  drawShip();
}

void playSpaceGame() {
  fillRect(shipX, SHIP_Y, SHIP_W, 10, INK);
  if (shotY) fillRect(shotX, shotY, 2, 5, INK);
  shipX = constrain(shipX + steer() * 3, 0, 128 - SHIP_W);

  if (reached(nextFleetStep)) {
    drawFleet(INK);
    int nextX = fleetX + fleetDirection;
    if (nextX < 3 || nextX > 49) {
      fleetDirection = -fleetDirection;
      fleetY += 9;
      int lowest = fleetY + (aliens & 992 ? 24 : 9);
      if (lowest >= SHIP_Y) { miniEnd(MINI_TEXT("Invasion over"), score, MINI_TEXT(" points")); return; }
    } else {
      fleetX = nextX;
    }
    nextFleetStep = millis() + (wave < 9 ? 335 - wave * 24 : 120);
    drawFleet(MINT);
  }
  if (shotY) {
    shotY -= 5;
    if (shotY < FIELD_TOP) shotY = 0;
    for (int i = 9; i >= 0 && shotY; --i) {
      int x = fleetX + i % 5 * 16, y = fleetY + i / 5 * 15;
      if ((aliens & (1u << i)) && overlaps(shotX, 2, x, 11) && overlaps(shotY, 5, y, 9)) {
        alienSprite(x, y, INK);
        aliens &= ~(1u << i);
        shotY = 0;
        score += 10;
        arcadeScore(score);
      }
    }
  }
  if (!aliens) {
    if (wave < 9) ++wave;
    startWave();
  }
  if (!shotY && (heldButtons & ACTION_BUTTON)) {
    shotX = shipX + 6;
    shotY = SHIP_Y - 5;
  }
  drawShip();
  if (shotY) fillRect(shotX, shotY, 2, 5, GOLD);
  delay(24);
}

bool checkWin(char player) {
  for (int i = 0; i < 3; ++i) {
    if ((board[i][0] == player && board[i][1] == player && board[i][2] == player) ||
        (board[0][i] == player && board[1][i] == player && board[2][i] == player)) return true;
  }
  return (board[0][0] == player && board[1][1] == player && board[2][2] == player) ||
         (board[0][2] == player && board[1][1] == player && board[2][0] == player);
}

bool isBoardFull() {
  for (int x = 0; x < 3; ++x) {
    for (int y = 0; y < 3; ++y) if (board[x][y] == ' ') return false;
  }
  return true;
}

int tacticalCell(char mark) {
  for (int i = 0; i < 9; ++i) {
    char& cell = board[i % 3][i / 3];
    if (cell != ' ') continue;
    cell = mark;
    bool wins = checkWin(mark);
    cell = ' ';
    if (wins) return i;
  }
  return -1;
}

void resetTacGame() {
  for (int x = 0; x < 3; ++x) {
    for (int y = 0; y < 3; ++y) board[x][y] = ' ';
  }
  cursorX = cursorY = 0;
  playerTurn = true;
  drawBoard();
}

void drawBoard() {
  miniHeader(MINI_TEXT("Tic Tac Toe"));
  setCursor(7, 23);
  tft.print(playerTurn ? MINI_TEXT("Your turn: X") : MINI_TEXT("Thinking..."));
  for (int y = 0; y < 3; ++y) {
    for (int x = 0; x < 3; ++x) {
      int px = 11 + x * 36, py = 39 + y * 36;
      fillRect(px, py, 33, 33, PANEL);
      if (cursorX == x && cursorY == y && playerTurn) tft.drawRect(px, py, 33, 33, GOLD);
      if (board[x][y] == 'X') {
        tft.drawLine(px + 8, py + 8, px + 24, py + 24, CORAL);
        tft.drawLine(px + 24, py + 8, px + 8, py + 24, CORAL);
      } else if (board[x][y] == 'O') {
        tft.drawRect(px + 8, py + 8, 17, 17, AQUA);
        tft.drawRect(px + 9, py + 9, 15, 15, AQUA);
      }
    }
  }
}

void playTacGame() {
  if (playerTurn) {
    if (!pressedButtons) return;
    int cell = cursorY * 3 + cursorX;
    if (pressedButtons & LEFT_BUTTON) cell = (cell + 8) % 9;
    if (pressedButtons & RIGHT_BUTTON) cell = (cell + 1) % 9;
    cursorX = cell % 3;
    cursorY = cell / 3;
    if ((pressedButtons & ACTION_BUTTON) && board[cursorX][cursorY] == ' ') {
      board[cursorX][cursorY] = 'X';
      if (checkWin('X') || isBoardFull()) {
        drawBoard();
        delay(450);
        miniEnd(checkWin('X') ? MINI_TEXT("You win!") : MINI_TEXT("Draw"), 0, nullptr);
        return;
      }
      playerTurn = false;
      computerAt = millis() + 350;
    }
    drawBoard();
  } else if (reached(computerAt)) {
    int cell = tacticalCell('O');
    if (cell < 0) cell = tacticalCell('X');
    if (cell < 0) {
      int start = arcadeRandom(9);
      for (int i = 0; i < 9; ++i) {
        int candidate = (start + i) % 9;
        if (board[candidate % 3][candidate / 3] == ' ') { cell = candidate; break; }
      }
    }
    board[cell % 3][cell / 3] = 'O';
    if (checkWin('O') || isBoardFull()) {
      drawBoard();
      delay(450);
      miniEnd(checkWin('O') ? MINI_TEXT("Computer wins") : MINI_TEXT("Draw"), 0, nullptr);
      return;
    }
    playerTurn = true;
    drawBoard();
  }
}

// New games share one workspace. Only the selected game uses it.
struct MiniGameState {
  uint8_t data[156];
  uint8_t count, index, phase;
  uint8_t x, y, direction, first, second, cursor;
  uint16_t lights;
  unsigned long deadline;
  int position, velocity, obstacle, points;
};

MiniGameState mini;
unsigned long bestReaction = 0, miniHopBase;
bool hasBestReaction = false;
void miniHeader(MiniText title) {
  tft.fillScreen(INK);
  fillRect(0, 0, 128, FIELD_TOP - 2, PANEL);
  tft.drawLine(0, FIELD_TOP - 2, 127, FIELD_TOP - 2, AQUA);
  setTextColor(ST7735_WHITE);
  tft.setTextSize(1);
  setCursor(5, 5);
  tft.print(title);
}

void miniEnd(MiniText title, unsigned long value, MiniText units) {
  miniHeader(MINI_TEXT("Round complete"));
  fillRect(5, 44, 118, 68, PANEL);
  tft.drawLine(5, 44, 122, 44, AQUA);
  setTextColor(GOLD);
  setCursor(10, 54);
  tft.print(title);
  if (units) {
    setTextColor(ST7735_WHITE);
    setCursor(10, 73);
    printNumber(value);
    tft.print(units);
  }
  if (selectedGame < 5 && value > 0) {
    // Separate 16-bit records, away from the original single-byte score.
    int address = 16 + selectedGame * 2;
    uint16_t record = EEPROM.read(address) | (uint16_t(EEPROM.read(address + 1)) << 8);
    uint16_t result = value > 65534 ? 65534 : value;
    if (record == 65535 || result > record) {
      record = result;
      EEPROM.write(address, record & 255);
      EEPROM.write(address + 1, record >> 8);
    }
    setCursor(10, 91);
    setTextColor(AQUA);
    tft.print(MINI_TEXT("Best: "));
    printNumber(record);
  }
  delay(1400);
  toMenu();
}

uint8_t snakeFood() {
  uint8_t remaining = arcadeRandom(156 - mini.count);
  for (uint8_t cell = 0; cell < 156; ++cell) {
    uint8_t i = 0;
    while (i < mini.count && mini.data[i] != cell) ++i;
    if (i == mini.count && remaining-- == 0) return cell;
  }
  return 0;
}

void snakeTile(uint8_t cell, uint16_t color) {
  int x = 4 + cell % 12 * 10, y = 20 + cell / 12 * 10;
  fillRect(x, y, 9, 9, color);
  if (color == ST7735_YELLOW) fillRect(x + 3, y + 2, 2, 2, INK);
}

void drawSnake() {
  miniHeader(MINI_TEXT("Snake"));
  arcadeScore(0);
  tft.drawRect(3, 19, 122, 132, PANEL);
  for (uint8_t i = 0; i < mini.count; ++i) {
    snakeTile(mini.data[i], i == 0 ? ST7735_YELLOW : MINT);
  }
  snakeTile(mini.first, CORAL);
}

void playSnake(uint8_t pressed, bool due) {
  if (mini.phase == 0) {
    if (pressed & LEFT_BUTTON) { mini.direction = (mini.direction + 3) % 4; mini.phase = 1; }
    else if (pressed & RIGHT_BUTTON) { mini.direction = (mini.direction + 1) % 4; mini.phase = 1; }
  }
  if (!due) return;
  int x = mini.data[0] % 12, y = mini.data[0] / 12;
  if (mini.direction == 0) ++x;
  if (mini.direction == 1) ++y;
  if (mini.direction == 2) --x;
  if (mini.direction == 3) --y;
  if (x < 0 || x >= 12 || y < 0 || y >= 13) {
    miniEnd(MINI_TEXT("Snake: game over"), mini.count - 3, MINI_TEXT(" points"));
    return;
  }
  uint8_t head = y * 12 + x;
  bool grows = head == mini.first;
  uint8_t nextCount = mini.count + grows;
  for (uint8_t i = 0; i < nextCount - 1; ++i) {
    if (mini.data[i] == head) {
      miniEnd(MINI_TEXT("Snake: game over"), mini.count - 3, MINI_TEXT(" points"));
      return;
    }
  }
  if (!grows) snakeTile(mini.data[mini.count - 1], INK);
  snakeTile(mini.data[0], MINT);
  for (uint8_t i = nextCount - 1; i > 0; --i) mini.data[i] = mini.data[i - 1];
  mini.data[0] = head;
  mini.count = nextCount;
  if (mini.count == 156) { miniEnd(MINI_TEXT("Snake: you win"), 153, MINI_TEXT(" points")); return; }
  if (grows) {
    mini.first = snakeFood();
    snakeTile(mini.first, CORAL);
    arcadeScore(mini.count - 3);
  }
  snakeTile(head, ST7735_YELLOW);
  mini.phase = 0;
  mini.deadline = millis() + (mini.count < 15 ? 210 - mini.count * 7 : 105);
}

void dinoSprites(bool clear) {
  fillRect(16, 118 - mini.position, 10, 12, clear ? INK : MINT);
  fillRect(mini.obstacle, 116, 9, 14, clear ? INK : CORAL);
  if (!clear) {
    fillRect(22, 120 - mini.position, 2, 2, INK);
    fillRect(mini.obstacle + 2, 119, 5, 2, GOLD);
  }
}

void drawDino() {
  miniHeader(MINI_TEXT("Dino Runner"));
  arcadeScore(0);
  fillRect(0, 130, 128, 30, ROAD);
  tft.drawLine(0, 130, 127, 130, AQUA);
  setCursor(5, 145);
  tft.print(MINI_TEXT("A Jump"));
  dinoSprites(false);
}

void playDino(uint8_t pressed, bool due) {
  if ((pressed & ACTION_BUTTON) && mini.position == 0) mini.velocity = 11;
  if (!due) return;
  dinoSprites(true);
  if (mini.velocity || mini.position) {
    mini.position += mini.velocity;
    --mini.velocity;
    if (mini.position <= 0) mini.position = mini.velocity = 0;
  }
  mini.obstacle -= 3 + (mini.points < 12 ? mini.points / 3 : 4);
  if (mini.obstacle < 26 && mini.obstacle + 9 > 16 && mini.position < 14) {
    miniEnd(MINI_TEXT("Dino: game over"), mini.points, MINI_TEXT(" points"));
    return;
  }
  if (mini.obstacle <= -9) {
    if (mini.points < 32767) ++mini.points;
    mini.obstacle = arcadeRandom(128, 160);
    arcadeScore(mini.points);
  }
  mini.deadline = millis() + 34;
  dinoSprites(false);
}

void drawSimon(int lit, MiniText prompt) {
  miniHeader(MINI_TEXT("Simon Says"));
  setCursor(4, 28);
  tft.print(prompt);
  const uint16_t colors[] = {CORAL, MINT, AQUA};
  for (uint8_t i = 0; i < 3; ++i) {
    int x = 5 + i * 41;
    tft.drawRect(x, 63, 36, 36, colors[i]);
    fillRect(x + 2, 65, 32, 32, lit == i ? colors[i] : PANEL);
    if (lit == i) tft.drawRect(x + 6, 69, 24, 24, ST7735_WHITE);
    setCursor(x + 14, 108);
    tft.print(i == 0 ? MINI_TEXT("L") : i == 1 ? MINI_TEXT("A") : MINI_TEXT("R"));
  }
}

void playSimon(uint8_t pressed, bool due) {
  if (mini.phase == 2) {
    if (!pressed) return;
    uint8_t expected = 1 << mini.data[mini.index];
    if (pressed != expected) { miniEnd(MINI_TEXT("Simon: game over"), mini.count - 1, MINI_TEXT(" rounds")); return; }
    if (++mini.index == mini.count) {
      if (mini.count == 24) { miniEnd(MINI_TEXT("Simon: you win"), 24, MINI_TEXT(" rounds")); return; }
      mini.data[mini.count++] = arcadeRandom(3);
      mini.index = mini.phase = 0;
      mini.deadline = millis() + 650;
      drawSimon(-1, MINI_TEXT("Correct!"));
    } else {
      drawSimon(mini.data[mini.index - 1], MINI_TEXT("Your turn"));
    }
    return;
  }
  if (!due) return;
  if (mini.phase == 0) {
    drawSimon(mini.data[mini.index], MINI_TEXT("Watch"));
    mini.phase = 1;
    mini.deadline = millis() + 370;
  } else if (++mini.index == mini.count) {
    mini.phase = 2;
    mini.index = 0;
    drawSimon(-1, MINI_TEXT("Your turn"));
  } else {
    mini.phase = 0;
    mini.deadline = millis() + 190;
    drawSimon(-1, MINI_TEXT("Watch"));
  }
}

// Lane phase, spacing and speed share the mini-game workspace.
int roadCar(int lane,int car) {
  return (mini.data[lane]+car*mini.data[8+lane])%12;
}

void newRoadLane(int lane) {
  mini.data[lane]=arcadeRandom(12);
  mini.data[8+lane]=arcadeRandom(4,9);
  mini.data[16+lane]=arcadeRandom(1,4);
}

void drawFrogger() {
  miniHeader(MINI_TEXT("Crossy Road"));
  arcadeScore(mini.points);
  for(int lane=1;lane<=6;++lane){
    int y=29+18*(lane-1);
    bool road=mini.data[16+lane]!=0;
    fillRect(4,y,120,18,road?ROAD:PANEL);
    if(!road){tft.drawLine(4,y+8,123,y+8,MINT);continue;}
    for(int x=8;x<120;x+=16)tft.drawLine(x,y+16,x+6,y+16,PANEL);
    for(int car=0;car<2;++car)for(int part=0;part<=car;++part){
      int x=4+10*((roadCar(lane,car)+part)%12);
      fillRect(x,y+4,10,9,car?GOLD:CORAL);
      if(!part)fillRect(x+3,y+6,5,4,INK);
    }
  }
  int x=5+mini.x*10;
  fillRect(x,105,8,10,ST7735_YELLOW);
  fillRect(x+4,105,4,4,GOLD);
  setCursor(5,145);tft.print(MINI_TEXT("L/R Dodge   A Hop"));
}

bool roadHit(int lane) {
  if(!mini.data[16+lane])return false;
  for(int car=0;car<2;++car){
    int x=roadCar(lane,car);
    if(mini.x==x || (car && mini.x==(x+1)%12))return true;
  }
  return false;
}

void playFrogger(uint8_t pressed, bool due) {
  if(!pressed && !due)return;
  if((pressed&LEFT_BUTTON) && mini.x>0)--mini.x;
  if((pressed&RIGHT_BUTTON) && mini.x<11)++mini.x;
  bool hit=roadHit(5);
  if(!hit && (pressed&ACTION_BUTTON) && reached(miniHopBase)){
    miniHopBase=millis()+200;
    hit=roadHit(4);
    if(!hit){
      if(mini.points<32767)++mini.points;
      for(int i=6;i>1;--i){
        mini.data[i]=mini.data[i-1];
        mini.data[8+i]=mini.data[7+i];
        mini.data[16+i]=mini.data[15+i];
      }
      newRoadLane(1);
      if(++mini.count==6){mini.count=0;mini.data[17]=0;}
    }
  }
  if(due && !hit){
    if(++mini.index==6)mini.index=0;
    for(int i=1;i<=6;++i){
      int speed=mini.data[16+i];
      if(speed && mini.index%speed==0)mini.data[i]=(mini.data[i]+1)%12;
    }
    mini.deadline=millis()+(mini.points<40?330-2*mini.points:250);
    hit=roadHit(5);
  }
  if(hit){miniEnd(MINI_TEXT("Traffic hit!"),mini.points,MINI_TEXT(" lanes"));return;}
  drawFrogger();
}

void drawMemory() {
  miniHeader(MINI_TEXT("Memory Match"));
  setCursor(4, 20);
  tft.print(MINI_TEXT("Pairs: "));
  printNumber(mini.count);
  tft.print(MINI_TEXT("/6"));
  for (uint8_t i = 0; i < 12; ++i) {
    int x = 6 + i % 4 * 30, y = 39 + i / 4 * 34;
    bool matched = mini.lights & (1u << i);
    bool visible = matched || i == mini.first || i == mini.second;
    fillRect(x, y, 26, 28, PANEL);
    tft.drawRect(x, y, 26, 28, i == mini.cursor ? GOLD : matched ? MINT : AQUA);
    setTextColor(matched ? ST7735_GREEN : ST7735_WHITE);
    setCursor(x + 10, y + 10);
    if (visible) printNumber((mini.data[i] + 1));
    else tft.print(MINI_TEXT("?"));
  }
}

void playMemory(uint8_t pressed, bool due) {
  if (mini.second != 255) {
    if (!due) return;
    mini.first = mini.second = 255;
    drawMemory();
    return;
  }
  if (pressed & LEFT_BUTTON) mini.cursor = (mini.cursor + 11) % 12;
  if (pressed & RIGHT_BUTTON) mini.cursor = (mini.cursor + 1) % 12;
  if ((pressed & ACTION_BUTTON) && !(mini.lights & (1u << mini.cursor)) && mini.cursor != mini.first) {
    if (mini.first == 255) {
      mini.first = mini.cursor;
    } else {
      if (mini.points < 32767) ++mini.points;
      if (mini.data[mini.first] == mini.data[mini.cursor]) {
        mini.lights |= (1u << mini.first) | (1u << mini.cursor);
        ++mini.count;
        mini.first = 255;
        if (mini.lights == 0xFFF) { miniEnd(MINI_TEXT("Memory: you win"), mini.points, MINI_TEXT(" attempts")); return; }
      } else {
        mini.second = mini.cursor;
        mini.deadline = millis() + 850;
      }
    }
  }
  if (pressed) drawMemory();
}

uint16_t lightPattern(uint8_t i) {
  uint16_t mask = 1u << i;
  if (i % 3 > 0) mask |= 1u << (i - 1);
  if (i % 3 < 2) mask |= 1u << (i + 1);
  if (i >= 3) mask |= 1u << (i - 3);
  if (i < 6) mask |= 1u << (i + 3);
  return mask;
}

const int LIGHTS_MOVE_LIMIT = 15;

void drawLights() {
  miniHeader(MINI_TEXT("Lights Out"));
  setCursor(4, 20);
  tft.print(MINI_TEXT("Moves left: "));
  printNumber((LIGHTS_MOVE_LIMIT - mini.points));
  for (uint8_t i = 0; i < 9; ++i) {
    int x = 13 + i % 3 * 35, y = 40 + i / 3 * 35;
    fillRect(x + 3, y + 3, 25, 25, (mini.lights & (1u << i)) ? ST7735_GREEN : PANEL);
    tft.drawRect(x, y, 31, 31, i == mini.cursor ? ST7735_YELLOW : AQUA);
  }
}

void playLights(uint8_t pressed) {
  if (pressed & LEFT_BUTTON) mini.cursor = (mini.cursor + 8) % 9;
  if (pressed & RIGHT_BUTTON) mini.cursor = (mini.cursor + 1) % 9;
  if (pressed & ACTION_BUTTON) {
    ++mini.points;
    mini.lights ^= lightPattern(mini.cursor);
    if (!mini.lights) { miniEnd(MINI_TEXT("Lights: you win"), mini.points, MINI_TEXT(" moves")); return; }
    if (mini.points == LIGHTS_MOVE_LIMIT) {
      miniEnd(MINI_TEXT("Out of moves!"), mini.points, MINI_TEXT(" moves"));
      return;
    }
  }
  if (pressed) drawLights();
}

void drawReaction(MiniText prompt, uint16_t color) {
  miniHeader(MINI_TEXT("Reaction Timer"));
  tft.drawRect(9, 45, 110, 76, PANEL);
  fillRect(12, 48, 104, 70, color);
  setCursor(38, 78);
  setTextColor(ST7735_BLACK);
  tft.print(color == ST7735_GREEN ? MINI_TEXT("GO!") : MINI_TEXT("WAIT"));
  setTextColor(ST7735_WHITE);
  setCursor(12, 128);
  tft.print(prompt);
}

void playReaction(uint8_t pressed, bool due) {
  if (pressed & ACTION_BUTTON) {
    if (mini.phase == 0) {
      drawReaction(MINI_TEXT("Too soon!"), ST7735_RED);
      delay(1000);
      toMenu();
    } else {
      unsigned long reaction = millis() - mini.deadline;
      if (!hasBestReaction || reaction < bestReaction) bestReaction = reaction;
      hasBestReaction = true;
      miniHeader(MINI_TEXT("Reaction time"));
      setCursor(4, 28);
      printNumber(reaction);
      tft.print(MINI_TEXT(" ms"));
      setCursor(4, 44);
      tft.print(MINI_TEXT("Best: "));
      printNumber(bestReaction);
      tft.print(MINI_TEXT(" ms"));
      delay(1400);
      toMenu();
    }
  } else if (mini.phase == 0 && due) {
    drawReaction(MINI_TEXT("Press action!"), ST7735_GREEN);
    mini.phase = 1;
    mini.deadline = millis();
  }
}

uint16_t rows[16];
const uint16_t shapes[] = {0x00F0,0x0066,0x0072,0x0036,0x0063,0x0071,0x0074};
uint16_t shape;
const uint8_t stackHeight=16;

void tile(int x,int y,uint16_t c) {
  fillRect(30+x*7,24+y*7,6,6,c);
}
void grid() {
  fillRect(29,23,71,113,INK);
  for(int y=0;y<16;++y)
    for(int x=0;x<10;++x)if(rows[y]&(1u<<x))tile(x,y,AQUA);
}
bool fits(uint16_t mask,int x,int y) {
  for(int i=0;i<16;++i)if(mask&(1u<<i)){
    int a=x+i%4,b=y+i/4;
    if(a<0 || a>=10 || b>=16 || b<0 || (rows[b]&(1u<<a)))return false;
  }
  return true;
}
void activeTiles(uint16_t color) {
  if(selectedGame==13){
    for(int i=0;i<mini.count;++i)tile(mini.position+i,15-mini.points,color);
  }else for(int i=0;i<16;++i)if(shape&(1u<<i))tile(mini.position+i%4,mini.y+i/4,color);
}
void spawnPiece() {
  shape=shapes[arcadeRandom(7)];
  mini.position=3;
  mini.y=0;
}
void startBlocks() {
  for(auto &row:rows)row=0;
  miniHeader(selectedGame==13?MINI_TEXT("Stacker"):MINI_TEXT("Tetris"));
  tft.drawRect(28,22,73,115,PANEL);
  setCursor(5,145);
  if(selectedGame==13){
    tft.print(MINI_TEXT("A Drop"));
    mini.count=4;
  }else{
    tft.print(MINI_TEXT("L/R Move  A Rotate"));
    spawnPiece();
  }
  activeTiles(GOLD);
}
void playBlocks(uint8_t pressed,bool due) {
  if(!pressed && !due)return;
  activeTiles(INK);
  if(selectedGame==13){
    int y=15-mini.points;
    if(pressed&ACTION_BUTTON){
      uint16_t mask=((1u<<mini.count)-1)<<mini.position;
      if(y<15)mask &= rows[y+1];
      if(!mask){miniEnd(MINI_TEXT("Stack missed"),mini.points,nullptr);return;}
      rows[y]=mask;
      if(++mini.points==stackHeight){miniEnd(MINI_TEXT("Stack complete!"),mini.points,nullptr);return;}
      mini.count=0;
      int first=0;
      while(!(mask&(1u<<first)))++first;
      for(;mask;mask>>=1)mini.count+=mask&1;
      mini.position=first;
      grid();
    }else if(due){
      if(mini.position==0)mini.velocity=1;
      if(mini.position==10-mini.count)mini.velocity=-1;
      mini.position+=mini.velocity;
    }
    if(due)mini.deadline=millis()+170-6*mini.points;
  }else{
    if(pressed&(LEFT_BUTTON|RIGHT_BUTTON)){
      int x=mini.position+steer();
      if(fits(shape,x,mini.y))mini.position=x;
    }
    if((pressed&ACTION_BUTTON) && shape!=0x0066){
      uint16_t r=0;
      for(int i=0;i<16;++i)if(shape&(1u<<i))r|=1u<<(i%4*4+3-i/4);
      for(int i=0;i<5;++i){
        int d=(i+1)/2*(i%2?1:-1);
        if(fits(r,mini.position+d,mini.y)){shape=r;mini.position+=d;break;}
      }
    }
    if(due){
      if(fits(shape,mini.position,mini.y+1))++mini.y;
      else{
        for(int i=0;i<16;++i)if(shape&(1u<<i))rows[mini.y+i/4]|=1u<<(mini.position+i%4);
        for(int y=15;y>=0;--y)if(rows[y]==1023){
          for(int j=y;j>0;--j)rows[j]=rows[j-1];
          rows[0]=0;++y;++mini.points;
        }
        grid();
        spawnPiece();
        if(!fits(shape,mini.position,mini.y)){miniEnd(MINI_TEXT("Stack reached top"),mini.points,MINI_TEXT(" lines"));return;}
      }
      mini.deadline=millis()+(mini.points<20?580-18*mini.points:220);
    }
  }
  activeTiles(GOLD);
}

// Nine columns, eleven rows. A set bit represents a wall.
const uint16_t maze[] = {511,257,325,257,341,257,325,257,341,257,511};
int mazeStep(int p,int dir) {
  int n=p+(dir==0?1:dir==1?9:dir==2?-1:-9);
  return maze[n/9]&(1u<<(n%9))?p:n;
}
void mazeTile(int p) {
  int x=p%9,y=p/9;
  uint16_t bit=1u<<x;
  fillRect(19+x*10,25+y*10,10,10,maze[y]&bit?PANEL:INK);
  if(rows[y]&bit)fillRect(23+x*10,29+y*10,2,2,ST7735_WHITE);
}
void mazeActors() {
  int x=20+mini.x%9*10,y=26+mini.x/9*10;
  fillRect(x+1,y,6,8,GOLD);
  fillRect(x,y+1,8,6,GOLD);
  fillRect(x+2+(mini.direction==0?3:mini.direction==2?-2:0),
               y+2+(mini.direction==1?3:mini.direction==3?-2:0),3,3,INK);
  x=20+mini.y%9*10;y=26+mini.y/9*10;
  fillRect(x,y+1,8,7,CORAL);
  fillRect(x+1,y+3,2,2,ST7735_WHITE);
  fillRect(x+5,y+3,2,2,ST7735_WHITE);
}
void startMaze() {
  miniHeader(MINI_TEXT("Pac-Man"));
  mini.x=10;mini.y=88;
  for(int i=0;i<11;++i)rows[i]=511^maze[i];
  rows[1]&=~2u;
  for(int p=0;p<99;++p){mazeTile(p);if(rows[p/9]&(1u<<(p%9)))++mini.count;}
  setCursor(4,145);tft.print(MINI_TEXT("L/R Turn  A Reverse"));
  mazeActors();
}
void playMaze(uint8_t pressed,bool due) {
  if(pressed)mini.first=(mini.direction+((pressed&ACTION_BUTTON)?2:pressed&LEFT_BUTTON?3:1))%4;
  if(!due)return;
  mazeTile(mini.x);mazeTile(mini.y);
  int p=mazeStep(mini.x,mini.first);
  if(p!=mini.x)mini.direction=mini.first;
  else p=mazeStep(mini.x,mini.direction);
  bool caught=p==mini.y;
  mini.x=p;
  uint16_t bit=1u<<(p%9);
  if(rows[p/9]&bit){rows[p/9]&=~bit;--mini.count;++mini.points;}
  if(++mini.index%2==0){
    int best=99, dest=mini.y;
    for(int i=0;i<4;++i){
      int n=mazeStep(mini.y,(mini.index/2+i)%4);
      int d=abs(n/9-p/9)+abs(n%9-p%9);
      if(n!=mini.y && d<best){best=d;dest=n;}
    }
    mini.y=dest;
  }
  if(caught || mini.x==mini.y || !mini.count){
    miniEnd(mini.count?MINI_TEXT("Ghost got you"):MINI_TEXT("Maze cleared!"),mini.points,nullptr);
    return;
  }
  mazeActors();
  mini.deadline=millis()+220;
}

void resetMiniGame() {
  mini = MiniGameState{};
  mini.deadline = millis() + 500;
  switch (selectedGame) {
    case 6:
      mini.count = 3;
      mini.data[0] = 77; mini.data[1] = 76; mini.data[2] = 75;
      mini.first = snakeFood();
      drawSnake();
      break;
    case 7:
      mini.obstacle = 128;
      drawDino();
      break;
    case 8:
      mini.count = 1;
      mini.data[0] = arcadeRandom(3);
      drawSimon(-1, MINI_TEXT("Get ready"));
      break;
    case 9:
      mini.x=5; miniHopBase=millis();
      for(int i=1;i<=4;++i)newRoadLane(i);
      drawFrogger();
      break;
    case 10:
      mini.first = mini.second = 255;
      for (uint8_t i = 0; i < 12; ++i) mini.data[i] = i / 2;
      for (int i = 11; i > 0; --i) {
        uint8_t j = arcadeRandom(i + 1), value = mini.data[i];
        mini.data[i] = mini.data[j]; mini.data[j] = value;
      }
      drawMemory();
      break;
    case 11:
      for (uint8_t i = 0; i < 5; ++i) mini.lights ^= lightPattern(arcadeRandom(9));
      if (!mini.lights) mini.lights = lightPattern(4);
      drawLights();
      break;
    case 13: case 14: startBlocks(); break;
    case 15: startMaze(); break;
    case 12:
      drawReaction(MINI_TEXT("Wait for green"), ST7735_RED);
      mini.deadline = millis() + arcadeRandom(1400, 4100);
      break;
  }
}

void playMiniGame() {
  uint8_t pressed = pressedButtons;
  bool due = reached(mini.deadline);
  switch (selectedGame) {
    case 6: playSnake(pressed, due); break;
    case 7: playDino(pressed, due); break;
    case 8: playSimon(pressed, due); break;
    case 9: playFrogger(pressed, due); break;
    case 10: playMemory(pressed, due); break;
    case 11: playLights(pressed); break;
    case 13: case 14: playBlocks(pressed,due); break;
    case 15: playMaze(pressed,due); break;
    case 12: playReaction(pressed, due); break;
  }
  delay(15);
}
