#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#include <string>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
using namespace std;

// --- Constants & Globals ---
const int WIDTH = 800, HEIGHT = 600, WIN_SCORE = 10;
const float PI = 3.14159265f;
bool keys[256] = {}, specialKeys[256] = {};
bool gameStarted = false, gameOver = false;
int score1 = 0, score2 = 0;
string winnerMsg = "";
int screenShakeTimer = 0;

// --- Data Structures ---
struct Vec2 { float x, y; };
struct Paddle { Vec2 pos; float w = 15.0f, h = 80.0f; int hitTimer = 0; };
struct Ball { Vec2 pos, vel; float r = 12.0f; };
struct Particle { Vec2 pos, vel; int life; float r, g, b; };
struct Obstacle { Vec2 pos; float w, h; };

Paddle player1, player2;
Ball ball;
vector<Particle> particles;
Obstacle centerObstacle;

void resetBall() {
    ball.pos = { WIDTH / 2.0f, HEIGHT / 2.0f };
    ball.vel = { 4.0f, (rand() % 2 == 0) ? 1.0f : -1.0f };
    player1.hitTimer = player2.hitTimer = 0;
}
void resetGame() {
    score1 = score2 = 0;
    gameOver = gameStarted = false;
    winnerMsg = "";
    particles.clear();
    resetBall();
}
void createParticles(float x, float y, int count, bool isBomb) {
    for (int i = 0; i < count; ++i) {
        float angle = (rand() % 360) * PI / 180.0f;
        float speed = (rand() % 100) / 50.0f + 1.0f;
        particles.push_back({ {x, y},
            {speed * cosf(angle), speed * sinf(angle)},
            isBomb ? 60 : 30,
            isBomb ? 1.0f : 1.0f,
            isBomb ? (rand() % 100) / 100.0f : 1.0f,
            isBomb ? 0.0f : 1.0f });
    }
}
void drawText(float x, float y, const string& text) {
    glRasterPos2f(x, y);
    for (char c : text) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
}
void update(int) {
    if (screenShakeTimer > 0) screenShakeTimer--;
    if (!gameOver) {
        if (keys['w'] && player1.pos.y < HEIGHT - player1.h / 2) player1.pos.y += 5;
        if (keys['s'] && player1.pos.y > player1.h / 2) player1.pos.y -= 5;
        if (specialKeys[GLUT_KEY_UP] && player2.pos.y < HEIGHT - player2.h / 2) player2.pos.y += 5;
        if (specialKeys[GLUT_KEY_DOWN] && player2.pos.y > player2.h / 2) player2.pos.y -= 5;
        if (player1.hitTimer > 0) player1.hitTimer--;
        if (player2.hitTimer > 0) player2.hitTimer--;
        if (gameStarted) {
            ball.pos.x += ball.vel.x;
            ball.pos.y += ball.vel.y;
            if (ball.pos.y > HEIGHT - ball.r || ball.pos.y < ball.r) ball.vel.y *= -1;
            auto collide = [&](const Paddle& p) {
                return ball.pos.x - ball.r < p.pos.x + p.w / 2 && ball.pos.x + ball.r > p.pos.x - p.w / 2 && ball.pos.y > p.pos.y - p.h / 2 && ball.pos.y < p.pos.y + p.h / 2;
            };
            if (ball.vel.x < 0 && collide(player1)) {
                ball.vel.x *= -1;
                player1.hitTimer = 15;
                screenShakeTimer = 8;
                createParticles(ball.pos.x, ball.pos.y, 10, false);
            }
            if (ball.vel.x > 0 && collide(player2)) {
                ball.vel.x *= -1; player2.hitTimer = 15; screenShakeTimer = 8; createParticles(ball.pos.x, ball.pos.y, 10, false);
            }
            if (ball.pos.x + ball.r > centerObstacle.pos.x - centerObstacle.w / 2 && ball.pos.x - ball.r < centerObstacle.pos.x + centerObstacle.w / 2 && ball.pos.y + ball.r > centerObstacle.pos.y - centerObstacle.h / 2 && ball.pos.y - ball.r < centerObstacle.pos.y + centerObstacle.h / 2) {
                float overlapX = (ball.r + centerObstacle.w / 2) - abs(ball.pos.x - centerObstacle.pos.x);
                float overlapY = (ball.r + centerObstacle.h / 2) - abs(ball.pos.y - centerObstacle.pos.y);
                if (overlapX < overlapY) { ball.vel.x *= -1; ball.pos.x += (ball.pos.x < centerObstacle.pos.x) ? -overlapX : overlapX; }
                else { ball.vel.y *= -1; ball.pos.y += (ball.pos.y < centerObstacle.pos.y) ? -overlapY : overlapY; }
                screenShakeTimer = 10;
            }
            if (ball.pos.x < 0 || ball.pos.x > WIDTH) {
                (ball.pos.x < 0) ? score2++ : score1++;
                screenShakeTimer = 15;
                gameStarted = false;
                resetBall();
            }
            if (score1 >= WIN_SCORE || score2 >= WIN_SCORE) {
                gameOver = true; gameStarted = false;
                winnerMsg = (score1 >= WIN_SCORE) ? "Player 1 Wins!" : "Player 2 Wins!";
                cout << winnerMsg << endl; createParticles(WIDTH / 2.0f, HEIGHT / 2.0f, 200, true);
            }
        }
    }
    for (size_t i = 0; i < particles.size(); ++i) {
        particles[i].pos.x += particles[i].vel.x;
        particles[i].pos.y += particles[i].vel.y;
        if (--particles[i].life <= 0) { particles.erase(particles.begin() + i--); }
    }
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}
void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    if (screenShakeTimer > 0) {
        float shakeX = (rand() % 8) - 4;
        float shakeY = (rand() % 8) - 4;
        glTranslatef(shakeX, shakeY, 0);
    }
    glColor3f(
              player1.hitTimer > 0 ? 1.f : 0.2f,
              player1.hitTimer > 0 ? 0.f : 0.8f,
              player1.hitTimer > 0 ? 0.f : 1.f
              );
    glRectf(
            player1.pos.x - player1.w / 2,
            player1.pos.y - player1.h / 2,
            player1.pos.x + player1.w / 2,
            player1.pos.y + player1.h / 2
            );
    glColor3f(player2.hitTimer > 0 ? 1.f : 1.f, player2.hitTimer > 0 ? 0.f : 0.8f, player2.hitTimer > 0 ? 0.f : 0.2f);
    glRectf(player2.pos.x - player2.w / 2, player2.pos.y - player2.h / 2, player2.pos.x + player2.w / 2, player2.pos.y + player2.h / 2);
    glColor3f(0.7f, 0.7f, 0.7f);
    glRectf(
            centerObstacle.pos.x - centerObstacle.w / 2,
            centerObstacle.pos.y - centerObstacle.h / 2,
            centerObstacle.pos.x + centerObstacle.w / 2,
            centerObstacle.pos.y + centerObstacle.h / 2);
    glColor3f(1, 1, 0);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(ball.pos.x, ball.pos.y);
    for (int i = 0; i <= 20; i++) {
        float angle = i * (2 * PI / 20.0f);
        glVertex2f(ball.pos.x + ball.r * cosf(angle), ball.pos.y + ball.r * sinf(angle));
    }
    glEnd();
    glPointSize(3);
    glBegin(GL_POINTS);
    for (const auto& p : particles) {
        glColor3f(p.r, p.g, p.b); glVertex2f(p.pos.x, p.pos.y);
    }
    glEnd();
    auto setScoreColor = [](int a, int b) { if (a > b) glColor3f(0, 1, 0); else if (a < b) glColor3f(1, 0, 0); else glColor3f(1, 1, 1); };
    setScoreColor(score1, score2); drawText(WIDTH / 2 - 40, HEIGHT - 40, to_string(score1));
    glColor3f(1, 1, 1);
    drawText(WIDTH / 2 - 10, HEIGHT - 40, "-");
    setScoreColor(score2, score1); drawText(WIDTH / 2 + 20, HEIGHT - 40, to_string(score2));
    if (gameOver) {
        glColor3f(1, 1, 1);
        drawText(WIDTH / 2 - 60, HEIGHT / 2, winnerMsg);
        drawText(WIDTH / 2 - 120, HEIGHT / 2 - 40, "Press Space to Restart");
    } else if (!gameStarted) {
        glColor3f(1, 1, 1);
        drawText(WIDTH / 2 - 100, HEIGHT / 2 + 40, "Press Space to Start");
    }
    glutSwapBuffers();
}
void keyDown(unsigned char key, int, int) {
    if (key == ' ') {
        if (gameOver) {
            resetGame();
        } else {
            gameStarted = true;
        }
    }
    keys[key] = true;
}
void keyUp(unsigned char key, int, int) { keys[key] = false; }
void specialDown(int key, int, int) { specialKeys[key] = true; }
void specialUp(int key, int, int) { specialKeys[key] = false; }
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIDTH, HEIGHT);
    glutCreateWindow("Pong FTW");
    glMatrixMode(GL_PROJECTION); gluOrtho2D(0, WIDTH, 0, HEIGHT);
    glMatrixMode(GL_MODELVIEW);
    glClearColor(0.1f, 0.1f, 0.2f, 1.0f);
    srand(time(0));
    player1.pos = { 30.0f, HEIGHT / 2.0f };
    player2.pos = { WIDTH - 30.0f, HEIGHT / 2.0f };
    centerObstacle = {{WIDTH / 2.0f, HEIGHT / 2.0f}, 20.0f, 100.0f};
    resetBall();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyDown);
    glutKeyboardUpFunc(keyUp);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}

