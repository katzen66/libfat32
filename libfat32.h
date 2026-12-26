#include <stdint.h>
#include <stddef.h>
typedef uint64_t ADDR;
void read_fs(ADDR offset, void *buf, size_t size);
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

void load_BPB(ADDR addr, struct BPB *part, void *buf);

ADDR get_ClusterBeginAddr(uint32_t clst, const struct BPB *bpb);
struct Dir_Entry
{
  unsigned char Name[11];
  uint8_t Attr;
  uint32_t FstClus;
  uint32_t FileSize;
};
void load_Dir_Entry(ADDR addr, struct Dir_Entry *dir);
ADDR get_Dir_Entry_Addr(uint32_t FirstCluster, uint32_t dir_id, const struct BPB *bpb);
uint32_t get_Dir_SIZE(uint32_t FirstCluster, const struct BPB *bpb);
struct FAT_FILE
{
  const struct BPB *bpb;
  struct Dir_Entry dir_entry;
  uint32_t cluster;
  ADDR io_addr, file_addr;
};
enum FATSEEK_FROM
{
  FATSEEK_SET,
  FATSEEK_CUR,
  FATSEEK_END,
};
struct FAT_FILE fat_open(const char *path, const struct BPB *bpb);
void fat_seek(struct FAT_FILE *file, long offset, enum FATSEEK_FROM whence);
int fat_getc(struct FAT_FILE *file);
int fat_read(void *buf, size_t nbytes, struct FAT_FILE *file);
int fat_readdir(struct FAT_FILE *dir, struct Dir_Entry *out);
