# COMPSXII-FinalMVP

Simulates thousands of circles and boxes moving in a 1000x1000 space, detects which pairs overlap each frame, and stores the total collision count. It has two versions, baseline performance and optimized performance.

## Compile

```
gcc -Wall baseline.c -o baseline
gcc -Wall optimized.c -o optimized
```

## Run Benchmarks

```
.\baseline
.\optimized
```


Each run 5 tests 1,000, 5,000, and 10,000 objects.


```
1..5 | % { .\baseline }
1..5 | % { .\optimized }
```

## Expected Baseline Output

```
Objects:  1000 | Total collisions: 838 | Avg per frame: 6.70 ms
Objects:  5000 | Total collisions: 22808 | Avg per frame: 195.70 ms
Objects: 10000 | Total collisions: 90578 | Avg per frame: 885.90 ms
```