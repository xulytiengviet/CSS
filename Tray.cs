using System;
using System.Drawing;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows.Forms;

[assembly: AssemblyTitle("CVNSS4.0")]
[assembly: AssemblyDescription("Bộ gõ CVNSS4.0 Unicode")]
[assembly: AssemblyVersion("1.0.0.0")]

internal static class Tray
{
    [DllImport("CvnssCore.dll", ExactSpelling=true, CallingConvention=CallingConvention.Cdecl)]
    [DefaultDllImportSearchPaths(DllImportSearchPath.ApplicationDirectory | DllImportSearchPath.System32)]
    private static extern int SetTyping(int enable);

    [STAThread]
    private static void Main()
    {
        bool first;
        using (var guard = new Mutex(false, @"Local\CVNSS4.Unicode.Tray.v1", out first))
        {
            if (!first) return;
            try { Run(); }
            catch (Exception ex) {
                MessageBox.Show("Không mở được bộ gõ. Hãy giải nén cả hai tệp vào cùng thư mục.\n" +
                    ex.Message, "CVNSS4.0", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }
    }

    private static void Run()
    {
        var app = Assembly.GetExecutingAssembly();
        using (var blue = app.GetManifestResourceStream("on.ico"))
        using (var gray = app.GetManifestResourceStream("off.ico"))
        using (var on = new Icon(blue, SystemInformation.SmallIconSize))
        using (var off = new Icon(gray, SystemInformation.SmallIconSize))
        using (var tray = new NotifyIcon())
        {
            bool enabled = false;
            Action toggle = delegate {
                if (SetTyping(enabled ? 0 : 1) == 0) {
                    MessageBox.Show("Không bật được bộ gõ trong phiên Windows này.", "CVNSS4.0",
                        MessageBoxButtons.OK, MessageBoxIcon.Warning);
                    return;
                }
                enabled = !enabled;
                tray.Icon = enabled ? on : off;
                tray.Text = enabled ? "CVNSS4.0 · Bật" : "CVNSS4.0 · Tắt";
            };
            tray.MouseClick += delegate(object sender, MouseEventArgs e) {
                if (e.Button == MouseButtons.Left || e.Button == MouseButtons.Right) toggle();
            };
            tray.Icon = off;
            tray.Text = "CVNSS4.0 · Tắt";
            tray.Visible = true;
            try { toggle(); Application.Run(); }
            finally {
                tray.Visible = false;
                if (enabled) SetTyping(0);
            }
        }
    }
}
