void Stage::sand(){
 chapter=1;
 cam.aim({1.6,2,4},{0,.23,0},2.76,-.16);
 cam.aperture=38;
 light.blade=sin(t);light.rotate=t*.45f;
 box({0,-.33f,0},{7,.2,7},graphite,.013);
 for(int i=-9;i<=9;i++)for(int j=-6;j<=6;j++){
  float h=.38f+.22f*cosf(i*.42f+j*.09f+t*3);
  box({i*.18f,h*.5f-.236f,j*.29f},{.132f,h,.236f},j%5?nickel:copper,.022f);
 }
 cyl({0,.56,0},.66f,.23f,steel,190,.016f);
}
V Stage::inQuartz(V,V,V,V,Mat m)const{return m.albedo;}
void Plate::sparks(const Stage&){}
