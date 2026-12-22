"""Does creating and removing instances freeze the process when the machine starves it of CPU? (Windows)

COPIES of the plug-in tests share one logical core; each run creates and destroys processors. A run counts as frozen when the
loader lock of its process belongs to a thread that no longer exists, that is, one killed while Windows was detaching it: from
then on every thread that starts or ends in the process waits for ever. juce::ThreadPool did this (500 ms, then
TerminateThread) until v0.4: 18 runs of 283; BackgroundWorker (v0.5): none of 967.

usage: v05_freeze.py [--exe spectrair_plugin_tests.exe] [--copies 20] [--seconds 60] [--core N]
"""
from __future__ import annotations

import argparse
import ctypes as C
import os
import subprocess
import time
from ctypes import wintypes as W
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TEST = "[algorithm]"  # three processors, one after the other
kernel, ntdll = C.WinDLL("kernel32", use_last_error=True), C.WinDLL("ntdll")
kernel.OpenProcess.restype = kernel.GetCurrentProcess.restype = kernel.CreateToolhelp32Snapshot.restype = W.HANDLE


class ProcessInfo(C.Structure):
    _fields_ = [(n, C.c_void_p) for n in ("status", "peb", "affinity", "priority", "pid", "parent")]


class ThreadEntry(C.Structure):
    _fields_ = [("size", W.DWORD), ("usage", W.DWORD), ("tid", W.DWORD), ("pid", W.DWORD), ("base", W.LONG), ("delta", W.LONG), ("flags", W.DWORD)]


def threads_of(pid: int) -> set[int]:
    snap, entry, out = kernel.CreateToolhelp32Snapshot(4, 0), ThreadEntry(), set()
    entry.size = C.sizeof(entry)
    ok = kernel.Thread32First(W.HANDLE(snap), C.byref(entry))
    while ok:
        if entry.pid == pid:
            out.add(entry.tid)
        ok = kernel.Thread32Next(W.HANDLE(snap), C.byref(entry))
    kernel.CloseHandle(W.HANDLE(snap))
    return out


def lock_is_orphan(pid: int) -> bool:
    """PEB.LoaderLock -> RTL_CRITICAL_SECTION.OwningThread is set, and that thread is gone (64-bit processes)."""
    handle = kernel.OpenProcess(0x0410, False, pid)  # query information, read memory
    if not handle:
        return False
    try:
        info = ProcessInfo()
        if ntdll.NtQueryInformationProcess(W.HANDLE(handle), 0, C.byref(info), C.sizeof(info), None) != 0 or not info.peb:
            return False

        def pointer(address: int) -> int:
            value = C.c_uint64()
            ok = kernel.ReadProcessMemory(W.HANDLE(handle), C.c_void_p(address), C.byref(value), 8, None)
            return value.value if ok else 0

        section = pointer(info.peb + 0x110)
        owner = pointer(section + 16) if section else 0
        return owner != 0 and owner not in threads_of(pid)
    finally:
        kernel.CloseHandle(W.HANDLE(handle))


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=str(ROOT / "build" / "release" / "Tests" / "spectrair_plugin_tests.exe"))
    ap.add_argument("--copies", type=int, default=20)
    ap.add_argument("--seconds", type=float, default=60.0)
    ap.add_argument("--core", type=int, default=(os.cpu_count() or 1) - 1)
    a = ap.parse_args()

    def pin(mask: int) -> None:
        kernel.SetProcessAffinityMask(W.HANDLE(kernel.GetCurrentProcess()), C.c_size_t(mask))

    def start():
        pin(1 << a.core)  # the child inherits it
        try:
            return subprocess.Popen([a.exe, TEST], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL), time.time()
        finally:
            pin((1 << (os.cpu_count() or 1)) - 1)

    t0, running, ended, failed, frozen, late = time.time(), [], 0, 0, 0, 0
    while time.time() - t0 < a.seconds or running:
        while time.time() - t0 < a.seconds and len(running) < a.copies:
            running.append(start())
        time.sleep(0.2)
        keep = []
        for process, since in running:
            if process.poll() is not None:
                ended, failed = ended + 1, failed + (process.returncode != 0)
            elif time.time() - since > 25 and lock_is_orphan(process.pid) and process.poll() is None:
                process.kill()
                frozen += 1
            elif time.time() - t0 > a.seconds + 120:
                process.kill()
                late += 1
            else:
                keep.append((process, since))
        running = keep
    print(f"{ended + frozen + late} runs: {ended} ended ({failed} with errors), {frozen} frozen, {late} too slow to tell")


if __name__ == "__main__":
    main()
