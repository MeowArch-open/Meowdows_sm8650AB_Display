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
    for(unsigned y=y0;y<y1;y++){
        const unsigned *row=src+(y*sh/dh)*sp;
        for(unsigned x=x0;x<x1;x++){
            const unsigned ox=rot==0?x:rot==1?y:rot==2?1439-x:1439-y;
            const unsigned oy=rot==0?y:rot==1?3199-x:rot==2?3199-y:x;
            dst[oy*dp+ox]=row[x*sw/dw];
        }
    }
}
