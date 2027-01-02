"""Run with python3 tools/test_sd.py. All writes stay in a synthetic card."""
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import cia
import from_disc
import sd_install as sd


class HomeMenuTest(unittest.TestCase):
    def test_bundled_titles(self):
        data = (cia.verify_home() / 'icon.icn').read_bytes()
        self.assertEqual(data[:4], b'SMDH')
        for i in range(16):
            entry = data[8 + i * 512:8 + (i + 1) * 512]
            fields = [entry[a:b].decode('utf-16le').rstrip('\0')
                      for a, b in [(0, 128), (128, 384), (384, 512)]]
            self.assertEqual(fields, ['Mario Kart Double Dash!!', 'Mario Kart Double Dash!!', 'Epic'])

    def test_missing_banner_stops_packaging(self):
        icon = (cia.BUNDLED_HOME / 'icon.icn').read_bytes()
        with TemporaryDirectory() as tmp, patch.object(cia, 'BUNDLED_HOME', Path(tmp)):
            (Path(tmp) / 'icon.icn').write_bytes(icon)
            with self.assertRaisesRegex(ValueError, 'banner.bnr'):
                cia.package(Path(tmp) / 'unused.elf', Path(tmp) / 'output.cia')

    def test_damaged_default_fails_before_packaging(self):
        with TemporaryDirectory() as tmp, patch.object(cia, 'BUNDLED_HOME', Path(tmp)):
            (Path(tmp) / 'icon.icn').write_bytes(b'corrupt')
            with self.assertRaisesRegex(ValueError, 'Damaged'):
                cia.verify_home()


class TexturePackTest(unittest.TestCase):
    def test_bundled_pack(self):
        parser = argparse.ArgumentParser()
        from_disc.build_options(parser)
        pack = parser.parse_args([]).pack
        self.assertEqual(pack, from_disc.ROOT / 'resources/textures.pak')
        self.assertEqual(sd.digest(pack), sd.PACK_SHA)
        self.assertIsNone(parser.parse_args(['--no-pack']).pack)
        self.assertEqual(parser.parse_args(['--pack', 'alternate.pak']).pack, Path('alternate.pak'))


class WriteTest(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.base = Path(temp.name).resolve()
        self.card = self.base / 'SD'
        self.backup = self.base / 'backup'
        (self.card / 'Nintendo 3DS').mkdir(parents=True)
        self.items = []
        for i, name in enumerate(['3ds/mkdd/assets/file', 'cias/build.cia', '3ds/mkdd/whole.3dsx']):
            p = self.base / str(i)
            p.write_text('new' + str(i))
            self.items.append((p, Path(name), sd.digest(p)))
        self.old = self.card / self.items[0][1]
        self.old.parent.mkdir(parents=True)
        self.old.write_text('old')
        self.save = self.card / '3ds/mkdd/saves/progress'
        self.save.parent.mkdir()
        self.save.write_text('keep')

    def write(self):
        with patch.object(sd, 'plan', return_value=self.items):
            sd.install(None, None, self.card, self.backup)

    def test_update_and_repeat(self):
        self.write()
        self.assertEqual((self.backup / self.items[0][1]).read_text(), 'old')
        self.write()
        for src, rel, _ in self.items:
            self.assertEqual(src.read_bytes(), (self.card / rel).read_bytes())
        self.assertEqual(self.save.read_text(), 'keep')

    def test_invalid_target(self):
        with self.assertRaises(ValueError):
            sd.card_root(self.base)
        with self.assertRaises(ValueError):
            sd.safe_path(self.card, Path('../escape'))

    def test_redirect(self):
        try:
            (self.card / 'cias').symlink_to(self.base, target_is_directory=True)
        except OSError as exc:
            self.skipTest(str(exc))
        with self.assertRaises(ValueError):
            self.write()
        self.assertEqual(self.old.read_text(), 'old')

    def test_bad_copy(self):
        self.items[2][0].write_bytes(b'invalid')
        with self.assertRaises(OSError):
            self.write()
        self.assertEqual(self.old.read_text(), 'old')
        self.assertFalse((self.card / self.items[1][1]).exists())

    def test_failed_replace(self):
        replace = sd.os.replace
        def fail_once(src, dst):
            if dst.name == 'whole.3dsx':
                raise OSError('test interruption')
            replace(src, dst)
        with patch.object(sd.os, 'replace', side_effect=fail_once), self.assertRaises(OSError):
            self.write()
        self.assertEqual(self.old.read_text(), 'old')
        self.assertFalse((self.card / self.items[1][1]).exists())
        self.assertEqual(self.save.read_text(), 'keep')


if __name__ == '__main__':
    unittest.main()
