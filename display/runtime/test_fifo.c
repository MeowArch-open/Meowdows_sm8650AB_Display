#include <assert.h>
#include <stdint.h>
typedef uint32_t ULONG,*PULONG;
typedef uint64_t ULONGLONG;
typedef struct {uint64_t QuadPart;} PHYSICAL_ADDRESS;
typedef int NTSTATUS, BOOLEAN;
enum {FALSE,TRUE,PAGE_READWRITE,PAGE_NOCACHE,STATUS_INVALID_PARAMETER,STATUS_DEVICE_NOT_READY,
      STATUS_INSUFFICIENT_RESOURCES,STATUS_DEVICE_CONFIGURATION_ERROR,STATUS_DEVICE_BUSY,STATUS_IO_TIMEOUT,STATUS_SUCCESS};
static ULONG bank[1024],words[2],count,busy,respond=1,tick;
static PULONG MmMapIoSpaceEx(PHYSICAL_ADDRESS a,int n,int prot){
 (void)prot;assert(a.QuadPart==0xae94000&&n==4096);return bank;
}
static ULONG READ_REGISTER_ULONG(PULONG p){
 if(p==bank+2 && busy){busy--;return 4;}
 return *p;
}
static void WRITE_REGISTER_ULONG(PULONG p,ULONG v){
 if(p==bank+0x17c/4){assert(count<2);words[count++]=v;}
 if(p==bank+0x110/4){*p&=~(v&1);return;}
 if(p==bank+0x90/4 && respond)bank[0x110/4]|=1;
 *p=v;
}
#define KeQueryInterruptTime() (tick+=100)
#define KeStallExecutionProcessor(t) ((void)(t))
#define KeMemoryBarrier() ((void)0)
#include "brightness.h"
int main(void){
 assert(brightness(0)==STATUS_INVALID_PARAMETER&&brightness(2001)==STATUS_INVALID_PARAMETER);
 assert(brightness(670)==STATUS_DEVICE_CONFIGURATION_ERROR);
 bank[1]=0x1f5; bank[0x84/4]=4;bank[0x3c/4]=0x14000000;bank[0x4c/4]=16;
 assert(brightness(670)==STATUS_DEVICE_BUSY && !count);
 busy=1;assert(brightness(670)==STATUS_SUCCESS);
 assert(words[0]==0xc0390003&&words[1]==0xff9e0251);
 assert(!bank[0x15c/4]&&bank[0x3c/4]==0x14000000&&bank[0x4c/4]==16);
 count=0;respond=0;busy=1;
 assert(brightness(300)==STATUS_IO_TIMEOUT);
 assert(brightness(300)==STATUS_DEVICE_NOT_READY);
}
