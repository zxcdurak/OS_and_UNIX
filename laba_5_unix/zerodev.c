#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/blkdev.h>
#include <linux/blk-mq.h>
#include <linux/highmem.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Egor D");
MODULE_DESCRIPTION("TSU lab: block device emulating /dev/zero");

#define ZD_NAME    "zerodev"
#define ZD_SECTORS (2UL * 1024 * 1024)

int zd_major;
struct gendisk *zd_disk;
struct blk_mq_tag_set zd_tag_set;

blk_status_t zd_queue_rq(struct blk_mq_hw_ctx *hctx,
    const struct blk_mq_queue_data *bd)
{
    struct request *rq = bd->rq;
    struct req_iterator iter;
    struct bio_vec bvec;
    blk_status_t status = BLK_STS_OK;

    blk_mq_start_request(rq);

    if (req_op(rq) == REQ_OP_READ) {
        rq_for_each_segment(bvec, rq, iter)
            memzero_page(bvec.bv_page, bvec.bv_offset, bvec.bv_len);
    } else {
        status = BLK_STS_IOERR;
    }

    blk_mq_end_request(rq, status);
    return BLK_STS_OK;
}

const struct blk_mq_ops zd_mq_ops = {
    .queue_rq = zd_queue_rq,
};

const struct block_device_operations zd_fops = {
    .owner = THIS_MODULE,
};

int __init zd_init(void)
{
    int ret;

    zd_major = register_blkdev(0, ZD_NAME);
    if (zd_major < 0)
        return zd_major;

    zd_tag_set.ops = &zd_mq_ops;
    zd_tag_set.nr_hw_queues = 1;
    zd_tag_set.queue_depth = 128;
    zd_tag_set.numa_node = NUMA_NO_NODE;

    ret = blk_mq_alloc_tag_set(&zd_tag_set);
    if (ret)
        goto err_unreg;

    zd_disk = blk_mq_alloc_disk(&zd_tag_set, NULL);
    if (IS_ERR(zd_disk)) {
        ret = PTR_ERR(zd_disk);
        goto err_tagset;
    }

    zd_disk->major = zd_major;
    zd_disk->first_minor = 0;
    zd_disk->minors = 1;
    zd_disk->flags |= GENHD_FL_NO_PART;
    zd_disk->fops = &zd_fops;
    snprintf(zd_disk->disk_name, DISK_NAME_LEN, ZD_NAME);

    set_capacity(zd_disk, ZD_SECTORS);
    set_disk_ro(zd_disk, 1);

    ret = add_disk(zd_disk);
    if (ret)
        goto err_disk;

    pr_info("zerodev: major %d\n", zd_major);
    return 0;

err_disk:
    put_disk(zd_disk);
err_tagset:
    blk_mq_free_tag_set(&zd_tag_set);
err_unreg:
    unregister_blkdev(zd_major, ZD_NAME);
    return ret;
}

void __exit zd_exit(void)
{
    del_gendisk(zd_disk);
    put_disk(zd_disk);
    blk_mq_free_tag_set(&zd_tag_set);
    unregister_blkdev(zd_major, ZD_NAME);
    pr_info("zerodev: module unloaded\n");
}

module_init(zd_init);
module_exit(zd_exit);