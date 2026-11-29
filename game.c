//---------------------------------------------------------
// file:	game.c
// author:	Gabriel Koh Quan Kai, Muhd Nur Aiman Bin Azmi, Ng Jia Hock, Krishen T Selven
// email:	gabrielquankai.koh@digipen.edu, m.binazmi@digipen.edu, jiahock.ng@digipen.edu ,k.selvan@digipen.edu
//
// brief:	Logic for running the game
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------
#include "cprocessing.h"
#include "game.h"
#include "levelcomplete.h"
#include "levelfailed.h"
#include "levelselect.h"
#include "progress.h"
#include "utils.h"
#include <math.h>
#include <stdio.h>
#include <time.h>
#include "questions.h"

#define PLAYER_DIAMETER  150.0f
#define BULLET_DIAMETER  16.0f
#define BULLET_DRAW_SIZE 100.0f   /* visual, can be bigger to show padding without affecting hits */
#define TARGET_DIAMETER  150.0f
#define TARGET_DRAW_SIZE 200.0f   /* visual, can be bigger to show padding without affecting hits */
#define BULLET_SPEED     600.0f
#define BUTTON_DIAMETER  40.0f

#define MAX_AMMO          3
#define AMMO_CAP          5
#define AMMO_ICON_W     90.0f
#define AMMO_ICON_H     90.0f
#define AMMO_ICON_STEP  30.0f
#define PEN_EXTRA_GAP 15.0f   /* tweak to taste */


#define MAX_ENEMIES  4
#define MAX_WALLS    5
#define MAX_BOXES    3
#define MAX_DOORS    2
#define MAX_POWERUPS 4  

#define POWERUP_BOX_DIAMETER 100.0f
#define POWERUP_BOX_DRAW_SIZE 300.0f

/* scattershot powerup: the box that was hit bursts into small shrapnel */
#define SCATTER_COUNT       3                              /* shrapnel per burst */
#define SHRAPNEL_MAX        (MAX_POWERUPS * SCATTER_COUNT) /* most that can exist at once */
#define SHRAPNEL_DIAMETER   10.0f    /* collision, smaller than the bullet's */
#define SHRAPNEL_DRAW_SIZE  60.0f    /* visual, smaller than the bullet's picture */
#define SHRAPNEL_SPEED      BULLET_SPEED

/* boss (level 6) */
#define BOSS_MAX_LIVES        3
#define BOSS_DIAMETER         150.0f   /* collision */
#define BOSS_DRAW_SIZE        220.0f   /* visual, bigger than the hitbox like TARGET_DRAW_SIZE */
#define BOSS_LEVEL_AMMO       5        /* the boss takes 3 hits, so 5 bullets leaves 2 spare for misses, no powerups needed */

/* where the boss is allowed to land when he teleports */
#define BOSS_MARGIN_SIDE      40.0f    /* gap between his edge and the left/right of the window */
#define BOSS_MARGIN_TOP       90.0f    /* leaves room for the life pips above him */
#define BOSS_MARGIN_BOTTOM    160.0f   /* keeps him clear of the ammo icons */
#define BOSS_CLEARANCE        30.0f    /* breathing room kept around him when he lands */
#define BOSS_PLAYER_CLEARANCE 120.0f   /* extra distance kept away from the player */
#define BOSS_MIN_JUMP         350.0f   /* a teleport must move him at least this far */
#define BOSS_START_MIN_X      0.6f     /* his FIRST spot is on the right side: at least this fraction of the window width across */
#define BOSS_TELEPORT_TRIES   500       /* random spots tried per pass */

#define BOSS_PIP_SIZE         26.0f
#define BOSS_PIP_STEP         40.0f

/* area covered by the 1x/2x speed button (same numbers Game_Update uses for it) */
#define UI_SPEED_X 75.0f
#define UI_SPEED_Y 735.0f
#define UI_SPEED_W 260.0f
#define UI_SPEED_H 90.0f

#define OPTION_COUNT 4
#define OPTION_BTN_W 900.0f
#define OPTION_BTN_H 80.0f
#define OPTION_GAP   20.0f
#define QUESTION_BOX_W 1000.0f

#define BOSS_MOVE_SPEED  250.0f   /* pixels per second, up and down */

static int   bossMoving;          /* 1 = boss slides up/down instead of teleporting */
static float bossMinY, bossMaxY;
static float bossMoveDir;         /* +1 = down, -1 = up */

// for the image rendering
static CP_Image playerImage;
static CP_Image enemyImage;
static CP_Image bossImage;
static CP_Image shrapnelImage;
static CP_Image powerupBoxImage;
static CP_Image bulletImage;
static CP_Image bulletPierceImage;
static CP_Image bulletAmmoImage;
static CP_Image bulletPierceAmmoImage;
static CP_Image markerImage;
static CP_Image speedBtn1xImage;
static CP_Image speedBtn2xImage;

static int   awaitingQuestion;   /* 1 while the MCQ popup is showing, pauses the game */
static int   correctOption;      /* index 0-3 of the correct answer this question */


static float optionX[OPTION_COUNT];
static float optionY[OPTION_COUNT];

static int questionsLoaded;
static const Question* currentQuestion;      /* NULL = questions.json missing/empty, falls back to "What is A?" */
static int             optionOrder[OPTION_COUNT];   /* screen slot -> index into currentQuestion->options (shuffled) */

static CP_Sound shootSound;
static CP_Sound enemyDeathSound;
static CP_Sound enemyDamageSound;
static CP_Sound powerupSound;

/* Represents the player's active projectile, tracking position, velocity, active state, and piercing mode. */
typedef struct
{
    CP_Vector pos;
    CP_Vector vel;
    int       active;
    int       piercing;   /* 1 for the rest of this flight once picked up */
} Bullet;

/* Represents a standard enemy target with its world position and whether it has been hit. */
typedef struct
{
    CP_Vector pos;
    int       hit;
} Target;

/* Represents an axis-aligned rectangular obstacle (used for walls and crates) with center position and dimensions. */
typedef struct
{
    CP_Vector pos;
    float     w, h;
} Rect;   /* shared shape for walls and boxes */

/* Represents a toggleable barrier that blocks projectiles until its linked button is pressed. */
typedef struct
{
    CP_Vector pos;
    float     w, h;
    int       open;
} Door;

/* Represents a circular trigger switch that opens its corresponding door when struck by a projectile. */
typedef struct
{
    CP_Vector pos;
    int       pressed;
} Button;  /* buttons[i] always controls doors[i] */

/* Represents a mystery powerup crate that grants a reward or triggers a trivia question when hit. */
typedef struct
{
    CP_Vector pos;
    int       active;
} Powerup;   /* always a powerup box now */

/* Represents the multi-hit boss enemy with its position, remaining lives, and active status. */
typedef struct
{
    CP_Vector pos;
    int       lives;    /* BOSS_MAX_LIVES counting down to 0; at 0 he is defeated */
    int       active;   /* 1 only on the boss level */
} Boss;

/* Represents an individual bouncing projectile shard spawned by the scattershot powerup. */
typedef struct
{
    CP_Vector pos;
    CP_Vector vel;
    int       active;
} Shrapnel;

/* Enumerates the three possible powerup rewards granted by crates or trivia questions. */
typedef enum { REWARD_RELOAD, REWARD_PIERCE, REWARD_SCATTER } Reward;

// Global game state variables
static Target  targets[MAX_ENEMIES];
static Rect    walls[MAX_WALLS];
static Rect    boxes[MAX_BOXES];
static Door    doors[MAX_DOORS];
static Button  buttons[MAX_DOORS];
static Powerup powerups[MAX_POWERUPS];
static Boss    boss;
static Shrapnel  shrapnel[SHRAPNEL_MAX];
static CP_Vector lastBoxPos;   /* where a powerup box was last hit: a scatter won from the question launches from here */

static int enemyCount, wallCount, boxCount, doorCount, powerupCount;

static CP_Vector playerPos;
static Bullet    bullet;
static int       aiming;
static int       ammo;
static int       levelStartAmmo;   /* bullets this level starts with */
static int       pierceAmmo;        /* how many of our ammmo are pens*/
static int       usePen;          /* 1: the next fired bullet is a pen, not a pencil */
static int       seeded;           /* random generator seeded yet? */
static int speedBoosted;   /* 1 = current bullet is at 2x speed */
static float clearTimer;   /* time since the last enemy died, before showing the menu */

/* ---------------------------------------------------------- */
/* aiming */

/*!
@brief Computes a normalized 2D direction vector pointing from a start point toward a target point.
@author Gabriel Koh Quan Kai
@param from The origin point.
@param to The target point to aim toward.
@return A unit-length CP_Vector pointing from `from` to `to`, or `(0, -1)` if the points coincide.
*//*______________________________________________________________________*/
static CP_Vector AimDirection(CP_Vector from, CP_Vector to)
{
    float dx = to.x - from.x;
    float dy = to.y - from.y;
    float len = sqrtf(dx * dx + dy * dy);

    if (len < 0.0001f)
        return CP_Vector_Set(0.0f, -1.0f);

    return CP_Vector_Set(dx / len, dy / len);
}

/* Adds n bullets to the player's ammo without going over the cap. The cap
   is AMMO_CAP, or the level's starting ammo if that is higher. Ammo already
   at or above the cap is left unchanged. */
static void AddAmmo(int n)
{
    /* the cap is never lower than what the level started with, and picking up
       a reload never *reduces* the stock (level 6 starts above AMMO_CAP) */
    int cap = (levelStartAmmo > AMMO_CAP) ? levelStartAmmo : AMMO_CAP;

    if (ammo + n > cap)
    {
        if (ammo < cap)
            ammo = cap;
    }
    else
        ammo += n;
}

/*!
@brief Generates a random integer index in the range [0, count - 1].
@author Gabriel Koh Quan Kai
@param count The exclusive upper bound for the random index.
@return A random integer between 0 and `count - 1`.
*//*______________________________________________________________________*/
static int RandomIndex(int count)
{
    int i = (int)CP_Random_RangeFloat(0.0f, (float)count);

    return (i >= count) ? count - 1 : i;
}

/* Scattershot: launches SCATTER_COUNT pieces of shrapnel from the given
   point in random directions, and resets the speed to 1x. */
static void LaunchShrapnel(CP_Vector from)
{
    int s, made = 0;
    speedBoosted = 0;

    for (s = 0; s < SHRAPNEL_MAX && made < SCATTER_COUNT; s++)
    {
        float angle;

        if (shrapnel[s].active)
            continue;

        angle = CP_Random_RangeFloat(0.0f, 6.2831853f);   /* any direction at all */

        shrapnel[s].pos = from;
        shrapnel[s].vel = CP_Vector_Set(cosf(angle) * SHRAPNEL_SPEED, sinf(angle) * SHRAPNEL_SPEED);
        shrapnel[s].active = 1;
        made++;
    }
}

/*!
@brief Plays the powerup sound effect and applies the specified reward to the player.
@author Gabriel Koh Quan Kai
@param reward The type of reward to grant (reload, pierce, or scatter).
@param boxPos The world position of the powerup crate, used as the origin for scattershot shrapnel.
@return void
*//*______________________________________________________________________*/
static void GrantReward(Reward reward, CP_Vector boxPos)
{
    CP_Sound_Play(powerupSound);
    switch (reward)
    {
    case REWARD_RELOAD:
        AddAmmo(2);
        break;

    case REWARD_PIERCE:
        pierceAmmo += 1;     /* one more pen for the pen/pencil swap (E key) */
        AddAmmo(1);          /* and the bullet that hit the box is refunded */
        break;

    case REWARD_SCATTER:
        LaunchShrapnel(boxPos);
        break;
    }
}
/*
Opens the question popup.
1. Pauses the game (awaitingQuestion = 1).
2. Asks the Question system for a random, not-recently-used question.
3. Shuffles the ORDER the four options are shown in, so the correct answer
      is not always in the same slot. The Question data itself is never
      modified (it is const and shared); only optionOrder changes.
4. Records which screen slot now holds the correct answer in correctOption.
   If no questions were loaded (currentQuestion == NULL) a fallback
   "What is A?" popup is used where option 0 (A) is correct, so the game
   never gets stuck waiting on a missing questions.json.*/

static void AskQuestion(void) {
    int i;

    //freezes updates; DrawQuestionPopup now runs each frame
    awaitingQuestion = 1;

    //NULL if nothing is loaded
    currentQuestion = Questions_Pick();

    //start with the identity order: slot i shows option i
    for (i = 0; i < OPTION_COUNT; i++)
        optionOrder[i] = i;

    if (!currentQuestion)
    {
        correctOption = 0;   /* fallback: "What is A?" -> option A */
        return;
    }

    /* isher-Yates shuffle: walk from the last slot down to slot 1 and swap each
       slot with a random slot at or before it. This gives every ordering the
       same probability (a naive "swap with any slot" shuffle would be biased).*/
    for (i = OPTION_COUNT - 1; i > 0; i--)
    {

        //random slot in [0,i]
        int j = RandomIndex(i + 1);

        //swap optionOrder[i] and optionOrder[j]
        int t = optionOrder[i];
        optionOrder[i] = optionOrder[j];
        optionOrder[j] = t;
    }
    /* Find the slot that now shows the original correct option.
  optionOrder[slot] holds the original option index, so the slot whose
  entry equals currentQuestion->answer is the one the player must click. */
    for (i = 0; i < OPTION_COUNT; i++)
        if (optionOrder[i] == currentQuestion->answer)
            correctOption = i;
}

/*!
@brief Rolls a random outcome when a powerup crate is broken, granting an immediate reward or opening a trivia question.
@author Gabriel Koh Quan Kai
@param boxPos The world coordinates of the broken powerup crate.
@return void
*//*______________________________________________________________________*/
static void TriggerPowerupBox(CP_Vector boxPos)
{
    int roll = RandomIndex(6);

    lastBoxPos = boxPos;

    if (roll == 0)
        GrantReward(REWARD_RELOAD, boxPos);
    else if (roll == 1)
        GrantReward(REWARD_PIERCE, boxPos);
    else if (roll == 2)
        GrantReward(REWARD_SCATTER, boxPos);
    else
    {
        /* rolls 3, 4 and 5: 3 in 6, i.e. a 1/2 chance
        question system: the reward is granted later, in DrawQuestionPopup,
        only if the player answers correctly */
        AskQuestion();
    }
}

/* ---------------------------------------------------------- */
/* collision: one shared rectangle-vs-bullet resolver, used for
   walls, boxes, and closed doors */
/*!
@brief Resolves circle-vs-AABB collision by pushing the circle out along the minimum penetration axis and reflecting its velocity.
@author Gabriel Koh Quan Kai
@param pos Pointer to the projectile's current center position.
@param vel Pointer to the projectile's current velocity vector.
@param r Collision radius of the projectile.
@param rectPos Center position of the target rectangle.
@param w Width of the target rectangle.
@param h Height of the target rectangle.
@return void
*//*______________________________________________________________________*/
static void ResolveRectCollision(CP_Vector* pos, CP_Vector* vel, float r,
    CP_Vector rectPos, float w, float h)
{
    float left = rectPos.x - w / 2.0f - r;
    float right = rectPos.x + w / 2.0f + r;
    float top = rectPos.y - h / 2.0f - r;
    float bottom = rectPos.y + h / 2.0f + r;

    if (pos->x < left || pos->x > right ||
        pos->y < top || pos->y > bottom)
        return;

    float penLeft = pos->x - left;
    float penRight = right - pos->x;
    float penTop = pos->y - top;
    float penBottom = bottom - pos->y;

    float minPenX = (penLeft < penRight) ? penLeft : penRight;
    float minPenY = (penTop < penBottom) ? penTop : penBottom;

    if (minPenX < minPenY)
    {
        pos->x = (penLeft < penRight) ? left : right;
        vel->x = -vel->x;
    }
    else
    {
        pos->y = (penTop < penBottom) ? top : bottom;
        vel->y = -vel->y;
    }
}

/* Reflection for ANY projectile (the bullet and every piece of shrapnel use this,
   so they all bounce in exactly the same way).
   The window edges always bounce; walls, boxes and closed doors bounce unless
   the projectile pierces. There is no bottom edge: falling off it is a miss. */
static void BounceProjectile(CP_Vector* pos, CP_Vector* vel, float r, int piercing)
{
    float w = (float)CP_System_GetWindowWidth();
    int   i;

    if (pos->x - r < 0.0f) { pos->x = r;     vel->x = -vel->x; }
    else if (pos->x + r > w) { pos->x = w - r; vel->x = -vel->x; }
    if (pos->y - r < 0.0f) { pos->y = r;     vel->y = -vel->y; }

    if (piercing)
        return;

    for (i = 0; i < wallCount; i++)
        ResolveRectCollision(pos, vel, r, walls[i].pos, walls[i].w, walls[i].h);

    for (i = 0; i < boxCount; i++)
        ResolveRectCollision(pos, vel, r, boxes[i].pos, boxes[i].w, boxes[i].h);

    for (i = 0; i < doorCount; i++)
        if (!doors[i].open)
            ResolveRectCollision(pos, vel, r, doors[i].pos, doors[i].w, doors[i].h);
}

/*!
@brief Checks if a projectile overlaps any unpressed switch button and opens its corresponding door.
@author Gabriel Koh Quan Kai
@param pos Center position of the projectile.
@param r Collision radius of the projectile.
@return void
*//*______________________________________________________________________*/
static void PressButtons(CP_Vector pos, float r)
{
    int i;

    for (i = 0; i < doorCount; i++)
    {
        if (!buttons[i].pressed &&
            AreCirclesIntersecting(pos.x, pos.y, r,
                buttons[i].pos.x, buttons[i].pos.y, BUTTON_DIAMETER / 2.0f))
        {
            buttons[i].pressed = 1;
            doors[i].open = 1;
        }
    }
}

/* ---------------------------------------------------------- */
/* boss: random teleport */

/*!
@brief Tests whether a circle intersects a centered axis-aligned rectangle.
@author Gabriel Koh Quan Kai
@param c Center position of the circle.
@param r Radius of the circle.
@param rectPos Center position of the rectangle.
@param w Width of the rectangle.
@param h Height of the rectangle.
@return 1 if the circle overlaps the rectangle, 0 otherwise.
*//*______________________________________________________________________*/
static int CircleOverlapsRect(CP_Vector c, float r, CP_Vector rectPos, float w, float h)
{
    /* closest point on the rectangle to the circle's center */
    float nearX = CP_Math_ClampFloat(c.x, rectPos.x - w / 2.0f, rectPos.x + w / 2.0f);
    float nearY = CP_Math_ClampFloat(c.y, rectPos.y - h / 2.0f, rectPos.y + h / 2.0f);
    float dx = c.x - nearX;
    float dy = c.y - nearY;

    return (dx * dx + dy * dy < r * r);
}

/*!
@brief Verifies whether a candidate teleport position for the boss is free of walls, boxes, doors, buttons, enemies, powerups, the player, and UI elements.
@author Gabriel Koh Quan Kai
@param p Candidate center coordinates for the boss.
@return 1 if the spot is clear, 0 if obstructed.
*//*______________________________________________________________________*/
static int IsBossSpotFree(CP_Vector p)
{
    float r = BOSS_DIAMETER / 2.0f + BOSS_CLEARANCE;
    int   i;

    for (i = 0; i < wallCount; i++)
        if (CircleOverlapsRect(p, r, walls[i].pos, walls[i].w, walls[i].h))
            return 0;

    for (i = 0; i < boxCount; i++)
        if (CircleOverlapsRect(p, r, boxes[i].pos, boxes[i].w, boxes[i].h))
            return 0;

    for (i = 0; i < doorCount; i++)
    {
        /* an open door no longer blocks anything, so only closed ones count */
        if (!doors[i].open &&
            CircleOverlapsRect(p, r, doors[i].pos, doors[i].w, doors[i].h))
            return 0;

        if (AreCirclesIntersecting(p.x, p.y, r,
            buttons[i].pos.x, buttons[i].pos.y, BUTTON_DIAMETER / 2.0f))
            return 0;
    }

    for (i = 0; i < enemyCount; i++)
        if (!targets[i].hit &&
            AreCirclesIntersecting(p.x, p.y, r,
                targets[i].pos.x, targets[i].pos.y, TARGET_DIAMETER / 2.0f))
            return 0;

    for (i = 0; i < powerupCount; i++)
        if (powerups[i].active &&
            AreCirclesIntersecting(p.x, p.y, r,
                powerups[i].pos.x, powerups[i].pos.y, POWERUP_BOX_DIAMETER / 2.0f))
            return 0;

    /* stay away from the player (his shots start there) */
    if (AreCirclesIntersecting(p.x, p.y, r,
        playerPos.x, playerPos.y, PLAYER_DIAMETER / 2.0f + BOSS_PLAYER_CLEARANCE))
        return 0;

    /* stay out from under the speed button */
    if (CircleOverlapsRect(p, r, CP_Vector_Set(UI_SPEED_X, UI_SPEED_Y), UI_SPEED_W, UI_SPEED_H))
        return 0;

    return 1;
}

/*!
@brief Relocates the boss to a valid random unobstructed position within the window, enforcing a minimum horizontal coordinate and jump distance when possible.
@author Gabriel Koh Quan Kai
@param minX Minimum x-coordinate bound for the first two search passes.
@return void
*//*______________________________________________________________________*/
static void TeleportBoss(float minX)
{
    float w = (float)CP_System_GetWindowWidth();
    float h = (float)CP_System_GetWindowHeight();
    float r = BOSS_DIAMETER / 2.0f;
    float right = w - BOSS_MARGIN_SIDE - r;
    int   pass, tries;

    for (pass = 0; pass < 3; pass++)
    {
        float left = BOSS_MARGIN_SIDE + r;

        if (pass < 2 && minX > left)
            left = minX;
        if (left >= right)
            continue;                       /* nothing fits on that side: next pass */

        for (tries = 0; tries < BOSS_TELEPORT_TRIES; tries++)
        {
            CP_Vector p = CP_Vector_Set(
                CP_Random_RangeFloat(left, right),
                CP_Random_RangeFloat(BOSS_MARGIN_TOP + r, h - BOSS_MARGIN_BOTTOM - r));

            if (pass == 0 && CP_Vector_Distance(p, boss.pos) < BOSS_MIN_JUMP)
                continue;

            if (IsBossSpotFree(p))
            {
                boss.pos = p;
                return;
            }
        }
    }
    /* no free spot at all (only happens in very small windows): he stays put */
}

/*!
@brief Decrements the boss's life count on hit, playing damage/death audio and triggering a teleport if the boss is stationary and still alive.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
static void HitBoss(void)
{
    boss.lives--;

    if (boss.lives > 0)
    {
        CP_Sound_Play(enemyDamageSound);
        if (!bossMoving)
            TeleportBoss(0.0f);          /* anywhere free */
    }
    else
        CP_Sound_Play(enemyDeathSound);
}

/* Moving boss: slides the boss up and down between bossMinY and bossMaxY,
   reversing direction at each limit. Does nothing if the boss is inactive,
   defeated or not a moving boss. dt is the frame time in seconds. */
static void UpdateBoss(float dt)
{
    float h = (float)CP_System_GetWindowHeight();
    float r = BOSS_DIAMETER / 2.0f;
    float top = BOSS_MARGIN_TOP + r;
    float bottom = h - BOSS_MARGIN_BOTTOM - r;

    if (!boss.active || boss.lives <= 0 || !bossMoving)
        return;

    boss.pos.y += bossMoveDir * BOSS_MOVE_SPEED * dt;

    if (boss.pos.y < bossMinY)
    {
        boss.pos.y = bossMinY; bossMoveDir = 1.0f;
    }
    else if (boss.pos.y > bossMaxY)
    {
        boss.pos.y = bossMaxY; bossMoveDir = -1.0f;
    }
}

/*!
@brief Advances the active bullet's position and resolves bounces, buttons, powerup crates, enemies, and boss hits.
@author Gabriel Koh Quan Kai
@param dt Frame delta time in seconds.
@return void
*//*______________________________________________________________________*/
static void UpdateBullet(float dt)
{
    float r = BULLET_DIAMETER / 2.0f;
    int   i;

    if (!bullet.active)
        return;

    bullet.pos.x += bullet.vel.x * dt;
    bullet.pos.y += bullet.vel.y * dt;

    /* window edges, walls, boxes and closed doors (the last three are skipped while piercing) */
    BounceProjectile(&bullet.pos, &bullet.vel, r, bullet.piercing);

    /* buttons: always checked, piercing or not */
    PressButtons(bullet.pos, r);

    /* powerup boxes: always checked */
    for (i = 0; i < powerupCount; i++)
    {
        if (!powerups[i].active)
            continue;

        if (AreCirclesIntersecting(bullet.pos.x, bullet.pos.y, r,
            powerups[i].pos.x, powerups[i].pos.y, POWERUP_BOX_DIAMETER / 2.0f))
        {
            powerups[i].active = 0;
            bullet.active = 0;   /* the box always consumes the bullet */
            TriggerPowerupBox(powerups[i].pos);
        }
    }

    /* missed: fell off the bottom */
    if (bullet.pos.y - r > (float)CP_System_GetWindowHeight())
        bullet.active = 0;

    /* targets */
    for (i = 0; i < enemyCount; i++)
    {
        if (!targets[i].hit &&
            AreCirclesIntersecting(bullet.pos.x, bullet.pos.y, r,
                targets[i].pos.x, targets[i].pos.y, TARGET_DIAMETER / 2.0f))
        {
            targets[i].hit = 1;
            bullet.active = 0;
            CP_Sound_Play(enemyDeathSound);
        }
    }

    /* boss: every hit costs him a life and uses up the bullet;
       if he survives, he teleports to a free spot */
    if (bullet.active && boss.active && boss.lives > 0 &&
        AreCirclesIntersecting(bullet.pos.x, bullet.pos.y, r,
            boss.pos.x, boss.pos.y, BOSS_DIAMETER / 2.0f))
    {
        bullet.active = 0;
        HitBoss();
    }
}

/*!
@brief Checks whether any scattershot shrapnel pieces are currently active in flight.
@author Gabriel Koh Quan Kai
@return 1 if at least one shrapnel piece is active, 0 otherwise.
*//*______________________________________________________________________*/
static int ShrapnelFlying(void)
{
    int s;

    for (s = 0; s < SHRAPNEL_MAX; s++)
        if (shrapnel[s].active)
            return 1;

    return 0;
}

/* shrapnel: bounces like the bullet, kills a normal enemy on contact,
   and costs the boss one life per piece that hits him.
   It passes straight through powerup boxes (no chain reactions). */
static void UpdateShrapnel(float dt)
{
    float r = SHRAPNEL_DIAMETER / 2.0f;
    int   s, i;

    for (s = 0; s < SHRAPNEL_MAX; s++)
    {
        Shrapnel* p = &shrapnel[s];

        if (!p->active)
            continue;

        p->pos.x += p->vel.x * dt;
        p->pos.y += p->vel.y * dt;

        BounceProjectile(&p->pos, &p->vel, r, 0);
        PressButtons(p->pos, r);

        /* missed: fell off the bottom */
        if (p->pos.y - r > (float)CP_System_GetWindowHeight())
        {
            p->active = 0;
            continue;
        }

        /* normal enemies: one hit and they are down */
        for (i = 0; i < enemyCount; i++)
        {
            if (!targets[i].hit &&
                AreCirclesIntersecting(p->pos.x, p->pos.y, r,
                    targets[i].pos.x, targets[i].pos.y, TARGET_DIAMETER / 2.0f))
            {
                targets[i].hit = 1;
                p->active = 0;
                CP_Sound_Play(enemyDeathSound);
                break;
            }
        }
        if (!p->active)
            continue;

        /* boss: 1 life, same as a bullet */
        if (boss.active && boss.lives > 0 &&
            AreCirclesIntersecting(p->pos.x, p->pos.y, r,
                boss.pos.x, boss.pos.y, BOSS_DIAMETER / 2.0f))
        {
            p->active = 0;
            HitBoss();
        }
    }
}

/* Raycast a circle of radius r along (origin + t * dir) against a centered rectangle.
   Returns 1 if hit closer than *bestT, updating *bestT and *bestNormal. */
static int RaycastRect(CP_Vector origin, CP_Vector dir, float r,
    CP_Vector rectPos, float w, float h,
    float* bestT, CP_Vector* bestNormal)
{
    float minX = rectPos.x - w * 0.5f - r;
    float maxX = rectPos.x + w * 0.5f + r;
    float minY = rectPos.y - h * 0.5f - r;
    float maxY = rectPos.y + h * 0.5f + r;

    float tMin = 0.0f;
    float tMax = *bestT;
    CP_Vector hitNormal = CP_Vector_Set(0.0f, 0.0f);

    /* X slab */
    if (fabsf(dir.x) < 1e-6f)
    {
        if (origin.x < minX || origin.x > maxX)
            return 0;
    }
    else
    {
        float invD = 1.0f / dir.x;
        float t1 = (minX - origin.x) * invD;
        float t2 = (maxX - origin.x) * invD;
        CP_Vector n = CP_Vector_Set(-1.0f, 0.0f);

        if (t1 > t2)
        {
            float tmp = t1; t1 = t2; t2 = tmp;
            n.x = 1.0f;
        }
        if (t1 > tMin)
        {
            tMin = t1;
            hitNormal = n;
        }
        if (t2 < tMax)
            tMax = t2;
        if (tMin > tMax)
            return 0;
    }

    /* Y slab */
    if (fabsf(dir.y) < 1e-6f)
    {
        if (origin.y < minY || origin.y > maxY)
            return 0;
    }
    else
    {
        float invD = 1.0f / dir.y;
        float t1 = (minY - origin.y) * invD;
        float t2 = (maxY - origin.y) * invD;
        CP_Vector n = CP_Vector_Set(0.0f, -1.0f);

        if (t1 > t2)
        {
            float tmp = t1; t1 = t2; t2 = tmp;
            n.y = 1.0f;
        }
        if (t1 > tMin)
        {
            tMin = t1;
            hitNormal = n;
        }
        if (t2 < tMax)
            tMax = t2;
        if (tMin > tMax)
            return 0;
    }

    if (tMin > 0.0f && tMin < *bestT)
    {
        *bestT = tMin;
        *bestNormal = hitNormal;
        return 1;
    }
    return 0;
}

/* Casts a single ray segment against window edges, walls, boxes, and closed doors */
static int CastAimSegment(CP_Vector origin, CP_Vector dir, float maxDist,
    CP_Vector* outHitPos, CP_Vector* outReflectDir)
{
    float winW = (float)CP_System_GetWindowWidth();
    float winH = (float)CP_System_GetWindowHeight();
    float r = BULLET_DIAMETER * 0.5f;
    float bestT = maxDist;
    CP_Vector normal = CP_Vector_Set(0.0f, 0.0f);
    int hit = 0;
    int i;

    /* 1. Window boundaries (left, right, top — bottom exits the screen like BounceProjectile) */
    if (dir.x < -1e-6f)
    {
        float t = (r - origin.x) / dir.x;
        if (t > 0.0f && t < bestT) { bestT = t; normal = CP_Vector_Set(1.0f, 0.0f); hit = 1; }
    }
    else if (dir.x > 1e-6f)
    {
        float t = (winW - r - origin.x) / dir.x;
        if (t > 0.0f && t < bestT) { bestT = t; normal = CP_Vector_Set(-1.0f, 0.0f); hit = 1; }
    }

    if (dir.y < -1e-6f)
    {
        float t = (r - origin.y) / dir.y;
        if (t > 0.0f && t < bestT) { bestT = t; normal = CP_Vector_Set(0.0f, 1.0f); hit = 1; }
    }
    else if (dir.y > 1e-6f)
    {
        /* Stop at the bottom of the window so the line doesn't draw off-screen */
        float t = (winH - origin.y) / dir.y;
        if (t > 0.0f && t < bestT) { bestT = t; normal = CP_Vector_Set(0.0f, 0.0f); hit = 0; }
    }

    /* 2. Walls, boxes, and closed doors (skipped if the active ammo is a piercing pen) */
    int willPierce = usePen || (ammo <= pierceAmmo && pierceAmmo > 0);
    if (!willPierce)
    {
        for (i = 0; i < wallCount; i++)
            if (RaycastRect(origin, dir, r, walls[i].pos, walls[i].w, walls[i].h, &bestT, &normal))
                hit = 1;

        for (i = 0; i < boxCount; i++)
            if (RaycastRect(origin, dir, r, boxes[i].pos, boxes[i].w, boxes[i].h, &bestT, &normal))
                hit = 1;

        for (i = 0; i < doorCount; i++)
            if (!doors[i].open &&
                RaycastRect(origin, dir, r, doors[i].pos, doors[i].w, doors[i].h, &bestT, &normal))
                hit = 1;
    }

    *outHitPos = CP_Vector_Set(origin.x + dir.x * bestT, origin.y + dir.y * bestT);

    if (hit && (normal.x != 0.0f || normal.y != 0.0f))
    {
        /* Reflect across axis-aligned surface normal: R = D - 2*(D.N)*N */
        *outReflectDir = CP_Vector_Set(
            (normal.x != 0.0f) ? -dir.x : dir.x,
            (normal.y != 0.0f) ? -dir.y : dir.y
        );
        return 1;
    }

    return 0;
}


/* ---------------------------------------------------------- */
/* drawing */

/*!
@brief Casts and renders the aiming trajectory line from the player toward the mouse cursor, including up to one bounce reflection.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
static void DrawAimLine(void)
{
    CP_Vector mouse = CP_Vector_Set(CP_Input_GetMouseX(), CP_Input_GetMouseY());
    CP_Vector dir = AimDirection(playerPos, mouse);
    float maxRayDist = 2500.0f;
    float bouncePreviewLen = 250.0f;   /* length of the 1st reflection preview segment */

    CP_Vector hitPos, reflectDir;
    int bounced = CastAimSegment(playerPos, dir, maxRayDist, &hitPos, &reflectDir);

    /* Primary aim segment (player to first impact) */
    CP_Settings_Stroke(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_StrokeWeight(3.0f);
    CP_Graphics_DrawLine(playerPos.x, playerPos.y, hitPos.x, hitPos.y);

    /* Up to 1 reflection segment */
    if (bounced)
    {
        CP_Vector bounceOrigin = CP_Vector_Set(
            hitPos.x + reflectDir.x * 0.5f,
            hitPos.y + reflectDir.y * 0.5f
        );
        CP_Vector endPos, unusedDir;
        CastAimSegment(bounceOrigin, reflectDir, bouncePreviewLen, &endPos, &unusedDir);

        /* Impact point indicator + slightly softer reflected ray */
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 220));
        CP_Graphics_DrawCircle(hitPos.x, hitPos.y, 8.0f);

        CP_Settings_Stroke(CP_Color_Create(255, 255, 255, 160));
        CP_Settings_StrokeWeight(2.5f);
        CP_Graphics_DrawLine(hitPos.x, hitPos.y, endPos.x, endPos.y);
    }
}

/*!
@brief Renders all walls in the current level as centered gray rectangles.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
static void DrawWalls(void)
{
    int i;
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
    CP_Settings_Fill(CP_Color_Create(120, 120, 120, 255));

    for (i = 0; i < wallCount; i++)
        CP_Graphics_DrawRect(walls[i].pos.x, walls[i].pos.y, walls[i].w, walls[i].h);
}

/*!
@brief Renders all solid obstacle boxes in the current level as centered brown rectangles.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
static void DrawBoxes(void)
{
    int i;
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
    CP_Settings_Fill(CP_Color_Create(150, 100, 50, 255));

    for (i = 0; i < boxCount; i++)
        CP_Graphics_DrawRect(boxes[i].pos.x, boxes[i].pos.y, boxes[i].w, boxes[i].h);
}

/*!
@brief Renders all closed doors and their corresponding circular switch buttons.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
static void DrawDoorsAndButtons(void)
{
    int i;
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));

    for (i = 0; i < doorCount; i++)
    {
        if (!doors[i].open)
        {
            CP_Settings_Fill(CP_Color_Create(80, 60, 30, 255));
            CP_Graphics_DrawRect(doors[i].pos.x, doors[i].pos.y, doors[i].w, doors[i].h);
        }
        /* an open door is simply not drawn: it no longer blocks anything */

        CP_Settings_Fill(buttons[i].pressed ? CP_Color_Create(80, 220, 80, 255)
            : CP_Color_Create(230, 220, 0, 255));
        CP_Graphics_DrawCircle(buttons[i].pos.x, buttons[i].pos.y, BUTTON_DIAMETER);
    }
}

/*!
@brief Renders all active unbroken powerup crates in the current level.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
static void DrawPowerups(void)
{
    int i;

    for (i = 0; i < powerupCount; i++)
    {
        if (!powerups[i].active)
            continue;

        CP_Image_Draw(powerupBoxImage, powerups[i].pos.x, powerups[i].pos.y,
            POWERUP_BOX_DRAW_SIZE, POWERUP_BOX_DRAW_SIZE, 255);
    }
}

/*!
@brief Renders all remaining unhit enemy targets in the current level.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
static void DrawTargets(void)
{
    int i;

    for (i = 0; i < enemyCount; i++)
    {
        if (targets[i].hit)
            continue;

        CP_Image_Draw(enemyImage, targets[i].pos.x, targets[i].pos.y,
            TARGET_DRAW_SIZE, TARGET_DRAW_SIZE, 255);
    }
}

/*!
@brief Renders the boss sprite and remaining life pips above it when the boss is active and alive.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
static void DrawBoss(void)
{
    int i;

    if (!boss.active || boss.lives <= 0)
        return;

    CP_Image_Draw(bossImage, boss.pos.x, boss.pos.y, BOSS_DRAW_SIZE, BOSS_DRAW_SIZE, 255);

    /* life pips above his head: red = life left, gray = life lost */
    CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
    for (i = 0; i < BOSS_MAX_LIVES; i++)
    {
        float px = boss.pos.x + (i - (BOSS_MAX_LIVES - 1) / 2.0f) * BOSS_PIP_STEP;
        float py = boss.pos.y - BOSS_DIAMETER / 2.0f - 50.0f;

        CP_Settings_Fill(i < boss.lives ? CP_Color_Create(255, 60, 60, 255)
            : CP_Color_Create(60, 60, 60, 255));
        CP_Graphics_DrawCircle(px, py, BOSS_PIP_SIZE);
    }
}

/* Draws one icon per bullet left, to the right of the player along the
   bottom of the window. The first icon is the next shot: pens are listed
   first if the pen is selected, otherwise pencils are. Each pen icon gets
   a little extra spacing. */
static void DrawAmmo(void)
{
    int   i;
    int   normalCount = ammo - pierceAmmo;
    float x = playerPos.x + 120.0f;
    float y = (float)CP_System_GetWindowHeight() - 60.0f;

    float drawX = x;
    for (i = 0; i < ammo; i++)
    {
        /* icon 0 is the next shot: pens first if selected, else pencils first */
        int isPen = usePen ? (i < pierceAmmo) : (i >= normalCount);
        CP_Image img = isPen ? bulletPierceAmmoImage : bulletAmmoImage;

        /* push pens further out: gap before the first pen of the group */
        if (isPen)
            drawX += PEN_EXTRA_GAP;

        CP_Image_DrawAdvanced(img, drawX, y,
            AMMO_ICON_W, AMMO_ICON_H, 255, -90.0f);

        drawX += AMMO_ICON_STEP;

    }
}

/* Draws the multiple-choice popup and handles the player's answer.
   Called every frame from Game_Update while awaitingQuestion == 1.
- Draws a dim overlay, the question text and four answer buttons.
- A left click on a button ends the popup. Only the correct slot
     (correctOption) grants a random reward; a wrong answer grants nothing.
- Pressing C is a developer cheat that skips the question and grants a reward.
   If currentQuestion is NULL the fallback "What is A?" screen is drawn, which
   also prints questionsLoaded so a load failure is visible on screen. */
static void DrawQuestionPopup(void)
{
    /* letter shown in front of each slot */
    const char* labels[OPTION_COUNT] = { "A", "B", "C", "D" };

    /* "<letter>. <option>" : OPTION_TEXT_LEN covers the option,
    +8 covers the letter, ". " and '\0' */
    char  line[OPTION_TEXT_LEN + 8];

    /* horizontal middle of the window */
    float centerX = (float)CP_System_GetWindowWidth() * 0.5f;

    /* question text sits near the top (18% down) */
    float titleY = (float)CP_System_GetWindowHeight() * 0.18f;
    int   i;

    /* dim overlay over the frozen game scene */
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 150));
    CP_Graphics_DrawRect(centerX, (float)CP_System_GetWindowHeight() * 0.5f,
        (float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());

    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_TextSize(40.0f);
    if (currentQuestion)
    {
        /* DrawTextBox word-wraps the text inside QUESTION_BOX_W; the box is shifted
           left by half its width so it ends up centred on centerX */
        CP_Font_DrawTextBox(currentQuestion->text, centerX - QUESTION_BOX_W / 2.0f, titleY, QUESTION_BOX_W);
    }
    else
    {
        /* fallback screen: no question available. Showing questionsLoaded tells the
          developer why (-1 = file not found, 0 = file had no valid questions) */
        char dbg[64];
        snprintf(dbg, sizeof dbg, "What is A?  (loaded: %d)", questionsLoaded);
        CP_Font_DrawText(dbg, centerX, titleY);
    }

    /* draw one button per screen slot: white box with black outline, black text */
    for (i = 0; i < OPTION_COUNT; i++)
    {
        CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
        CP_Graphics_DrawRect(optionX[i], optionY[i], OPTION_BTN_W, OPTION_BTN_H);

        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
        CP_Settings_TextSize(30.0f);
        if (currentQuestion)
        {
            /* optionOrder[i] translates screen slot i into the real option index chosen by the shuffle */
            snprintf(line, sizeof line, "%s. %s", labels[i], currentQuestion->options[optionOrder[i]]);
            CP_Font_DrawText(line, optionX[i], optionY[i]);
        }
        else
            /* fallback: just the letter */
            CP_Font_DrawText(labels[i], optionX[i], optionY[i]);
    }

    /* answer handling: only react on the frame the mouse button goes down */
    if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT))
    {
        float mx = CP_Input_GetMouseX();
        float my = CP_Input_GetMouseY();

        for (i = 0; i < OPTION_COUNT; i++)
        {
            /* was this button clicked? */
            if (IsAreaClicked(optionX[i], optionY[i], OPTION_BTN_W, OPTION_BTN_H, mx, my))
            {
                if (i == correctOption)
                {

                    /* RandomIndex(3) gives 0-2, which matches the Reward enum order (RELOAD, PIERCE, SCATTER).
                       lastBoxPos is the box that triggered the question, so a scatter bursts from there. */
                    GrantReward((Reward)RandomIndex(3), lastBoxPos);   /* reload, pierce or scatter */
                }
                /* wrong answer: nothing happens, matches "bullet already deleted" */

                /* close the popup (right or wrong) so the game resumes */
                awaitingQuestion = 0;

                /* stop here: one click answers at most one button */
                return;
            }
        }
    }

    /* Cheat key: pressing C while a question is open skips it, grants a random
   reward as if answered correctly, and closes the popup. */
    if (CP_Input_KeyTriggered(KEY_C))
    {
        CP_Sound_Play(powerupSound);
        GrantReward((Reward)RandomIndex(3), lastBoxPos);   /* reload, pierce or scatter */
        awaitingQuestion = 0;
        return;
    }
}

/*!
@brief Checks whether all standard enemy targets and any active boss have been defeated.
@author Gabriel Koh Quan Kai
@return 1 if all targets and the boss are defeated, 0 otherwise.
*//*______________________________________________________________________*/
static int AllTargetsHit(void)
{
    int i;
    for (i = 0; i < enemyCount; i++)
        if (!targets[i].hit)
            return 0;

    if (boss.active && boss.lives > 0)
        return 0;

    return 1;
}

/*!
@brief Converts a 2D velocity vector into a rotation angle in degrees.
@author Gabriel Koh Quan Kai
@param vel The 2D velocity vector.
@return The angle in degrees from the positive x-axis.
*//*______________________________________________________________________*/
static float VelocityToDegrees(CP_Vector vel) // For flipping the projectiles
{
    float radians = atan2f(vel.y, vel.x);
    return radians * (180.0f / 3.14159265f);
}

/*!
@brief Renders all active scattershot shrapnel pieces rotated along their travel direction.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
static void DrawShrapnel(void)
{
    int s;

    for (s = 0; s < SHRAPNEL_MAX; s++)
    {
        if (!shrapnel[s].active)
            continue;

        /* turns to face where it is going, like the pencil (add 90.0f if your art points up) */
        CP_Image_DrawAdvanced(shrapnelImage, shrapnel[s].pos.x, shrapnel[s].pos.y,
            SHRAPNEL_DRAW_SIZE, SHRAPNEL_DRAW_SIZE, 255, VelocityToDegrees(shrapnel[s].vel));
    }
}

/* ---------------------------------------------------------- */
/* level layouts */

/*!
@brief Configures entity counts, positions, dimensions, boss behavior, and starting ammo for the specified level (1 to 18).
@author Gabriel Koh Quan Kai
@param level The 1-based level number to initialize.
@return void
*//*______________________________________________________________________*/
static void SetupLevel(int level)
{
    float w = (float)CP_System_GetWindowWidth();
    float h = (float)CP_System_GetWindowHeight();
    int   i;

    for (i = 0; i < MAX_ENEMIES; i++) targets[i].hit = 0;
    for (i = 0; i < MAX_DOORS; i++) { doors[i].open = 0; buttons[i].pressed = 0; }
    for (i = 0; i < MAX_POWERUPS; i++) powerups[i].active = 1;

    levelStartAmmo = MAX_AMMO;
    boss.active = 0;
    boss.lives = 0;
    boss.pos = CP_Vector_Set(0.0f, 0.0f);
    bossMoving = 0;
    bossMoveDir = 1.0f;

    doorCount = 0;
    boxCount = 0;
    powerupCount = 0;

    switch (level)
    {
    case 1:
        enemyCount = 1;
        wallCount = 1;

        targets[0].pos = CP_Vector_Set(w * 0.85f, h * 0.3f);

        walls[0].pos = CP_Vector_Set(w * 0.5f, h * 0.35f);
        walls[0].w = 30.0f;
        walls[0].h = 500.0f;
        break;

    case 2:
        enemyCount = 1;
        wallCount = 3;

        targets[0].pos = CP_Vector_Set(w * 0.85f, h * 0.25f);

        walls[0].pos = CP_Vector_Set(w * 0.75f, h * 0.35f);
        walls[0].w = 30.0f;
        walls[0].h = 220.0f;

        walls[1].pos = CP_Vector_Set(w * 0.45f, h * 0.65f);
        walls[1].w = 220.0f;
        walls[1].h = 30.0f;

        walls[2].pos = CP_Vector_Set(w * 0.65f, h * 0.75f);
        walls[2].w = 30.0f;
        walls[2].h = 220.0f;
        break;

    case 3:
        enemyCount = 2;
        wallCount = 4;

        targets[0].pos = CP_Vector_Set(w * 0.85f, h * 0.2f);
        targets[1].pos = CP_Vector_Set(w * 0.85f, h * 0.6f);

        walls[0].pos = CP_Vector_Set(w * 0.4f, h * 0.3f);
        walls[0].w = 30.0f;
        walls[0].h = 200.0f;

        walls[1].pos = CP_Vector_Set(w * 0.6f, h * 0.55f);
        walls[1].w = 200.0f;
        walls[1].h = 30.0f;

        walls[2].pos = CP_Vector_Set(w * 0.4f, h * 0.75f);
        walls[2].w = 30.0f;
        walls[2].h = 200.0f;

        walls[3].pos = CP_Vector_Set(w * 0.75f, h * 0.25f);
        walls[3].w = 30.0f;
        walls[3].h = 200.0f;
        break;

    case 4:   /* introduces boxes and the ammo powerup */
        enemyCount = 2;
        wallCount = 2;
        boxCount = 2;
        powerupCount = 1;

        targets[0].pos = CP_Vector_Set(w * 0.8f, h * 0.2f);
        targets[1].pos = CP_Vector_Set(w * 0.8f, h * 0.7f);

        walls[0].pos = CP_Vector_Set(w * 0.5f, h * 0.45f);
        walls[0].w = 30.0f;
        walls[0].h = 250.0f;

        walls[1].pos = CP_Vector_Set(w * 0.75f, h * 0.35f);
        walls[1].w = 30.0f;
        walls[1].h = 220.0f;

        boxes[0].pos = CP_Vector_Set(w * 0.3f, h * 0.6f);
        boxes[0].w = 80.0f;
        boxes[0].h = 80.0f;

        boxes[1].pos = CP_Vector_Set(w * 0.6f, h * 0.75f);
        boxes[1].w = 80.0f;
        boxes[1].h = 80.0f;

        powerups[0].pos = CP_Vector_Set(w * 0.3f, h * 0.3f);
        powerups[0].pos = CP_Vector_Set(w * 0.3f, h * 0.3f);
        break;

    case 5:   /* introduces the door/button and the piercing powerup */
        enemyCount = 2;
        wallCount = 1;
        doorCount = 1;
        powerupCount = 1;

        targets[0].pos = CP_Vector_Set(w * 0.85f, h * 0.3f);
        targets[1].pos = CP_Vector_Set(w * 0.5f, h * 0.3f);

        walls[0].pos = CP_Vector_Set(w * 0.4f, h * 0.6f);
        walls[0].w = 30.0f;
        walls[0].h = 500.0f;

        doors[0].pos = CP_Vector_Set(w * 0.65f, h * 0.3f);
        doors[0].w = 30.0f;
        doors[0].h = 250.0f;

        buttons[0].pos = CP_Vector_Set(w * 0.3f, h * 0.75f);

        powerups[0].pos = CP_Vector_Set(w * 0.5f, h * 0.8f);
        powerups[0].pos = CP_Vector_Set(w * 0.3f, h * 0.3f);
        break;

    case 6:
        /* combines everything */
        enemyCount = 0;               /* no normal enemies: the boss is the only target */
        wallCount = 3;
        boxCount = 1;
        doorCount = 1;
        powerupCount = 2;

        walls[0].pos = CP_Vector_Set(w * 0.7f, h * 0.3f);
        walls[0].w = 30.0f;
        walls[0].h = 250.0f;

        walls[1].pos = CP_Vector_Set(w * 0.7f, h * 0.65f);
        walls[1].w = 30.0f;
        walls[1].h = 250.0f;

        walls[2].pos = CP_Vector_Set(w * 0.5f, h * 0.3f);
        walls[2].w = 30.0f;
        walls[2].h = 300.0f;

        boxes[0].pos = CP_Vector_Set(w * 0.3f, h * 0.7f);
        boxes[0].w = 80.0f;
        boxes[0].h = 80.0f;

        doors[0].pos = CP_Vector_Set(w * 0.5f, h * 0.65f);
        doors[0].w = 30.0f;
        doors[0].h = 300.0f;

        buttons[0].pos = CP_Vector_Set(w * 0.35f, h * 0.2f);

        powerups[0].pos = CP_Vector_Set(w * 0.3f, h * 0.5f);
        powerups[0].pos = CP_Vector_Set(w * 0.3f, h * 0.3f);

        powerups[1].pos = CP_Vector_Set(w * 0.55f, h * 0.75f);
        powerups[1].pos = CP_Vector_Set(w * 0.3f, h * 0.3f);

        /* boss: the only target. Needs 3 hits and teleports after each one.
           Placed last so the free-spot check sees everything else in the level. */
        boss.active = 1;
        boss.lives = BOSS_MAX_LIVES;
        TeleportBoss(w * BOSS_START_MIN_X);   /* his starting spot: right side, away from the player */
        levelStartAmmo = BOSS_LEVEL_AMMO;
        break;

    case 7: // two doors + two buttons
        enemyCount = 2;
        wallCount = 2;
        doorCount = 2;
        powerupCount = 1;

        targets[0].pos = CP_Vector_Set(w * 0.85f, h * 0.2f);
        targets[1].pos = CP_Vector_Set(w * 0.85f, h * 0.75f);

        walls[0].pos = CP_Vector_Set(w * 0.45f, h * 0.5f);
        walls[0].w = 30.0f;  walls[0].h = 700.0f;
        walls[1].pos = CP_Vector_Set(w * 0.8f, h * 0.48f);
        walls[1].w = 300.0f; walls[1].h = 30.0f;

        doors[0].pos = CP_Vector_Set(w * 0.7f, h * 0.22f);
        doors[0].w = 30.0f;  doors[0].h = 300.0f;
        doors[1].pos = CP_Vector_Set(w * 0.7f, h * 0.75f);
        doors[1].w = 30.0f;  doors[1].h = 300.0f;

        buttons[0].pos = CP_Vector_Set(w * 0.25f, h * 0.15f);
        buttons[1].pos = CP_Vector_Set(w * 0.25f, h * 0.45f);

        powerups[0].pos = CP_Vector_Set(w * 0.3f, h * 0.3f);
        break;

    case 8: // boxes + 2 powerups + walls + enemies
        enemyCount = 3;
        wallCount = 3;
        boxCount = 2;
        powerupCount = 2;

        targets[0].pos = CP_Vector_Set(w * 0.85f, h * 0.15f);
        targets[1].pos = CP_Vector_Set(w * 0.85f, h * 0.5f);
        targets[2].pos = CP_Vector_Set(w * 0.6f, h * 0.8f);

        walls[0].pos = CP_Vector_Set(w * 0.4f, h * 0.4f);
        walls[0].w = 30.0f;  walls[0].h = 600.0f;
        walls[1].pos = CP_Vector_Set(w * 0.7f, h * 0.3f);
        walls[1].w = 30.0f;  walls[1].h = 400.0f;
        walls[2].pos = CP_Vector_Set(w * 0.75f, h * 0.65f);
        walls[2].w = 250.0f; walls[2].h = 30.0f;

        boxes[0].pos = CP_Vector_Set(w * 0.25f, h * 0.5f);
        boxes[0].w = 80.0f;  boxes[0].h = 80.0f;
        boxes[1].pos = CP_Vector_Set(w * 0.55f, h * 0.6f);
        boxes[1].w = 80.0f;  boxes[1].h = 80.0f;

        powerups[0].pos = CP_Vector_Set(w * 0.25f, h * 0.25f);
        powerups[1].pos = CP_Vector_Set(w * 0.55f, h * 0.3f);
        break;

    case 9: // zigzag level
        enemyCount = 2;
        wallCount = 3;
        boxCount = 2;
        powerupCount = 1;

        targets[0].pos = CP_Vector_Set(w * 0.88f, h * 0.2f);
        targets[1].pos = CP_Vector_Set(w * 0.88f, h * 0.75f);

        walls[0].pos = CP_Vector_Set(w * 0.4f, h * 0.7f);
        walls[0].w = 30.0f;  walls[0].h = 300.0f;
        walls[1].pos = CP_Vector_Set(w * 0.55f, h * 0.25f);
        walls[1].w = 30.0f;  walls[1].h = 300.0f;
        walls[2].pos = CP_Vector_Set(w * 0.7f, h * 0.7f);
        walls[2].w = 30.0f;  walls[2].h = 300.0f;

        boxes[0].pos = CP_Vector_Set(w * 0.25f, h * 0.4f);
        boxes[0].w = 80.0f;  boxes[0].h = 80.0f;
        boxes[1].pos = CP_Vector_Set(w * 0.62f, h * 0.5f);
        boxes[1].w = 80.0f;  boxes[1].h = 80.0f;

        powerups[0].pos = CP_Vector_Set(w * 0.25f, h * 0.2f);

        levelStartAmmo = 5;
        break;

    case 10: //placeholder levels for testing
        enemyCount = 3;
        wallCount = 3;
        doorCount = 2;
        powerupCount = 2;

        targets[0].pos = CP_Vector_Set(w * 0.85f, h * 0.2f);
        targets[1].pos = CP_Vector_Set(w * 0.85f, h * 0.8f);
        targets[2].pos = CP_Vector_Set(w * 0.55f, h * 0.2f);

        walls[0].pos = CP_Vector_Set(w * 0.4f, h * 0.5f);
        walls[0].w = 30.0f;  walls[0].h = 600.0f;
        walls[1].pos = CP_Vector_Set(w * 0.7f, h * 0.5f);
        walls[1].w = 30.0f;  walls[1].h = 300.0f;
        walls[2].pos = CP_Vector_Set(w * 0.55f, h * 0.35f);
        walls[2].w = 200.0f; walls[2].h = 30.0f;

        doors[0].pos = CP_Vector_Set(w * 0.7f, h * 0.2f);
        doors[0].w = 30.0f;  doors[0].h = 250.0f;
        doors[1].pos = CP_Vector_Set(w * 0.7f, h * 0.8f);
        doors[1].w = 30.0f;  doors[1].h = 250.0f;

        buttons[0].pos = CP_Vector_Set(w * 0.25f, h * 0.2f);
        buttons[1].pos = CP_Vector_Set(w * 0.25f, h * 0.8f);

        powerups[0].pos = CP_Vector_Set(w * 0.25f, h * 0.5f);
        powerups[1].pos = CP_Vector_Set(w * 0.55f, h * 0.7f);
        break;

    case 11: // door /button/powerup heavy level
        enemyCount = 3;
        wallCount = 4;
        boxCount = 2;
        doorCount = 1;
        powerupCount = 3;

        targets[0].pos = CP_Vector_Set(w * 0.88f, h * 0.15f);
        targets[1].pos = CP_Vector_Set(w * 0.88f, h * 0.85f);
        targets[2].pos = CP_Vector_Set(w * 0.6f, h * 0.5f);

        walls[0].pos = CP_Vector_Set(w * 0.3f, h * 0.4f);
        walls[0].w = 30.0f;  walls[0].h = 500.0f;
        walls[1].pos = CP_Vector_Set(w * 0.7f, h * 0.3f);
        walls[1].w = 30.0f;  walls[1].h = 350.0f;
        walls[2].pos = CP_Vector_Set(w * 0.7f, h * 0.75f);
        walls[2].w = 30.0f;  walls[2].h = 300.0f;
        walls[3].pos = CP_Vector_Set(w * 0.5f, h * 0.8f);
        walls[3].w = 200.0f; walls[3].h = 30.0f;

        doors[0].pos = CP_Vector_Set(w * 0.5f, h * 0.4f);
        doors[0].w = 30.0f;  doors[0].h = 350.0f;
        buttons[0].pos = CP_Vector_Set(w * 0.15f, h * 0.3f);

        boxes[0].pos = CP_Vector_Set(w * 0.4f, h * 0.65f);
        boxes[0].w = 80.0f;  boxes[0].h = 80.0f;
        boxes[1].pos = CP_Vector_Set(w * 0.85f, h * 0.5f);
        boxes[1].w = 80.0f;  boxes[1].h = 80.0f;

        powerups[0].pos = CP_Vector_Set(w * 0.2f, h * 0.55f);
        powerups[1].pos = CP_Vector_Set(w * 0.4f, h * 0.2f);
        powerups[2].pos = CP_Vector_Set(w * 0.6f, h * 0.15f);
        break;

    case 12: //boss level: no normal enemies, just the boss and a few obstacles
        enemyCount = 0;
        wallCount = 3;
        boxCount = 1;
        doorCount = 1;
        powerupCount = 2;

        walls[0].pos = CP_Vector_Set(w * 0.7f, h * 0.3f);
        walls[0].w = 30.0f;  walls[0].h = 250.0f;
        walls[1].pos = CP_Vector_Set(w * 0.7f, h * 0.65f);
        walls[1].w = 30.0f;  walls[1].h = 250.0f;
        walls[2].pos = CP_Vector_Set(w * 0.5f, h * 0.3f);
        walls[2].w = 30.0f;  walls[2].h = 300.0f;

        boxes[0].pos = CP_Vector_Set(w * 0.3f, h * 0.7f);
        boxes[0].w = 80.0f;  boxes[0].h = 80.0f;

        doors[0].pos = CP_Vector_Set(w * 0.5f, h * 0.65f);
        doors[0].w = 30.0f;  doors[0].h = 300.0f;
        buttons[0].pos = CP_Vector_Set(w * 0.35f, h * 0.2f);

        powerups[0].pos = CP_Vector_Set(w * 0.3f, h * 0.5f);
        powerups[1].pos = CP_Vector_Set(w * 0.55f, h * 0.75f);

        boss.active = 1;
        boss.lives = BOSS_MAX_LIVES;
        TeleportBoss(w * BOSS_START_MIN_X);
        levelStartAmmo = BOSS_LEVEL_AMMO;
        break;

    case 13: //placeholder levels for testing
        enemyCount = 3;
        wallCount = 5;
        doorCount = 2;
        powerupCount = 2;

        targets[0].pos = CP_Vector_Set(w * 0.85f, h * 0.3f);
        targets[1].pos = CP_Vector_Set(w * 0.85f, h * 0.75f);
        targets[2].pos = CP_Vector_Set(w * 0.65f, h * 0.50f);

        walls[0].pos = CP_Vector_Set(w * 0.80f, h * 0.35f);
        walls[0].w = 30.0f;
        walls[0].h = 500.0f;
        walls[1].pos = CP_Vector_Set(w * 0.9f, h * 0.35f);
        walls[1].w = 30.0f;
        walls[1].h = 500.0f;
        walls[2].pos = CP_Vector_Set(w * 0.8f, h * 0.75f);
        walls[2].w = 30.0f;
        walls[2].h = 200.0f;
        walls[3].pos = CP_Vector_Set(w * 0.5f, h * 0.25f);
        walls[3].w = 30.0f;
        walls[3].h = 200.0f;
        walls[4].pos = CP_Vector_Set(w * 0.15f, h * 0.95f);
        walls[4].w = 500.0f;
        walls[4].h = 30.0f;

        doors[0].pos = CP_Vector_Set(w * 0.85f, h * 0.65f);
        doors[0].w = 200.0f;
        doors[0].h = 30.0f;
        buttons[0].pos = CP_Vector_Set(w * 0.25f, h * 0.75f);

        doors[1].pos = CP_Vector_Set(w * 0.5f, h * 0.75f);
        doors[1].w = 30.0f;
        doors[1].h = 500.0f;
        buttons[1].pos = CP_Vector_Set(w * 0.15f, h * 0.25f);

        powerups[0].pos = CP_Vector_Set(w * 0.3f, h * 0.3f);
        powerups[1].pos = CP_Vector_Set(w * 0.65f, h * 0.75f);

        break;

    case 14:
        enemyCount = 3;
        wallCount = 3;
        boxCount = 1;
        doorCount = 1;
        powerupCount = 2;

        targets[0].pos = CP_Vector_Set(w * 0.88f, h * 0.15f);
        targets[1].pos = CP_Vector_Set(w * 0.88f, h * 0.72f);
        targets[2].pos = CP_Vector_Set(w * 0.74f, h * 0.84f);


        walls[0].pos = CP_Vector_Set(w * 0.35f, h * 0.65f);
        walls[0].w = 30.0f;  walls[0].h = 600.0f;

        walls[1].pos = CP_Vector_Set(w * 0.6f, h * 0.3f);
        walls[1].w = 30.0f;  walls[1].h = 500.0f;


        walls[2].pos = CP_Vector_Set(w * 0.82f, h * 0.5f);
        walls[2].w = 300.0f; walls[2].h = 30.0f;

        doors[0].pos = CP_Vector_Set(w * 0.6f, h * 0.75f);
        doors[0].w = 30.0f;  doors[0].h = 520.0f;
        buttons[0].pos = CP_Vector_Set(w * 0.5f, h * 0.6f);


        boxes[0].pos = CP_Vector_Set(w * 0.5f, h * 0.3f);
        boxes[0].w = 80.0f;  boxes[0].h = 80.0f;


        powerups[0].pos = CP_Vector_Set(w * 0.22f, h * 0.35f);
        powerups[1].pos = CP_Vector_Set(w * 0.5f, h * 0.12f);

        break;

    case 15:
        enemyCount = 4;
        wallCount = 7;
        doorCount = 1;
        powerupCount = 3;

        targets[0].pos = CP_Vector_Set(w * 0.50f, h * 0.28f);
        targets[1].pos = CP_Vector_Set(w * 0.80f, h * 0.32f);
        targets[2].pos = CP_Vector_Set(w * 0.50f, h * 0.74f);
        targets[3].pos = CP_Vector_Set(w * 0.77f, h * 0.74f);

        walls[0].pos = CP_Vector_Set(w * 0.40f, h * 0.35f);
        walls[0].w = 30.0f;      walls[0].h = h * 0.30f;

        walls[1].pos = CP_Vector_Set(w * 0.40f, h * 0.92f);
        walls[1].w = 30.0f;      walls[1].h = h * 0.16f;

        walls[2].pos = CP_Vector_Set(w * 0.90f, h * 0.46f);
        walls[2].w = 30.0f;      walls[2].h = h * 0.92f;

        walls[3].pos = CP_Vector_Set(w * 0.435f, h * 0.50f);
        walls[3].w = w * 0.07f;  walls[3].h = 30.0f;

        walls[4].pos = CP_Vector_Set(w * 0.7575f, h * 0.50f);
        walls[4].w = w * 0.285f; walls[4].h = 30.0f;

        walls[5].pos = CP_Vector_Set(w * 0.62f, h * 0.07f);
        walls[5].w = 30.0f;      walls[5].h = h * 0.14f;

        walls[6].pos = CP_Vector_Set(w * 0.65f, h * 0.92f);
        walls[6].w = w * 0.50f;  walls[6].h = 30.0f;

        doors[0].pos = CP_Vector_Set(w * 0.62f, h * 0.71f);
        doors[0].w = 30.0f;      doors[0].h = h * 0.42f;

        buttons[0].pos = CP_Vector_Set(w * 0.62f, h * 0.40f);

        powerups[0].pos = CP_Vector_Set(w * 0.28f, h * 0.55f);
        powerups[1].pos = CP_Vector_Set(w * 0.14f, h * 0.25f);
        powerups[2].pos = CP_Vector_Set(w * 0.30f, h * 0.10f);
        break;

    case 16:   /* "Strongbox": precision shots and restricted access */
        enemyCount = 2;
        wallCount = 2;
        boxCount = 1;
        doorCount = 1;
        powerupCount = 2;

        targets[0].pos = CP_Vector_Set(w * 0.86f, h * 0.84f);
        targets[1].pos = CP_Vector_Set(w * 0.62f, h * 0.72f);

        walls[0].pos = CP_Vector_Set(w * 0.42f, h * 0.50f);
        walls[0].w = 30.0f;
        walls[0].h = h * 0.78f;

        walls[1].pos = CP_Vector_Set(w * 0.86f, h * 0.43f);
        walls[1].w = w * 0.24f;
        walls[1].h = 30.0f;

        doors[0].pos = CP_Vector_Set(w * 0.72f, h * 0.72f);
        doors[0].w = 30.0f;
        doors[0].h = h * 0.40f;
        buttons[0].pos = CP_Vector_Set(w * 0.52f, h * 0.94f);

        boxes[0].pos = CP_Vector_Set(w * 0.155f, h * 0.55f);
        boxes[0].w = 80.0f;
        boxes[0].h = 80.0f;

        powerups[0].pos = CP_Vector_Set(w * 0.62f, h * 0.48f);
        powerups[1].pos = CP_Vector_Set(w * 0.20f, h * 0.30f);

        break;

    case 17:
        enemyCount = 2;
        wallCount = 1;
        boxCount = 3;
        doorCount = 2;
        powerupCount = 1;

        targets[0].pos = CP_Vector_Set(w * 0.76f, h * 0.80f);
        targets[1].pos = CP_Vector_Set(w * 0.45f, h * 0.25f);

        walls[0].pos = CP_Vector_Set(w * 0.30f, h * 0.50f);
        walls[0].w = 30.0f;
        walls[0].h = h * 0.82f;

        doors[0].pos = CP_Vector_Set(w * 0.46f, h * 0.43f);
        doors[0].w = 30.0f;
        doors[0].h = h * 0.28f;
        buttons[0].pos = CP_Vector_Set(w * 0.38f, h * 0.94f);

        doors[1].pos = CP_Vector_Set(w * 0.59f, h * 0.68f);
        doors[1].w = 30.0f;
        doors[1].h = h * 0.28f;
        buttons[1].pos = CP_Vector_Set(w * 0.12f, h * 0.12f);

        boxes[0].pos = CP_Vector_Set(w * 0.09f, h * 0.48f);
        boxes[0].w = 80.0f;
        boxes[0].h = 80.0f;

        boxes[1].pos = CP_Vector_Set(w * 0.38f, h * 0.29f);
        boxes[1].w = 80.0f;
        boxes[1].h = 80.0f;

        boxes[2].pos = CP_Vector_Set(w * 0.17f, h * 0.74f);
        boxes[2].w = 80.0f;
        boxes[2].h = 80.0f;

        powerups[0].pos = CP_Vector_Set(w * 0.24f, h * 0.62f);

        break;


    case 18:   /* moving boss behind a full-height door */
        enemyCount = 2;
        wallCount = 3;
        doorCount = 2;
        powerupCount = 4;


        targets[0].pos = CP_Vector_Set(w * 0.599f, h * 0.327f);
        targets[1].pos = CP_Vector_Set(w * 0.646f, h * 0.796f);


        walls[0].pos = CP_Vector_Set(w * 0.226f, h * 0.387f);
        walls[0].w = 30.0f;
        walls[0].h = h * 0.65f;

        walls[1].pos = CP_Vector_Set(w * 0.334f, h * 0.215f);
        walls[1].w = 30.0f;
        walls[1].h = h * 0.430f;

        walls[2].pos = CP_Vector_Set(w * 0.638f, h * 0.445f);
        walls[2].w = w * 0.230f;
        walls[2].h = 30.0f;

        // buttons0 opens door0 
        doors[0].pos = CP_Vector_Set(w * 0.40f, h * 0.785f);
        doors[0].w = 30.0f;
        doors[0].h = h * 0.425f;
        buttons[0].pos = CP_Vector_Set(w * 0.645f, h * 0.320f);
        // buttons1 opens door1 
        doors[1].pos = CP_Vector_Set(w * 0.75f, h * 0.5f);
        doors[1].w = 30.0f;
        doors[1].h = h;
        buttons[1].pos = CP_Vector_Set(w * 0.690f, h * 0.795f);


        powerups[0].pos = CP_Vector_Set(w * 0.100f, h * 0.395f);
        powerups[1].pos = CP_Vector_Set(w * 0.280f, h * 0.215f);
        powerups[2].pos = CP_Vector_Set(w * 0.505f, h * 0.090f);
        powerups[3].pos = CP_Vector_Set(w * 0.54f, h * 0.59f);


        boss.active = 1;
        boss.lives = BOSS_MAX_LIVES;
        boss.pos = CP_Vector_Set(w * 0.88f, h * 0.535f);
        bossMoving = 1;
        bossMoveDir = 1.0f;
        bossMinY = h * 0.17f;
        bossMaxY = h * 0.87f;
        levelStartAmmo = 5;
        break;

    }
}

/* ---------------------------------------------------------- */
/* state functions */

/*!
@brief Loads sprites, audio, and trivia questions, seeds RNG, and initializes level and player state.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Game_Init(void)
{
    float w = (float)CP_System_GetWindowWidth();
    float h = (float)CP_System_GetWindowHeight();
    int   i;

	// Load assets
    playerImage = CP_Image_Load("Assets/player.png");
    enemyImage = CP_Image_Load("Assets/stage1_enemy.png");
    powerupBoxImage = CP_Image_Load("Assets/powerup_box.png");
    bulletImage = CP_Image_Load("Assets/pencil_projectile.png");
    bulletPierceImage = CP_Image_Load("Assets/pen_pierce_projectile.png");
    speedBtn1xImage = CP_Image_Load("Assets/1xspd.png");
    bulletAmmoImage = CP_Image_Load("Assets/pencil_ammo.png");
    bulletPierceAmmoImage = CP_Image_Load("Assets/pen_ammo.png");
    markerImage = CP_Image_Load("Assets/marker.png");
    speedBtn2xImage = CP_Image_Load("Assets/2xspd.png");
    bossImage = CP_Image_Load("Assets/boss_enemy.png");
    shrapnelImage = CP_Image_Load("Assets/marker.png");
    shootSound = CP_Sound_Load("Assets/pencil_shoot.mp3");
    enemyDamageSound = CP_Sound_Load("Assets/enemy_damage.mp3");
    enemyDeathSound = CP_Sound_Load("Assets/enemy_death.mp3");
    powerupSound = CP_Sound_Load("Assets/powerup_get.mp3");


    Progress_LoadBackground();

    /* Load the question bank (data-driven: edit questions.json, no recompile). Only the first
       call reads the file, so reloading the level does not re-read it. Result is kept in
       questionsLoaded so DrawQuestionPopup can report a failed load. */
    questionsLoaded = Questions_Load("Assets/questions.json");

    /* no question is active until a box asks for one */
    currentQuestion = NULL;

    if (!seeded)
    {
        /* different random rolls every launch */
        CP_Random_Seed((int)time(NULL));   /* different random rolls every launch */
        seeded = 1;
    }

    playerPos = CP_Vector_Set(w * 0.1f, h * 0.85f);

    SetupLevel(Progress_GetCurrentLevel());

    bullet.active = 0;
    bullet.piercing = 0;
    speedBoosted = 0;
    aiming = 0;
    ammo = levelStartAmmo;

    /* a new level never starts with the question popup open */
    awaitingQuestion = 0;
    clearTimer = 0.0f;
    pierceAmmo = 0;
    usePen = 0;
    for (i = 0; i < SHRAPNEL_MAX; i++)
        shrapnel[i].active = 0;

    {
        /* Pre-compute answer button positions once (they never change while playing).
       Buttons are centred horizontally and stacked from 42% down the window,
       each one (button height + gap) below the previous. */
        float startY = h * 0.42f;

        for (i = 0; i < OPTION_COUNT; i++)
        {
            optionX[i] = w * 0.5f;
            optionY[i] = startY + i * (OPTION_BTN_H + OPTION_GAP);
        }
    }


}

/*!
@brief Processes aiming, firing, weapon toggling, speed controls, physics updates, level win/fail checks, and scene rendering each frame.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Game_Update(void)
{
    float dt = CP_System_GetDt();

    if (CP_Input_KeyTriggered(KEY_Q))
    {
        CP_Engine_SetNextGameState(Level_Select_Init, Level_Select_Update, Level_Select_Exit);
        return;
    }

    /* while a question is open, all gameplay input and updates are skipped (the game is paused) */
    if (!awaitingQuestion)
    {
        /* swap between pen and normal pencil */
        if (CP_Input_KeyTriggered(KEY_E) && pierceAmmo > 0)
            usePen = !usePen;

        if (!bullet.active && !ShrapnelFlying())    /* one volley at a time */
        {
            if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT))
            {
                aiming = 1;
            }
            else if (aiming && !CP_Input_MouseDown(MOUSE_BUTTON_LEFT))
            {
                CP_Vector mouse = CP_Vector_Set(CP_Input_GetMouseX(), CP_Input_GetMouseY());
                CP_Vector dir = AimDirection(playerPos, mouse);

                bullet.pos = playerPos;
                bullet.vel = CP_Vector_Set(dir.x * BULLET_SPEED, dir.y * BULLET_SPEED);
                bullet.active = 1;
                speedBoosted = 0;   /* new bullet always starts at 1x */

                /* Use up one shot. If only pens are left, the pen is forced. Firing a pen
                also lowers the pen count, and switches back to pencil once none remain. */
                /* if every remaining shot is a pen, force the pen */
                if (ammo <= pierceAmmo)
                    usePen = 1;

                bullet.piercing = usePen;
                if (usePen)
                {
                    pierceAmmo--;
                    if (pierceAmmo <= 0)
                        usePen = 0;
                }
                aiming = 0;
                ammo--;
                CP_Sound_Play(shootSound);
            }
        }
        /* Speed button: when clicked while a bullet or shrapnel is flying, toggles
        between 1x and 2x speed by doubling or halving their velocity. */

        if ((bullet.active || ShrapnelFlying()) && CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT) &&
            IsAreaClicked(70.0f, 735.0f, 70.0f, 40.0f, CP_Input_GetMouseX(), CP_Input_GetMouseY()))
        {
            float factor = speedBoosted ? 0.5f : 2.0f;
            int s;
            bullet.vel.x *= factor;
            bullet.vel.y *= factor;

            for (s = 0; s < SHRAPNEL_MAX; s++)
            {
                if (shrapnel[s].active)
                {
                    shrapnel[s].vel.x *= factor;
                    shrapnel[s].vel.y *= factor;
                }
            }
            speedBoosted = !speedBoosted;
        }

        UpdateBullet(dt);
        UpdateShrapnel(dt);
        UpdateBoss(dt);

        if (AllTargetsHit())
        {
            clearTimer += dt;

            if (clearTimer >= 0.75f)
            {
                Progress_UnlockLevel(Progress_GetCurrentLevel() + 1);
                CP_Engine_SetNextGameState(Level_Complete_Init, Level_Complete_Update, Level_Complete_Exit);
                return;
            }
        }
        else if (ammo <= 0 && !bullet.active && !ShrapnelFlying() && !aiming && !awaitingQuestion)
        {
            CP_Engine_SetNextGameState(Level_Failed_Init, Level_Failed_Update, Level_Failed_Exit);
            return;
        }
    }
    float w = (float)CP_System_GetWindowWidth();
    float h = (float)CP_System_GetWindowHeight();

    CP_Image_Draw(Progress_GetBackground(), w / 2.0f, h / 2.0f, w, h, 255);

    if (aiming)
        DrawAimLine();

    DrawWalls();
    DrawBoxes();
    DrawDoorsAndButtons();
    DrawPowerups();
    DrawTargets();
    DrawBoss();

    CP_Image_Draw(playerImage, playerPos.x, playerPos.y, PLAYER_DIAMETER, PLAYER_DIAMETER, 255);


    if (bullet.active)
    {
        float degrees = VelocityToDegrees(bullet.vel);   /* + 90.0f if your pencil points up by default */

        CP_Image_DrawAdvanced(bullet.piercing ? bulletPierceImage : bulletImage, bullet.pos.x, bullet.pos.y,
            BULLET_DRAW_SIZE, BULLET_DRAW_SIZE, 255, degrees);

        if (bullet.piercing)
        {
            CP_Settings_Fill(CP_Color_Create(255, 0, 0, 255));
            CP_Graphics_DrawCircle(bullet.pos.x, bullet.pos.y, 6.0f);
        }
    }
    /* Speed button (draw): shown only while something is flying.
   The image matches the current speed (1x or 2x). */
    if (bullet.active || ShrapnelFlying())
    {
        CP_Image_Draw(speedBoosted ? speedBtn2xImage : speedBtn1xImage,
            UI_SPEED_X, UI_SPEED_Y, UI_SPEED_W, UI_SPEED_H, 255);
    }
    DrawShrapnel();
    DrawAmmo();

    /* Clear bullet button: shown while a bullet or shrapnel is flying and no
       question is open. Draws red "clear bullet" text; clicking it removes the
       bullet and all shrapnel. The ammo used for that shot is not refunded. */
    if (!awaitingQuestion && (bullet.active || ShrapnelFlying()))
    {
        int s;
        float clearX = 65.0f;
        float clearY = 760.0f;

        CP_Settings_Save();
        CP_Settings_TextSize(18.0f);
        CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
        CP_Settings_Fill(CP_Color_Create(230, 50, 60, 255));
        CP_Font_DrawText("clear bullet", clearX, clearY);
        CP_Settings_Restore();

        if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT) &&
            IsAreaClicked(clearX, clearY, 90.0f, 14.0f, CP_Input_GetMouseX(), CP_Input_GetMouseY()))
        {
            bullet.active = 0;
            for (s = 0; s < SHRAPNEL_MAX; s++)
                shrapnel[s].active = 0;
        }
    }

    if (awaitingQuestion)
        DrawQuestionPopup();
}

/*!
@brief Frees sound assets loaded during gameplay initialization.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Game_Exit(void)
{
    CP_Sound_Free(shootSound);
    CP_Sound_Free(enemyDamageSound);
    CP_Sound_Free(enemyDeathSound);
    CP_Sound_Free(powerupSound);
}