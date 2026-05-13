#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define P1_UP 2
#define P1_DOWN 3
#define P2_UP 4
#define P2_DOWN 5
#define BUZZER_PIN 6

#define P1_RED 7
#define P1_YELLOW 8
#define P1_GREEN 9

#define P2_RED 10
#define P2_YELLOW 11
#define P2_GREEN 12

#define TOP_BAR_Y 9
#define BOTTOM_BAR_Y 63

#define WIN_SCORE 5

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

int paddleHeight = 16;
int paddleWidth = 3;

int p1X = 2;
int p2X = SCREEN_WIDTH - 5;

int p1Y = 24;
int p2Y = 24;

float ballX = 64;
float ballY = 32;
int ballSize = 3;

float ballDirX = 1.0;
float ballDirY = 0.0;

float ballSpeed = 2.0;
const float START_BALL_SPEED = 2.0;
const float MAX_BALL_SPEED = 6.0;
const float SPEED_INCREMENT = 0.20;

int p1Score = 0;
int p2Score = 0;

bool gameStarted = false;

unsigned long lastUpdate = 0;
const unsigned long gameSpeed = 35;

int roundNumber = 1;
float roundMaxSpeed = START_BALL_SPEED;

float clampValue(float value, float minValue, float maxValue)
{
  if (value < minValue)
  {
    return minValue;
  }

  if (value > maxValue)
  {
    return maxValue;
  }

  return value;
}

void updateRoundMaxSpeed()
{
  if (ballSpeed > roundMaxSpeed)
  {
    roundMaxSpeed = ballSpeed;
  }
}

void resetSpeedLog()
{
  roundMaxSpeed = START_BALL_SPEED;
}

void printRoundResult(int playerWhoScored)
{
  Serial.print("RUNDA ");
  Serial.print(roundNumber);
  Serial.print(" : P");
  Serial.println(playerWhoScored);

  Serial.print("viteza: ");
  Serial.print(START_BALL_SPEED, 2);
  Serial.print(" - ");
  Serial.println(roundMaxSpeed, 2);

  Serial.println();

  roundNumber++;
}

void beep(int freq, int duration)
{
  tone(BUZZER_PIN, freq);
  delay(duration);
  noTone(BUZZER_PIN);
}

void setP1LED(bool red, bool yellow, bool green)
{
  digitalWrite(P1_RED, red);
  digitalWrite(P1_YELLOW, yellow);
  digitalWrite(P1_GREEN, green);
}

void setP2LED(bool red, bool yellow, bool green)
{
  digitalWrite(P2_RED, red);
  digitalWrite(P2_YELLOW, yellow);
  digitalWrite(P2_GREEN, green);
}

void allLEDOff()
{
  setP1LED(false, false, false);
  setP2LED(false, false, false);
}

void normalGameLED()
{
  setP1LED(false, true, false);
  setP2LED(false, true, false);
}

bool anyButtonPressed()
{
  return digitalRead(P1_UP) == LOW ||
         digitalRead(P1_DOWN) == LOW ||
         digitalRead(P2_UP) == LOW ||
         digitalRead(P2_DOWN) == LOW;
}

void normalizeBallDirection()
{
  float length = sqrt(ballDirX * ballDirX + ballDirY * ballDirY);

  if (length == 0)
  {
    ballDirX = 1.0;
    ballDirY = 0.0;
    return;
  }

  ballDirX = ballDirX / length;
  ballDirY = ballDirY / length;
}

void increaseBallSpeed()
{
  if (ballSpeed < MAX_BALL_SPEED)
  {
    ballSpeed += SPEED_INCREMENT;
  }

  if (ballSpeed > MAX_BALL_SPEED)
  {
    ballSpeed = MAX_BALL_SPEED;
  }

  updateRoundMaxSpeed();
}

void readPaddles()
{
  bool p1UpPressed = digitalRead(P1_UP) == LOW;
  bool p1DownPressed = digitalRead(P1_DOWN) == LOW;
  bool p2UpPressed = digitalRead(P2_UP) == LOW;
  bool p2DownPressed = digitalRead(P2_DOWN) == LOW;

  if (p1UpPressed && p1Y > TOP_BAR_Y + 2)
  {
    p1Y -= 2;
  }

  if (p1DownPressed && p1Y + paddleHeight < BOTTOM_BAR_Y)
  {
    p1Y += 2;
  }

  if (p2UpPressed && p2Y > TOP_BAR_Y + 2)
  {
    p2Y -= 2;
  }

  if (p2DownPressed && p2Y + paddleHeight < BOTTOM_BAR_Y)
  {
    p2Y += 2;
  }
}

void drawTopInfo()
{
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.print(p1Score);
  display.print("-");
  display.print(p2Score);

  display.setCursor(68, 0);
  display.print("viteza:");
  display.print(ballSpeed, 1);
}

void drawGame()
{
  display.clearDisplay();

  drawTopInfo();

  display.drawLine(0, TOP_BAR_Y, SCREEN_WIDTH, TOP_BAR_Y, SSD1306_WHITE);
  display.drawLine(0, BOTTOM_BAR_Y, SCREEN_WIDTH, BOTTOM_BAR_Y, SSD1306_WHITE);

  display.fillRect(p1X, p1Y, paddleWidth, paddleHeight, SSD1306_WHITE);
  display.fillRect(p2X, p2Y, paddleWidth, paddleHeight, SSD1306_WHITE);

  display.fillRect((int)ballX, (int)ballY, ballSize, ballSize, SSD1306_WHITE);

  display.display();
}

void drawStartScreen()
{
  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(35, 15);
  display.println("PONG");

  display.setTextSize(1);
  display.setCursor(18, 42);
  display.println("Apasa un buton");

  display.display();

  allLEDOff();
}

void drawCountdownGameScreen()
{
  display.clearDisplay();

  drawTopInfo();

  display.drawLine(0, TOP_BAR_Y, SCREEN_WIDTH, TOP_BAR_Y, SSD1306_WHITE);
  display.drawLine(0, BOTTOM_BAR_Y, SCREEN_WIDTH, BOTTOM_BAR_Y, SSD1306_WHITE);

  display.fillRect(p1X, p1Y, paddleWidth, paddleHeight, SSD1306_WHITE);
  display.fillRect(p2X, p2Y, paddleWidth, paddleHeight, SSD1306_WHITE);

  display.fillRect((int)ballX, (int)ballY, ballSize, ballSize, SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(35, 14);
  display.println("Pregatiti?");

  display.display();
}

void drawWinScreen(int winner)
{
  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(2);

  if (winner == 1)
  {
    display.setCursor(25, 20);
    display.println("P1 WINS");
  }
  else
  {
    display.setCursor(25, 20);
    display.println("P2 WINS");
  }

  display.setTextSize(1);
  display.setCursor(40, 45);
  display.print(p1Score);
  display.print(" - ");
  display.print(p2Score);

  display.display();
}

void resetBallRandom()
{
  ballX = SCREEN_WIDTH / 2;
  ballY = SCREEN_HEIGHT / 2;

  int direction = random(0, 2);

  if (direction == 0)
  {
    ballDirX = -1.0;
  }
  else
  {
    ballDirX = 1.0;
  }

  ballDirY = 0.0;
  ballSpeed = START_BALL_SPEED;
  resetSpeedLog();
}

void resetBallToDirection(int direction)
{
  ballX = SCREEN_WIDTH / 2;
  ballY = SCREEN_HEIGHT / 2;

  ballDirX = direction;
  ballDirY = 0.0;

  ballSpeed = START_BALL_SPEED;
  resetSpeedLog();
}

void resetGame()
{
  p1Y = 24;
  p2Y = 24;

  p1Score = 0;
  p2Score = 0;

  gameStarted = false;
  roundNumber = 1;

  resetBallRandom();
}

void countdownPhaseRed()
{
  unsigned long startTime = millis();

  setP1LED(true, false, false);
  setP2LED(true, false, false);
  beep(700, 80);

  while (millis() - startTime < 2000)
  {
    readPaddles();
    drawCountdownGameScreen();
    delay(35);
  }
}

void countdownPhaseYellow()
{
  unsigned long startTime = millis();

  setP1LED(false, true, false);
  setP2LED(false, true, false);
  beep(1000, 80);

  while (millis() - startTime < 2000)
  {
    readPaddles();
    drawCountdownGameScreen();
    delay(35);
  }
}

void countdownPhaseGreenBlink()
{
  unsigned long startTime = millis();
  unsigned long lastBlink = 0;
  bool ledState = false;

  beep(1500, 120);

  while (millis() - startTime < 2000)
  {
    if (millis() - lastBlink >= 200)
    {
      lastBlink = millis();
      ledState = !ledState;

      setP1LED(false, false, ledState);
      setP2LED(false, false, ledState);
    }

    readPaddles();
    drawCountdownGameScreen();
    delay(35);
  }

  normalGameLED();
}

void startCountdown()
{
  Serial.println("PONG GAME STARTED");
  Serial.println();

  resetBallRandom();

  countdownPhaseRed();
  countdownPhaseYellow();
  countdownPhaseGreenBlink();
}

void goalFlash(int playerWhoScored)
{
  unsigned long startTime = millis();
  bool ledState = false;
  unsigned long lastBlink = 0;

  while (millis() - startTime < 2000)
  {
    drawGame();

    if (millis() - lastBlink >= 200)
    {
      lastBlink = millis();
      ledState = !ledState;

      if (playerWhoScored == 1)
      {
        setP1LED(false, false, ledState);
        setP2LED(ledState, false, false);
      }
      else
      {
        setP1LED(ledState, false, false);
        setP2LED(false, false, ledState);
      }
    }

    delay(35);
  }

  normalGameLED();
}

void winLEDAnimation(int winner)
{
  unsigned long startTime = millis();

  bool winnerGreenState = false;
  bool loserRedState = false;

  unsigned long lastGreenBlink = 0;
  unsigned long lastRedBlink = 0;

  while (millis() - startTime < 5000)
  {
    if (millis() - lastGreenBlink >= 150)
    {
      lastGreenBlink = millis();
      winnerGreenState = !winnerGreenState;
    }

    if (millis() - lastRedBlink >= 500)
    {
      lastRedBlink = millis();
      loserRedState = !loserRedState;
    }

    if (winner == 1)
    {
      setP1LED(false, false, winnerGreenState);
      setP2LED(loserRedState, false, false);
    }
    else
    {
      setP1LED(loserRedState, false, false);
      setP2LED(false, false, winnerGreenState);
    }

    delay(25);
  }

  allLEDOff();
}

void handleWin()
{
  if (p1Score >= WIN_SCORE)
  {
    drawWinScreen(1);

    Serial.println("P1 WINS");
    Serial.println();

    beep(1500, 150);
    delay(150);
    beep(1800, 150);
    delay(150);
    beep(2200, 250);

    winLEDAnimation(1);

    resetGame();
    drawStartScreen();
  }

  if (p2Score >= WIN_SCORE)
  {
    drawWinScreen(2);

    Serial.println("P2 WINS");
    Serial.println();

    beep(1500, 150);
    delay(150);
    beep(1800, 150);
    delay(150);
    beep(2200, 250);

    winLEDAnimation(2);

    resetGame();
    drawStartScreen();
  }
}

void checkWallCollision()
{
  if (ballY <= TOP_BAR_Y + 1)
  {
    ballY = TOP_BAR_Y + 1;
    ballDirY = -ballDirY;

    increaseBallSpeed();
  }

  if (ballY + ballSize >= BOTTOM_BAR_Y)
  {
    ballY = BOTTOM_BAR_Y - ballSize;
    ballDirY = -ballDirY;

    increaseBallSpeed();
  }
}

void checkPaddleCollision(bool isPaddle1)
{
  int paddleX;
  int paddleY;

  if (isPaddle1)
  {
    paddleX = p1X;
    paddleY = p1Y;
  }
  else
  {
    paddleX = p2X;
    paddleY = p2Y;
  }

  int paddleMinX = paddleX;
  int paddleMaxX = paddleX + paddleWidth;
  int paddleMinY = paddleY;
  int paddleMaxY = paddleY + paddleHeight;

  int ballMinX = (int)ballX;
  int ballMaxX = (int)ballX + ballSize;
  int ballMinY = (int)ballY;
  int ballMaxY = (int)ballY + ballSize;

  bool collision = ballMaxX >= paddleMinX &&
                   ballMinX <= paddleMaxX &&
                   ballMaxY >= paddleMinY &&
                   ballMinY <= paddleMaxY;

  if (!collision)
  {
    return;
  }

  if (isPaddle1 && ballDirX >= 0)
  {
    return;
  }

  if (!isPaddle1 && ballDirX <= 0)
  {
    return;
  }

  if (isPaddle1)
  {
    ballX = paddleMaxX + 1;
  }
  else
  {
    ballX = paddleMinX - ballSize - 1;
  }

  float paddleCenterY = paddleY + paddleHeight * 0.5;
  float ballCenterY = ballY + ballSize * 0.5;

  float yDifference = ballCenterY - paddleCenterY;
  float halfPaddleHeight = paddleHeight * 0.5;

  float newAngle = yDifference / halfPaddleHeight;
  newAngle = clampValue(newAngle, -1.0, 1.0);

  float angle = newAngle * PI / 4.0;

  float newX = cos(angle);
  float newY = sin(angle);

  if (isPaddle1)
  {
    ballDirX = newX;
  }
  else
  {
    ballDirX = -newX;
  }

  ballDirY = newY;

  normalizeBallDirection();
  increaseBallSpeed();

  beep(1200, 20);
}

void checkScore()
{
  if (ballX < 0)
  {
    p2Score++;
    beep(500, 100);

    printRoundResult(2);

    if (p2Score >= WIN_SCORE)
    {
      handleWin();
      return;
    }

    resetBallToDirection(1);
    drawGame();

    goalFlash(2);
    lastUpdate = millis();
  }

  if (ballX > SCREEN_WIDTH)
  {
    p1Score++;
    beep(500, 100);

    printRoundResult(1);

    if (p1Score >= WIN_SCORE)
    {
      handleWin();
      return;
    }

    resetBallToDirection(-1);
    drawGame();

    goalFlash(1);
    lastUpdate = millis();
  }
}

void setup()
{
  pinMode(P1_UP, INPUT_PULLUP);
  pinMode(P1_DOWN, INPUT_PULLUP);
  pinMode(P2_UP, INPUT_PULLUP);
  pinMode(P2_DOWN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(P1_RED, OUTPUT);
  pinMode(P1_YELLOW, OUTPUT);
  pinMode(P1_GREEN, OUTPUT);

  pinMode(P2_RED, OUTPUT);
  pinMode(P2_YELLOW, OUTPUT);
  pinMode(P2_GREEN, OUTPUT);

  allLEDOff();

  Serial.begin(9600);

  Wire.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  {
    Serial.println("OLED INIT FAILED");
    while (true)
      ;
  }

  randomSeed(analogRead(A0));

  resetGame();
  drawStartScreen();
}

void loop()
{
  if (!gameStarted)
  {
    if (anyButtonPressed())
    {
      delay(200);
      startCountdown();

      gameStarted = true;
      lastUpdate = millis();
    }

    return;
  }

  if (millis() - lastUpdate < gameSpeed)
  {
    return;
  }

  lastUpdate = millis();

  readPaddles();

  ballX += ballDirX * ballSpeed;
  ballY += ballDirY * ballSpeed;

  checkWallCollision();

  checkPaddleCollision(true);
  checkPaddleCollision(false);

  checkScore();

  if (gameStarted)
  {
    drawGame();
  }
}