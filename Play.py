import ctypes as C
from pathlib import Path
import time
import tkinter as tk
from tkinter import font

HERE = Path(__file__).resolve().parent
DRAW = C.CFUNCTYPE(None, *([C.c_int] * 6), C.c_char_p)
READ = C.CFUNCTYPE(C.c_int, C.c_int)
WAIT = C.CFUNCTYPE(None, C.c_uint)
CLOCK = C.CFUNCTYPE(C.c_uint32)
WRITE = C.CFUNCTYPE(None, C.c_int, C.c_int)

def load_simulator():
    dll = C.CDLL(str(HERE / "arcade.dll"))
    dll.arcade_start.argtypes = [DRAW, READ, WAIT, CLOCK, READ, WRITE]
    dll.arcade_start.restype = None
    dll.arcade_step.argtypes = []
    dll.arcade_step.restype = None
    return dll

def main():
    dll = load_simulator()
    window = tk.Tk()
    window.title("Arduino Arcade Simulator")
    window.resizable(False, False)
    scale = 3
    canvas = tk.Canvas(window, width=128*scale, height=160*scale,
                       background="black", highlightthickness=0)
    canvas.pack()
    tk.Label(window, text="Left: D2      Space / Enter: D3      Right: D4").pack(pady=(8, 0))
    tk.Label(window, text="Both arrows: Return to menu").pack(pady=(0, 8))
    classic_colors = ("#000000", "#ffffff", "#ff0000", "#00ff00", "#0000ff", "#ffff00")
    fonts = {}
    key_pins = {"Left": 2, "space": 3, "Return": 3, "Right": 4}
    pressed = set()
    release_jobs = {}
    closed = False
    started = time.monotonic()
    score_file = HERE / "eeprom.bin"
    try:
        saved = score_file.read_bytes()[:1024]
    except OSError:
        saved = b""
    eeprom = bytearray(saved.ljust(1024, b"\xff"))

    def press(event):
        key = event.keysym
        if key in key_pins:
            if key in release_jobs:
                window.after_cancel(release_jobs.pop(key))
            pressed.add(key)

    def release(event):
        key = event.keysym
        if key in key_pins:
            def forget():
                pressed.discard(key)
                release_jobs.pop(key, None)
            if key in release_jobs:
                window.after_cancel(release_jobs.pop(key))
            release_jobs[key] = window.after(12, forget)

    def unfocus(_):
        pressed.clear()

    def close():
        nonlocal closed
        closed = True
        window.destroy()

    def discard_covered(x1, y1, x2, y2):
        # Tk gives solid rectangles a one-pixel bounding-box margin.
        for item in canvas.find_enclosed(x1-1, y1-1, x2+1, y2+1):
            if canvas.type(item) == "rectangle" and canvas.itemcget(item, "width") == "0.0":
                left, top, right, bottom = canvas.coords(item)
                if x1 <= left and y1 <= top and right <= x2 and bottom <= y2:
                    canvas.delete(item)
            else:
                left, top, right, bottom = canvas.bbox(item)
                if x1 <= left and y1 <= top and right <= x2 and bottom <= y2:
                    canvas.delete(item)

    @DRAW
    def render(kind, x, y, a, b, color, glyph):
        if closed:
            return
        if color < len(classic_colors):
            ink = classic_colors[color]
        else:
            r = ((color >> 11) & 31) * 255 // 31
            g = ((color >> 5) & 63) * 255 // 63
            blue = (color & 31) * 255 // 31
            ink = f"#{r:02x}{g:02x}{blue:02x}"
        x, y = x*scale, y*scale
        if kind == 0:
            canvas.delete("all")
            canvas.configure(background=ink)
        elif kind == 1:
            if a > 0 and b > 0 and x < 128*scale and x+a*scale > 0 and y < 160*scale and y+b*scale > 0:
                discard_covered(x, y, x+a*scale, y+b*scale)
                canvas.create_rectangle(x, y, x+a*scale, y+b*scale, fill=ink, width=0)
        elif kind == 2:
            canvas.create_rectangle(x+1, y+1, x+a*scale-1, y+b*scale-1,
                                    outline=ink, width=scale)
        elif kind == 3:
            if x == a*scale:
                for item in canvas.find_enclosed(x-scale, min(y,b*scale)-scale,
                                                 x+scale, max(y,b*scale)+scale):
                    if canvas.type(item) == "line":
                        x1, y1, x2, y2 = canvas.coords(item)
                        if x == x1 == x2 and min(y,b*scale) <= min(y1,y2) and max(y1,y2) <= max(y,b*scale):
                            canvas.delete(item)
            canvas.create_line(x, y, a*scale, b*scale, fill=ink, width=scale)
        elif kind == 4:
            r = a*scale
            canvas.create_oval(x-r, y-r, x+r, y+r, outline=ink, width=scale)
        elif kind == 5 and glyph != b" ":
            if a not in fonts:
                fonts[a] = font.Font(family="Consolas", size=-(8*scale*a))
            canvas.create_text(x, y, anchor="nw", text=glyph.decode("ascii"),
                               fill=ink, font=fonts[a])

    @READ
    def button(pin):
        return int(closed or all(key_pins[key] != pin for key in pressed))

    @WAIT
    def wait(ms):
        end = time.monotonic() + ms/1000
        while not closed:
            window.update()
            remaining = end - time.monotonic()
            if remaining <= 0 or closed:
                break
            time.sleep(min(0.005, remaining))

    @CLOCK
    def clock():
        return int((time.monotonic()-started)*1000)

    @READ
    def load(address):
        return eeprom[address]

    @WRITE
    def save(address, value):
        eeprom[address] = value
        try:
            score_file.write_bytes(eeprom)
        except OSError as error:
            print(f"Could not save virtual EEPROM: {error}")

    def tick():
        dll.arcade_step()
        if not closed:
            window.after(5, tick)

    window.bind("<KeyPress>", press)
    window.bind("<KeyRelease>", release)
    window.bind("<FocusOut>", unfocus)
    window.protocol("WM_DELETE_WINDOW", close)
    dll.arcade_start(render, button, wait, clock, load, save)
    window.after(5, tick)
    window.mainloop()

if __name__ == "__main__":
    main()
