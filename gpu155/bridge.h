#pragma once
// PASSIVE_LEVEL, kernel only, synchronous. Caller owns the read-locked MDL.
// Only a buffer index crosses this ABI. No register, address or command stream.
struct Copy155 {
    ULONG magic,bytes;
    PMDL source;
    ULONG pitch,width,height,rotation,index;
    ULONG result,sequence,detail;
    BOOLEAN quarantine;
};
static PCALLBACK_OBJECT channel155(){
    UNICODE_STRING name=RTL_CONSTANT_STRING(L"\\Callback\\ZornK80Scanout155");
    OBJECT_ATTRIBUTES attr;
    InitializeObjectAttributes(&attr,&name,OBJ_CASE_INSENSITIVE|OBJ_KERNEL_HANDLE|OBJ_PERMANENT,nullptr,nullptr);
    PCALLBACK_OBJECT obj=nullptr;
    return NT_SUCCESS(ExCreateCallback(&obj,&attr,TRUE,FALSE))?obj:nullptr;
}
