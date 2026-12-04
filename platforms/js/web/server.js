import fs from 'node:fs';
import http from 'node:http';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.resolve(HERE, '../../..');

const MIME = {
  '.html': 'text/html; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.4th': 'text/plain; charset=utf-8',
  '.fth': 'text/plain; charset=utf-8',
  '.fr': 'text/plain; charset=utf-8',
  '.fs': 'text/plain; charset=utf-8',
};

function walk(dir, prefix, files) {
  for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
    const full = path.join(dir, entry.name);
    const rel = prefix + '/' + entry.name;
    if (entry.isDirectory()) {
      walk(full, rel, files);
    } else if (entry.isFile()) {
      files[rel] = fs.readFileSync(full, 'utf8');
    }
  }
}

function sources() {
  const files = {};
  walk(path.join(ROOT, '4th'), '/4th', files);
  walk(path.join(ROOT, 'forth2012-test-suite/src'), '/forth2012-test-suite/src', files);
  return { files };
}

export function createServer() {
  return http.createServer((req, res) => {
    const url = new URL(req.url, 'http://localhost');

    if (url.pathname === '/__sources.json') {
      res.setHeader('content-type', MIME['.json']);
      res.end(JSON.stringify(sources()));
      return;
    }

    if (url.pathname === '/favicon.ico') {
      res.statusCode = 204;
      res.end();
      return;
    }

    const rel = decodeURIComponent(url.pathname).replace(/^\/+/, '');
    const file = path.join(ROOT, rel);
    if (!file.startsWith(ROOT + path.sep) && file !== ROOT) {
      res.statusCode = 403;
      res.end('forbidden');
      return;
    }

    let stat;
    try {
      stat = fs.statSync(file);
    } catch {
      res.statusCode = 404;
      res.end('not found');
      return;
    }
    if (!stat.isFile()) {
      res.statusCode = 404;
      res.end('not found');
      return;
    }

    res.setHeader('content-type', MIME[path.extname(file)] || 'application/octet-stream');
    fs.createReadStream(file).pipe(res);
  });
}
