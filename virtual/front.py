#!/usr/bin/env python3
"""Panel emuTHEA1200: wybor gry, podglad ekranu, sterowanie i telemetria w przegladarce.

    python3 virtual/front.py            # potem http://127.0.0.1:8612
    USB=/sciezka/do/pendrive python3 virtual/front.py

Wymaga tego samego co virtual/test.sh: setup.sh, Xvfb, xdotool, imagemagick.
"""
import glob, html, http.server, json, os, re, shutil, signal, subprocess, tempfile, threading, time

V = os.path.dirname(os.path.abspath(__file__))
USB = os.environ.get("USB") or f"/run/media/{os.environ.get('USER', '')}/HYBRIDOS64"
PORT = int(os.environ.get("PORT", "8612"))
DISP = ":" + os.environ.get("TEST_DISPLAY", "96")
KEYS = {"up": "Up", "down": "Down", "left": "Left", "right": "Right", "ok": "Return", "back": "Escape"}
lock = threading.Lock()
run = None  # slownik z aktualnym uruchomieniem


def games():
    out = []
    for d in ("Demos", "Games", "ADF"):
        for p in sorted(glob.glob(os.path.join(glob.escape(USB), d, "*"))):
            if p.lower().endswith((".adf", ".hdf")):
                out.append(p)
    return out


def stop():
    global run
    if not run:
        return
    for p in (run["app"], run["x"]):
        if p.poll() is None:
            try:
                os.killpg(p.pid, signal.SIGTERM)
            except ProcessLookupError:
                pass
            p.wait(timeout=10)
    shutil.rmtree(run["tmp"], ignore_errors=True)
    run = None


def start(game, mode):
    global run
    stop()
    for old in glob.glob("/dev/shm/theafront.*"):  # po przerwanym starcie
        shutil.rmtree(old, ignore_errors=True)
    if not os.path.isfile(os.path.join(USB, "HybridOS", "carousel", "launcher")):
        raise FileNotFoundError("brak HybridOS/carousel/launcher na pendrivie")
    # /dev/shm, bo 32-bitowe programy pod QEMU nie czytaja katalogow z ext4/btrfs
    tmp = tempfile.mkdtemp(prefix="theafront.", dir="/dev/shm")
    usb = os.path.join(tmp, "usb")
    hy = os.path.join(usb, "HybridOS")
    os.makedirs(os.path.join(usb, "Games"))
    os.makedirs(hy)
    for name in ("carousel", "lib_armhf", "boot", "amiberry_lite_mali_armhf"):
        src = os.path.join(USB, "HybridOS", name)
        if os.path.exists(src):
            (shutil.copytree if os.path.isdir(src) else shutil.copy)(src, os.path.join(hy, name))
    for name in ("game_profiles.tsv", "db_overrides.tsv"):
        src = os.path.join(USB, "HybridOS", name)
        if os.path.isfile(src):
            shutil.copy(src, hy)
    for name, text in (("emu_mode.txt", mode), ("setup_done.txt", "1")):
        with open(os.path.join(hy, name), "w") as f:
            f.write(text + "\n")
    shutil.copy(game, os.path.join(usb, "Games"))
    cfg = os.path.splitext(game)[0] + ".cfg"
    if os.path.isfile(cfg):
        shutil.copy(cfg, os.path.join(usb, "Games"))
    log = os.path.join(tmp, "carousel.log")
    x = subprocess.Popen(["Xvfb", DISP, "-screen", "0", "1280x720x24"],
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
    time.sleep(2)
    env = dict(os.environ, DISPLAY=DISP, XAUTHORITY="/dev/null", USB=usb, VUSB=os.path.join(tmp, "work"))
    with open(log, "w") as f:
        app = subprocess.Popen(["sh", os.path.join(V, "run.sh"), "carousel"], env=env,
                               stdout=f, stderr=f, start_new_session=True)
    run = {"tmp": tmp, "x": x, "app": app, "log": log, "game": game, "mode": mode,
           "t0": time.time(), "cpu": {}}
    threading.Thread(target=press_enter, args=(run,), daemon=True).start()


def press_enter(r):
    """Karuzela ma jedna gre: po jej wczytaniu wciskamy Enter."""
    for _ in range(90):
        time.sleep(1)
        if r is not run:
            return
        if "Razem wczytano" in read(r["log"]):
            time.sleep(4)
            key("ok")
            return


def xdo(*args):
    subprocess.run(["xdotool", *args], env=dict(os.environ, DISPLAY=DISP), timeout=10)


def key(name):
    if name == "click":
        xdo("mousedown", "1")
        time.sleep(0.3)
        xdo("mouseup", "1")
    elif name in KEYS:
        xdo("mousemove", "5", "5") if name == "ok" else None
        xdo("keydown", KEYS[name])
        time.sleep(0.15)
        xdo("keyup", KEYS[name])


def read(path):
    try:
        with open(path, errors="replace") as f:
            return f.read()
    except OSError:
        return ""


def processes(r):
    """CPU% i RAM procesow z tej sesji (gospodarz z QEMU, nie konsola)."""
    tick, page, now = os.sysconf("SC_CLK_TCK"), os.sysconf("SC_PAGE_SIZE"), time.time()
    cpu = rss = 0
    seen = {}
    for d in glob.glob("/proc/[0-9]*"):
        try:
            cmd = read(d + "/cmdline")
            if "qemu-arm" not in cmd or not ("amiberry" in cmd or "launcher" in cmd):
                continue
            f = read(d + "/stat").rsplit(")", 1)[1].split()
            used = (int(f[11]) + int(f[12])) / tick
            rss += int(f[21]) * page
        except (IndexError, ValueError):
            continue
        seen[d] = (now, used)
        if d in r["cpu"]:
            t, u = r["cpu"][d]
            cpu += max(0, used - u) / max(0.1, now - t) * 100
    r["cpu"] = seen
    return round(cpu), round(rss / 1048576)


def last(pattern, text, default="-"):
    m = re.findall(pattern, text)
    return m[-1] if m else default


def telemetry():
    if not run:
        return {"stan": "zatrzymany"}
    car = read(run["log"])
    hy = os.path.join(run["tmp"], "work", "HybridOS")
    emu = read(os.path.join(hy, "amiberry_full.log" if run["mode"] == "full" else "amiberry_last.log"))
    cpu, ram = processes(run)
    m = re.search(r"amiberry rc=(-?\d+)", car)
    if m:
        state = f"emulator zakonczony, kod {m.group(1)}"
    elif "launch:" in car:
        state = "emulator dziala"
    elif run["app"].poll() is not None:
        state = "blad startu"
    else:
        state = "start karuzeli"
    bad = [l for l in emu.splitlines()
           if re.search(r"halted|Segmentation|B-Trap|Illegal|Failed|ERROR", l)]
    return {
        "stan": state,
        "gra": os.path.basename(run["game"]),
        "emulator": run["mode"].upper(),
        "czas [s]": int(time.time() - run["t0"]),
        "CPU emulowane": last(r"CPU=(\d+)", emu),
        "FPU": last(r"FPU=(\d+)", emu),
        "JIT": last(r"JIT=([^.\n]+)\.", emu),
        "Kickstart": last(r"Known ROM '([^']+)'", emu),
        "CPU komputera [%]": cpu,
        "RAM procesow [MB]": ram,
        "bledy": bad[-5:],
        "log": (emu or car).splitlines()[-25:],
    }


PAGE = """<!doctype html><meta charset=utf-8><title>emuTHEA1200</title>
<style>body{background:#12161d;color:#e6e6e6;font:14px system-ui;margin:16px}
main{display:flex;gap:16px;flex-wrap:wrap}img{width:800px;max-width:100%;aspect-ratio:16/9;background:#000}
button,select{font:inherit;padding:6px 10px;margin:2px}pre{background:#000;padding:8px;max-width:800px;overflow:auto;font-size:12px}
td{padding:2px 10px 2px 0}#err{color:#ff7b6b}</style>
<h3>emuTHEA1200 <small>(symulacja pod QEMU, nie mierzy szybkosci konsoli)</small></h3>
<p><select id=g>__GAMES__</select><select id=m><option value=full>FULL</option><option value=stock>stock (bez obrazu)</option></select>
<button onclick="post('start',{game:+g.value,mode:m.value})">Uruchom</button><button onclick="post('stop',{})">Stop</button></p>
<main><div><img id=s><p>__KEYS__</p></div><div><table id=t></table><div id=err></div></div></main><pre id=l></pre>
<script>
const post=async(p,b)=>{const r=await fetch('/'+p,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)});if(!r.ok)alert(await r.text())}
async function tick(){try{const d=await(await fetch('/t')).json()
t.replaceChildren(...Object.entries(d).filter(([k])=>k!='log'&&k!='bledy').map(([k,v])=>{const r=document.createElement('tr')
for(const x of[k,v]){const c=document.createElement('td');c.textContent=x;r.append(c)}return r}))
err.textContent=(d.bledy||[]).join(' | ');l.textContent=(d.log||[]).join('\\n')
if(d.stan!='zatrzymany')s.src='/s?'+Date.now()}finally{setTimeout(tick,2000)}}
tick()
</script>"""


class H(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def send(self, body, kind, code=200):
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def local(self):
        # tylko ta maszyna; inna strona w przegladarce nie moze nami sterowac
        ok = self.headers.get("Host") in (f"127.0.0.1:{PORT}", f"localhost:{PORT}")
        if not ok:
            self.send(b"nie", "text/plain", 403)
        return ok

    def do_GET(self):
        if not self.local():
            return
        if self.path == "/":
            opts = "".join(f"<option value={i}>{html.escape(os.path.relpath(p, USB))}</option>"
                           for i, p in enumerate(games()))
            keys = "".join(f"<button onclick=\"post('key',{{k:'{k}'}})\">{n}</button>" for k, n in
                           (("up", "&uarr;"), ("down", "&darr;"), ("left", "&larr;"), ("right", "&rarr;"),
                            ("ok", "Enter"), ("back", "Esc"), ("click", "Klik myszy")))
            self.send(PAGE.replace("__GAMES__", opts).replace("__KEYS__", keys).encode(), "text/html; charset=utf-8")
        elif self.path == "/t":
            with lock:
                data = telemetry()
            self.send(json.dumps(data).encode(), "application/json")
        elif self.path.startswith("/s?") and run:
            png = subprocess.run(["import", "-window", "root", "png:-"], env=dict(os.environ, DISPLAY=DISP),
                                 capture_output=True, timeout=10).stdout
            self.send(png, "image/png")
        else:
            self.send(b"brak", "text/plain", 404)

    def do_POST(self):
        if not self.local():
            return
        if self.headers.get("Content-Type") != "application/json":
            return self.send(b"nie", "text/plain", 415)
        try:
            body = json.loads(self.rfile.read(int(self.headers.get("Content-Length", 0))))
            with lock:
                if self.path == "/start" and body["mode"] in ("full", "stock"):
                    start(games()[int(body["game"])], body["mode"])
                elif self.path == "/stop":
                    stop()
                elif self.path == "/key" and run:
                    key(body["k"])
        except Exception as e:  # pokaz blad w przegladarce zamiast zrywac polaczenie
            return self.send(str(e).encode(), "text/plain; charset=utf-8", 500)
        self.send(b"ok", "text/plain")


if __name__ == "__main__":
    for tool in ("Xvfb", "xdotool", "import"):
        if not shutil.which(tool):
            raise SystemExit(f"Brak programu: {tool}")
    if not os.path.isdir(os.path.join(USB, "HybridOS")):
        raise SystemExit(f"Brak {USB}/HybridOS (ustaw USB=...)")
    signal.signal(signal.SIGTERM, lambda *a: (_ for _ in ()).throw(KeyboardInterrupt()))
    srv = http.server.ThreadingHTTPServer(("127.0.0.1", PORT), H)
    print(f"Panel: http://127.0.0.1:{PORT}  (Ctrl+C konczy)")
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        stop()
