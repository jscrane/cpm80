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
	void output(uint8_t);
	void cursor(bool);
	bool _esc, _ansi, _semicolon, _cursor;
	unsigned _value, _line;
};
