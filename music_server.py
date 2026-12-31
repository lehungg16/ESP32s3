# Máy chủ nhạc chạy trên máy tính, cho lệnh self.music.play_song của ESP32
# Chạy: python music_server.py   (đặt file .mp3 vào thư mục "nhac" cạnh file này)
import json, shutil, socket, sys, unicodedata
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

PORT = 5005
FOLDER = Path(__file__).resolve().parent / "nhac"

def fold(s):  # bỏ dấu, khoảng trắng và ký hiệu: "Nơi Này" -> "noinay"
    s = unicodedata.normalize("NFD", s.lower().replace("đ", "d"))
    return "".join(c for c in s if c.isalnum())

def songs():
    return sorted(p for p in FOLDER.iterdir() if p.suffix.lower() == ".mp3")

def find(song):
    q = fold(song)
    return next((p for p in songs() if q and q in fold(p.stem)), None)

class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        url = urlparse(self.path)
        args = parse_qs(url.query)
        if url.path == "/stream_pcm":
            p = find(args.get("song", [""])[0])
            print("Tìm:", args.get("song", [""])[0], "->", p.name if p else "không có")
            data = {"title": p.stem if p else "", "artist": "",
                    "audio_url": f"/audio?i={songs().index(p)}" if p else ""}
            body = json.dumps(data, ensure_ascii=False).encode()
            self.head("application/json", len(body))
            self.wfile.write(body)
            return
        if url.path == "/audio":
            try:
                p = songs()[int(args["i"][0])]
            except (KeyError, ValueError, IndexError):
                return self.send_error(404)
            self.head("audio/mpeg", p.stat().st_size)
            try:
                with p.open("rb") as f:
                    shutil.copyfileobj(f, self.wfile)
            except ConnectionError:
                print("ESP đã ngắt (dừng hoặc đổi bài)")
            return
        self.send_error(404)

    def head(self, kind, size):
        self.send_response(200)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(size))
        self.end_headers()

def lan_ip():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("8.8.8.8", 80))
        return s.getsockname()[0]
    except OSError:
        return "127.0.0.1"
    finally:
        s.close()

if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    FOLDER.mkdir(exist_ok=True)
    server = ThreadingHTTPServer(("0.0.0.0", PORT), Handler)
    print(f"Địa chỉ cho ESP: http://{lan_ip()}:{PORT}")
    print(f"Có {len(songs())} bài trong {FOLDER}")
    server.serve_forever()
