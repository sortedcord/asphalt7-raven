#include <windows.h>
typedef struct { DWORD a; WORD b[6]; } XS;
DWORD WINAPI XInputGetState(DWORD i, void *s) { return ERROR_DEVICE_NOT_CONNECTED; }
DWORD WINAPI XInputSetState(DWORD i, void *v) { return ERROR_DEVICE_NOT_CONNECTED; }
DWORD WINAPI XInputGetCapabilities(DWORD i, DWORD f, void *c) { return ERROR_DEVICE_NOT_CONNECTED; }
void WINAPI XInputEnable(BOOL e) {}
DWORD WINAPI XInputGetBatteryInformation(DWORD i, BYTE t, void *b) { return ERROR_DEVICE_NOT_CONNECTED; }
DWORD WINAPI XInputGetKeystroke(DWORD i, DWORD r, void *k) { return ERROR_DEVICE_NOT_CONNECTED; }
DWORD WINAPI XInputGetAudioDeviceIds(DWORD i, LPWSTR r, UINT *rc, LPWSTR c, UINT *cc) { return ERROR_DEVICE_NOT_CONNECTED; }
BOOL WINAPI DllMain(HINSTANCE h, DWORD r, void *p) { return TRUE; }
