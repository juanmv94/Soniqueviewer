#include <windows.h>
#include <vfw.h>

typedef struct {
    PAVIFILE file;
    PAVISTREAM stream;
    PAVISTREAM compressed;
    AVICOMPRESSOPTIONS options;

    long frame;
	int frameSize;
} AVI_WRITER;


int AVIStart(AVI_WRITER *avi, const char *filename, int width, int height, int fps, HWND hwnd);
int AVIAddFrame(AVI_WRITER *avi, const unsigned long *pixels);
void AVIStop(AVI_WRITER *avi);
