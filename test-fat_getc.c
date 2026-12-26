#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "libfat32.h"

static FILE *g_fs;

void read_fs(ADDR offset, void *buf, size_t size)
{
	fseek(g_fs, (long)offset, SEEK_SET);
	fread(buf, 1, size, g_fs);
}

int main(void)
{
	struct BPB bpb;
	struct Dir_Entry dir;
	ADDR root;

	g_fs = fopen("testfile", "rb");
	load_BPB(0, &bpb, NULL);

	fprintf(stderr, "BytsPerSec: %u\n", (unsigned)bpb.BytsPerSec);
	fprintf(stderr, "SecPerClus: %u\n", (unsigned)bpb.SecPerClus);
	fprintf(stderr, "RsvdSecCnt: %u\n", (unsigned)bpb.RsvdSecCnt);
	fprintf(stderr, "NumFATs:    %u\n", (unsigned)bpb.NumFATs);
	fprintf(stderr, "TotSec:     %u\n", (unsigned)bpb.TotSec);
	fprintf(stderr, "SecPerFAT:  %u\n", (unsigned)bpb.SecPerFAT);
	fprintf(stderr, "RootClus:   %u\n", (unsigned)bpb.RootClus);
  ADDR add = get_ClusterBeginAddr(bpb.RootClus, &bpb);
  uint32_t idx = 0;
  uint32_t dd = get_Dir_SIZE(bpb.RootClus, &bpb);
  for(uint32_t i = 0; i < dd; i++)
  {
	  load_Dir_Entry(add, &dir);
    add = get_Dir_Entry_Addr(bpb.RootClus, ++idx, &bpb);
    fprintf(stderr, "Name:       %.11s\n", (char *)dir.Name);
  	fprintf(stderr, "Attr:       0x%02x\n", (unsigned)(uint8_t)dir.Attr);
	  fprintf(stderr, "FstClus:    %u\n", (unsigned)dir.FstClus);
  	fprintf(stderr, "FileSize:   %u\n", (unsigned)dir.FileSize);
  }
  struct FAT_FILE f = fat_open("GOOMBA~1MP3", &bpb);
  for (ADDR i = 0; i < f.dir_entry.FileSize; i++)
  {
    printf("%c", fat_getc(&f));
  }
	return 0;
}
