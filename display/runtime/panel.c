typedef unsigned long U;
typedef void *H;
typedef unsigned short W;
#define API __declspec(dllimport)
API H CreateFileW(const W*,U,U,void*,U,U,H);
API int DeviceIoControl(H,U,void*,U,void*,U,U*,void*);
API H GetStdHandle(U);
API int WriteFile(H,const void*,U,U*,void*);
API int ReadFile(H,void*,U,U*,void*);
API U GetLastError(void);
API void Sleep(U);
API U GetTickCount(void);
API int CloseHandle(H);
API void ExitProcess(U);
static H dev,logFile;
static void print(const char *s){
 U n=0,w;while(s[n])n++;
 WriteFile(GetStdHandle(-11),s,n,&w,0);
 if(logFile!=(H)-1)WriteFile(logFile,s,n,&w,0);
}
static void number(U n){
 char b[12];U i=11;b[i]=0;
 do{b[--i]='0'+n%10;n/=10;}while(n);
 print(b+i);
}
static int send(U request,U *data){
 U bytes;
 if(DeviceIoControl(dev,0x22e004,&request,4,data,12,&bytes,0)&&bytes==12)return 1;
 U err=GetLastError();print("Control rejected, Win32 error ");number(err);print("\r\n");return 0;
}
static void measure(U request){
 U a[3],b[3];
 print("\r\nRequest ");number(request&65535);
 if(request>=65536)print(" brightness");
 print("\r\n");
 if(!send(request,a))return;
 if(request>=65536)print("DSI transfer completed. Check visible brightness.\r\n");
 Sleep(100);
 if(!send(0,a))return;
 U t=GetTickCount();
 Sleep(1000);
 if(!send(0,b))return;
 U ms=GetTickCount()-t;
 print("Target ");number(b[0]);print(" Hz   |   MDP ");number(b[1]-a[1]);
 print("   Frames ");number(b[2]-a[2]);print("   Elapsed ");number(ms);print(" ms\r\n");
}
void start(void){
 logFile=CreateFileW(L"panel.log",4,1,0,4,128,0);
 dev=CreateFileW(L"\\\\.\\ZornRate",0xc0000000,0,0,3,0,0);
 if(dev==(H)-1){U e=GetLastError();print("Open error ");number(e);print("\r\n");ExitProcess(1);}
 print("\r\nZORN   /   DISPLAY     01\r\n");
 measure(0);
 for(;;){
  print("\r\n  1  30 Hz     2  40 Hz     3  60 Hz     4  120 Hz\r\n  5  Dim 300   6  Normal 670   7  Bright 1200   8  High 2000\r\n  0  Measure   Q  Quit\r\n\r\nChoose a number and press Enter > ");
  char s[64];U n;
  if(!ReadFile(GetStdHandle(-10),s,sizeof(s),&n,0)||!n||s[0]=='q'||s[0]=='Q')break;
  static const U choices[]={0,30,40,60,120,65536+300,65536+670,65536+1200,65536+2000};
  if(s[0]>='0'&&s[0]<='8'&&(n==1||s[1]=='\r'||s[1]=='\n'))measure(choices[s[0]-'0']);
 }
 CloseHandle(dev);CloseHandle(logFile);ExitProcess(0);
}
