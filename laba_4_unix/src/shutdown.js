export function onShutdown(close) {
  let closing = false;

  async function stop(signal) {
    if (closing) return;
    closing = true;
    console.log(JSON.stringify({ event: 'shutdown', signal }));
    setTimeout(() => process.exit(1), 25_000).unref();
    try {
      await close();
    } catch (error) {
      console.error(error);
      process.exitCode = 1;
    }
  }

  process.on('SIGTERM', stop);
  process.on('SIGINT', stop);
}