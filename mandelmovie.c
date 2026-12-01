/*
 * Dylan McKinney
 * CPE2600-121 Lab 12 Multithreading - Creates 50 mandel frames using child processes and threads
 * mandelmovie.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

// Starting and ending scale of the zoom, and the point we zoom into
#define START_SCALE 4.0
#define END_SCALE   0.0005
#define ZOOM_X     -0.743643887037151
#define ZOOM_Y      0.131825904205330

static void show_help(void);

int main(int argc, char *argv[])
{
	char c;

	// Default values used if no command line arguments are given
	int num_children = 1;     // how many processes work at the same time
	int num_frames   = 50;    // how many images to make
	int width        = 1000;
	int height       = 1000;
	int max_iter     = 1000;
	int num_threads  = 1;     // threads each mandel child uses (Lab 12)

	// Read the command line with getopt
	while((c = getopt(argc, argv, "n:f:W:H:m:t:h")) != -1) {
		switch(c) {
			case 'n':
				num_children = atoi(optarg);
				break;
			case 'f':
				num_frames = atoi(optarg);
				break;
			case 'W':
				width = atoi(optarg);
				break;
			case 'H':
				height = atoi(optarg);
				break;
			case 'm':
				max_iter = atoi(optarg);
				break;
			case 't':
				num_threads = atoi(optarg);
				break;
			case 'h':
				show_help();
				exit(0);
				break;
			default:
				show_help();
				exit(1);
				break;
		}
	}

	// Check the values make sense
	if(num_children < 1 || num_frames < 1) {
		fprintf(stderr, "mandelmovie: -n and -f must be 1 or greater\n");
		exit(1);
	}
	if(num_threads < 1 || num_threads > 50) {
		fprintf(stderr, "mandelmovie: -t must be between 1 and 50\n");
		exit(1);
	}
	// More children than frames would never be used
	if(num_children > num_frames) {
		num_children = num_frames;
	}

	int running = 0;   // number of children currently working
	int frame;

	for(frame = 1; frame <= num_frames; frame++) {

		// If we already have the max number of children, wait for one to finish
		if(running >= num_children) {
			wait(NULL);
			running--;
		}

		// The scale shrinks by the same ratio every frame (smooth zoom)
		double ratio = (num_frames > 1) ? (double)(frame - 1) / (num_frames - 1) : 0.0;
		double scale = START_SCALE * pow(END_SCALE / START_SCALE, ratio);

		// Build the arguments for mandel as strings
		char xstr[32], ystr[32], sstr[32], wstr[16], hstr[16], mstr[16], tstr[16], ostr[32];
		snprintf(xstr, sizeof(xstr), "%.15f", ZOOM_X);
		snprintf(ystr, sizeof(ystr), "%.15f", ZOOM_Y);
		snprintf(sstr, sizeof(sstr), "%.10f", scale);
		snprintf(wstr, sizeof(wstr), "%d", width);
		snprintf(hstr, sizeof(hstr), "%d", height);
		snprintf(mstr, sizeof(mstr), "%d", max_iter);
		snprintf(tstr, sizeof(tstr), "%d", num_threads);
		snprintf(ostr, sizeof(ostr), "mandel%d.jpg", frame);

		pid_t pid = fork();

		if(pid < 0) {
			// fork failed
			perror("mandelmovie: fork");
			exit(1);
		}
		else if(pid == 0) {
			// Child: replace this process with the mandel program
			char *args[] = {"./mandel", "-x", xstr, "-y", ystr, "-s", sstr,
			                "-W", wstr, "-H", hstr, "-m", mstr, "-t", tstr, "-o", ostr, NULL};
			execv("./mandel", args);

			// Only reached if execv failed
			perror("mandelmovie: execv");
			exit(1);
		}
		else {
			// Parent: count the new child and keep going
			running++;
		}
	}

	// Wait for every child that is still running before exiting
	while(running > 0) {
		wait(NULL);
		running--;
	}

	return 0;
}

// Show help message
static void show_help(void)
{
	printf("Use: mandelmovie [options]\n");
	printf("Where options are:\n");
	printf("-n <num>    Number of child processes at one time. (default=1)\n");
	printf("-f <num>    Number of frames (images) to make. (default=50)\n");
	printf("-W <pixels> Width of each image in pixels. (default=1000)\n");
	printf("-H <pixels> Height of each image in pixels. (default=1000)\n");
	printf("-m <max>    Max iterations per point. (default=1000)\n");
	printf("-t <num>    Threads used by each mandel child, 1 to 20. (default=1)\n");
	printf("-h          Show this help text.\n");
}