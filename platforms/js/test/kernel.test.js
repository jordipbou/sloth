import { test } from 'node:test';
import assert from 'node:assert';
import { fileURLToPath } from 'node:url';
import { Sloth } from '../src/sloth.js';
import { nodeHost } from '../src/host.js';
import * as File from '../src/file.js';

const ROOT = fileURLToPath(new URL('../../../', import.meta.url));

function newVm(host = nodeHost, dsize = 524288, usize = 1024) {
  const x = new Sloth(dsize, usize, 1024, host);
  x.bootstrap();
  File.bootstrap(x);
  return x;
}

function captureHost() {
  const out = [];
  const err = [];
  const host = {
    ...nodeHost,
    write: (b) => {
      for (const v of b) out.push(v);
    },
    writeString: (s) => {
      for (const ch of Buffer.from(s)) out.push(ch);
    },
    writeError: (s) => {
      for (const ch of Buffer.from(s)) err.push(ch);
    },
  };
  return {
    host,
    text: () => Buffer.from(out).toString('latin1'),
    err: () => Buffer.from(err).toString('latin1'),
  };
}

test('kernel arithmetic', () => {
  const x = newVm();
  x.evaluate('1 2 +');
  assert.equal(x.pop(), 3);
  x.evaluate('-5');
  assert.equal(x.pop(), -5);
  x.evaluate('$ff #10 +');
  assert.equal(x.pop(), 265);
});

test('colon definitions and EXIT', () => {
  const x = newVm();
  x.evaluate(': DOUBLE DUP + ; 9 DOUBLE');
  assert.equal(x.pop(), 18);
  x.evaluate(': ADD3 3 + ; 4 ADD3');
  assert.equal(x.pop(), 7);
});

test('CREATE data area via RIP', () => {
  const x = newVm();
  x.evaluate('CREATE V 42 V ! V @');
  assert.equal(x.pop(), 42);
});

test('EMIT writes bytes', () => {
  const cap = captureHost();
  const x = newVm(cap.host);
  x.evaluate('65 EMIT 66 EMIT');
  assert.equal(cap.text(), 'AB');
});

test('KEY returns the return key at EOF', () => {
  const host = { ...nodeHost, isTTY: () => true, readByte: () => -1 };
  const x = newVm(host);
  x.evaluate('KEY');
  assert.equal(x.pop(), x.KEY_ENTER);
});

test('KEY maps CR to the return key', () => {
  const host = { ...nodeHost, isTTY: () => true, readByte: () => 13 };
  const x = newVm(host);
  x.evaluate('KEY');
  assert.equal(x.pop(), x.KEY_ENTER);
});

test('repl() reads a line through KEY and interprets it via QUIT', () => {
  const out = [];
  const input = Buffer.from('1 2 + .\r');
  let i = 0;
  class Stop extends Error {}
  const host = {
    ...nodeHost,
    isTTY: () => true,
    readByte: () => {
      if (i >= input.length) throw new Stop();
      return input[i++];
    },
    write: (b) => {
      for (const v of b) out.push(v);
    },
    writeString: (s) => {
      for (const ch of Buffer.from(s)) out.push(ch);
    },
    writeError: () => {},
    exit: () => {},
  };
  const x = new Sloth(524288, 1024, 1024, host);
  x.bootstrap();
  File.bootstrap(x);
  x.set_root_path(ROOT);
  assert.equal(x.include('ans.4th'), 0);
  assert.throws(() => x.repl(), Stop);
  assert.equal(Buffer.from(out).toString('latin1').includes('3 '), true);
});

test('loads ans.4th and runs words', () => {
  const cap = captureHost();
  const x = new Sloth(524288, 1024, 1024, cap.host);
  x.bootstrap();
  File.bootstrap(x);
  x.set_root_path(ROOT);
  const ior = x.include('ans.4th');
  assert.equal(ior, 0, 'include failed:\n' + cap.text() + cap.err());
  x.evaluate('1 2 + .');
  assert.equal(cap.text().endsWith('3 '), true, 'output was: ' + JSON.stringify(cap.text()));
  x.evaluate(': SQUARE DUP * ; 12 SQUARE .');
  assert.equal(cap.text().endsWith('144 '), true, 'output was: ' + JSON.stringify(cap.text()));
  x.evaluate(': SUM 0 SWAP 0 DO I + LOOP ; 5 SUM .');
  assert.equal(cap.text().endsWith('10 '), true, 'output was: ' + JSON.stringify(cap.text()));
  x.evaluate('VARIABLE X 7 X ! X @ .');
  assert.equal(cap.text().endsWith('7 '), true, 'output was: ' + JSON.stringify(cap.text()));
  x.evaluate(': SIGNUM DUP 0< IF DROP -1 ELSE 0= IF 0 ELSE 1 THEN THEN ; -5 SIGNUM . 0 SIGNUM . 9 SIGNUM .');
  assert.equal(cap.text().endsWith('1 0 1 '), true, 'output was: ' + JSON.stringify(cap.text()));
  x.evaluate(': CONST CREATE , DOES> @ ; 123 CONST C C .');
  assert.equal(cap.text().endsWith('123 '), true, 'output was: ' + JSON.stringify(cap.text()));
  x.evaluate('S" hi" TYPE');
  assert.equal(cap.text().endsWith('hi'), true, 'output was: ' + JSON.stringify(cap.text()));
});

test('loads quotations.4th', () => {
  const cap = captureHost();
  const x = new Sloth(524288, 1024, 1024, cap.host);
  x.bootstrap();
  File.bootstrap(x);
  x.set_root_path(ROOT);
  assert.equal(x.include('ans.4th'), 0, 'ans.4th include failed:\n' + cap.text() + cap.err());
  assert.equal(x.include('quotations.4th'), 0, 'quotations.4th include failed:\n' + cap.text() + cap.err());
  x.evaluate(': QADD [: 1 2 + ;] EXECUTE ; QADD .');
  assert.equal(cap.text().endsWith('3 '), true, 'output was: ' + JSON.stringify(cap.text()));
  x.evaluate('[: 6 7 * ;] EXECUTE .');
  assert.equal(cap.text().endsWith('42 '), true, 'output was: ' + JSON.stringify(cap.text()));
  x.evaluate(': QNEST [: [: 10 ;] ;] ; QNEST EXECUTE EXECUTE .');
  assert.equal(cap.text().endsWith('10 '), true, 'output was: ' + JSON.stringify(cap.text()));
  x.evaluate(': QREC [: DUP 1 > IF DUP 1- RECURSE THEN ;] EXECUTE ; 3 QREC + + .');
  assert.equal(cap.text().endsWith('6 '), true, 'output was: ' + JSON.stringify(cap.text()));
});
