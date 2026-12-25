#include <stdint.h>
#include <endian.h>
#include <unistd.h>
#include "libfat32.h"
// BPB common
CONST_FIELD(BPB_BytsPerSec, 11, 2)  // bytes per sector
CONST_FIELD(BPB_SecPerClus, 13, 1)  // sectors per cluster
CONST_FIELD(BPB_RsvdSecCnt, 14, 2)  // reserved sector count (starting at first sector)
CONST_FIELD(BPB_NumFATs, 16, 1)     // number of FileAllocationTables
CONST_FIELD(BPB_TotSec32, 32, 4)    // total sectior count on volume

// Extended BPB (FAT32)
CONST_FIELD(BPB_FATSz32, 36, 4)     // sectors per FAT
CONST_FIELD(BPB_RootClus, 44, 4)    // cluster number of first cluster of root dir

static inline void load_field_buf(ADDR base, const FIELD f, void *buf)
{
  read_fs(base + f.off, buf, f.SIZE);
}
static inline uint32_t load_field(ADDR base, const FIELD f) {
    switch (f.SIZE) {
    case 1: { uint8_t  v; load_field_buf(base, f, &v); return v; }
    case 2: { uint16_t v; load_field_buf(base, f, &v); return le16toh(v); }
    case 4: { uint32_t v; load_field_buf(base, f, &v); return le32toh(v); }
    default: return 0;
    }
}
void load_BPB(ADDR addr, struct BPB *part, void *buf)
{
  part->BytsPerSec = load_field(addr, BPB_BytsPerSec);
  part->SecPerClus = load_field(addr, BPB_SecPerClus);
  part->RsvdSecCnt = load_field(addr, BPB_RsvdSecCnt);
  part->NumFATs = load_field(addr, BPB_NumFATs);
  part->TotSec = load_field(addr, BPB_TotSec32);
  part->SecPerFAT = load_field(addr, BPB_FATSz32);
  part->RootClus = load_field(addr, BPB_RootClus);
}
ADDR get_ThisFATEntOffset(uint32_t N, const struct BPB *bpb)
{
  return (N * 4) % bpb->BytsPerSec;
}
uint32_t get_ThisFatSecNum(uint32_t N, const struct BPB *bpb)
{
  return bpb->RsvdSecCnt + (N * 4 / bpb->BytsPerSec);
}
uint32_t get_FatSecNum(uint8_t FAT, uint32_t N, const struct BPB *bpb)
{
  return (FAT * bpb->SecPerFAT) + get_ThisFatSecNum(N, bpb);
}
uint32_t get_FAT32ClusEntryVal(uint32_t N, const struct BPB *bpb)
{
  ADDR addr = (get_ThisFatSecNum(N, bpb) * bpb->BytsPerSec);
  addr += get_ThisFATEntOffset(N, bpb);
  uint32_t val; read_fs(addr, &val, sizeof(val));
  return le32toh(val) & 0x0FFFFFFF;
}
static inline ADDR get_ClusterSize(const struct BPB *bpb) {return (ADDR)bpb->SecPerClus*(ADDR)bpb->BytsPerSec;}
uint32_t get_FirstDataSector(const struct BPB *bpb)
{
  return bpb->RsvdSecCnt + (bpb->NumFATs * bpb->SecPerFAT);
}
ADDR get_ClusterBeginAddr(uint32_t clst, const struct BPB *bpb)
{
  return (ADDR)(get_FirstDataSector(bpb) + ((clst - 2)*bpb->SecPerClus))*bpb->BytsPerSec;
}
CONST_FIELD(DIR_Name, 0, 11)
CONST_FIELD(Dir_Attr, 11, 1)
CONST_FIELD(DIR_FstClusHI, 20, 2)
CONST_FIELD(DIR_FstClusLO, 26, 2)
CONST_FIELD(DIR_FileSize, 28, 4)
void load_Dir_Entry(ADDR DirAddr, struct Dir_Entry *dir)
{
  load_field_buf(DirAddr, DIR_Name, dir->Name);
  dir->Attr = load_field(DirAddr, Dir_Attr);
  dir->FstClus = load_field(DirAddr, DIR_FstClusHI) << (8*DIR_FstClusLO.SIZE);
  dir->FstClus &= 0xFFFF0000;
  dir->FstClus |= load_field(DirAddr, DIR_FstClusLO);
  dir->FileSize = load_field(DirAddr, DIR_FileSize);
}
static inline uint32_t get_NextCluster(uint32_t Cluster, const struct BPB *bpb)
{
  uint32_t fatval = get_FAT32ClusEntryVal(Cluster, bpb);
  if((fatval & 0xFFFFFFF8) == 0xFFFFFFF8 || fatval == 0 || fatval == 0xFFFFFF7)
    return 0;
  return fatval;
}
const ADDR Dir_Entry_SIZE = 32;
ADDR get_Dir_Entry_Addr(uint32_t FirstCluster, uint32_t dir_id, const struct BPB *bpb)
{
  ADDR ClusterSize = get_ClusterSize(bpb);
  uint32_t ClusterId = ((ADDR)dir_id * (ADDR)Dir_Entry_SIZE) / ClusterSize;
  ADDR offInCluster  = ((ADDR)dir_id * (ADDR)Dir_Entry_SIZE) % ClusterSize;
  for(uint32_t i = 0; i < ClusterId && FirstCluster; i++)
    FirstCluster = get_NextCluster(FirstCluster, bpb);
  if(!FirstCluster) return 0;
  return get_ClusterBeginAddr(FirstCluster, bpb) + offInCluster;
}
uint32_t get_Dir_SIZE(uint32_t FirstCluster, const struct BPB *bpb)
{ 
  uint32_t sz = 0;
  uint8_t buf;
  while(FirstCluster)
  {
    ADDR ClusterAddress = get_ClusterBeginAddr(FirstCluster, bpb);
    ADDR offInCluster = 0;
    do
    {
      read_fs(ClusterAddress + offInCluster, &buf, 1);
      offInCluster += Dir_Entry_SIZE;
      if(buf == 0) return sz;
      sz++;
    }
    while(offInCluster < get_ClusterSize(bpb));
    FirstCluster = get_NextCluster(FirstCluster, bpb);
  }
  return sz;
}
