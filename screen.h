#pragma once

#include <serial_dsp.h>
#include <display.h>

#if !defined(ROWS)
#define ROWS	24
#endif
#if !defined(COLS)
#define COLS	80
#endif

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
	unsigned _r, _c;
	unsigned _rows, _cols;
	char _buf[ROWS][COLS];	// screen contents only: never holds the cursor
};
