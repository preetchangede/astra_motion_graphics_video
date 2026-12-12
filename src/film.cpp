#include "optics.h"
#include "post.h"
#include "mineral.h"
#include "silicon.h"
#include "fab.h"
#include "compute.h"
#include "neural.h"
#include "surfaces.h"
#include "type.h"
void Stage::setup(){
 if(t<9.03f)sand();
 else if(t<21.5f)silicon();
 else if(t<30.5f)fab();
 else if(t<42)compute();
 else if(t<53)intelligence();
 light.turn=ry(light.rotate);
 commit();
}
void Plate::overlay(const Stage& s){
 if(s.chapter==1)sparks(s);
 if(s.chapter>=4)neurons(s);
}
static const V jitter[]={{-.22f,.18f,0},{.22f,-.18f,0},{-.36f,-.31f,0},{.36f,.31f,0},{.04f,-.42f,0},{-.04f,.42f,0},{.455f,-.035f,0},{-.455f,.035f,0}};
int main(int argc,char **argv){
 if(argc<6){fprintf(stderr,"film WIDTH FIRST END STEP SAMPLES [SHUTTER]\n");return 1;}
 int w=atoi(argv[1]),h=w*9/16,start=atoi(argv[2]),end=atoi(argv[3]),step=atoi(argv[4]),samples=atoi(argv[5]);
 float shutter=argc>6?atof(argv[6]):.38f;
 if(w<256||w%16||start<0||step<1||end>1800||samples<1||samples>8)return 2;
 auto dev=rtcNewDevice("threads=4");if(!dev)return 3;
 double startTime=omp_get_wtime();
 for(int frame=start;frame<end;frame+=step){
  double before=omp_get_wtime();
  Plate result(w,h);
  int n=frame>=1590?1:samples;
  vector<unsigned char> rgb;
  int primitives=0;
  for(int j=0;j<n;j++){
   float offset=n==1?0:shutter*((j+.5f)/n-.5f);
   Stage s((frame+offset)/30.f,w,samples>1,dev);
   if(frame>=1590){
    result.type(s.t);
    rgb.resize(w*h*3);
    for(size_t i=0;i<result.pix.size();i++){
     V a=result.pix[i];for(int c=0;c<3;c++)rgb[3*i+c]=sat(a[c])*255+.5f;
    }
    break;
   }
   s.setup();primitives=s.faces.size();
   V jtr=n==1?V{}:jitter[j];
   Plate pass(w,h);
   pass.shade(s,jtr.x,jtr.y);
   pass.lens(s);
   pass.overlay(s);
   #pragma omp parallel for schedule(static)
   for(size_t i=0;i<pass.pix.size();i++)result.pix[i]+=pass.pix[i]*(1.f/n);
   if(j==n-1)rgb=result.grade(s,frame);
  }
  if(fwrite(rgb.data(),1,rgb.size(),stdout)!=rgb.size())return 4;
  double now=omp_get_wtime();
  if((frame-start)%(step*10)==0||frame+step>=end||end-start<24)
   fprintf(stderr,"frame %04d  %6.2fs  %8d tri  %.3fs/frame  %.1fs elapsed\n",frame,frame/30.,primitives,now-before,now-startTime);
 }
 rtcReleaseDevice(dev);
}
