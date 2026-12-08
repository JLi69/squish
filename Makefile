SRC=$(wildcard src/*.cpp) $(wildcard src/*.c)
SRC+=$(wildcard src/gfx/*.cpp) $(wildcard src/gfx/*.c)
SRC+=$(wildcard src/common/*.cpp) $(wildcard src/common/*.c)
SRC+=$(wildcard src/game/*.cpp) $(wildcard src/game/*.c)
SRC+=$(wildcard src/game/enemies/*.cpp) $(wildcard src/game/enemies/*.c)

HEADER=$(wildcard src/*.hpp) $(wildcard src/*.h)
HEADER+=$(wildcard src/gfx/*.hpp) $(wildcard src/gfx/*.h)
HEADER+=$(wildcard src/common/*.hpp) $(wildcard src/common/*.h)
HEADER+=$(wildcard src/game/*.hpp) $(wildcard src/game/*.h)
HEADER+=$(wildcard src/game/enemies/*.hpp) $(wildcard src/game/enemies/*.h)

OBJ=$(SRC:%=obj/release/%.o)
DEBUG_OBJ=$(SRC:%=obj/debug/%.o)
CPP=c++
BIN_NAME=squish
INCLUDE=-Iinclude -iquote src/common -iquote src/game/ -iquote src/gfx/
FLAGS=$(INCLUDE) -std=c++17 -O2
DEBUG_FLAGS=$(INCLUDE) -std=c++17 -O0 -DDEBUG -g
LD_FLAGS=-lglfw3

ifeq ($(OS), Windows_NT)
	LD_FLAGS+=-lOpenAL32
	LD_FLAGS+=-static-libgcc -static-libstdc++ -lopengl32 -lgdi32 -mwindows
else
	# Comment out the line below if you want to build a copy to distribute
	# that has the binary search in the system path only for OpenAL
	LD_FLAGS+=-Wl,-rpath='$$ORIGIN'
	LD_FLAGS+=-lopenal
	LD_FLAGS+=-lGL
endif

debug: obj/debug/src $(DEBUG_OBJ) 
	$(CPP) $(DEBUG_OBJ) -o $(BIN_NAME)_debug $(DEBUG_FLAGS) $(LD_FLAGS)
	@echo "\e[0;32m>>> Debug build complete.\e[0m"

release: obj/release/src $(OBJ)
	$(CPP) $(OBJ) -o $(BIN_NAME) $(FLAGS) $(LD_FLAGS)
	@echo "\e[0;32m>>> Release build complete.\e[0m"

obj/debug/src:
	mkdir -p obj/debug/
	find src/* -type d -exec mkdir -p -- obj/debug/{} \;

obj/release/src:
	mkdir -p obj/release/
	find src/* -type d -exec mkdir -p -- obj/release/{} \;

obj/debug/%.cpp.o: %.cpp $(HEADER)
	$(CPP) $(DEBUG_FLAGS) -c $< -o $@ 

obj/debug/%.c.o: %.c $(HEADER)
	$(CPP) $(DEBUG_FLAGS) -c $< -o $@ 

obj/release/%.cpp.o: %.cpp $(HEADER)
	$(CPP) $(FLAGS) -c $< -o $@ 

obj/release/%.c.o: %.c $(HEADER)
	$(CPP) $(FLAGS) -c $< -o $@ 

clean:
	rm -f $(BIN_NAME) $(BIN_NAME)_debug
	rm -rf obj/

run: debug
	./$(BIN_NAME)_debug

test_scene: debug
	./$(BIN_NAME)_debug --test

test: $(OBJ)
	@cd tests && make -j$(nproc)
