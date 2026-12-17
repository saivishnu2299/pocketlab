"""Verify the actual first frame and ARM build of every project starter."""
from pathlib import Path
import hashlib
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
import pocketlab
from studio import KITS


def check_behavior(app, kit):
    flags = subprocess.check_output(['sdl2-config', '--cflags', '--libs'], text=True).split()
    binary = app.parent/(kit+'-test')
    subprocess.run(['clang', '-std=gnu11', '-Wall', '-Wextra', '-fsanitize=address,undefined',
                    '-I'+str(app), '-I'+str(ROOT/'src'), '-DTEST_'+kit.upper(),
                    ROOT/'tests/kit_test.c', ROOT/'src/ui.c', *flags, '-lm', '-o', binary],
                   check=True)
    subprocess.run([binary], cwd=app.parent, check=True)


with tempfile.TemporaryDirectory() as tmp:
    images = set()
    base = Path(tmp)
    for kit, metadata in KITS.items():
        app = pocketlab.new_app(base/kit,metadata[0],kit)
        if kit in ('timer', 'pulse', 'counter'):
            check_behavior(app, kit)
        pocketlab.build_app(app)
        digest = pocketlab.digest(app/'app')
        image = base/(kit+'.png')
        pocketlab.preview(app,image)
        assert pocketlab.digest(app/'app') == digest
        assert not (app/'data').exists()
        pixels = image.read_bytes()
        assert struct.unpack_from('>II',pixels,16) == (1024,768)
        images.add(hashlib.sha256(pixels).hexdigest())
        (ROOT/'build'/('starter-'+kit+'.png')).write_bytes(pixels)
    assert len(images) == len(KITS)
print('Five independent first frames, readiness signals and ARM builds passed.')
