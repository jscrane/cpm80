#pragma once

#include "disk.h"

class FlashDisk: public Disk {
public:
	FlashDisk(const char *programs): _programs(programs) {}
	void reset() override;
	void set_programs(const char *programs) { _programs = programs; }

protected:
	bool _open(uint8_t drive_id) override;
	bool _seek(long pos) override;
	int _read(uint8_t *buf, size_t len) override;
	int _write(const uint8_t *buf, size_t len) override;

private:
	const char *_programs;
	const char *path_to(const char *);
	uint32_t size(const char *);
};
