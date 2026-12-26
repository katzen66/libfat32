typedef uint64_t ADDR;
typedef uint8_t BYTE;
void read_fs(ADDR offset, void *buf, size_t size);
struct FIELD
{
  ADDR off;
  ADDR SIZE;
};
typedef struct FIELD FIELD;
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

#define CONST_FIELD(name, offset, size) static const FIELD name = {.off = offset, .SIZE = size};
ADDR get_ThisFATEntOffset(uint32_t N, const struct BPB *bpb);
uint32_t get_ThisFatSecNum(uint32_t N, const struct BPB *bpb);
uint32_t get_FatSecNum(uint8_t FAT, uint32_t N, const struct BPB *bpb);
ADDR get_ClusterSize(const struct BPB *bpb);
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
ADDR get_Path_Dir_Entry_Addr(uint8_t *path, const struct BPB *bpb);
void copy_cluster_chain(uint8_t *buf, ADDR *start_offset, ADDR nbytes, uint32_t *cluster, const struct BPB *bpb);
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

void copy_file_buf(uint8_t *buf, ADDR off, ADDR nbytes, struct Dir_Entry dir, const struct BPB *bpb);
