#pragma once

#include <serial_dsp.h>
#include <display.h>

class screen: public serial_dsp {
public:
	void write(uint8_t) override;
	void reset() override;
	void status(const char *s) override { display.status(s); }

private:
	Display display;

	void clear();
	void draw(char, unsigned, unsigned);
	bool _esc, _ansi, _semicolon, _vt52, _first;
	unsigned _value, _line;
};
