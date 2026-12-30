#pragma once
// Physical framebuffer stays portrait. Scale the invalid rectangle and rotate it
// into panel space. All strides below are in 32-bit pixels.
static inline bool ZornMode(unsigned w,unsigned h) {
    return (w==720 && h==1600)||(w==1080 && h==2400)||(w==1440 && h==3200);
}
static inline unsigned Edge(unsigned v,unsigned from,unsigned to){
    return (v*to+from-1)/from;
}
static inline void ZornRect(unsigned *dst,unsigned dp,const unsigned *src,unsigned sp,
    unsigned w,unsigned h,unsigned rot,int l,int t,int r,int b){
    if(!ZornMode(w,h)||dp<1440||rot>3)return;
    const unsigned sw=(rot&1)?h:w,sh=(rot&1)?w:h;
    const unsigned dw=(rot&1)?3200:1440,dh=(rot&1)?1440:3200;
    if(sp<sw || l<0 || t<0 || r<=l || b<=t || (unsigned)r>sw || (unsigned)b>sh)return;
    const unsigned x0=Edge(l,sw,dw),x1=Edge(r,sw,dw);
    const unsigned y0=Edge(t,sh,dh),y1=Edge(b,sh,dh);
    // Physical to source ratio is exactly 4/4, 3/4 or 2/4 in either axis.
    // Keep the framebuffer stores ascending even for a rotated source.
    const unsigned q=w/360;
    if(rot==0 || rot==2){
        for(unsigned y=y0;y<y1;y++){
            const unsigned *row=src+((y*q)>>2)*sp;
            if(rot==0){
                unsigned *out=dst+y*dp;
                if(q==4){
                    for(unsigned x=x0;x<x1;x++)out[x]=row[x];
                }else{
                    for(unsigned x=x0;x<x1;x++)out[x]=row[(x*q)>>2];
                }
            }else{
                unsigned *out=dst+(3199-y)*dp;
                for(unsigned x=x1;x>x0;--x)out[1440-x]=row[((x-1)*q)>>2];
            }
        }
        return;
    }
    // Read a short strip of source rows at a time so adjacent output
    // lines reuse the cache lines of the source even with a large stride.
    const unsigned left=rot==1?y0:1440-y1,right=rot==1?y1:1440-y0;
    const unsigned top=rot==1?3200-x1:x0,bottom=rot==1?3200-x0:x1;
    for(unsigned start=left;start<right;){
        const unsigned end=(start+32<right)?start+32:right;
        for(unsigned v=top;v<bottom;v++){
            unsigned *out=dst+v*dp;
            const unsigned *col=src+(((rot==1?3199-v:v)*q)>>2);
            if(rot==1){
                for(unsigned u=start;u<end;u++)out[u]=col[((u*q)>>2)*sp];
            }else{
                for(unsigned u=start;u<end;u++)out[u]=col[(((1439-u)*q)>>2)*sp];
            }
        }
        start=end;
    }
}
