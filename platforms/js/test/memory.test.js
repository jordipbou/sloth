import { test } from 'node:test';
import assert from 'node:assert';
import { Sloth } from '../src/sloth.js';
import { nodeHost } from '../src/host.js';
import * as Memory from '../src/memory.js';

function newVm() {
  const x = new Sloth(65536, 1024, 1024, nodeHost);
  x.bootstrap();
  Memory.bootstrap(x);
  return x;
}

test('memory word set', () => {
  const x = newVm();
  x.evaluate('16 ALLOCATE DROP DUP 5 SWAP ! @');
  assert.equal(x.pop(), 5);
  x.evaluate('16 ALLOCATE DROP DUP 200 SWAP B! B@');
  assert.equal(x.pop(), 200);
  x.evaluate('16 ALLOCATE DROP DUP 300 SWAP W! W@');
  assert.equal(x.pop(), 300);
  x.evaluate('16 ALLOCATE DROP DUP 70000 SWAP L! L@');
  assert.equal(x.pop(), 70000);
  x.evaluate('16 ALLOCATE DROP DUP 123456789 SWAP X! X@');
  assert.equal(x.pop(), 123456789);
  x.evaluate('16 ALLOCATE THROW FREE');
  assert.equal(x.pop(), 0);
  x.evaluate('16 ALLOCATE DROP 32 RESIZE');
  assert.equal(x.pop(), 0);
});
