#include <stdint.h>

#include <flash_storage.h>
#include <machine.h>
#include <debugging.h>
#include <arduinomachine.h>

#include "flash_disk.h"

#define IMAGE_LEN	20

static File drive;
static char images[DRIVES][IMAGE_LEN];

const char *FlashDisk::path_to(const char *filename) {
	static char buf[64];
	snprintf(buf, sizeof(buf), "%s/%s", _programs, filename);
	return buf;
}

uint32_t FlashDisk::size(const char *filename) {

	const char *path = path_to(filename);
	File file = DISK.open(path, FILE_READ);
	if (file) {
		uint32_t s = file.size();
		file.close();
		return s;
	}
	ERR("file not found: %s", path);
	return 0;
}

void FlashDisk::reset() {

	Disk::reset();

	if (drive)
		drive.close();

	const char *path = path_to("drivemap.txt");
	File map = DISK.open(path, FILE_READ);
	if (!map) {
		ERR("%s: open failed", path);
		return;
	}

	for (int i = 0; i < DRIVES; i++) {
		int ch = map.read();
		if (ch == -1)
			break;
		if (ch == '\n' || ch == '\r')
			continue;
		int drive_letter = ch - 'A';
		map.read();	// skip ':'

		// read image-name
		char image[IMAGE_LEN];
		int j = 0;
		while (j < IMAGE_LEN-1) {
			ch = map.read();
			if (ch == '\n' || ch == -1) {
				image[j] = 0;
				break;
			}
			if (ch == '\r')
				continue;
			image[j++] = ch;
		}
		image[j] = 0;
		// no room for image name? consume to EOL
		if (j == IMAGE_LEN - 1 && ch != '\n' && ch != -1)
			while ((ch = map.read()) != '\n' && ch != -1);

		uint32_t len = size(image);
		if (len == 0) {
			ERR("can't add drive %s", image);
			break;
		}
		int drive_id = _add_drive(drive_letter, len);
		if (0 > drive_id) {
			ERR("failed to add drive %s", image);
			break;
		}
		strncpy(images[drive_id], image, IMAGE_LEN);
		DBG_DISK("added: %d %s %d", drive_letter, image, drive_id);
	}
	map.close();
}

bool FlashDisk::_open(uint8_t drive_id) {

	if (drive)
		drive.close();

	const char *path = path_to(images[drive_id]);
	drive = DISK.open(path, FILE_READWRITE);
	if (!drive) {
		ERR("%s: open failed", path);
		return false;
	}
	return true;
}

bool FlashDisk::_seek(long pos) {
	return drive.seek(pos) == 1;
}

int FlashDisk::_read(uint8_t *buf, size_t len) {
	return drive.read(buf, len);
}

int FlashDisk::_write(const uint8_t *buf, size_t len) {
	return drive.write(buf, len);
}
