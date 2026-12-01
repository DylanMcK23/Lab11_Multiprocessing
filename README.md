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
Time for 50 frames (1000x1000, 1000 max iterations), measured by running  `./runtimings` (outputs results to `results.csv`)

| Processes | Time (s)  |
|-----------|-----------|
|1   | 177.392|
|2   | 70.437 |
|5   | 31.594 |
|10  | 22.581 |
|20  | 20.975 |
|50  | 23.605 |

![alt text](image.png)

## Movie
`mandel.mpg` is included in the repository for Lab11.

# Lab12_Multithreading

## Overview
* mandel has a new option `-t <num>` for the number of threads used to calculate one image (1, 50). A value outside that range prints an error and exists.
* compute_image() splits the image into `num_threads` bands of rows. Thread `t` gets rows `t*height/num_threads` up to `(t+1)*height/num_threads`, so that each row is covered, even when the height isn't evenly divisible.
* The threads are made with `pthread_create()` running `compute_rows()`, which is the same pixle loop as lab 11, just now for rows.
* No mutex is needed. Each pixel is calculated alone and the threads all write different rows.
* mandelmovie also has `t <num>` and passes it to each `mandel` child, so processes and threads work together.

# Build and Make
```
make
./mandelmovie -n -t 4  # 5 processes at a time, 4 threads in each.
./run_timings -g
```

# Results
Time in seconds to make 50 images (1000x1000, 1000 max iterations)
measured with `./run_timings -g` (saves in `results_grid.csv`)

![alt text](image-1.png)

# Discussion

* **Which technique impacted runtime more, multithreading or multiprocessing?**
Both gave large speedups. The slowest time was 186.98 s with 1 thread and 1 process, and the
fastest was 21.94 s with 10 threads and 50 processes, about 8.5x faster. Multiprocessing
helped more when the number of workers was small. With 1 thread, 5 processes took 31.99 s,
but with 1 process, 5 threads took 51.50 s. At 10 workers it was 22.51 s for 10 processes
versus 31.22 s for 10 threads.
I think the reason is how the work is divided. Each process makes a whole frame, so every
process has about the same amount of work and the cores stay busy. When one image is split
into bands of rows for threads, the bands are not equal. Rows that cross the Mandelbrot set
need many more iterations than rows that escape quickly, so threads with easy bands finish
early and sit idle until the slowest thread finishes at `pthread_join`. With
processes, a new frame starts as soon as one finishes, so there is less idle time.

* **Was there a sweet spot?**
The minimum was 21.94 s (10 threads, 50 processes), but many other cells were very close, and the row/collumn for the threads/processes 10 gave the most consistent and lowest average time. I do not think the differences among the cells near 22 s are meaningful. What the data does show is a floor at about 22s that is reached once there are roughly 10 or more workers, and it does not improve after that. sThe CPU in my laptop has 14 logical processors, so beyond that point extra threads and processes just share the same hardware and don't add much, if any, value. Going well past the hardware did not help, and some cells got slower (25.01 s for 5 threads and 50 processes, and 25.02 s for 50 threads and 5 processes) 