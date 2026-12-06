import { hostname } from 'node:os';
import { convertMessage } from './conversion.js';
import { kafkaClient, topic, groupId } from './kafka.js';
import { onShutdown } from './shutdown.js';

const worker = hostname();
const consumer = kafkaClient(`markdown-worker-${worker}`).consumer({ groupId });

onShutdown(() => consumer.disconnect());

consumer.on(consumer.events.GROUP_JOIN, ({ payload }) => {
  console.log(JSON.stringify({ event: 'group_joined', worker, assignment: payload.memberAssignment }));
});

consumer.on(consumer.events.CRASH, ({ payload }) => {
  console.error(JSON.stringify({ event: 'consumer_crash', worker, error: payload.error.message }));
  if (!payload.restart) process.exit(1);
});

await consumer.connect();
await consumer.subscribe({ topic, fromBeginning: true });

await consumer.run({
  eachMessage: async ({ partition, message }) => {
    const info = { worker, partition, offset: message.offset };
    try {
      console.log(JSON.stringify({ event: 'converted', ...info, ...convertMessage(message.value) }));
    } catch (error) {
      const id = message.key?.toString() ?? null;
      console.error(JSON.stringify({ event: 'conversion_failed', ...info, id, error: error.message }));
    }
  },
});