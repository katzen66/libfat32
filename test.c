#include <stdint.h>
#include <stdio.h>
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

	root = ((ADDR)bpb.RsvdSecCnt + (ADDR)bpb.NumFATs * bpb.SecPerFAT +
		(ADDR)(bpb.RootClus - 2) * bpb.SecPerClus) * bpb.BytsPerSec;
	load_Dir_Entry(root, &dir);

	fprintf(stderr, "Name:       %.11s\n", dir.Name);
	fprintf(stderr, "Attr:       0x%02x\n", (unsigned)(uint8_t)dir.Attr);
	fprintf(stderr, "FstClus:    %u\n", (unsigned)dir.FstClus);
	fprintf(stderr, "FileSize:   %u\n", (unsigned)dir.FileSize);
	return 0;
}
