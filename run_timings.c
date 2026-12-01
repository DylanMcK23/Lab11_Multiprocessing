/*
 * Dylan McKinney
 * CPE2600-121 Lab 12 Multithreading - Times mandelmovie for processes and threads
 * run_timings.c
 *
 * Build: gcc -Wall -o run_timings run_timings.c
 * Lab 11 (processes only):   ./run_timings        -> results.csv
 * Lab 12 (threads x procs):  ./run_timings -g     -> results_grid.csv
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <sys/types.h>
#include <sys/wait.h>

#define NUM_FRAMES 50
#define NUM_VALUES 6

// The process and thread counts used for the tests
static const int values[NUM_VALUES] = {1, 2, 5, 10, 20, 50};

// Delete mandel1.jpg ... mandel50.jpg so every run starts clean
static void delete_frames(void)
{
	char name[32];
	for(int i = 1; i <= NUM_FRAMES; i++) {
		snprintf(name, sizeof(name), "mandel%d.jpg", i);
		remove(name);   // fine if the file does not exist
	}
}

// Run mandelmovie once and return the seconds it took.
// If threads is 0, the -t option is not passed.
static double time_run(int procs, int threads)
{
	char pstr[16], tstr[16];
	struct timespec start, end;

	snprintf(pstr, sizeof(pstr), "%d", procs);
	snprintf(tstr, sizeof(tstr), "%d", threads);

	delete_frames();

	clock_gettime(CLOCK_MONOTONIC, &start);

	pid_t pid = fork();
	if(pid < 0) {
		perror("run_timings: fork");
		exit(1);
	}
	else if(pid == 0) {
		// Child: hide mandelmovie's output, then become mandelmovie
		int devnull = open("/dev/null", O_WRONLY);
		if(devnull >= 0) {
			dup2(devnull, STDOUT_FILENO);
			close(devnull);
		}

		if(threads > 0) {
			char *args[] = {"./mandelmovie", "-n", pstr, "-t", tstr, NULL};
			execv("./mandelmovie", args);
		}
		else {
			char *args[] = {"./mandelmovie", "-n", pstr, NULL};
			execv("./mandelmovie", args);
		}

		// Only reached if execv failed
		perror("run_timings: execv");
		exit(1);
	}

	// Parent: wait for mandelmovie (and all its children) to finish
	waitpid(pid, NULL, 0);
	clock_gettime(CLOCK_MONOTONIC, &end);

	return (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
}

int main(int argc, char *argv[])
{
	char c;
	int grid = 0;   // 1 = Lab 12 threads x processes table

	while((c = getopt(argc, argv, "gh")) != -1) {
		switch(c) {
			case 'g':
				grid = 1;
				break;
			case 'h':
			default:
				printf("Use: run_timings [-g]\n");
				printf("-g  Lab 12 grid of threads x processes (default is processes only)\n");
				return 0;
		}
	}

	if(!grid) {
		// Lab 11: one row per process count
		FILE *out = fopen("results.csv", "w");
		if(out == NULL) {
			perror("run_timings: results.csv");
			return 1;
		}
		fprintf(out, "processes,seconds\n");

		for(int p = 0; p < NUM_VALUES; p++) {
			double secs = time_run(values[p], 0);
			printf("%d processes: %.2f s\n", values[p], secs);
			fprintf(out, "%d,%.2f\n", values[p], secs);
		}
		fclose(out);
		printf("Saved results.csv\n");
	}
	else {
		// Lab 12: one row per thread count, one column per process count
		FILE *out = fopen("results_grid.csv", "w");
		if(out == NULL) {
			perror("run_timings: results_grid.csv");
			return 1;
		}

		fprintf(out, "threads");
		for(int p = 0; p < NUM_VALUES; p++) {
			fprintf(out, ",%d procs", values[p]);
		}
		fprintf(out, "\n");

		for(int t = 0; t < NUM_VALUES; t++) {
			fprintf(out, "%d", values[t]);
			for(int p = 0; p < NUM_VALUES; p++) {
				double secs = time_run(values[p], values[t]);
				printf("threads=%d procs=%d: %.2f s\n", values[t], values[p], secs);
				fprintf(out, ",%.2f", secs);
				fflush(out);
			}
			fprintf(out, "\n");
		}
		fclose(out);
		printf("Saved results_grid.csv\n");
	}

	delete_frames();
	return 0;
}