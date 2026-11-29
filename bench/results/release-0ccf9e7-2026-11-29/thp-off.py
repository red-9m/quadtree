#!/usr/bin/env python3
"""Exec argv[1:] with transparent huge pages disabled for the process (PR_SET_THP_DISABLE, inherited across execve)."""
import ctypes, os, sys
libc = ctypes.CDLL(None, use_errno=True)
if libc.prctl(41, 1, 0, 0, 0) != 0:  # PR_SET_THP_DISABLE
    sys.exit(f'prctl: {os.strerror(ctypes.get_errno())}')
os.execv(sys.argv[1], sys.argv[1:])
