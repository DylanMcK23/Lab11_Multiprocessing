CC=gcc
CFLAGS=-c -Wall -g
LDFLAGS=-ljpeg
SOURCES= mandel.c jpegrw.c
OBJECTS=$(SOURCES:.c=.o)
EXECUTABLE=mandel

MOVIE_SOURCES= mandelmovie.c
MOVIE_OBJECTS=$(MOVIE_SOURCES:.c=.o)
MOVIE_EXECUTABLE=mandelmovie

all: $(EXECUTABLE) $(MOVIE_EXECUTABLE)

# pull in dependency info for *existing* .o files
-include $(OBJECTS:.o=.d)
-include $(MOVIE_OBJECTS:.o=.d)

$(EXECUTABLE): $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

# mandelmovie does not need the jpeg library, but needs math
$(MOVIE_EXECUTABLE): $(MOVIE_OBJECTS)
	$(CC) $(MOVIE_OBJECTS) -lm -o $@

.c.o:
	$(CC) $(CFLAGS) $< -o $@
	$(CC) -MM $< > $*.d

clean:
	rm -rf $(OBJECTS) $(MOVIE_OBJECTS) $(EXECUTABLE) $(MOVIE_EXECUTABLE) *.d *.jpg