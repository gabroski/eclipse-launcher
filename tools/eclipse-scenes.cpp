#include <bits/stdc++.h>
using namespace std; typedef float F;
struct V{F x,y,z;V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};}V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}V operator*(F s)const{return{x*s,y*s,z*s};}V operator*(V b)const{return{x*b.x,y*b.y,z*b.z};}};
F dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}V norm(V a){return a*(1/sqrtf(dot(a,a)));}V mix(V a,V b,F t){return a*(1-t)+b*t;}F cl(F x){return x<0?0:x>1?1:x;}F ss(F a,F b,F x){x=cl((x-a)/(b-a));return x*x*(3-2*x);}
uint32_t hs(int x,int y,int z=0){uint32_t h=x*374761393u+y*668265263u+z*2147483647u;h=(h^(h>>13))*1274126177u;h^=h>>16;h*=2246822519u;return h^(h>>13);}F h1(int x,int y,int z=0){return hs(x,y,z)/4294967295.f;}
F vn(F x,F y,int s){int i=floorf(x),j=floorf(y);F u=x-i,v=y-j;u=u*u*(3-2*u);v=v*v*(3-2*v);return (h1(i,j,s)*(1-u)+h1(i+1,j,s)*u)*(1-v)+(h1(i,j+1,s)*(1-u)+h1(i+1,j+1,s)*u)*v;}
F fbm(F x,F y,int s,int o){F a=.5,r=0;for(int i=0;i<o;i++){r+=a*vn(x,y,s+i);x*=2.03;y*=2.03;a*=.5;}return r;}
const int N=640,H=150,WL=36;static uint8_t w[N][N][H];enum{A,GRASS,DIRT,STONE,SNOW,SAND,LOG,LEAF,PLANK,LAMP,DARK};
struct Sc{V zen,hor,glow,sun,amb;F el,az;int kind,seed;}S;V sd;
Sc sc[4]={
{{.010,.016,.045},{.06,.12,.34},{.22,.36,1.0},{.50,.62,1.25},{.075,.105,.23},.30,.30,0,11},
{{.10,.10,.30},{.92,.33,.20},{1.1,.45,.17},{1.7,.85,.45},{.22,.17,.28},.085,.22,1,47},
{{.006,.018,.035},{.03,.13,.15},{.3,.5,.6},{.38,.52,.62},{.06,.12,.13},.42,.42,2,83},
{{.13,.32,.78},{.62,.80,1.0},{1.,.9,.7},{1.55,1.4,1.15},{.36,.44,.58},.62,-.7,3,29}};
V sky(V d,bool disc=true){F e=max(d.z,0.f);V c=mix(S.hor,S.zen,powf(cl(e*1.7f),.55f));F ca=dot(d,sd),an=acosf(min(1.f,ca));
 if(S.kind==0){F R=.085;F g=expf(-max(an-R,0.f)*5.5f)*.75f+expf(-max(an-R,0.f)*26)*1.5f;V rt=norm({-sd.y,sd.x,0}),up={0,0,1};F th=atan2f(dot(d,up)-sd.z,dot(d,rt));g*=.8f+.45f*fbm(th*2.2f+20,3,5,3)*(1+.3f*sinf(th*5));c=c+S.glow*g;if(disc){c=c+V{.75,.85,1.2}*(1.6f*expf(-fabsf(an-R)*260));if(an<R)c={.006,.009,.02};}}
 else if(S.kind==1){c=c+S.glow*(expf(-an*3.2f)*.8f)+V{1.5,1.0,.5}*expf(-an*16)*.7f;if(disc&&an<.05f)c={2.4,1.8,1.1};}
 else if(S.kind==2){F az=atan2f(d.x,d.y);for(int k=0;k<3;k++){F b=.30f+.13f*k+.11f*(fbm(az*2.2f+k*9,1.5,70+k,4)-.45f)*2;F t=(e-b)/(.22f+.1f*k);if(t>0){F ray=.45f+.9f*vn(az*46+k*31,e*1.5f,90);c=c+mix({.06,.95,.55},{.35,.2,.95},cl(t*1.3f))*(expf(-t*3.2f)*ss(0,.12f,t)*ray*(.62f-.14f*k)*ss(.15,.45,fbm(az*1.7f+k*4,8,44,3)));}}
  c=c+S.glow*expf(-an*7)*.35f;V rt=norm({-sd.y,sd.x,0});if(disc&&fabsf(dot(d,rt))<.035f&&fabsf(d.z-sd.z)<.035f)c={1.3,1.4,1.45};}
 else{c=c+S.glow*expf(-an*5)*.4f;}
 if((S.kind==0||S.kind==2)&&d.z>0){F az=atan2f(d.x,d.y)*230,el=asinf(d.z)*230;int i=floorf(az),j=floorf(el);F r=h1(i,j,7);if(r>.9965f&&!(S.kind==0&&an<.09f)){F b=(r-.9965f)/.0035f;c=c+V{.8,.88,1.}*(b*b*1.1f*ss(.02,.25,e));}}
 if(d.z>.02f){F t=95/d.z;F X=d.x*t+320,Y=d.y*t;if(t<1700){int i=floorf(X/14),j=floorf(Y/14);F f=vn(i*.23f,j*.23f,S.seed+5)*.7f+.3f*h1(i,j,3);if(f>.60f&&!(S.kind==0&&an<.0851f)){V cc=S.kind==3?V{1.15,1.17,1.2}:S.kind==1?V{1.2,.62,.5}:S.hor*1.5f+V{.03,.04,.06};c=mix(c,cc,(S.kind==3?.75f:.42f)*expf(-t/650));}}}
 return c;}
struct Hit{F t;int x,y,z,m,ax,s;};
bool trace(V o,V d,F mx,Hit&h){int x=floorf(o.x),y=floorf(o.y),z=floorf(o.z);int sx=d.x>0?1:-1,sy=d.y>0?1:-1,sz=d.z>0?1:-1;F ix=fabsf(1/(d.x+1e-9f)),iy=fabsf(1/(d.y+1e-9f)),iz=fabsf(1/(d.z+1e-9f));F tx=(sx>0?x+1-o.x:o.x-x)*ix,ty=(sy>0?y+1-o.y:o.y-y)*iy,tz=(sz>0?z+1-o.z:o.z-z)*iz,t=0;int ax=2;
 while(t<mx){if(tx<ty&&tx<tz){x+=sx;t=tx;tx+=ix;ax=0;}else if(ty<tz){y+=sy;t=ty;ty+=iy;ax=1;}else{z+=sz;t=tz;tz+=iz;ax=2;}
 if(x<0||y<0||x>=N||y>=N||z<0)return 0;if(z>=H){if(sz>0)return 0;continue;}if(w[x][y][z]){h={t,x,y,z,w[x][y][z],ax,ax==0?-sx:ax==1?-sy:-sz};return 1;}}return 0;}
V lampP;thread_local mt19937 rg(1);F rn(){return (rg()>>8)/16777216.f;}
V shade(V o,V d,Hit&h){V p=o+d*h.t,n{0,0,0};(h.ax==0?n.x:h.ax==1?n.y:n.z)=h.s;V q=p+n*.002f;F u,v;if(h.ax==2){u=p.x;v=p.y;}else{u=h.ax==0?p.y:p.x;v=p.z;}int pu=floorf((u-floorf(u))*16),pv=floorf((v-floorf(v))*16);F r=h1(h.x*16+pu+h.ax*7,h.y*16+pv,h.z);V c;bool top=h.ax==2&&h.s>0;
 switch(h.m){case GRASS:c=top||pv>12-(int)(h1(h.x*16+pu,h.y,h.z)*3)?V{.17,.33,.11}:V{.27,.18,.11};break;case DIRT:c={.27,.18,.11};break;case STONE:c={.30,.31,.33};break;case SNOW:c=top||pv>9?V{.82,.87,.95}:V{.34,.35,.38};break;case SAND:c={.62,.56,.40};break;case LOG:c={.17,.11,.07};break;case LEAF:c={.07,.17,.10};break;case PLANK:c=pv%4==0?V{.22,.14,.08}:V{.42,.28,.16};break;case DARK:c={.20,.12,.09};break;case LAMP:return V{3.4,1.9,.75}*(.75f+.4f*r);}
 c=c*(.78f+.44f*r)*(h.m==LEAF?.75f+.5f*h1(h.x,h.y,h.z):1);
 F nl=max(0.f,dot(n,sd));Hit k;if(nl>0){V sdj=norm(sd+V{rn()-.5f,rn()-.5f,rn()-.5f}*.05f);if(trace(q,sdj,260,k))nl=0;}
 F ao=0;for(int i=0;i<2;i++){V a;do a={rn()*2-1,rn()*2-1,rn()*2-1};while(dot(a,a)>1);a=norm(norm(a)+n*1.01f);if(!trace(q,a,14,k))ao+=.5f;}
 V L=S.amb*(ao*(h.ax==2?1.25f:h.ax==1?.95f:.75f)*1.5f+.12f)+S.sun*nl;V lv=lampP-q;F D=sqrtf(dot(lv,lv));if(D<46){V ld=lv*(1/D);if(!trace(q,ld,D-1.6f,k)||k.m==LAMP)L=L+V{3.2,1.6,.6}*(max(0.f,dot(n,ld)*.7f+.3f)*14/(14+D*D*.55f));}
 return c*L*1.45f;}
V fog(V c,V d,F t){F f=1-expf(-powf(t/ (S.kind==3?430.f:330.f),1.6f));V fd=norm({d.x,d.y,max(d.z,.03f)});return mix(c,sky(fd,false)*.92f,f);}
V ray(V o,V d,int dep){Hit h;bool g=trace(o,d,900,h);F t=g?h.t:1e9;if(dep==0&&d.z<0){F tw=(WL+.86f-o.z)/d.z;if(tw<t&&tw>0){V p=o+d*tw;F fa=1/(1+tw*.012f);V n=norm({(vn(p.x*.9f,p.y*2.2f,8)-.5f)*.085f*fa,(vn(p.x*.8f+40,p.y*2.f,9)-.5f)*.11f*fa,1});F c=-dot(d,n);V r=d+n*(2*c);r.z=fabsf(r.z);r=norm(r);F fr=.08f+.92f*powf(1-cl(c),4);V rc=ray(p+V{0,0,.01f},r,1);V b=S.hor*V{.10,.22,.30}*.55f+S.amb*V{.1,.3,.4};return fog(mix(b,rc,cl(fr*1.05f)),d,tw);}}
 if(!g){return sky(d);}return h.m==LAMP?shade(o,d,h):fog(shade(o,d,h),d,t);}
void put(int x,int y,int z,int m){if(x>=0&&y>=0&&x<N&&y<N&&z>=0&&z<H)w[x][y][z]=m;}
int main(int c,char**v){int id=atoi(v[1]),W=atoi(v[2]),HH=W*9/16,spp=atoi(v[3]);S=sc[id];sd=norm({sinf(S.az)*cosf(S.el),cosf(S.az)*cosf(S.el),sinf(S.el)});
 static int ht[N][N];for(int x=0;x<N;x++)for(int y=0;y<N;y++){F cx=(x-320)/320.f;F f=fbm(x*.011f,y*.011f,S.seed,5);F rg_=1-fabsf(2*fbm(x*.0065f+7,y*.0065f,S.seed+40,5)-.97f)*2.1f;F far=ss(150,430,y);F side=ss(.10,.55,fabsf(cx+.04f)+ (f-.5f)*.5f);
  F z=WL-7+f*10*(.5f+side)+side*16*ss(20,120,y)*(.4f+f)+far*(8+64*max(0.f,rg_)*(.35f+.65f*fbm(x*.02f,y*.02f,S.seed+9,3)*1.5f));F sh=ss(0,48,y);z+= (1-sh)*(3+9*ss(.05,.35,fabsf(cx)*3));int h=min(H-20,(int)z);ht[x][y]=h;
  for(int k=0;k<=h;k++){int m=STONE;F sn=66+10*h1(x/3,y/3,2);if(h<=WL+1)m=SAND;else if(k==h)m=h>sn?SNOW:h>57+8*f?STONE:GRASS;else if(k>h-3&&h<60)m=DIRT;put(x,y,k,m);}}
 int hx=286,hy=92;{int best=1e9;for(int x=246;x<300;x++)for(int y=78;y<135;y++){int a=1e9,b=0;for(int i=0;i<9;i++)for(int j=0;j<8;j++){a=min(a,ht[x+i][y+j]);b=max(b,ht[x+i][y+j]);}if(a>WL+1&&a<WL+9){int s=(b-a)*12+abs(y-98)+abs(x-262)/2;if(s<best){best=s;hx=x;hy=y;}}}}
 int bz=ht[hx+4][hy];auto nearH=[&](int x,int y){return x>hx-7&&x<hx+16&&y>hy-26&&y<hy+15;};
 for(int x=3;x<N-3;x++)for(int y=14;y<N-3;y++){int h=ht[x][y];if(w[x][y][h]!=GRASS||nearH(x,y))continue;F d=fbm(x*.03f,y*.03f,S.seed+60,3);if(h1(x,y,31)>.965f+ (d<.45f?.03f:0)){if(y<34&&abs(x-320)<42)continue;int t=7+h1(x,y,32)*7;for(int k=1;k<=t;k++)put(x,y,h+k,LOG);for(int k=3;k<=t+2;k++){int r=k>t?0:(k%2?1:2)+(k<t*.5f&&k%2==0?1:0);for(int i=-r;i<=r;i++)for(int j=-r;j<=r;j++)if(abs(i)+abs(j)<=r+ (r>1))if(x+i>=0&&y+j>=0&&!w[x+i][y+j][min(H-1,h+k)])put(x+i,y+j,h+k,LEAF);}}}
 for(int i=0;i<9;i++)for(int j=0;j<8;j++){for(int k=bz-6;k<=bz;k++)put(hx+i,hy+j,k,STONE);for(int k=1;k<14;k++)put(hx+i,hy+j,bz+k,A);bool e=i==0||i==8||j==0||j==7;if(e)for(int k=1;k<=4;k++)put(hx+i,hy+j,bz+k,((i==0||i==8)&&(j==0||j==7))?LOG:PLANK);}
 for(int k=0;k<5;k++)for(int j=-1;j<9;j++)for(int i=k-1;i<=9-k;i++){bool edge=i==k-1||i==9-k;if(edge||j==0||j==7)put(hx+i,hy+j,bz+5+k,edge?DARK:PLANK);}
 for(int i:{2,6})for(int k:{2,3})put(hx+i,hy,bz+k,LAMP);put(hx+4,hy,bz+1,DARK);put(hx+4,hy,bz+2,DARK);for(int j:{2,5})put(hx+8,hy+j,bz+3,LAMP),put(hx,hy+j,bz+3,LAMP);
 lampP={hx+4.5f,hy-1.6f,bz+3.f};
 V o{322.5f,6.5f,(F)max(ht[322][6]+5,WL+13)};for(int i=-9;i<10;i++)for(int j=0;j<10;j++)for(int k=o.z-3;k<H;k++)put(322+i,j,k,A);
 F yaw=.02,pit=.055;V fw=norm({sinf(yaw)*cosf(pit),cosf(yaw)*cosf(pit),sinf(pit)}),rt=norm({fw.y,-fw.x,0}),up{rt.y*fw.z-rt.z*fw.y,rt.z*fw.x-rt.x*fw.z,rt.x*fw.y-rt.y*fw.x};F fov=.62;
 vector<uint8_t>im(W*HH*3);
#pragma omp parallel for schedule(dynamic,4)
 for(int y=0;y<HH;y++){rg.seed(y*977+3);for(int x=0;x<W;x++){V s{0,0,0};for(int k=0;k<spp;k++){F px=((x+rn())/W*2-1)*fov*16/9,py=(1-(y+rn())/HH*2)*fov;V q=ray(o,norm(fw+rt*px+up*py),0);s=s+V{min(q.x,4.f),min(q.y,4.f),min(q.z,4.f)};}s=s*(1.f/spp);auto tm=[](F a){a*=.92f;a=(a*(2.51f*a+.03f))/(a*(2.43f*a+.59f)+.14f);return (uint8_t)(255*powf(cl(a),1/2.2f)+.5f);};int i=(y*W+x)*3;im[i]=tm(s.x);im[i+1]=tm(s.y);im[i+2]=tm(s.z);}}
 printf("P6\n%d %d\n255\n",W,HH);fwrite(im.data(),1,im.size(),stdout);}
