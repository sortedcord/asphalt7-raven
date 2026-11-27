#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#define INITGUID
#include <windows.h>
#include <msxml6.h>
#include <wininet.h>
#include <shlwapi.h>
#include <string.h>

#define CHECK(test) do { if (!(test)) return __LINE__; } while (0)
#define CALLBACK_CHECK(test) do { if (!(test)) { c->failure = __LINE__; return E_FAIL; } } while (0)

static const WCHAR origin[] = L"http://127.0.0.1:39047/";
static const WCHAR echo[] = L"http://127.0.0.1:39047/echo";
static const WCHAR payload[] = L"upload payload";
static const char expected[] = "loopback body\n";
static DWORD main_thread;

enum scenario { GET, REDIRECT, POST, DNS_ERROR, CLOSED_PORT, ABORT };

typedef struct {
    IXMLHTTPRequest2Callback iface;
    HANDLE done;
    LONG refs;
    enum scenario scenario;
    unsigned step, failure;
    DWORD tid;
    HRESULT error;
    BOOL success;
    char result[32];
    ULONG length;
    ISequentialStream *stream;
} callback;

static ULONG WINAPI addref(IXMLHTTPRequest2Callback *iface)
{
    return InterlockedIncrement(&((callback *)iface)->refs);
}

static ULONG WINAPI release(IXMLHTTPRequest2Callback *iface)
{
    return InterlockedDecrement(&((callback *)iface)->refs);
}

static HRESULT WINAPI query(IXMLHTTPRequest2Callback *iface, REFIID iid, void **out)
{
    *out = NULL;
    if (!IsEqualIID(iid, &IID_IUnknown) && !IsEqualIID(iid, &IID_IXMLHTTPRequest2Callback)) return E_NOINTERFACE;
    *out = iface;
    addref(iface);
    return S_OK;
}

static BOOL worker(callback *c)
{
    if (!c->tid) c->tid = GetCurrentThreadId();
    return c->tid != main_thread && c->tid == GetCurrentThreadId();
}

static HRESULT WINAPI redirect(IXMLHTTPRequest2Callback *iface, IXMLHTTPRequest2 *xhr, const WCHAR *url)
{
    callback *c = (callback *)iface;
    (void)xhr;
    CALLBACK_CHECK(worker(c) && c->scenario == REDIRECT && c->step == 0);
    CALLBACK_CHECK(!lstrcmpW(url, L"http://127.0.0.1:39047/value?test=1"));
    c->step = 1;
    return S_OK;
}

static HRESULT WINAPI headers(IXMLHTTPRequest2Callback *iface, IXMLHTTPRequest2 *xhr, DWORD status, const WCHAR *reason)
{
    callback *c = (callback *)iface;
    WCHAR *value;
    CALLBACK_CHECK(worker(c) && c->step == (c->scenario == REDIRECT ? 1 : 0));
    CALLBACK_CHECK(status == 200 && !lstrcmpW(reason, L"OK"));
    CALLBACK_CHECK(SUCCEEDED(IXMLHTTPRequest2_GetResponseHeader(xhr, L"x-fixture", &value)));
    BOOL matches = !lstrcmpW(value, L"xhr2");
    CoTaskMemFree(value);
    CALLBACK_CHECK(matches);
    CALLBACK_CHECK(SUCCEEDED(IXMLHTTPRequest2_GetAllResponseHeaders(xhr, &value)));
    matches = StrStrIW(value, L"Content-Type: text/plain") != NULL;
    CoTaskMemFree(value);
    CALLBACK_CHECK(matches);
    c->step = 2;
    if (c->scenario == ABORT) return IXMLHTTPRequest2_Abort(xhr);
    return S_OK;
}

static HRESULT WINAPI data(IXMLHTTPRequest2Callback *iface, IXMLHTTPRequest2 *xhr, ISequentialStream *stream)
{
    callback *c = (callback *)iface;
    (void)xhr;
    ULONG got = 0;
    CALLBACK_CHECK(worker(c) && (c->step == 2 || c->step == 3) && stream);
    if (c->scenario == POST) CALLBACK_CHECK(stream == c->stream);
    else
    {
        CALLBACK_CHECK(SUCCEEDED(ISequentialStream_Read(stream, c->result + c->length, sizeof(c->result) - c->length, &got)) && got > 0);
        c->length += got;
    }
    c->step = 3;
    return S_OK;
}

static HRESULT WINAPI response(IXMLHTTPRequest2Callback *iface, IXMLHTTPRequest2 *xhr, ISequentialStream *stream)
{
    callback *c = (callback *)iface;
    (void)xhr;
    if (!worker(c) || c->step != 3 || !stream || (c->scenario == POST && stream != c->stream)) c->failure = __LINE__;
    c->success = TRUE;
    SetEvent(c->done);
    return S_OK;
}

static HRESULT WINAPI error(IXMLHTTPRequest2Callback *iface, IXMLHTTPRequest2 *xhr, HRESULT hr)
{
    callback *c = (callback *)iface;
    (void)xhr;
    if (!worker(c)) c->failure = __LINE__;
    c->error = hr;
    SetEvent(c->done);
    return S_OK;
}

static const IXMLHTTPRequest2CallbackVtbl callbacks = {query, addref, release, redirect, headers, data, response, error};

static int run(IXMLHTTPRequest2 *xhr, enum scenario scenario, const WCHAR *url)
{
    callback c = {.iface = {&callbacks}, .scenario = scenario, .refs = 1};
    IStream *upload = NULL, *output = NULL;
    c.done = CreateEventW(NULL, TRUE, FALSE, NULL);
    CHECK(c.done);
    CHECK(SUCCEEDED(IXMLHTTPRequest2_Open(xhr, scenario == POST ? L"POST" : L"GET", url, &c.iface, NULL, NULL, NULL, NULL)));
    CHECK(SUCCEEDED(IXMLHTTPRequest2_SetProperty(xhr, XHR_PROP_TIMEOUT, 2000)));
    CHECK(SUCCEEDED(IXMLHTTPRequest2_SetRequestHeader(xhr, L"X-Client", L"raven")));
    if (scenario == POST)
    {
        XHR_COOKIE cookie = {.pwszUrl = (WCHAR *)origin, .pwszName = L"fixture", .pwszValue = L"yes", .dwFlags = 2};
        XHR_COOKIE *found;
        DWORD state;
        ULONG count;
        LARGE_INTEGER zero = {0};
        CHECK(SUCCEEDED(IXMLHTTPRequest2_SetCookie(xhr, &cookie, &state)) && state == 1);
        cookie.pwszName = L"second"; cookie.pwszValue = L"cookie";
        CHECK(SUCCEEDED(IXMLHTTPRequest2_SetCookie(xhr, &cookie, &state)) && state == 1);
        CHECK(SUCCEEDED(IXMLHTTPRequest2_GetCookie(xhr, url, L"fixture", 0, &count, &found)) && count == 1);
        CHECK(!lstrcmpW(found[0].pwszValue, L"yes"));
        CoTaskMemFree(found[0].pwszName); CoTaskMemFree(found[0].pwszValue);
        CoTaskMemFree(found[0].pwszUrl); CoTaskMemFree(found[0].pwszP3PPolicy); CoTaskMemFree(found);
        CHECK(SUCCEEDED(CreateStreamOnHGlobal(NULL, TRUE, &upload)));
        CHECK(SUCCEEDED(CreateStreamOnHGlobal(NULL, TRUE, &output)));
        CHECK(SUCCEEDED(IStream_Write(upload, payload, sizeof(payload), NULL)));
        CHECK(SUCCEEDED(IStream_Seek(upload, zero, STREAM_SEEK_SET, NULL)));
        c.stream = (ISequentialStream *)output;
        CHECK(SUCCEEDED(IXMLHTTPRequest2_SetCustomResponseStream(xhr, c.stream)));
    }
    CHECK(SUCCEEDED(IXMLHTTPRequest2_Send(xhr, (ISequentialStream *)upload, upload ? sizeof(payload) : 0)));
    if (upload) IStream_Release(upload);
    CHECK(WaitForSingleObject(c.done, 8000) == WAIT_OBJECT_0);
    for (unsigned i = 0; i < 200 && InterlockedCompareExchange(&c.refs, 0, 0) != 1; ++i) Sleep(5);
    CHECK(c.refs == 1);
    CloseHandle(c.done);
    if (c.failure) return c.failure;
    switch (scenario)
    {
    case DNS_ERROR:
        CHECK(!c.step && !c.success && c.error == HRESULT_FROM_WIN32(ERROR_INTERNET_NAME_NOT_RESOLVED));
        break;
    case CLOSED_PORT:
        CHECK(!c.step && !c.success && c.error == HRESULT_FROM_WIN32(ERROR_INTERNET_CANNOT_CONNECT));
        break;
    case ABORT:
        CHECK(c.step == 2 && !c.success && c.error == E_ABORT);
        break;
    case POST:
    {
        LARGE_INTEGER zero = {0};
        char bytes[sizeof(payload)];
        ULONG got;
        CHECK(c.success && !c.error);
        CHECK(SUCCEEDED(IStream_Seek(output, zero, STREAM_SEEK_SET, NULL)));
        CHECK(SUCCEEDED(IStream_Read(output, bytes, sizeof(bytes), &got)) && got == sizeof(bytes));
        CHECK(!memcmp(bytes, payload, sizeof(bytes)));
        IStream_Release(output);
        break;
    }
    default:
        CHECK(c.success && !c.error && c.length == sizeof(expected) - 1 && !memcmp(c.result, expected, c.length));
        break;
    }
    return 0;
}

int raven_entry(void)
{
    WCHAR closed[256], *arg = GetCommandLineW();
    MULTI_QI result = {&IID_IXMLHTTPRequest2, NULL, E_FAIL};
    IXMLHTTPRequest2 *xhr, *regular;
    IXMLHTTPRequest *legacy;
    IUnknown *identity1, *identity2;
    int status;
    main_thread = GetCurrentThreadId();
    arg = StrStrIW(arg, L"http://127.0.0.1:");
    CHECK(arg);
    unsigned n = 0;
    while (arg[n] && arg[n] != ' ' && arg[n] != '"' && n < ARRAYSIZE(closed) - 1) { closed[n] = arg[n]; ++n; }
    closed[n] = 0;
    CHECK(SUCCEEDED(CoInitializeEx(NULL, COINIT_MULTITHREADED)));
    CHECK(SUCCEEDED(CoCreateInstanceFromApp(&CLSID_FreeThreadedXMLHTTP60, NULL, CLSCTX_INPROC_SERVER, NULL, 1, &result)));
    CHECK(result.hr == S_OK && result.pItf);
    xhr = (IXMLHTTPRequest2 *)result.pItf;
    CHECK(SUCCEEDED(CoCreateInstance(&CLSID_XMLHTTP60, NULL, CLSCTX_INPROC_SERVER, &IID_IXMLHTTPRequest, (void **)&legacy)));
    CHECK(SUCCEEDED(IXMLHTTPRequest_QueryInterface(legacy, &IID_IXMLHTTPRequest2, (void **)&regular)));
    CHECK(SUCCEEDED(IXMLHTTPRequest_QueryInterface(legacy, &IID_IUnknown, (void **)&identity1)));
    CHECK(SUCCEEDED(IXMLHTTPRequest2_QueryInterface(regular, &IID_IUnknown, (void **)&identity2)) && identity1 == identity2);
    IUnknown_Release(identity1); IUnknown_Release(identity2); IXMLHTTPRequest_Release(legacy);
    status = run(regular, GET, L"http://127.0.0.1:39047/value?test=1");
    IXMLHTTPRequest2_Release(regular);
    if (status) return status;
    if ((status = run(xhr, REDIRECT, L"http://127.0.0.1:39047/jump"))) return status;
    if ((status = run(xhr, POST, echo))) return status;
    if ((status = run(xhr, DNS_ERROR, L"http://raven-xmlhttp2-test.invalid/"))) return status;
    if ((status = run(xhr, CLOSED_PORT, closed))) return status;
    if ((status = run(xhr, ABORT, L"http://127.0.0.1:39047/value?test=1"))) return status;
    IXMLHTTPRequest2_Release(xhr);
    CoUninitialize();
    return 0;
}
