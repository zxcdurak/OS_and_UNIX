import { Kafka, logLevel } from 'kafkajs';

export const topic = process.env.KAFKA_TOPIC ?? 'markdown.jobs';
export const groupId = process.env.KAFKA_GROUP_ID ?? 'markdown-workers';

const brokers = (process.env.KAFKA_BROKERS ?? 'kafka:9092').split(',');

export const kafkaClient = clientId => new Kafka({
  clientId,
  brokers,
  connectionTimeout: 2000,
  requestTimeout: 5000,
  logLevel: logLevel.WARN,
});