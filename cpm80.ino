#include <SPI.h>

#include <r65emu.h>
#include <debugging.h>
#include <flash_storage.h>
#include <display.h>

#include "config.h"
#include PROCESSOR_H
#include "io.h"
#include "flash_disk.h"
#include "banked_memory.h"

#if defined(USE_SPIRAM)
#include <spiram.h>
#endif

#if defined(USE_HOST_DISPLAY)
#include <hw_serial_dsp.h>
static hw_serial_dsp screen(Serial);
#else
#include "cpm_text_dsp.h"
#include "ansi_dsp.h"

static Display display;
static cpm_text_dsp text(display, FG_COLOUR, BG_COLOUR, ORIENT);
static ansi_dsp<cpm_text_dsp> screen(text);
#endif

FlashDisk disk(PROGRAMS);
BankedMemory memory;
processor_t cpu(memory);
Arduino machine(cpu);
IO io(memory, machine.console_keyboard(), screen, disk);

#if defined(RAM_PAGES)
ram<> pages[RAM_PAGES];
#endif

static void error(const char *e) {
	ERR(e);
	screen.status(e);
}

static void reset(bool disk) {

	if (!disk) {
		error("Disk initialisation failed");
		return;
	}

#if defined(BOOT_MENU) && defined(USE_SD)
	static char choice[64];
	if (!choice[0])
		strncpy(choice, PROGRAMS, sizeof(choice));
	File boot = DISK.open(BOOT_MENU, FILE_READ);
	if (boot) {
		io.puts("\033[2J\033[Hboot:\r\n\r\n");
		int i = 0;
		char names[10][32];
		while (i < 10) {
			File p = boot.openNextFile();
			if (!p)
				break;
			if (p.isDirectory()) {
				strncpy(names[i], p.name(), sizeof(names[i]));
				char def[64];
				snprintf(def, sizeof(def), BOOT_MENU "/%s", names[i]);
				io.putchar(strncmp(def, choice, sizeof(def))? ' ': '>');
				io.putchar('0' + i); io.putchar(' ');
				io.puts(names[i]);
				io.putchar('\r'); io.putchar('\n');
				i++;
			}
			p.close();
		}
		boot.close();

		for (;;) {
			uint8_t c = io.getchar();
			if (c == '\r')
				break;
			if (c >= '0' && c < '0' + i) {
				snprintf(choice, sizeof(choice), BOOT_MENU "/%s", names[c - '0']);
				::disk.set_programs(choice);
				break;
			}
		}
	}
#endif

	io.reset();
}

static bool debug_cpu;

static constexpr const char *chkpt = PROGRAMS "machine.chk";

static void function_key(uint16_t fn) {
	switch (fn) {
	case F1:
		machine.reset();
		break;
	case F6:
		if (!flash_checkpoint(chkpt))
			error("Disk checkpoint failed");
		break;
	case F7:
		if (!flash_restore(chkpt))
			error("Disk restore failed");
		break;
	case F9:
		screen.statusf("%dHz", machine.current_speed());
		break;
	case F10:
		debug_cpu = !debug_cpu;
		break;
	}
}

void setup(void) {

	cpu.set_port_out_handler([](uint16_t port, uint8_t b) { io.out(port, b); });
	cpu.set_port_in_handler([](uint16_t port) { return io.in(port); });

	machine.begin();

	io.begin();
	io.register_timer_interrupt_handler([]() { cpu.irq(0xff); });
	io.register_fnkey_handler(function_key);

	DBG_INI("RAM:	%dkB at 0x%04x", RAM_PAGES, RAM_BASE);
	for (unsigned i = 0; i < RAM_PAGES; i++)
		memory.put(pages[i], RAM_BASE + 1024*i);

#if defined(USE_SPIRAM)
	DBG_INI("SpiRAM: %dkB at 0x%04x", SPIRAM_EXTENT / 1024, SPIRAM_BASE);
	memory.put(sram, SPIRAM_BASE, SPIRAM_EXTENT);
#endif

	machine.set_cpu_debugging([]() { return debug_cpu; });
	machine.register_reset_handler(reset);
	machine.reset();
}

void loop(void) {

	machine.run(CLK_4MHZ);
}
