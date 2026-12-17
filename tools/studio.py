"""Foreground creation session. Only known starter IDs can travel from Brick to host."""
import base64
from contextlib import contextmanager
from pathlib import Path
import re
from shlex import quote
import struct
import subprocess
import tempfile
import time
import uuid

from usb_deploy import Brick, REMOTE, CONTROL, RESERVED, USBError, check_id
from native_build import setup

ROOT = Path(__file__).resolve().parents[1]
KITS = {
    'pulse': ('Pulse', 'Music', 'Build a beat in sixteen steps.', 'A toggles a note. X plays. Y changes tempo.', 'FF7253'),
    'orbit': ('Orbit', 'Arcade', 'Thread a ship through moving gates.', 'Tap A to thrust and retry.', '76EECF'),
    'canvas': ('Afterglow', 'Visuals', 'Draw with ribbons of light.', 'D-pad bends. A changes color. X reshapes. Y holds.', 'C69FFF'),
    'timer': ('Focus', 'Timer', 'Make time for one thing.', 'A starts or pauses. D-pad adjusts. X resets.', '94EBCD'),
    'counter': ('Counter', 'Utility', 'Keep a running tally.', 'A adds. X subtracts. B saves and exits.', 'FF8451'),
}


def starter(kit, title):
    _, category, description, controls, accent = KITS[kit]
    path = ROOT / 'templates/kits'
    code = (path / 'runtime.c').read_text().replace('/* PROJECT */', (path / (kit + '.c')).read_text())
    if kit != 'counter':
        code = code.replace('count.txt', 'state.txt')
    return code.replace('My app', title), dict(name=title, description=description, controls=controls,
           ready='file', preview=kit, category=category, accent=accent, needs='Offline', version='1.0')


def inventory(brick):
    listing = brick.remote(f'cd {REMOTE}\nfor d in apps/* data/*; do test ! -e "$d" || echo "$d"; done')
    return {line.rsplit('/', 1)[-1].casefold() for line in listing.splitlines()}


def project_path(folder, name, taken):
    stem = re.sub('[^a-z0-9]+', '-', name.lower()).strip('-')[:42].rstrip('-')
    if not stem or not stem[0].isalpha():
        stem = 'my-' + (stem or 'app')
    for n in range(1, 10000):
        candidate = stem if n == 1 else f'{stem}-{n}'
        path = folder / candidate
        if candidate not in RESERVED | taken and not path.exists() and not path.is_symlink():
            return path
    raise ValueError('Choose another project name.')


class Session:
    def __init__(self, brick):
        self.brick = brick
        self.token = uuid.uuid4().hex
        self.path = CONTROL + '/studio'

    def show(self, stage, app='studio'):
        # This file is a short lease. The shell also expires it on cable loss.
        body = quote(f'{self.token} {stage} {app}')
        tmp = self.path + '-' + self.token
        self.brick.remote(f'printf "%s\\n" {body} > {tmp}\nmv {tmp} {self.path}')

    def close(self):
        self.brick.remote(f'if grep -qs "^{self.token} " {self.path}; then rm -f {self.path}; fi')

    def choice(self):
        path = CONTROL + '/create'
        result = self.brick.remote(f'if test -f {path}; then head -c 100 {path}; fi').split()
        if not result or result[0] != self.token:
            return None
        selection = result[1] if len(result) == 2 and result[1] in KITS else None
        # Each selection consumes its token. A second tap before the picker
        # sees the busy lease must never queue another build.
        if selection:
            self.token = uuid.uuid4().hex
            self.show('building', selection)
        self.brick.remote(f'if grep -qs "^{result[0]} " {path}; then rm -f {path}; fi')
        return selection


@contextmanager
def progress(brick):
    session = Session(brick)
    try:
        yield session
    except (ValueError, OSError, RuntimeError, subprocess.CalledProcessError):
        try:
            session.show('failed')
            time.sleep(2)
        except USBError:
            pass
        raise
    finally:
        try:
            session.close()
        except USBError:
            pass


def send(session, app, build, fresh=False):
    brick = session.brick
    session.show('building', app.name)
    build(app, serial=brick.serial)
    if fresh and app.name in inventory(brick):
        raise ValueError('An app with this ID appeared during creation. The new source is retained locally.')
    session.show('sending', app.name)
    brick.deploy(app, progress=session.show, fresh=fresh)


def create(session, name, kit, new, build):
    folder = project_path(ROOT / 'miniapps', name, inventory(session.brick))
    if folder.parent.is_symlink() or not folder.parent.resolve().is_relative_to(ROOT):
        raise ValueError('The miniapps directory must be inside this checkout.')
    title = name
    if folder.name.endswith(tuple(str(i) for i in range(10))) and name == KITS[kit][0]:
        title += ' ' + folder.name.split('-')[-1]
    app = new(folder, title, kit)
    send(session, app, build, fresh=True)
    print(f'Edit {app.relative_to(ROOT)}/app.c. To send changes automatically, run ./pocketlab watch {app.relative_to(ROOT)} --usb', flush=True)


def studio(serial, new, build, name=None, kit='pulse'):
    brick = Brick(serial)
    if int(brick.status()['version'].split('.')[0]) < 2:
        raise ValueError('Update PocketLAB on the Brick first.')
    setup(serial)
    with progress(brick) as session:
        if name is not None:
            if not name.strip():raise ValueError("Choose a nonempty project name.")
            return create(session, name, kit, new, build)
        session.show('ready')
        brick.request('studio')
        print('Studio ready. Pick a starter and press A. START reopens the picker from the library. Ctrl-C disconnects Studio.', flush=True)
        heartbeat = time.monotonic() + 10
        while True:
            if time.monotonic() >= heartbeat:
                session.show('ready')
                heartbeat = time.monotonic() + 10
            selection = session.choice()
            if selection:
                try:
                    create(session, KITS[selection][0], selection, new, build)
                except (ValueError, subprocess.CalledProcessError, OSError) as error:
                    print(f'Creation stopped. {error}', flush=True)
                    session.show('failed')
                    time.sleep(3)
                heartbeat = 0
            time.sleep(.3)


def history(brick, app, revision=None):
    app = check_id(app)
    root = REMOTE + '/apps'
    prefix = f'.backup-{app}-'
    # Older hand-installed packages can have backups without a verification manifest.
    listing = brick.remote(f'cd {root}\nfor d in {prefix}*; do '
                           'test ! -s "$d/.pocketlab-sha256" || echo "$d"; done')
    revisions = [line[len(prefix):] for line in listing.splitlines() if re.fullmatch(prefix+'[0-9a-f]{32}', line)]
    if revision is None:
        print('\n'.join(revisions) or 'No retained versions with a checksum manifest.')
        return
    if revision not in revisions:
        raise ValueError('Use a full revision from history for this project.')
    token = uuid.uuid4().hex
    stage = f'{root}/.incoming-{app}-{token}'
    source = f'{root}/{prefix}{revision}'
    brick.remote(f'test ! -e {stage}\ncd {source}\nsha256sum -c .pocketlab-sha256\n'
                 f'cp -R {source} {stage}\ncd {stage}\nsha256sum -c .pocketlab-sha256\n'
                 f'printf %s {token} > .verified', timeout=180)
    print(brick.request('install', app, token=token)['message'])


def confirm_capture(brick, state):
    current = brick.status()
    if not current.get('capture') or current['instance'] != state['instance']:
        raise USBError('Development capture ended before export finished.')


def capture(brick, target):
    from render import png_from_bmp
    if target.exists() or target.is_symlink() or target.suffix.lower() != '.png':
        raise ValueError('Provide a new .png file path.')
    state = brick.status()
    if not state.get('capture'):
        raise ValueError('Enable Development capture in PocketLAB settings for this session.')
    data = brick.remote('pan=$(cat /sys/class/graphics/fb0/pan)\n'
                        'case "$pan" in 0,0) y=0;; 0,768) y=768;; *) exit 1;; esac\n'
                        'dd if=/dev/fb0 bs=4096 skip=$y count=768 2>/dev/null | base64')
    raw = base64.b64decode(data)
    confirm_capture(brick, state)
    if len(raw) != 1024*768*4:
        raise USBError('No complete display frame from this PocketLAB session.')
    header = struct.pack('<2sI4xIIiiHH24x', b'BM', 54+len(raw), 54, 40, 1024, 768, 1, 32)
    with tempfile.TemporaryDirectory() as tmp:
        source = Path(tmp)/'frame.bmp'
        source.write_bytes(header + b''.join(raw[i:i+4096] for i in range(len(raw)-4096, -1, -4096)))
        target.parent.mkdir(parents=True, exist_ok=True)
        png_from_bmp(source, target, exclusive=True)
    print(target)


def trace(brick, app, target):
    app = check_id(app)
    state = brick.status()
    if not state.get('capture'):
        raise ValueError('Enable Development capture, run the starter and exit it first.')
    body = brick.remote(f'head -c 16384 {REMOTE}/data/{app}/frames.csv')
    confirm_capture(brick, state)
    if not re.fullmatch(r'time_ms,buttons\n(?:[0-9]+,[0-9]+\n){1,600}', body):
        raise ValueError('No valid trace for this app.')
    target.parent.mkdir(parents=True, exist_ok=True)
    with target.open('x') as output:
        output.write(body)
    print(target)
