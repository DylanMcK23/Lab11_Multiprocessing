CC=gcc
CFLAGS=-c -Wall -g

# mandel: needs the jpeg library and pthreads
SOURCES= mandel.c jpegrw.c
OBJECTS=$(SOURCES:.c=.o)
EXECUTABLE=mandel
LDFLAGS=-ljpeg -lpthread

# mandelmovie: starts mandel in child processes
MOVIE_SOURCES= mandelmovie.c
MOVIE_OBJECTS=$(MOVIE_SOURCES:.c=.o)
MOVIE_EXECUTABLE=mandelmovie

# run_timings: times mandelmovie with different process/thread counts
TIMING_EXECUTABLE=run_timings

all: $(EXECUTABLE) $(MOVIE_EXECUTABLE) $(TIMING_EXECUTABLE)

# pull in dependency info for *existing* .o files
-include $(OBJECTS:.o=.d)
-include $(MOVIE_OBJECTS:.o=.d)

$(EXECUTABLE): $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

# mandelmovie does not need the jpeg library, but needs math
$(MOVIE_EXECUTABLE): $(MOVIE_OBJECTS)
	$(CC) $(MOVIE_OBJECTS) -lm -o $@

# run_timings is a single file, so it is built in one step
$(TIMING_EXECUTABLE): run_timings.c
	$(CC) -Wall -g run_timings.c -o $@

.c.o:
	$(CC) $(CFLAGS) $< -o $@
	$(CC) -MM $< > $*.d

clean:
	rm -rf $(OBJECTS) $(MOVIE_OBJECTS) $(EXECUTABLE) $(MOVIE_EXECUTABLE) $(TIMING_EXECUTABLE) *.d *.jpg