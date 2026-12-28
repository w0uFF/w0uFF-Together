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

    def test_invalid_refused(self):
        for bad in [b"invalid",self.header+b"DEV-36-105\t1\tbad\tbad\t3\n",self.header+row("bogus","c"*64)]:
            with self.assertRaises(ValueError):
                refresh.refresh(self.base,bad,self.header)
        with self.assertRaises(ValueError):
            refresh.refresh(self.base,self.header+row("DEV-36-105","c"*64),self.header+row("DEV-36-105","d"*64))

if __name__ == "__main__":
    unittest.main()
