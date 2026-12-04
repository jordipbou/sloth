import fs from 'node:fs';
import { fileURLToPath } from 'node:url';
import { nodeHost } from './host.js';
import { makeVm, runTests } from './runner.js';

const ROOT = fileURLToPath(new URL('../../..', import.meta.url)).replace(/\/$/, '');

function runTest(x) {
  const result = runTests(x, ROOT);
  if (result.errors === 0) nodeHost.writeString('SLOTH-TEST-DONE\n');
  nodeHost.writeString('JavaScript test result: ' + result.failures + ' failures (baseline 0)\n');
  process.exit(result.errors !== 0 || result.failures > 0 ? 1 : 0);
}

function main() {
  const args = process.argv.slice(2);
  let x;
  try {
    x = makeVm(nodeHost, ROOT);
  } catch (e) {
    process.stderr.write('Fatal error: ' + e.message + '\n');
    process.exit(-1);
  }

  nodeHost.setRawMode(true);
  process.on('exit', () => nodeHost.setRawMode(false));

  if (args.length === 1 && (args[0] === '--test' || args[0] === '-t')) {
    runTest(x);
  } else if (args.length === 0) {
    if (nodeHost.isTTY()) {
      x.repl();
    } else {
      try {
        x.evaluate(fs.readFileSync(0, 'utf8'));
      } catch (e) {
        process.stdout.write('< ' + e.message + ' >\n');
        process.exit(1);
      }
    }
  } else {
    const ior = x.include(args[0]);
    process.exit(ior !== 0 ? 1 : 0);
  }
}

main();
