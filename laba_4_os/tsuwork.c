#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/workqueue.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/random.h>
#include <linux/types.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Egor D");
MODULE_DESCRIPTION("TSU lab: long works in workqueue");

enum tsuwork_work_state {
	TSUWORK_CREATED,
	TSUWORK_QUEUED,
	TSUWORK_RUNNING,
	TSUWORK_DONE,
	TSUWORK_CANCELLED
};

struct tsuwork_work {
	struct work_struct work;
	unsigned int id;
	unsigned int stages;
	unsigned int stage_ms;
	unsigned int completed;
	bool cancel_requested;
	enum tsuwork_work_state state;
};

struct workqueue_struct *tsuwork_queue;
struct tsuwork_work *tsuwork_items;
unsigned int tsuwork_items_count;

void tsuwork_work_handler(struct work_struct *work)
{
	struct tsuwork_work *item = container_of(work, struct tsuwork_work, work);
	unsigned int stage;

	WRITE_ONCE(item->state, TSUWORK_RUNNING);
	pr_info("tsuwork: work %u started\n", item->id);

	for (stage = 0; stage < item->stages; ++stage) {
		if (READ_ONCE(item->cancel_requested)) {
			pr_info("tsuwork: work %u cancelled\n", item->id);
			WRITE_ONCE(item->state, TSUWORK_CANCELLED);
			return;
		}
		pr_info("tsuwork: work %u: stage %u of %u\n",
			item->id, stage + 1, item->stages);
		msleep(item->stage_ms);
		item->completed = stage + 1;
	}

	pr_info("tsuwork: work %u finished\n", item->id);
	WRITE_ONCE(item->state, TSUWORK_DONE);
}

int __init tsuwork_init(void)
{
	unsigned int i;
	int max_active = 1 + get_random_u32() % 3;

	tsuwork_queue = alloc_workqueue("tsuwork_queue", WQ_UNBOUND, max_active);
	if (!tsuwork_queue)
		return -ENOMEM;

	tsuwork_items_count = 4 + get_random_u32() % 3;
	tsuwork_items = kcalloc(tsuwork_items_count, sizeof(*tsuwork_items),
			       GFP_KERNEL);
	if (!tsuwork_items) {
		destroy_workqueue(tsuwork_queue);
		return -ENOMEM;
	}

	for (i = 0; i < tsuwork_items_count; ++i) {
		tsuwork_items[i].id = i + 1;
		tsuwork_items[i].stages = 3 + get_random_u32() % 4;
		tsuwork_items[i].stage_ms = 1000 + get_random_u32() % 1000;
		tsuwork_items[i].state = TSUWORK_CREATED;
		INIT_WORK(&tsuwork_items[i].work, tsuwork_work_handler);
	}

	for (i = 0; i < tsuwork_items_count; ++i) {
		tsuwork_items[i].state = TSUWORK_QUEUED;
		queue_work(tsuwork_queue, &tsuwork_items[i].work);
	}

	pr_info("tsuwork: %u works queued, max_active %d\n",
		tsuwork_items_count, max_active);
	return 0;
}

void __exit tsuwork_exit(void)
{
	unsigned int i;

	for (i = 0; i < tsuwork_items_count; ++i)
		WRITE_ONCE(tsuwork_items[i].cancel_requested, true);

	for (i = 0; i < tsuwork_items_count; ++i) {
		if (cancel_work_sync(&tsuwork_items[i].work))
			tsuwork_items[i].state = TSUWORK_CANCELLED;
	}

	flush_workqueue(tsuwork_queue);
	destroy_workqueue(tsuwork_queue);

	for (i = 0; i < tsuwork_items_count; ++i) {
		pr_info("tsuwork: work %u: %s, stages completed %u of %u\n",
			tsuwork_items[i].id,
			tsuwork_items[i].state == TSUWORK_DONE ?
				"finished" : "cancelled",
			tsuwork_items[i].completed, tsuwork_items[i].stages);
	}

	kfree(tsuwork_items);
	pr_info("tsuwork: all works finished or cancelled, module unloaded\n");
}

module_init(tsuwork_init);
module_exit(tsuwork_exit);