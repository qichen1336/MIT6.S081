// Buffer cache.
//
// The buffer cache is a linked list of buf structures holding
// cached copies of disk block contents.  Caching disk blocks
// in memory reduces the number of disk reads and also provides
// a synchronization point for disk blocks used by multiple processes.
//
// Interface:
// * To get a buffer for a particular disk block, call bread.
// * After changing buffer data, call bwrite to write it to disk.
// * When done with the buffer, call brelse.
// * Do not use the buffer after calling brelse.
// * Only one process at a time can use a buffer,
//     so do not keep them longer than necessary.

#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "riscv.h"
#include "defs.h"
#include "fs.h"
#include "buf.h"
#define NBUCKET 13 // hash table bucket number
#define HASH(x) ((uint)x % NBUCKET)
struct
{
  struct spinlock lock;
  struct spinlock bucket_lock[NBUCKET];
  struct buf buf[NBUF];

  // Linked list of all buffers, through prev/next.
  // Sorted by how recently the buffer was used.
  // head.next is most recent, head.prev is least.
  struct buf head[NBUCKET];
} bcache;

void binit(void)
{
  struct buf *b;
  char lockbf[8];
  for (int i = 0; i < NBUCKET; i++)
  {
    snprintf(lockbf, sizeof(lockbf), "bcache%d", i);
    initlock(&bcache.bucket_lock[i], lockbf);
    // Create linked list of buffers
    bcache.head[i].prev = &bcache.head[i];
    bcache.head[i].next = &bcache.head[i];
  }
  initlock(&bcache.lock, "bcache");

  for (b = bcache.buf; b < bcache.buf + NBUF; b++)
  {
    // bucket 0 is randomly selected
    b->next = bcache.head[0].next;
    b->prev = &bcache.head[0];
    initsleeplock(&b->lock, "buffer");
    bcache.head[0].next->prev = b;
    bcache.head[0].next = b;
  }
}

// static struct buf *
// bget(uint dev, uint blockno)
// {
//   struct buf *b;
//   uint bucket_idx = HASH(blockno);

//   acquire(&bcache.bucket_lock[bucket_idx]);
//   // Is the block already cached?
//   for (b = bcache.head[bucket_idx].next; b != &bcache.head[bucket_idx]; b = b->next)
//   {
//     if (b->dev == dev && b->blockno == blockno)
//     {
//       b->refcnt++;
//       release(&bcache.bucket_lock[bucket_idx]);
//       acquiresleep(&b->lock);
//       return b;
//     }
//   }
//   // 如果你在这里就release(&bcache.bucket_lock[bucket_idx]); 很容易改变这样一种invariant，那就是你说这里没有，谁能保证没有？ 万一后面又有了呢？？
//   // invariant , 你要好好理解一个invariant
// 你在仍然需要保持invariant的时候放开了锁
// 不应该用这种方式避免死锁！！！！

//   struct buf *result = 0;
//   int i;
//   for ( i = (bucket_idx + 1) % NBUCKET; i != bucket_idx; i = (i + 1) % NBUCKET)
//   {
//     if (i!=bucket_idx) acquire(&bcache.bucket_lock[i]);
//     for (b = bcache.head[i].next; b != &bcache.head[i]; b = b->next)
//     {
//       if (b->refcnt == 0)
//       {
//         result = b;
//       }
//       if (result != 0)
//       {
//         result->prev->next = result->next;
//         result->next->prev = result->prev;
//         result->next = bcache.head[bucket_idx].next;
//         result->prev = &bcache.head[bucket_idx];
//         bcache.head[bucket_idx].next->prev = result;
//         bcache.head[bucket_idx].next = result;

//         result->dev = dev;
//         result->blockno = blockno;
//         result->valid = 0;
//         result->refcnt = 1;

//         if (i!=bucket_idx) release(&bcache.bucket_lock[i]);
//         release(&bcache.bucket_lock[bucket_idx]);
//         acquiresleep(&result->lock);
//         return result;
//       }
//     }
//     if (i!=bucket_idx) release(&bcache.bucket_lock[i]);
//   }
//   release(&bcache.bucket_lock[bucket_idx]);
//   panic("bget: no buffers");

// }

static struct buf *
bget(uint dev, uint blockno)
{
  struct buf *b;
  uint bucket_idx = HASH(blockno);
  struct buf *result = 0;

  acquire(&bcache.bucket_lock[bucket_idx]);
  // Is the block already cached?
  for (b = bcache.head[bucket_idx].next; b != &bcache.head[bucket_idx]; b = b->next)
  {
    if (b->dev == dev && b->blockno == blockno)
    {
      b->refcnt++;
      release(&bcache.bucket_lock[bucket_idx]);
      acquiresleep(&b->lock);
      return b;
    }
    if (b->refcnt == 0)
      result = b;
  }
  // 加上锁本身就会关中断！！！
  
  for (int i = (bucket_idx + 1) % NBUCKET; i != bucket_idx; i = (i + 1) % NBUCKET){
    acquire(&bcache.bucket_lock[i]);
    for (b = bcache.head[i].next; b != &bcache.head[i]; b = b->next){
      if (b->refcnt == 0){
        result = b;
      }
      if (result) {
        result->prev->next = result->next;
        result->next->prev = result->prev;
        result->next = bcache.head[bucket_idx].next;
        result->prev = &bcache.head[bucket_idx];
        bcache.head[bucket_idx].next->prev = result;
        bcache.head[bucket_idx].next = result;

        result->dev = dev;
        result->blockno = blockno;
        result->valid = 0;
        result->refcnt = 1;
        release(&bcache.bucket_lock[i]);
        release(&bcache.bucket_lock[bucket_idx]);
        acquiresleep(&result->lock);
        return result;
      }
    }
    release(&bcache.bucket_lock[i]);
  }
  release(&bcache.bucket_lock[bucket_idx]);
  panic("bget: no buffers");
}

// Return a locked buf with the contents of the indicated block.
struct buf *
bread(uint dev, uint blockno)
{
  struct buf *b;

  b = bget(dev, blockno);
  if (!b->valid)
  {
    virtio_disk_rw(b, 0);
    b->valid = 1;
  }
  return b;
}

// Write b's contents to disk.  Must be locked.
void bwrite(struct buf *b)
{
  if (!holdingsleep(&b->lock))
    panic("bwrite");
  virtio_disk_rw(b, 1);
}

// Release a locked buffer.
// Move to the head of the most-recently-used list.
void brelse(struct buf *b)
{
  if (!holdingsleep(&b->lock))
    panic("brelse");

  releasesleep(&b->lock);

  uint bucketID = HASH(b->blockno);
  acquire(&bcache.bucket_lock[bucketID]);
  b->refcnt--;
  release(&bcache.bucket_lock[bucketID]);
}

void bpin(struct buf *b)
{
  uint bucketID = HASH(b->blockno);
  acquire(&bcache.bucket_lock[bucketID]);
  b->refcnt++;
  release(&bcache.bucket_lock[bucketID]);
}

void bunpin(struct buf *b)
{
  uint bucketID = HASH(b->blockno);
  acquire(&bcache.bucket_lock[bucketID]);
  b->refcnt--;
  release(&bcache.bucket_lock[bucketID]);
}
