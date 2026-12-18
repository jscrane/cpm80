#pragma once

#include <serial_dsp.h>
#include <display.h>

#if !defined(ROWS)
#define ROWS	24
#endif
#if !defined(COLS)
#define COLS	80
#endif

#define NPARAMS 8

class screen: public serial_dsp {
public:
	screen(uint16_t fg, uint16_t bg, orientation_t orient): _fg(fg), _bg(bg), _orient(orient) {}
	void write(uint8_t) override;
	void reset() override;
	void status(const char *s) override { display.status(s); }

private:
	Display display;

	void clear();
	void draw(char, unsigned, unsigned);
	void output(uint8_t);
	void cursor(bool);
	void put(char, unsigned, unsigned, bool);

	bool _esc, _ansi, _semicolon, _cursor, _reverse;
	unsigned _r, _c, _rows, _cols;
	unsigned _value, _line;
	unsigned _params[NPARAMS], _np;
	char _buf[ROWS][COLS];
	uint16_t _fg, _bg;
	orientation_t _orient;
};
