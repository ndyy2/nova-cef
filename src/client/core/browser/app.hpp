#pragma once

#include <windows.h>
#include <cstdlib>
#include "include/cef_app.h"

class DefaultCefApp : public CefApp {
public:
    DefaultCefApp() = default;

    static bool IsRunningUnderWine() noexcept
    {
        static const bool is_wine = []() {
            HMODULE ntdll = ::GetModuleHandleW(L"ntdll.dll");
            return ntdll && ::GetProcAddress(ntdll, "wine_get_version") != nullptr;
        }();
        return is_wine;
    }

    void OnBeforeCommandLineProcessing(const CefString& process_type, CefRefPtr<CefCommandLine> command_line) override 
    {
        command_line->AppendSwitchWithValue("force-device-scale-factor", "1.0");
        command_line->AppendSwitchWithValue("high-dpi-support", "1");
        command_line->AppendSwitchWithValue("autoplay-policy", "no-user-gesture-required");
        command_line->AppendSwitchWithValue("allow-browser-signin", "false");
        command_line->AppendSwitch("enable-begin-frame-scheduling");

        if (!IsRunningUnderWine())
            return;

        // Wine: ANGLE/D3D11/DirectComposition and the sandbox are unreliable (black frames,
        // GPU process crashes, hangs). Default stays on SwiftShader. GTA_CEF_GPU=1 opts
        // into real GL acceleration for the UI renderer; the UI itself is unchanged.
        command_line->AppendSwitch("no-sandbox");
        command_line->AppendSwitch("disable-direct-composition");
        command_line->AppendSwitch("disable-d3d11");
        command_line->AppendSwitch("ignore-gpu-blocklist");

        if (std::getenv("GTA_CEF_GPU") != nullptr)
        {
            command_line->AppendSwitchWithValue("use-gl", "angle");
            command_line->AppendSwitchWithValue("use-angle", "gl");
            command_line->AppendSwitch("enable-gpu-rasterization");
        }
        else
        {
            command_line->AppendSwitch("disable-gpu");
            command_line->AppendSwitch("disable-gpu-compositing");
            command_line->AppendSwitch("disable-gpu-shader-disk-cache");
            command_line->AppendSwitchWithValue("use-gl", "angle");
            command_line->AppendSwitchWithValue("use-angle", "swiftshader");
            command_line->AppendSwitch("enable-unsafe-swiftshader");
        }

        // Wine never reports window occlusion/visibility reliably for off-screen browsers.
        command_line->AppendSwitch("disable-background-timer-throttling");
        command_line->AppendSwitch("disable-backgrounding-occluded-windows");
        command_line->AppendSwitch("disable-renderer-backgrounding");
        command_line->AppendSwitch("disable-spell-checking");
        command_line->AppendSwitch("disable-breakpad");

        // Wine: matikan layanan latar Chromium yang tidak dipakai UI game.
        // Di Wine ini sumber stall DNS + unduhan komponen (~130 MB cache) dan proses ekstra.
        command_line->AppendSwitch("disable-background-networking");
        command_line->AppendSwitch("disable-component-update");
        command_line->AppendSwitch("disable-domain-reliability");
        command_line->AppendSwitch("disable-client-side-phishing-detection");
        command_line->AppendSwitch("disable-sync");
        command_line->AppendSwitch("disable-extensions");
        command_line->AppendSwitch("disable-default-apps");
        command_line->AppendSwitch("no-first-run");
        command_line->AppendSwitch("no-default-browser-check");
        command_line->AppendSwitch("disable-hang-monitor");
        command_line->AppendSwitch("disable-site-isolation-trials");
        command_line->AppendSwitchWithValue("renderer-process-limit", "1");
        command_line->AppendSwitchWithValue("js-flags", "--max-old-space-size=256");
        command_line->AppendSwitchWithValue("disable-features",
            "CalculateNativeWinOcclusion,HardwareMediaKeyHandling,WinUseBrowserSpellChecker,MediaFoundationVideoCapture,OptimizationHints,MediaRouter,Translate,AutofillServerCommunication,InterestFeedContentSuggestions");
    }

private:
    IMPLEMENT_REFCOUNTING(DefaultCefApp);
};
