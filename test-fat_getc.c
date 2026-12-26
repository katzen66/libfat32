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

	g_fs = fopen("testfile", "rb");
	load_BPB(0, &bpb, NULL);

	struct FAT_FILE f = fat_open("m.mp3", &bpb);
	for (ADDR i = 0; i < f.dir_entry.FileSize; i++)
		printf("%c", fat_getc(&f));
	return 0;
}
