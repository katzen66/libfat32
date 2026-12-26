#include <stdint.h>
#include <stdio.h>
#include "libfat32.h"

static FILE *g_fs;

void read_fs(ADDR offset, void *buf, size_t size)
{
	fseek(g_fs, (long)offset, SEEK_SET);
	fread(buf, 1, size, g_fs);
}
static const char exp[] = {' ', 'K', 'M', 'G'};
int main(void)
{
	struct BPB bpb;
	struct Dir_Entry dir;

	g_fs = fopen("testfile", "rb");
	load_BPB(0, &bpb, NULL);

	ADDR add = get_ClusterBeginAddr(bpb.RootClus, &bpb);
	uint32_t idx = 0;
	uint32_t dd = get_Dir_SIZE(bpb.RootClus, &bpb);
	for (uint32_t i = 0; i < dd; i++) {
		load_Dir_Entry(add, &dir);
		add = get_Dir_Entry_Addr(bpb.RootClus, ++idx, &bpb);
		if (dir.Name[0] != 0xE5 && dir.Attr != 0x0f) {
			fprintf(stderr, "%.8s %.3s    ", (char *)dir.Name, (char *)dir.Name + 8);
			uint32_t fsize = dir.FileSize;
			uint8_t e = 0;
			while (fsize >= 1024) {
				e++;
				fsize /= 1024;
			}
			fprintf(stderr, "%u%c\n", (unsigned)fsize, exp[e]);
		}
	}
	return 0;
}
