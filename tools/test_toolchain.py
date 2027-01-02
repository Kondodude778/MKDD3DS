"""Test the preflight against synthetic SDK and package files."""
import gzip
from hashlib import sha256
import os
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import check_toolchain as tc


class ToolchainTest(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        pins = {'compiler': '15.2.0'}
        for key, path in (
            ('libctru', 'lib/libctru.a'), ('libcitro3d', 'lib/libcitro3d.a'),
            ('gpu_header', 'include/3ds/gpu/gpu.h'), ('os_header', 'include/3ds/os.h')
        ):
            dest = self.root / 'libctru' / path
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(key.encode())
            pins[key] = sha256(dest.read_bytes()).hexdigest()
        self.tool = self.root / '3dsxtool.exe'
        self.tool.write_bytes(b'host executable')
        self.db = self.root / 'msys2/var/lib/pacman/local' / ('3dstools-' + tc.TOOLS)
        self.db.mkdir(parents=True)
        self.desc = self.db / 'desc'
        self.desc.write_text('%NAME%\n3dstools\n\n%VERSION%\n' + tc.TOOLS + '\n')
        with gzip.open(self.db / 'mtree', 'wt') as manifest:
            manifest.write('./tools/bin/3dsxtool.exe sha256digest='
                           + sha256(self.tool.read_bytes()).hexdigest() + '\n')
        self.reports = {
            'arm-none-eabi-gcc': 'arm-none-eabi-gcc (devkitARM) 15.2.0',
            'arm-none-eabi-g++': 'arm-none-eabi-g++ (devkitARM) 15.2.0',
            'picasso': 'picasso 2.7.2 - Built on Jan 23 2024',
        }
        for mock in (patch.dict(os.environ, DEVKITPRO=str(self.root)),
                     patch.object(tc, 'SDK', pins),
                     patch.object(tc.shutil, 'which', side_effect=self.which),
                     patch.object(tc.subprocess, 'run', side_effect=self.run_tool)):
            mock.start()
            self.addCleanup(mock.stop)

    def which(self, name):
        return self.tool if name == '3dsxtool' else self.root / name

    def run_tool(self, args, **kwargs):
        return tc.subprocess.CompletedProcess(args, 0, self.reports[Path(args[0]).name])

    def test_host_package(self):
        tc.check_toolchain()

    def test_wrong_package(self):
        self.desc.write_text('%VERSION%\n1.2.0-1\n')
        with self.assertRaisesRegex(SystemExit, '3dsxtool .*found 1.2.0-1'):
            tc.check_toolchain()

    def test_wrong_tool_on_path(self):
        self.tool.write_bytes(b'other executable')
        with self.assertRaisesRegex(SystemExit, 'file differs'):
            tc.check_toolchain()

    def test_multiple_failures(self):
        self.reports['arm-none-eabi-gcc'] = 'arm-none-eabi-gcc (devkitARM) 14.2.0'
        self.reports['arm-none-eabi-g++'] = 'arm-none-eabi-g++ (GCC) 15.2.0'
        self.reports['picasso'] = 'picasso 2.7.20'
        (self.root / 'libctru/lib/libctru.a').unlink()
        (self.root / 'libctru/lib/libcitro3d.a').write_bytes(b'changed')
        with self.assertRaises(SystemExit) as failure:
            tc.check_toolchain()
        for name in ('14.2.0', 'arm-none-eabi-g++', '2.7.20', 'libctru', 'Citro3D'):
            self.assertIn(name, str(failure.exception))


if __name__ == '__main__':
    unittest.main()
