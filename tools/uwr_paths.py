"""uwr_paths.py (2026-12-03): where this machine keeps what uwr's tools use but the repository does not hold, so no
tracked file names a folder of one machine. Every Python tool reads it; tools\\uwr_env.cmd reads the same file for the
.cmd builds. A setting is taken from, in order:
  1. the environment (UWR_TOOLS, UWR_PYTHON, UWR_EDITOR, UW1_DATA, FFMPEG, UV_CACHE_DIR ...);
  2. <repo>\\uwr.local, untracked (gitignored): KEY=VALUE lines, '#' starts a comment, e.g. UWR_TOOLS=<folder>;
  3. the default the caller names, relative to the repository.
UWR_TOOLS, the folder of the compilers and SDKs (llvm, gcc, dxc, vulkan-sdk, dlss-sdk, sdl3, Exhume ...), defaults to
a folder 'tools' beside the repository (<repo>\\..\\tools).
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from uwr_paths import ROOT, TOOLS, setting
    python -I tools\\uwr_paths.py [NAME]     prints one setting (default UWR_TOOLS), for shell scripts
"""
import os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))   # the repository (or worktree)
LOCAL = os.path.join(ROOT, 'uwr.local')
_local = None


def local():
    """uwr.local's KEY=VALUE settings ({} when there is no file)"""
    global _local
    if _local is None:
        _local = {}
        if os.path.isfile(LOCAL):
            for line in open(LOCAL, encoding='utf-8'):
                line = line.strip()
                if line and not line.startswith('#') and '=' in line:
                    k, v = line.split('=', 1)
                    _local[k.strip()] = v.strip()
    return _local


def setting(name, default=None):
    """the environment's NAME, else uwr.local's, else default"""
    return os.environ.get(name) or local().get(name) or default


def beside(name):
    """a folder beside the repository: <repo>\\..\\name"""
    return os.path.normpath(os.path.join(ROOT, '..', name))


TOOLS = setting('UWR_TOOLS', beside('tools'))
os.environ.setdefault('UWR_TOOLS', TOOLS)   # (the .cmd files and programs these tools start see the same folder)

if __name__ == '__main__':
    n = sys.argv[1] if len(sys.argv) > 1 else 'UWR_TOOLS'
    print(TOOLS if n == 'UWR_TOOLS' else setting(n, ''))
