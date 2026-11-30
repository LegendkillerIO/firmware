#include "geo_runner.h"
#include "core/display.h"
#include "core/mykeyboard.h"
#include <globals.h>

namespace {
constexpr int groundY = 54;   // tftHeight-10 for a 64px-tall panel; adjust per board
constexpr int playerX = 16;
constexpr int playerSize = 8;
constexpr float gravity = 0.9f;
constexpr float jumpVel = -7.0f;

float playerY = groundY - playerSize;
float velY = 0;
bool onGround = true;

struct Obstacle {
    float x;
    int w, h;
};
Obstacle obstacles[3];
int score = 0;
bool gameOver = false;

void resetObstacle(Obstacle &o, float startX) {
    o.x = startX;
    o.w = random(6, 12);
    o.h = random(8, 18);
}

void drawFrame(float speed) {
    tft.fillScreen(bruceConfig.bgColor);
    tft.fillRect(0, groundY + playerSize, tftWidth, 2, bruceConfig.priColor); // ground line
    tft.fillRect(playerX, (int)playerY, playerSize, playerSize, bruceConfig.priColor);
    for (auto &o : obstacles) {
        tft.fillRect((int)o.x, groundY + playerSize - o.h, o.w, o.h, bruceConfig.priColor);
    }
    tft.setTextSize(FP);
    tft.setCursor(2, 2);
    tft.printf("Score:%d", score);
}

bool collides(const Obstacle &o) {
    int px1 = playerX, px2 = playerX + playerSize;
    int py1 = (int)playerY, py2 = (int)playerY + playerSize;
    int ox1 = (int)o.x, ox2 = (int)o.x + o.w;
    int oy1 = groundY + playerSize - o.h, oy2 = groundY + playerSize;
    return px1 < ox2 && px2 > ox1 && py1 < oy2 && py2 > oy1;
}
} // namespace

void geoRunner_setup() {
    playerY = groundY - playerSize;
    velY = 0;
    onGround = true;
    score = 0;
    gameOver = false;
    float speed = 2.2f;

    for (int i = 0; i < 3; i++) resetObstacle(obstacles[i], tftWidth + i * 50 + random(0, 30));

    while (true) {
        if (check(EscPress)) { returnToMenu = true; break; }

        if (!gameOver) {
            if (check(SelPress) && onGround) {
                velY = jumpVel;
                onGround = false;
            }

            velY += gravity;
            playerY += velY;
            if (playerY >= groundY - playerSize) {
                playerY = groundY - playerSize;
                velY = 0;
                onGround = true;
            }

            for (auto &o : obstacles) {
                o.x -= speed;
                if (o.x + o.w < 0) {
                    resetObstacle(o, tftWidth + random(20, 60));
                    score++;
                    speed += 0.03f; // ramps up, like GD's speed portals
                }
                if (collides(o)) gameOver = true;
            }
        }

        drawFrame(speed);

        if (gameOver) {
            tft.setTextSize(FM);
            tft.drawCentreString("GAME OVER", tftWidth / 2, tftHeight / 2 - 6, 1);
            tft.setTextSize(FP);
            tft.drawCentreString("Sel: retry  Esc: quit", tftWidth / 2, tftHeight / 2 + 8, 1);
            if (check(SelPress)) {
                geoRunner_setup(); // restart
                return;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(30)); // ~33 fps
    }
}
