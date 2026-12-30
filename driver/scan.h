#pragma once
namespace scan155 {
static unsigned physical(unsigned index){return index?0xfd600000u:0xfc400000u;}
struct Route {
    unsigned lm[2],ext[2],top,active,fetch,pending,extra;
    struct Plane {unsigned size,src,out,dst,base,stride,fmt,unpack,op;} v[2];
    bool valid(unsigned index) const{
        if(top!=0xf0020000||active!=2||fetch!=0x30000||extra||pending||index>1)return false;
        for(unsigned i=0;i<2;i++){
            const Plane &p=v[i];
            if(lm[i]!=0x100002d||ext[i]||p.size!=0xc8002d0||p.out!=p.size||
               p.src!=i*720||p.dst!=p.src||p.base!=physical(index)||p.stride!=5760||
               p.fmt!=0x237ff||p.unpack!=0x3020001||p.op!=0x80000000)return false;
        }
        return true;
    }
};
static unsigned pixel(unsigned x,unsigned y,unsigned rot,unsigned w,unsigned pitch){
    const unsigned q=w/360;
    const unsigned u=rot==1?3199-y:rot==2?1439-x:rot==3?y:x;
    const unsigned v=rot==1?x:rot==2?3199-y:rot==3?1439-x:y;
    return (u*q/4)+(v*q/4)*pitch;
}
}
