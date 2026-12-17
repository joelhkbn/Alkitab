using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
public static class BibleUi {
 public delegate bool Callback(IntPtr hwnd, IntPtr data);
 [DllImport("user32.dll")] static extern bool EnumWindows(Callback callback, IntPtr lParam);
 [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr root, Callback callback, IntPtr lParam);
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint pid);
 [DllImport("user32.dll")] public static extern int GetDlgCtrlID(IntPtr hwnd);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassNameW(IntPtr hwnd, StringBuilder b, int capacity);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr SendMessageTimeoutW(IntPtr w,uint msg,IntPtr a,StringBuilder b,uint flags,uint timeout,out IntPtr result);
 [DllImport("user32.dll",CharSet=CharSet.Unicode,EntryPoint="SendMessageTimeoutW")] static extern IntPtr SendNumeric(IntPtr w,uint msg,IntPtr a,IntPtr b,uint flags,uint timeout,out IntPtr result);
 public static IntPtr[] Top(uint wanted) { var result=new List<IntPtr>(); EnumWindows((w,_)=>{ uint pid; GetWindowThreadProcessId(w,out pid); if(pid==wanted)result.Add(w); return true;},IntPtr.Zero); return result.ToArray(); }
 public static IntPtr[] Kids(IntPtr parent) { var result=new List<IntPtr>(); EnumChildWindows(parent,(w,_)=>{result.Add(w);return true;},IntPtr.Zero); return result.ToArray(); }
 public static string Text(IntPtr w){var b=new StringBuilder(16384);IntPtr result;SendMessageTimeoutW(w,13,(IntPtr)b.Capacity,b,2,1600,out result);return b.ToString();}
 public static string Kind(IntPtr w){var b=new StringBuilder(80);GetClassNameW(w,b,b.Capacity);return b.ToString();}
 public static void SetText(IntPtr w,string txt){IntPtr result; if(SendMessageTimeoutW(w,12,IntPtr.Zero,new StringBuilder(txt),2,2200,out result)==IntPtr.Zero) throw new Exception("SetText timed out"); }
 public static int Send(IntPtr w,uint message,int wp,IntPtr lp){IntPtr result;if(SendNumeric(w,message,(IntPtr)wp,lp,2,2200,out result)==IntPtr.Zero)throw new Exception("Message timed out");return result.ToInt32();}
}
