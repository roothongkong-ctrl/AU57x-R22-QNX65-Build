// Offline-only classification of normalized development events.
// No device access, network, authentication or installer. Input provenance is
// supplied by the caller; labels are not independent evidence of a real run.
function classify(events, {origin, attempt}) {
  if (!['vehicle', 'bench', 'fixture'].includes(origin) ||
      typeof attempt !== 'string' || attempt.length === 0 ||
      !Array.isArray(events)) return 'INVALID_INPUT';
  const trace = events.filter(e => e && e.attempt === attempt);
  let phase = 'NO_REQUEST', last = -1;
  for (const e of trace) {
    if (!Number.isSafeInteger(e.seq) || e.seq <= last) return 'INVALID_ORDER';
    last = e.seq;
    if (e.kind === 'usb_attached' || e.kind === 'external_adapter' ||
        (e.transport && e.transport !== 'wireless')) return 'NOT_NATIVE_WIRELESS';
  }
  for (const e of trace) {
    if (e.transport !== 'wireless') continue;
    if (phase === 'NO_REQUEST' && e.kind === 'request_received') phase = 'REQUEST_RECEIVED';
    else if (['REQUEST_RECEIVED', 'AUTH_ACCEPTED'].includes(phase) && e.kind === 'auth_failed') phase = 'AUTH_FAILED';
    else if (phase === 'REQUEST_RECEIVED' && e.kind === 'auth_accepted') phase = 'AUTH_ACCEPTED';
    else if (phase === 'AUTH_ACCEPTED' && e.kind === 'session_started') phase = 'SESSION_STARTED';
  }
  return origin === 'fixture' ? 'FIXTURE_' + phase : phase;
}

if (typeof module !== 'undefined') module.exports = { classify };

if (typeof require !== 'undefined' && require.main === module) {
  if (process.argv.includes('--self-test')) {
    const assert = require('node:assert/strict');
    const e = (seq, kind, attempt = 'a', transport = 'wireless') =>
      ({seq, kind, attempt, transport});
    const session = [e(1, 'request_received'), e(2, 'auth_accepted'), e(3, 'session_started')];
    const cases = [
      [[e(1, 'wifi_join')], 'NO_REQUEST'],
      [[...session.slice(1)], 'NO_REQUEST'],
      [[session[0], e(2, 'auth_accepted', 'b')], 'REQUEST_RECEIVED'],
      [[session[0], e(2, 'auth_failed')], 'AUTH_FAILED'],
      [session.slice(0,2), 'AUTH_ACCEPTED'],
      [session, 'SESSION_STARTED'],
      [[e(1, 'usb_attached'), ...session], 'NOT_NATIVE_WIRELESS'],
      [[...session, e(4, 'external_adapter')], 'NOT_NATIVE_WIRELESS'],
      [[session[1], session[0]], 'INVALID_ORDER'],
      [session, 'FIXTURE_SESSION_STARTED', 'fixture'],
      [[session[0], e(2, 'auth_failed'), e(3, 'auth_accepted')], 'AUTH_FAILED']
    ];
    // Maintain unique sequence numbers when injecting USB.
    cases[6][0] = [e(0, 'usb_attached'), ...session];
    for (const [events, expected, origin = 'bench'] of cases)
      assert.equal(classify(events, {origin, attempt:'a'}), expected);
    console.log(cases.length + ' diagnostic cases passed');
  } else {
    try {
      // stdin: { "origin": "fixture|bench|vehicle", "attempt": "a", "events": [...] }
      const {events, origin, attempt} = JSON.parse(require('node:fs').readFileSync(0, 'utf8'));
      console.log(classify(events, {origin, attempt}));
    } catch {
      console.error('Expected one normalized JSON trace on stdin');
      process.exitCode = 2;
    }
  }
}
