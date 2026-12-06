import express from 'express';
import { randomUUID } from 'node:crypto';

export function createApp(enqueue) {
  const app = express();
  app.disable('x-powered-by');

  app.get('/health', (_req, res) => res.json({ status: 'ok' }));

  app.post('/convert', express.json({ limit: '64kb' }), async (req, res) => {
    const markdown = req.body?.markdown;
    if (typeof markdown !== 'string') {
      return res.status(400).json({ error: 'markdown must be a string' });
    }

    const id = randomUUID();
    try {
      await enqueue({ id, markdown });
    } catch (error) {
      console.error(JSON.stringify({ event: 'publish_failed', id, error: error.message }));
      return res.status(503).json({ error: 'Could not publish to Kafka' });
    }
    res.status(202).json({ id, status: 'queued' });
  });

  app.use((_req, res) => res.status(404).json({ error: 'Not found' }));

  app.use((err, _req, res, _next) => {
    if (!err.expose) console.error(err);
    res.status(err.status ?? 500).json({ error: err.expose ? err.message : 'Internal server error' });
  });

  return app;
}