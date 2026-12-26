#include <stdint.h>
#include <endian.h>
#include <sys/types.h>
#include <unistd.h>
#include "libfat32.h"

struct FIELD
{
  ADDR off;
  ADDR SIZE;
};
typedef struct FIELD FIELD;
#define CONST_FIELD(name, offset, size) static const FIELD name = {.off = offset, .SIZE = size};
// BPB common
CONST_FIELD(BPB_BytsPerSec, 11, 2)  // bytes per sector
CONST_FIELD(BPB_SecPerClus, 13, 1)  // sectors per cluster
CONST_FIELD(BPB_RsvdSecCnt, 14, 2)  // reserved sector count (starting at first sector)
CONST_FIELD(BPB_NumFATs, 16, 1)     // number of FileAllocationTables
CONST_FIELD(BPB_TotSec32, 32, 4)    // total sectior count on volume

// Extended BPB (FAT32)
CONST_FIELD(BPB_FATSz32, 36, 4)     // sectors per FAT
CONST_FIELD(BPB_RootClus, 44, 4)    // cluster number of first cluster of root dir

static inline void load_field_buf(const struct FAT_FS *fs, ADDR base, const FIELD f, void *buf)
{
  fs->read(fs->base + base + f.off, buf, f.SIZE);
}
static inline uint32_t load_field(const struct FAT_FS *fs, ADDR base, const FIELD f) {
    switch (f.SIZE) {
    case 1: { uint8_t  v; load_field_buf(fs, base, f, &v); return v; }
    case 2: { uint16_t v; load_field_buf(fs, base, f, &v); return le16toh(v); }
    case 4: { uint32_t v; load_field_buf(fs, base, f, &v); return le32toh(v); }
    default: return 0;
    }
}
void fat_mount(struct FAT_FS *fs)
{
  fs->bpb.BytsPerSec = load_field(fs, 0, BPB_BytsPerSec);
  fs->bpb.SecPerClus = load_field(fs, 0, BPB_SecPerClus);
  fs->bpb.RsvdSecCnt = load_field(fs, 0, BPB_RsvdSecCnt);
  fs->bpb.NumFATs = load_field(fs, 0, BPB_NumFATs);
  fs->bpb.TotSec = load_field(fs, 0, BPB_TotSec32);
  fs->bpb.SecPerFAT = load_field(fs, 0, BPB_FATSz32);
  fs->bpb.RootClus = load_field(fs, 0, BPB_RootClus);
}
static ADDR get_ThisFATEntOffset(uint32_t N, const struct BPB *bpb)
{
  return (N * 4) % bpb->BytsPerSec;
}
static uint32_t get_ThisFatSecNum(uint32_t N, const struct BPB *bpb)
{
  return bpb->RsvdSecCnt + (N * 4 / bpb->BytsPerSec);
}
static uint32_t get_FAT32ClusEntryVal(uint32_t N, const struct FAT_FS *fs)
{
  ADDR addr = (get_ThisFatSecNum(N, &fs->bpb) * fs->bpb.BytsPerSec);
  addr += get_ThisFATEntOffset(N, &fs->bpb);
  uint32_t val; fs->read(fs->base + addr, &val, sizeof(val));
  return le32toh(val) & 0x0FFFFFFF;
}
static ADDR get_ClusterSize(const struct BPB *bpb) {return (ADDR)bpb->SecPerClus*(ADDR)bpb->BytsPerSec;}
static uint32_t get_FirstDataSector(const struct BPB *bpb)
{
  return bpb->RsvdSecCnt + (bpb->NumFATs * bpb->SecPerFAT);
}
static ADDR get_ClusterBeginAddr(uint32_t clst, const struct BPB *bpb)
{
  return (ADDR)(get_FirstDataSector(bpb) + ((clst - 2)*bpb->SecPerClus))*bpb->BytsPerSec;
}
CONST_FIELD(DIR_Name, 0, 11)
CONST_FIELD(Dir_Attr, 11, 1)
CONST_FIELD(DIR_FstClusHI, 20, 2)
CONST_FIELD(DIR_FstClusLO, 26, 2)
CONST_FIELD(DIR_FileSize, 28, 4)
static void load_Dir_Entry(const struct FAT_FS *fs, ADDR DirAddr, struct Dir_Entry *dir)
{
  load_field_buf(fs, DirAddr, DIR_Name, dir->Name);
  dir->Attr = load_field(fs, DirAddr, Dir_Attr);
  dir->FstClus = load_field(fs, DirAddr, DIR_FstClusHI) << (8*DIR_FstClusLO.SIZE);
  dir->FstClus &= 0xFFFF0000;
  dir->FstClus |= load_field(fs, DirAddr, DIR_FstClusLO);
  dir->FileSize = load_field(fs, DirAddr, DIR_FileSize);
}
static inline uint32_t get_NextCluster(uint32_t Cluster, const struct FAT_FS *fs)
{
  uint32_t fatval = get_FAT32ClusEntryVal(Cluster, fs);
  if((fatval & 0xFFFFFFF8) == 0xFFFFFFF8 || fatval == 0 || fatval == 0xFFFFFF7)
    return 0;
  return fatval;
}
const ADDR Dir_Entry_SIZE = 32;
static ADDR get_Dir_Entry_Addr(const struct FAT_FS *fs, uint32_t FirstCluster, uint32_t dir_id)
{
  ADDR ClusterSize = get_ClusterSize(&fs->bpb);
  uint32_t ClusterId = ((ADDR)dir_id * (ADDR)Dir_Entry_SIZE) / ClusterSize;
  ADDR offInCluster  = ((ADDR)dir_id * (ADDR)Dir_Entry_SIZE) % ClusterSize;
  for(uint32_t i = 0; i < ClusterId && FirstCluster; i++)
    FirstCluster = get_NextCluster(FirstCluster, fs);
  if(!FirstCluster) return 0;
  return get_ClusterBeginAddr(FirstCluster, &fs->bpb) + offInCluster;
}
static void Mstrncpy(uint8_t *dest, uint8_t *src, uint8_t n)
{
  for(uint8_t i = 0; i < n; i++)
    dest[i] = src[i];
  dest[n] = '\0';
}
static uint8_t cmp_buf(uint8_t *a, uint8_t *b, uint8_t mlx)
{
  for(uint8_t i = 0; i < mlx; i++)
    if(a[i] != b[i]) return 0;
  return 0x0F;
}
static char *Mstrchr(char *str, const char delim)
{
  while( *str && *str != delim) str++;
  return str;
}
static void Path_transform(char *path, char *human)
{
  char *point = Mstrchr(human, '.'); 
  for(int i = 0; i < 11; i++) path[i] = ' ';
  for(int i = 0; i < 8 && &human[i] < point; i++)
    path[i] = ('a' <= human[i] && human[i] <= 'z') ? (human[i] - 'a' + 'A') : human[i];
  if(*point != '.') return;
  for(int i = 8, j = 1; i < 11 && point[j]; i++, j++)
    path[i] = ('a' <= point[j] && point[j] <= 'z') ? (point[j] - 'a' + 'A') : point[j];
}
static ADDR get_Path_Dir_Entry_Addr(const struct FAT_FS *fs, const char *path)
{
  struct Dir_Entry dir;
  uint32_t cluster = fs->bpb.RootClus;
  ADDR add = 0;
  while (*path)
  {
    const char *end = Mstrchr((char *)path, '/');
    uint8_t top_path[13]; Mstrncpy(top_path, (uint8_t *)path, (uint8_t)(end - path));
    uint8_t pth[12];
    Path_transform((char *)pth, (char *)top_path);
    add = get_ClusterBeginAddr(cluster, &fs->bpb);
    uint32_t idx = 0;
    uint8_t found = 0;
    while (add)
    {
      load_Dir_Entry(fs, add, &dir);
      if (dir.Name[0] == 0x00) return 0;
      if (dir.Name[0] != 0xE5 && dir.Attr != 0x0f
          && cmp_buf(dir.Name, pth, 11))
      {
        cluster = dir.FstClus;
        found = 1;
        break;
      }
      add = get_Dir_Entry_Addr(fs, cluster, ++idx);
    }
    if (!found) return 0;
    path = end + (*end == '/');
  }
  return add;
}
static void copy_cluster_chain(const struct FAT_FS *fs, uint8_t *buf, ADDR *start_offset, ADDR nbytes, uint32_t *cluster)
{
  ADDR pos = 0;
  ADDR csz = get_ClusterSize(&fs->bpb);
  while (*cluster && pos < nbytes)
  {
    ADDR caddr = get_ClusterBeginAddr(*cluster, &fs->bpb);
    ADDR chunk = csz - *start_offset;
    if (chunk > nbytes - pos) chunk = nbytes - pos;
    fs->read(fs->base + caddr + *start_offset, buf + pos, (size_t)chunk);
    pos += chunk;
    *start_offset += chunk;
    if (*start_offset == csz)
    {
      *start_offset = 0;
      *cluster = get_NextCluster(*cluster, fs);
    }
  }
}
struct FAT_FILE fat_open(const char *path, const struct FAT_FS *fs)
{
  struct FAT_FILE f;
  f.fs = fs;
  if(!*path)
  {
    *f.dir_entry.Name = '\0';
    f.dir_entry.Attr = 0x10;
    f.dir_entry.FileSize = 0;
    f.dir_entry.FstClus = fs->bpb.RootClus;
  }
  else load_Dir_Entry(fs, get_Path_Dir_Entry_Addr(fs, path), &f.dir_entry);
  f.cluster = f.dir_entry.FstClus;
  f.io_addr = get_ClusterBeginAddr(f.cluster, &fs->bpb);
  f.file_addr = 0;
  return f;
}
void fat_seek(struct FAT_FILE *file, long off, enum FATSEEK_FROM whence)
{
  ADDR addr;
  switch(whence)
  {
    case FATSEEK_SET: addr = 0; break;
    case FATSEEK_CUR: addr = file->file_addr; break;
    case FATSEEK_END: addr = file->dir_entry.FileSize; break;
  }
  addr += off;
  ADDR csz = get_ClusterSize(&file->fs->bpb);
  ADDR skip = addr / csz - (addr < file->file_addr ? 0 : (file->file_addr/ csz ));
  ADDR in_cluster = addr % csz;
  file->cluster = (addr < file->file_addr ? file->dir_entry.FstClus : file->cluster);
  for (ADDR i = 0; i < skip && file->cluster; i++)
    file->cluster = get_NextCluster(file->cluster, file->fs);
  file->io_addr = get_ClusterBeginAddr(file->cluster, &file->fs->bpb) + in_cluster;
  file->file_addr = addr;
}
int fat_getc(struct FAT_FILE *file)
{
  uint8_t val;
  file->fs->read(file->fs->base + file->io_addr, &val, 1);
  file->file_addr++, file->io_addr++;
  if(file->file_addr % get_ClusterSize(&file->fs->bpb) == 0)
  {
    file->cluster = get_NextCluster(file->cluster, file->fs);
    file->io_addr = get_ClusterBeginAddr(file->cluster, &file->fs->bpb);
  }
  return (int)val;
}
int fat_read(void *buf, size_t nbytes, struct FAT_FILE *file)
{
  ADDR csz = get_ClusterSize(&file->fs->bpb);
  ADDR strt = file->file_addr % csz;
  ADDR remaining = 0;
  if (file->file_addr < file->dir_entry.FileSize)
    remaining = file->dir_entry.FileSize - file->file_addr;
  if ((ADDR)nbytes > remaining) nbytes = (size_t)remaining;
  copy_cluster_chain(file->fs, (uint8_t *)buf, &strt, (ADDR)nbytes, &file->cluster);
  if (file->cluster)
    file->io_addr = strt + get_ClusterBeginAddr(file->cluster, &file->fs->bpb);
  file->file_addr += nbytes;
  return (int)nbytes;
}
int fat_readdir(struct FAT_FILE *dir, struct Dir_Entry *out)
{
  do
  {
    load_Dir_Entry(dir->fs, dir->io_addr, out);
    if(*out->Name == 0x00) return 0;
    dir->file_addr += Dir_Entry_SIZE;
    dir->io_addr += Dir_Entry_SIZE;
    if(dir->file_addr % get_ClusterSize(&dir->fs->bpb) == 0)
    {
      dir->cluster = get_NextCluster(dir->cluster, dir->fs);
      dir->io_addr = get_ClusterBeginAddr(dir->cluster, &dir->fs->bpb);
    }
  }
  while(out->Attr == 0x0F || *out->Name == 0xE5);
  return 1;
}
