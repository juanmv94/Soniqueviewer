#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "vis.h"
#include "gdiwin.h"

#define DUMPFILE "soniquevideodump.raw"

typedef VisInfo* (*f_funci)();

void customzoomandblur(unsigned long *v,unsigned long *vt,int XS,int YS) {
	const float zoom=0.8;
	unsigned long *vtp=vt;
	//zoom
	float centerx=XS/2;
	float centery=YS/2;
	for (int y=0;y<YS;y++) {
		for (int x=0;x<XS;x++) {
			int origx=(int)((x-centerx)*zoom+centerx);
			int origy=(int)((y-centery)*zoom+centery);
			//*(vtp++)=v[MAX(MIN(origx,XS-1),0)+MAX(MIN(origy,YS-1),0)*XS];	//Safe
			*(vtp++)=v[origx+origy*XS];	//Unsafe (zoom<1)
		}
	}
	//blur and darkness
	const int s=3;
	const int darkness=24;
	for (int y=0;y<YS;y++) {
		for (int x=0;x<XS;x++) {
			if (y==0 || x==0 || x==(XS-1) || y==(YS-1)) {
				v[x+XS*y]=vt[x+XS*y];
				continue;
			}
			int t[4]={0};
			vtp=vt+XS*(y-s/2)+(x-s/2);
			for (int i=0;i<s;i++) {
				for (int j=0;j<s;j++) {
					for (int k=0;k<4;k++) {
						t[k]+=((unsigned char*)vtp)[k];
					}
					vtp++;
				}
				vtp+=XS-s;
			}
			for (int k=0;k<4;k++) {
				((unsigned char*)(&v[x+XS*y]))[k]=max(t[k]/(s*s)-darkness,0);
			}
		}
	}
	//memmove(v,vt,XS*YS*sizeof(unsigned long));
}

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
  int delay=40;
  int dumpframes=0;
  int framecount=0;
  BOOL zoomandblur=TRUE;
  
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
			  delay=1000/atoi(argv[i+1]);
			  break;
		  }
		  case 'F': {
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
		  case 'z': {
			  zoomandblur=(strlen(argv[i+1])==1 && argv[i+1][0]=='1');
			  break;
		  }
		  default: {
			correctparameters=FALSE;
		  }
	  }
	  if (!correctparameters) break;
  }
  if (!correctparameters) {
	  printf("Wrong arguments. Usage example: \n%s Spec_n_Hopp.svp [-r 640x400][-w defaultwaveform.raw][-s defaultspectrum.raw][-v vis.ini][-f 25 / -F 250][-z 1]\n", argv[0]);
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
  unsigned long *vt;							//Temporal video buffer for customzoomandblur
  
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
	  if (zoomandblur) {
		puts("This effect enables native Sonique blur and zoom effect and will be simulated");
		vt=malloc(XS*YS*sizeof(long));
	  }
	  else {
		  puts("This effect enables native Sonique blur and zoom effect and will NOT be simulated");
	  }
  }
  
  if (vi->Version > 0) puts("This effect has mouse support");
  
  if (!dumpframes) {
	  if(!(v=startGDIwin(XS, YS, delay, vi->PluginName, vi->Version>0 ? vi->Clicked : NULL))) {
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
		  if (zoomandblur) customzoomandblur(v,vt,XS,YS);
		  else for (int j=0;j<(XS*YS);j++) v[j]=0;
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
  if ((vi->lRequired & SONIQUEVISPROC) && zoomandblur) free(vt);
  
  if (!dumpframes) {
	  /*******/
  } else {
	  free(v);
	  fclose(dump);
  }
  return EXIT_SUCCESS;
}