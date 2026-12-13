#include "plugin.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

static EFBPlugin* gPlugin = nullptr;

static const char* SkipJSONWhitespace(const char* value) {
    while (value && (*value == ' ' || *value == '\t' || *value == '\r' || *value == '\n')) ++value;
    return value;
}

static bool ParseJSONString(const char*& cursor, std::string& output) {
    cursor = SkipJSONWhitespace(cursor);
    if (!cursor || *cursor != '"') return false;
    ++cursor;
    output.clear();
    while (*cursor && *cursor != '"') {
        char ch = *cursor++;
        if (ch == '\\') {
            ch = *cursor++;
            switch (ch) {
                case '"': case '\\': case '/': output += ch; break;
                case 'b': output += '\b'; break;
                case 'f': output += '\f'; break;
                case 'n': output += '\n'; break;
                case 'r': output += '\r'; break;
                case 't': output += '\t'; break;
                default: return false;
            }
        } else {
            output += ch;
        }
    }
    if (*cursor != '"') return false;
    ++cursor;
    return true;
}

static bool ParseJSONStringArgument(const char* json, std::string& output) {
    if (!json) return false;
    const char* cursor = json;
    return ParseJSONString(cursor, output) && *SkipJSONWhitespace(cursor) == '\0';
}

static bool ParseJSONStringField(const char* json, const char* field, std::string& output) {
    if (!json || !field) return false;
    const std::string key = std::string("\"") + field + "\"";
    const char* cursor = std::strstr(json, key.c_str());
    if (!cursor) return false;
    cursor = std::strchr(cursor + key.size(), ':');
    if (!cursor) return false;
    return ParseJSONString(++cursor, output);
}

static bool ParseJSONNumberField(const char* json, const char* field, double& output) {
    if (!json || !field) return false;
    const std::string key = std::string("\"") + field + "\"";
    const char* cursor = std::strstr(json, key.c_str());
    if (!cursor) return false;
    cursor = std::strchr(cursor + key.size(), ':');
    if (!cursor) return false;
    cursor = SkipJSONWhitespace(cursor + 1);
    char* end = nullptr;
    output = std::strtod(cursor, &end);
    if (end == cursor || !std::isfinite(output)) return false;
    const char* trailing = SkipJSONWhitespace(end);
    return *trailing == ',' || *trailing == '}';
}

static const char* BrowserDebugCallback(XPLMAvionicsID /*inAvionicsID*/,
                                       const char* inJSON,
                                       void* /*inRefcon*/) {
    char message[1024] = {};
    std::snprintf(message, sizeof(message), "EFB: browser JS diagnostic: %.900s\n",
                  inJSON ? inJSON : "(empty)");
    XPLMDebugString(message);
    return XPLMReturnString("true");
}

PLUGIN_API int XPluginStart(char* outName, char* outSig, char* outDesc) {
    strncpy(outName, "EFB", 255);
    outName[255] = '\0';
    strncpy(outSig, "org.example.cefbay", 255);
    outSig[255] = '\0';
    strncpy(outDesc, "CEF Bay X-Plane Avionics Browser Starter", 255);
    outDesc[255] = '\0';

    gPlugin = new EFBPlugin();
    return gPlugin->Start(outName, outSig, outDesc);
}

PLUGIN_API void XPluginStop(void) {
    if (gPlugin) {
        gPlugin->Stop();
        delete gPlugin;
        gPlugin = nullptr;
    }
}

PLUGIN_API int XPluginEnable(void) {
    if (gPlugin) {
        return gPlugin->Enable();
    }
    return 0;
}

PLUGIN_API void XPluginDisable(void) {
    if (gPlugin) {
        gPlugin->Disable();
    }
}

PLUGIN_API void XPluginReceiveMessage(XPLMPluginID inFrom, int inMsg, void* inParam) {
    if (gPlugin) {
        gPlugin->ReceiveMessage(inFrom, inMsg, inParam);
    }
}

EFBPlugin::EFBPlugin() {}

EFBPlugin::~EFBPlugin() {
    Stop();
}

int EFBPlugin::Start(char* /*outName*/, char* /*outSig*/, char* /*outDesc*/) {
    CreateAvionicsDevice();

    if (!mFlightLoopRegistered) {
        XPLMRegisterFlightLoopCallback(
            FlightLoopCallback,
            1.0f,
            this
        );
        mFlightLoopRegistered = true;
    }

    return 1;
}

void EFBPlugin::Stop() {
    if (mFlightLoopRegistered) {
        XPLMUnregisterFlightLoopCallback(FlightLoopCallback, this);
        mFlightLoopRegistered = false;
    }

    if (gAvionicsDevice) {
        XPLMDestroyAvionics(gAvionicsDevice);
        gAvionicsDevice = nullptr;
    }
}

int EFBPlugin::Enable() {
    return 1;
}

void EFBPlugin::Disable() {}

void EFBPlugin::ReceiveMessage(XPLMPluginID /*inFrom*/, int /*inMsg*/, void* /*inParam*/) {}

float EFBPlugin::FlightLoopCallback(float /*inElapsedSinceLastCall*/,
                                    float /*inElapsedTimeSinceLastFlightLoop*/,
                                    int /*inCounter*/,
                                    void* inRefcon) {
    EFBPlugin* self = static_cast<EFBPlugin*>(inRefcon);
    if (self) {
        if (self->gAvionicsDevice && !self->mAvionicsBindingReported) {
            char message[128] = {};
            const int isBound = XPLMIsAvionicsBound(self->gAvionicsDevice);
            const float busVolts = XPLMGetAvionicsBusVoltsRatio(self->gAvionicsDevice);
            const float brightness = XPLMGetAvionicsBrightnessRheo(self->gAvionicsDevice);
            std::snprintf(message, sizeof(message),
                          "EFB: device bound to aircraft after load: %s; bus=%.2f; brightness=%.2f\n",
                          isBound ? "yes" : "no", busVolts, brightness);
            XPLMDebugString(message);
            self->mAvionicsBindingReported = true;
        }
    }
    return 1.0f;
}

void EFBPlugin::CreateAvionicsDevice() {
    XPLMCreateAvionics_t params = {};
    params.structSize = sizeof(XPLMCreateAvionics_t);
    params.screenWidth = 800;
    params.screenHeight = 600;
    params.bezelWidth = 800;
    params.bezelHeight = 600;
    params.screenOffsetX = 0;
    params.screenOffsetY = 0;
    params.drawOnDemand = 0;
    params.bezelDrawCallback = nullptr;
    params.drawCallback = nullptr;
    params.bezelClickCallback = nullptr;
    params.bezelRightClickCallback = nullptr;
    params.bezelScrollCallback = nullptr;
    params.bezelCursorCallback = nullptr;
    params.screenTouchCallback = ScreenTouchCallback;
    params.screenRightTouchCallback = ScreenRightTouchCallback;
    params.screenScrollCallback = ScreenScrollCallback;
    params.screenCursorCallback = nullptr;
    params.keyboardCallback = nullptr;
    params.brightnessCallback = nullptr;
    params.deviceID = "EFB";
    params.deviceName = "EFB";
    params.refcon = this;
    params.contentType = xplm_WindowContentTypeBrowser;
    params.windowWithChrome = 1;
    params.browserLoadFinishedFunc = BrowserLoadFinishedFunc;
    params.browserLoadErrorFunc = BrowserLoadErrorFunc;

    gAvionicsDevice = XPLMCreateAvionicsEx(&params);

    if (gAvionicsDevice) {
        XPLMAvionicsAddBrowserFunction(gAvionicsDevice, "efbDebug", BrowserDebugCallback, this);
        XPLMAvionicsAddBrowserFunction(gAvionicsDevice, "getDataref", GetDatarefCallback, this);
        XPLMAvionicsAddBrowserFunction(gAvionicsDevice, "setDataref", SetDatarefCallback, this);

        char pluginPath[512] = {};
        XPLMGetPluginInfo(XPLMGetMyID(), nullptr, pluginPath, nullptr, nullptr);

        std::string path(pluginPath);
        std::replace(path.begin(), path.end(), '\\', '/');

#if APL
        // On macOS XPLMGetPluginInfo returns an HFS path (Volume:Folder:File),
        // while file:// URLs require a POSIX path. Convert using X-Plane's
        // volume so installs on a non-boot volume resolve correctly too.
        if (path.find('/') == std::string::npos && path.find(':') != std::string::npos) {
            char systemPath[512] = {};
            XPLMGetSystemPath(systemPath);
            const std::string systemVolume(systemPath, std::strchr(systemPath, ':')
                ? static_cast<size_t>(std::strchr(systemPath, ':') - systemPath)
                : 0);
            const size_t volumeEnd = path.find(':');
            const std::string volume = path.substr(0, volumeEnd);
            path = path.substr(volumeEnd + 1);
            std::replace(path.begin(), path.end(), ':', '/');
            path = (volume == systemVolume ? "/" : "/Volumes/" + volume + "/") + path;
        }
#endif

        size_t lastSlash = path.find_last_of('/');
        if (lastSlash != std::string::npos) {
            path.resize(lastSlash);
        }
        lastSlash = path.find_last_of('/');
        if (lastSlash != std::string::npos) {
            path.resize(lastSlash + 1);
        }
        // XPLMGetPluginInfo returns .../plugins/EFB/mac_x64/EFB.xpl. The
        // plugin directory (plugins/EFB/) is the base for the web resources.
        path += "resources/www/index.html";

        std::string encodedPath;
        encodedPath.reserve(path.size());
        for (char c : path) {
            if (c == ' ') {
                encodedPath += "%20";
            } else {
                encodedPath += c;
            }
        }

        const std::string url = (!encodedPath.empty() && encodedPath[0] == '/')
            ? ("file://" + encodedPath)
            : ("file:///" + encodedPath);
        char message[1024] = {};
        std::snprintf(message, sizeof(message), "EFB: loading browser page %s\n", url.c_str());
        XPLMDebugString(message);
        XPLMAvionicsSetURL(gAvionicsDevice, url.c_str());
    } else {
        XPLMDebugString("EFB: XPLMCreateAvionicsEx failed; browser device was not created.\n");
    }
}

void EFBPlugin::BrowserLoadFinishedFunc(void* /*inRefcon*/, const char* inURL, void* /*inBrowser*/) {
    char message[1024] = {};
    std::snprintf(message, sizeof(message), "EFB: browser finished loading %s\n", inURL ? inURL : "(unknown URL)");
    XPLMDebugString(message);
}

void EFBPlugin::BrowserLoadErrorFunc(void* /*inRefcon*/, const char* inURL, const char* inDescription, void* /*inBrowser*/) {
    char message[2048] = {};
    std::snprintf(message, sizeof(message), "EFB: browser failed to load %s: %s\n",
                  inURL ? inURL : "(unknown URL)",
                  inDescription ? inDescription : "(no description)");
    XPLMDebugString(message);
}

int EFBPlugin::ScreenTouchCallback(int x, int y, XPLMMouseStatus status, void* inRefcon) {
    return DispatchBrowserMouseEvent(x, y, status, 0, inRefcon);
}

int EFBPlugin::ScreenRightTouchCallback(int x, int y, XPLMMouseStatus status, void* inRefcon) {
    return DispatchBrowserMouseEvent(x, y, status, 2, inRefcon);
}

int EFBPlugin::DispatchBrowserMouseEvent(int x, int y, XPLMMouseStatus status, int button, void* inRefcon) {
    EFBPlugin* self = static_cast<EFBPlugin*>(inRefcon);
    if (!self || !self->gAvionicsDevice) return 0;

    // Avionics callback coordinates use a bottom-left origin; browser client
    // coordinates use a top-left origin. Keep the transformation in the page
    // so it uses the actual CEF viewport height.
    char script[2048] = {};
    std::snprintf(script, sizeof(script),
        "(()=>{const w=window,d=document;const x=Math.max(0,Math.min(w.innerWidth-1,%d));"
        "const y=Math.max(0,Math.min(w.innerHeight-1,w.innerHeight-%d));const b=%d,s=%d;"
        "const t=d.elementFromPoint(x,y)||d;const p=(type,buttons)=>t.dispatchEvent(new PointerEvent(type,{"
        "bubbles:true,cancelable:true,pointerId:1,isPrimary:true,pointerType:'mouse',button:b,buttons,"
        "clientX:x,clientY:y,screenX:x,screenY:y}));const m=(type,buttons,detail=0)=>t.dispatchEvent(new MouseEvent(type,{"
        "bubbles:true,cancelable:true,view:w,button:b,buttons,detail,clientX:x,clientY:y,screenX:x,screenY:y}));"
        "if(s===1){w.__efbDownTarget=t;p('pointerdown',b===2?2:1);m('mousedown',b===2?2:1)}"
        "else if(s===2){p('pointermove',b===2?2:1);m('mousemove',b===2?2:1)}"
        "else if(s===3){p('pointerup',0);m('mouseup',0);const q=w.__efbDownTarget;"
        "if(q&&(q===t||q.contains(t)||t.contains(q))){const c=q.contains(t)?q:t;"
        "c.dispatchEvent(new MouseEvent(b===2?'contextmenu':'click',{bubbles:true,cancelable:true,view:w,"
        "button:b,buttons:0,detail:b===2?0:1,clientX:x,clientY:y,screenX:x,screenY:y}))}"
        "w.__efbDownTarget=null}})()",
        x, y, button, static_cast<int>(status));

    if (status == xplm_MouseDown || status == xplm_MouseUp) {
        char message[160] = {};
        std::snprintf(message, sizeof(message), "EFB: forwarding 3D screen %s at (%d,%d), button=%d\n",
                      status == xplm_MouseDown ? "mouse-down" : "mouse-up", x, y, button);
        XPLMDebugString(message);
    }
    XPLMAvionicsInjectScript(self->gAvionicsDevice, script);
    return 1;
}

int EFBPlugin::ScreenScrollCallback(int x, int y, int wheel, int clicks, void* inRefcon) {
    EFBPlugin* self = static_cast<EFBPlugin*>(inRefcon);
    if (!self || !self->gAvionicsDevice) return 0;

    char script[512] = {};
    std::snprintf(script, sizeof(script),
        "(()=>{const w=window,d=document;const x=Math.max(0,Math.min(w.innerWidth-1,%d));"
        "const y=Math.max(0,Math.min(w.innerHeight-1,w.innerHeight-%d));const t=d.elementFromPoint(x,y)||d;"
        "t.dispatchEvent(new WheelEvent('wheel',{bubbles:true,cancelable:true,clientX:x,clientY:y,"
        "deltaX:%d,deltaY:%d,deltaMode:0}))})()",
        x, y, wheel == 1 ? clicks * 100 : 0, wheel == 0 ? clicks * 100 : 0);
    XPLMAvionicsInjectScript(self->gAvionicsDevice, script);
    return 1;
}

XPLMDataRef EFBPlugin::FindDataRefCached(const std::string& name) {
    const auto found = mDatarefCache.find(name);
    if (found != mDatarefCache.end()) return found->second;

    XPLMDataRef dataref = XPLMFindDataRef(name.c_str());
    if (dataref) mDatarefCache.emplace(name, dataref);
    return dataref;
}

const char* EFBPlugin::GetDatarefCallback(XPLMAvionicsID /*inAvionicsID*/, const char* inJSON, void* inRefcon) {
    EFBPlugin* self = static_cast<EFBPlugin*>(inRefcon);
    std::string name;
    if (!self || !ParseJSONStringArgument(inJSON, name)) return XPLMReturnString("null");

    XPLMDataRef dataref = self->FindDataRefCached(name);
    if (!dataref) return XPLMReturnString("null");

    const XPLMDataTypeID types = XPLMGetDataRefTypes(dataref);
    double value = 0.0;
    if (types & xplmType_Float) {
        value = XPLMGetDataf(dataref);
    } else if (types & xplmType_Double) {
        value = XPLMGetDatad(dataref);
    } else if (types & xplmType_Int) {
        value = XPLMGetDatai(dataref);
    } else {
        return XPLMReturnString("null");
    }

    if (!std::isfinite(value)) return XPLMReturnString("null");
    char response[64] = {};
    std::snprintf(response, sizeof(response), "%.12g", value);
    return XPLMReturnString(response);
}

const char* EFBPlugin::SetDatarefCallback(XPLMAvionicsID /*inAvionicsID*/, const char* inJSON, void* inRefcon) {
    EFBPlugin* self = static_cast<EFBPlugin*>(inRefcon);
    std::string name;
    double value = 0.0;
    if (!self || !ParseJSONStringField(inJSON, "name", name) ||
        !ParseJSONNumberField(inJSON, "value", value)) {
        return XPLMReturnString("false");
    }

    XPLMDataRef dataref = self->FindDataRefCached(name);
    if (!dataref || !XPLMCanWriteDataRef(dataref)) return XPLMReturnString("false");

    const XPLMDataTypeID types = XPLMGetDataRefTypes(dataref);
    if (types & xplmType_Float) {
        XPLMSetDataf(dataref, static_cast<float>(value));
    } else if (types & xplmType_Double) {
        XPLMSetDatad(dataref, value);
    } else if (types & xplmType_Int) {
        XPLMSetDatai(dataref, static_cast<int>(value));
    } else {
        return XPLMReturnString("false");
    }
    return XPLMReturnString("true");
}
