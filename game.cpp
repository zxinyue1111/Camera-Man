#include <iostream>
#include <cmath>
#include <GLFW/glfw3.h>

float playerX = 0.0f;
float playerY = -0.7f;
float playerVelY = 0.0f;
float playerVelX = 0.0f;
float speed = 2.0f;
float gravity = -6.0f;
float jumpVelocity = 3.0f;
float floorY = -0.9f;
float playerHalfSize = 0.05f;
float cameraX = 0.0f;
float viewHalfWidth = 1.0f;
float cameraDeadZone = 0.7f;
float cameraPanMax = 0.6f;
bool cameraOn = false;
float battery = 100.0f;
int lastMouseButton = GLFW_RELEASE;

const float tileSize = 0.1f;
const int MAP_W = 80;
const int MAP_H = 20;
const char* tileMap[MAP_H] = {
    "................................................................................",
    "................................................................................",
    "................................................................................",
    ".............#####..............................................................",
    "................................................................................",
    ".........................###....................................................",
    "................................................................................",
    "..............................................#####.............................",
    "................................................................................",
    "..................#####.........................................................",
    "................................................................................",
    "....................................###.........................................",
    "................................................................................",
    "..............................#######.............................####..........",
    "................................................................................",
    "....................................................#####.......................",
    "......###.......................................................................",
    "................................................................................",
    "................................................................................",
    "################################################################################"
};
const float mapOriginX = -2.0f;
const float mapOriginY = -1.0f;
float worldLeft = mapOriginX;
float worldRight = mapOriginX + MAP_W * tileSize;

struct Ghost {
    float x;
    float y;
};

const int GHOST_COUNT = 6;
Ghost ghosts[GHOST_COUNT] = {
    {-1.2f, -0.4f},
    {-0.2f, -0.2f},
    {0.8f, -0.1f},
    {2.2f, -0.5f},
    {3.6f, -0.3f},
    {5.0f, -0.6f},
};

void renderPlayer(float renderX, float renderY) {
    glBegin(GL_QUADS);
    glVertex2f(renderX - playerHalfSize, renderY - playerHalfSize);
    glVertex2f(renderX + playerHalfSize, renderY - playerHalfSize);
    glVertex2f(renderX + playerHalfSize, renderY + playerHalfSize);
    glVertex2f(renderX - playerHalfSize, renderY + playerHalfSize);
    glEnd();
}

void renderFloor(float cameraX) {
    const float floorHeight = 0.08f;
    glBegin(GL_QUADS);
    glVertex2f(worldLeft - cameraX, floorY - floorHeight);
    glVertex2f(worldRight - cameraX, floorY - floorHeight);
    glVertex2f(worldRight - cameraX, floorY);
    glVertex2f(worldLeft - cameraX, floorY);
    glEnd();
}

int worldToTileX(float x) {
    return static_cast<int>(std::floor((x - mapOriginX) / tileSize));
}

int worldToTileY(float y) {
    int gridY = static_cast<int>(std::floor((y - mapOriginY) / tileSize));
    return (MAP_H - 1) - gridY;
}

float tileToWorldY(int ty) {
    return mapOriginY + (MAP_H - 1 - ty) * tileSize;
}

bool isSolidTile(int tx, int ty) {
    if (tx < 0 || tx >= MAP_W || ty < 0 || ty >= MAP_H) return false;
    return tileMap[ty][tx] == '#';
}

bool checkOnGround() {
    float y = playerY - playerHalfSize - 0.001f;
    int ty = worldToTileY(y);
    int txMin = worldToTileX(playerX - playerHalfSize);
    int txMax = worldToTileX(playerX + playerHalfSize);
    if (txMin > txMax) std::swap(txMin, txMax);
    for (int tx = txMin; tx <= txMax; ++tx) {
        if (isSolidTile(tx, ty)) return true;
    }
    return false;
}

void moveAndCollide(float dx, float dy, bool& onGround) {
    const float eps = 0.0001f;

    playerX += dx;
    if (dx != 0.0f) {
        float left = playerX - playerHalfSize;
        float right = playerX + playerHalfSize;
        float bottom = playerY - playerHalfSize;
        float top = playerY + playerHalfSize;

        int txMin = worldToTileX(left);
        int txMax = worldToTileX(right);
        int ty1 = worldToTileY(bottom);
        int ty2 = worldToTileY(top);
        int tyMin = std::min(ty1, ty2);
        int tyMax = std::max(ty1, ty2);

        for (int ty = tyMin; ty <= tyMax; ++ty) {
            for (int tx = txMin; tx <= txMax; ++tx) {
                if (!isSolidTile(tx, ty)) continue;
                float tileLeft = mapOriginX + tx * tileSize;
                float tileRight = tileLeft + tileSize;
                float tileBottom = tileToWorldY(ty);
                float tileTop = tileBottom + tileSize;

                if (right <= tileLeft || left >= tileRight || top <= tileBottom || bottom >= tileTop) {
                    continue;
                }

                if (dx > 0.0f) {
                    playerX = tileLeft - playerHalfSize - eps;
                } else {
                    playerX = tileRight + playerHalfSize + eps;
                }
                left = playerX - playerHalfSize;
                right = playerX + playerHalfSize;
            }
        }
    }

    onGround = false;
    playerY += dy;
    if (dy != 0.0f) {
        float left = playerX - playerHalfSize;
        float right = playerX + playerHalfSize;
        float bottom = playerY - playerHalfSize;
        float top = playerY + playerHalfSize;

        int tyMin = worldToTileY(bottom);
        int tyMax = worldToTileY(top);
        if (tyMin > tyMax) std::swap(tyMin, tyMax);
        int tx1 = worldToTileX(left);
        int tx2 = worldToTileX(right);
        int txMin = std::min(tx1, tx2);
        int txMax = std::max(tx1, tx2);

        for (int ty = tyMin; ty <= tyMax; ++ty) {
            for (int tx = txMin; tx <= txMax; ++tx) {
                if (!isSolidTile(tx, ty)) continue;
                float tileLeft = mapOriginX + tx * tileSize;
                float tileRight = tileLeft + tileSize;
                float tileBottom = tileToWorldY(ty);
                float tileTop = tileBottom + tileSize;

                if (right <= tileLeft || left >= tileRight || top <= tileBottom || bottom >= tileTop) {
                    continue;
                }

                if (dy > 0.0f) {
                    playerY = tileBottom - playerHalfSize - eps;
                } else {
                    playerY = tileTop + playerHalfSize + eps;
                    onGround = true;
                }
                playerVelY = 0.0f;
                bottom = playerY - playerHalfSize;
                top = playerY + playerHalfSize;
            }
        }
    }
}

void renderTiles(float cameraX) {
    glBegin(GL_QUADS);
    for (int y = 0; y < MAP_H; ++y) {
        for (int x = 0; x < MAP_W; ++x) {
            if (tileMap[y][x] != '#') continue;
            float wx = mapOriginX + x * tileSize - cameraX;
            float wy = mapOriginY + (MAP_H - 1 - y) * tileSize;
            glVertex2f(wx, wy);
            glVertex2f(wx + tileSize, wy);
            glVertex2f(wx + tileSize, wy + tileSize);
            glVertex2f(wx, wy + tileSize);
        }
    }
    glEnd();
}

void renderGhost(float renderX, float renderY) {
    const float halfSize = 0.04f;
    glBegin(GL_QUADS);
    glVertex2f(renderX - halfSize, renderY - halfSize);
    glVertex2f(renderX + halfSize, renderY - halfSize);
    glVertex2f(renderX + halfSize, renderY + halfSize);
    glVertex2f(renderX - halfSize, renderY + halfSize);
    glEnd();
}

void renderBatteryUI() {
    const float left = -0.95f;
    const float top = 0.9f;
    const float width = 0.4f;
    const float height = 0.04f;
    float fill = (battery / 100.0f);
    if (fill < 0.0f) fill = 0.0f;
    if (fill > 1.0f) fill = 1.0f;

    glColor3f(0.9f, 0.9f, 0.9f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(left, top);
    glVertex2f(left + width, top);
    glVertex2f(left + width, top - height);
    glVertex2f(left, top - height);
    glEnd();

    glColor3f(0.2f, 0.8f, 0.2f);
    glBegin(GL_QUADS);
    glVertex2f(left, top);
    glVertex2f(left + width * fill, top);
    glVertex2f(left + width * fill, top - height);
    glVertex2f(left, top - height);
    glEnd();
}

void processInput(GLFWwindow* window, float deltaTime) {
    float dirX = 0.0f;
    float dirY = 0.0f;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) dirY += 1.0f;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) dirY -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) dirX -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) dirX += 1.0f;

    float length = std::sqrt(dirX * dirX + dirY * dirY);
    if (length > 0.0f) {
        dirX /= length;
        dirY /= length;
    }

    const float accel = 10.0f;
    const float maxSpeed = 1.2f;
    if (dirX != 0.0f) {
        playerVelX += dirX * accel * deltaTime;
        if (playerVelX > maxSpeed) playerVelX = maxSpeed;
        if (playerVelX < -maxSpeed) playerVelX = -maxSpeed;
    } else {
        const float damping = 9.0f;
        if (playerVelX > 0.0f) {
            playerVelX -= damping * deltaTime;
            if (playerVelX < 0.0f) playerVelX = 0.0f;
        } else if (playerVelX < 0.0f) {
            playerVelX += damping * deltaTime;
            if (playerVelX > 0.0f) playerVelX = 0.0f;
        }
    }

    int mouseButton = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT);
    if (mouseButton == GLFW_PRESS && lastMouseButton == GLFW_RELEASE && battery > 0.0f) {
        cameraOn = !cameraOn;
    }
    lastMouseButton = mouseButton;

    if (cameraOn) {
        battery -= 5.0f * deltaTime;
        if (battery <= 0.0f) {
            battery = 0.0f;
            cameraOn = false;
        }
    }

    bool onGround = checkOnGround();
    if (onGround && glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        playerVelY = jumpVelocity;
    }

    playerVelY += gravity * deltaTime;
    float dx = playerVelX * deltaTime;
    float dy = playerVelY * deltaTime;

    moveAndCollide(dx, dy, onGround);

    if (playerX - playerHalfSize < worldLeft) playerX = worldLeft + playerHalfSize;
    if (playerX + playerHalfSize > worldRight) playerX = worldRight - playerHalfSize;
}

int main() {
    if (!glfwInit()) {
        std::cout << "Failed to initialize GLFW\n";
        return -1;
    }

    GLFWwindow* window = glfwCreateWindow(800, 600, "Camera Man", NULL, NULL);
    if (!window) {
        std::cout << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    float lastFrame = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = glfwGetTime();
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        if (deltaTime > 0.05f) deltaTime = 0.05f;

        processInput(window, deltaTime);

        glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        float playerScreenX = playerX - cameraX;
        if (playerScreenX > cameraDeadZone) {
            cameraX = playerX - cameraDeadZone;
        } else if (playerScreenX < -cameraDeadZone) {
            cameraX = playerX + cameraDeadZone;
        }

        double mouseX, mouseY;
        int winW, winH;
        glfwGetCursorPos(window, &mouseX, &mouseY);
        glfwGetWindowSize(window, &winW, &winH);
        float mouseNdcX = (winW > 0) ? (static_cast<float>(mouseX) / winW) * 2.0f - 1.0f : 0.0f;
        float mouseNdcY = (winH > 0) ? (1.0f - static_cast<float>(mouseY) / winH) * 2.0f - 1.0f : 0.0f;

        if (cameraOn) {
            cameraX += mouseNdcX * cameraPanMax;
        }

        if (cameraX - viewHalfWidth < worldLeft) cameraX = worldLeft + viewHalfWidth;
        if (cameraX + viewHalfWidth > worldRight) cameraX = worldRight - viewHalfWidth;

        glColor3f(0.7f, 0.6f, 0.4f);
        renderFloor(cameraX);

        glColor3f(0.5f, 0.5f, 0.6f);
        renderTiles(cameraX);

        glColor3f(0.2f, 0.8f, 0.4f);
        renderPlayer(playerX - cameraX, playerY);

        renderBatteryUI();

        if (cameraOn) {
            float revealHalfW = 0.45f;
            float revealHalfH = 0.35f;
            float revealCenterX = cameraX + mouseNdcX * viewHalfWidth;
            float revealCenterY = mouseNdcY * viewHalfWidth;

            glColor3f(0.95f, 0.95f, 0.95f);
            for (int i = 0; i < GHOST_COUNT; ++i) {
                float dx = ghosts[i].x - revealCenterX;
                float dy = ghosts[i].y - revealCenterY;
                if (std::abs(dx) <= revealHalfW && std::abs(dy) <= revealHalfH) {
                    renderGhost(ghosts[i].x - cameraX, ghosts[i].y);
                }
            }

            glColor3f(0.9f, 0.9f, 0.2f);
            glLineWidth(2.0f);
            glBegin(GL_LINE_LOOP);
            glVertex2f(revealCenterX - cameraX - revealHalfW, revealCenterY - revealHalfH);
            glVertex2f(revealCenterX - cameraX + revealHalfW, revealCenterY - revealHalfH);
            glVertex2f(revealCenterX - cameraX + revealHalfW, revealCenterY + revealHalfH);
            glVertex2f(revealCenterX - cameraX - revealHalfW, revealCenterY + revealHalfH);
            glEnd();
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
