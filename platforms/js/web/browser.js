import { createBrowserHost } from '../src/host_browser.js';
import { makeVm, runTests } from '../src/runner.js';

function publish(result) {
  window.__slothResult = result;
  const output = document.getElementById('output');
  if (output) {
    output.textContent = result.text + (result.error ? '\n' + result.error : '');
  }
}

async function main() {
  const response = await fetch('/__sources.json');
  if (!response.ok) throw new Error('sources: HTTP ' + response.status);
  const data = await response.json();
  const host = createBrowserHost(data.files || {});

  let result;
  try {
    const x = makeVm(host, '');
    result = runTests(x, '');
    if (result.errors === 0) host.writeString('SLOTH-TEST-DONE\n');
    result.text = host.output;
    result.error = host.error;
  } catch (e) {
    result = {
      errors: 1,
      failures: -1,
      text: host.output + (e.stack || e.message || String(e)),
      error: host.error,
    };
  }

  publish(result);
}

main().catch((e) => {
  publish({
    errors: 1,
    failures: -1,
    text: e.stack || e.message || String(e),
    error: '',
  });
});
