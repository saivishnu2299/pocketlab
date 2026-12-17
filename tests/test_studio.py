"""Run offline. Exercise the local session protocol without opening a connection."""
from pathlib import Path
import base64
import contextlib
import io
import json
import os
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
import studio
import pocketlab
from usb_deploy import Brick, USBError


def local_command(script, **kwargs):
    return subprocess.check_output(['sh', '-ec', script], text=True, stderr=subprocess.PIPE, **kwargs)


class StudioTests(unittest.TestCase):
    def test_controls(self):
        with tempfile.TemporaryDirectory() as tmp:
            subprocess.run([ROOT/'build/library-test',tmp], cwd=ROOT, check=True,
                           env=dict(os.environ,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy'))

    def test_fresh_id_respects_projects_installations_and_data(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            (root/'pulse').mkdir()
            self.assertEqual(studio.project_path(root,'Pulse',{'pulse-2'}).name,'pulse-3')
            for name in ('123','..','ESP32','Starfall','Art','Updates','Control','hello','A'*90):
                project=studio.project_path(root,name,set())
                studio.check_id(project.name)
                self.assertEqual(project.parent,root)
            for unsafe in ('../foo','bad id','control','starfall'):
                with self.assertRaises(ValueError):studio.check_id(unsafe)

    def test_inventory_reserves_data_files_and_case_variants(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(studio, 'REMOTE', tmp):
            root = Path(tmp)
            (root/'apps/Pulse').mkdir(parents=True)
            (root/'data').mkdir()
            (root/'data/pulse-2').write_text('keep')
            brick = Mock()
            brick.remote.side_effect = local_command
            self.assertEqual(studio.project_path(root, 'Pulse', studio.inventory(brick)).name, 'pulse-3')

    def test_reserved_legacy_id_can_be_remixed_without_copying_data(self):
        with tempfile.TemporaryDirectory() as tmp, contextlib.redirect_stdout(io.StringIO()):
            root = Path(tmp)
            source = pocketlab.new_app(root/'old')
            source = source.rename(root/'art')
            (source/'data').mkdir()
            (source/'data/save').write_text('keep')
            dest = root/'new-id'
            with self.assertRaises(ValueError):
                pocketlab.validate_app(source)
            with patch.object(sys, 'argv', ['pocketlab','remix',str(source),str(dest)]):
                pocketlab.main()
            self.assertEqual(json.loads((dest/'app.json').read_text())['name'], 'New Id')
            self.assertIn('#define APP_TITLE "New Id"', (dest/'app.c').read_text())
            self.assertFalse((dest/'data').exists())
            self.assertEqual((source/'data/save').read_text(), 'keep')

    def test_session_accepts_only_current_starters(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(studio,'CONTROL',tmp):
            brick=Mock()
            brick.remote.side_effect=lambda command:subprocess.check_output(['sh','-ec',command],text=True)
            s=studio.Session(brick)
            s.show('ready')
            p=Path(tmp)/'create'
            for invalid in ('stale pulse',s.token+' ../evil',s.token+' timer extra',s.token+' foo'):
                p.write_text(invalid)
                self.assertIsNone(s.choice())
            old = s.token
            p.write_text(old+' pulse')
            self.assertEqual(s.choice(),'pulse')
            self.assertNotEqual(s.token,old)
            p.write_text(old+' pulse')
            s.show('ready')
            self.assertIsNone(s.choice())
            other=studio.Session(brick)
            other.show('ready')
            s.close()
            self.assertTrue((Path(tmp)/'studio').exists())
            other.close()
            self.assertFalse((Path(tmp)/'studio').exists())

    def test_oversized_manifest_cannot_hide_readiness_from_library(self):
        with tempfile.TemporaryDirectory() as tmp, contextlib.redirect_stdout(io.StringIO()):
            project = pocketlab.new_app(Path(tmp)/'ready')
            manifest = project/'app.json'
            manifest.write_text(' '*4096 + manifest.read_text())
            with self.assertRaisesRegex(ValueError,'4095'):
                pocketlab.validate_app(project)

    def test_frame_export_and_consent(self):
        with tempfile.TemporaryDirectory() as tmp:
            out=Path(tmp)/'shot.png'
            brick=Mock()
            brick.status.return_value={'capture':False}
            with self.assertRaises(ValueError):studio.capture(brick,out)
            brick.remote.assert_not_called()
            brick.status.return_value={'capture':True,'instance':'unit-test'}
            brick.remote.return_value=base64.b64encode(b'\0'*(1024*768*4))
            studio.capture(brick,out)
            self.assertEqual(out.read_bytes()[:8],b'\x89PNG\r\n\x1a\n')
            with self.assertRaises(ValueError):studio.capture(brick,out)

    def test_creation_race_leaves_local_source(self):
        s=Mock()
        with patch.object(studio,'inventory',return_value={'pulse'}), self.assertRaises(ValueError):
            studio.send(s,Path('pulse'),Mock(),fresh=True)
        s.brick.deploy.assert_not_called()

    def test_fresh_deploy_stops_if_data_appears_during_upload(self):
        with tempfile.TemporaryDirectory() as tmp, patch('usb_deploy.REMOTE', tmp):
            brick = Brick.__new__(Brick)
            brick.status = Mock()
            brick.request = Mock()
            saved = Path(tmp)/'data/pulse'
            brick.upload = Mock(side_effect=lambda *a, **kw: saved.mkdir(parents=True))
            brick.remote = local_command
            with self.assertRaises(subprocess.CalledProcessError):
                brick.deploy(Path('pulse'), fresh=True)
            brick.request.assert_not_called()
            self.assertTrue(saved.is_dir())

    def test_failed_transfer_does_not_request_an_install_or_reserve_data(self):
        with tempfile.TemporaryDirectory() as tmp, patch('usb_deploy.REMOTE', tmp):
            brick = Brick.__new__(Brick)
            brick.status = Mock()
            brick.request = Mock()
            brick.remote = Mock()
            brick.upload = Mock(side_effect=USBError('lost connection'))
            with self.assertRaisesRegex(USBError, 'lost connection'):
                brick.deploy(Path('pulse'), fresh=True)
            brick.remote.assert_not_called()
            brick.request.assert_not_called()

    def test_watch_retries_interrupted_transfer_without_edit(self):
        project = Path('demo')
        with patch.object(pocketlab, 'Brick') as transport, patch.object(pocketlab, 'build_app'), \
                patch.object(pocketlab, 'app_fingerprint', return_value=('source',)), \
                patch('pocketlab.time.sleep'), contextlib.redirect_stdout(io.StringIO()):
            transport.return_value.deploy.side_effect = [USBError('unplugged'), KeyboardInterrupt]
            with self.assertRaises(KeyboardInterrupt):
                pocketlab.watch_app(project, None)
            self.assertEqual(transport.return_value.deploy.call_count, 2)

    def test_export_stops_if_consent_ends_or_session_changes(self):
        with tempfile.TemporaryDirectory() as tmp:
            for command in ('capture', 'trace'):
                for capture, instance in [(False,'first'), (True,'next')]:
                    brick = Mock()
                    brick.status.side_effect = [dict(capture=True,instance='first'),
                                                dict(capture=capture,instance=instance)]
                    brick.remote.return_value = '' if command == 'capture' else 'time_ms,buttons\n10,0\n'
                    target = Path(tmp)/'out.png'
                    with self.assertRaisesRegex(USBError,'capture ended'):
                        if command == 'capture':
                            studio.capture(brick, target)
                        else:
                            studio.trace(brick, 'pulse', target)
                    self.assertFalse(target.exists())

    def test_history_only_offers_verified_packages_and_restore_checks_bytes(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(studio, 'REMOTE', tmp):
            root = Path(tmp)/'apps'
            revision = 'b'*32
            legacy = root/('.backup-demo-'+'a'*32)
            legacy.mkdir(parents=True)
            backup = root/('.backup-demo-'+revision)
            backup.mkdir()
            (backup/'app').write_text('good')
            (backup/'.pocketlab-sha256').write_text(pocketlab.digest(backup/'app')+'  app\n')
            brick = Mock()
            brick.remote.side_effect = local_command
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                studio.history(brick, 'demo')
            self.assertEqual(output.getvalue().strip(), revision)
            brick.request.return_value = {'message':'restored'}
            with contextlib.redirect_stdout(io.StringIO()):
                studio.history(brick, 'demo', revision)
            token = brick.request.call_args.kwargs['token']
            staged = root/('.incoming-demo-'+token)
            self.assertEqual((staged/'.verified').read_text(), token)
            self.assertEqual((staged/'app').read_text(),'good')
            (backup/'app').write_text('damaged')
            with self.assertRaises(subprocess.CalledProcessError):
                studio.history(brick, 'demo', revision)
            brick.request.assert_called_once()

    def test_restore_rejects_unknown_token(self):
        brick=Mock()
        brick.remote.return_value='.backup-demo-'+32*'a'
        with self.assertRaises(ValueError):studio.history(brick,'demo','../wrong')
        brick.request.assert_not_called()

    def test_incremental_transfer_verifies_repairs_and_skips_private_files(self):
        import shutil
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            project = base/'src'
            project.mkdir()
            nested = project/'sounds'/'lead track.wav'
            nested.parent.mkdir()
            nested.write_bytes(b'0'*100000)
            (project/'app.json').write_text('sample')
            (project/'.env').write_text('local')
            (project/'data').mkdir()
            (project/'data'/'state').write_text('saved')
            brick = Brick.__new__(Brick)
            def remote(command,**opts):
                try:
                    return subprocess.check_output(['sh','-ec',command],stderr=subprocess.PIPE,text=True)
                except subprocess.CalledProcessError as e:
                    raise USBError('simulated shell failure') from e
            def push(action,local,dest,**opts):
                self.assertEqual(action,'push')
                if Path(local).is_dir():shutil.copytree(local,dest)
                else:shutil.copyfile(local,dest)
            brick.remote=remote
            brick.adb_run=Mock(side_effect=push)
            current=base/'current'
            brick.upload(project,str(current),'first',incremental=str(base/'empty'))
            self.assertFalse((current/'.env').exists() or (current/'data').exists())
            for damaged in (False,True):
                if damaged:(current/'sounds'/'lead track.wav').write_bytes(b'damaged')
                destination=base/str(damaged)
                brick.adb_run.reset_mock()
                brick.upload(project,str(destination),'next',incremental=str(current))
                self.assertEqual(brick.adb_run.call_count,2 if damaged else 1)
                self.assertEqual((destination/'sounds'/'lead track.wav').read_bytes(),nested.read_bytes())
                self.assertEqual((destination/'.verified').read_text(),'next')
