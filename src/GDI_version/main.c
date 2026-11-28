#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "vis.h"
#include "gdiwin.h"
#include "../visfx.h"

#define DUMPFILE "soniquevideodump.raw"

typedef VisInfo* (*f_funci)();

int main(int argc, char **argv) {
  //parse parameters
  BOOL correctparameters=argc>1;
  char defaultvis[]="vis.ini";
  char * customvis=NULL;
  char defaultwaveform[]="defaultwaveform.raw";
  char * customwaveform=NULL;
  char defaultspectrum[]="defaultspectrum.raw";
  char * customspectrum=NULL;
  int XS=640;
  int YS=400;
  int fps=30;
  int dumpframes=0;
  int framecount=0;
  
  for (int i=2;i<argc;i+=2) {
	  if (argv[i][0]!='-' || strlen(argv[i])!=2) {correctparameters=FALSE; break;}
	  if ((i+1)==argc) {correctparameters=FALSE; break;}
	  switch(argv[i][1]) {
		  case 'r': {
			  char * x=strchr(argv[i+1], 'x');
			  if (x==NULL) {correctparameters=FALSE; break;}
			  *x=0;
			  XS=atoi(argv[i+1]);
			  YS=atoi(x+1);
			  break;
		  }
		  case 'f': {
			  fps=atoi(argv[i+1]);
			  break;
		  }
		  case 'd': {
			  dumpframes=atoi(argv[i+1]);
			  break;
		  }
		  case 'w': {
			  customwaveform=argv[i+1];
			  break;
		  }
		  case 's': {
			  customspectrum=argv[i+1];
			  break;
		  }
		  case 'v': {
			  customvis=argv[i+1];
			  break;
		  }
		  case 'E': {
			  vis_effect=atoi(argv[i+1]);
			  break;
		  }
		  case 'F': {
			  vis_fog=atoi(argv[i+1]);
			  break;
		  }
		  case 'Z': {
			  vis_zoom=atoi(argv[i+1]);
			  break;
		  }
		  default: {
			correctparameters=FALSE;
		  }
	  }
	  if (!correctparameters) break;
  }
  if (!correctparameters) {
	  printf("Wrong arguments. Usage example: \n%s Spec_n_Hopp.svp [-r 640x400][-w defaultwaveform.raw][-s defaultspectrum.raw][-v vis.ini][-f 30 / -d 250]\n", argv[0]);
	  return EXIT_FAILURE;
  }
  
  HINSTANCE hGetProcIDDLL = LoadLibrary(argv[1]);

  if (!hGetProcIDDLL) {
    puts("Could not load the svp file");
    return EXIT_FAILURE;
  }

  // resolve function address here
  f_funci funci = (f_funci)GetProcAddress(hGetProcIDDLL, "QueryModule");
  if (!funci) {
    puts("Wrong svp file");
    return EXIT_FAILURE;
  }
  
  unsigned long *v;								//video buffer
  
  VisInfo* vi=funci();
  printf("----- %s -----\n\n", vi->PluginName);
  FILE *waveform, *spectrum;
  FILE *dump;
  char *memwaveform, *memspectrum;
  unsigned long waveformsize,spectrumsize;
  unsigned long waveformcur=0,spectrumcur=0;
  if (vi->lRequired & VI_WAVEFORM) {
	  puts("This effect requires waveform");
	  waveform=fopen(customwaveform ? customwaveform : defaultwaveform, "rb");
	  if (!waveform) {
		  puts("Could not locate waveform file");
		  return EXIT_FAILURE;
	  }
	  puts("Loading waveform file...");
	  fseek(waveform, 0, SEEK_END);
	  waveformsize=ftell(waveform);
	  memwaveform=malloc(waveformsize);
	  fseek(waveform, 0, SEEK_SET);
	  fread(memwaveform,waveformsize,1,waveform);
  }
  if (vi->lRequired & VI_SPECTRUM) {
	  puts("This effect requires spectrum");
	  spectrum=fopen(customspectrum ? customspectrum : defaultspectrum, "rb");
	  if (!spectrum) {
		  puts("Could not locate spectrum file");
		  return EXIT_FAILURE;
	  }
	  puts("Loading spectrum file...");
	  fseek(spectrum, 0, SEEK_END);
	  spectrumsize=ftell(spectrum);
	  memspectrum=malloc(spectrumsize);
	  fseek(spectrum, 0, SEEK_SET);
	  fread(memspectrum,spectrumsize,1,spectrum);
  }
  if (vi->lRequired & SONIQUEVISPROC) {
	  printf("This effect enables native Sonique visfx and will be emulated\n| Effect: %d, Fog: %d, Zoom: %d |\n", vis_effect,vis_fog,vis_zoom);
  }
  
  if (vi->Version > 0) puts("This effect has mouse support");
  
  if (!dumpframes) {
	  if(!(v=startGDIwin(XS, YS, 1000/fps, vi->PluginName, vi->Version>0 ? vi->Clicked : NULL))) {
		  puts("Could not init GDI");
		  return EXIT_FAILURE;
	  }
  } else {
	  v=malloc(XS*YS*sizeof(long));
	  dump=fopen(DUMPFILE,"wb");
	  if (!dump) {
		  puts("Could not create dump file");
		  return EXIT_FAILURE;
	  }
  }
    
  //vi->ReceiveQueryInterface(NULL);
  vi->OpenSettings(customvis ? customvis : defaultvis);
  vi->Initialize();
  VisData vd;
  while(1) {
	  vd.MillSec=GetTickCount();
	  
	  if (vi->lRequired & VI_WAVEFORM) {
		  if ((waveformcur+2*512)>waveformsize) waveformcur=0;
		  for (int i=0;i<512;i++) {
			vd.Waveform[0][i]=memwaveform[waveformcur++];
			waveformcur++;
			vd.Waveform[1][i]=memwaveform[waveformcur++];
		  }
	  }
	  
	  if (vi->lRequired & VI_SPECTRUM) {
		  if ((spectrumcur+2*256)>spectrumsize) spectrumcur=0;
		  for (int i=0;i<256;i++) {
			vd.Spectrum[0][i]=memspectrum[spectrumcur++];
			vd.Spectrum[1][i]=memspectrum[spectrumcur++];
		  }
	  }

	  if (vi->lRequired & SONIQUEVISPROC) {
		  visfx(v,XS,YS,XS);
	  }
	  vi->Render(v, XS, YS, XS, &vd);
	  //for (int j=0;j<(XS*YS);j++) v[j]|=ALPHA_MASK;
	  
	  framecount++;
	  
	  if (!dumpframes) {
		  if (!frameGDIwin()) break;
	  } else {
		  fwrite((const char*)v,XS*YS*sizeof(unsigned long),1,dump);
		  printf("frame %d/%d\n", framecount, dumpframes);
		  if (framecount==dumpframes) break;
	  }
	  
  }
  if (vi->Version > 0) vi->Deinit();	//It seems that Deinit() first comes with version 1 effects
  
  if (!dumpframes) {
	  /*******/
  } else {
	  free(v);
	  fclose(dump);
  }
  return EXIT_SUCCESS;
}