#pragma once

#include "XPLM/XPLMPlugin.h"
#include "XPLM/XPLMDisplay.h"
#include "XPLM/XPLMDataAccess.h"
#include "XPLM/XPLMProcessing.h"
#include "XPLM/XPLMUtilities.h"

#include <string>
#include <unordered_map>

class EFBPlugin {
public:
    EFBPlugin();
    ~EFBPlugin();

    int Start(char* outName, char* outSig, char* outDesc);
    void Stop();
    int Enable();
    void Disable();
    void ReceiveMessage(XPLMPluginID inFrom, int inMsg, void* inParam);

private:
    static float FlightLoopCallback(float inElapsedSinceLastCall,
                                    float inElapsedTimeSinceLastFlightLoop,
                                    int inCounter,
                                    void* inRefcon);

    void CreateAvionicsDevice();

    static void BrowserLoadFinishedFunc(void* inRefcon, const char* inURL, void* inBrowser);
    static void BrowserLoadErrorFunc(void* inRefcon, const char* inURL, const char* inDescription, void* inBrowser);
    static int ScreenTouchCallback(int x, int y, XPLMMouseStatus status, void* inRefcon);
    static int ScreenRightTouchCallback(int x, int y, XPLMMouseStatus status, void* inRefcon);
    static int ScreenScrollCallback(int x, int y, int wheel, int clicks, void* inRefcon);
    static int DispatchBrowserMouseEvent(int x, int y, XPLMMouseStatus status, int button, void* inRefcon);
    static const char* GetDatarefCallback(XPLMAvionicsID inAvionicsID, const char* inJSON, void* inRefcon);
    static const char* SetDatarefCallback(XPLMAvionicsID inAvionicsID, const char* inJSON, void* inRefcon);
    XPLMDataRef FindDataRefCached(const std::string& name);

    bool mFlightLoopRegistered = false;
    bool mAvionicsBindingReported = false;

    std::unordered_map<std::string, XPLMDataRef> mDatarefCache;

    // Avionics device
    XPLMAvionicsID gAvionicsDevice = nullptr;
};
