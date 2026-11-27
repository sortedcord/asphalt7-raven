/* SPDX-License-Identifier: MIT */
/* Drive the DLL through the SDK's ABI declarations, not its own service bindings. */
#define INITGUID
#define COBJMACROS
#define CONST_VTABLE
#include <windows.h>
#include <roapi.h>
#include <winstring.h>
#include <windows.storage.h>
#include <string.h>

#define EXPECT(x) do { if (!(x)) return __LINE__; } while (0)
#define OK(x) do { HRESULT result = (x); if (FAILED(result)) { diagnostic(result); return __LINE__; } } while (0)
#define INV(p, method, ...) (p)->lpVtbl->method(p, ##__VA_ARGS__)
#define QI(p, iid, out) ((IUnknown *)(p))->lpVtbl->QueryInterface((IUnknown *)(p), &(iid), (void **)(out))
#define DROP(p) ((IUnknown *)(p))->lpVtbl->Release((IUnknown *)(p))
#define STR(n, text) HSTRING n; HSTRING_HEADER n##_header; OK(WindowsCreateStringReference(L##text, ARRAYSIZE(L##text) - 1, &n##_header, &n))

typedef __x_ABI_CWindows_CFoundation_CIPropertyValueStatics Factory;
typedef __x_ABI_CWindows_CFoundation_CIPropertyValue Property;
typedef __x_ABI_CWindows_CFoundation_CPropertyType Type;
typedef __x_ABI_CWindows_CFoundation_CCollections_CIPropertySet Set;
typedef __FIMap_2_HSTRING_IInspectable Map;
typedef __x_ABI_CWindows_CStorage_CIApplicationDataStatics AppStatics;
typedef __x_ABI_CWindows_CStorage_CIApplicationData App;
typedef __x_ABI_CWindows_CStorage_CIApplicationDataContainer Container;
typedef __x_ABI_CWindows_CStorage_CApplicationDataLocality Locality;
typedef __FIMapView_2_HSTRING_Windows__CStorage__CApplicationDataContainer Children;
typedef __FIIterable_1___FIKeyValuePair_2_HSTRING_IInspectable Iterable;
typedef __FIIterator_1___FIKeyValuePair_2_HSTRING_IInspectable Iterator;
typedef __FIKeyValuePair_2_HSTRING_IInspectable Pair;

static const IID reference_int32_array = {0xa6d080a5,0xb087,0x5bc2,{0x9a,0x9f,0x5c,0xd6,0x87,0xb4,0xd1,0xf7}};
static void diagnostic(HRESULT value)
{
	char text[] = "settings HRESULT 0x00000000\r\n";
	for (unsigned i = 0; i != 8; ++i) text[19 + i] = "0123456789abcdef"[((UINT32)value >> (28 - i * 4)) & 15];
	DWORD written;
	WriteFile(GetStdHandle(STD_ERROR_HANDLE), text, sizeof(text) - 1, &written, NULL);
}

static HRESULT factory(const WCHAR *name, const IID *iid, void **out)
{
	HSTRING_HEADER header;
	HSTRING class;
	HRESULT hr = WindowsCreateStringReference(name, lstrlenW(name), &header, &class);
	return FAILED(hr) ? hr : RoGetActivationFactory(class, iid, out);
}
static HRESULT instantiate(const WCHAR *name, Set **out)
{
	IActivationFactory *f;
	HRESULT hr = factory(name, &IID_IActivationFactory, (void **)&f);
	if (SUCCEEDED(hr)) { hr = INV(f, ActivateInstance, (IInspectable **)out); DROP(f); }
	return hr;
}
static HRESULT values(Container *c, Map **out)
{
	Set *set;
	HRESULT hr = INV(c, get_Values, &set);
	if (SUCCEEDED(hr)) { hr = QI(set, IID___FIMap_2_HSTRING_IInspectable, out); DROP(set); }
	return hr;
}
static BOOL equal(HSTRING a, HSTRING b)
{
	INT32 order;
	return SUCCEEDED(WindowsCompareStringOrdinal(a, b, &order)) && !order;
}

/* A foreign box with no implementation dependency on raven-xaml (and no IReference). */
static HRESULT WINAPI foreign_query(Property *self, REFIID iid, void **out)
{
	*out = NULL;
	if (memcmp(iid, &IID_IUnknown, sizeof(*iid)) && memcmp(iid, &IID_IInspectable, sizeof(*iid)) &&
		memcmp(iid, &IID___x_ABI_CWindows_CFoundation_CIPropertyValue, sizeof(*iid))) return E_NOINTERFACE;
	*out = self;
	return S_OK;
}
static ULONG WINAPI foreign_ref(Property *self) { return 2; }
static HRESULT WINAPI foreign_type(Property *self, Type *out) { *out = PropertyType_Int32; return S_OK; }
static HRESULT WINAPI foreign_int(Property *self, INT32 *out) { *out = -91827; return S_OK; }
static const __x_ABI_CWindows_CFoundation_CIPropertyValueVtbl foreign_table = {
	.QueryInterface = foreign_query, .AddRef = foreign_ref, .Release = foreign_ref, .get_Type = foreign_type, .GetInt32 = foreign_int
};
static Property foreign = {&foreign_table};

#define EXAMPLES(X) \
	X(UInt8, BYTE, 245) X(Int16, INT16, -23857) X(UInt16, UINT16, 59012) X(Int32, INT32, -2100000087) \
	X(UInt32, UINT32, 4176251291u) X(Int64, INT64, -0x123456789abcdll) X(UInt64, UINT64, 0xffffefffffffffffllu) \
	X(Single, float, -2.75f) X(Double, double, 3.141592653589793) X(Char16, WCHAR, 0x4f60) X(Boolean, boolean, 1) \
	X(Guid, GUID, ((GUID){1, 2, 3, {4, 5, 6, 7, 8, 9, 10, 11}})) \
	X(DateTime, __x_ABI_CWindows_CFoundation_CDateTime, {134232727964870000ll}) \
	X(TimeSpan, __x_ABI_CWindows_CFoundation_CTimeSpan, {-345840L}) \
	X(Point, __x_ABI_CWindows_CFoundation_CPoint, ((const __x_ABI_CWindows_CFoundation_CPoint){2.25f, -17})) \
	X(Size, __x_ABI_CWindows_CFoundation_CSize, ((const __x_ABI_CWindows_CFoundation_CSize){55, 90.5f})) \
	X(Rect, __x_ABI_CWindows_CFoundation_CRect, ((const __x_ABI_CWindows_CFoundation_CRect){2, -3, 15.5f, 44}))
#define WSTR2(x) L##x
#define WSTR(x) WSTR2(#x)

static int round_trip(Factory *f, Map *map, BOOL write)
{
	IInspectable *obj;
	Property *pv;
	Type type;
	boolean replaced;
#define ROUND_TRIP(name, T, sample) do { \
	const T expected = sample; \
	HSTRING key, array_key; HSTRING_HEADER h, a; \
	OK(WindowsCreateStringReference(WSTR(name), ARRAYSIZE(WSTR(name)) - 1, &h, &key)); \
	OK(WindowsCreateStringReference(WSTR(name) L"Array", ARRAYSIZE(WSTR(name) L"Array") - 1, &a, &array_key)); \
	if (write) { \
		OK(INV(f, Create##name, expected, &obj)); \
		OK(INV(map, Insert, key, obj, &replaced)); EXPECT(!replaced); DROP(obj); \
		OK(INV(f, Create##name##Array, 1, (T *)&expected, &obj)); \
		OK(INV(map, Insert, array_key, obj, &replaced)); EXPECT(!replaced); DROP(obj); \
	} else { \
		T actual; T *array; UINT32 count; \
		OK(INV(map, Lookup, key, &obj)); OK(QI(obj, IID___x_ABI_CWindows_CFoundation_CIPropertyValue, &pv)); \
		OK(INV(pv, get_Type, &type)); EXPECT(type == PropertyType_##name); \
		OK(INV(pv, Get##name, &actual)); EXPECT(!memcmp(&expected, &actual, sizeof(T))); DROP(pv); DROP(obj); \
		OK(INV(map, Lookup, array_key, &obj)); OK(QI(obj, IID___x_ABI_CWindows_CFoundation_CIPropertyValue, &pv)); \
		OK(INV(pv, get_Type, &type)); EXPECT(type == PropertyType_##name##Array); \
		OK(INV(pv, Get##name##Array, &count, &array)); EXPECT(count == 1 && !memcmp(&expected, array, sizeof(T))); \
		CoTaskMemFree(array); DROP(pv); DROP(obj); \
	} \
} while (0);
	EXAMPLES(ROUND_TRIP)
#undef ROUND_TRIP
	STR(text, "one\0two\u6771"); STR(string_key, "String"); STR(strings_key, "StringArray"); STR(empty_key, "Empty");
	STR(objects_key, "Objects"); STR(foreign_key, "Foreign"); STR(empty_array_key, "EmptyArray");
	if (write) {
		OK(INV(f, CreateString, text, &obj)); OK(INV(map, Insert, string_key, obj, &replaced)); DROP(obj);
		HSTRING strings[] = {NULL, text};
		OK(INV(f, CreateStringArray, 2, strings, &obj)); OK(INV(map, Insert, strings_key, obj, &replaced)); DROP(obj);
		OK(INV(f, CreateEmpty, &obj)); OK(INV(map, Insert, empty_key, obj, &replaced)); DROP(obj);
		OK(INV(f, CreateInt32Array, 0, NULL, &obj)); OK(INV(map, Insert, empty_array_key, obj, &replaced)); DROP(obj);
		IInspectable *objects[] = {NULL, (IInspectable *)&foreign};
		OK(INV(f, CreateInspectableArray, 2, objects, &obj)); OK(INV(map, Insert, objects_key, obj, &replaced)); DROP(obj);
		OK(INV(f, CreateInspectable, (IInspectable *)&foreign, &obj)); EXPECT(obj == (IInspectable *)&foreign); DROP(obj);
		OK(INV(map, Insert, foreign_key, (IInspectable *)&foreign, &replaced));
	} else {
		HSTRING str, *strings; UINT32 count;
		OK(INV(map, Lookup, string_key, &obj)); OK(QI(obj, IID___x_ABI_CWindows_CFoundation_CIPropertyValue, &pv));
		OK(INV(pv, GetString, &str)); EXPECT(equal(str, text)); WindowsDeleteString(str); DROP(pv); DROP(obj);
		OK(INV(map, Lookup, strings_key, &obj)); OK(QI(obj, IID___x_ABI_CWindows_CFoundation_CIPropertyValue, &pv));
		OK(INV(pv, GetStringArray, &count, &strings)); EXPECT(count == 2 && !strings[0] && equal(strings[1], text));
		WindowsDeleteString(strings[1]); CoTaskMemFree(strings); DROP(pv); DROP(obj);
		OK(INV(map, Lookup, empty_key, &obj)); OK(QI(obj, IID___x_ABI_CWindows_CFoundation_CIPropertyValue, &pv));
		OK(INV(pv, get_Type, &type)); EXPECT(type == PropertyType_Empty); DROP(pv); DROP(obj);
		OK(INV(map, Lookup, foreign_key, &obj));
		__FIReference_1_INT32 *ref;
		OK(QI(obj, IID___FIReference_1_INT32, &ref));
		INT32 n;
		OK(INV(ref, get_Value, &n)); EXPECT(n == -91827); DROP(ref);
		OK(QI(obj, IID___x_ABI_CWindows_CFoundation_CIPropertyValue, &pv));
		INT64 wide;
		boolean numeric;
		OK(INV(pv, get_IsNumericScalar, &numeric)); EXPECT(numeric);
		OK(INV(pv, GetInt64, &wide)); EXPECT(wide == n);
		BYTE small;
		EXPECT(INV(pv, GetUInt8, &small) == E_INVALIDARG);
		EXPECT(INV(pv, GetString, &str) == TYPE_E_TYPEMISMATCH); DROP(pv); DROP(obj);
		STR(array_key, "Int32Array");
		OK(INV(map, Lookup, array_key, &obj));
		struct array_ref { const struct { void *base[6]; HRESULT (WINAPI *value)(void *, UINT32 *, INT32 **); } *v; } *ar;
		OK(QI(obj, reference_int32_array, &ar)); INT32 *array;
		OK(ar->v->value(ar, &count, &array)); EXPECT(count == 1 && array[0] == -2100000087);
		CoTaskMemFree(array); DROP(ar); DROP(obj);
		OK(INV(map, Lookup, empty_array_key, &obj)); OK(QI(obj, IID___x_ABI_CWindows_CFoundation_CIPropertyValue, &pv));
		OK(INV(pv, GetInt32Array, &count, &array)); EXPECT(!count); CoTaskMemFree(array); DROP(pv); DROP(obj);
		OK(INV(map, Lookup, objects_key, &obj)); OK(QI(obj, IID___x_ABI_CWindows_CFoundation_CIPropertyValue, &pv));
		IInspectable **objects;
		OK(INV(pv, GetInspectableArray, &count, &objects)); EXPECT(count == 2 && !objects[0]);
		OK(QI(objects[1], IID___FIReference_1_INT32, &ref)); OK(INV(ref, get_Value, &n)); EXPECT(n == -91827);
		DROP(ref); DROP(objects[1]); CoTaskMemFree(objects); DROP(pv); DROP(obj);
	}
	return 0;
}

static int collections(Factory *f)
{
	Set *set;
	OK(instantiate(L"Windows.Foundation.Collections.PropertySet", &set));
	Map *map;
	Iterable *iterable;
	__FIObservableMap_2_HSTRING_IInspectable *obs;
	OK(QI(set, IID___FIMap_2_HSTRING_IInspectable, &map));
	OK(QI(set, IID___FIIterable_1___FIKeyValuePair_2_HSTRING_IInspectable, &iterable));
	OK(QI(set, IID___FIObservableMap_2_HSTRING_IInspectable, &obs));
	EventRegistrationToken event;
	OK(INV(obs, add_MapChanged, NULL, &event)); OK(INV(obs, remove_MapChanged, event));
	STR(a, "abc"); STR(b, "ABC");
	IInspectable *obj, *lookup;
	OK(INV(f, CreateDouble, 2.5, &obj));
	boolean flag;
	OK(INV(map, Insert, a, obj, &flag)); EXPECT(!flag);
	OK(INV(map, Insert, a, obj, &flag)); EXPECT(flag);
	OK(INV(map, HasKey, b, &flag)); EXPECT(!flag);
	OK(INV(map, Insert, b, NULL, &flag)); EXPECT(!flag);
	OK(INV(map, Lookup, a, &lookup)); EXPECT(lookup == obj); DROP(lookup);
	__FIMapView_2_HSTRING_IInspectable *view, *left, *right;
	OK(INV(map, GetView, &view)); OK(INV(view, Split, &left, &right));
	OK(INV(left, HasKey, a, &flag)); EXPECT(flag);
	OK(INV(right, HasKey, b, &flag)); EXPECT(flag);
	Iterator *iterator;
	Pair *pairs[3];
	OK(INV(iterable, First, &iterator));
	OK(INV(iterator, get_HasCurrent, &flag)); EXPECT(flag);
	UINT32 count;
	OK(INV(iterator, GetMany, ARRAYSIZE(pairs), pairs, &count)); EXPECT(count == 2);
	HSTRING key;
	OK(INV(pairs[0], get_Key, &key)); EXPECT(equal(key, a)); WindowsDeleteString(key);
	OK(INV(pairs[1], get_Key, &key)); EXPECT(equal(key, b)); WindowsDeleteString(key);
	OK(INV(iterator, get_HasCurrent, &flag)); EXPECT(!flag);
	DROP(pairs[0]); DROP(pairs[1]); DROP(iterator);
	OK(INV(map, Remove, a)); EXPECT(INV(map, Remove, a) == E_BOUNDS);
	OK(INV(map, Clear)); OK(INV(map, get_Size, &count)); EXPECT(!count);
	OK(INV(view, get_Size, &count)); EXPECT(count == 2);
	DROP(view); DROP(left); DROP(right); DROP(obj); DROP(obs); DROP(iterable); DROP(map); DROP(set);
	return 0;
}

int raven_entry(void)
{
	OK(RoInitialize(RO_INIT_MULTITHREADED));
	Factory *f;
	OK(factory(L"Windows.Foundation.PropertyValue", &IID___x_ABI_CWindows_CFoundation_CIPropertyValueStatics, (void **)&f));
	int test = collections(f);
	if (test) return test;
	AppStatics *statics;
	App *app;
	OK(factory(L"Windows.Storage.ApplicationData", &IID___x_ABI_CWindows_CStorage_CIApplicationDataStatics, (void **)&statics));
	OK(INV(statics, get_Current, &app));
	Container *local, *roaming, *same;
	OK(INV(app, get_LocalSettings, &local)); OK(INV(app, get_LocalSettings, &same)); EXPECT(same == local); DROP(same);
	OK(INV(app, get_RoamingSettings, &roaming)); EXPECT(roaming != local);
	Locality locality;
	HSTRING name;
	OK(INV(local, get_Name, &name)); EXPECT(WindowsIsStringEmpty(name)); WindowsDeleteString(name);
	OK(INV(local, get_Locality, &locality)); EXPECT(locality == 0);
	OK(INV(roaming, get_Locality, &locality)); EXPECT(locality == 1);
	Map *local_values, *roaming_values;
	OK(values(local, &local_values)); OK(values(roaming, &roaming_values));
	const WCHAR *cmd = GetCommandLineW();
	while (*cmd) ++cmd;
	BOOL write = cmd[-1] == L'w';
	BOOL cleanup = cmd[-1] == L'c';
	STR(child_key, "child/with\\separators"); STR(nested_key, "nested"); STR(delete_key, "delete");
	STR(marker, "persist"); STR(record, "composite"); STR(inner, "foreign"); STR(ignored, "not reinserted");
	Container *child = NULL, *nested = NULL, *deleted = NULL;
	boolean flag;
	if (cleanup) {
		UINT32 count;
		OK(INV(local_values, get_Size, &count)); EXPECT(!count);
		OK(INV(roaming_values, get_Size, &count)); EXPECT(!count);
		Children *view;
		OK(INV(local, get_Containers, &view)); OK(INV(view, get_Size, &count)); EXPECT(!count); DROP(view);
		return 0;
	}
	EXPECT(INV(local, CreateContainer, child_key, 1, &child) == (write ? HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) : S_OK));
	if (write) {
		OK(INV(local, CreateContainer, child_key, 0, &child));
		OK(INV(local, CreateContainer, delete_key, 0, &deleted)); DROP(deleted);
		OK(INV(local, DeleteContainer, delete_key));
	}
	Children *children;
	OK(INV(local, get_Containers, &children));
	UINT32 count;
	OK(INV(children, get_Size, &count)); EXPECT(count == 1);
	OK(INV(children, Lookup, child_key, &same)); EXPECT(same == child); DROP(same);
	OK(INV(children, HasKey, delete_key, &flag)); EXPECT(!flag); DROP(children);
	OK(INV(child, get_Name, &name)); EXPECT(equal(name, child_key)); WindowsDeleteString(name);
	OK(INV(child, CreateContainer, nested_key, write ? 0 : 1, &nested));
	Map *nested_values;
	OK(values(nested, &nested_values));
	test = round_trip(f, nested_values, write);
	if (test) return test;
	OK(INV(roaming_values, HasKey, record, &flag)); EXPECT(!flag);
	if (write) {
		Set *composite;
		Map *map;
		OK(instantiate(L"Windows.Storage.ApplicationDataCompositeValue", &composite));
		OK(QI(composite, IID___FIMap_2_HSTRING_IInspectable, &map));
		OK(INV(map, Insert, inner, (IInspectable *)&foreign, &flag));
		OK(INV(local_values, Insert, record, (IInspectable *)composite, &flag));
		OK(INV(map, Insert, ignored, NULL, &flag)); DROP(map); DROP(composite);
		OK(INV(roaming_values, Insert, marker, NULL, &flag));
	} else {
		IInspectable *obj, *value;
		Map *map;
		OK(INV(local_values, Lookup, record, &obj));
		OK(INV(obj, GetRuntimeClassName, &name));
		STR(expected, "Windows.Storage.ApplicationDataCompositeValue"); EXPECT(equal(name, expected)); WindowsDeleteString(name);
		OK(QI(obj, IID___FIMap_2_HSTRING_IInspectable, &map));
		OK(INV(map, HasKey, ignored, &flag)); EXPECT(!flag);
		OK(INV(map, Lookup, inner, &value));
		__FIReference_1_INT32 *ref;
		INT32 n;
		OK(QI(value, IID___FIReference_1_INT32, &ref)); OK(INV(ref, get_Value, &n)); EXPECT(n == -91827);
		DROP(ref); DROP(value); DROP(map); DROP(obj);
		OK(INV(roaming_values, Lookup, marker, &obj)); EXPECT(!obj);
		OK(INV(roaming_values, Remove, marker)); OK(INV(local_values, Clear));
		OK(INV(local, DeleteContainer, child_key));
		/* A retained child map cannot resurrect a deleted container. */
		OK(INV(nested_values, Insert, ignored, NULL, &flag));
	}
	DROP(nested_values); DROP(nested); DROP(child); DROP(local_values); DROP(roaming_values);
	DROP(local); DROP(roaming); DROP(app); DROP(statics); DROP(f);
	RoUninitialize();
	return 0;
}
