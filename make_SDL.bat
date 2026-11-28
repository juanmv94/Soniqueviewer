g++ -O3 -ffast-math -o soniqueviewer_SDL.exe src/SDL_version/main.cpp src/visfx.c -lmingw32 -lSDL2main -lSDL2
strip -s soniqueviewer_SDL.exe
