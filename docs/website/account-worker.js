// Carries bytes between rpcn.wasm and the relay. See web/rpcn_client.cpp for the calls.
const TIME_LIMIT = 40000;

onmessage = async ({ data: { relay, what, fields } }) => {
  let memory;
  const { instance } = await WebAssembly.instantiate(await (await fetch('rpcn.wasm')).arrayBuffer(), {
    env: { random: (at, size) => { crypto.getRandomValues(new Uint8Array(memory.buffer, at, size)); } },
  });
  const rpcn = instance.exports;
  memory = rpcn.memory;
  const text = (at) => {
    const bytes = new Uint8Array(memory.buffer, at);
    return new TextDecoder().decode(bytes.subarray(0, bytes.indexOf(0)));
  };
  let ended = false;
  const report = (ok, message, field = 0) => { if (!ended) { ended = true; postMessage({ ok, text: message, field }); } };
  const result = () => report(rpcn.rpcn_state() === 1, text(rpcn.rpcn_message()), rpcn.rpcn_field());

  const input = new TextEncoder().encode(fields.map((f) => `${f.replaceAll('\0', '')}\0`).join(''));
  const fits = input.length <= rpcn.rpcn_input_size();
  if (fits) new Uint8Array(memory.buffer, rpcn.rpcn_input(), input.length).set(input);
  if (!rpcn.rpcn_begin(what, fits ? input.length : 0) || !rpcn.rpcn_prepare()) return result();

  postMessage({ progress: 'Connecting to the server' });
  const socket = new WebSocket(relay);
  socket.binaryType = 'arraybuffer';
  let linked = false;
  const send = () => {
    for (let n; (n = rpcn.rpcn_take()) > 0;) socket.send(new Uint8Array(memory.buffer, rpcn.rpcn_net(), n).slice());
  };
  const lost = () => {
    if (!linked) return report(false, 'The sign-up service cannot be reached. Try again later, or create the account in the launcher.');
    rpcn.rpcn_closed();
    result();
  };
  socket.onopen = () => socket.send(text(rpcn.rpcn_target()));
  socket.onclose = lost;
  socket.onmessage = ({ data }) => {
    if (typeof data === 'string') {
      if (data !== 'ok') return report(false, data);
      linked = true;
      if (what) postMessage({ progress: what === 1 ? 'Creating your account' : 'Asking for your token' });
      return send();
    }
    for (let at = 0; at < data.byteLength && rpcn.rpcn_state() === 0; at += rpcn.rpcn_net_size()) {
      const part = new Uint8Array(data, at, Math.min(rpcn.rpcn_net_size(), data.byteLength - at));
      new Uint8Array(memory.buffer, rpcn.rpcn_net(), part.length).set(part);
      rpcn.rpcn_feed(part.length);
    }
    send();
    if (rpcn.rpcn_state() !== 0) { socket.onclose = null; socket.close(); result(); }
  };
  setTimeout(lost, TIME_LIMIT);
};
