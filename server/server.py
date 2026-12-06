"""
server.py  (Person B)

A tiny bridge between the browser and the C program. It has NO Huffman
logic: all compression/decompression is done by build/huff(.exe).

  GET  /                    -> redirects to /public/index.html
  GET  /public/...          -> the web page files
  GET  /work/...            -> files produced by huff (for downloads)
  POST /api/compress?name=  -> body = raw .txt bytes  -> returns report JSON
  POST /api/decompress?name=-> body = raw .huff bytes -> returns report JSON

Uses only the Python standard library. Run:  python server/server.py
"""
import json
import os
import subprocess
from http.server import HTTPServer, SimpleHTTPRequestHandler
from urllib.parse import parse_qs, urlparse

PORT = 8000
MAX_UPLOAD = 50 * 1024 * 1024                     # 50 MB upload limit

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))  # project folder
WORK = os.path.join(ROOT, "work")                 # temporary uploads and outputs
HUFF = os.path.join(ROOT, "build", "huff.exe" if os.name == "nt" else "huff")

# mode -> (name of saved upload, name of output file)
MODES = {
    "compress": ("input.txt", "output.huff"),
    "decompress": ("input.huff", "restored.txt"),
}


class Handler(SimpleHTTPRequestHandler):
    """Serves files from the project folder and handles the two API calls."""

    def __init__(self, *args, **kwargs):
        # Serve files relative to the project folder.
        super().__init__(*args, directory=ROOT, **kwargs)

    def end_headers(self):
        # Never cache: a new upload must always show the new results.
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def do_GET(self):
        path = urlparse(self.path).path
        if path == "/":
            self.send_response(302)
            self.send_header("Location", "/public/index.html")
            self.end_headers()
            return
        # Only the web page and the outputs may be downloaded, not the source code.
        if not (path.startswith("/public/") or path.startswith("/work/")):
            self.send_error(404)
            return
        super().do_GET()

    def do_POST(self):
        url = urlparse(self.path)
        mode = url.path.replace("/api/", "", 1)
        if not url.path.startswith("/api/") or mode not in MODES:
            self.send_json(404, {"error": "unknown API path"})
            return

        length = int(self.headers.get("Content-Length", 0))
        if length > MAX_UPLOAD:
            self.send_json(413, {"error": "file is too large (limit 50 MB)"})
            return
        body = self.rfile.read(length)

        input_name, output_name = MODES[mode]
        upload_name = parse_qs(url.query).get("name", [input_name])[0]

        try:
            report = run_huff(mode, body, input_name, output_name)
        except RuntimeError as error:
            self.send_json(400, {"error": str(error)})
            return

        report["fileName"] = upload_name               # the user's real file name
        report["downloadUrl"] = "/work/" + output_name  # link for the Download button
        self.send_json(200, report)

    def send_json(self, status, data):
        """Sends a Python dict as a JSON response."""
        body = json.dumps(data).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)


def run_huff(mode, data, input_name, output_name):
    """Saves the upload, runs huff, and returns report.json as a dict.
    Raises RuntimeError with huff's error message if it fails."""
    os.makedirs(WORK, exist_ok=True)
    input_path = os.path.join(WORK, input_name)
    output_path = os.path.join(WORK, output_name)
    report_path = os.path.join(WORK, "report.json")

    with open(input_path, "wb") as f:
        f.write(data)
    if os.path.exists(report_path):
        os.remove(report_path)          # so an old report is never sent by mistake

    result = subprocess.run(
        [HUFF, mode, input_path, output_path, report_path],
        capture_output=True, text=True,
    )
    if result.returncode != 0:
        message = result.stderr.strip() or "huff failed"
        raise RuntimeError(message.replace("Error: ", "", 1))

    with open(report_path, encoding="utf-8", errors="replace") as f:
        return json.load(f)


def main():
    if not os.path.exists(HUFF):
        print("Cannot find", HUFF)
        print("Build the C program first (run: make).")
        return
    server = HTTPServer(("localhost", PORT), Handler)
    print(f"Open http://localhost:{PORT} in your browser (Ctrl+C to stop)")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nStopped.")


if __name__ == "__main__":
    main()
