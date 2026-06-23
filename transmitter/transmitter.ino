#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <MD_MAX72xx.h>
#include <SPI.h>

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES   1
#define CS_PIN        5
#define DATA_PIN      23
#define CLK_PIN       18

MD_MAX72XX mx = MD_MAX72XX(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);

// ── Snake settings ────────────────────────────────────
#define GRID_SIZE   8
#define MAX_LENGTH  64
#define GAME_SPEED  300   // ms per step (lower = faster)

// ── Snake state ───────────────────────────────────────
struct Point { int x, y; };

Point snake[MAX_LENGTH];
int   snakeLen  = 3;
int   dirX      = 1;   // starts moving right
int   dirY      = 0;
Point food;
bool  gameOver  = false;
bool  restart   = false;

// ── Input from joystick ───────────────────────────────
volatile int8_t inputDX = 0;
volatile int8_t inputDY = 0;
volatile bool   newInput = false;
volatile bool   swPressed = false;

typedef struct {
  int8_t dx;
  int8_t dy;
} JoyPacket;

// ── ESP-NOW callback ──────────────────────────────────
void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (len != sizeof(JoyPacket)) return;
  JoyPacket *p = (JoyPacket *)data;

  // dx=0 dy=0 means SW pressed = restart
  if (p->dx == 0 && p->dy == 0) {
    swPressed = true;
    return;
  }

  inputDX  = p->dx;
  inputDY  = p->dy;
  newInput = true;
}

// ── Place food at random empty cell ──────────────────
void placeFood() {
  bool onSnake;
  do {
    onSnake  = false;
    food.x   = random(0, GRID_SIZE);
    food.y   = random(0, GRID_SIZE);
    for (int i = 0; i < snakeLen; i++)
      if (snake[i].x == food.x && snake[i].y == food.y)
        onSnake = true;
  } while (onSnake);
}

// ── Draw everything on matrix ─────────────────────────
void drawGame() {
  mx.clear();
  // Draw snake
  for (int i = 0; i < snakeLen; i++)
    mx.setPoint(snake[i].y, snake[i].x, true);
  // Draw food (always on)
  mx.setPoint(food.y, food.x, true);
}

// ── Game over animation ───────────────────────────────
void gameOverAnim() {
  Serial.printf("Game Over! Score: %d\n", snakeLen - 3);
  // Flash all LEDs 3 times
  for (int i = 0; i < 3; i++) {
    mx.clear();
    for (int r = 0; r < 8; r++)
      for (int c = 0; c < 8; c++)
        mx.setPoint(r, c, true);
    delay(300);
    mx.clear();
    delay(300);
  }
  // Show score as binary on top row
  int score = snakeLen - 3;
  mx.clear();
  for (int b = 0; b < 8; b++)
    if (score & (1 << b))
      mx.setPoint(0, b, true);
  delay(2000);
}

// ── Init / restart game ───────────────────────────────
void initGame() {
  snakeLen = 3;
  dirX     = 1;
  dirY     = 0;
  gameOver = false;
  restart  = false;
  swPressed = false;
  inputDX  = 0;
  inputDY  = 0;

  // Place snake in center going right
  snake[0] = {4, 3};
  snake[1] = {3, 3};
  snake[2] = {2, 3};

  placeFood();
  drawGame();
  Serial.println("Game started! SW button = restart");
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  randomSeed(analogRead(0));

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(200);
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  Serial.print("RX MAC: ");
  Serial.println(WiFi.macAddress());

  // Init matrix
  mx.begin();
  mx.clear();
  mx.control(MD_MAX72XX::INTENSITY, 5);

  // Startup animation
  for (int r = 0; r < 8; r++) {
    for (int c = 0; c < 8; c++) {
      mx.clear();
      mx.setPoint(r, c, true);
      delay(10);
    }
  }
  mx.clear();

  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init FAILED");
    while (true);
  }
  esp_now_register_recv_cb(onReceive);

  initGame();
}

void loop() {
  // Restart request from SW button
  if (swPressed) {
    gameOverAnim();
    initGame();
    return;
  }

  if (gameOver) return;

  // Apply direction input (prevent reversing)
  if (newInput) {
    newInput = false;
    // Prevent 180° reverse
    if (!(inputDX == -dirX && inputDY == -dirY)) {
      dirX = inputDX;
      dirY = inputDY;
    }
  }

  // ── Move snake ──
  // Shift body
  for (int i = snakeLen - 1; i > 0; i--)
    snake[i] = snake[i - 1];

  // Move head
  snake[0].x += dirX;
  snake[0].y += dirY;

  // ── Wall collision ──
  if (snake[0].x < 0 || snake[0].x >= GRID_SIZE ||
      snake[0].y < 0 || snake[0].y >= GRID_SIZE) {
    gameOver = true;
    gameOverAnim();
    initGame();
    return;
  }

  // ── Self collision ──
  for (int i = 1; i < snakeLen; i++) {
    if (snake[0].x == snake[i].x && snake[0].y == snake[i].y) {
      gameOver = true;
      gameOverAnim();
      initGame();
      return;
    }
  }

  // ── Eat food ──
  if (snake[0].x == food.x && snake[0].y == food.y) {
    snakeLen++;
    Serial.printf("Food eaten! Length: %d\n", snakeLen);
    placeFood();
  }

  drawGame();
  delay(GAME_SPEED);
}