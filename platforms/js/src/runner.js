import { Sloth } from './sloth.js';
import * as File from './file.js';
import * as Memory from './memory.js';
import * as Float from './float.js';

export function makeVm(host, root) {
  const x = new Sloth(524288, 1024, 1024, host);
  x.bootstrap();
  File.bootstrap(x);
  Memory.bootstrap(x);
  Float.bootstrap(x);
  x.set_root_path(root);
  if (x.include('ans.4th')) {
    throw new Error('ans.4th can not be included');
  }
  return x;
}

function count(text, needle) {
  let n = 0;
  let i = 0;
  while ((i = text.indexOf(needle, i)) !== -1) {
    n++;
    i += needle.length;
  }
  return n;
}

export function runTests(x, root) {
  const host = x.host;
  const write = host.write.bind(host);
  const writeString = host.writeString.bind(host);
  let text = '';

  host.write = (b) => {
    for (const v of b) text += String.fromCharCode(v);
    write(b);
  };
  host.writeString = (s) => {
    text += s;
    writeString(s);
  };

  let errors = 0;
  if (x.include(root + '/forth2012-test-suite/src/runtests.fth') !== 0) errors++;
  if (x.include(root + '/forth2012-test-suite/src/fp/runfptests.fth') !== 0) errors++;

  const failures =
    count(text, 'INCORRECT RESULT') + count(text, 'WRONG NUMBER OF RESULTS');

  return { errors, failures, text };
}
