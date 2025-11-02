// main.cpp
// Simple 2D Breakout clone using legacy OpenGL + GLUT (freeglut) by sabbir
// Compile: see instructions below.

#include <GL/glut.h>
#include <cmath>
#include <vector>
#include <cstdio>

// Window
const int WIN_W = 800;
const int WIN_H = 600;

// Paddle
float paddleW = 120.0f;
float paddleH = 16.0f;
float paddleX = WIN_W / 2.0f;
float paddleY = 40.0f;
float paddleSpeed = 500.0f; // pixels per second

// Ball
float ballR = 8.0f;
float ballX = WIN_W / 2.0f;
float ballY = paddleY + paddleH/2.0f + ballR + 2.0f;
float ballVX = 220.0f; // pixels per second
float ballVY = 300.0f;
bool ballActive = false; // if not active, sits on paddle before launch

// Bricks
struct Brick { float x,y,w,h; bool alive; };
std::vector<Brick> bricks;
int rows = 6;
int cols = 10;
float brickMargin = 5.0f;
float brickW, brickH;
float bricksTop = 450.0f;

// Timing
int lastTime = 0;

// Input
bool keyLeft=false, keyRight=false;

// Score / game
int score = 0;
int totalBricks = 0;
bool gameOver = false;
bool win = false;

void initBricks() {
    bricks.clear();
    // compute brick size to fit cols within window width minus margins
    float totalMarginWidth = (cols + 1) * brickMargin;
    brickW = (WIN_W - totalMarginWidth) / cols;
    brickH = 24.0f;
    totalBricks = rows * cols;
    for (int r=0; r<rows; ++r) {
        for (int c=0; c<cols; ++c) {
            Brick b;
            b.w = brickW;
            b.h = brickH;
            b.x = brickMargin + c * (brickW + brickMargin);
            b.y = bricksTop - r * (brickH + brickMargin);
            b.alive = true;
            bricks.push_back(b);
        }
    }
}

void resetGame() {
    paddleX = WIN_W / 2.0f;
    ballX = WIN_W / 2.0f;
    ballY = paddleY + paddleH/2.0f + ballR + 2.0f;
    ballVX = 220.0f;
    ballVY = 300.0f;
    ballActive = false;
    score = 0;
    gameOver = false;
    win = false;
    initBricks();
}

// Helper draw functions
void drawRect(float x, float y, float w, float h) {
    float left = x - w/2.0f;
    float right = x + w/2.0f;
    float bottom = y - h/2.0f;
    float top = y + h/2.0f;
    glBegin(GL_QUADS);
      glVertex2f(left, bottom);
      glVertex2f(right, bottom);
      glVertex2f(right, top);
      glVertex2f(left, top);
    glEnd();
}

void drawCircle(float cx, float cy, float r, int segments=24) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segments; ++i) {
        float a = i * 2.0f * 3.1415926f / segments;
        glVertex2f(cx + cosf(a) * r, cy + sinf(a) * r);
    }
    glEnd();
}

// Collision helpers
bool rectCircleCollision(float rx, float ry, float rw, float rh, float cx, float cy, float cr) {
    // rx,ry are centers
    float rxl = rx - rw/2.0f;
    float rxlmax = rx + rw/2.0f;
    float ryl = ry - rh/2.0f;
    float ryh = ry + rh/2.0f;

    // closest point on rect to circle center
    float closestX = fmax(rxl, fmin(cx, rxlmax));
    float closestY = fmax(ryl, fmin(cy, ryh));
    float dx = cx - closestX;
    float dy = cy - closestY;
    return (dx*dx + dy*dy) <= cr*cr;
}

// main update loop called at a fixed interval using glutTimerFunc
void updateScene() {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - lastTime) / 1000.0f;
    if (dt > 0.033f) dt = 0.033f; // clamp large dt
    lastTime = now;

    if (!gameOver && !win) {
        // paddle movement
        if (keyLeft) paddleX -= paddleSpeed * dt;
        if (keyRight) paddleX += paddleSpeed * dt;
        // clamp paddle
        float halfP = paddleW/2.0f;
        if (paddleX - halfP < 0) paddleX = halfP;
        if (paddleX + halfP > WIN_W) paddleX = WIN_W - halfP;

        if (!ballActive) {
            // ball sits on paddle
            ballX = paddleX;
            ballY = paddleY + paddleH/2.0f + ballR + 2.0f;
        } else {
            // move ball
            ballX += ballVX * dt;
            ballY += ballVY * dt;

            // wall collisions
            if (ballX - ballR < 0) {
                ballX = ballR;
                ballVX = -ballVX;
            }
            if (ballX + ballR > WIN_W) {
                ballX = WIN_W - ballR;
                ballVX = -ballVX;
            }
            if (ballY + ballR > WIN_H) {
                ballY = WIN_H - ballR;
                ballVY = -ballVY;
            }

            // bottom -> lose
            if (ballY - ballR < 0) {
                gameOver = true;
                ballActive = false;
            }

            // paddle collision
            if (rectCircleCollision(paddleX, paddleY, paddleW, paddleH, ballX, ballY, ballR) && ballVY < 0) {
                // reflect vertically
                ballY = paddleY + paddleH/2.0f + ballR + 0.5f;
                ballVY = -ballVY;
                // change horizontal velocity based on hit position
                float hitPos = (ballX - paddleX) / (paddleW/2.0f); // -1..1
                ballVX += hitPos * 200.0f; // adjust to taste
            }

            // bricks collision
            for (size_t i=0; i<bricks.size(); ++i) {
                Brick &b = bricks[i];
                if (!b.alive) continue;
                if (rectCircleCollision(b.x + b.w/2.0f - b.w/2.0f, b.y - b.h/2.0f + b.h/2.0f, b.w, b.h, ballX, ballY, ballR)) {
                    // simpler: using center coordinates
                }
                // simpler collision: treat brick rectangle center coordinates
                float brickCenterX = b.x + b.w/2.0f;
                float brickCenterY = b.y - b.h/2.0f;
                if (rectCircleCollision(brickCenterX, brickCenterY, b.w, b.h, ballX, ballY, ballR)) {
                    b.alive = false;
                    score += 10;
                    totalBricks--;
                    // naive reflect: invert vertical velocity if ball center was above/below, else invert horizontal
                    float overlapLeft = (ballX + ballR) - (b.x);
                    float overlapRight = (b.x + b.w) - (ballX - ballR);
                    float overlapTop = (b.y) - (ballY - ballR);
                    float overlapBottom = (ballY + ballR) - (b.y - b.h);
                    // choose min penetration direction
                    float minOverlap = fabs(overlapLeft);
                    int axis = 0; // 0 = left,1=right,2=top,3=bottom
                    if (fabs(overlapRight) < fabs(minOverlap)) { minOverlap = fabs(overlapRight); axis =1; }
                    if (fabs(overlapTop) < fabs(minOverlap)) { minOverlap = fabs(overlapTop); axis =2; }
                    if (fabs(overlapBottom) < fabs(minOverlap)) { minOverlap = fabs(overlapBottom); axis =3; }

                    if (axis == 0 || axis == 1) {
                        ballVX = -ballVX;
                    } else {
                        ballVY = -ballVY;
                    }

                    // small speed increase
                    ballVX *= 1.02f;
                    ballVY *= 1.02f;
                    break; // only one brick per frame
                }
            }

            // win?
            bool anyAlive = false;
            for (auto &b : bricks) if (b.alive) { anyAlive = true; break; }
            if (!anyAlive) {
                win = true;
                ballActive = false;
            }
        }
    }

    glutPostRedisplay();
    // aim ~60 FPS
    glutTimerFunc(16, [](int){ updateScene(); }, 0);
}

void display() {
    glClearColor(0.08f, 0.08f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // draw paddle
    glColor3f(0.85f, 0.85f, 0.25f);
    drawRect(paddleX, paddleY, paddleW, paddleH);

    // draw ball
    glColor3f(0.9f, 0.4f, 0.2f);
    drawCircle(ballX, ballY, ballR);

    // bricks
    for (size_t i=0;i<bricks.size();++i) {
        Brick &b = bricks[i];
        if (!b.alive) continue;
        // simple color band by row
        int row = i / cols;
        float t = float(row) / float(rows);
        glColor3f(0.3f + 0.7f * t, 0.2f + 0.4f * (1.0f - t), 0.45f + 0.3f * t);
        // draw using rectangle by center coords
        float centerX = b.x + b.w/2.0f;
        float centerY = b.y - b.h/2.0f;
        drawRect(centerX, centerY, b.w, b.h);
        // draw brick border
        glColor3f(0.05f, 0.05f, 0.05f);
        glBegin(GL_LINE_LOOP);
            glVertex2f(centerX - b.w/2.0f, centerY - b.h/2.0f);
            glVertex2f(centerX + b.w/2.0f, centerY - b.h/2.0f);
            glVertex2f(centerX + b.w/2.0f, centerY + b.h/2.0f);
            glVertex2f(centerX - b.w/2.0f, centerY + b.h/2.0f);
        glEnd();
    }

    // HUD text (score)
    char buf[128];
    sprintf(buf, "Score: %d", score);
    glColor3f(1,1,1);
    glRasterPos2i(10, WIN_H - 20);
    for (char *c = buf; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_8_BY_13, *c);

    if (!ballActive && !gameOver && !win) {
        const char *s = "Press SPACE to launch the ball";
        glRasterPos2i(WIN_W/2 - 100, paddleY + 40);
        for (const char *c = s; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_8_BY_13, *c);
    }
    if (gameOver) {
        const char *s = "GAME OVER - Press R to Restart";
        glRasterPos2i(WIN_W/2 - 120, WIN_H/2);
        for (const char *c = s; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_8_BY_13, *c);
    }
    if (win) {
        const char *s = "YOU WIN! - Press R to Play Again";
        glRasterPos2i(WIN_W/2 - 130, WIN_H/2);
        for (const char *c = s; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_8_BY_13, *c);
    }

    glutSwapBuffers();
}

void reshape(int w, int h) {
    // keep fixed viewport and orthographic projection matching pixels
    glViewport(0,0,w,h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WIN_W, 0, WIN_H);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void keyboardDown(unsigned char key, int x, int y) {
    if (key == 27) exit(0); // ESC
    if (key == 'a' || key == 'A' || key == 'j') keyLeft = true;
    if (key == 'd' || key == 'D' || key == 'l') keyRight = true;
    if (key == ' ' && !ballActive && !gameOver && !win) {
        ballActive = true;
    }
    if ((key == 'r' || key == 'R') && (gameOver || win)) {
        resetGame();
    }
}

void keyboardUp(unsigned char key, int x, int y) {
    if (key == 'a' || key == 'A' || key == 'j') keyLeft = false;
    if (key == 'd' || key == 'D' || key == 'l') keyRight = false;
}

void specialDown(int key, int x, int y) {
    if (key == GLUT_KEY_LEFT) keyLeft = true;
    if (key == GLUT_KEY_RIGHT) keyRight = true;
}

void specialUp(int key, int x, int y) {
    if (key == GLUT_KEY_LEFT) keyLeft = false;
    if (key == GLUT_KEY_RIGHT) keyRight = false;
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(WIN_W, WIN_H);
    glutCreateWindow("OpenGL 2D Breakout - Simple");

    // setup
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    resetGame();
    lastTime = glutGet(GLUT_ELAPSED_TIME);

    // register callbacks
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboardDown);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);

    // timer to update
    glutTimerFunc(16, [](int){ updateScene(); }, 0);

    glutMainLoop();
    return 0;
}
