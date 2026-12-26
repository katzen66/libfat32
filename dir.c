#include <stdint.h>
#include <stdio.h>
#include "libfat32.h"

static FILE *g_img;

static void fs_read(ADDR offset, void *buf, size_t size)
{
	fseek(g_img, (long)offset, SEEK_SET);
	fread(buf, 1, size, g_img);
}

static const char exp[] = {' ', 'K', 'M', 'G'};

int main(void)
{
	struct FS fs;
	struct Inode dir;

	g_img = fopen("testfile", "rb");
	fs.base = 0;
	fs.read = fs_read;
	fat_mount(&fs);

	struct FILE d = fat_open("", &fs);
	while (fat_readdir(&d, &dir)) {
		fprintf(stderr, "%.8s %.3s    ", (char *)dir.name, (char *)dir.name + 8);
		uint32_t fsize = (uint32_t)dir.size;
		uint8_t e = 0;
		while (fsize >= 1024) {
			e++;
			fsize /= 1024;
		}
		fprintf(stderr, "%u%c\n", (unsigned)fsize, exp[e]);
	}
	return 0;
}
