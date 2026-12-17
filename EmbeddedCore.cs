using System;
using System.ComponentModel;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography;

// The .NET Framework resource contains a native DLL. Let Windows load it by
// absolute path, with only System32 in the dependency search path.
internal sealed class EmbeddedCore : IDisposable
{
    private const string ResourceName = "CvnssCore.dll";
    private const uint LoadLibrarySearchSystem32 = 0x00000800;

    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern IntPtr LoadLibraryExW(string path, IntPtr file, uint flags);

    [DllImport("kernel32.dll", ExactSpelling = true, SetLastError = true)]
    private static extern IntPtr GetProcAddress(IntPtr module, string name);

    [DllImport("kernel32.dll", ExactSpelling = true)]
    private static extern bool FreeLibrary(IntPtr module);

    [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
    internal delegate int SetTypingHandler(int enable);

    private IntPtr module;
    internal readonly SetTypingHandler SetTyping;

    private static string Digest(Stream stream)
    {
        using (var sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", "");
    }

    private static IntPtr LoadCore()
    {
        string local = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (String.IsNullOrEmpty(local) || !Path.IsPathRooted(local))
            throw new IOException("Không tìm thấy thư mục dữ liệu cục bộ của Windows.");

        using (Stream source = Assembly.GetExecutingAssembly().GetManifestResourceStream(ResourceName))
        {
            if (source == null) throw new InvalidDataException("Thiếu lõi bộ gõ trong EXE.");
            string expected = Digest(source);
            string folder = Path.Combine(local, "CVNSS4", expected);
            string path = Path.Combine(folder, ResourceName);
            Directory.CreateDirectory(folder);
            if (!File.Exists(path))
            {
                // Publish a complete copy even if another session starts at the same time.
                string temp = Path.Combine(folder, Path.GetRandomFileName());
                using (var file = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                {
                    source.Position = 0;
                    source.CopyTo(file);
                }
                try { File.Move(temp, path); }
                catch (IOException) { if (!File.Exists(path)) throw; }
                finally { if (File.Exists(temp)) File.Delete(temp); }
            }
            // Keep the verified file locked against writes and deletion until it is loaded.
            using (var file = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read))
            {
                if (file.Length != source.Length || Digest(file) != expected)
                    throw new InvalidDataException("Bản sao lõi bộ gõ không khớp. Hãy đóng bộ gõ, xóa tệp sau rồi mở lại EXE.\n" + path);
                IntPtr handle = LoadLibraryExW(path, IntPtr.Zero, LoadLibrarySearchSystem32);
                if (handle == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error());
                return handle;
            }
        }
    }

    internal EmbeddedCore()
    {
        module = LoadCore();
        try
        {
            IntPtr proc = GetProcAddress(module, "SetTyping");
            if (proc == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error());
            SetTyping = (SetTypingHandler)Marshal.GetDelegateForFunctionPointer(proc, typeof(SetTypingHandler));
        }
        catch { Dispose(); throw; }
    }

    public void Dispose()
    {
        if (module == IntPtr.Zero) return;
        FreeLibrary(module);
        module = IntPtr.Zero;
    }
}
