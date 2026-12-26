#ifndef LIBFAT32_H
#define LIBFAT32_H

#include <stdint.h>
#include <stddef.h>
#include "mini-psx/FILE.h"

struct BPB
{
  uint16_t BytsPerSec;
  uint8_t SecPerClus;
  uint16_t RsvdSecCnt;
  uint8_t NumFATs;
  uint32_t TotSec;
  uint32_t SecPerFAT;
  uint32_t RootClus;
};

static inline struct BPB *fat_bpb(struct FS *fs)
{
  return (struct BPB *)fs->priv.bytes;
}
static inline const struct BPB *fat_bpb_const(const struct FS *fs)
{
  return (const struct BPB *)fs->priv.bytes;
}

void fat_mount(struct FS *fs);

enum FATSEEK_FROM
{
  FATSEEK_SET,
  FATSEEK_CUR,
  FATSEEK_END,
};

struct FILE fat_open(const char *path, struct FS *fs);
void fat_seek(struct FILE *file, long offset, enum FATSEEK_FROM whence);
int fat_getc(struct FILE *file);
int fat_read(void *buf, size_t nbytes, struct FILE *file);
int fat_readdir(struct FILE *dir, struct Inode *out);

#endif
