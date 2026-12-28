import os
import tempfile
import time
import unittest
from pathlib import Path
from unittest.mock import patch


@unittest.skipUnless(os.getenv("DISPLAY"), "requires X11 or Xvfb")
class Desktop(unittest.TestCase):
    def test_desktop(self):
        import desktop as d
        with tempfile.TemporaryDirectory() as tmp:
            home = Path(tmp)
            saves = home / "Nightreign"
            saves.mkdir()
            (saves / "save").write_bytes(b"demo")
            folder = home / "mod"
            folder.mkdir()
            (folder / "regulation.bin").write_bytes(b"demo")
            dll = home / "nrsc.dll"
            dll.write_bytes(b"demo")
            root = d.tk.Tk()
            self.addCleanup(root.destroy)
            with patch.dict(os.environ, HOME=tmp), patch.object(d.msg,"showinfo") as info, patch.object(d.msg,"showerror") as error:
                app = d.Companion(root)
                def wait():
                    deadline = time.monotonic()+8
                    while app.busy and time.monotonic() < deadline:
                        root.update()
                        time.sleep(.02)
                    self.assertFalse(app.busy)
                    error.assert_not_called()
                wait()
                self.assertEqual(app.rows, [])
                button = next(b for b in app.buttons if b.cget("text") == "Report a bug")
                for result in (True, False):
                    with patch.object(d.report_bug, "open_form", return_value=result) as opener:
                        button.invoke()
                        wait()
                        opener.assert_called_once_with()
                dialog, = [w for w in root.winfo_children() if isinstance(w, d.tk.Toplevel)]
                self.assertEqual(dialog.winfo_children()[0].get(), d.report_bug.URL)
                dialog.destroy()
                app.paths["saves"].set(str(saves))
                with patch.object(d.fd,"askdirectory",return_value=tmp), patch.object(d.msg,"askyesno",return_value=False) as confirm:
                    app.save()
                    self.assertFalse(list(home.glob("*.zip")))
                    confirm.return_value = True
                    app.save()
                    wait()
                    self.assertEqual(len(list(home.glob("*.zip"))), 1)
                app.paths["folder"].set(str(folder))
                app.paths["dll"].set(str(dll))
                out = home / "preview.me3"
                with patch.object(d.fd,"asksaveasfilename",return_value=str(out)):
                    app.write()
                    wait()
                self.assertTrue(out.exists())
                self.assertEqual(info.call_count, 2)
