param([Parameter(Mandatory=$true)][string]$Dll)
$ErrorActionPreference = 'Stop'
Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
public static class PluginCheck {
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern IntPtr LoadLibraryW(string path);
    [DllImport("kernel32.dll", CharSet=CharSet.Ansi, ExactSpelling=true)]
    static extern IntPtr GetProcAddress(IntPtr module, string name);
    [DllImport("kernel32.dll")] static extern bool FreeLibrary(IntPtr module);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    delegate bool Load(IntPtr skse);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    delegate bool Query(IntPtr skse, IntPtr info);
    static void Require(bool value, string text) { if (!value) throw new Exception(text); }
    static int Pack(int major, int minor, int build) { return (major << 24) | (minor << 16) | (build << 4); }
    public static string Run(string path) {
        IntPtr module = LoadLibraryW(path);
        if (module == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error());
        IntPtr fake = Marshal.AllocHGlobal(64);
        IntPtr info = Marshal.AllocHGlobal(24);
        try {
            for (int i=0;i<64;i++) Marshal.WriteByte(fake,i,0);
            var version = GetProcAddress(module,"SKSEPlugin_Version");
            var loadPtr = GetProcAddress(module,"SKSEPlugin_Load");
            var queryPtr = GetProcAddress(module,"SKSEPlugin_Query");
            Require(version != IntPtr.Zero && loadPtr != IntPtr.Zero && queryPtr != IntPtr.Zero,"Missing export");
            Require(Marshal.ReadInt32(version,0)==1,"Unexpected metadata version");
            Require(Marshal.ReadInt32(version,4)==Pack(0,3,3),"Unexpected plugin version");
            Require(Marshal.PtrToStringAnsi(IntPtr.Add(version,8))=="FaceGenTintPassFix","Wrong plugin name");
            Require((Marshal.ReadInt32(version,0x304)&1)==1,"Wrong struct compatibility");
            Require((Marshal.ReadInt32(version,0x308)&1)==1,"Address Library flag missing");
            Require((Marshal.ReadInt32(version,0x304)&2)==2,"Address Library v5 capability missing");
            for(int i=0;i<16;i++) Require(Marshal.ReadInt32(version,0x30c+i*4)==0,"Unexpected metadata allowlist entry");
            var query = (Query)Marshal.GetDelegateForFunctionPointer(queryPtr,typeof(Query));
            Marshal.WriteInt32(fake,4,Pack(1,5,97));
            Require(query(fake,info),"Query failed");
            Require(Marshal.ReadInt32(info,0)==1,"Wrong Query info version");
            Require(Marshal.PtrToStringAnsi(Marshal.ReadIntPtr(info,8))=="FaceGenTintPassFix","Wrong Query name");
            Require(Marshal.ReadInt32(info,16)==Pack(0,3,3),"Wrong Query version");
            Marshal.WriteInt32(fake,4,Pack(1,6,1170));
            Require(query(fake,info),"AE Query failed");
            foreach(var runtime in new[]{
                Pack(1,5,3),Pack(1,5,16),Pack(1,5,23),Pack(1,5,39),Pack(1,5,50),
                Pack(1,5,53),Pack(1,5,62),Pack(1,5,73),Pack(1,5,80),Pack(1,5,97),
                Pack(1,6,317),Pack(1,6,318),Pack(1,6,323),Pack(1,6,342),Pack(1,6,353),
                Pack(1,6,629),Pack(1,6,640),Pack(1,6,659),Pack(1,6,1130),Pack(1,6,1170),
                Pack(1,6,1179),Pack(1,7,99),Pack(1,7,104)}) {
                Marshal.WriteInt32(fake,4,runtime);
                Require(query(fake,info),"Supported runtime Query rejected: "+runtime);
            }
            Require(!query(IntPtr.Zero,info),"Null Query interface accepted");
            Require(!query(fake,IntPtr.Zero),"Null info accepted");
            var load = (Load)Marshal.GetDelegateForFunctionPointer(loadPtr,typeof(Load));
            Require(!load(IntPtr.Zero),"Null interface accepted");
            foreach(var runtime in new[]{Pack(1,4,15),Pack(1,6,678),Pack(1,7,105),Pack(1,8,0),Pack(1,9,32),Pack(0,0,0)}) {
                Marshal.WriteInt32(fake,4,runtime);
                Require(!query(fake,info),"Query accepted unsupported runtime");
                Require(!load(fake),"Unsupported runtime accepted");
            }
            Marshal.WriteInt32(fake,4,Pack(1,6,1170));
            Marshal.WriteInt32(fake,12,1);
            Require(!query(fake,info),"Editor Query accepted");
            Require(!load(fake),"Editor accepted");
            return "PASS: Windows DLL load, three SKSE exports, 0.3.3 metadata, Address Library v5 flags, 23 runtime Queries, null/editor/unsupported-runtime rejection. Supported-runtime game initialization and rendering were NOT executed.";
        } finally {
            Marshal.FreeHGlobal(fake); Marshal.FreeHGlobal(info); FreeLibrary(module);
        }
    }
}
'@
[PluginCheck]::Run((Resolve-Path -LiteralPath $Dll).Path)





