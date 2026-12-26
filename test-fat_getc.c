#include <stdint.h>
#include <stdio.h>
#include "libfat32.h"

static FILE *g_img;

static void fs_read(ADDR offset, void *buf, size_t size)
{
	fseek(g_img, (long)offset, SEEK_SET);
	fread(buf, 1, size, g_img);
}

int main(void)
{
	struct FAT_FS fs;

	g_img = fopen("testfile", "rb");
	fs.base = 0;
	fs.read = fs_read;
	fat_mount(&fs);

	struct FAT_FILE f = fat_open("m.mp3", &fs);
	for (ADDR i = 0; i < f.dir_entry.FileSize; i++)
		printf("%c", fat_getc(&f));
	return 0;
}
