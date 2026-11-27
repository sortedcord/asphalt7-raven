/* XInput 1.4 for Raven: the game controllers the host's event devices report, through ravenhost.dll (RavenGamepadState and
 * RavenGamepadRumble, added by patches/raven.patch). Without those calls, as on a Raven without the patch, no controller is connected.
 * Exports carry Windows' ordinals (xinput1_4.def): programs import XInputGetState and XInputSetState by number. */
#include <windows.h>

#define ERROR_DEVICE_NOT_CONNECTED_ 1167
#define GUIDE_BUTTON 0x0400

typedef struct { WORD buttons; BYTE left_trigger, right_trigger; SHORT thumb_lx, thumb_ly, thumb_rx, thumb_ry; } GAMEPAD;
typedef struct { DWORD packet; GAMEPAD gamepad; } STATE;
typedef struct { WORD left_motor, right_motor; } VIBRATION;
typedef struct { BYTE type, subtype; WORD flags; GAMEPAD gamepad; VIBRATION vibration; } CAPABILITIES;
typedef struct { BYTE type, level; } BATTERY;

/* The library is linked without a C runtime, and the compiler may call memset for ZeroMemory and cleared structures. */
__attribute__((optimize("no-tree-loop-distribute-patterns"))) void *memset(void *target, int value, size_t size)
{
	BYTE *bytes = target;
	while (size--)
		*bytes++ = (BYTE)value;
	return target;
}

static DWORD (WINAPI *host_state)(DWORD, STATE *);
static DWORD (WINAPI *host_rumble)(DWORD, DWORD, DWORD);
static volatile LONG looked;
static volatile LONG enabled = 1;

static void find_host(void)
{
	if (InterlockedCompareExchange(&looked, 1, 0))
		return;
	HMODULE host = LoadLibraryW(L"ravenhost.dll");
	if (host) {
		host_rumble = (void *)GetProcAddress(host, "RavenGamepadRumble");
		host_state = (void *)GetProcAddress(host, "RavenGamepadState");
	}
}

static DWORD read_state(DWORD index, STATE *state)
{
	if (index >= 4)
		return ERROR_BAD_ARGUMENTS;
	if (!state)
		return ERROR_BAD_ARGUMENTS;
	find_host();
	if (!host_state)
		return ERROR_DEVICE_NOT_CONNECTED_;
	DWORD result = host_state(index, state);
	if (result == ERROR_SUCCESS && !enabled) {
		/* XInputEnable(FALSE): the controller stays connected and reads as untouched. */
		DWORD packet = state->packet;
		ZeroMemory(state, sizeof(*state));
		state->packet = packet;
	}
	return result;
}

DWORD WINAPI XInputGetStateEx(DWORD index, STATE *state)
{
	return read_state(index, state);
}

DWORD WINAPI XInputGetState(DWORD index, STATE *state)
{
	DWORD result = read_state(index, state);
	if (result == ERROR_SUCCESS)
		state->gamepad.buttons &= ~GUIDE_BUTTON;
	return result;
}

DWORD WINAPI XInputSetState(DWORD index, VIBRATION *vibration)
{
	if (index >= 4 || !vibration)
		return ERROR_BAD_ARGUMENTS;
	find_host();
	if (!host_rumble)
		return ERROR_DEVICE_NOT_CONNECTED_;
	return enabled ? host_rumble(index, vibration->left_motor, vibration->right_motor) : host_rumble(index, 0, 0);
}

DWORD WINAPI XInputGetCapabilities(DWORD index, DWORD flags, CAPABILITIES *capabilities)
{
	STATE state;
	if (!capabilities)
		return ERROR_BAD_ARGUMENTS;
	DWORD result = read_state(index, &state);
	if (result != ERROR_SUCCESS)
		return result;
	ZeroMemory(capabilities, sizeof(*capabilities));
	capabilities->type = 1;    /* XINPUT_DEVTYPE_GAMEPAD */
	capabilities->subtype = 1; /* XINPUT_DEVSUBTYPE_GAMEPAD */
	capabilities->gamepad.buttons = 0xf3ff;
	capabilities->gamepad.left_trigger = capabilities->gamepad.right_trigger = 0xff;
	capabilities->gamepad.thumb_lx = capabilities->gamepad.thumb_ly = (SHORT)0xffc0;
	capabilities->gamepad.thumb_rx = capabilities->gamepad.thumb_ry = (SHORT)0xffc0;
	capabilities->vibration.left_motor = capabilities->vibration.right_motor = 0xffff;
	(void)flags;
	return ERROR_SUCCESS;
}

void WINAPI XInputEnable(BOOL enable)
{
	InterlockedExchange(&enabled, enable ? 1 : 0);
	if (!enable) {
		find_host();
		for (DWORD index = 0; host_rumble && index < 4; ++index)
			host_rumble(index, 0, 0);
	}
}

DWORD WINAPI XInputGetBatteryInformation(DWORD index, BYTE type, BATTERY *battery)
{
	STATE state;
	if (!battery)
		return ERROR_BAD_ARGUMENTS;
	DWORD result = read_state(index, &state);
	if (result != ERROR_SUCCESS)
		return result;
	/* The charge is not known: a type of its own, full. A headset (type 1) is not there. */
	battery->type = type == 0 ? 0xff : 0x00;
	battery->level = type == 0 ? 3 : 0;
	return ERROR_SUCCESS;
}

DWORD WINAPI XInputGetKeystroke(DWORD index, DWORD reserved, void *keystroke)
{
	STATE state;
	(void)reserved;
	(void)keystroke;
	if (index == 0xff) {
		for (DWORD each = 0; each < 4; ++each)
			if (read_state(each, &state) == ERROR_SUCCESS)
				return ERROR_EMPTY;
		return ERROR_DEVICE_NOT_CONNECTED_;
	}
	DWORD result = read_state(index, &state);
	return result == ERROR_SUCCESS ? ERROR_EMPTY : result;
}

DWORD WINAPI XInputGetAudioDeviceIds(DWORD index, LPWSTR render, UINT *render_count, LPWSTR capture, UINT *capture_count)
{
	STATE state;
	DWORD result = read_state(index, &state);
	if (result != ERROR_SUCCESS)
		return result;
	/* The controller has no headset. */
	if (render && render_count && *render_count)
		render[0] = 0;
	if (capture && capture_count && *capture_count)
		capture[0] = 0;
	if (render_count)
		*render_count = 0;
	if (capture_count)
		*capture_count = 0;
	return ERROR_SUCCESS;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, void *reserved)
{
	(void)instance;
	(void)reason;
	(void)reserved;
	return TRUE;
}
