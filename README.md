# Dylan McKinney
# Lab11_Multiprocessing
# README.md

## Overview
`mandelmovie.c` creates 50 frames of a Mandelbrot movie by running the `mandel` program during the child processes. `mandel.c` was only modified to add `iteration_to_color()`

How `mandelmovie` works:
* Options are read with `getopt`: `-n` children at a time (default is 1), `-f` frames (default is 50), `-W`/`-H` image size, `-m` max amout of iterations, `-h` help.
* For each frame the scale shrinks by the same lost, the scale skrinks by the same ratio
* The parent calls `fork()`. The child builds the parents arguments and calls `execv(",/mandel", ...)` to make `mandel1N.jpg`.
* The parent keeps a count of runing children. When the count reaches `-n` it calls `wait()` for one to finish before starting the next process. After the last frame the parent waits for all reamining childresn so it never exists early.
* No pipes are needed since each child works alone

## Build and Run
```
make
./mandel1movie -n 5
ffmpeg -i mandel1%d.jpg mandel.mpg
```

Installed - `sudo apt install libjpeg-dev/ffmpeg` for lab to work.

## Results
Time for 50 frames (1000x1000, 1000 max iterations), measured by running  `bash runtimings.sh`

| Processes | Time (s)  |
|-----------|-----------|
|1   | 170.392, 199.510 |
|2   | 70.437, 75.834   |
|5   | 31.594, 32.380   |
|10  | 20.581, 24.676   |
|20  | 18.975, 22.515   |

## Movie
`mande.mpg` is included in the repository for Lab11.
