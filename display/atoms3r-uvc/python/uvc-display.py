import tkinter as tk
from PIL import Image, ImageTk
import cv2

class VideoApp:
    def __init__(self, root):
        self.root = root
        self.root.title("EspCamTransmitter UVC Display")
        self.root.geometry("800x600")
        self.cap = cv2.VideoCapture(0)
        self.create_widgets()
        self.running = True
        self.update_frame()

    def create_widgets(self):
        top = tk.Frame(self.root)
        top.pack(fill="x", padx=5, pady=5)
        tk.Button(top, text="Close", command=self.on_close).pack(side="left", padx=5)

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

    def update_frame(self):
        if not self.running:
            return

        ret, frame = self.cap.read()

        if ret:
            frame = cv2.cvtColor(
                frame, cv2.COLOR_BGR2RGB
            )
            image = Image.fromarray(frame)

            canvas_w = 800 #self.canvas.winfo_width()
            canvas_h = 600 #self.canvas.winfo_height()
            img_w = image.width
            img_h = image.height
            print(canvas_w, canvas_h, img_w, img_h)
            scale = min(canvas_w / img_w, canvas_h / img_h)
            new_w = int(img_w * scale)
            new_h = int(img_h * scale)
            enlarged = image.resize((new_w, new_h), Image.Resampling.LANCZOS)

            self.tk_image = ImageTk.PhotoImage(enlarged)
            self.canvas.itemconfig(
                self.image_id,
                image=self.tk_image
            )
        self.root.after(33, self.update_frame)

    def on_close(self):
        self.running = False
        self.cap.release()
        self.root.destroy()

if __name__ == "__main__":
    root = tk.Tk()

    app = VideoApp(root)

    root.protocol("WM_DELETE_WINDOW", app.on_close)
    root.mainloop()
