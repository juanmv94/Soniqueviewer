gcc -O3 -ffast-math -o soniqueviewer_GDI.exe src/GDI_version/main.c src/GDI_version/gdiwin.c src/visfx.c -lgdi32
strip -s soniqueviewer_GDI.exe
