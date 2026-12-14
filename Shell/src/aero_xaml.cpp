// OGD RetroShell - Shell layer
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Aero Lite, taskbar part 2 (1.7.1.1). On Windows 11 the taskbar content is a XAML island
// (Windows.UI.Composition.DesktopWindowContentBridge inside Shell_TrayWnd) that paints its own solid
// background ("BackgroundFill" rectangle of Taskbar.TaskbarBackground) over the window: the glass that
// aero_lite.cpp puts on Shell_TrayWnd was there but covered. Seen on the user's PC, 25H2 build 26200.9457.
//
// Fix: inside explorer.exe only, the documented XAML diagnostics interface (xamlom.h,
// InitializeXamlDiagnosticsEx + IVisualTreeService + IXamlDiagnostics) loads this same DLL as a
// "TAP" (in-process COM object), we follow the visual tree and set Opacity = 0 on the BackgroundFill
// rectangle of every taskbar background. Nothing is patched in memory and nothing is written to disk;
// restarting Explorer without Aero Lite brings the normal taskbar back.
// The COM entry points (DllGetClassObject / DllCanUnloadNow) answer only our own CLSID.

#include "common.h"

#include <ocidl.h>
#include <cwchar>
#include <vector>

#pragma warning(push, 3)
#ifdef GetCurrentTime
#undef GetCurrentTime  // old Win16 macro of winbase.h, clashes with Storyboard::GetCurrentTime in the XAML headers
#endif
#include <xamlom.h>
#include <windows.ui.xaml.h>
#pragma warning(pop)

namespace ogd {
namespace {

// {6B3A2F41-8C5D-4E2B-9F1A-3D7C0E5B9A11}: OGD RetroShell Aero Lite TAP
constexpr CLSID kTapClsid = { 0x6b3a2f41, 0x8c5d, 0x4e2b, { 0x9f, 0x1a, 0x3d, 0x7c, 0x0e, 0x5b, 0x9a, 0x11 } };

using InitializeXamlDiagnosticsExFn = HRESULT(WINAPI*)(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, CLSID, LPCWSTR);

IXamlDiagnostics* g_diagnostics = nullptr;
SRWLOCK g_lock = SRWLOCK_INIT;
std::vector<InstanceHandle> g_backgrounds;  // Taskbar.TaskbarBackground and the elements inside it
LONG g_hidden = 0;

bool Contains(InstanceHandle handle) {
    for (InstanceHandle h : g_backgrounds) {
        if (h == handle) return true;
    }
    return false;
}

void Hide(InstanceHandle handle) {
    if (g_diagnostics == nullptr) return;
    IInspectable* inspectable = nullptr;
    if (FAILED(g_diagnostics->GetIInspectableFromHandle(handle, &inspectable)) || inspectable == nullptr) return;
    ABI::Windows::UI::Xaml::IUIElement* element = nullptr;
    if (SUCCEEDED(inspectable->QueryInterface(__uuidof(ABI::Windows::UI::Xaml::IUIElement), reinterpret_cast<void**>(&element))) && element != nullptr) {
        const HRESULT hr = element->put_Opacity(0.0);
        element->Release();
        if (InterlockedIncrement(&g_hidden) <= 8) Log(L"AeroLite: taskbar XAML background hidden (hr=0x%08lX)", static_cast<unsigned long>(hr));
    }
    inspectable->Release();
}

class TreeCallback final : public IVisualTreeServiceCallback2 {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (out == nullptr) return E_POINTER;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IVisualTreeServiceCallback) || riid == __uuidof(IVisualTreeServiceCallback2)) {
            *out = static_cast<IVisualTreeServiceCallback2*>(this);
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }   // static object, never freed
    ULONG STDMETHODCALLTYPE Release() override { return 1; }

    HRESULT STDMETHODCALLTYPE OnVisualTreeChange(ParentChildRelation relation, VisualElement element, VisualMutationType mutation) override {
        if (mutation != Add) return S_OK;
        const wchar_t* type = element.Type != nullptr ? element.Type : L"";
        const wchar_t* name = element.Name != nullptr ? element.Name : L"";
        bool hide = false;
        AcquireSRWLockExclusive(&g_lock);
        const bool insideBackground = Contains(relation.Parent);
        if (wcscmp(type, L"Taskbar.TaskbarBackground") == 0 || insideBackground) {
            if (g_backgrounds.size() < 4096) g_backgrounds.push_back(element.Handle);
        }
        hide = insideBackground && wcscmp(name, L"BackgroundFill") == 0;
        ReleaseSRWLockExclusive(&g_lock);
        if (hide) Hide(element.Handle);  // the callback runs on the XAML thread of that taskbar
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnElementStateChanged(InstanceHandle, VisualElementState, LPCWSTR) override { return S_OK; }
};
TreeCallback g_callback;

DWORD WINAPI AdviseThread(void* parameter) {
    // AdviseVisualTreeChange must not run on the thread that called SetSite (it would wait for itself).
    auto* service = static_cast<IVisualTreeService*>(parameter);
    const HRESULT hr = service->AdviseVisualTreeChange(&g_callback);
    Log(L"AeroLite: XAML visual tree followed (hr=0x%08lX)", static_cast<unsigned long>(hr));
    service->Release();
    return 0;
}

class Tap final : public IObjectWithSite {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (out == nullptr) return E_POINTER;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IObjectWithSite)) {
            *out = static_cast<IObjectWithSite*>(this);
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }

    HRESULT STDMETHODCALLTYPE SetSite(IUnknown* site) override {
        if (site == nullptr) return S_OK;
        if (g_diagnostics == nullptr) site->QueryInterface(__uuidof(IXamlDiagnostics), reinterpret_cast<void**>(&g_diagnostics));
        IVisualTreeService* service = nullptr;
        if (FAILED(site->QueryInterface(__uuidof(IVisualTreeService), reinterpret_cast<void**>(&service))) || service == nullptr) {
            Log(L"AeroLite: XAML diagnostics without visual tree service");
            return S_OK;
        }
        HANDLE thread = CreateThread(nullptr, 0, AdviseThread, service, 0, nullptr);
        if (thread == nullptr) {
            service->Release();
        } else {
            CloseHandle(thread);
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetSite(REFIID, void** out) override {
        if (out != nullptr) *out = nullptr;
        return E_FAIL;
    }
};
Tap g_tap;

class Factory final : public IClassFactory {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (out == nullptr) return E_POINTER;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IClassFactory)) {
            *out = static_cast<IClassFactory*>(this);
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer, REFIID riid, void** out) override {
        if (out == nullptr) return E_POINTER;
        *out = nullptr;
        if (outer != nullptr) return CLASS_E_NOAGGREGATION;
        return g_tap.QueryInterface(riid, out);
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL) override { return S_OK; }
};
Factory g_factory;

}  // namespace

// Returns true when done (success or a permanent failure), false to try again later (XAML not ready).
bool InjectAeroXaml() {
    HMODULE xaml = GetModuleHandleW(L"Windows.UI.Xaml.dll");
    if (xaml == nullptr) return false;
    auto initialize = reinterpret_cast<InitializeXamlDiagnosticsExFn>(GetProcAddress(xaml, "InitializeXamlDiagnosticsEx"));
    if (initialize == nullptr) {
        Log(L"AeroLite: InitializeXamlDiagnosticsEx not available, taskbar keeps its XAML background");
        return true;
    }
    HMODULE self = nullptr;
    wchar_t path[MAX_PATH] = {};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&InjectAeroXaml), &self) ||
        GetModuleFileNameW(self, path, MAX_PATH) == 0) {
        Log(L"AeroLite: own path not found (%lu)", GetLastError());
        return true;
    }
    HRESULT hr = E_FAIL;
    for (int i = 1; i <= 16; ++i) {
        wchar_t endpoint[64];
        swprintf_s(endpoint, L"OgdRetroShellAeroLite%d", i);
        hr = initialize(endpoint, GetCurrentProcessId(), L"", path, kTapClsid, nullptr);
        if (SUCCEEDED(hr)) {
            Log(L"AeroLite: XAML diagnostics started (%s)", endpoint);
            return true;
        }
        if (hr != HRESULT_FROM_WIN32(ERROR_ALREADY_EXISTS)) break;
    }
    Log(L"AeroLite: XAML diagnostics not started (hr=0x%08lX)", static_cast<unsigned long>(hr));
    return false;  // the caller tries again a few times, then gives up
}

}  // namespace ogd

// COM entry points: only for the XAML diagnostics of explorer.exe (our CLSID); anything else is refused.
STDAPI DllGetClassObject(REFCLSID clsid, REFIID riid, LPVOID* out) {
    if (out == nullptr) return E_POINTER;
    *out = nullptr;
    if (clsid != ogd::kTapClsid) return CLASS_E_CLASSNOTAVAILABLE;
    return ogd::g_factory.QueryInterface(riid, out);
}

STDAPI DllCanUnloadNow() {
    return S_FALSE;  // loaded as dxgi.dll for the whole life of the process anyway
}
