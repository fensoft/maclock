// The firmware serves one client at a time. Two readers overlap network
// latency without queueing the whole project library behind a single page.
export async function projectOptions(ids, load, signal) {
  let next = 0;
  const result = [];
  async function worker() {
    while (!signal?.aborted && next < ids.length) {
      const index = next++;
      const id = ids[index];
      try {
        const project = await load(id, signal);
        result[index] = { id, name: project.name || id };
      } catch {
        if (!signal?.aborted) result[index] = { id, name: id };
      }
    }
  }
  await Promise.all([worker(), worker()]);
  return result;
}
