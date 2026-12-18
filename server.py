# server.py - a small web server for the exam prep planner.
#
# It does two things:
#   1. shows index.html when you open http://localhost:8000
#   2. when the page asks for a plan, it runs the Docker image
#      (docker run --rm examprep:1.0 ...) and sends the answer back
#
# Start it with:  python3 server.py

import json
import subprocess
from http.server import BaseHTTPRequestHandler, HTTPServer
from urllib.parse import urlparse, parse_qs

IMAGE = "examprep:1.0"   # the image built with: docker build -t examprep:1.0 .
PORT = 8000

# The six inputs, in the order examprep expects them
FIELDS = ["credits", "weeks", "behind", "free", "days", "goal"]


class Handler(BaseHTTPRequestHandler):

    def do_GET(self):
        url = urlparse(self.path)
        if url.path == "/":
            self.show_page()
        elif url.path == "/plan":
            self.make_plan(parse_qs(url.query))
        else:
            self.send_error(404)

    # Send the web page to the browser
    def show_page(self):
        with open("index.html", "rb") as f:
            page = f.read()
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.end_headers()
        self.wfile.write(page)

    # Run the C program inside Docker with the six values from the page
    def make_plan(self, query):
        values = []
        for name in FIELDS:
            values.append(query.get(name, [""])[0])

        # The values are passed as separate arguments, never as one shell
        # command, so nobody can sneak in other commands.
        run = subprocess.run(
            ["docker", "run", "--rm", IMAGE] + values,
            capture_output=True, text=True, timeout=30
        )

        # Exit code 0 means the plan worked. Anything else is an input error.
        answer = {"ok": run.returncode == 0, "output": run.stdout.strip()}

        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.end_headers()
        self.wfile.write(json.dumps(answer).encode())


print("Open http://localhost:%d in your browser (Ctrl+C to stop)" % PORT)
HTTPServer(("localhost", PORT), Handler).serve_forever()
