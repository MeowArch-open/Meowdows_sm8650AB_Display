#include <ntddk.h>
#define WDF_TYPE_DEFAULT_SECTION_NAME ".rdata"
#include <wdf.h>
DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_UNLOAD Unload;
EVT_WDF_IO_QUEUE_IO_DEVICE_CONTROL Control;
#include "brightness.h"
static WDFDEVICE device;
static PULONG regs;
#define GET(off) READ_REGISTER_ULONG(regs+(off)/4)
static BOOLEAN match(void) {
 ULONG v=GET(0x2b4);
 return GET(0x60)==0x1111 && GET(0x284)==9 && GET(0x288)==0x180031 &&
        GET(0x28c)==0xfffffff0 && v>=0x80000001 && v<=0x80000004;
}
void Control(WDFQUEUE q,WDFREQUEST r,size_t out,size_t in,ULONG code){
 UNREFERENCED_PARAMETER(q);
 ULONG *arg,*reply,rate;
 NTSTATUS st=STATUS_INVALID_PARAMETER;
 if(code!=CTL_CODE(FILE_DEVICE_UNKNOWN,0x801,METHOD_BUFFERED,FILE_READ_ACCESS|FILE_WRITE_ACCESS) ||
    in!=4 || out!=12) goto end;
 if(!NT_SUCCESS(WdfRequestRetrieveInputBuffer(r,4,(PVOID*)&arg,NULL)) ||
    !NT_SUCCESS(WdfRequestRetrieveOutputBuffer(r,12,(PVOID*)&reply,NULL)))goto end;
 rate=*arg;
 if(rate>=0x10000 && rate<=0x1ffff){
  if(!match()){st=STATUS_DEVICE_CONFIGURATION_ERROR;goto end;}
  st=brightness(rate-0x10000);
  if(!NT_SUCCESS(st))goto end;
  rate=0;
 }
 if(rate && rate!=30 && rate!=40 && rate!=60 && rate!=120)goto end;
 st=STATUS_DEVICE_CONFIGURATION_ERROR;
 if(!match())goto end;
 if(rate){
  ULONG v=0x80000000u|(120u/rate);
  WRITE_REGISTER_ULONG(regs+0x2b4/4,v);
  if(GET(0x2b4)!=v)goto end;
 }
 reply[0]=GET(0x2b4)&0xffffu;
 if(reply[0]<1 || reply[0]>4)goto end;
 reply[0]=120/reply[0];
 reply[1]=GET(0xa4);
 reply[2]=GET(0xac);
 st=STATUS_SUCCESS;
end:
 WdfRequestCompleteWithInformation(r,st,NT_SUCCESS(st)?12:0);
}
void Unload(WDFDRIVER driver){
 UNREFERENCED_PARAMETER(driver);
 if(device) WdfObjectDelete(device);
 if(dsi) MmUnmapIoSpace(dsi,0x1000);
 if(regs) MmUnmapIoSpace(regs,0x1000);
}
NTSTATUS DriverEntry(PDRIVER_OBJECT drv,PUNICODE_STRING path){
 WDF_DRIVER_CONFIG cfg;
 WDFDRIVER driver;
 WDF_IO_QUEUE_CONFIG io;
 WDF_OBJECT_ATTRIBUTES attr;
 DECLARE_CONST_UNICODE_STRING(sec,L"D:P(A;;GA;;;SY)(A;;GA;;;BA)");
 DECLARE_CONST_UNICODE_STRING(name,L"\\Device\\ZornRate");
 DECLARE_CONST_UNICODE_STRING(link,L"\\DosDevices\\Global\\ZornRate");
 WDF_DRIVER_CONFIG_INIT(&cfg,WDF_NO_EVENT_CALLBACK);
 cfg.DriverInitFlags=WdfDriverInitNonPnpDriver;
 cfg.EvtDriverUnload=Unload;
 WDF_OBJECT_ATTRIBUTES_INIT(&attr);
 attr.ExecutionLevel=WdfExecutionLevelPassive;
 NTSTATUS st=WdfDriverCreate(drv,path,&attr,&cfg,&driver);
 if(!NT_SUCCESS(st))return st;
 PWDFDEVICE_INIT init=WdfControlDeviceInitAllocate(driver,&sec);
 if(!init)return STATUS_INSUFFICIENT_RESOURCES;
 WdfDeviceInitSetCharacteristics(init,FILE_DEVICE_SECURE_OPEN,FALSE);
 WdfDeviceInitSetExclusive(init,TRUE);
 st=WdfDeviceInitAssignName(init,&name);
 if(NT_SUCCESS(st))st=WdfDeviceCreate(&init,WDF_NO_OBJECT_ATTRIBUTES,&device);
 if(init)WdfDeviceInitFree(init);
 if(!NT_SUCCESS(st))return st;
 PHYSICAL_ADDRESS base;
 base.QuadPart=0x0ae36000;
 regs=MmMapIoSpaceEx(base,0x1000,PAGE_READWRITE|PAGE_NOCACHE);
 if(!regs){st=STATUS_INSUFFICIENT_RESOURCES;goto fail;}
 if(!match()){st=STATUS_DEVICE_CONFIGURATION_ERROR;goto fail;}
 WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&io,WdfIoQueueDispatchSequential);
 io.PowerManaged=WdfFalse; io.EvtIoDeviceControl=Control;
 st=WdfIoQueueCreate(device,&io,WDF_NO_OBJECT_ATTRIBUTES,NULL);
 if(NT_SUCCESS(st))st=WdfDeviceCreateSymbolicLink(device,&link);
 if(!NT_SUCCESS(st))goto fail;
 WdfControlFinishInitializing(device);
 return STATUS_SUCCESS;
fail:
 Unload(driver);device=NULL;regs=NULL;return st;
}
