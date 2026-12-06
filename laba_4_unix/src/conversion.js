import MarkdownIt from 'markdown-it';

const md = new MarkdownIt();

export function convertMessage(value) {
  const job = JSON.parse(value);
  if (typeof job?.id !== 'string' || typeof job.markdown !== 'string') {
    throw new Error('Expected string fields: id, markdown');
  }
  return { id: job.id, html: md.render(job.markdown) };
}