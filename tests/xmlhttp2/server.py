#!/usr/bin/env python3
"""Loopback-only HTTP fixture for the native MSXML 6 client."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import sys


class Handler(BaseHTTPRequestHandler):
    def reply(self, body):
        self.send_response(200)
        self.send_header('Content-Type', 'text/plain')
        self.send_header('Content-Length', str(len(body)))
        self.send_header('X-Fixture', 'xhr2')
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if self.path == '/jump':
            self.send_response(302)
            self.send_header('Location', 'value?test=1')
            self.send_header('Content-Length', '0')
            self.end_headers()
        elif self.path == '/value?test=1' and self.headers.get('X-Client') == 'raven':
            self.reply(b'loopback body\n')
        elif self.path == '/ready':
            self.reply(b'ready')
        else:
            self.send_error(404)

    def do_POST(self):
        cookies = set(self.headers.get('Cookie', '').split('; '))
        if self.path == '/echo' and cookies == {'fixture=yes', 'second=cookie'}:
            self.reply(self.rfile.read(int(self.headers['Content-Length'])))
        else:
            self.send_error(400)


if __name__ == '__main__':
    with ThreadingHTTPServer(('127.0.0.1', int(sys.argv[1])), Handler) as server:
        server.serve_forever()
