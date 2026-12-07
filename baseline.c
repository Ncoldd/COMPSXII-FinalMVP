#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define WORLD 1000.0f
#define FRAMES 10

// Bloated: padding and name waste cache line space
typedef struct {
    int type;            // 0 = circle, 1 = box
    float x, y;          // center
    float vx, vy;        // velocity
    float radius;        // circles
    float w, h;          // boxes (full width/height)
    char name[32];       // implemented to take up space
    char padding[64];    // implemented to take up space
} Object;

static unsigned int seed = 12345;

// custom rand generator
// simple rand() differs on compilers (and machines)
// baseline and optimized files get identical data regardless
static float rand_float(float lo, float hi) {
    seed = seed * 1664525u + 1013904223u;   // u - avoid math overflows
    return lo + (hi - lo) * ((seed >> 8) / 16777216.0f);  // >> - rmv lowest 8 bits (least random)
}

static float absf(float v) {
    return v < 0 ? -v : v; 
}

static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// check for overlap
// returns 1 if the two objects overlap
static int overlap(const Object* a, const Object* b) {
    float dx = a->x - b->x;
    float dy = a->y - b->y;

    if (a->type == 0 && b->type == 0) {   // circle vs circle
        float r = a->radius + b->radius;
        return dx * dx + dy * dy < r * r;
    }
    if (a->type == 1 && b->type == 1) {     // box vs box
        return absf(dx) < (a->w + b->w) / 2 && absf(dy) < (a->h + b->h) / 2;
    }

    // circle vs box: find closest point on the box to the circle center
    const Object* c = (a->type == 0) ? a : b;
    const Object* bx = (a->type == 0) ? b : a;
    // clampf - find the edge of circle or box
    float cx = clampf(c->x, bx->x - bx->w / 2, bx->x + bx->w / 2);
    float cy = clampf(c->y, bx->y - bx->h / 2, bx->y + bx->h / 2);
    float ddx = c->x - cx;
    float ddy = c->y - cy;
    return ddx * ddx + ddy * ddy < c->radius * c->radius;
}

// naive: check every object against every other object
static long long count_collisions(Object** objs, int n) {
    long long count = 0;
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if (overlap(objs[i], objs[j])) count++;
        }
    }
    return count;
}

static void move_objects(Object** objs, int n) {
    for (int i = 0; i < n; i++) {
        Object* o = objs[i];
        o->x += o->vx;
        o->y += o->vy;
        // bounce off walls
        if (o->x < 0 || o->x > WORLD) o->vx = -o->vx;
        if (o->y < 0 || o->y > WORLD) o->vy = -o->vy;
    }
}

static void run_test(int n) {
    // each object allocated separately, so they scatter across the heap
    Object** objs = malloc(n * sizeof(Object*));
    if (objs == NULL) return;
    
    seed = 12345;
    for (int i = 0; i < n; i++) {
        objs[i] = malloc(sizeof(Object));
        if (objs[i] == NULL) return;
        objs[i]->type = (int)rand_float(0.0f, 2.0f);
        objs[i]->x = rand_float(0.0f, WORLD);
        objs[i]->y = rand_float(0.0f, WORLD);
        objs[i]->vx = rand_float(-1.0f, 1.0f);
        objs[i]->vy = rand_float(-1.0f, 1.0f);
        objs[i]->radius = rand_float(2.0f, 5.0f);
        objs[i]->w = rand_float(4.0f, 10.0f);
        objs[i]->h = rand_float(4.0f, 10.0f);
    }

    long long total = 0;
    clock_t start = clock();
    for (int f = 0; f < FRAMES; f++) {
        move_objects(objs, n);
        total += count_collisions(objs, n);
    }
    clock_t end = clock();

    double ms = ((double)(end - start) / CLOCKS_PER_SEC) * 1000.0;
    printf(
        "Objects: %5d | "
        "Total collisions: %lld | "
        "Avg per frame: %.2f ms\n",
        n, total, ms / FRAMES
    );

    // two layers of allocation, so two layers of freeing
    for (int i = 0; i < n; i++) free(objs[i]);   // free each individual Object
    free(objs);   // free the array of pointers
}

int main(void) {
    int sizes[] = {1000, 5000, 10000, 20000};
    for (int i = 0; i < 4; i++) run_test(sizes[i]); 
}

