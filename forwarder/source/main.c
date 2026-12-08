/*
YANBF
Copyright (C) 2022-present lifehackerhansol

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <3ds.h>
#include "../../../TWiLightMenu/universal/include/common/forwarderRequest.h"

int main(void) {
	const char *error = NULL;
	const char *request = "sdmc:/_nds/TWiLightMenu/forwarder.dat";
	const char *temporary = "sdmc:/_nds/TWiLightMenu/forwarder.tmp";
	u64 tid = 0x0004800453524C41ULL; // TWiLight's SRLA DSiWare booter, on NAND.
	Result result = romfsInit();
	const int romfsReady = R_SUCCEEDED(result);
	int amReady = 0;
	if (!romfsReady) {
		error = "Unable to open this forwarder's RomFS.";
		goto failed;
	}
	result = amInit();
	amReady = R_SUCCEEDED(result);
	if (!amReady) {
		error = "Unable to initialize title services.";
		goto failed;
	}
	AM_TitleEntry title;
	result = AM_GetTitleInfo(MEDIATYPE_NAND, 1, &tid, &title);
	if (R_FAILED(result)) {
		error = "TWiLight Menu++ is not installed on NAND.";
		goto failed;
	}
	char path[TWL_FORWARDER_MAX_PATH + 1];
	FILE *file = fopen("romfs:/path.txt", "rb");
	if (!file) {
		error = "This forwarder has no ROM path.";
		goto failed;
	}
	const int valid = readForwarderPath(file, path);
	const int closeError = fclose(file);
	if (!valid || closeError) {
		error = "Invalid ROM path in this forwarder.";
		goto failed;
	}
	/* TWiLight's directory must already exist. Do not create a partial installation. */
	if (!writeForwarderRequest(request, temporary, path)) {
		error = "Unable to write the TWiLight launch request.";
		goto failed;
	}
	amExit();
	romfsExit();
	// Let aptExit perform the jump instead of following a raw jump with normal app closure.
	aptSetChainloader(tid, MEDIATYPE_NAND);
	return 0;

failed:
	gfxInitDefault();
	consoleInit(GFX_TOP, NULL);
	printf("%s\n\n", error);
	if (R_FAILED(result)) printf("Result: %08lX\n\n", (unsigned long)result);
	printf("Press START to exit.");
	while (aptMainLoop()) {
		gspWaitForVBlank();
		hidScanInput();
		if (hidKeysDown() & KEY_START) break;
		gfxFlushBuffers();
		gfxSwapBuffers();
	}
	gfxExit();
	if (amReady) amExit();
	if (romfsReady) romfsExit();
	return 1;
}
