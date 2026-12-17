#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "composer.h"

namespace {
HHOOK keyboard, mouse;
HWND lastFocus;
DWORD lastTime;
cvss::Composer composer;
constexpr ULONG_PTR ownEvent=0x43565334, lastEvent=ownEvent+1;
unsigned pending;
bool sending;
constexpr UINT capacity=128;
INPUT queued[capacity];
UINT waiting;
HWND target();
HWND receiving;
DWORD sentAt;
bool inFlight() {
    if (GetTickCount()-sentAt>500) pending=0;
    return sending || pending!=0;
}
UINT transmit(INPUT* inputs,UINT count) {
    // Some input drivers re-enter this hook while SendInput is still delivering
    // a replacement. Finish the entire suffix before submitting a second batch.
    if (sending) {
        if (waiting+count>capacity || receiving!=target()) return 0;
        for (UINT i=0;i<count;++i) queued[waiting++]=inputs[i];
        return count;
    }
    sending=true;
    receiving=target();
    UINT sent=0;
    INPUT follow[capacity];
    for (int round=0;round<8;++round) {
        inputs[count-1].ki.dwExtraInfo=lastEvent;
        ++pending;
        sentAt=GetTickCount();
        UINT done=SendInput(count,inputs,sizeof(INPUT));
        if (!round) sent=done;
        if (done!=count) {
            if (pending) --pending;
            break;
        }
        if (!waiting || !receiving || target()!=receiving) break;
        count=waiting;
        for (UINT i=0;i<count;++i) follow[i]=queued[i];
        SecureZeroMemory(queued,waiting*sizeof(INPUT));
        waiting=0;
        inputs=follow;
    }
    if (waiting) {
        SecureZeroMemory(queued,waiting*sizeof(INPUT));
        waiting=0;
    }
    sending=false;
    return sent;
}
void clear() {
    SecureZeroMemory(&composer,sizeof composer);
    lastFocus=nullptr;
    lastTime=0;
}
bool down(int vk) { return (GetAsyncKeyState(vk)&0x8000)!=0; }

HWND target() {
    GUITHREADINFO info{};
    info.cbSize=sizeof info;
    if (!GetGUIThreadInfo(0,&info) || !info.hwndFocus ||
        (info.flags & (GUI_INMENUMODE|GUI_SYSTEMMENUMODE|GUI_POPUPMENUMODE|GUI_INMOVESIZE)))
        return nullptr;
    HWND hwnd=info.hwndFocus;
    wchar_t cls[128]{};
    if (!GetClassNameW(hwnd,cls,128)) return nullptr;
    // ES_PASSWORD overlaps unrelated styles on custom windows.
    if (GetWindowLongPtrW(hwnd,GWL_STYLE)&ES_PASSWORD) {
        CharUpperBuffW(cls,lstrlenW(cls));
        if (wcsstr(cls,L"EDIT")) return nullptr;
    }
    return hwnd;
}

UINT sendEdit(const cvss::Edit& change,HWND focus) {
    INPUT inputs[4*cvss::MaxText]{};
    UINT count=0;
    auto push=[&](WORD key, WORD value, DWORD flags) {
        INPUT &evt=inputs[count++];
        evt.type=INPUT_KEYBOARD;
        evt.ki.wVk=key;
        evt.ki.wScan=value;
        evt.ki.dwFlags=flags;
        evt.ki.dwExtraInfo=ownEvent;
    };
    for(int i=0;i<change.erase;++i) {
        push(VK_BACK,0x0e,0);
        push(VK_BACK,0x0e,KEYEVENTF_KEYUP);
    }
    for(int i=0;i<change.insert.len;++i) {
        WORD c=change.insert.data[i];
        push(0,c,KEYEVENTF_UNICODE);
        push(0,c,KEYEVENTF_UNICODE|KEYEVENTF_KEYUP);
    }
    if (!count) return 1;
    if (focus!=target()) return 0;
    UINT sent=transmit(inputs,count);
    if (sent!=count) clear();
    return sent;
}

LRESULT CALLBACK onKey(int code,WPARAM msg,LPARAM value) {
    auto pass=[&](){return CallNextHookEx(nullptr,code,msg,value);};
    if(code!=HC_ACTION) return pass();
    const auto& key=*reinterpret_cast<const KBDLLHOOKSTRUCT*>(value);
    if (key.flags & LLKHF_INJECTED) {
        if (key.dwExtraInfo==lastEvent) {
            if (pending) --pending;
        } else if (key.dwExtraInfo!=ownEvent) clear();
        return pass();
    }
    if (msg!=WM_KEYDOWN && msg!=WM_SYSKEYDOWN) return pass();
    DWORD vk=key.vkCode;
    if(vk==VK_SHIFT || vk==VK_LSHIFT || vk==VK_RSHIFT) return pass();
    bool back=vk==VK_BACK;
    if (msg==WM_SYSKEYDOWN ||
        down(VK_CONTROL) || down(VK_MENU) || down(VK_LWIN) || down(VK_RWIN) ||
        (back && down(VK_SHIFT))) {
        clear();
        return pass();
    }
    // A burst of hardware events can already be queued ahead of the preceding
    // SendInput batch. Keep the next delimiter behind that replacement.
    if (!back && (vk<'A' || vk>'Z')) {
        clear();
        if (inFlight() && (vk==VK_SPACE || vk==VK_RETURN || vk==VK_TAB ||
            (vk>=VK_OEM_1 && vk<=VK_OEM_3) || (vk>=VK_OEM_4 && vk<=VK_OEM_7))) {
            INPUT pair[2]{};
            for (int i=0;i<2;++i) {
                pair[i].type=INPUT_KEYBOARD;
                pair[i].ki.wVk=WORD(vk);
                pair[i].ki.wScan=WORD(key.scanCode);
                pair[i].ki.dwExtraInfo=ownEvent;
                pair[i].ki.dwFlags=(i?KEYEVENTF_KEYUP:0) |
                    (key.flags & LLKHF_EXTENDED ? KEYEVENTF_EXTENDEDKEY:0);
            }
            if (transmit(pair,2)) return 1;
        }
        return pass();
    }
    HWND focus=target();
    if (!focus) { clear(); return pass(); }
    if (focus!=lastFocus || key.time-lastTime>8000) clear();
    lastFocus=focus;
    lastTime=key.time;
    bool capitals=down(VK_SHIFT) != ((GetKeyState(VK_CAPITAL)&1)!=0);
    auto delta=composer.feed(back?'\b':char(vk+(capitals?0:32)));
    if (delta.pass && (!inFlight() || (delta.erase==0 && delta.insert.len==0))) return pass();
    if (sendEdit(delta,focus)) return 1;
    clear();
    return pass();
}

LRESULT CALLBACK onMouse(int code,WPARAM msg,LPARAM value) {
    if (code==HC_ACTION && msg!=WM_MOUSEMOVE) clear();
    return CallNextHookEx(nullptr,code,msg,value);
}
} // namespace

// Called only on the WinForms message-loop thread. No background workers.
extern "C" __declspec(dllexport) int __cdecl SetTyping(int enable) {
    if(!enable) {
        if (keyboard) UnhookWindowsHookEx(keyboard);
        if (mouse) UnhookWindowsHookEx(mouse);
        keyboard=mouse=nullptr;
        pending=0;
        clear();
        return 1;
    }
    if(keyboard) return 1;
    HMODULE self=nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&keyboard),&self)) return 0;
    mouse=SetWindowsHookExW(WH_MOUSE_LL,onMouse,self,0);
    if (!mouse) return 0;
    keyboard=SetWindowsHookExW(WH_KEYBOARD_LL,onKey,self,0);
    if (!keyboard) { SetTyping(0); return 0; }
    return 1;
}
