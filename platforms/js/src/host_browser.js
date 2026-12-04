const encoder = new TextEncoder();
const decoder = new TextDecoder();

export function encode(s) {
  return encoder.encode(s);
}

export function decode(b) {
  return decoder.decode(b);
}

export function normalizePath(path) {
  const parts = [];
  for (const part of String(path).replace(/\\/g, '/').split('/')) {
    if (part === '' || part === '.') continue;
    if (part === '..') {
      parts.pop();
      continue;
    }
    parts.push(part);
  }
  return '/' + parts.join('/');
}

class BrowserFile {
  constructor(data, commit) {
    this.data = data;
    this.commit = commit;
    this.pos = 0;
    this.closed = false;
  }

  readByte() {
    if (this.pos >= this.data.length) return -1;
    return this.data[this.pos++];
  }

  read(into, off, len) {
    const n = Math.min(len, this.data.length - this.pos);
    for (let i = 0; i < n; i++) into[off + i] = this.data[this.pos + i];
    this.pos += n;
    return n;
  }

  write(bytes) {
    const end = this.pos + bytes.length;
    if (end > this.data.length) {
      const next = new Uint8Array(end);
      next.set(this.data);
      this.data = next;
    }
    this.data.set(bytes, this.pos);
    this.pos = end;
    if (this.commit) this.commit(this.data);
    return bytes.length;
  }

  seek(p) {
    this.pos = Number(p);
  }

  position() {
    return this.pos;
  }

  size() {
    return this.data.length;
  }

  truncate(n) {
    n = Number(n);
    if (n < this.data.length) {
      this.data = this.data.slice(0, n);
    } else if (n > this.data.length) {
      const next = new Uint8Array(n);
      next.set(this.data);
      this.data = next;
    }
    if (this.commit) this.commit(this.data);
  }

  close() {
    this.closed = true;
  }
}

export class BrowserHost {
  constructor(files = {}) {
    this.output = '';
    this.error = '';
    this.exitCode = 0;
    this.disk = new Map();
    const entries = files instanceof Map ? files.entries() : Object.entries(files);
    for (const [path, value] of entries) {
      const bytes = typeof value === 'string' ? encode(value) : value;
      this.disk.set(normalizePath(path), bytes);
    }
  }

  encode(s) {
    return encode(s);
  }

  decode(b) {
    return decode(b);
  }

  cwd() {
    return '';
  }

  os() {
    return 'browser';
  }

  isTTY() {
    return false;
  }

  setRawMode() {}

  readByte() {
    return -1;
  }

  write(bytes) {
    for (const b of bytes) this.output += String.fromCharCode(b);
  }

  writeString(s) {
    this.output += s;
  }

  writeError(s) {
    this.error += s;
  }

  openRead(path) {
    return this.openMode(path, 'r');
  }

  openMode(path, mode) {
    const p = normalizePath(path);
    if (mode === 'r') {
      const data = this.disk.get(p);
      return data ? new BrowserFile(data.slice(), null) : null;
    }
    if (mode === 'w' || mode === 'w+') {
      const data = new Uint8Array(0);
      this.disk.set(p, data);
      return new BrowserFile(data, (next) => this.disk.set(p, next));
    }
    if (mode === 'r+') {
      const data = this.disk.get(p);
      return data
        ? new BrowserFile(data.slice(), (next) => this.disk.set(p, next))
        : null;
    }
    return null;
  }

  openReadWrite(path, create) {
    return this.openMode(path, create ? 'w+' : 'r+');
  }

  openWrite(path) {
    return this.openMode(path, 'w');
  }

  exists(path) {
    return this.disk.has(normalizePath(path));
  }

  remove(path) {
    return this.disk.delete(normalizePath(path));
  }

  rename(a, b) {
    const from = normalizePath(a);
    const to = normalizePath(b);
    const data = this.disk.get(from);
    if (!data) return false;
    this.disk.set(to, data);
    this.disk.delete(from);
    return true;
  }

  exit(code) {
    this.exitCode = code;
    throw new Error('SLOTH_EXIT:' + code);
  }
}

export function createBrowserHost(files = {}) {
  return new BrowserHost(files);
}
