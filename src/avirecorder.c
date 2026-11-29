#include "avirecorder.h"

int AVIStart(AVI_WRITER *avi, const char *filename, int width, int height, int fps, HWND hwnd) {
    int stride = width * 4;
    avi->frameSize = stride * height;
	avi->frame = 0;

    AVIFileInit();
	HRESULT hr = AVIFileOpenA(&avi->file, filename, OF_WRITE | OF_CREATE, NULL);
	if (hr != AVIERR_OK) {AVIFileExit(); return 0;}

	AVISTREAMINFOA si = {0};	    // Create uncompressed video stream
    si.fccType = streamtypeVIDEO;
    si.fccHandler = 0;
    si.dwScale = 1;
    si.dwRate = fps;
    si.dwSuggestedBufferSize = avi->frameSize;
    SetRect(&si.rcFrame, 0, 0, width, height);
	
    hr = AVIFileCreateStreamA(avi->file, &avi->stream, &si);
    if (hr != AVIERR_OK) {AVIFileRelease(avi->file); AVIFileExit(); return 0;}

    AVICOMPRESSOPTIONS *opts = &avi->options;	// Configure compresion menu
	if (!AVISaveOptions(hwnd, 0, 1, &avi->stream, &opts)) {AVIStreamRelease(avi->stream); AVIFileRelease(avi->file); AVIFileExit(); return 0;}

    hr = AVIMakeCompressedStream(&avi->compressed, avi->stream, &avi->options, NULL);	// Create compressed video stream
    if (hr != AVIERR_OK) {AVISaveOptionsFree(1, &opts); AVIStreamRelease(avi->stream); AVIFileRelease(avi->file); AVIFileExit(); return 0;}

	BITMAPINFOHEADER bih = {0};			    // Picture format
    bih.biSize = sizeof(BITMAPINFOHEADER);
    bih.biWidth = width;
    bih.biHeight = height;
    bih.biPlanes = 1;
    bih.biBitCount = 32;
    bih.biCompression = BI_RGB;
    bih.biSizeImage = avi->frameSize;

    hr = AVIStreamSetFormat(avi->compressed, 0, &bih, sizeof(BITMAPINFOHEADER) );
	if (hr != AVIERR_OK) {AVIStreamRelease(avi->compressed); AVISaveOptionsFree(1, &opts); AVIStreamRelease(avi->stream); AVIFileRelease(avi->file); AVIFileExit(); return 0;}

    return 1;
}

int AVIAddFrame(AVI_WRITER *avi, const unsigned long *pixels) {
    HRESULT hr = AVIStreamWrite(avi->compressed, avi->frame++, 1, (LPVOID)pixels, avi->frameSize, AVIIF_KEYFRAME, NULL, NULL);
	if (hr != AVIERR_OK) return 0;
    return 1;
}

void AVIStop(AVI_WRITER *avi) {
    AVIStreamRelease(avi->compressed);
    AVICOMPRESSOPTIONS *opts = &avi->options; AVISaveOptionsFree(1, &opts);
	AVIStreamRelease(avi->stream);
    AVIFileRelease(avi->file);
    AVIFileExit();
}
