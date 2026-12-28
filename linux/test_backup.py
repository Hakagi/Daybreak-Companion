import os
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
from zipfile import ZipFile

if __package__:
    from . import backup as module
else:
    import backup as module


class BackupTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.source = self.root / 'Nightreign'
        self.save = self.source / '123' / 'NR0000.db2'
        self.save.parent.mkdir(parents=True)
        self.save.write_bytes(b'hello')
        self.out = self.root / 'local data' / 'Backups'

    def test_contents_permissions_and_repeated_runs(self):
        (self.source / 'other.ini').write_bytes(b'foo')
        archive = module.backup(self.source, self.out)
        self.assertNotEqual(archive, module.backup(self.source, self.out))
        self.assertEqual(archive.stat().st_mode & 0o077, 0)
        with ZipFile(archive) as z:
            self.assertEqual(z.read('Nightreign/123/NR0000.db2'), b'hello')
            self.assertEqual(z.read('Nightreign/other.ini'), b'foo')
            self.assertIsNone(z.testzip())

    def test_empty_recursive_and_wrong_folder(self):
        self.save.unlink()
        for src, dst in [(self.source, self.out), (self.source, self.source),
                         (self.source, self.source / 'nested'), (self.root, self.out)]:
            with self.assertRaises(ValueError):
                module.backup(src, dst)
        self.assertFalse((self.source / 'nested').exists())
        self.assertEqual(list(self.out.iterdir()), [])

    def test_symlink_in_save_tree_and_fifo(self):
        evil = self.source / 'zzz'
        evil.symlink_to(self.root)
        with self.assertRaises(ValueError):
            module.backup(self.source, self.out)
        evil.unlink()
        os.mkfifo(evil)
        with self.assertRaises(ValueError):
            module.backup(self.source, self.out)
        self.assertEqual(list(self.out.iterdir()), [])

    def test_path_symlink(self):
        alias = self.root / 'link'
        alias.symlink_to(self.root)
        with self.assertRaises(OSError):
            module.backup(alias / 'Nightreign', self.out)
        with self.assertRaises(OSError):
            module.backup(self.source, alias / 'Backups')
        self.assertFalse((self.root / 'Backups').exists())

    def test_collision_does_not_replace_old_archive(self):
        with patch.object(module, 'datetime') as dt, patch.object(module.secrets, 'token_hex', return_value='same'):
            dt.now.return_value.strftime.return_value = 'today'
            original = module.backup(self.source, self.out)
            self.save.write_bytes(b'new')
            with self.assertRaises(FileExistsError):
                module.backup(self.source, self.out)
        self.assertEqual(list(self.out.iterdir()), [original])
        with ZipFile(original) as z:
            self.assertEqual(z.read('Nightreign/123/NR0000.db2'), b'hello')

    def test_changed_save_discards_partial(self):
        with patch.object(module.shutil, 'copyfileobj', side_effect=lambda *a, **kw: self.save.write_bytes(b'changed')):
            with self.assertRaises(OSError):
                module.backup(self.source, self.out)
        self.assertEqual(list(self.out.iterdir()), [])


if __name__ == '__main__':
    unittest.main()
