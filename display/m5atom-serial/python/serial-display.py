import tkinter as tk
from tkinter import ttk, messagebox
import threading
import serial
import time
import base64
import io
from PIL import Image, ImageTk
from serial.tools import list_ports
import queue

class SerialMonitorApp:
    def __init__(self, root):
        self.root = root
        self.root.title("EspCamTransmitter Serial Display")
        self.root.geometry("800x500")
        self.serial_port = None
        self.running = False
        self.image_queue = queue.Queue(maxsize=2)
        self.root.after(33, self.refresh_image)
        self.create_widgets()

    def create_widgets(self):
        top = ttk.Frame(self.root)
        top.pack(fill="x", padx=5, pady=5)

        ttk.Label(top, text="Port").pack(side="left")

        self.port_combo = ttk.Combobox(top, width=20, state="readonly")
        self.port_combo["values"] = self.get_serial_ports()
        if self.port_combo["values"]:
            self.port_combo.current(0)
        self.port_combo.pack(side="left", padx=5)

        ttk.Label(top, text="Baud").pack(side="left")
        self.baud_entry = ttk.Entry(top, width=10)
        self.baud_entry.insert(0, "115200")
        self.baud_entry.pack(side="left", padx=5)

        ttk.Button(top, text="Start", command=self.start_monitor).pack(side="left", padx=5)
        ttk.Button(top, text="Stop", command=self.stop_monitor).pack(side="left", padx=5)
        ttk.Button(top, text="Close", command=self.on_close).pack(side="left", padx=5)

        self.canvas = tk.Canvas(
            root,
            width=800,
            height=400,
            bg="white"
        )
        image = Image.new("RGB",(800, 600),"white")
        self.tk_image = ImageTk.PhotoImage(image)
        self.image_id = self.canvas.create_image(
            0,
            0,
            anchor="nw",
            image=self.tk_image)
        self.canvas.pack(fill="both", expand=True)

    def get_serial_ports(self):
        port_names = [port.device for port in list_ports.comports()]
        port_names = [p for p in port_names if "ttyS" not in p]
        port_names.sort()
        return port_names

    def decode_image(self, text):
        print(len(text))
        if len(text) < 100:
            return
        decoded_bytes = base64.b64decode(text)
        image = Image.open(io.BytesIO(decoded_bytes))

        canvas_w = self.canvas.winfo_width()
        canvas_h = self.canvas.winfo_height()
        img_w = image.width
        img_h = image.height
        scale = min(canvas_w / img_w, canvas_h / img_h)
        new_w = int(img_w * scale)
        new_h = int(img_h * scale)
        enlarged = image.resize((new_w, new_h), Image.Resampling.LANCZOS)
        self.tk_image = ImageTk.PhotoImage(enlarged)
        self.canvas.itemconfig(self.image_id, image=self.tk_image)

    def start_monitor(self):
        if self.running:
            return
        port = self.port_combo.get()
        baud = int(self.baud_entry.get())
        try:
            self.serial_port = serial.Serial(
                port=port,
                baudrate=baud,
                timeout=0.1
            )
        except Exception as e:
            messagebox.showerror("Error", str(e))
            return

        self.running = True

        self.thread = threading.Thread(
            target=self.serial_reader,
            daemon=True
        )
        self.thread.start()

    def stop_monitor(self):
        self.running = False
        if self.serial_port:
            self.serial_port.close()
            self.serial_port = None

    def serial_reader(self):
        while self.running:
            try:
                if self.serial_port.in_waiting:
                    data = self.serial_port.readline()
                    if self.image_queue.full():
                        self.image_queue.get_nowait()
                    self.image_queue.put_nowait(data)
            except Exception as e:
                print(e)
            time.sleep(0.01)

    def refresh_image(self):
        latest = None
        try:
            while True:
                latest = self.image_queue.get_nowait()
        except queue.Empty:
            pass
        if latest is not None:
            try:
                self.decode_image(latest)
            except Exception as e:
                print(e)
        self.root.after(33, self.refresh_image)

    def on_close(self):
        self.stop_monitor()
        self.root.destroy()

if __name__ == "__main__":
    root = tk.Tk()

    app = SerialMonitorApp(root)

    root.protocol("WM_DELETE_WINDOW", app.on_close)
    root.mainloop()
