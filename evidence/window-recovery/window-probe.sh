#!/usr/bin/env bash
set -euo pipefail
python3 - "$@" <<'PY'
import ctypes as c
from pathlib import Path
import os
import re
import subprocess as sp
import sys
import time

case, dest, launch, *prefix = sys.argv[1:]
root = Path(dest).resolve()
root.mkdir(parents=True, exist_ok=False)
project = root / 'project'
for path in (root / 'home', root / 'config', root / 'cache', root / 'state', root / 'data', root / 'runtime', root / 'tmp', project / 'nested' / 'opened', project / 'nested' / 'switched'):
    path.mkdir(parents=True, mode=0o700)
(project / 'top.sv').write_text('module top; endmodule\n')
(project / 'top.f').write_text('top.sv\n')
value = os.environ.copy()
for key, folder in {'HOME':'home','XDG_CONFIG_HOME':'config','XDG_DATA_HOME':'data','XDG_STATE_HOME':'state','XDG_CACHE_HOME':'cache','XDG_RUNTIME_DIR':'runtime','TMPDIR':'tmp'}.items():
    value[key] = str(root / folder)
value.update(QT_QPA_PLATFORM='xcb', VEDIT_STARTUP_TRACE='1', VEDIT_DEBUG='1', VEDIT_NO_ENV_AUTOCAPTURE='1', LANG='C.UTF-8', LC_ALL='C.UTF-8')
product_log = root / 'product.log'

X = c.CDLL('libX11.so.6')
T = c.CDLL('libXtst.so.6')
X.XOpenDisplay.argtypes = [c.c_char_p]; X.XOpenDisplay.restype = c.c_void_p
X.XSetInputFocus.argtypes = [c.c_void_p, c.c_ulong, c.c_int, c.c_ulong]
X.XRaiseWindow.argtypes = [c.c_void_p, c.c_ulong]
X.XFlush.argtypes = [c.c_void_p]
X.XStringToKeysym.argtypes = [c.c_char_p]; X.XStringToKeysym.restype = c.c_ulong
X.XKeysymToKeycode.argtypes = [c.c_void_p, c.c_ulong]; X.XKeysymToKeycode.restype = c.c_uint
T.XTestFakeKeyEvent.argtypes = [c.c_void_p, c.c_uint, c.c_int, c.c_ulong]
x = X.XOpenDisplay(None)
assert x

def command(*args):
    return sp.check_output(args, text=True, stderr=sp.DEVNULL)

def windows(needle):
    result = {}
    for line in command('xwininfo', '-root', '-tree').splitlines():
        match = re.search(r'\b(0x[0-9a-f]+) "([^"]*)"', line)
        if not match or not needle(match[2]):
            continue
        try:
            if 'Map State: IsViewable' in command('xwininfo', '-id', match[1]):
                result[match[1]] = match[2]
        except sp.CalledProcessError:
            pass
    return result

def workbenches():
    return windows(lambda name: name.startswith('VEdit — '))

def wait_for(probe, what, timeout=9):
    until = time.monotonic() + timeout
    while time.monotonic() < until:
        result = probe()
        if result:
            return result
        time.sleep(0.1)
    raise RuntimeError(what)

def focus(window):
    X.XRaiseWindow(x, int(window, 16))
    X.XSetInputFocus(x, int(window, 16), 2, 0)
    X.XFlush(x)
    time.sleep(0.07)

def keys(*names):
    codes = [X.XKeysymToKeycode(x, X.XStringToKeysym(name.encode())) for name in names]
    assert all(codes), names
    for code in codes:
        T.XTestFakeKeyEvent(x, code, 1, 0)
    for code in reversed(codes):
        T.XTestFakeKeyEvent(x, code, 0, 0)
    X.XFlush(x)
    time.sleep(0.065)

def menu(parent, index):
    focus(parent)
    keys('Alt_L', 'f')
    keys('Home')
    for _ in range(index):
        keys('Down')

def close(window):
    focus(window)
    keys('Control_L', 'q')
    wait_for(lambda: window not in workbenches(), 'Main window did not close')

def capture(label):
    sp.run(['ffmpeg','-nostdin','-hide_banner','-loglevel','error','-f','x11grab','-video_size','1440x900','-i',os.environ['DISPLAY'],'-frames:v','1','-threads','1',str(root / f'{label}.png')], check=True)

def start(*extra, log):
    with log.open('w') as output:
        return sp.Popen([launch, *prefix, '--state-dir', str(root / 'state'), *extra], env=value, stdout=output, stderr=sp.STDOUT)

def new_child(parent, index, target, *, dialog=False, recent=False, timeout=9):
    before = workbenches()
    menu(parent, index)
    keys('Right' if recent else 'Return')
    if recent:
        keys('Home'); keys('Return')
    if dialog:
        chooser = wait_for(lambda: windows(lambda name: name == 'Open Folder'), 'Folder chooser never mapped')
        focus(next(iter(chooser)))
        keys('Control_L', 'a')
        for char in target:
            keys({'/':'slash'}.get(char, char))
        keys('Return')
    children = wait_for(lambda: {k:v for k,v in workbenches().items() if k not in before}, f'No viewable child for {target}', timeout)
    child, title = next(iter(children.items()))
    assert parent in workbenches(), 'Parent window disappeared'
    pid_record = command('xprop','-id',child,'_NET_WM_PID').strip()
    pid = int(pid_record.rsplit('=', 1)[1])
    argv = (Path('/proc') / str(pid) / 'cmdline').read_bytes().split(b'\0')
    if not target:
        assert 'no project' in title and b'--project' not in argv, (title, argv)
    else:
        expected = str(project / target).encode()
        assert b'--project' in argv and argv[argv.index(b'--project') + 1] == expected and title.endswith(Path(target).name), (title, argv)
    action = {1:'New Window', 3:'Open Folder', 4:'Recent Folders', 5:'Switch Project'}[index]
    print(f'{action}: parent viewable; child viewable, title={title!r}, {pid_record}, requested project={target!r}', flush=True)
    close(child)

if case == 'restore':
    seed = start(str(project / 'top.f'), log=root / 'seed.log')
    prompt = wait_for(lambda: windows(lambda name: name == 'Import Filelist?'), 'Explicit open did not ask first')
    focus(next(iter(prompt))); keys('Escape')
    parent = next(iter(wait_for(workbenches, 'Seed main window did not map')))
    close(parent); assert seed.wait(timeout=8) == 0
    print('Interactive .f import prompt responded to Escape; saved as text.', flush=True)
    parent_process = start(log=product_log)
    read_ui = wait_for(lambda: workbenches() or windows(lambda name: name == 'Import Filelist?'), 'Relaunch has no observably mapped window')
    print(f'Relaunch mapped: {read_ui}', flush=True)
    if not workbenches():
        transient = next(iter(read_ui))
        print(command('xprop','-id',transient,'WM_TRANSIENT_FOR').strip(), flush=True)
        focus(transient); keys('Escape')
        parent = next(iter(wait_for(workbenches, 'Baseline workbench did not map after dismissal')))
        close(parent); assert parent_process.wait(timeout=8) == 0
        sys.exit(3)
    assert not windows(lambda name: name == 'Import Filelist?')
    parent = next(iter(read_ui))
    assert read_ui[parent].endswith('top.f'), read_ui
    new_child(parent, 1, '')
else:
    parent_process = start('--project', str(project), log=product_log)
    parent = next(iter(wait_for(workbenches, 'Operational project parent did not map')))
    print(f'Parent visible: {workbenches()[parent]}', flush=True)
    try:
        if case == 'failure':
            menu(parent, 1)
            keys('Return')
            failure = 'Could not open a new window: The new instance exited during startup.'
            wait_for(lambda: failure in product_log.read_text(), 'Expected a user-facing launch error')
            assert list(workbenches()) == [parent], workbenches()
            capture('observed-error')
            print(f'Parent stays viewable; no child mapped; {failure}', flush=True)
        else:
            new_child(parent, 1, '')
        if case == 'matrix':
            new_child(parent, 3, 'nested/opened', dialog=True)
            new_child(parent, 5, 'nested/switched', dialog=True)
            new_child(parent, 4, 'nested/switched', recent=True)
    except RuntimeError:
        capture('failure')
        close(parent); assert parent_process.wait(timeout=8) == 0
        raise
close(parent)
assert parent_process.wait(timeout=8) == 0
print('Parent close exited 0.', flush=True)
PY
