#define REG(x) (intf+(x)/4)
#define GET(x) READ_REGISTER_ULONG(REG(x))
#define SET(x,v) WRITE_REGISTER_ULONG(REG(x),v)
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
