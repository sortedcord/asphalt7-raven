/* SPDX-License-Identifier: MIT */
#define COBJMACROS
#include <roapi.h>
#include "../../src/native/guest/raven-xaml/services_generated.h"

#define EXPECT(expr) do { if (!(expr)) return __LINE__; } while (0)
#define OK(expr) EXPECT(SUCCEEDED(expr))
#define VT(object) (*(void ***) (object))
#define CALL(obj, slot, signature, ...) ((HRESULT (WINAPI *) signature) VT(obj)[slot])(obj, ##__VA_ARGS__)
#define FACTORY(cls, iface, out) OK(get(L##cls, &IID_##iface, (void **)&(out)))
#define ACTIVATE(cls, out) OK(instance(L##cls, &(out)))
#define INDEX(obj, idx, index, out) CALL(obj, idx, (void *, UINT32, void *), index, out)
#undef OUT
#define OUT(obj, idx, out) CALL(obj, idx, (void *, void *), out)

static const IID activation = {0x00000035, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};
static const IID info_iid = {0x00000036, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};
static const IID background_map = {0x2c08602f, 0x40b1, 0x5e97, {0xae, 0x21, 0x5c, 0x04, 0xd7, 0xfb, 0x82, 0x9c}};
static const IID access_async = {0x7b44e581, 0xcfa9, 0x5763, {0xbe, 0xd7, 0x6a, 0x65, 0x73, 0x9f, 0x0d, 0xbf}};
static const IID bool_async = {0xcdb5efb3, 0x5788, 0x509d, {0x9b, 0xe1, 0x71, 0xcc, 0xb8, 0xa3, 0x36, 0x2a}};
static const IID hstring_view = {0x2f13c006, 0xa03a, 0x5f69, {0xb0, 0x90, 0x75, 0xa4, 0x3e, 0x33, 0x42, 0x3e}};
static const IID hstring_iterable = {0xe2fcc7c1, 0x3bfc, 0x5a0b, {0xb2, 0xb0, 0x72, 0xe7, 0x69, 0xd1, 0xcb, 0x7e}};
static HRESULT get(const WCHAR *cls, const IID *iid, void **out)
{
	HSTRING_HEADER head;
	HSTRING name;
	HRESULT hr = WindowsCreateStringReference(cls, lstrlenW(cls), &head, &name);
	return FAILED(hr) ? hr : RoGetActivationFactory(name, iid, out);
}
static HRESULT instance(const WCHAR *cls, void **out)
{
	IActivationFactory *f;
	HRESULT hr = get(cls, &activation, (void **)&f);
	if (FAILED(hr)) return hr;
	hr = IActivationFactory_ActivateInstance(f, (IInspectable **)out);
	winrt_put(f);
	return hr;
}
static HRESULT query(void *obj, const IID *iid, void **out)
{
	return IUnknown_QueryInterface((IUnknown *)obj, iid, out);
}
static BOOL string_is(HSTRING s, const WCHAR *wanted)
{
	UINT32 len;
	const WCHAR *p = WindowsGetStringRawBuffer(s, &len);
	return len == (UINT32)lstrlenW(wanted) && (!len || (p && !lstrcmpW(p, wanted)));
}
static HRESULT wait_until_finished(void *op)
{
	void *info;
	HRESULT hr = query(op, &info_iid, &info);
	if (FAILED(hr)) return hr;
	AsyncStatus status = Started;
	for (unsigned i = 0; status == Started && i < 5000; ++i) {
		hr = OUT(info, 7, &status);
		if (FAILED(hr) || status != Started) break;
		Sleep(1);
	}
	if (SUCCEEDED(hr) && status != Completed) hr = E_FAIL;
	winrt_put(info);
	return hr;
}

static int store(void)
{
	void *current, *sim, *license, *map;
	FACTORY("Windows.ApplicationModel.Store.CurrentApp", Windows_ApplicationModel_Store_ICurrentApp, current);
	FACTORY("Windows.ApplicationModel.Store.CurrentAppSimulator", Windows_ApplicationModel_Store_ICurrentAppSimulator, sim);
	void *apps[] = {current, sim};
	for (unsigned i = 0; i < 2; ++i) {
		void *app = apps[i];
		boolean active = FALSE, trial = TRUE;
		UINT32 n = 1;
		INT64 expiry;
		GUID id;
		OK(OUT(app, 6, &license));
		OK(OUT(app, 8, &id));
		EXPECT(id.Data1 != 0);
		OK(OUT(license, 7, &active));
		OK(OUT(license, 8, &trial));
		EXPECT(active && !trial);
		OK(OUT(license, 9, &expiry));
		EXPECT(expiry > 150000000000000000LL);
		OK(OUT(license, 6, &map));
		OK(OUT(map, 7, &n));
		EXPECT(!n);
		winrt_put(map);
		EXPECT(OUT(app, 11, &map) == E_NOTIMPL && !map);
		winrt_put(license);
		winrt_put(app);
	}
	return 0;
}

static int desktop(void)
{
	void *f, *o, *list;
	INT32 n;
	FLOAT dpi;
	FACTORY("Windows.Graphics.Display.DisplayProperties", Windows_Graphics_Display_IDisplayPropertiesStatics, f);
	OK(OUT(f, 6, &n)); EXPECT(n == 1);
	OK(OUT(f, 7, &n)); EXPECT(n == 1);
	OK(OUT(f, 12, &n)); EXPECT(n == 100);
	OK(OUT(f, 13, &dpi)); EXPECT(dpi == 96.0f);
	OK(CALL(f, 9, (void *, INT32), 5));
	OK(OUT(f, 8, &n)); EXPECT(n == 5);
	winrt_put(f);
	ACTIVATE("Windows.Devices.Input.KeyboardCapabilities", o);
	OK(OUT(o, 6, &n)); EXPECT(n == 1);
	winrt_put(o);
	FACTORY("Windows.Devices.Input.PointerDevice", Windows_Devices_Input_IPointerDeviceStatics, f);
	OK(OUT(f, 7, &list));
	OK(OUT(list, 7, &n)); EXPECT(n == 1);
	OK(INDEX(list, 6, 0, &o));
	OK(OUT(o, 6, &n)); EXPECT(n == 2);
	winrt_put(o);
	winrt_put(list);
	OK(INDEX(f, 6, 1, &o));
	OK(OUT(o, 6, &n)); EXPECT(n == 2);
	winrt_put(o);
	winrt_put(f);
	FACTORY("Windows.Devices.Sensors.Accelerometer", Windows_Devices_Sensors_IAccelerometerStatics, f);
	OK(OUT(f, 6, &o)); EXPECT(!o);
	winrt_put(f);
	ACTIVATE("Windows.System.Display.DisplayRequest", o);
	OK(CALL(o, 6, (void *)));
	OK(CALL(o, 7, (void *)));
	winrt_put(o);
	FACTORY("Windows.System.UserProfile.GlobalizationPreferences", Windows_System_UserProfile_IGlobalizationPreferencesStatics, f);
	void *view, *iterable, *iter;
	HSTRING text;
	OK(OUT(f, 9, &list));
	OK(query(list, &hstring_view, &view));
	OK(OUT(view, 7, &n)); EXPECT(n == 1);
	OK(INDEX(view, 6, 0, &text)); EXPECT(string_is(text, L"en-US"));
	WindowsDeleteString(text);
	OK(query(view, &hstring_iterable, &iterable));
	OK(OUT(iterable, 6, &iter));
	OK(OUT(iter, 6, &text)); EXPECT(string_is(text, L"en-US"));
	WindowsDeleteString(text);
	boolean more = TRUE;
	OK(OUT(iter, 8, &more)); EXPECT(!more);
	winrt_put(iter);
	winrt_put(iterable);
	winrt_put(view);
	winrt_put(list);
	OK(OUT(f, 10, &text)); EXPECT(string_is(text, L"US"));
	WindowsDeleteString(text);
	winrt_put(f);
	return 0;
}

static volatile LONG worker_thread, completion;
static HRESULT WINAPI delegate_query(void *self, REFIID iid, void **out) { *out = NULL; return E_NOINTERFACE; }
static ULONG WINAPI delegate_retain(void *self) { return 2; }
static ULONG WINAPI delegate_release(void *self) { return 1; }
static HRESULT WINAPI work(void *self, void *action)
{
	if (!action) return E_POINTER;
	InterlockedExchange(&worker_thread, GetCurrentThreadId());
	return S_OK;
}
static HRESULT WINAPI completed(void *self, void *action, AsyncStatus status)
{
	if (action && status == Completed) InterlockedIncrement(&completion);
	return S_OK;
}
static const void *const work_vt[] = {delegate_query, delegate_retain, delegate_release, work};
static const void *const completion_vt[] = {delegate_query, delegate_retain, delegate_release, completed};
static int thread_pool(void)
{
	const void *work_obj = work_vt, *completion_obj = completion_vt;
	void *f, *action, *face;
	FACTORY("Windows.System.Threading.ThreadPool", Windows_System_Threading_IThreadPoolStatics, f);
	OK(CALL(f, 6, (void *, void *, void **), &work_obj, &action));
	OK(query(action, &IID_Windows_Foundation_IAsyncAction, &face));
	OK(OUT(face, 6, &completion_obj));
	OK(wait_until_finished(face));
	OK(CALL(face, 8, (void *)));
	EXPECT(worker_thread && (DWORD)worker_thread != GetCurrentThreadId());
	for (int i = 0; !completion && i < 5000; ++i) Sleep(1);
	EXPECT(completion == 1);
	winrt_put(face);
	winrt_put(action);
	winrt_put(f);
	return 0;
}

static int crypto(void)
{
	void *f, *names, *factory, *provider, *incremental, *input, *digest, *copy;
	FACTORY("Windows.Security.Cryptography.CryptographicBuffer", Windows_Security_Cryptography_ICryptographicBufferStatics, f);
	FACTORY("Windows.Security.Cryptography.Core.HashAlgorithmNames", Windows_Security_Cryptography_Core_IHashAlgorithmNamesStatics, names);
	FACTORY("Windows.Security.Cryptography.Core.HashAlgorithmProvider", Windows_Security_Cryptography_Core_IHashAlgorithmProviderStatics, factory);
	static const WCHAR *const expected[] = {
		L"900150983cd24fb0d6963f7d28e17f72",
		L"a9993e364706816aba3e25717850c26c9cd0d89d",
		L"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
	};
	HSTRING text, decoded;
	boolean match;
	OK(WindowsCreateString(L"abc", 3, &text));
	OK(CALL(f, 15, (void *, HSTRING, INT32, void **), text, 0, &input));
	for (UINT32 encoding = 0; encoding <= 2; ++encoding) {
		OK(CALL(f, 15, (void *, HSTRING, INT32, void **), text, encoding, &copy));
		OK(CALL(f, 16, (void *, INT32, void *, HSTRING *), encoding, copy, &decoded));
		EXPECT(string_is(decoded, L"abc"));
		winrt_put(copy);
		WindowsDeleteString(decoded);
	}
	WindowsDeleteString(text);
	for (unsigned i = 0; i < 3; ++i) {
		HSTRING name;
		UINT32 size;
		OK(OUT(names, 6 + i, &name));
		OK(CALL(factory, 6, (void *, HSTRING, void **), name, &provider));
		WindowsDeleteString(name);
		OK(OUT(provider, 7, &size));
		EXPECT(size * 2 == (UINT32)lstrlenW(expected[i]));
		OK(CALL(provider, 8, (void *, void *, void **), input, &digest));
		OK(CALL(f, 12, (void *, void *, HSTRING *), digest, &text));
		EXPECT(!lstrcmpiW(WindowsGetStringRawBuffer(text, NULL), expected[i]));
		OK(CALL(f, 11, (void *, HSTRING, void **), text, &copy));
		OK(CALL(f, 6, (void *, void *, void *, boolean *), digest, copy, &match)); EXPECT(match);
		winrt_put(copy);
		WindowsDeleteString(text);
		OK(OUT(provider, 9, &incremental));
		for (int repeat = 0; repeat < 2; ++repeat) {
			OK(CALL(incremental, 6, (void *, void *), input));
			OK(OUT(incremental, 7, &copy));
			OK(CALL(f, 6, (void *, void *, void *, boolean *), digest, copy, &match)); EXPECT(match);
			winrt_put(copy);
		}
		winrt_put(incremental);
		winrt_put(digest);
		winrt_put(provider);
	}
	OK(CALL(f, 14, (void *, void *, HSTRING *), input, &text)); EXPECT(string_is(text, L"YWJj"));
	OK(CALL(f, 13, (void *, HSTRING, void **), text, &copy));
	WindowsDeleteString(text);
	OK(CALL(f, 6, (void *, void *, void *, boolean *), input, copy, &match)); EXPECT(match);
	winrt_put(copy);
	OK(INDEX(f, 7, 16, &copy));
	UINT32 size;
	BYTE *bytes;
	OK(CALL(f, 10, (void *, void *, UINT32 *, BYTE **), copy, &size, &bytes)); EXPECT(size == 16 && bytes);
	CoTaskMemFree(bytes);
	winrt_put(copy);
	OK(OUT(f, 8, &size));
	winrt_put(input);
	winrt_put(names);
	winrt_put(factory);

	void *eas, *hardware, *token1, *token2, *id1, *id2;
	ACTIVATE("Windows.Security.ExchangeActiveSyncProvisioning.EasClientDeviceInformation", eas);
	GUID guid;
	OK(OUT(eas, 6, &guid)); EXPECT(guid.Data1);
	OK(OUT(eas, 7, &text)); EXPECT(string_is(text, L"Windows"));
	WindowsDeleteString(text);
	winrt_put(eas);
	FACTORY("Windows.System.Profile.HardwareIdentification", Windows_System_Profile_IHardwareIdentificationStatics, hardware);
	OK(CALL(hardware, 6, (void *, void *, void **), NULL, &token1));
	OK(CALL(hardware, 6, (void *, void *, void **), NULL, &token2));
	OK(OUT(token1, 6, &id1));
	OK(OUT(token2, 6, &id2));
	OK(CALL(f, 6, (void *, void *, void *, boolean *), id1, id2, &match)); EXPECT(match);
	winrt_put(id1);
	winrt_put(id2);
	winrt_put(token1);
	winrt_put(token2);
	winrt_put(hardware);
	winrt_put(f);
	return 0;
}

static int background(void)
{
	void *f, *op, *typed, *map, *builder, *trigger, *marker;
	INT32 n = -1;
	FACTORY("Windows.ApplicationModel.Background.BackgroundExecutionManager", Windows_ApplicationModel_Background_IBackgroundExecutionManagerStatics, f);
	OK(OUT(f, 6, &op));
	OK(query(op, &access_async, &typed));
	OK(wait_until_finished(typed));
	OK(OUT(typed, 8, &n)); EXPECT(n == 3);
	winrt_put(typed);
	winrt_put(op);
	winrt_put(f);
	FACTORY("Windows.ApplicationModel.Background.BackgroundTaskRegistration", Windows_ApplicationModel_Background_IBackgroundTaskRegistrationStatics, f);
	OK(OUT(f, 6, &map));
	OK(query(map, &background_map, &typed));
	OK(OUT(typed, 7, &n)); EXPECT(!n);
	winrt_put(typed);
	winrt_put(map);
	winrt_put(f);
	ACTIVATE("Windows.ApplicationModel.Background.BackgroundTaskBuilder", builder);
	HSTRING name, actual;
	OK(WindowsCreateString(L"task", 4, &name));
	OK(CALL(builder, 10, (void *, HSTRING), name));
	OK(OUT(builder, 11, &actual)); EXPECT(string_is(actual, L"task"));
	WindowsDeleteString(name);
	WindowsDeleteString(actual);
	FACTORY("Windows.ApplicationModel.Background.TimeTrigger", Windows_ApplicationModel_Background_ITimeTriggerFactory, f);
	OK(CALL(f, 6, (void *, UINT32, boolean, void **), 30, TRUE, &trigger));
	OK(OUT(trigger, 6, &n)); EXPECT(n == 30);
	boolean once = FALSE;
	OK(OUT(trigger, 7, &once)); EXPECT(once);
	OK(query(trigger, &IID_Windows_ApplicationModel_Background_IBackgroundTrigger, &marker));
	OK(CALL(builder, 8, (void *, void *), marker));
	void *registration;
	EXPECT(OUT(builder, 12, &registration) == E_ACCESSDENIED && !registration);
	winrt_put(marker);
	winrt_put(trigger);
	winrt_put(builder);
	winrt_put(f);
	return 0;
}

static int ui(void)
{
	void *f, *o, *list;
	UINT32 n;
	FACTORY("Windows.UI.Notifications.TileUpdateManager", Windows_UI_Notifications_ITileUpdateManagerStatics, f);
	OK(OUT(f, 6, &o));
	OK(CALL(o, 6, (void *, void *), NULL));
	OK(CALL(o, 7, (void *)));
	OK(OUT(o, 12, &list));
	OK(OUT(list, 7, &n)); EXPECT(n == 0);
	winrt_put(list);
	winrt_put(o);
	winrt_put(f);
	FACTORY("Windows.UI.Notifications.ToastNotificationManager", Windows_UI_Notifications_IToastNotificationManagerStatics, f);
	OK(OUT(f, 6, &o));
	OK(CALL(o, 6, (void *, void *), NULL));
	OK(OUT(o, 11, &list));
	OK(OUT(list, 7, &n)); EXPECT(n == 0);
	winrt_put(list);
	winrt_put(o);
	winrt_put(f);
	FACTORY("Windows.UI.ApplicationSettings.SettingsPane", Windows_UI_ApplicationSettings_ISettingsPaneStatics, f);
	OK(OUT(f, 6, &o));
	const void *event_obj = completion_vt;
	INT64 token = 0;
	OK(CALL(o, 6, (void *, void *, INT64 *), &event_obj, &token)); EXPECT(token != 0);
	OK(CALL(o, 7, (void *, INT64), token));
	winrt_put(o);
	winrt_put(f);
	FACTORY("Windows.UI.ViewManagement.InputPane", Windows_UI_ViewManagement_IInputPaneStatics, f);
	OK(OUT(f, 6, &o));
	FLOAT rect[4];
	OK(OUT(o, 10, rect)); EXPECT(!rect[0] && !rect[1] && !rect[2] && !rect[3]);
	winrt_put(o);
	winrt_put(f);
	FACTORY("Windows.UI.ViewManagement.ApplicationView", Windows_UI_ViewManagement_IApplicationViewStatics, f);
	OK(OUT(f, 6, &n)); EXPECT(n == 0);
	winrt_put(f);
	ACTIVATE("Windows.ApplicationModel.Resources.ResourceLoader", o);
	HSTRING text;
	OK(CALL(o, 6, (void *, HSTRING, HSTRING *), NULL, &text)); EXPECT(string_is(text, L""));
	WindowsDeleteString(text);
	winrt_put(o);
	FACTORY("Windows.Media.Devices.MediaDevice", Windows_Media_Devices_IMediaDeviceStatics, f);
	OK(CALL(f, 10, (void *, INT32, HSTRING *), 0, &text)); EXPECT(text);
	WindowsDeleteString(text);
	winrt_put(f);
	FACTORY("Windows.System.Launcher", Windows_System_ILauncherStatics, f);
	void *result;
	OK(CALL(f, 8, (void *, void *, void **), NULL, &o));
	OK(query(o, &bool_async, &result));
	OK(wait_until_finished(result));
	boolean launched = TRUE;
	OK(OUT(result, 8, &launched)); EXPECT(!launched);
	winrt_put(result);
	winrt_put(o);
	winrt_put(f);
	return 0;
}

int raven_entry(void)
{
	OK(RoInitialize(RO_INIT_MULTITHREADED));
	int (*const cases[])(void) = {store, desktop, thread_pool, crypto, background, ui};
	for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
		int line = cases[i]();
		if (line) return line;
	}
	RoUninitialize();
	return 0;
}
