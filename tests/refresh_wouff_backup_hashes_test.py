import importlib.util
import pathlib
import tempfile
import unittest

script = pathlib.Path(__file__).resolve().parents[1] / "next/overlay/installer/v4/refresh_wouff_backup_hashes.py"
spec = importlib.util.spec_from_file_location("refresh", script)
refresh = importlib.util.module_from_spec(spec)
spec.loader.exec_module(refresh)

def row(version, dll, setup="b"*64):
    return f"{version}\t27499314\t{dll}\t{setup}\t12345\n".encode()

class RefreshTests(unittest.TestCase):
    def setUp(self):
        self.base = b"before\n" + refresh.BEGIN + b"    '" + b"a"*64 + b"'\n" + refresh.END + b"after\n"
        self.header = b"WOUFF_UPDATES_V1\n"

    def test_union_and_deterministic(self):
        public = self.header + row("DEV-36-105", "c"*64)
        dev = public + row("DEV-36-106", "d"*64)
        output = refresh.refresh(self.base, public, dev)
        self.assertIn(b"a"*64,output);self.assertIn(b"c"*64,output);self.assertIn(b"d"*64,output)
        self.assertEqual(output,refresh.refresh(output,public,dev))
        self.assertTrue(output.startswith(b"before\n") and output.endswith(b"after\n"))

    def test_crlf_source_preserved(self):
        base = self.base.replace(b'\n', b'\r\n')
        manifest = self.header + row('DEV-36-105', 'c'*64)
        output = refresh.refresh(base, manifest, manifest)
        self.assertNotIn(b'\n', output.replace(b'\r\n', b''))
        self.assertTrue(output.startswith(b'before\r\n') and output.endswith(b'after\r\n'))

    def test_numeric_build_rollover(self):
        old = self.header + row("DEV-36-105", "c"*64)
        self.assertEqual(refresh.next_build_id(old, old), "DEV-37-1")
        refresh.validate_next_build("DEV-37-1", old, old)
        new = old + row("DEV-37-1", "d"*64)
        self.assertEqual(refresh.next_build_id(old, new), "DEV-37-2")
        boundary = new + row("DEV-37-99", "e"*64)
        self.assertEqual(refresh.next_build_id(old, boundary), "DEV-38-1")
        refresh.validate_next_build("DEV-38-1", old, boundary)
        for rejected in ("DEV-37-100", "DEV-36-106", "DEV-38-2", "DEV-38-0"):
            with self.assertRaises(ValueError):
                refresh.validate_next_build(rejected, old, boundary)
        # Existing legacy rows remain supported by the hash generator.
        self.assertIn(b"c"*64, refresh.refresh(self.base, old, boundary))

    def test_invalid_refused(self):
        for bad in [b"invalid",self.header+b"DEV-36-105\t1\tbad\tbad\t3\n",self.header+row("bogus","c"*64)]:
            with self.assertRaises(ValueError):
                refresh.refresh(self.base,bad,self.header)
        with self.assertRaises(ValueError):
            refresh.refresh(self.base,self.header+row("DEV-36-105","c"*64),self.header+row("DEV-36-105","d"*64))

if __name__ == "__main__":
    unittest.main()
