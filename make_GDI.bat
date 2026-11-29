gcc -O3 -ffast-math -o soniqueviewer_GDI.exe src/GDI_version/main.c src/GDI_version/gdiwin.c src/visfx.c src/avirecorder.c -lgdi32 -lvfw32
strip -s soniqueviewer_GDI.exe
