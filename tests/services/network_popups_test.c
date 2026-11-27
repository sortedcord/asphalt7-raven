/* SPDX-License-Identifier: MIT */
/* The local-only fixture uses the WinRT ABI, including the two distinct operation vtables. */
#define INITGUID
#define COBJMACROS
#include <winsock2.h>
#include <roapi.h>
#include "../../src/native/guest/raven-xaml/services_generated.h"

#define EXPECT(x) do { if (!(x)) return __LINE__; } while (0)
#define OK(x) EXPECT(SUCCEEDED(x))
#define VT(obj) (*(void ***)(obj))
#define CALL(obj, slot, types, ...) ((HRESULT (WINAPI *) types)VT(obj)[slot])(obj, ##__VA_ARGS__)
#undef OUT
#define OUT(obj, slot, value) CALL(obj, slot, (void *, void *), value)
#define SET(obj, slot, type, value) CALL(obj, slot, (void *, type), value)
#define STR(name, text) HSTRING name; OK(WindowsCreateString(L##text, lstrlenW(L##text), &name))
#define FACTORY(name, type, out) OK(factory(L##name, &IID_##type, &out))
#define ACTIVATE(name, out) OK(activate(L##name, &out))
static const IID activation = {0x35,0,0,{0xc0,0,0,0,0,0,0,0x46}};
static const IID async_info = {0x36,0,0,{0xc0,0,0,0,0,0,0,0x46}};
static const IID vector_iid = {0x105139a1,0xdcb8,0x5f65,{0x97,0xef,0xcb,0x1b,0xf0,0xb7,0x5f,0x9d}};
static const IID dialog_async_iid = {0xb8770535,0x6a4b,0x52b1,{0xb5,0x78,0xf3,0xcd,0xc5,0x00,0x7a,0x1f}};
static HRESULT factory(const WCHAR *name, const IID *iid, void **out)
{
	HSTRING_HEADER header;
	HSTRING h;
	HRESULT hr = WindowsCreateStringReference(name, lstrlenW(name), &header, &h);
	return FAILED(hr) ? hr : RoGetActivationFactory(h, iid, out);
}
static HRESULT activate(const WCHAR *name, void **out)
{
	void *f;
	HRESULT hr = factory(name, &activation, &f);
	if (FAILED(hr)) return hr;
	hr = OUT(f, 6, out);
	winrt_put(f);
	return hr;
}
static HRESULT query(void *obj, const IID *iid, void **out) { return IUnknown_QueryInterface((IUnknown *)obj, iid, out); }
static BOOL equal(HSTRING s, const WCHAR *text) { return !lstrcmpW(WindowsGetStringRawBuffer(s, NULL), text); }
static void diagnostic(UINT32 value)
{
	char line[] = "fixture error: 0x00000000\r\n";
	for (int i = 0; i < 8; ++i) line[17+i] = "0123456789abcdef"[(value >> (28-4*i)) & 15];
	DWORD len;
	WriteFile(GetStdHandle(STD_ERROR_HANDLE), line, sizeof(line)-1, &len, NULL);
}
struct delegate {
	const void *table;
	HANDLE done;
	void *value;
	HRESULT hr;
	AsyncStatus status;
	DWORD thread;
	LONG refs;
};
static HRESULT WINAPI dq(void *self, REFIID iid, void **out) { *out = self; return S_OK; }
static ULONG WINAPI dr(void *self) { return 2; }
static HRESULT WINAPI completed(struct delegate *d, void *operation, AsyncStatus status)
{
	d->status = status;
	SetEvent(d->done);
	return S_OK;
}
static ULONG WINAPI completion_add(struct delegate *d) { return InterlockedIncrement(&d->refs); }
static ULONG WINAPI completion_release(struct delegate *d)
{
	ULONG refs = InterlockedDecrement(&d->refs);
	if (!refs) { if (d->done) CloseHandle(d->done); WINRT_FREE(d); }
	return refs;
}
static HRESULT WINAPI completion_query(struct delegate *d, REFIID iid, void **out)
{ *out = d; completion_add(d); return S_OK; }
static const void *const completion_table[] = {completion_query, completion_add, completion_release, completed};
static HRESULT finish(void *op, unsigned completed_slot, void *result)
{
	struct delegate *d = WINRT_ALLOC(sizeof(*d));
	if (!d) { winrt_put(op); return E_OUTOFMEMORY; }
	d->table = completion_table;
	d->refs = 1;
	d->done = CreateEventW(NULL, TRUE, FALSE, NULL);
	HRESULT hr = d->done ? SET(op, completed_slot, void *, d) : E_FAIL;
	if (SUCCEEDED(hr) && WaitForSingleObject(d->done, 5000) != WAIT_OBJECT_0) hr = HRESULT_FROM_WIN32(WAIT_TIMEOUT);
	if (SUCCEEDED(hr)) hr = result ? OUT(op, completed_slot + 2, result) : CALL(op, completed_slot + 2, (void *));
	if (FAILED(hr)) diagnostic(hr);
	winrt_put(op);
	completion_release(d);
	return hr;
}
static HRESULT close_object(void *obj)
{
	void *close;
	HRESULT hr = query(obj, &IID___x_ABI_CWindows_CFoundation_CIClosable, &close);
	if (SUCCEEDED(hr)) { hr = CALL(close, 6, (void *)); winrt_put(close); }
	return hr;
}
static HRESULT make_host(HSTRING name, void **out)
{
	void *f;
	HRESULT hr = factory(L"Windows.Networking.HostName", &IID_Windows_Networking_IHostNameFactory, &f);
	if (SUCCEEDED(hr)) { hr = CALL(f, 6, (void *, HSTRING, void **), name, out); winrt_put(f); }
	return hr;
}
static int hosts(void)
{
	STR(loop, "127.0.0.1"); STR(loop6, "[0:0:0:0:0:0:0:1]"); STR(local, "LOCALHOST"); STR(lower, "localhost");
	void *a, *b, *c, *d, *f, *ip;
	INT32 type;
	HSTRING name;
	boolean same;
	OK(make_host(loop, &a)); OK(OUT(a, 10, &type)); EXPECT(type == 1);
	OK(OUT(a, 6, &ip)); EXPECT(!ip);
	OK(make_host(loop6, &b)); OK(OUT(b, 10, &type)); EXPECT(type == 2);
	OK(OUT(b, 9, &name)); EXPECT(equal(name, L"::1")); WindowsDeleteString(name);
	OK(make_host(local, &c)); OK(OUT(c, 10, &type)); EXPECT(type == 0);
	OK(OUT(c, 7, &name)); EXPECT(equal(name, L"LOCALHOST")); WindowsDeleteString(name);
	OK(make_host(lower, &d)); OK(CALL(c, 11, (void *, void *, boolean *), d, &same)); EXPECT(same);
	FACTORY("Windows.Networking.HostName", Windows_Networking_IHostNameStatics, f);
	OK(CALL(f, 6, (void *, HSTRING, HSTRING, INT32 *), local, lower, &type)); EXPECT(type == 0);
	winrt_put(f); winrt_put(a); winrt_put(b); winrt_put(c); winrt_put(d);
	FACTORY("Windows.Networking.Sockets.SocketError", Windows_Networking_Sockets_ISocketErrorStatics, f);
	OK(CALL(f, 6, (void *, HRESULT, INT32 *), HRESULT_FROM_WIN32(WSAECONNREFUSED), &type)); EXPECT(type == 12);
	OK(CALL(f, 6, (void *, HRESULT, INT32 *), E_FAIL, &type)); EXPECT(!type);
	winrt_put(f);
	WindowsDeleteString(loop); WindowsDeleteString(loop6); WindowsDeleteString(local); WindowsDeleteString(lower);
	return 0;
}
static HRESULT WINAPI accepted(struct delegate *d, void *sender, void *args)
{
	d->thread = GetCurrentThreadId();
	d->hr = OUT(args, 6, &d->value);
	SetEvent(d->done);
	return S_OK;
}
static const void *const accept_table[] = {dq, dr, dr, accepted};
static HRESULT new_reader(void *input, void **out)
{
	void *f;
	HRESULT hr = factory(L"Windows.Storage.Streams.DataReader", &IID_Windows_Storage_Streams_IDataReaderFactory, &f);
	if (SUCCEEDED(hr)) { hr = CALL(f, 6, (void *, void *, void **), input, out); winrt_put(f); }
	return hr;
}
static HRESULT new_writer(void *output, void **out)
{
	void *f;
	HRESULT hr = factory(L"Windows.Storage.Streams.DataWriter", &IID_Windows_Storage_Streams_IDataWriterFactory, &f);
	if (SUCCEEDED(hr)) { hr = CALL(f, 6, (void *, void *, void **), output, out); winrt_put(f); }
	return hr;
}
static int tcp(void)
{
	STR(loop, "127.0.0.1"); STR(zero, "0"); STR(text, "caf\u00e9");
	HSTRING port, actual;
	void *listener, *client, *host, *info, *control, *op, *pair, *f, *in, *out, *reader, *writer;
	OK(make_host(loop, &host));
	ACTIVATE("Windows.Networking.Sockets.StreamSocketListener", listener);
	static struct delegate received = {.table = accept_table, .hr = E_FAIL};
	received.done = CreateEventW(NULL, TRUE, FALSE, NULL);
	EXPECT(received.done);
	INT64 token;
	OK(CALL(listener, 10, (void *, void *, INT64 *), &received, &token));
	OK(CALL(listener, 8, (void *, HSTRING, void **), zero, &op)); OK(finish(op, 6, NULL));
	OK(OUT(listener, 7, &info)); OK(OUT(info, 6, &port)); EXPECT(!equal(port, L"0") && !equal(port, L"")); winrt_put(info);
	FACTORY("Windows.Networking.EndpointPair", Windows_Networking_IEndpointPairFactory, f);
	OK(CALL(f, 6, (void *, void *, HSTRING, void *, HSTRING, void **), host, zero, host, port, &pair)); winrt_put(f);
	ACTIVATE("Windows.Networking.Sockets.StreamSocket", client);
	OK(OUT(client, 6, &control));
	OK(SET(control, 7, boolean, FALSE)); OK(SET(control, 9, boolean, TRUE));
	boolean option = FALSE;
	OK(OUT(control, 8, &option)); EXPECT(option); winrt_put(control);
	OK(CALL(client, 10, (void *, void *, void **), pair, &op)); OK(finish(op, 6, NULL)); winrt_put(pair);
	EXPECT(WaitForSingleObject(received.done, 5000) == WAIT_OBJECT_0 && SUCCEEDED(received.hr));
	EXPECT(received.thread != GetCurrentThreadId());
	void *server = received.value;
	/* Also exercise the HostName/service overload and a separate accepted socket. */
	ResetEvent(received.done);
	void *direct;
	ACTIVATE("Windows.Networking.Sockets.StreamSocket", direct);
	OK(CALL(direct, 11, (void *, void *, HSTRING, void **), host, port, &op)); OK(finish(op, 6, NULL));
	EXPECT(WaitForSingleObject(received.done, 5000) == WAIT_OBJECT_0 && SUCCEEDED(received.hr));
	OK(close_object(received.value)); winrt_put(received.value);
	OK(close_object(direct)); winrt_put(direct);
	OK(SET(listener, 11, INT64, token)); OK(close_object(listener)); winrt_put(listener); CloseHandle(received.done);
	OK(OUT(client, 7, &info)); OK(OUT(info, 11, &actual)); EXPECT(equal(actual, WindowsGetStringRawBuffer(port, NULL)));
	WindowsDeleteString(actual); winrt_put(info);
	OK(OUT(client, 9, &out)); OK(new_writer(out, &writer)); winrt_put(out);
	OK(OUT(server, 8, &in)); OK(new_reader(in, &reader)); winrt_put(in);
	OK(SET(writer, 10, INT32, 1)); OK(SET(reader, 10, INT32, 1));
	OK(SET(writer, 11, BYTE, 0x7f)); OK(SET(writer, 18, INT32, -1234));
	UINT32 n;
	OK(CALL(writer, 27, (void *, HSTRING, UINT32 *), text, &n)); EXPECT(n == 5);
	OK(OUT(writer, 29, &op)); OK(finish(op, 6, &n)); EXPECT(n == 10);
	OK(OUT(writer, 30, &op)); boolean flushed = FALSE; OK(finish(op, 6, &flushed)); EXPECT(flushed);
	OK(CALL(reader, 29, (void *, UINT32, void **), 10, &op)); OK(finish(op, 6, &n)); EXPECT(n == 10);
	OK(OUT(reader, 6, &n)); EXPECT(n == 10);
	BYTE mark; INT32 number;
	OK(OUT(reader, 13, &mark)); EXPECT(mark == 0x7f);
	OK(OUT(reader, 19, &number)); EXPECT(number == -1234);
	OK(CALL(reader, 26, (void *, UINT32, HSTRING *), 5, &actual)); EXPECT(equal(actual, L"caf\u00e9")); WindowsDeleteString(actual);
	EXPECT(OUT(reader, 13, &mark) == E_BOUNDS);
	OK(OUT(writer, 32, &out)); OK(close_object(writer)); winrt_put(writer); winrt_put(out);
	OK(close_object(reader)); winrt_put(reader);
	/* Echo the same byte back through the opposite WinRT streams using a partial read. */
	OK(OUT(server, 9, &out)); OK(new_writer(out, &writer)); winrt_put(out);
	OK(OUT(client, 8, &in)); OK(new_reader(in, &reader)); winrt_put(in);
	OK(SET(reader, 12, INT32, 1));
	OK(SET(writer, 11, BYTE, 0x7f)); OK(OUT(writer, 29, &op)); OK(finish(op, 6, &n)); EXPECT(n == 1);
	OK(CALL(reader, 29, (void *, UINT32, void **), 128, &op)); OK(finish(op, 6, &n)); EXPECT(n == 1);
	OK(OUT(reader, 13, &mark)); EXPECT(mark == 0x7f);
	OK(CALL(reader, 29, (void *, UINT32, void **), 1, &op));
	OK(close_object(client));
	EXPECT(finish(op, 6, &n) == HRESULT_FROM_WIN32(ERROR_INVALID_HANDLE));
	winrt_put(writer); winrt_put(reader);
	OK(close_object(server)); winrt_put(client); winrt_put(server);
	winrt_put(host); WindowsDeleteString(loop); WindowsDeleteString(zero); WindowsDeleteString(port); WindowsDeleteString(text);
	return 0;
}

static HRESULT WINAPI message(struct delegate *d, void *sender, void *args)
{
	d->thread = GetCurrentThreadId();
	IUnknown_AddRef((IUnknown *)args); d->value = args;
	SetEvent(d->done);
	return S_OK;
}
static const void *const message_table[] = {dq, dr, dr, message};
static int udp(void)
{
	STR(loop, "127.0.0.1"); STR(zero, "0");
	HSTRING port, remote_port;
	void *host, *rx, *tx, *info, *op, *data, *out, *in, *writer, *reader, *address;
	OK(make_host(loop, &host));
	ACTIVATE("Windows.Networking.Sockets.DatagramSocket", rx);
	ACTIVATE("Windows.Networking.Sockets.DatagramSocket", tx);
	static struct delegate received = {.table = message_table, .hr = E_FAIL};
	received.done = CreateEventW(NULL, TRUE, FALSE, NULL);
	EXPECT(received.done);
	INT64 token;
	OK(CALL(rx, 16, (void *, void *, INT64 *), &received, &token));
	OK(CALL(rx, 11, (void *, HSTRING, void **), zero, &op)); OK(finish(op, 6, NULL));
	OK(OUT(rx, 7, &info)); OK(OUT(info, 7, &port)); winrt_put(info);
	OK(CALL(tx, 14, (void *, void *, HSTRING, void **), host, port, &op)); OK(finish(op, 6, &out));
	OK(new_writer(out, &writer)); winrt_put(out);
	BYTE bytes[] = {0, 0x7f, 0xff};
	OK(CALL(writer, 12, (void *, UINT32, BYTE *), sizeof(bytes), bytes));
	UINT32 n;
	OK(OUT(writer, 29, &op)); OK(finish(op, 6, &n)); EXPECT(n == sizeof(bytes));
	EXPECT(WaitForSingleObject(received.done, 5000) == WAIT_OBJECT_0);
	EXPECT(received.thread != GetCurrentThreadId());
	data = received.value;
	OK(OUT(data, 6, &address)); EXPECT(address); winrt_put(address);
	OK(OUT(data, 7, &remote_port)); EXPECT(!equal(remote_port, L"0") && !equal(remote_port, L"")); WindowsDeleteString(remote_port);
	OK(OUT(data, 9, &reader)); OK(OUT(reader, 6, &n)); EXPECT(n == 3);
	BYTE got[3];
	OK(CALL(reader, 14, (void *, UINT32, BYTE *), sizeof(got), got));
	EXPECT(got[0] == 0 && got[1] == 0x7f && got[2] == 0xff); winrt_put(reader);
	OK(OUT(data, 10, &in)); OK(new_reader(in, &reader)); winrt_put(in);
	OK(CALL(reader, 29, (void *, UINT32, void **), 5, &op)); OK(finish(op, 6, &n)); EXPECT(n == 3);
	winrt_put(reader); winrt_put(data); winrt_put(writer);
	/* Connect the already-bound UDP socket, then send through its ordinary OutputStream. */
	ResetEvent(received.done);
	OK(CALL(tx, 9, (void *, void *, HSTRING, void **), host, port, &op)); OK(finish(op, 6, NULL));
	OK(OUT(tx, 8, &out)); OK(new_writer(out, &writer)); winrt_put(out);
	OK(SET(writer, 11, BYTE, 42)); OK(OUT(writer, 29, &op)); OK(finish(op, 6, &n)); EXPECT(n == 1);
	EXPECT(WaitForSingleObject(received.done, 5000) == WAIT_OBJECT_0);
	data = received.value;
	OK(OUT(data, 9, &reader)); OK(OUT(reader, 13, &got[0])); EXPECT(got[0] == 42);
	winrt_put(reader); winrt_put(data); winrt_put(writer);
	OK(SET(rx, 17, INT64, token)); OK(close_object(rx)); OK(close_object(tx));
	winrt_put(rx); winrt_put(tx); winrt_put(host); CloseHandle(received.done);
	WindowsDeleteString(loop); WindowsDeleteString(zero); WindowsDeleteString(port);
	return 0;
}

static int buffer_codec(void)
{
	STR(test, "A\u00e9");
	void *writer, *reader, *fct, *buffer;
	ACTIVATE("Windows.Storage.Streams.DataWriter", writer);
	OK(SET(writer, 8, INT32, 2));
	UINT32 n;
	OK(CALL(writer, 28, (void *, HSTRING, UINT32 *), test, &n)); EXPECT(n == 2);
	OK(CALL(writer, 27, (void *, HSTRING, UINT32 *), test, &n)); EXPECT(n == 2);
	OK(SET(writer, 23, FLOAT, 0.75f));
	OK(OUT(writer, 31, &buffer)); OK(OUT(writer, 6, &n)); EXPECT(n == 0);
	FACTORY("Windows.Storage.Streams.DataReader", Windows_Storage_Streams_IDataReaderStatics, fct);
	OK(CALL(fct, 6, (void *, void *, void **), buffer, &reader));
	winrt_put(buffer); winrt_put(fct);
	OK(OUT(reader, 6, &n)); EXPECT(n == 8);
	OK(SET(reader, 8, INT32, 2));
	HSTRING value;
	OK(CALL(reader, 26, (void *, UINT32, HSTRING *), 2, &value)); EXPECT(equal(value, L"A\u00e9"));
	FLOAT f; OK(OUT(reader, 24, &f)); EXPECT(f == 0.75f);
	WindowsDeleteString(value); WindowsDeleteString(test); winrt_put(reader); winrt_put(writer);
	return 0;
}

static HRESULT WINAPI invoked(struct delegate *d, void *command)
{
	d->thread = GetCurrentThreadId();
	d->value = command;
	return S_OK;
}
static const void *const invoke_table[] = {dq, dr, dr, invoked};
static int dialog(void)
{
	STR(title, "WinRT popup fixture"); STR(body, "ShowAsync completion and command selection");
	STR(yes, "Continue"); STR(no, "Quit"); STR(other, "More");
	void *f, *d, *commands, *q, *first, *second, *third, *id, *op, *result;
	static struct delegate handler = {.table = invoke_table};
	FACTORY("Windows.UI.Popups.MessageDialog", Windows_UI_Popups_IMessageDialogFactory, f);
	OK(CALL(f, 7, (void *, HSTRING, HSTRING, void **), body, title, &d)); winrt_put(f);
	FACTORY("Windows.UI.Popups.UICommand", Windows_UI_Popups_IUICommandFactory, f);
	ACTIVATE("Windows.UI.Popups.UICommand", id);
	OK(CALL(f, 8, (void *, HSTRING, void *, void *, void **), yes, &handler, id, &first));
	OK(CALL(f, 6, (void *, HSTRING, void **), no, &second));
	OK(CALL(f, 7, (void *, HSTRING, void *, void **), other, &handler, &third)); winrt_put(f);
	OK(OUT(first, 10, &q)); EXPECT(q == id); winrt_put(q);
	OK(OUT(d, 8, &commands)); OK(query(commands, &vector_iid, &q)); winrt_put(q);
	OK(SET(commands, 13, void *, first)); OK(SET(commands, 13, void *, second)); OK(SET(commands, 13, void *, third));
	EXPECT(SET(commands, 13, void *, third) == E_BOUNDS);
	UINT32 size = 0;
	OK(OUT(commands, 7, &size)); EXPECT(size == 3);
	OK(SET(d, 10, UINT32, 2)); OK(SET(d, 12, UINT32, 1));
	OK(OUT(d, 9, &size)); EXPECT(size == 2); OK(OUT(d, 11, &size)); EXPECT(size == 1);
	OK(OUT(d, 15, &op)); OK(query(op, &dialog_async_iid, &q)); winrt_put(q);
	/* Raven's MessageBoxW reports the text and selects the first stock button. */
	OK(finish(op, 6, &result)); EXPECT(result == first && handler.value == first && handler.thread != GetCurrentThreadId());
	winrt_put(result); winrt_put(commands); winrt_put(first); winrt_put(second); winrt_put(third); winrt_put(d); winrt_put(id);
	WindowsDeleteString(yes); WindowsDeleteString(no); WindowsDeleteString(other); WindowsDeleteString(body); WindowsDeleteString(title);
	return 0;
}
int raven_entry(void)
{
	OK(RoInitialize(RO_INIT_MULTITHREADED));
	int rc = hosts();
	if (!rc) rc = buffer_codec();
	if (!rc) rc = tcp();
	if (!rc) rc = udp();
	if (!rc) rc = dialog();
	if (rc) diagnostic(rc);
	RoUninitialize();
	return rc;
}
