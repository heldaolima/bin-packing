CC=g++
# Link libstdc++ and libgcc statically to avoid runtime DLL entry-point mismatches on Windows
BASE_FLAGS=-g -lm -O3 -static-libstdc++ -static-libgcc  -DNDEBUG
FLAGS=$(BASE_FLAGS) $(EXTRA_FLAGS)

SOURCES = $(wildcard *.cpp) $(wildcard data-structures/*.cpp) $(wildcard generative/*.cpp)

OBJECTS = $(SOURCES:.cpp=.o)

.PHONY: all clean

all: main.out

main.out: $(OBJECTS)
	$(CC) $(FLAGS)  -o $@ $^

%.o: %.cpp
	$(CC) $(FLAGS) -c -o $@ $<

-include $(SOURCES:.cpp=.d)

%.d: %.cpp
	@set -e; rm -f $@; \
	$(CC) -MM $(FLAGS) $< > $@.$$$$; \
	sed 's,\($*\)\.o[ :]*,\1.o $@ : ,g' < $@.$$$$ > $@; \
	rm -f $@.$$$$

clean:
	rm -f $(OBJECTS) $(SOURCES:.cpp=.d) main.out
