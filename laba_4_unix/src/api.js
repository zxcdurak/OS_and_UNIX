import { createApp } from './app.js';
import { kafkaClient, topic } from './kafka.js';
import { onShutdown } from './shutdown.js';

const producer = kafkaClient('markdown-api').producer({ retry: { retries: 1 } });
await producer.connect();

const app = createApp(job => producer.send({
  topic,
  timeout: 5000,
  messages: [{ key: job.id, value: JSON.stringify(job) }],
}));

const port = Number(process.env.PORT ?? 3000);
const server = app.listen(port, '0.0.0.0', () => {
  console.log(JSON.stringify({ event: 'api_listening', port }));
});

onShutdown(async () => {
  await new Promise(resolve => server.close(resolve));
  await producer.disconnect();
});