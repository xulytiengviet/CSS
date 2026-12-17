// Optional single-file build with MSVC C++/CLI and .NET Framework.
#using <System.dll>
#using <System.Drawing.dll>
#using <System.Windows.Forms.dll>
using namespace System;
using namespace System::Drawing;
using namespace System::Threading;
using namespace System::Windows::Forms;
using namespace System::Reflection;

#pragma managed(push,off)
extern "C" int __cdecl SetTyping(int);
#pragma managed(pop)

ref class Tray sealed {
    bool enabled;
    NotifyIcon^ tray;
    Icon^ blue;
    Icon^ gray;
    void Click(Object^, MouseEventArgs^ e) {
        if (e->Button == MouseButtons::Left || e->Button == MouseButtons::Right) Toggle();
    }
    void Toggle() {
        if (!SetTyping(enabled ? 0 : 1)) {
            MessageBox::Show(L"Không bật được bộ gõ trong phiên Windows này.",L"CVNSS4.0",
                             MessageBoxButtons::OK, MessageBoxIcon::Warning);
            return;
        }
        enabled=!enabled;
        tray->Icon=enabled ? blue : gray;
        tray->Text=enabled ? L"CVNSS4.0 · Bật" : L"CVNSS4.0 · Tắt";
    }
public:
    void Run() {
        Assembly^ app=Assembly::GetExecutingAssembly();
        blue=gcnew Icon(app->GetManifestResourceStream(L"on.ico"),SystemInformation::SmallIconSize);
        gray=gcnew Icon(app->GetManifestResourceStream(L"off.ico"),SystemInformation::SmallIconSize);
        tray=gcnew NotifyIcon();
        tray->Icon=gray;
        tray->Text=L"CVNSS4.0 · Tắt";
        tray->MouseClick+=gcnew MouseEventHandler(this,&Tray::Click);
        tray->Visible=true;
        try { Toggle(); Application::Run(); }
        finally {
            tray->Visible=false;
            SetTyping(0);
            delete tray;
            delete blue;
            delete gray;
        }
    }
};
[STAThreadAttribute]
int main(array<String^>^) {
    bool first=false;
    Mutex^ guard=gcnew Mutex(false,L"Local\\CVNSS4.Unicode.Tray.v1",first);
    try {
        if (first) (gcnew Tray())->Run();
    }
    finally { delete guard; }
    return 0;
}
