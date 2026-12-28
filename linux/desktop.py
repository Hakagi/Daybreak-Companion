"""Desktop entry point for the x86_64 AppImage."""
from pathlib import Path
from queue import Queue, Empty
import sys
from threading import Thread
import tkinter as tk
from tkinter import ttk, filedialog as fd, messagebox as msg

from discovery import discover
import report_bug
from backup import backup
from profile_export import export

BG, PANEL, INK, SOFT, MINT, GOLD = "#0b131e", "#152335", "#f6f4ed", "#b5c6da", "#92e5cf", "#f2ce91"


class Companion:
    def __init__(self, root):
        self.root = root
        root.title("Daybreak Companion   /   Linux preview 3")
        root.geometry("820x620")
        root.minsize(700, 590)
        root.configure(bg=BG)
        self.extra, self.rows, self.buttons = [], [], []
        self.queue, self.busy = Queue(), False
        self.status = tk.StringVar(value="Ready")
        self.paths = {k: tk.StringVar() for k in ("prefix", "saves", "folder", "dll")}
        style = ttk.Style()
        style.theme_use("clam")
        style.configure("TNotebook", background=BG, borderwidth=0)
        style.configure("TNotebook.Tab", background=BG, foreground=SOFT, padding=(17, 10))
        style.map("TNotebook.Tab", background=[("selected", PANEL), ("active", "#21334b")],
                  foreground=[("selected", GOLD)])
        style.configure("TButton", background="#293e56", foreground=INK, borderwidth=0, padding=(13, 9))
        style.map("TButton", background=[("active", "#385572")])
        style.configure("Gold.TButton", background=GOLD, foreground=BG)
        style.map("Gold.TButton", background=[("active", "#ffe2af")])
        header = tk.Canvas(root, bg="#101f34", height=102, highlightthickness=0)
        header.pack(fill="x")
        header.create_text(26, 24, text="N I G H T R E I G N     /     L I N U X    ·    P R E V I E W   3",
                           fill=GOLD, anchor="w", font=("Sans", 9, "bold"))
        header.create_text(25, 65, text="Daybreak Companion", fill=INK, anchor="w", font=("Serif", 25))
        def paint(event):
            x = event.width - 85
            header.delete("sky")
            for i in range(28):
                a, b = x - 130 + (i * 47 % 200), 6 + (i * 31 % 71)
                header.create_oval(a,b,a+1,b+1,outline=SOFT,tags="sky")
            for r, color in [(34, GOLD), (29, "#101f34")]:
                header.create_oval(x-r,53-r,x+r,53+r,fill=color,outline="",tags="sky")
            header.create_line(x,28,x,72,fill=GOLD,tags="sky")
            header.create_line(x-8,41,x+8,41,fill=GOLD,tags="sky")
            header.create_polygon(x-170,102,x-82,76,x-55,84,x,63,x+50,80,x+90,54,x+90,102,fill=BG,tags="sky")
        header.bind("<Configure>", paint)
        footer = tk.Frame(root, bg=BG)
        footer.pack(side="bottom", fill="x", padx=22, pady=10)
        report = ttk.Button(footer, text="Report a bug", command=self.report)
        report.pack(side="right")
        self.buttons.append(report)
        tk.Label(footer, textvariable=self.status, bg=BG, fg=MINT, anchor="w",
                 wraplength=460, justify="left").pack(side="left", fill="x", expand=True)
        self.tabs = ttk.Notebook(root)
        self.tabs.pack(fill="both", expand=True, padx=22, pady=(12, 0))
        game, saves, mod = [tk.Frame(self.tabs, bg=PANEL, padx=20, pady=12) for _ in range(3)]
        for page, title in zip((game,saves,mod), ("Steam & Proton","Save backups","MMV profile")):
            self.tabs.add(page, text=title)
        self.label(game, "Find Nightreign", True)
        self.label(game, "Checks Steam and Flatpak libraries. This preview cannot launch the game or test co-op.")
        self.pick = ttk.Combobox(game, state="readonly", width=40)
        self.pick.pack(fill="x", pady=9)
        self.pick.bind("<<ComboboxSelected>>", lambda e: self.select())
        self.field(game, "Proton prefix", "prefix")
        self.field(game, "Nightreign save folder", "saves")
        bar = self.bar(game)
        self.button(bar, "Rescan", self.scan, True)
        self.button(bar, "Add folder", self.add)
        self.button(bar, "Select game file", lambda: self.add(True))
        self.label(saves, "Back up all accounts", True)
        self.label(saves, "Close Nightreign first. Choose the Nightreign folder inside AppData/Roaming. Use a local Linux destination outside the save folder. Symlinks are refused.")
        self.field(saves, "Source folder", "saves")
        bar = self.bar(saves)
        self.button(bar, "Choose saves", lambda: self.browse("saves"))
        self.button(bar, "Create ZIP…", self.save, True)
        self.label(saves, "Checks the archive after copying. No automatic restore or deletion.")
        self.label(mod, "Export an experimental ME3 profile", True)
        self.label(mod, "MMV only. Skips extra DLLs and save overrides. Keep the exported file in place because its paths are relative.")
        self.field(mod, "Mod folder containing regulation.bin", "folder")
        self.field(mod, "Trusted Seamless Co-op DLL", "dll")
        bar = self.bar(mod)
        self.button(bar, "Choose mod", lambda: self.browse("folder"))
        self.button(bar, "Choose DLL", lambda: self.browse("dll"))
        self.button(bar, "Export new .me3…", self.write, True)
        root.protocol("WM_DELETE_WINDOW", self.close)
        self.scan()

    def label(self, page, text, heading=False):
        tk.Label(page, text=text, anchor="w", justify="left", bg=PANEL, fg=GOLD if heading else SOFT,
                 font=("Sans", 14 if heading else 10), wraplength=555).pack(fill="x", pady=4)

    def field(self, page, title, key):
        self.label(page, title)
        tk.Entry(page, textvariable=self.paths[key], state="readonly", readonlybackground=BG,
                 foreground=INK, relief="flat", width=30).pack(fill="x", ipady=6, pady=(0,4))

    def bar(self, page):
        row = tk.Frame(page, bg=PANEL)
        row.pack(fill="x", pady=12)
        return row

    def button(self, row, title, command, primary=False):
        b = ttk.Button(row, text=title, command=command, style="Gold.TButton" if primary else "TButton")
        b.pack(side="left", padx=(0,8))
        self.buttons.append(b)

    def report(self):
        def done(opened):
            self.status.set("Public GitHub form. Remove private details before submitting.")
            if not opened:
                dialog = tk.Toplevel(self.root)
                dialog.title("Copy the Linux bug report link")
                link = ttk.Entry(dialog, width=72)
                link.insert(0, report_bug.URL)
                link.configure(state="readonly")
                link.pack(padx=15, pady=15)
                link.select_range(0, "end")
                link.focus_set()
                ttk.Button(dialog, text="Copy link", command=lambda: (
                    self.root.clipboard_clear(), self.root.clipboard_append(report_bug.URL),
                    dialog.destroy())).pack(pady=(0,15))
        self.run("Opening GitHub…", report_bug.open_form, done)

    def close(self):
        if self.busy:
            self.status.set("Wait for the current operation to finish before closing.")
        else:
            self.root.destroy()

    def run(self, status, job, done):
        if self.busy:
            return
        self.busy = True
        self.status.set(status)
        for b in self.buttons:
            b.state(["disabled"])
        self.pick.configure(state="disabled")
        def worker():
            try:
                self.queue.put((job(), None))
            except Exception as exc:
                self.queue.put((None, str(exc)))
        def poll():
            try:
                value, error = self.queue.get_nowait()
            except Empty:
                self.root.after(50, poll)
                return
            self.busy = False
            for b in self.buttons:
                b.state(["!disabled"])
            self.pick.configure(state="readonly")
            if error is not None:
                self.status.set("Operation stopped. Check the selected paths.")
                msg.showerror("Daybreak Companion", error, parent=self.root)
            else:
                done(value)
        Thread(target=worker, daemon=True).start()
        self.root.after(50, poll)

    def scan(self):
        self.run("Looking for Steam libraries…", lambda: discover(Path.home(), self.extra), self.display)

    def display(self, rows):
        self.rows = rows
        self.pick.configure(values=[r["game"] for r in rows])
        self.pick.set("")
        if rows:
            self.pick.current(0)
        self.select()

    def select(self):
        i = self.pick.current()
        for key in ("prefix","saves"):
            self.paths[key].set(self.rows[i][key] if i >= 0 else "")
        self.status.set("No game found. Add a folder or select nightreign.exe." if i < 0 else
                        f"Installation {i+1} of {len(self.rows)}. " +
                        ("Save folder found." if self.paths["saves"].get() else "No saves detected. Choose them manually."))

    def add(self, file=False):
        path = fd.askopenfilename(title="Select nightreign.exe") if file else fd.askdirectory(title="Steam library or game folder")
        if path:
            self.extra.append(Path(path))
            self.scan()

    def browse(self, key):
        path = fd.askopenfilename(title="Select nrsc.dll") if key == "dll" else fd.askdirectory(mustexist=True)
        if path:
            self.paths[key].set(path)
            if key == "saves":
                self.status.set("Manual save path selected. Rescanning resets this choice.")

    def complete(self, path):
        self.status.set("Created " + path.name)
        msg.showinfo("File created", str(path), parent=self.root)

    def save(self):
        source = self.paths["saves"].get()
        if not source:
            self.status.set("Choose the Nightreign save folder first.")
            return
        dest = fd.askdirectory(title="Choose backup destination", mustexist=True)
        if dest and msg.askyesno("Game closed?", f"Create a ZIP of all accounts?\n\nFrom: {source}\nTo: {dest}", default="no"):
            self.run("Copying and checking saves…", lambda: backup(Path(source), Path(dest)), self.complete)

    def write(self):
        folder, dll = [self.paths[k].get() for k in ("folder","dll")]
        if not folder or not dll:
            self.status.set("Select a mod folder and nrsc.dll first.")
            return
        path = fd.asksaveasfilename(title="New profile outside the mod folder", defaultextension=".me3",
                                    initialfile="Daybreak-MMV.me3", confirmoverwrite=False)
        if path:
            self.run("Writing a new profile…", lambda: export(Path(folder), Path(dll), Path(path)), self.complete)


if __name__ == "__main__":
    root = tk.Tk()
    app = Companion(root)
    if "--smoke-test" in sys.argv:
        def smoke():
            if app.busy:
                root.after(100, smoke)
                return
            for index in (0,1,2):
                app.tabs.select(index)
                root.update_idletasks()
                page = app.tabs.nametowidget(app.tabs.select())
                assert page.winfo_ismapped()
                assert page.winfo_reqheight() <= page.winfo_height()
                assert page.winfo_reqwidth() <= page.winfo_width()
            print("Desktop smoke test passed", flush=True)
            root.destroy()
        root.after(300, smoke)
        root.after(10000, root.destroy)
    root.mainloop()
