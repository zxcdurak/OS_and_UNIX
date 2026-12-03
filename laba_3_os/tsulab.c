#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/time.h>
#include <linux/timekeeping.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Egor D");
MODULE_DESCRIPTION("TSU lab: /proc/tsulab");

#define PROC_NAME "tsulab"
#define TOMSK_UTC_OFFSET (7 * 3600)

struct proc_dir_entry *tsulab_entry;

int tsulab_show(struct seq_file *m, void *v)
{
	time64_t now = ktime_get_real_seconds();
	time64_t session = mktime64(2027, 1, 9, 0, 0, 0) - TOMSK_UTC_OFFSET;
	time64_t left = session - now;

	if (left < 0)
		left = 0;

	seq_printf(m, "Seconds until session start: %lld\n", (long long)left);
	return 0;
}

int tsulab_open(struct inode *inode, struct file *file)
{
	return single_open(file, tsulab_show, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
const struct proc_ops tsulab_fops = {
	.proc_open    = tsulab_open,
	.proc_read    = seq_read,
	.proc_lseek   = seq_lseek,
	.proc_release = single_release,
};
#else
const struct file_operations tsulab_fops = {
	.owner   = THIS_MODULE,
	.open    = tsulab_open,
	.read    = seq_read,
	.llseek  = seq_lseek,
	.release = single_release,
};
#endif

int __init tsulab_init(void)
{
	tsulab_entry = proc_create(PROC_NAME, 0444, NULL, &tsulab_fops);
	if (!tsulab_entry)
		return -ENOMEM;

	pr_info("Welcome to the Tomsk State University\n");
	return 0;
}

void __exit tsulab_exit(void)
{
	proc_remove(tsulab_entry);
	pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);