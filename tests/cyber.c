#include "../demo/cyber_math.h"
#include <assert.h>
int main(void){
    CyberPhase p=cyber_phase(.79,80,2);assert(p.alpha==1&&p.next==0);
    p=cyber_phase(.845,80,2);assert(fabsf(p.alpha-.5f)<.001f&&p.next==0);
    p=cyber_phase(.90,80,2);assert(p.alpha==0);
    p=cyber_phase(.955,80,2);assert(fabsf(p.alpha-.5f)<.001f&&p.next==1);
    p=cyber_phase(.999999,80,2);assert(p.alpha>.999f&&p.next==1);
    float x,y;cyber_project_xy(960,540,-80,&x,&y);assert(x==960&&y==540);
    cyber_project_xy(640,320,0,&x,&y);assert(fabsf(x-640)<.001f&&fabsf(y-320)<.001f);
    float v0x,v0y,v250x,v250y;
    cyber_project_xy_v(1450,80,-100,0,&v0x,&v0y);
    cyber_project_xy_v(1450,80,-250,250,&v250x,&v250y);
    assert(fabsf(v0y-80)<.01f&&v250y<v0y&&isfinite(v250x));
    cyber_project_xy(970,540,-100,&x,&y);float concave_near=x-960;
    cyber_project_xy(1910,540,-100,&x,&y);float concave_edge=x-960;
    assert(concave_edge/950.f>concave_near/10.f);
    /* Interior-sphere invariants: verticals bend inward near top/bottom,
       symmetry is retained and each visible local cell preserves winding. */
    for(int c=-100;c<=0;c+=20){
        float mx,my,tx,ty;cyber_project_xy(1450,540,c,&mx,&my);
        cyber_project_xy(1450,80,c,&tx,&ty);
        if(c<0)assert(tx<mx);else assert(tx==mx);
        for(int i=-15;i<=15;i++)for(int j=-15;j<=15;j++){
            float sx=960.f+i*96.f,sy=540.f+j*54.f;
            float xx,xy,yx,yy;cyber_project_basis(sx,sy,c,&xx,&xy,&yx,&yy);
            assert(fabsf(xx*yy-xy*yx)>.001f);
            float lx,ly,rx,ry;cyber_project_xy(sx,sy,c,&lx,&ly);
            cyber_project_xy(1920.f-sx,1080.f-sy,c,&rx,&ry);
            assert(fabsf(lx+rx-1920)<.01f&&fabsf(ly+ry-1080)<.01f);
        }
    }
    /* The extended 250% ranges remain finite and retain every visible cell. */
    for(int c=-250;c<=0;c+=25)for(int v=0;v<=250;v+=25)
        for(int i=-10;i<=10;i++)for(int j=-10;j<=10;j++){
            float xx,xy,yx,yy;
            cyber_project_basis_v(960.f+i*96.f,540.f+j*54.f,c,v,&xx,&xy,&yx,&yy);
            assert(isfinite(xx)&&isfinite(xy)&&isfinite(yx)&&isfinite(yy));
            assert(fabsf(xx*yy-xy*yx)>.001f);
        }
    /* 0951: verify UI conversion, unchanged old geometry and the extension. */
    assert(cyber_curvature_ui(0)==0&&cyber_curvature_ui(-400)==100);
    assert(cyber_curvature_internal(100)==400&&cyber_curvature_internal(50)==200);
    assert(cyber_curvature_ui(-250)==63);
    for(int c=-400;c<=0;c+=20)for(int v=0;v<=400;v+=20)
        for(int i=-10;i<=10;i++)for(int j=-10;j<=10;j++){
            float sx=960.f+i*96.f,sy=540.f+j*54.f;
            float a,b,xx,xy,yx,yy;
            cyber_project_xy_v(sx,sy,c,v,&a,&b);
            assert(isfinite(a)&&isfinite(b));
            cyber_project_basis_v(sx,sy,c,v,&xx,&xy,&yx,&yy);
            assert(isfinite(xx)&&isfinite(xy)&&isfinite(yx)&&isfinite(yy));
            assert(xx*yy-xy*yx>.0001f);
            if(c>=-250&&v<=250){
                float oldx,oldy;cyber_project_sphere_250(sx,sy,c,v,&oldx,&oldy);
                assert(a==oldx&&b==oldy);
            }
        }
    float oldx,oldy,newx,newy;
    cyber_project_xy_v(1300,720,-250,250,&oldx,&oldy);
    cyber_project_xy_v(1300,720,-400,400,&newx,&newy);
    assert(fabsf(newx-960)<fabsf(oldx-960));
    assert(fabsf(newy-540)<fabsf(oldy-540));
    /* 0952: preserve every setting through 70%, including the reference. */
    for(int c=-280;c<=0;c+=20)for(int v=0;v<=280;v+=20)
        for(int i=-10;i<=10;i++)for(int j=-10;j<=10;j++){
            float sx=960.f+i*96.f,sy=540.f+j*54.f,a,b,rx,ry;
            cyber_project_reference_70(sx,sy,c,v,&rx,&ry);
            cyber_project_xy_v(sx,sy,c,v,&a,&b);
            assert(a==rx&&b==ry);
        }
    /* Equal-strength added deformation is radial in normalized coordinates. */
    for(int i=0;i<=10;i++){
        float r=i*.1f;
        float axial=cyber_oval_scale(r*r,1.f);
        float d=r*.70710678118f;
        assert(fabsf(axial-cyber_oval_scale(d*d+d*d,1.f))<.00001f);
        assert(axial>0.f);
    }
    assert(cyber_oval_scale(0.f,1.f)<cyber_oval_scale(.25f,1.f));
    assert(cyber_oval_scale(1.f,1.f)==1.f);
    for(int c=-400;c<=-280;c+=4)for(int v=280;v<=400;v+=4)
        for(int i=-10;i<=10;i+=2)for(int j=-10;j<=10;j+=2){
            float x0=960.f+i*96.f,y0=540.f+j*54.f,a,b,rx,ry,xx,xy,yx,yy;
            cyber_project_xy_v(x0,y0,c,v,&a,&b);
            cyber_project_xy_v(1920.f-x0,1080.f-y0,c,v,&rx,&ry);
            assert(isfinite(a)&&isfinite(b));
            assert(fabsf(a+rx-1920.f)<.02f&&fabsf(b+ry-1080.f)<.02f);
            cyber_project_basis_v(x0,y0,c,v,&xx,&xy,&yx,&yy);
            assert(xx*yy-xy*yx>.0001f);
        }
    /* 0953: horizontal bow must increase, not unwind, beyond 80%.
       Compare each vertical line to its own mid-height position. */
    for(int v=0;v<=400;v+=20)for(int col=1;col<=10;col++)
        for(int row=1;row<=10;row++){
            float sx=960.f+col*72.f,sy=540.f+row*54.f;
            float last=2.f;
            for(int c=320;c<=400;c+=4){
                float ax,ay,mx,my;
                cyber_project_xy_v(sx,sy,-c,v,&ax,&ay);
                cyber_project_xy_v(sx,540.f,-c,v,&mx,&my);
                float ratio=(ax-960.f)/(mx-960.f);
                assert(ratio<=last+.00001f);
                last=ratio;
            }
        }
    /* 0954: unchanged reference at zero; all four diagonal sectors move
       symmetrically; no change along axes, no local winding inversion. */
    for(int h=-400;h<=0;h+=40)for(int v=0;v<=400;v+=40)
        for(int i=-10;i<=10;i++)for(int j=-10;j<=10;j++){
            float sx=960.f+i*96.f,sy=540.f+j*54.f,rx,ry,ax,ay;
            cyber_project_xy_v(sx,sy,h,v,&rx,&ry);
            cyber_project_xy_d(sx,sy,h,v,0,&ax,&ay);
            assert(ax==rx&&ay==ry);
            for(int d=-100;d<=100;d+=50){
                float bx,by,xx,xy,yx,yy;
                cyber_project_xy_d(sx,sy,h,v,d,&ax,&ay);
                cyber_project_xy_d(1920.f-sx,1080.f-sy,h,v,d,&bx,&by);
                assert(isfinite(ax)&&isfinite(ay));
                assert(fabsf(ax+bx-1920.f)<.03f&&fabsf(ay+by-1080.f)<.03f);
                cyber_project_basis_d(sx,sy,h,v,d,&xx,&xy,&yx,&yy);
                assert(xx*yy-xy*yx>.0001f);
                if(i==0||j==0){assert(fabsf(ax-rx)<.001f&&fabsf(ay-ry)<.001f);}
            }
        }
    for(int d=-100;d<=100;d+=10){
        float ax=1440.f,ay=810.f;
        cyber_diagonal_morph(&ax,&ay,d);
        if(d>0){assert(ax<1440.f&&ay<810.f);}
        if(d<0){assert(ax>1440.f&&ay>810.f);}
    }
    /* 0955: actual interior camera; inverse rays hit the complete viewport.
       Check positive local winding and symmetry over the visible surface,
       including points beyond the forward 90-degree hemisphere. */
    for(int h=0;h<=400;h+=100)for(int v=0;v<=400;v+=100)
        for(int depth=-90;depth<=90;depth+=45)for(int fov=15;fov<=100;fov+=17){
            float rx=cyber_ellipsoid_radius(h),ry=cyber_ellipsoid_radius(v)*.5625f;
            float camera=depth*.01f,f=540.f/tanf(fov*CYBER_PI/360.f);
            for(int i=-4;i<=4;i++)for(int j=-4;j<=4;j++){
                float X=i*240.f,Y=j*135.f;
                /* Ray in unit-sphere coordinates: C+tD. Positive root. */
                float dx=X/(f*rx),dy=Y/(f*ry),A=1.f+dx*dx+dy*dy;
                float t=(-camera+sqrtf(camera*camera+A*(1.f-camera*camera)))/A;
                float rr=hypotf(dx,dy),theta=atan2f(t*rr,camera+t);
                float k=rr>0.f?theta/(CYBER_ANGLE*rr):0.f;
                float sx=960.f+960.f*dx*k,sy=540.f+540.f*dy*k;
                float ax,ay,bx,by,xx,xy,yx,yy;
                assert(cyber_project_inside(sx,sy,-h,v,depth,fov,&ax,&ay));
                assert(fabsf(ax-(960.f+X))<.25f&&fabsf(ay-(540.f+Y))<.25f);
                assert(cyber_project_inside(1920.f-sx,1080.f-sy,-h,v,depth,fov,&bx,&by));
                assert(fabsf(ax+bx-1920.f)<.25f&&fabsf(ay+by-1080.f)<.25f);
                assert(cyber_inside_basis(sx,sy,-h,v,depth,fov,&xx,&xy,&yx,&yy));
                assert(xx*yy-xy*yx>0.f);
            }
        }
    float ax,ay,bx,by;
    assert(cyber_project_inside(960,540,-400,400,-85,85,&ax,&ay));
    assert(ax==960&&ay==540);
    assert(cyber_project_inside(1300,720,-400,400,-85,85,&ax,&ay));
    assert(cyber_project_inside(1300,720,-280,280,-85,85,&bx,&by));
    assert(ax<bx&&ay<by);
    assert(cyber_project_inside(960+960*1.8f/CYBER_ANGLE,540,-400,400,-85,85,&ax,&ay));
    /* Equal controls: axial and diagonal positions at equal normalized
       radius have equal projected radius, so there is no peanut field. */
    for(int h=0;h<=400;h+=20)for(int depth=-90;depth<=90;depth+=30){
        float x0,y0,x1,y1;
        for(int i=1;i<=8;i++){
            float r=i*.10f;
            bool a0=cyber_project_inside(960+960*r,540,-h,h,depth,85,&x0,&y0);
            bool a1=cyber_project_inside(960+960*r*.70710678f,540+540*r*.70710678f,-h,h,depth,85,&x1,&y1);
            assert(a0==a1);
            if(a0){float R0=hypotf((x0-960)/960,(y0-540)/540),R1=hypotf((x1-960)/960,(y1-540)/540);assert(fabsf(R0-R1)<.0005f*fmaxf(1.f,R0));}
        }
    }
    assert(!cyber_project_inside(960+960*3.2f/CYBER_ANGLE,540,-400,400,-85,85,&ax,&ay));
    assert(cyber_grid_pitch(64)==32.f);
    assert(cyber_glyph_coordinate(0,3,64)/cyber_grid_pitch(64)==8.f);
    assert(fabsf(cyber_visibility(960,540,4)-.04f)<.001f);
    assert(cyber_visibility(1920,1080,4)==1);
    assert(cyber_grid_visibility(960,540)>cyber_grid_visibility(1920,1080));
    /* Overscan covers screen corners throughout the user-facing range. */
    for(int c=-100;c<=0;c+=10){
        cyber_project_xy(960.f+1440.f,540.f+810.f,c,&x,&y);
        assert(x>1920&&y>1080);
    }
    /* 3D modes share one finite perspective mapping and preserve symmetry. */
    for(int mode=1;mode<=3;mode++)for(int fov=15;fov<=100;fov+=17){
        CyberSurface s={mode,fov,0,100,90};
        assert(cyber_project_surface(960,540,&s,&x,&y));
        assert(fabsf(x-960)<.01f&&fabsf(y-540)<.01f);
        float lx,ly,rx,ry;
        assert(cyber_project_surface(640,400,&s,&lx,&ly));
        assert(cyber_project_surface(1280,680,&s,&rx,&ry));
        assert(isfinite(lx)&&isfinite(ly)&&isfinite(rx)&&isfinite(ry));
        assert(fabsf(lx+rx-1920)<.02f&&fabsf(ly+ry-1080)<.02f);
    }
    CyberSurface near_camera={2,35,90,100,170};
    assert(!cyber_project_surface(1920,540,&near_camera,&x,&y));
    /* Visible 3D cells retain winding at extreme accepted camera/FOV values. */
    for(int mode=2;mode<=3;mode++)for(int fov=15;fov<=100;fov+=85)for(int depth=-90;depth<=90;depth+=180){
        CyberSurface s={mode,fov,depth,100,170};
        float ax0,ay0,bx0,by0,cx0,cy0;
        assert(cyber_project_surface(960,540,&s,&ax0,&ay0)&&cyber_project_surface(964,540,&s,&bx0,&by0)&&cyber_project_surface(960,544,&s,&cx0,&cy0));
        float winding0=(bx0-ax0)*(cy0-ay0)-(by0-ay0)*(cx0-ax0);assert(fabsf(winding0)>.0001f);
        for(int iy=-8;iy<8;iy++)for(int ix=-8;ix<8;ix++){
            float ax,ay,bx,by,cx,cy;
            float sx=960.f+ix*40.f,sy=540.f+iy*40.f;
            if(cyber_project_surface(sx,sy,&s,&ax,&ay)&&cyber_project_surface(sx+4,sy,&s,&bx,&by)&&cyber_project_surface(sx,sy+4,&s,&cx,&cy))
                assert(((bx-ax)*(cy-ay)-(by-ay)*(cx-ax))*winding0>0.f);
        }
    }
    return 0;
}
