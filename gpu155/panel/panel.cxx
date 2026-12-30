#include "BDD.hxx"
#include "brightness.h"
#undef D
#undef PUT
static FAST_MUTEX gate;
static UCHAR last=50;
static BOOLEAN online;
static void ref(PVOID){}
static NTSTATUS levels(PVOID,ULONG size,PUCHAR count,PUCHAR values){
 *count=103;
 if(size<103 || !values)return STATUS_BUFFER_TOO_SMALL;
 values[0]=50;values[1]=40;
 for(UINT i=0;i<=100;i++)values[i+2]=(UCHAR)i;
 return STATUS_SUCCESS;
}
static NTSTATUS getLight(PVOID,PUCHAR value){*value=last;return STATUS_SUCCESS;}
static NTSTATUS setLight(PVOID,UCHAR value){
 if(value>100)return STATUS_INVALID_PARAMETER;
 ExAcquireFastMutex(&gate);
 NTSTATUS rc=online?brightness(300+(1700u*value)/100):STATUS_DEVICE_NOT_READY;
 if(NT_SUCCESS(rc))last=value;
 ExReleaseFastMutex(&gate);
 return rc;
}
NTSTATUS ZQuery(CONST PVOID context,PQUERY_INTERFACE q){
 static const GUID light={0xfde5bba4,0xb3f9,0x46fb,{0xbd,0xaa,0x07,0x28,0xce,0x31,0x00,0xb4}};
 if(RtlCompareMemory(q->InterfaceType,&light,sizeof(light))!=sizeof(light)||q->Version!=1||q->Size<sizeof(DXGK_BRIGHTNESS_INTERFACE))return STATUS_NOT_SUPPORTED;
 auto out=(PDXGK_BRIGHTNESS_INTERFACE)q->Interface;
 out->Size=sizeof(*out);out->Version=1;out->Context=context;
 out->InterfaceReference=ref;out->InterfaceDereference=ref;
 out->GetPossibleBrightness=levels;out->GetBrightness=getLight;out->SetBrightness=setLight;
 return STATUS_SUCCESS;
}
#define REG(x) (intf+(x)/4)
#define GET(x) READ_REGISTER_ULONG(REG(x))
#define SET(x,v) WRITE_REGISTER_ULONG(REG(x),v)
NTSTATUS BASIC_DISPLAY_DRIVER::PanelStart(){
 PHYSICAL_ADDRESS p;p.QuadPart=0xae36000;
 intf=(PULONG)MmMapIoSpaceEx(p,4096,PAGE_READWRITE|PAGE_NOCACHE);
 if(!intf)return STATUS_INSUFFICIENT_RESOURCES;
 if(GET(0x60)!=0x1111 || GET(0x284)!=9 || GET(0x288)!=0x180031 ||
    GET(0x28c)!=0xfffffff0 || GET(0x2b4)!=0x80000001 || (GET(0x800)&4)){
  MmUnmapIoSpace(intf,4096);intf=NULL;return STATUS_DEVICE_CONFIGURATION_ERROR;
 }
 divisor=1;phase=0;
 ExInitializeFastMutex(&gate);timedout=FALSE;online=TRUE;
 return STATUS_SUCCESS;
}
void BASIC_DISPLAY_DRIVER::PanelStop(){
 if(!intf)return;
 Control(FALSE);
 ExAcquireFastMutex(&gate);online=FALSE;
 if(dsi){MmUnmapIoSpace(dsi,4096);dsi=NULL;}
 ExReleaseFastMutex(&gate);
 SET(0x2b4,0x80000001);
 MmUnmapIoSpace(intf,4096);intf=NULL;
}
NTSTATUS BASIC_DISPLAY_DRIVER::Rate(ULONG hz){
 if(!intf||!(hz==30||hz==40||hz==60||hz==120))return STATUS_INVALID_PARAMETER;
 ULONG n=120/hz;
 SET(0x2b4,0x80000000u|n);
 if(GET(0x2b4)!=(0x80000000u|n))return STATUS_DEVICE_HARDWARE_ERROR;
 divisor=n;return STATUS_SUCCESS;
}
NTSTATUS BASIC_DISPLAY_DRIVER::Control(BOOLEAN on){
 if(!intf)return STATUS_DEVICE_NOT_READY;
 if(on){
  phase=0;SET(0x808,4);SET(0x800,GET(0x800)|4);
 }else{
  SET(0x800,GET(0x800)&~4u);SET(0x808,4);
 }
 return STATUS_SUCCESS;
}
BOOLEAN BASIC_DISPLAY_DRIVER::InterruptRoutine(ULONG){
 if(!intf || !(GET(0x804)&4))return FALSE;
 SET(0x808,4);
 if(++phase>=divisor){
  phase=0;
  DXGKARGCB_NOTIFY_INTERRUPT_DATA n={};
  n.InterruptType=DXGK_INTERRUPT_DISPLAYONLY_VSYNC;
  n.DisplayOnlyVsync.VidPnTargetId=0;
  m_DxgkInterface.DxgkCbNotifyInterrupt(m_DxgkInterface.DeviceHandle,&n);
  m_DxgkInterface.DxgkCbQueueDpc(m_DxgkInterface.DeviceHandle);
 }
 return TRUE;
}
NTSTATUS ZControl(CONST HANDLE h,DXGK_INTERRUPT_TYPE t,BOOLEAN enable){
 if(t!=DXGK_INTERRUPT_DISPLAYONLY_VSYNC&&t!=DXGK_INTERRUPT_CRTC_VSYNC)return STATUS_NOT_SUPPORTED;
 return ((BASIC_DISPLAY_DRIVER*)h)->Control(enable);
}
NTSTATUS ZScan(CONST HANDLE h,DXGKARG_GETSCANLINE *s){
 PULONG intf=((BASIC_DISPLAY_DRIVER*)h)->intf;
 if(!intf||s->VidPnTargetId)return STATUS_INVALID_PARAMETER;
 ULONG line=GET(0x298)&65535;
 s->InVerticalBlank=line>=3200;s->ScanLine=s->InVerticalBlank?0:line;
 return STATUS_SUCCESS;
}
