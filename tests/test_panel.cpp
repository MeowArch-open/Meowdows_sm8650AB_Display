#include <cassert>
#include <cstdint>
using ULONG=unsigned;using PULONG=unsigned*;using BOOLEAN=bool;using NTSTATUS=int;
#define TRUE true
#define FALSE false
#define STATUS_SUCCESS 0
#define STATUS_INVALID_PARAMETER (-1)
#define STATUS_DEVICE_HARDWARE_ERROR (-2)
#define STATUS_DEVICE_NOT_READY (-3)
#define READ_REGISTER_ULONG(p) (*(p))
#define WRITE_REGISTER_ULONG(p,v) (*(p)=(v))
#define DXGK_INTERRUPT_DISPLAYONLY_VSYNC 5
struct DXGKARGCB_NOTIFY_INTERRUPT_DATA{int InterruptType;struct {int VidPnTargetId;} DisplayOnlyVsync;};
struct BASIC_DISPLAY_DRIVER{
 ULONG regs[1024]={};PULONG intf=regs;ULONG phase=0,divisor=1;
 struct {int DeviceHandle=0,n=0,dpc=0;
 void DxgkCbNotifyInterrupt(int,DXGKARGCB_NOTIFY_INTERRUPT_DATA *p){assert(p->InterruptType==5);++n;}
 void DxgkCbQueueDpc(int){++dpc;}}m_DxgkInterface;
 NTSTATUS Rate(ULONG);NTSTATUS Control(BOOLEAN);BOOLEAN InterruptRoutine(ULONG);
};
#include "panel_test.inc"
int main(){
 BASIC_DISPLAY_DRIVER d;
 for(unsigned rate=30;rate<=120;rate=rate==30?40:rate==40?60:rate*2){
  assert(!d.Rate(rate));assert(d.regs[0x2b4/4]==(0x80000000u|120/rate));
  d.regs[0x800/4]=32;assert(!d.Control(true));assert(d.regs[0x800/4]==36);
  d.regs[0x804/4]=0;assert(!d.InterruptRoutine(0));d.regs[0x804/4]=4;
  int start=d.m_DxgkInterface.n;
  for(int i=0;i<120;i++)assert(d.InterruptRoutine(0));
  assert(d.m_DxgkInterface.n-start==(int)rate&&d.m_DxgkInterface.dpc==d.m_DxgkInterface.n);
  assert(!d.Control(false)&&d.regs[0x800/4]==32);
 }
 assert(d.Rate(90)==STATUS_INVALID_PARAMETER);
}
