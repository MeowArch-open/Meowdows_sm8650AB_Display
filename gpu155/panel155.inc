#include "../bridge.h"
#include "../scan.h"
#include "scale.h"
namespace scan155 {
static PULONG ctl,pipes[2],back;
static PCALLBACK_OBJECT channel;
static KMUTEX lock;
static bool online,disabled,pending,quarantined;
static unsigned current,lastFrame,rotationMask,reversed;
static ULONG stats[32];
static HANDLE logKey;

static void save(){
    if(!logKey||KeGetCurrentIrql()!=PASSIVE_LEVEL)return;
    UNICODE_STRING key=RTL_CONSTANT_STRING(L"Scan155");
    ZwSetValueKey(logKey,&key,0,REG_BINARY,stats,sizeof stats);
}
static unsigned get(PULONG base,unsigned off){return READ_REGISTER_ULONG(base+off/4);}
static void put(PULONG base,unsigned off,unsigned val){WRITE_REGISTER_ULONG(base+off/4,val);}
static bool ready(PULONG intf){
    ULONG n=get(intf,0x2b4);
    if(get(intf,0x60)!=0x1111||get(intf,0x284)!=9||get(intf,0x288)!=0x180031||
       get(intf,0x28c)!=0xfffffff0||n<0x80000001||n>0x80000004)return false;
    Route r={};
    r.active=get(ctl,0xf4);r.top=get(ctl,0x14);r.fetch=get(ctl,0xfc);r.pending=get(ctl,0x18);
    for(unsigned i=0;i<2;i++){
        r.lm[i]=get(ctl,i*4);r.ext[i]=get(ctl,0x40+4*i);
        r.extra|=get(ctl,0x70+4*i)|get(ctl,0xa0+4*i)|get(ctl,0xb8+4*i);
        auto p=pipes[i];
        r.v[i]={get(p,0),get(p,8),get(p,12),get(p,16),get(p,20),get(p,36),get(p,48),get(p,52),get(p,56)};
    }
    return r.valid(current);
}
// Do not write the previous surface while its flip is still pending.
// Sleep only when presents arrive faster than the DSI refresh.
static bool retire(PULONG intf){
    if(!pending)return true;
    ULONGLONG start=KeQueryInterruptTime();
    for(;;){
        if(!get(ctl,0x18)&&get(intf,0xac)!=lastFrame){
            pending=false;
            stats[4]++;
            return true;
        }
        if(KeQueryInterruptTime()-start>800000){stats[5]++;return false;}
        LARGE_INTEGER delay;delay.QuadPart=-4000;
        KeDelayExecutionThread(KernelMode,FALSE,&delay);
        stats[6]++;
    }
}
static void show(PULONG intf,unsigned next){
    KeMemoryBarrier();
    put(pipes[0],20,physical(next));put(pipes[1],20,physical(next));
    KeMemoryBarrier();
    put(ctl,0x18,3);
    KeMemoryBarrier();
    lastFrame=get(intf,0xac);pending=true;current=next;
}
static void restore(PULONG intf){
    if(!online)return;
    if(!retire(intf))disabled=true;
    if(current){
        show(intf,0);
        if(!retire(intf))disabled=true;
        stats[7]++;
    }
    rotationMask=0;
}
static PULONG io(ULONG pa,ULONG bytes=4096){
    PHYSICAL_ADDRESS addr;addr.QuadPart=pa;
    return (PULONG)MmMapIoSpaceEx(addr,bytes,PAGE_READWRITE|(bytes==4096?PAGE_NOCACHE:PAGE_WRITECOMBINE));
}
static void start(PDEVICE_OBJECT pdo,PULONG intf,ULONGLONG addr){
    KeInitializeMutex(&lock,0);
    RtlZeroMemory(stats,sizeof stats);stats[0]=155;
    IoOpenDeviceRegistryKey(pdo,PLUGPLAY_REGKEY_DRIVER,KEY_SET_VALUE,&logKey);
    disabled=quarantined;pending=false;current=rotationMask=reversed=0;
    if(addr==physical(0)){
        ctl=io(0xae16000);pipes[0]=io(0xae05000);pipes[1]=io(0xae07000);
        back=io(physical(1),0x1194000);
        channel=channel155();
        if(ctl&&pipes[0]&&pipes[1]&&back&&channel)online=ready(intf);
    }
    stats[1]=(online?1:0)|(ctl?2:0)|(pipes[0]?4:0)|(pipes[1]?8:0)|(back?16:0)|(channel?32:0);
    stats[24]=(ULONG)addr;
    save();
}
struct Hold{
    Hold(){KeWaitForSingleObject(&lock,Executive,KernelMode,FALSE,nullptr);}
    ~Hold(){KeReleaseMutex(&lock,FALSE);}
};
static void stop(PULONG intf){
    Hold guard;
    restore(intf);save();online=false;
    if(channel){ObDereferenceObject(channel);channel=nullptr;}
    if(logKey){ZwClose(logKey);logKey=nullptr;}
    if(ctl){MmUnmapIoSpace(ctl,4096);ctl=nullptr;}
    for(unsigned i=0;i<2;i++)if(pipes[i]){MmUnmapIoSpace(pipes[i],4096);pipes[i]=nullptr;}
    if(back){MmUnmapIoSpace(back,0x1194000);back=nullptr;}
}
static bool sample(PMDL mdl,unsigned *dst,unsigned pitch,unsigned w,unsigned rot,bool &confirmed){
    auto src=(const unsigned*)MmGetSystemAddressForMdlSafe(mdl,NormalPagePriority|MdlMappingNoExecute);
    if(!src)return false;
    unsigned mismatch=0,distinguish=0;
    KeMemoryBarrier();
    for(unsigned y=112;y<3200;y+=368)for(unsigned x=80;x<1440;x+=192){
        unsigned val=((volatile unsigned*)dst)[y*1440+x];
        if((val^src[pixel(x,y,rot,w,pitch/4)])&0xffffff)mismatch++;
        if((rot&1)&&((val^src[pixel(x,y,rot^2,w,pitch/4)])&0xffffff))distinguish++;
    }
    confirmed=!(rot&1)||distinguish>=3;
    stats[17]++;stats[18]=mismatch;
    return mismatch==0;
}
static bool copy(PMDL mdl,unsigned *dst,unsigned pitch,unsigned w,unsigned h,unsigned rot,unsigned target){
    unsigned key=1u<<(rot*3+(w==720?0:w==1080?1:2));
    if(stats[26]&key)return false;
    // Reject a reversed 90 degree convention before publishing that frame.
    for(unsigned retry=0;retry<2;retry++){
        Copy155 job={0x44313535,sizeof(Copy155),mdl,pitch,rot&1?h:w,rot&1?w:h,
                     (reversed&key)?(rot^2):rot,target,2};
        ExNotifyCallback(channel,&job,(PVOID)0x155);
        stats[10]=job.result;stats[11]=job.sequence;stats[12]=job.detail;
        if(job.result){
            if(job.quarantine){quarantined=disabled=true;stats[13]++;}
            if(job.result>=10)disabled=true;
            stats[14]=job.result;
            return false;
        }
        stats[15]++;
        bool confirmed=false;
        if((rotationMask&key)||sample(mdl,dst,pitch,w,rot,confirmed)){
            if(confirmed)rotationMask|=key;
            stats[16]=rotationMask;stats[19]=reversed;
            return true;
        }
        if(!(rot&1)||retry)break;
        reversed^=key;
    }
    stats[14]=31;stats[26]|=key;
    return false;
}
static NTSTATUS pin(PMDL mdl,BYTE *src){
    KPROCESSOR_MODE user=(src<=(BYTE*)MM_USER_PROBE_ADDRESS)?UserMode:KernelMode;
    __try {MmProbeAndLockPages(mdl,user,IoReadAccess);}
    __except(EXCEPTION_EXECUTE_HANDLER){return GetExceptionCode();}
    return STATUS_SUCCESS;
}
static NTSTATUS present(PULONG intf,unsigned *front,unsigned w,unsigned h,unsigned rot,const DXGKARG_PRESENT_DISPLAYONLY *a){
    Hold guard;
    if(!a->NumMoves&&!a->NumDirtyRects)return STATUS_SUCCESS;
    unsigned cols=rot&1?h:w,rows=rot&1?w:h,pitch=a->Pitch;
    if(!ZornMode(w,h)||rot>3||!a->pSource||!front||pitch<cols*4||pitch>65536||pitch%4||a->BytesPerPixel!=4||
       (a->NumMoves&&!a->pMoves)||(a->NumDirtyRects&&!a->pDirtyRect))return STATUS_INVALID_PARAMETER;
    PMDL mdl=IoAllocateMdl(a->pSource,(rows-1)*pitch+cols*4,FALSE,FALSE,nullptr);
    if(!mdl)return STATUS_INSUFFICIENT_RESOURCES;
    NTSTATUS status=pin(mdl,(BYTE*)a->pSource);
    if(!NT_SUCCESS(status)){IoFreeMdl(mdl);return status;}
    stats[2]++;stats[20]=pitch;stats[21]=w;stats[22]=rot;stats[23]=MmGetMdlByteOffset(mdl);
    bool ok=false;
    bool held=quarantined;
    if(online&&!disabled){
        if(!retire(intf)||!ready(intf)){disabled=true;stats[8]++;}
        else{
            unsigned next=1-current;
            unsigned *dst=next?(unsigned*)back:front;
            if(copy(mdl,dst,pitch,w,h,rot,next)){
                show(intf,next);stats[3]++;ok=true;
            }
        }
    }
    if(!ok){
        stats[9]++;
        auto src=(const unsigned*)MmGetSystemAddressForMdlSafe(mdl,NormalPagePriority|MdlMappingNoExecute);
        if(!src)status=STATUS_INSUFFICIENT_RESOURCES;
        else if(current||pending){
            ZornRect(front,1440,src,pitch/4,w,h,rot,0,0,cols,rows);
            restore(intf);
        }else{
            for(ULONG i=0;i<a->NumMoves;i++){
                auto r=a->pMoves[i].DestRect;
                ZornRect(front,1440,src,pitch/4,w,h,rot,r.left,r.top,r.right,r.bottom);
            }
            for(ULONG i=0;i<a->NumDirtyRects;i++){
                auto r=a->pDirtyRect[i];
                ZornRect(front,1440,src,pitch/4,w,h,rot,r.left,r.top,r.right,r.bottom);
            }
        }
    }
    if(held==quarantined){MmUnlockPages(mdl);IoFreeMdl(mdl);}
    // One locked source survives until reboot on a lost DMA completion.
    if(stats[2]==1||(ok&&stats[3]==1)||stats[2]%256==0||(!stats[25]&&disabled)){
        if(disabled)stats[25]=1;
        save();
    }
    return status;
}
}
