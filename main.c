#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX 7
#define SCREEN_W 1280
#define SCREEN_H 760
#define MAX_PARTICLES 80
#define MAX_POPUPS 16

// ===================================
// DATA STRUCTURES & GAME STATE
// ===================================

typedef enum
{
    SCREEN_HOME = 0,
    SCREEN_PLAY,
    SCREEN_INSTRUCTIONS,
    SCREEN_ABOUT
} GameScreen;

typedef enum
{
    ANIM_NONE = 0,
    ANIM_CROSS,
    ANIM_COLLAPSE
} AnimType;

struct Person
{
    int id;
    int isHeavy;
    int damage;
};

typedef struct
{
    Vector2 pos;
    Vector2 vel;
    float radius;
    float life;
    float maxLife;
    Color color;
    int active;
} Particle;

typedef struct
{
    Vector2 pos;
    char text[64];
    Color color;
    float life;
    float maxLife;
    int active;
} FloatingPopup;

// Game variables
int bridgeHealth = 100;
int score = 0;
int crossed = 0;
int totalPeople = MAX;
int gameOver = 0; // 0 = playing, 1 = collapsed/lost, 2 = all crossed/won

// Scoring and strategy variables
int operations = 0;
int bonusPoints = 0;
int penaltyPoints = 0;
int heavyPushed = 0;
int heavyPopped = 0;

// Array of people & crossed history
struct Person people[MAX];
struct Person crossedPeople[MAX];

// Circular Queue declaration (FIFO)
struct Person queue[MAX];
int front = -1;
int rear = -1;

// Stack declaration (LIFO)
struct Person stack[MAX];
int top = -1;

// Graphical & UI state
GameScreen currentScreen = SCREEN_HOME;
int shouldExit = 0;
Font uiFont;
int hasCustomFont = 0;

float displayHealth = 100.0f;
float shakeTimer = 0.0f;
float collapseProgress = 0.0f;

AnimType activeAnim = ANIM_NONE;
struct Person animPerson = {-1, 0, 0};
float animProgress = 0.0f;
int pendingWinBonus = 0;

char statusMessage[128] = "Move the heavy person to the Stack so normal people can cross safely!";
Color statusColor = {148, 163, 184, 255};

Particle particles[MAX_PARTICLES];
FloatingPopup popups[MAX_POPUPS];

// ===================================
// COLOR PALETTE
// ===================================

static const Color COL_BG_DARK      = {15, 23, 42, 255};
static const Color COL_PANEL        = {24, 34, 56, 255};
static const Color COL_PANEL_LIGHT  = {34, 48, 76, 255};
static const Color COL_BORDER       = {56, 78, 118, 255};
static const Color COL_TEXT_MAIN    = {241, 245, 249, 255};
static const Color COL_TEXT_MUTED   = {148, 163, 184, 255};
static const Color COL_ACCENT_BLUE  = {56, 189, 248, 255};
static const Color COL_ACCENT_GREEN = {34, 197, 94, 255};
static const Color COL_ACCENT_AMBER = {245, 158, 11, 255};
static const Color COL_ACCENT_RED   = {239, 68, 68, 255};
static const Color COL_ACCENT_PURP  = {168, 85, 247, 255};

// ===================================
// TEXT & UI HELPERS
// ===================================

void drawTextUI(const char *text, float x, float y, float fontSize, Color color)
{
    if (hasCustomFont)
    {
        DrawTextEx(uiFont, text, (Vector2){x, y}, fontSize, 0.5f, color);
    }
    else
    {
        DrawText(text, (int)x, (int)y, (int)fontSize, color);
    }
}

float measureTextUI(const char *text, float fontSize)
{
    if (hasCustomFont)
    {
        return MeasureTextEx(uiFont, text, fontSize, 0.5f).x;
    }
    return (float)MeasureText(text, (int)fontSize);
}

void drawTextCentered(const char *text, float cx, float y, float fontSize, Color color)
{
    float w = measureTextUI(text, fontSize);
    drawTextUI(text, cx - w * 0.5f, y, fontSize, color);
}

int drawButton(Rectangle rect, const char *label, const char *subLabel, Color baseColor, int enabled)
{
    Vector2 mouse = GetMousePosition();
    int hovered = enabled && CheckCollisionPointRec(mouse, rect);
    int pressed = hovered && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    int clicked = hovered && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);

    Color fill = baseColor;
    if (!enabled)
    {
        fill = (Color){40, 48, 66, 200};
    }
    else if (pressed)
    {
        fill = (Color){
            (unsigned char)(baseColor.r * 0.72f),
            (unsigned char)(baseColor.g * 0.72f),
            (unsigned char)(baseColor.b * 0.72f),
            255
        };
    }
    else if (hovered)
    {
        fill = (Color){
            (unsigned char)((baseColor.r + 35 > 255) ? 255 : baseColor.r + 35),
            (unsigned char)((baseColor.g + 35 > 255) ? 255 : baseColor.g + 35),
            (unsigned char)((baseColor.b + 35 > 255) ? 255 : baseColor.b + 35),
            255
        };
    }

    Rectangle drawRect = rect;
    if (pressed)
    {
        drawRect.y += 2.0f;
    }

    // Subtle drop shadow
    if (enabled)
    {
        DrawRectangleRounded((Rectangle){drawRect.x, drawRect.y + 4, drawRect.width, drawRect.height}, 0.22f, 8, (Color){0, 0, 0, 90});
    }

    DrawRectangleRounded(drawRect, 0.22f, 8, fill);
    DrawRectangleRoundedLinesEx(drawRect, 0.22f, 8, hovered ? 2.0f : 1.0f, enabled ? (Color){255, 255, 255, hovered ? 160 : 55} : (Color){100, 116, 139, 60});

    Color txtCol = enabled ? COL_TEXT_MAIN : (Color){100, 116, 139, 255};
    if (subLabel != NULL && subLabel[0] != '\0')
    {
        drawTextCentered(label, drawRect.x + drawRect.width * 0.5f, drawRect.y + 9.0f, 18.0f, txtCol);
        drawTextCentered(subLabel, drawRect.x + drawRect.width * 0.5f, drawRect.y + 30.0f, 13.0f, enabled ? (Color){226, 232, 240, 210} : (Color){100, 116, 139, 180});
    }
    else
    {
        drawTextCentered(label, drawRect.x + drawRect.width * 0.5f, drawRect.y + drawRect.height * 0.5f - 10.0f, 20.0f, txtCol);
    }

    return clicked;
}

// ===================================
// PARTICLES & FLOATING POPUPS
// ===================================

void spawnPopup(float x, float y, const char *text, Color color)
{
    for (int i = 0; i < MAX_POPUPS; i++)
    {
        if (!popups[i].active)
        {
            popups[i].active = 1;
            popups[i].pos = (Vector2){x, y};
            snprintf(popups[i].text, sizeof(popups[i].text), "%s", text);
            popups[i].color = color;
            popups[i].life = 1.4f;
            popups[i].maxLife = 1.4f;
            return;
        }
    }
}

void spawnParticles(float x, float y, int count, Color baseCol, float speedScale, int burstUp)
{
    int spawned = 0;
    for (int i = 0; i < MAX_PARTICLES && spawned < count; i++)
    {
        if (!particles[i].active)
        {
            float angle = ((float)(rand() % 360)) * DEG2RAD;
            float speed = (40.0f + (float)(rand() % 140)) * speedScale;
            particles[i].active = 1;
            particles[i].pos = (Vector2){x, y};
            particles[i].vel = (Vector2){cosf(angle) * speed, sinf(angle) * speed - (burstUp ? 120.0f : 0.0f)};
            particles[i].radius = 3.0f + (float)(rand() % 5);
            particles[i].maxLife = 0.8f + ((float)(rand() % 70)) / 100.0f;
            particles[i].life = particles[i].maxLife;
            particles[i].color = baseCol;
            spawned++;
        }
    }
}

void updateEffects(float dt)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (particles[i].active)
        {
            particles[i].pos.x += particles[i].vel.x * dt;
            particles[i].pos.y += particles[i].vel.y * dt;
            particles[i].vel.y += 280.0f * dt;
            particles[i].life -= dt;
            if (particles[i].life <= 0.0f)
            {
                particles[i].active = 0;
            }
        }
    }

    for (int i = 0; i < MAX_POPUPS; i++)
    {
        if (popups[i].active)
        {
            popups[i].pos.y -= 38.0f * dt;
            popups[i].life -= dt;
            if (popups[i].life <= 0.0f)
            {
                popups[i].active = 0;
            }
        }
    }

    if (shakeTimer > 0.0f)
    {
        shakeTimer -= dt;
        if (shakeTimer < 0.0f)
        {
            shakeTimer = 0.0f;
        }
    }
}

void drawEffects(void)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (particles[i].active)
        {
            float alpha = particles[i].life / particles[i].maxLife;
            Color c = particles[i].color;
            c.a = (unsigned char)(255.0f * alpha);
            DrawCircleV(particles[i].pos, particles[i].radius * (0.4f + 0.6f * alpha), c);
        }
    }

    for (int i = 0; i < MAX_POPUPS; i++)
    {
        if (popups[i].active)
        {
            float alpha = popups[i].life / popups[i].maxLife;
            if (alpha > 1.0f) alpha = 1.0f;
            Color c = popups[i].color;
            c.a = (unsigned char)(255.0f * alpha);
            Color shadow = {0, 0, 0, (unsigned char)(180.0f * alpha)};
            drawTextCentered(popups[i].text, popups[i].pos.x + 1.5f, popups[i].pos.y + 1.5f, 22.0f, shadow);
            drawTextCentered(popups[i].text, popups[i].pos.x, popups[i].pos.y, 22.0f, c);
        }
    }
}

// ===================================
// QUEUE OPERATIONS (CIRCULAR FIFO)
// ===================================

int isQueueEmpty(void)
{
    return front == -1;
}

int isQueueFull(void)
{
    return (rear + 1) % MAX == front;
}

int queueCount(void)
{
    if (front == -1) return 0;
    if (rear >= front) return rear - front + 1;
    return MAX - front + rear + 1;
}

void enqueue(struct Person p)
{
    if (isQueueFull())
    {
        return;
    }

    if (front == -1)
    {
        front = 0;
        rear = 0;
    }
    else
    {
        rear = (rear + 1) % MAX;
    }

    queue[rear] = p;
}

struct Person dequeue(void)
{
    struct Person p = {-1, 0, 0};

    if (isQueueEmpty())
    {
        return p;
    }

    p = queue[front];

    if (front == rear)
    {
        front = -1;
        rear = -1;
    }
    else
    {
        front = (front + 1) % MAX;
    }

    return p;
}

struct Person peek(void)
{
    struct Person p = {-1, 0, 0};

    if (isQueueEmpty())
    {
        return p;
    }

    return queue[front];
}

// ===================================
// STACK OPERATIONS (LIFO)
// ===================================

int isStackEmpty(void)
{
    return top == -1;
}

int isStackFull(void)
{
    return top == MAX - 1;
}

int stackCount(void)
{
    return top + 1;
}

void push(struct Person p)
{
    if (isStackFull())
    {
        return;
    }

    top++;
    stack[top] = p;
}

struct Person pop(void)
{
    struct Person p = {-1, 0, 0};

    if (isStackEmpty())
    {
        return p;
    }

    p = stack[top];
    top--;

    return p;
}

struct Person peekStack(void)
{
    struct Person p = {-1, 0, 0};

    if (isStackEmpty())
    {
        return p;
    }

    return stack[top];
}

// ===================================
// GAME INITIALIZATION & LOGIC
// ===================================

void setStatus(const char *msg, Color col)
{
    snprintf(statusMessage, sizeof(statusMessage), "%s", msg);
    statusColor = col;
}

void initializePeople(void)
{
    int i;

    front = -1;
    rear = -1;
    top = -1;

    bridgeHealth = 100;
    displayHealth = 100.0f;
    score = 0;
    crossed = 0;
    gameOver = 0;

    operations = 0;
    bonusPoints = 0;
    penaltyPoints = 0;
    heavyPushed = 0;
    heavyPopped = 0;

    activeAnim = ANIM_NONE;
    animProgress = 0.0f;
    collapseProgress = 0.0f;
    pendingWinBonus = 0;
    shakeTimer = 0.0f;

    for (i = 0; i < MAX_PARTICLES; i++) particles[i].active = 0;
    for (i = 0; i < MAX_POPUPS; i++) popups[i].active = 0;

    // Initialize all 7 people as normal first (5% damage each)
    for (i = 0; i < MAX; i++)
    {
        people[i].id = i + 1;
        people[i].isHeavy = 0;
        people[i].damage = 5;
        crossedPeople[i] = (struct Person){-1, 0, 0};
    }

    // Assign exactly ONE heavy person (50% damage)
    int heavyIndex = rand() % MAX;
    people[heavyIndex].isHeavy = 1;
    people[heavyIndex].damage = 50;

    // Add everyone to the circular queue
    for (i = 0; i < MAX; i++)
    {
        enqueue(people[i]);
    }

    char msg[128];
    snprintf(msg, sizeof(msg), "New game started! P%d is Heavy (50%% dmg). Keep them in the Stack until last!", people[heavyIndex].id);
    setStatus(msg, COL_ACCENT_BLUE);
}

void checkGameStatus(void)
{
    if (bridgeHealth <= 0)
    {
        gameOver = 1;
    }
    else if (crossed == totalPeople)
    {
        gameOver = 2;
        spawnParticles(640.0f, 220.0f, 45, COL_ACCENT_GREEN, 1.3f, 1);
        spawnParticles(640.0f, 220.0f, 35, COL_ACCENT_AMBER, 1.2f, 1);
    }
}

void moveToStackAction(void)
{
    if (gameOver != 0 || activeAnim != ANIM_NONE) return;

    if (isQueueEmpty())
    {
        setStatus("Queue is empty! Nobody left to push to the Stack.", COL_ACCENT_AMBER);
        return;
    }
    if (isStackFull())
    {
        setStatus("Stack is full! Cannot push more people.", COL_ACCENT_RED);
        return;
    }

    struct Person p = dequeue();
    push(p);

    operations++;
    score -= 2;
    penaltyPoints += 2;

    if (p.isHeavy == 1)
    {
        heavyPushed = 1;
    }

    char msg[128];
    snprintf(msg, sizeof(msg), "P%d%s pushed to Stack (LIFO). Cost: -2 points.", p.id, p.isHeavy ? "-H" : "");
    setStatus(msg, COL_ACCENT_PURP);
    spawnPopup(1070.0f, 290.0f, "-2 pts", COL_ACCENT_AMBER);
}

void moveToQueueAction(void)
{
    if (gameOver != 0 || activeAnim != ANIM_NONE) return;

    if (isStackEmpty())
    {
        setStatus("Stack is empty! Push someone to the Stack first.", COL_ACCENT_AMBER);
        return;
    }
    if (isQueueFull())
    {
        setStatus("Queue is full! Cannot pop back to Queue.", COL_ACCENT_RED);
        return;
    }

    struct Person p = pop();
    enqueue(p);

    operations++;
    score -= 2;
    penaltyPoints += 2;

    if (p.isHeavy == 1)
    {
        heavyPopped = 1;
    }

    char msg[128];
    snprintf(msg, sizeof(msg), "P%d%s popped back to Queue rear. Cost: -2 points.", p.id, p.isHeavy ? "-H" : "");
    setStatus(msg, COL_ACCENT_BLUE);
    spawnPopup(380.0f, 520.0f, "-2 pts", COL_ACCENT_AMBER);
}

void moveToRearAction(void)
{
    if (gameOver != 0 || activeAnim != ANIM_NONE) return;

    if (isQueueEmpty())
    {
        setStatus("Queue is empty!", COL_ACCENT_AMBER);
        return;
    }
    if (queueCount() <= 1)
    {
        setStatus("Only one person in Queue! Moving to rear has no effect.", COL_ACCENT_AMBER);
        return;
    }

    struct Person p = dequeue();
    enqueue(p);

    operations++;
    score -= 3;
    penaltyPoints += 3;

    char msg[128];
    snprintf(msg, sizeof(msg), "P%d%s moved from front to rear of Queue. Cost: -3 points.", p.id, p.isHeavy ? "-H" : "");
    setStatus(msg, COL_ACCENT_AMBER);
    spawnPopup(360.0f, 520.0f, "-3 pts", COL_ACCENT_AMBER);
}

void crossBridgeAction(void)
{
    if (gameOver != 0 || activeAnim != ANIM_NONE) return;

    if (isQueueEmpty())
    {
        setStatus("No people waiting in the Queue!", COL_ACCENT_AMBER);
        return;
    }

    struct Person p = peek();

    if (bridgeHealth <= p.damage)
    {
        // Trigger bridge collapse animation
        animPerson = dequeue();
        activeAnim = ANIM_COLLAPSE;
        animProgress = 0.0f;
        bridgeHealth = 0;
        shakeTimer = 0.55f;

        char msg[128];
        snprintf(msg, sizeof(msg), "OH NO! P%d%s was too heavy (%d%% dmg) - the bridge is collapsing!",
                 animPerson.id, animPerson.isHeavy ? "-H" : "", animPerson.damage);
        setStatus(msg, COL_ACCENT_RED);
        return;
    }

    // Start crossing animation
    animPerson = dequeue();
    activeAnim = ANIM_CROSS;
    animProgress = 0.0f;

    bridgeHealth -= animPerson.damage;
    crossed++;
    operations++;

    if (animPerson.isHeavy == 1)
    {
        score += 20;
        if (heavyPushed == 1 && heavyPopped == 1 && crossed == totalPeople)
        {
            score += 30;
            bonusPoints += 30;
            pendingWinBonus = 1;
        }
        else
        {
            pendingWinBonus = 0;
        }
    }
    else
    {
        score += 10;
        pendingWinBonus = 0;
    }

    char msg[128];
    if (animPerson.isHeavy)
    {
        if (pendingWinBonus)
        {
            snprintf(msg, sizeof(msg), "P%d-H crossed last! +20 pts +30 STRATEGIC STACK BONUS!", animPerson.id);
        }
        else
        {
            snprintf(msg, sizeof(msg), "P%d-H crossed! +20 pts, -%d%% bridge health.", animPerson.id, animPerson.damage);
        }
        setStatus(msg, COL_ACCENT_GREEN);
    }
    else
    {
        snprintf(msg, sizeof(msg), "P%d crossed safely! +10 pts, -%d%% bridge health.", animPerson.id, animPerson.damage);
        setStatus(msg, COL_ACCENT_GREEN);
    }
}

void updateAnimations(float dt)
{
    // Smoothly interpolate health bar
    float diff = (float)bridgeHealth - displayHealth;
    displayHealth += diff * fminf(1.0f, dt * 8.0f);

    if (activeAnim == ANIM_CROSS)
    {
        animProgress += dt * 2.2f;
        if (animProgress >= 1.0f)
        {
            animProgress = 1.0f;
            activeAnim = ANIM_NONE;
            crossedPeople[crossed - 1] = animPerson;

            if (pendingWinBonus)
            {
                spawnPopup(480.0f, 200.0f, "+20 + 30 BONUS!", COL_ACCENT_AMBER);
            }
            else if (animPerson.isHeavy)
            {
                spawnPopup(480.0f, 210.0f, "+20 pts", COL_ACCENT_GREEN);
            }
            else
            {
                spawnPopup(480.0f, 210.0f, "+10 pts", COL_ACCENT_GREEN);
            }

            checkGameStatus();
        }
    }
    else if (activeAnim == ANIM_COLLAPSE)
    {
        animProgress += dt * 1.4f;
        collapseProgress = animProgress;
        if (animProgress >= 0.45f && animProgress - dt * 1.4f < 0.45f)
        {
            spawnParticles(480.0f, 365.0f, 32, (Color){125, 211, 252, 255}, 1.4f, 1);
            spawnParticles(480.0f, 315.0f, 18, (Color){146, 64, 14, 255}, 1.1f, 1);
            spawnPopup(480.0f, 230.0f, "BRIDGE COLLAPSED!", COL_ACCENT_RED);
        }
        if (animProgress >= 1.0f)
        {
            animProgress = 1.0f;
            collapseProgress = 1.0f;
            activeAnim = ANIM_NONE;
            gameOver = 1;
        }
    }
}

const char *getRatingText(Color *outColor)
{
    if (gameOver != 2)
    {
        *outColor = COL_ACCENT_RED;
        return "Incomplete";
    }
    if (score >= 100)
    {
        *outColor = COL_ACCENT_AMBER;
        return "S - Excellent Strategy";
    }
    if (score >= 90)
    {
        *outColor = COL_ACCENT_GREEN;
        return "A - Very Good Strategy";
    }
    if (score >= 80)
    {
        *outColor = COL_ACCENT_BLUE;
        return "B - Good Performance";
    }
    if (score >= 60)
    {
        *outColor = COL_TEXT_MAIN;
        return "C - Average Performance";
    }
    *outColor = COL_TEXT_MUTED;
    return "D - Needs Improvement";
}

// ===================================
// CHARACTER & SCENE RENDERING
// ===================================

void drawPersonAvatar(struct Person p, float cx, float groundY, float scale, float walkPhase, int isFrontQueue)
{
    if (p.id < 0) return;

    float bob = sinf(walkPhase) * 3.0f * scale;
    float s = scale * (p.isHeavy ? 1.16f : 1.0f);

    Color bodyCol = p.isHeavy ? (Color){234, 88, 12, 255} : (Color){14, 165, 233, 255};
    Color bodyDark = p.isHeavy ? (Color){154, 52, 18, 255} : (Color){3, 105, 161, 255};
    Color skinCol = {253, 224, 189, 255};

    // Ground shadow
    DrawEllipse((int)cx, (int)(groundY + 2), 14.0f * s, 4.5f * s, (Color){0, 0, 0, 80});

    // Highlight ring for front person in queue
    if (isFrontQueue)
    {
        float pulse = 0.6f + 0.4f * sinf((float)GetTime() * 5.0f);
        DrawRing((Vector2){cx, groundY + 2}, 15.0f * s, 19.0f * s, 0, 360, 24, (Color){34, 197, 94, (unsigned char)(190 * pulse)});
    }

    // Heavy pack / iron crate on back
    if (p.isHeavy)
    {
        DrawRectangleRounded((Rectangle){cx - 18.0f * s, groundY - 36.0f * s + bob, 11.0f * s, 18.0f * s}, 0.25f, 4, (Color){71, 85, 105, 255});
        DrawRectangleRoundedLinesEx((Rectangle){cx - 18.0f * s, groundY - 36.0f * s + bob, 11.0f * s, 18.0f * s}, 0.25f, 4, 1.5f, (Color){245, 158, 11, 255});
    }

    // Legs
    float legSwing = sinf(walkPhase) * 4.5f * s;
    DrawLineEx((Vector2){cx - 4.0f * s, groundY - 14.0f * s + bob}, (Vector2){cx - 5.0f * s + legSwing, groundY}, 4.2f * s, bodyDark);
    DrawLineEx((Vector2){cx + 4.0f * s, groundY - 14.0f * s + bob}, (Vector2){cx + 5.0f * s - legSwing, groundY}, 4.2f * s, bodyDark);

    // Torso
    DrawRectangleRounded((Rectangle){cx - 10.0f * s, groundY - 34.0f * s + bob, 20.0f * s, 22.0f * s}, 0.4f, 6, bodyCol);
    DrawRectangleRoundedLinesEx((Rectangle){cx - 10.0f * s, groundY - 34.0f * s + bob, 20.0f * s, 22.0f * s}, 0.4f, 6, 1.2f, bodyDark);

    // Head
    DrawCircleV((Vector2){cx, groundY - 43.0f * s + bob}, 9.0f * s, skinCol);
    DrawCircleLines((int)cx, (int)(groundY - 43.0f * s + bob), 9.0f * s, (Color){180, 130, 90, 255});

    // Cap / Hair
    DrawCircleSector((Vector2){cx, groundY - 45.0f * s + bob}, 9.5f * s, 180.0f, 360.0f, 12, p.isHeavy ? (Color){220, 38, 38, 255} : (Color){30, 64, 175, 255});

    // Eyes
    DrawCircleV((Vector2){cx + 3.0f * s, groundY - 43.0f * s + bob}, 1.5f * s, (Color){30, 41, 59, 255});

    // Label pill above character
    char tag[16];
    snprintf(tag, sizeof(tag), p.isHeavy ? "P%d-H" : "P%d", p.id);
    float pillW = p.isHeavy ? 42.0f : 28.0f;
    Rectangle pill = {cx - pillW * 0.5f, groundY - 68.0f * s + bob, pillW, 17.0f};
    DrawRectangleRounded(pill, 0.45f, 4, p.isHeavy ? (Color){185, 28, 28, 240} : (Color){15, 23, 42, 220});
    DrawRectangleRoundedLinesEx(pill, 0.45f, 4, 1.0f, p.isHeavy ? COL_ACCENT_AMBER : COL_ACCENT_BLUE);
    drawTextCentered(tag, cx, pill.y + 2.0f, 12.0f, COL_TEXT_MAIN);
}

void drawScenicWorld(Rectangle sceneRect, float timeSec)
{
    Vector2 shake = {0, 0};
    if (shakeTimer > 0.0f)
    {
        float mag = shakeTimer * 14.0f;
        shake.x = ((float)(rand() % 200) / 100.0f - 1.0f) * mag;
        shake.y = ((float)(rand() % 200) / 100.0f - 1.0f) * mag;
    }

    BeginScissorMode((int)sceneRect.x, (int)sceneRect.y, (int)sceneRect.width, (int)sceneRect.height);

    float sx = sceneRect.x + shake.x;
    float sy = sceneRect.y + shake.y;
    float sw = sceneRect.width;
    float sh = sceneRect.height;

    // Sky gradient
    DrawRectangleGradientV((int)sx, (int)sy, (int)sw, (int)sh, (Color){14, 42, 78, 255}, (Color){56, 128, 178, 255});

    // Sun glow
    DrawCircleGradient((Vector2){sx + sw * 0.82f, sy + 58.0f}, 70.0f, (Color){253, 224, 71, 80}, (Color){253, 224, 71, 0});
    DrawCircle((int)(sx + sw * 0.82f), (int)(sy + 58.0f), 22.0f, (Color){254, 240, 138, 220});

    // Drifting clouds
    for (int c = 0; c < 3; c++)
    {
        float cx = sx + fmodf(120.0f + c * 310.0f + timeSec * (12.0f + c * 4.0f), sw + 160.0f) - 80.0f;
        float cy = sy + 42.0f + c * 22.0f;
        DrawCircleV((Vector2){cx, cy}, 18.0f, (Color){255, 255, 255, 170});
        DrawCircleV((Vector2){cx + 18.0f, cy - 5.0f}, 22.0f, (Color){255, 255, 255, 185});
        DrawCircleV((Vector2){cx + 38.0f, cy + 2.0f}, 16.0f, (Color){255, 255, 255, 170});
    }

    // Distant hills
    DrawTriangle((Vector2){sx - 20, sy + sh - 80}, (Vector2){sx + 260, sy + sh - 80}, (Vector2){sx + 110, sy + 110}, (Color){22, 66, 91, 255});
    DrawTriangle((Vector2){sx + 160, sy + sh - 80}, (Vector2){sx + 560, sy + sh - 80}, (Vector2){sx + 350, sy + 95}, (Color){27, 81, 108, 255});
    DrawTriangle((Vector2){sx + 480, sy + sh - 80}, (Vector2){sx + sw + 40, sy + sh - 80}, (Vector2){sx + 740, sy + 115}, (Color){22, 66, 91, 255});

    float bankY = sy + sh * 0.65f;
    float leftBankEnd = sx + 265.0f;
    float rightBankStart = sx + sw - 265.0f;

    // Animated River
    float riverY = bankY + 28.0f;
    DrawRectangleGradientV((int)sx, (int)riverY, (int)sw, (int)(sy + sh - riverY + 20), (Color){14, 116, 144, 255}, (Color){8, 51, 88, 255});
    for (int w = 0; w < 14; w++)
    {
        float wx = sx + fmodf(w * 72.0f + timeSec * 45.0f, sw + 60.0f) - 30.0f;
        float wy = riverY + 14.0f + (w % 3) * 18.0f + sinf(timeSec * 3.0f + w) * 3.0f;
        DrawLineEx((Vector2){wx, wy}, (Vector2){wx + 32.0f, wy}, 2.5f, (Color){125, 211, 252, 130});
    }

    // Left Bank & Right Bank (stone + grass)
    DrawRectangle((int)sx, (int)bankY, (int)(leftBankEnd - sx), (int)(sy + sh - bankY + 20), (Color){71, 85, 105, 255});
    DrawRectangle((int)sx, (int)bankY, (int)(leftBankEnd - sx), 14, (Color){34, 197, 94, 255});
    DrawRectangle((int)sx, (int)(bankY + 12), (int)(leftBankEnd - sx), 5, (Color){21, 128, 61, 255});

    DrawRectangle((int)rightBankStart, (int)bankY, (int)(sx + sw - rightBankStart + 20), (int)(sy + sh - bankY + 20), (Color){71, 85, 105, 255});
    DrawRectangle((int)rightBankStart, (int)bankY, (int)(sx + sw - rightBankStart + 20), 14, (Color){34, 197, 94, 255});
    DrawRectangle((int)rightBankStart, (int)(bankY + 12), (int)(sx + sw - rightBankStart + 20), 5, (Color){21, 128, 61, 255});

    // Bridge towers / pillars
    DrawRectangle((int)(leftBankEnd - 18), (int)(bankY - 56), 14, 60, (Color){120, 53, 15, 255});
    DrawRectangle((int)(rightBankStart + 4), (int)(bankY - 56), 14, 60, (Color){120, 53, 15, 255});

    // Bridge span & planks
    float bridgeSpan = rightBankStart - leftBankEnd;
    float sag = (100.0f - displayHealth) * 0.14f;
    if (activeAnim == ANIM_CROSS)
    {
        sag += sinf(animProgress * PI) * 4.5f;
    }

    int numPlanks = 14;
    float plankW = bridgeSpan / numPlanks;
    Color plankCol = (displayHealth > 60) ? (Color){180, 114, 52, 255}
                   : (displayHealth > 30) ? (Color){161, 98, 42, 255}
                                          : (Color){127, 49, 29, 255};

    // Suspension cables (unless collapsed)
    if (collapseProgress < 0.1f)
    {
        Vector2 pStart = {leftBankEnd - 11, bankY - 52};
        Vector2 pMid = {(leftBankEnd + rightBankStart) * 0.5f, bankY - 8 + sag};
        Vector2 pEnd = {rightBankStart + 11, bankY - 52};
        DrawSplineBezierQuadratic((Vector2[3]){pStart, pMid, pEnd}, 3, 2.5f, (Color){203, 213, 225, 200});
    }

    for (int i = 0; i < numPlanks; i++)
    {
        float t = ((float)i + 0.5f) / numPlanks;
        float curveSag = sinf(t * PI) * sag;
        float px = leftBankEnd + i * plankW;
        float py = bankY + curveSag;
        float rot = 0.0f;

        if (collapseProgress > 0.01f)
        {
            float distMid = fabsf(t - 0.5f) * 2.0f;
            float drop = collapseProgress * collapseProgress * 120.0f * (1.25f - distMid * 0.6f);
            py += drop;
            rot = (t < 0.5f ? 1.0f : -1.0f) * collapseProgress * 38.0f * (1.1f - distMid * 0.4f);
        }

        // Cable hanger
        if (collapseProgress < 0.1f)
        {
            float cableY = (1.0f - t) * (1.0f - t) * (bankY - 52) + 2.0f * (1.0f - t) * t * (bankY - 8 + sag) + t * t * (bankY - 52);
            DrawLineEx((Vector2){px + plankW * 0.5f, cableY}, (Vector2){px + plankW * 0.5f, py}, 1.2f, (Color){148, 163, 184, 150});
        }

        Rectangle plankRec = {px + plankW * 0.5f, py + 5.0f, plankW - 3.0f, 10.0f};
        DrawRectanglePro(plankRec, (Vector2){(plankW - 3.0f) * 0.5f, 5.0f}, rot, plankCol);

        // Damage crack markings on low health
        if (displayHealth <= 60.0f && (i % 3 == 1))
        {
            DrawLine((int)(px + 4), (int)(py + 1), (int)(px + plankW - 6), (int)(py + 9), (Color){40, 20, 10, 180});
        }
    }

    // Bank labels
    drawTextUI("LEFT BANK (WAITING QUEUE)", sx + 16.0f, sy + 14.0f, 14.0f, (Color){226, 232, 240, 210});
    drawTextUI("RIGHT BANK (SAFE)", rightBankStart + 42.0f, sy + 14.0f, 14.0f, (Color){187, 247, 208, 230});

    // Draw waiting queue characters on Left Bank
    if (!isQueueEmpty())
    {
        int count = queueCount();
        int idx = front;
        for (int pos = 0; pos < count; pos++)
        {
            float charX = leftBankEnd - 38.0f - pos * 34.0f;
            drawPersonAvatar(queue[idx], charX, bankY + 2.0f, 0.85f, (pos == 0) ? timeSec * 4.0f : 0.0f, pos == 0);
            if (idx == rear) break;
            idx = (idx + 1) % MAX;
        }
    }

    // Draw crossed characters on Right Bank
    for (int i = 0; i < crossed; i++)
    {
        if (activeAnim == ANIM_CROSS && i == crossed - 1) continue; // still walking across
        float charX = rightBankStart + 36.0f + i * 33.0f;
        drawPersonAvatar(crossedPeople[i], charX, bankY + 2.0f, 0.85f, timeSec * 2.5f + i, 0);
    }

    // Draw actively animating character (crossing or falling)
    if (activeAnim == ANIM_CROSS)
    {
        float t = animProgress;
        float charX = leftBankEnd - 20.0f + t * (bridgeSpan + 40.0f);
        float curveSag = sinf(fminf(1.0f, fmaxf(0.0f, (charX - leftBankEnd) / bridgeSpan)) * PI) * sag;
        drawPersonAvatar(animPerson, charX, bankY + curveSag, 0.92f, timeSec * 14.0f, 0);
    }
    else if (activeAnim == ANIM_COLLAPSE)
    {
        float t = fminf(1.0f, animProgress * 1.8f);
        float charX = leftBankEnd + t * (bridgeSpan * 0.48f);
        float drop = (animProgress > 0.3f) ? ((animProgress - 0.3f) * (animProgress - 0.3f) * 260.0f) : 0.0f;
        drawPersonAvatar(animPerson, charX, bankY + drop, 0.95f, timeSec * 18.0f, 0);
    }

    EndScissorMode();

    DrawRectangleLinesEx(sceneRect, 2.0f, COL_BORDER);
}

// ===================================
// DATA STRUCTURE PANELS
// ===================================

void drawQueuePanel(Rectangle rect)
{
    DrawRectangleRounded(rect, 0.08f, 8, COL_PANEL);
    DrawRectangleRoundedLinesEx(rect, 0.08f, 8, 1.5f, COL_BORDER);

    drawTextUI("CIRCULAR QUEUE (FIFO)", rect.x + 16.0f, rect.y + 12.0f, 18.0f, COL_ACCENT_BLUE);

    char meta[64];
    snprintf(meta, sizeof(meta), "front: %d   rear: %d   count: %d/%d", front, rear, queueCount(), MAX);
    drawTextUI(meta, rect.x + 250.0f, rect.y + 15.0f, 14.0f, COL_TEXT_MUTED);

    float slotW = 104.0f;
    float slotH = 76.0f;
    float gap = 12.0f;
    float startX = rect.x + 20.0f;
    float startY = rect.y + 52.0f;

    // Build lookup of which circular array indices are currently occupied
    int occupied[MAX] = {0};
    if (!isQueueEmpty())
    {
        int idx = front;
        while (1)
        {
            occupied[idx] = 1;
            if (idx == rear) break;
            idx = (idx + 1) % MAX;
        }
    }

    for (int i = 0; i < MAX; i++)
    {
        Rectangle slot = {startX + i * (slotW + gap), startY, slotW, slotH};
        int isOcc = occupied[i];
        int isFront = (i == front && !isQueueEmpty());
        int isRear = (i == rear && !isQueueEmpty());

        Color fill = isOcc ? (queue[i].isHeavy ? (Color){124, 45, 18, 255} : (Color){12, 74, 110, 255}) : (Color){18, 26, 44, 255};
        Color border = isFront ? COL_ACCENT_GREEN : (isRear ? COL_ACCENT_BLUE : (isOcc ? COL_BORDER : (Color){40, 52, 78, 255}));

        DrawRectangleRounded(slot, 0.16f, 6, fill);
        DrawRectangleRoundedLinesEx(slot, 0.16f, 6, (isFront || isRear) ? 2.5f : 1.2f, border);

        char idxTxt[12];
        snprintf(idxTxt, sizeof(idxTxt), "[%d]", i);
        drawTextUI(idxTxt, slot.x + 6.0f, slot.y + 5.0f, 12.0f, COL_TEXT_MUTED);

        if (isOcc)
        {
            char pTxt[16];
            snprintf(pTxt, sizeof(pTxt), queue[i].isHeavy ? "P%d-H" : "P%d", queue[i].id);
            drawTextCentered(pTxt, slot.x + slot.width * 0.5f, slot.y + 24.0f, 20.0f, COL_TEXT_MAIN);

            char dmgTxt[16];
            snprintf(dmgTxt, sizeof(dmgTxt), "%d%% dmg", queue[i].damage);
            drawTextCentered(dmgTxt, slot.x + slot.width * 0.5f, slot.y + 50.0f, 12.0f, queue[i].isHeavy ? COL_ACCENT_AMBER : COL_TEXT_MUTED);
        }
        else
        {
            drawTextCentered("EMPTY", slot.x + slot.width * 0.5f, slot.y + 30.0f, 13.0f, (Color){71, 85, 105, 255});
        }

        // Pointer tags below slot
        if (isFront && isRear)
        {
            drawTextCentered("FRONT / REAR", slot.x + slot.width * 0.5f, slot.y + slotH + 5.0f, 12.0f, COL_ACCENT_GREEN);
        }
        else if (isFront)
        {
            drawTextCentered("FRONT", slot.x + slot.width * 0.5f, slot.y + slotH + 5.0f, 12.0f, COL_ACCENT_GREEN);
        }
        else if (isRear)
        {
            drawTextCentered("REAR", slot.x + slot.width * 0.5f, slot.y + slotH + 5.0f, 12.0f, COL_ACCENT_BLUE);
        }
    }
}

void drawStackPanel(Rectangle rect)
{
    DrawRectangleRounded(rect, 0.06f, 8, COL_PANEL);
    DrawRectangleRoundedLinesEx(rect, 0.06f, 8, 1.5f, COL_BORDER);

    drawTextUI("STACK (LIFO)", rect.x + 16.0f, rect.y + 12.0f, 18.0f, COL_ACCENT_PURP);

    char meta[32];
    snprintf(meta, sizeof(meta), "top: %d (%d/%d)", top, stackCount(), MAX);
    drawTextUI(meta, rect.x + rect.width - 125.0f, rect.y + 15.0f, 14.0f, COL_TEXT_MUTED);

    float slotW = rect.width - 80.0f;
    float slotH = 38.0f;
    float gap = 6.0f;
    float startX = rect.x + 20.0f;
    float bottomY = rect.y + rect.height - 20.0f - slotH;

    for (int i = 0; i < MAX; i++)
    {
        Rectangle slot = {startX, bottomY - i * (slotH + gap), slotW, slotH};
        int isOcc = (i <= top);
        int isTop = (i == top && !isStackEmpty());

        Color fill = isOcc ? (stack[i].isHeavy ? (Color){124, 45, 18, 255} : (Color){67, 56, 202, 200}) : (Color){18, 26, 44, 255};
        Color border = isTop ? COL_ACCENT_AMBER : (isOcc ? COL_ACCENT_PURP : (Color){40, 52, 78, 255});

        DrawRectangleRounded(slot, 0.22f, 6, fill);
        DrawRectangleRoundedLinesEx(slot, 0.22f, 6, isTop ? 2.2f : 1.0f, border);

        if (isOcc)
        {
            char txt[32];
            snprintf(txt, sizeof(txt), stack[i].isHeavy ? "P%d-H  (Heavy - 50%%)" : "P%d  (Normal - 5%%)", stack[i].id);
            drawTextUI(txt, slot.x + 12.0f, slot.y + 10.0f, 15.0f, COL_TEXT_MAIN);
        }
        else
        {
            char idxTxt[24];
            snprintf(idxTxt, sizeof(idxTxt), "Slot %d", i);
            drawTextUI(idxTxt, slot.x + 12.0f, slot.y + 11.0f, 13.0f, (Color){71, 85, 105, 255});
        }

        if (isTop)
        {
            drawTextUI("<- TOP", slot.x + slotW + 8.0f, slot.y + 10.0f, 14.0f, COL_ACCENT_AMBER);
        }
    }
}

// ===================================
// SCREEN RENDERERS
// ===================================

void renderHomeScreen(float timeSec)
{
    // Scenic preview background
    drawScenicWorld((Rectangle){0, 0, SCREEN_W, SCREEN_H}, timeSec);
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){10, 15, 30, 170});

    Rectangle card = {SCREEN_W * 0.5f - 290.0f, 95.0f, 580.0f, 560.0f};
    DrawRectangleRounded((Rectangle){card.x, card.y + 8, card.width, card.height}, 0.06f, 10, (Color){0, 0, 0, 120});
    DrawRectangleRounded(card, 0.06f, 10, (Color){20, 30, 50, 245});
    DrawRectangleRoundedLinesEx(card, 0.06f, 10, 2.0f, COL_ACCENT_BLUE);

    drawTextCentered("CROSS ME", SCREEN_W * 0.5f, card.y + 36.0f, 54.0f, COL_TEXT_MAIN);
    drawTextCentered("BRIDGE CROSSING CHALLENGE", SCREEN_W * 0.5f, card.y + 98.0f, 20.0f, COL_ACCENT_BLUE);
    drawTextCentered("Graphical Edition  |  Stack & Circular Queue DSA Game", SCREEN_W * 0.5f, card.y + 132.0f, 15.0f, COL_TEXT_MUTED);

    DrawLineEx((Vector2){card.x + 60, card.y + 172}, (Vector2){card.x + card.width - 60, card.y + 172}, 1.5f, COL_BORDER);

    float btnW = 320.0f;
    float btnH = 56.0f;
    float btnX = SCREEN_W * 0.5f - btnW * 0.5f;

    if (drawButton((Rectangle){btnX, card.y + 200.0f, btnW, btnH}, "Start Game", "Play the 7-person bridge challenge", (Color){22, 163, 74, 255}, 1) || IsKeyPressed(KEY_ENTER))
    {
        initializePeople();
        currentScreen = SCREEN_PLAY;
    }

    if (drawButton((Rectangle){btnX, card.y + 276.0f, btnW, btnH}, "How to Play", "Rules, scoring & winning strategy", (Color){37, 99, 235, 255}, 1))
    {
        currentScreen = SCREEN_INSTRUCTIONS;
    }

    if (drawButton((Rectangle){btnX, card.y + 352.0f, btnW, btnH}, "About the Game", "Data structures & project info", (Color){109, 40, 217, 255}, 1))
    {
        currentScreen = SCREEN_ABOUT;
    }

    if (drawButton((Rectangle){btnX, card.y + 428.0f, btnW, btnH}, "Exit Game", NULL, (Color){185, 28, 28, 255}, 1))
    {
        shouldExit = 1;
    }

    drawTextCentered("v1.6.0 Graphical Edition", SCREEN_W * 0.5f, card.y + 515.0f, 14.0f, COL_TEXT_MUTED);
}

void renderInstructionsScreen(void)
{
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, COL_BG_DARK);

    Rectangle card = {140.0f, 50.0f, SCREEN_W - 280.0f, SCREEN_H - 100.0f};
    DrawRectangleRounded(card, 0.04f, 10, COL_PANEL);
    DrawRectangleRoundedLinesEx(card, 0.04f, 10, 2.0f, COL_ACCENT_BLUE);

    drawTextCentered("HOW TO PLAY", SCREEN_W * 0.5f, card.y + 28.0f, 36.0f, COL_TEXT_MAIN);

    float lx = card.x + 50.0f;
    float rx = card.x + card.width * 0.5f + 20.0f;
    float y = card.y + 95.0f;

    drawTextUI("OBJECTIVE", lx, y, 20.0f, COL_ACCENT_BLUE);
    drawTextUI("Help all 7 people cross the bridge safely.", lx, y + 30.0f, 16.0f, COL_TEXT_MAIN);

    drawTextUI("RULES", lx, y + 75.0f, 20.0f, COL_ACCENT_BLUE);
    drawTextUI("1. Bridge starts with 100% health.", lx, y + 106.0f, 16.0f, COL_TEXT_MAIN);
    drawTextUI("2. Normal person causes 5% damage.", lx, y + 132.0f, 16.0f, COL_TEXT_MAIN);
    drawTextUI("3. Heavy person causes 50% damage.", lx, y + 158.0f, 16.0f, COL_ACCENT_AMBER);
    drawTextUI("4. Queue follows FIFO (First In, First Out).", lx, y + 184.0f, 16.0f, COL_TEXT_MAIN);
    drawTextUI("5. Stack follows LIFO (Last In, First Out).", lx, y + 210.0f, 16.0f, COL_TEXT_MAIN);
    drawTextUI("6. Bridge collapses if health <= person's damage.", lx, y + 236.0f, 16.0f, COL_ACCENT_RED);

    drawTextUI("WINNING STRATEGY", lx, y + 286.0f, 20.0f, COL_ACCENT_GREEN);
    drawTextUI("- Push the Heavy person (P#-H) to the Stack.", lx, y + 316.0f, 16.0f, COL_TEXT_MAIN);
    drawTextUI("- Let all 6 normal people cross first.", lx, y + 342.0f, 16.0f, COL_TEXT_MAIN);
    drawTextUI("- Pop the Heavy person back to the Queue.", lx, y + 368.0f, 16.0f, COL_TEXT_MAIN);
    drawTextUI("- Cross the Heavy person last for the +30 Bonus!", lx, y + 394.0f, 16.0f, COL_TEXT_MAIN);

    drawTextUI("SCORING", rx, y, 20.0f, COL_ACCENT_AMBER);
    drawTextUI("Normal Crossing      : +10 points", rx, y + 32.0f, 16.0f, COL_ACCENT_GREEN);
    drawTextUI("Heavy Crossing       : +20 points", rx, y + 58.0f, 16.0f, COL_ACCENT_GREEN);
    drawTextUI("Strategic Stack Bonus: +30 points", rx, y + 84.0f, 16.0f, COL_ACCENT_AMBER);
    drawTextUI("Push to Stack        :  -2 points", rx, y + 110.0f, 16.0f, COL_ACCENT_RED);
    drawTextUI("Pop to Queue         :  -2 points", rx, y + 136.0f, 16.0f, COL_ACCENT_RED);
    drawTextUI("Move to Rear         :  -3 points", rx, y + 162.0f, 16.0f, COL_ACCENT_RED);
    drawTextUI("Maximum Possible Score: 106", rx, y + 202.0f, 18.0f, COL_ACCENT_BLUE);

    drawTextUI("KEYBOARD SHORTCUTS", rx, y + 260.0f, 20.0f, COL_ACCENT_PURP);
    drawTextUI("[1] or [SPACE] : Cross Bridge", rx, y + 292.0f, 16.0f, COL_TEXT_MAIN);
    drawTextUI("[2] or [S]     : Push to Stack", rx, y + 318.0f, 16.0f, COL_TEXT_MAIN);
    drawTextUI("[3] or [Q]     : Pop to Queue", rx, y + 344.0f, 16.0f, COL_TEXT_MAIN);
    drawTextUI("[4] or [R]     : Move to Rear", rx, y + 370.0f, 16.0f, COL_TEXT_MAIN);
    drawTextUI("[N] Restart    | [ESC] Home", rx, y + 396.0f, 16.0f, COL_TEXT_MUTED);

    if (drawButton((Rectangle){SCREEN_W * 0.5f - 130.0f, card.y + card.height - 80.0f, 260.0f, 48.0f}, "Back to Home", NULL, (Color){51, 65, 85, 255}, 1) || IsKeyPressed(KEY_ESCAPE))
    {
        currentScreen = SCREEN_HOME;
    }
}

void renderAboutScreen(void)
{
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, COL_BG_DARK);

    Rectangle card = {290.0f, 110.0f, SCREEN_W - 580.0f, SCREEN_H - 220.0f};
    DrawRectangleRounded(card, 0.05f, 10, COL_PANEL);
    DrawRectangleRoundedLinesEx(card, 0.05f, 10, 2.0f, COL_ACCENT_PURP);

    drawTextCentered("ABOUT CROSS ME", SCREEN_W * 0.5f, card.y + 34.0f, 34.0f, COL_TEXT_MAIN);

    float x = card.x + 65.0f;
    float y = card.y + 100.0f;

    drawTextUI("Game: Cross Me - Bridge Crossing Challenge", x, y, 18.0f, COL_ACCENT_BLUE);
    drawTextUI("Language: C Programming + Raylib 6.0", x, y + 32.0f, 17.0f, COL_TEXT_MAIN);
    drawTextUI("Edition: v1.6.0 Graphical Edition", x, y + 62.0f, 17.0f, COL_TEXT_MAIN);

    drawTextUI("Data Structures Used:", x, y + 115.0f, 19.0f, COL_ACCENT_PURP);
    drawTextUI("- Circular Queue (FIFO waiting line)", x + 12.0f, y + 148.0f, 16.0f, COL_TEXT_MAIN);
    drawTextUI("- Stack (LIFO strategic holding buffer)", x + 12.0f, y + 176.0f, 16.0f, COL_TEXT_MAIN);
    drawTextUI("- Arrays & Structures (struct Person)", x + 12.0f, y + 204.0f, 16.0f, COL_TEXT_MAIN);

    drawTextUI("Developed as a Data Structures & Algorithms (DSA) Project.", x, y + 260.0f, 16.0f, COL_TEXT_MUTED);

    if (drawButton((Rectangle){SCREEN_W * 0.5f - 130.0f, card.y + card.height - 80.0f, 260.0f, 48.0f}, "Back to Home", NULL, (Color){51, 65, 85, 255}, 1) || IsKeyPressed(KEY_ESCAPE))
    {
        currentScreen = SCREEN_HOME;
    }
}

void drawTopHud(void)
{
    Rectangle hud = {20.0f, 14.0f, SCREEN_W - 40.0f, 74.0f};
    DrawRectangleRounded(hud, 0.16f, 8, COL_PANEL);
    DrawRectangleRoundedLinesEx(hud, 0.16f, 8, 1.5f, COL_BORDER);

    drawTextUI("CROSS ME", hud.x + 18.0f, hud.y + 12.0f, 24.0f, COL_TEXT_MAIN);
    drawTextUI("DSA Strategy Game", hud.x + 18.0f, hud.y + 42.0f, 13.0f, COL_TEXT_MUTED);

    // Bridge Health Bar
    float barX = hud.x + 210.0f;
    float barY = hud.y + 34.0f;
    float barW = 290.0f;
    float barH = 22.0f;

    char hpLabel[32];
    snprintf(hpLabel, sizeof(hpLabel), "BRIDGE HEALTH: %d%%", bridgeHealth);
    Color hpCol = (displayHealth > 60.0f) ? COL_ACCENT_GREEN
                : (displayHealth > 30.0f) ? COL_ACCENT_AMBER
                                          : COL_ACCENT_RED;

    drawTextUI(hpLabel, barX, hud.y + 12.0f, 15.0f, hpCol);
    DrawRectangleRounded((Rectangle){barX, barY, barW, barH}, 0.4f, 6, (Color){15, 23, 42, 255});
    if (displayHealth > 0.5f)
    {
        float fillW = barW * (displayHealth / 100.0f);
        DrawRectangleRounded((Rectangle){barX + 2, barY + 2, fmaxf(8.0f, fillW - 4), barH - 4}, 0.4f, 6, hpCol);
    }
    DrawRectangleRoundedLinesEx((Rectangle){barX, barY, barW, barH}, 0.4f, 6, 1.2f, COL_BORDER);

    // Stat pills
    float statX = 550.0f;
    float statW = 126.0f;
    float statGap = 12.0f;

    const char *titles[5] = {"CROSSED", "SCORE", "OPERATIONS", "BONUS", "PENALTY"};
    char vals[5][24];
    snprintf(vals[0], 24, "%d / %d", crossed, totalPeople);
    snprintf(vals[1], 24, "%d", score);
    snprintf(vals[2], 24, "%d", operations);
    snprintf(vals[3], 24, "+%d", bonusPoints);
    snprintf(vals[4], 24, "-%d", penaltyPoints);

    Color valCols[5] = {COL_ACCENT_BLUE, COL_ACCENT_GREEN, COL_TEXT_MAIN, COL_ACCENT_AMBER, COL_ACCENT_RED};

    for (int i = 0; i < 5; i++)
    {
        Rectangle pill = {statX + i * (statW + statGap), hud.y + 10.0f, statW, 54.0f};
        DrawRectangleRounded(pill, 0.22f, 6, COL_PANEL_LIGHT);
        drawTextCentered(titles[i], pill.x + statW * 0.5f, pill.y + 6.0f, 12.0f, COL_TEXT_MUTED);
        drawTextCentered(vals[i], pill.x + statW * 0.5f, pill.y + 24.0f, 20.0f, valCols[i]);
    }
}

void drawGameOverOverlay(void)
{
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){8, 12, 24, 185});

    Rectangle modal = {SCREEN_W * 0.5f - 260.0f, 125.0f, 520.0f, 490.0f};
    int won = (gameOver == 2);
    Color accent = won ? COL_ACCENT_GREEN : COL_ACCENT_RED;

    DrawRectangleRounded((Rectangle){modal.x, modal.y + 8, modal.width, modal.height}, 0.05f, 10, (Color){0, 0, 0, 140});
    DrawRectangleRounded(modal, 0.05f, 10, COL_PANEL);
    DrawRectangleRoundedLinesEx(modal, 0.05f, 10, 2.5f, accent);

    drawTextCentered(won ? "YOU WIN!" : "GAME OVER!", SCREEN_W * 0.5f, modal.y + 28.0f, 42.0f, accent);
    drawTextCentered(won ? "Everyone crossed the bridge safely!" : "The bridge has collapsed!", SCREEN_W * 0.5f, modal.y + 78.0f, 17.0f, COL_TEXT_MUTED);

    Rectangle report = {modal.x + 40.0f, modal.y + 118.0f, modal.width - 80.0f, 252.0f};
    DrawRectangleRounded(report, 0.06f, 6, (Color){15, 23, 42, 230});
    DrawRectangleRoundedLinesEx(report, 0.06f, 6, 1.0f, COL_BORDER);

    float lx = report.x + 24.0f;
    float rx = report.x + report.width - 24.0f;
    float ry = report.y + 18.0f;

    const char *labels[6] = {
        "People Crossed",
        "Remaining Bridge Health",
        "Total Operations",
        "Bonus Points",
        "Penalty Points",
        "Final Score (Max 106)"
    };
    char values[6][32];
    snprintf(values[0], 32, "%d / %d", crossed, totalPeople);
    snprintf(values[1], 32, "%d%%", bridgeHealth);
    snprintf(values[2], 32, "%d", operations);
    snprintf(values[3], 32, "+%d", bonusPoints);
    snprintf(values[4], 32, "-%d", penaltyPoints);
    snprintf(values[5], 32, "%d", score);

    for (int i = 0; i < 6; i++)
    {
        float rowY = ry + i * 32.0f;
        drawTextUI(labels[i], lx, rowY, 16.0f, (i == 5) ? COL_TEXT_MAIN : COL_TEXT_MUTED);
        float vw = measureTextUI(values[i], 17.0f);
        drawTextUI(values[i], rx - vw, rowY, 17.0f, (i == 5) ? accent : COL_TEXT_MAIN);
    }

    Color ratingCol = COL_TEXT_MAIN;
    const char *rating = getRatingText(&ratingCol);
    char ratingLine[64];
    snprintf(ratingLine, sizeof(ratingLine), "Rating: %s", rating);
    drawTextCentered(ratingLine, SCREEN_W * 0.5f, report.y + 216.0f, 18.0f, ratingCol);

    float btnY = modal.y + modal.height - 84.0f;
    if (drawButton((Rectangle){modal.x + 48.0f, btnY, 200.0f, 52.0f}, "Play Again", "[N]", (Color){22, 163, 74, 255}, 1) || IsKeyPressed(KEY_N))
    {
        initializePeople();
    }
    if (drawButton((Rectangle){modal.x + modal.width - 248.0f, btnY, 200.0f, 52.0f}, "Home Screen", "[ESC]", (Color){51, 65, 85, 255}, 1) || IsKeyPressed(KEY_ESCAPE))
    {
        currentScreen = SCREEN_HOME;
    }
}

void renderPlayScreen(float timeSec)
{
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, COL_BG_DARK);

    drawTopHud();

    // Main Bridge Scene (left-upper area)
    Rectangle sceneRect = {20.0f, 102.0f, 895.0f, 345.0f};
    drawScenicWorld(sceneRect, timeSec);

    // Stack Panel (right side)
    Rectangle stackRect = {930.0f, 102.0f, 330.0f, 345.0f};
    drawStackPanel(stackRect);

    // Circular Queue Panel (bottom-left)
    Rectangle queueRect = {20.0f, 462.0f, 895.0f, 168.0f};
    drawQueuePanel(queueRect);

    // Status Banner (bottom-right above/inside info card)
    Rectangle logRect = {930.0f, 462.0f, 330.0f, 168.0f};
    DrawRectangleRounded(logRect, 0.08f, 8, COL_PANEL);
    DrawRectangleRoundedLinesEx(logRect, 0.08f, 8, 1.5f, COL_BORDER);
    drawTextUI("NEXT IN QUEUE & LOG", logRect.x + 16.0f, logRect.y + 12.0f, 16.0f, COL_ACCENT_BLUE);

    if (!isQueueEmpty())
    {
        struct Person nxt = peek();
        char nxtTxt[64];
        snprintf(nxtTxt, sizeof(nxtTxt), "Front: P%d%s (%d%% dmg)", nxt.id, nxt.isHeavy ? "-H" : "", nxt.damage);
        drawTextUI(nxtTxt, logRect.x + 16.0f, logRect.y + 42.0f, 16.0f, nxt.isHeavy ? COL_ACCENT_AMBER : COL_ACCENT_GREEN);
    }
    else
    {
        drawTextUI("Front: Queue is empty", logRect.x + 16.0f, logRect.y + 42.0f, 16.0f, COL_TEXT_MUTED);
    }

    // Word-wrap status message neatly into 2-3 lines
    char line1[48] = {0}, line2[48] = {0}, line3[48] = {0};
    int len = (int)strlen(statusMessage);
    int split1 = (len > 36) ? 36 : len;
    if (len > 36)
    {
        while (split1 > 0 && statusMessage[split1] != ' ') split1--;
        if (split1 == 0) split1 = 36;
    }
    memcpy(line1, statusMessage, (size_t)split1);
    line1[split1] = '\0';

    if (len > split1)
    {
        const char *rem = statusMessage + split1 + (statusMessage[split1] == ' ' ? 1 : 0);
        int remLen = (int)strlen(rem);
        int split2 = (remLen > 36) ? 36 : remLen;
        if (remLen > 36)
        {
            while (split2 > 0 && rem[split2] != ' ') split2--;
            if (split2 == 0) split2 = 36;
        }
        memcpy(line2, rem, (size_t)split2);
        line2[split2] = '\0';
        if (remLen > split2)
        {
            snprintf(line3, sizeof(line3), "%s", rem + split2 + (rem[split2] == ' ' ? 1 : 0));
        }
    }

    drawTextUI(line1, logRect.x + 16.0f, logRect.y + 78.0f, 14.0f, statusColor);
    if (line2[0]) drawTextUI(line2, logRect.x + 16.0f, logRect.y + 98.0f, 14.0f, statusColor);
    if (line3[0]) drawTextUI(line3, logRect.x + 16.0f, logRect.y + 118.0f, 14.0f, statusColor);

    // Action Control Bar (bottom row)
    int canAct = (gameOver == 0 && activeAnim == ANIM_NONE);
    float btnY = 648.0f;
    float btnH = 56.0f;

    if (drawButton((Rectangle){20.0f, btnY, 210.0f, btnH}, "Cross Bridge", "Space / 1  (+10/+20)", (Color){22, 163, 74, 255}, canAct && !isQueueEmpty())
        || (canAct && (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_SPACE))))
    {
        crossBridgeAction();
    }

    if (drawButton((Rectangle){244.0f, btnY, 210.0f, btnH}, "Push to Stack", "Key 2 / S  (-2 pts)", (Color){126, 34, 206, 255}, canAct && !isQueueEmpty() && !isStackFull())
        || (canAct && (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_S))))
    {
        moveToStackAction();
    }

    if (drawButton((Rectangle){468.0f, btnY, 210.0f, btnH}, "Pop to Queue", "Key 3 / Q  (-2 pts)", (Color){2, 132, 199, 255}, canAct && !isStackEmpty() && !isQueueFull())
        || (canAct && (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_Q))))
    {
        moveToQueueAction();
    }

    if (drawButton((Rectangle){692.0f, btnY, 223.0f, btnH}, "Move to Rear", "Key 4 / R  (-3 pts)", (Color){217, 119, 6, 255}, canAct && queueCount() > 1)
        || (canAct && (IsKeyPressed(KEY_FOUR) || IsKeyPressed(KEY_R))))
    {
        moveToRearAction();
    }

    if (drawButton((Rectangle){930.0f, btnY, 160.0f, btnH}, "Restart", "Key N", (Color){51, 65, 85, 255}, activeAnim == ANIM_NONE)
        || (gameOver == 0 && activeAnim == ANIM_NONE && IsKeyPressed(KEY_N)))
    {
        initializePeople();
    }

    if (drawButton((Rectangle){1100.0f, btnY, 160.0f, btnH}, "Home", "Key ESC", (Color){71, 85, 105, 255}, activeAnim == ANIM_NONE)
        || (gameOver == 0 && activeAnim == ANIM_NONE && IsKeyPressed(KEY_ESCAPE)))
    {
        currentScreen = SCREEN_HOME;
    }

    drawTextCentered("Goal: Push Heavy (P#-H) to Stack, cross all 6 Normal people first, Pop Heavy back, then cross Heavy last for +30 Strategic Bonus!",
                     SCREEN_W * 0.5f, 722.0f, 14.0f, COL_TEXT_MUTED);

    drawEffects();

    if (gameOver != 0 && activeAnim == ANIM_NONE)
    {
        drawGameOverOverlay();
    }
}

// ===================================
// MAIN ENTRY POINT
// ===================================

int main(void)
{
    srand((unsigned int)time(NULL));

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "CrossMe v1.6.0 - Graphical Edition");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL); // Let ESC navigate back to Home instead of closing app

    // Load crisp system font if available on Windows
    const char *fontPaths[] = {
        "C:\\Windows\\Fonts\\segoeuib.ttf",
        "C:\\Windows\\Fonts\\segoeui.ttf",
        "C:\\Windows\\Fonts\\arialbd.ttf",
        "C:\\Windows\\Fonts\\arial.ttf"
    };
    for (int i = 0; i < 4; i++)
    {
        if (FileExists(fontPaths[i]))
        {
            uiFont = LoadFontEx(fontPaths[i], 48, NULL, 0);
            SetTextureFilter(uiFont.texture, TEXTURE_FILTER_BILINEAR);
            hasCustomFont = 1;
            break;
        }
    }

    initializePeople();

    while (!WindowShouldClose() && !shouldExit)
    {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;
        float timeSec = (float)GetTime();

        if (currentScreen == SCREEN_PLAY)
        {
            updateAnimations(dt);
            updateEffects(dt);
        }

        BeginDrawing();
        ClearBackground(COL_BG_DARK);

        switch (currentScreen)
        {
            case SCREEN_HOME:
                renderHomeScreen(timeSec);
                break;
            case SCREEN_PLAY:
                renderPlayScreen(timeSec);
                break;
            case SCREEN_INSTRUCTIONS:
                renderInstructionsScreen();
                break;
            case SCREEN_ABOUT:
                renderAboutScreen();
                break;
        }

        EndDrawing();
    }

    if (hasCustomFont)
    {
        UnloadFont(uiFont);
    }

    CloseWindow();
    return 0;
}
