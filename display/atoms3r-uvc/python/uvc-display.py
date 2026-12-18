import tkinter as tk
from PIL import Image, ImageTk
import cv2

class VideoApp:
    def __init__(self, root):
        self.root = root
        self.root.title("Video Viewer")

        # カメラを開く
        self.cap = cv2.VideoCapture(0)

        # Canvas
        self.canvas = tk.Canvas(
            root,
            width=160,
            height=120,
            bg="black"
        )
        self.canvas.pack()

        # Canvas上の画像オブジェクト
        self.image_id = self.canvas.create_image(
            0, 0, anchor=tk.NW
        )

        # 閉じるボタン
        self.button = tk.Button(
            root,
            text="閉じる",
            command=self.close
        )
        self.button.pack()

        self.running = True
        self.update_frame()

        self.root.protocol("WM_DELETE_WINDOW", self.close)

    def update_frame(self):
        if not self.running:
            return

        ret, frame = self.cap.read()

        if ret:
            # BGR -> RGB
            frame = cv2.cvtColor(
                frame, cv2.COLOR_BGR2RGB
            )

            # PIL Image
            image = Image.fromarray(frame)

            # Tkinter Image
            self.photo = ImageTk.PhotoImage(image)

            # Canvas画像を更新
            self.canvas.itemconfig(
                self.image_id,
                image=self.photo
            )

        # 約30fpsで更新
        self.root.after(33, self.update_frame)

    def close(self):
        self.running = False
        self.cap.release()
        self.root.destroy()


root = tk.Tk()
app = VideoApp(root)
root.mainloop()
