#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define WORLD 1000.0f
#define FRAMES 10
// >= max center distance two objects can collide at
#define CELL 10.0f   
// 0..1000 in cells of 10, +1 so x = 1000 still fits
#define GRID 101   

// struct of arrays, same as before
typedef struct {
    int *type;
    float *x, *y, *vx, *vy;
    float *radius, *w, *h;
} Objects;

// uniform grid: items holds object indexes sorted by cell,
// start[cell] .. start[c+1] is the slice of items inside cell c
typedef struct {
    int *start;    // GRID*GRID + 1
    int *fill;     // GRID*GRID, temp helper for building grid
    int *items;    // n
    int *cellid;   // n, which cell each object is in
} Grid;

static unsigned int seed = 12345;

static float rand_float(float lo, float hi) {
    seed = seed * 1664525u + 1013904223u;
    return lo + (hi - lo) * ((seed >> 8) / 16777216.0f);
}

static float absf(float v) { return v < 0 ? -v : v; }

static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// same overlap math as baseline
static int overlap(const Objects* o, int i, int j) {
    float dx = o->x[i] - o->x[j];
    float dy = o->y[i] - o->y[j];

    if (o->type[i] == 0 && o->type[j] == 0) {
        float r = o->radius[i] + o->radius[j];
        return dx * dx + dy * dy < r * r;
    }
    if (o->type[i] == 1 && o->type[j] == 1) {
        return absf(dx) < (o->w[i] + o->w[j]) / 2 && absf(dy) < (o->h[i] + o->h[j]) / 2;
    }

    int c = (o->type[i] == 0) ? i : j;
    int b = (o->type[i] == 0) ? j : i;
    float cx = clampf(o->x[c], o->x[b] - o->w[b] / 2, o->x[b] + o->w[b] / 2);
    float cy = clampf(o->y[c], o->y[b] - o->h[b] / 2, o->y[b] + o->h[b] / 2);
    float ddx = o->x[c] - cx;
    float ddy = o->y[c] - cy;
    return ddx * ddx + ddy * ddy < o->radius[c] * o->radius[c];
}

// turn a coordinate into a cell index, clamped because objects can drift
// slightly outside the world before they bounce back
static int cell_of(float v) {
    int c = (int)(v / CELL);
    if (c < 0) c = 0;
    if (c >= GRID) c = GRID - 1;
    return c;
}

// rebuild the grid from scratch every frame (counting sort)
static void build_grid(const Objects* o, Grid* g, int n) {
    int cells = GRID * GRID;
    for (int c = 0; c <= cells; c++) g->start[c] = 0;

    for (int i = 0; i < n; i++) {
        g->cellid[i] = cell_of(o->y[i]) * GRID + cell_of(o->x[i]);
        g->start[g->cellid[i] + 1]++;    // count objects per cell
    }
    for (int c = 0; c < cells; c++) {
        g->start[c + 1] += g->start[c];    // running total = where each cell's slice starts
        g->fill[c] = g->start[c];
    }
    for (int i = 0; i < n; i++) {
        g->items[g->fill[g->cellid[i]]++] = i; // drop each object into its cell's slice
    }
}

// only compare each object against objects in its own + 8 neighboring cells
static long long count_collisions(const Objects* o, const Grid* g, int n) {
    long long count = 0;
    for (int i = 0; i < n; i++) {
        int cx = g->cellid[i] % GRID;
        int cy = g->cellid[i] / GRID;
        for (int ny = cy - 1; ny <= cy + 1; ny++) {
            if (ny < 0 || ny >= GRID) continue;
            for (int nx = cx - 1; nx <= cx + 1; nx++) {
                if (nx < 0 || nx >= GRID) continue;
                int cell = ny * GRID + nx;
                for (int k = g->start[cell]; k < g->start[cell + 1]; k++) {
                    int j = g->items[k];
                    if (j > i && overlap(o, i, j)) count++;  // j > i so each pair counts once
                }
            }
        }
    }
    return count;
}

static void move_objects(Objects* o, int n) {
    for (int i = 0; i < n; i++) {
        o->x[i] += o->vx[i];
        o->y[i] += o->vy[i];
        if (o->x[i] < 0 || o->x[i] > WORLD) o->vx[i] = -o->vx[i];
        if (o->y[i] < 0 || o->y[i] > WORLD) o->vy[i] = -o->vy[i];
    }
}

static void free_all(Objects* o, Grid* g) {
    free(o->type); free(o->x); free(o->y); free(o->vx); free(o->vy);
    free(o->radius); free(o->w); free(o->h);
    free(g->start); free(g->fill); free(g->items); free(g->cellid);
}

static void run_test(int n) {
    Objects o;
    Grid g;
    o.type = malloc(n * sizeof(int));
    o.x = malloc(n * sizeof(float));
    o.y = malloc(n * sizeof(float));
    o.vx = malloc(n * sizeof(float));
    o.vy = malloc(n * sizeof(float));
    o.radius = malloc(n * sizeof(float));
    o.w = malloc(n * sizeof(float));
    o.h = malloc(n * sizeof(float));
    g.start = malloc((GRID * GRID + 1) * sizeof(int));
    g.fill = malloc(GRID * GRID * sizeof(int));
    g.items = malloc(n * sizeof(int));
    g.cellid = malloc(n * sizeof(int));
    if (!o.type || !o.x || !o.y || !o.vx || !o.vy || !o.radius || !o.w || !o.h ||
        !g.start || !g.fill || !g.items || !g.cellid) { // if any of these arrays failed to allocate-
        free_all(&o, &g);   // -free memory and quit. // free() has no negative affects on a NULL pointer
        return;
    }

    seed = 12345;
    for (int i = 0; i < n; i++) {
        o.type[i] = (int)rand_float(0.0f, 2.0f);
        o.x[i] = rand_float(0.0f, WORLD);
        o.y[i] = rand_float(0.0f, WORLD);
        o.vx[i] = rand_float(-1.0f, 1.0f);
        o.vy[i] = rand_float(-1.0f, 1.0f);
        o.radius[i] = rand_float(2.0f, 5.0f);
        o.w[i] = rand_float(4.0f, 10.0f);
        o.h[i] = rand_float(4.0f, 10.0f);
    }

    long long total = 0;
    clock_t start = clock();
    for (int f = 0; f < FRAMES; f++) {
        move_objects(&o, n);
        // rebuilt every frame because objects move;
        build_grid(&o, &g, n);   // grid build is timed
        total += count_collisions(&o, &g, n);
    }
    clock_t end = clock();

    double ms = ((double)(end - start) / CLOCKS_PER_SEC) * 1000.0;
    printf("Objects: %5d | Total collisions: %lld | Avg per frame: %.2f ms\n",
           n, total, ms / FRAMES);

    free_all(&o, &g);
}

int main(void) {
    int sizes[] = {1000, 5000, 10000, 20000};
    for (int i = 0; i < 4; i++) run_test(sizes[i]);
    return 0;
}