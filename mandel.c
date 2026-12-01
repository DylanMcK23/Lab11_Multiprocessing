/*
 * Dylan McKinney
 * CPE2600-121 Lab 12 Multithreading - Mandelbrot image generator (colors, pthreads)
 * mandel.c
 */
/// 
//  mandel.c
//  Based on example code found here:
//  https://users.cs.fiu.edu/~cpoellab/teaching/cop4610_fall22/project3.html
//
//  Converted to use jpg instead of BMP and other minor changes
//  
///
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include "jpegrw.h"

#define MAX_THREADS 50

// Everything one thread needs to calculate its part of the image.
// A pthread function only gets one argument, so we pass a pointer to this struct.
typedef struct thread_data {
	imgRawImage *img;       // the shared image (each thread writes different rows)
	double xmin, xmax;      // the full image range in x
	double ymin, ymax;      // the full image range in y
	int max;                // max iterations per point
	int start_row;          // first row this thread calculates
	int end_row;            // one past the last row this thread calculates
} thread_data;

// local routines
static int iteration_to_color( int i, int max );
static int iterations_at_point( double x, double y, int max );
static void compute_image( imgRawImage *img, double xmin, double xmax,
									double ymin, double ymax, int max, int num_threads );
static void *compute_rows( void *arg );
static void show_help();


int main( int argc, char *argv[] )
{
	char c;

	// These are the default configuration values used
	// if no command line arguments are given.
	const char *outfile = "mandel.jpg";
	double xcenter = 0;
	double ycenter = 0;
	double xscale = 4;
	double yscale = 0; // calc later
	int    image_width = 1000;
	int    image_height = 1000;
	int    max = 1000;
	int    num_threads = 1;   // how many threads calculate the image

	// For each command line argument given,
	// override the appropriate configuration value.

	while((c = getopt(argc,argv,"x:y:s:W:H:m:o:t:h"))!=-1) {
		switch(c) 
		{
			case 'x':
				xcenter = atof(optarg);
				break;
			case 'y':
				ycenter = atof(optarg);
				break;
			case 's':
				xscale = atof(optarg);
				break;
			case 'W':
				image_width = atoi(optarg);
				break;
			case 'H':
				image_height = atoi(optarg);
				break;
			case 'm':
				max = atoi(optarg);
				break;
			case 'o':
				outfile = optarg;
				break;
			case 't':
				num_threads = atoi(optarg);
				break;
			case 'h':
				show_help();
				exit(1);
				break;
		}
	}

	// Number of threads must be from 1 to 20
	if(num_threads < 1 || num_threads > MAX_THREADS) {
		fprintf(stderr, "mandel: -t must be between 1 and %d\n", MAX_THREADS);
		exit(1);
	}

	// Calculate y scale based on x scale (settable) and image sizes in X and Y (settable)
	yscale = xscale / image_width * image_height;

	// Display the configuration of the image.
	printf("mandel: x=%lf y=%lf xscale=%lf yscale=%1f max=%d outfile=%s\n",xcenter,ycenter,xscale,yscale,max,outfile);

	// Create a raw image of the appropriate size.
	imgRawImage* img = initRawImage(image_width,image_height);

	// Fill it with a black
	setImageCOLOR(img,0);

	// Compute the Mandelbrot image
	compute_image(img,xcenter-xscale/2,xcenter+xscale/2,ycenter-yscale/2,ycenter+yscale/2,max,num_threads);

	// Save the image in the stated file.
	storeJpegImageFile(img,outfile);

	// free the mallocs
	freeRawImage(img);

	return 0;
}




/*
Return the number of iterations at point x, y
in the Mandelbrot space, up to a maximum of max.
*/

int iterations_at_point( double x, double y, int max )
{
	double x0 = x;
	double y0 = y;

	int iter = 0;

	while( (x*x + y*y <= 4) && iter < max ) {

		double xt = x*x - y*y + x0;
		double yt = 2*x*y + y0;

		x = xt;
		y = yt;

		iter++;
	}

	return iter;
}

/*
Compute an entire Mandelbrot image, writing each point to the given bitmap.
Scale the image to the range (xmin-xmax,ymin-ymax), limiting iterations to "max"
*/

void compute_image(imgRawImage* img, double xmin, double xmax, double ymin, double ymax, int max, int num_threads )
{
	pthread_t threads[MAX_THREADS];
	thread_data data[MAX_THREADS];
	int t;

	int height = img->height;

	// Split the image into bands of rows, one band per thread.
	// t*height/num_threads makes the bands cover every row,
	// even when height does not divide evenly.
	for(t=0;t<num_threads;t++) {
		data[t].img = img;
		data[t].xmin = xmin;
		data[t].xmax = xmax;
		data[t].ymin = ymin;
		data[t].ymax = ymax;
		data[t].max = max;
		data[t].start_row = t * height / num_threads;
		data[t].end_row = (t + 1) * height / num_threads;

		if(pthread_create(&threads[t], NULL, compute_rows, &data[t]) != 0) {
			fprintf(stderr, "mandel: could not create thread %d\n", t);
			exit(1);
		}
	}

	// Wait for every thread to finish before returning
	for(t=0;t<num_threads;t++) {
		pthread_join(threads[t], NULL);
	}
}

/*
Thread function: calculates the rows start_row up to end_row of the image.
The threads never write the same pixel, so no locking is needed.
*/

void *compute_rows( void *arg )
{
	thread_data *td = (thread_data *)arg;
	int i,j;

	int width = td->img->width;
	int height = td->img->height;

	// For every pixel in this thread's rows...
	for(j=td->start_row;j<td->end_row;j++) {

		for(i=0;i<width;i++) {

			// Determine the point in x,y space for that pixel.
			double x = td->xmin + i*(td->xmax-td->xmin)/width;
			double y = td->ymin + j*(td->ymax-td->ymin)/height;

			// Compute the iterations at that point.
			int iters = iterations_at_point(x,y,td->max);

			// Set the pixel in the bitmap.
			setPixelCOLOR(td->img,i,j,iteration_to_color(iters,td->max));
		}
	}

	return NULL;
}


/*
Convert a iteration number to a color.
Here, we just scale to gray with a maximum of imax.
Modify this function to make more interesting colors.
*/
int iteration_to_color( int iters, int max )
{
	// Points inside the set (never escaped) are black
	if(iters >= max) return 0;

	// Points that escaped get a color that cycles with the iteration count
	int red   = (iters * 5)  % 256;
	int green = (iters * 11) % 256;
	int blue  = (iters * 17) % 256;

	return (red << 16) | (green << 8) | blue;
}


// Show help message
void show_help()
{
	printf("Use: mandel [options]\n");
	printf("Where options are:\n");
	printf("-m <max>    The maximum number of iterations per point. (default=1000)\n");
	printf("-x <coord>  X coordinate of image center point. (default=0)\n");
	printf("-y <coord>  Y coordinate of image center point. (default=0)\n");
	printf("-s <scale>  Scale of the image in Mandlebrot coordinates (X-axis). (default=4)\n");
	printf("-W <pixels> Width of the image in pixels. (default=1000)\n");
	printf("-H <pixels> Height of the image in pixels. (default=1000)\n");
	printf("-t <num>    Number of threads to calculate the image, 1 to 20. (default=1)\n");
	printf("-o <file>   Set output file. (default=mandel.bmp)\n");
	printf("-h          Show this help text.\n");
	printf("\nSome examples are:\n");
	printf("mandel -x -0.5 -y -0.5 -s 0.2\n");
	printf("mandel -x -.38 -y -.665 -s .05 -m 100\n");
	printf("mandel -x 0.286932 -y 0.014287 -s .0005 -m 1000\n\n");
}