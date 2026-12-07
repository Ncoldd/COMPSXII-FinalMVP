# 2D Collision Detector

Simulates thousands of circles and axis-aligned boxes moving in a 1000x1000 space, detects which pairs overlap each frame, and reports the total collision count. Two versions are included to compare performance.

- `baseline.c`: every object is a separate malloc'd struct, and every pair of objects is checked (about n²/2 checks per frame).
- `optimized.c`: objects are stored as a struct of arrays, and a uniform grid of 10x10 cells is rebuilt each frame so each object is only compared against objects in its own cell and the 8 neighboring cells.

## Compile

```
gcc -Wall baseline.c -o baseline
gcc -Wall optimized.c -o optimized
```

Optimization levels for the optimized version:

```
gcc -O0 optimized.c -o optimized_O0
gcc -O2 optimized.c -o optimized_O2
gcc -O3 optimized.c -o optimized_O3
```

## Run

```
.\baseline
.\optimized
```

Each run tests 1,000, 5,000, 10,000, and 20,000 objects over 10 frames. To run 5 trials of each (PowerShell):

```
1..5 | % { .\baseline }
1..5 | % { .\optimized }
```

## Expected Output

Baseline:

```
Objects:  1000 | Total collisions: 838 | Avg per frame: 6.50 ms
Objects:  5000 | Total collisions: 22808 | Avg per frame: 191.30 ms
Objects: 10000 | Total collisions: 90578 | Avg per frame: 809.80 ms
Objects: 20000 | Total collisions: 359555 | Avg per frame: 3353.10 ms
```

Optimized:

```
Objects:  1000 | Total collisions: 838 | Avg per frame: 0.10 ms
Objects:  5000 | Total collisions: 22808 | Avg per frame: 0.80 ms
Objects: 10000 | Total collisions: 90578 | Avg per frame: 2.60 ms
Objects: 20000 | Total collisions: 359555 | Avg per frame: 7.80 ms
```

Times vary by machine, but the collision counts must match in both versions.

## Results (median of 5 runs, avg ms per frame)

| Objects | Baseline | Optimized | Speedup |
|---------|----------|-----------|---------|
| 1,000   | 6.50     | 0.10      | 65x     |
| 5,000   | 191.30   | 0.80      | 239x    |
| 10,000  | 809.80   | 2.60      | 311x    |
| 20,000  | 3353.10  | 7.80      | 430x    |