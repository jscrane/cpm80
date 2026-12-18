#include <stdint.h>
#include <functional>

#include <machine.h>
#include <memory.h>
#include <CPU.h>
#include <display.h>
#include <serial_dsp.h>
#include <hardware.h>
#include <debugging.h>

#if !defined(USE_HOST_DISPLAY)

#include "config.h"
#include "screen.h"
#include "io.h"

void screen::clear() {
	_r = _c = 0;
	_cursor = false;
	for (unsigned j = 0; j < ROWS; j++)
		for (unsigned i = 0; i < COLS; i++)
			_buf[j][i] = ' ';
	display.clear();
}

void screen::reset() {
	_esc = _ansi = _semicolon = _cursor = _reverse = false;
	_line = _value = _np = 0;

	display.begin(BG_COLOUR, FG_COLOUR, ORIENT);
	_rows = display.height() / display.charHeight();
	if (_rows > ROWS) _rows = ROWS;
	_cols = display.width() / display.charWidth();
	if (_cols > COLS) _cols = COLS;
	DBG_DSP("screen %ux%u", _cols, _rows);
	display.setScreenChars(_cols, _rows);
	clear();
	cursor(true);
}

// paint a cell: bit 7 is reverse video; invert flips it (used for the cursor)
void screen::put(char cell, unsigned i, unsigned j, bool invert) {
	bool flip = ((cell & 0x80) != 0) != invert;
	if (flip)
		display.setTextColor(BG_COLOUR, FG_COLOUR);
	display.setCursor(i * display.charWidth(), j * display.charHeight());
	display.print((char)(cell & 0x7f));
	if (flip)
		display.setTextColor(FG_COLOUR, BG_COLOUR);
}

// show or hide the cursor at (c, r); hiding restores the character beneath it
void screen::cursor(bool on) {
	if (on == _cursor || _r >= _rows || _c >= _cols)
		return;
	put(_buf[_r][_c], _c, _r, on);
	_cursor = on;
}

void screen::draw(char ch, unsigned i, unsigned j) {
	if (j < _rows && i < _cols && _buf[j][i] != ch) {
		put(ch, i, j, false);
		_buf[j][i] = ch;
	}
}

void screen::write(uint8_t b) {
	cursor(false);		// display now matches buf exactly
	output(b);
	cursor(true);
}

void screen::output(uint8_t b) {

	char ch = (char)b;
	switch(ch) {
	case 0x08:		// '\b' (non-destructive)
		if (_c > 0)
			_c--;
		else if (_r > 0) {
			_r--;
			_c = _cols - 1;
		}
		break;
	case 0x0d:		// '\r'
		_c = 0;
		return;
	case 0x0a:		// '\n'
		_r++;
		break;
	case 0x1b:		// esc
		_esc = true;
		_ansi = false;
		return;
	default:
		if (_esc) {
			_esc = false;
			if (ch == '[') {
				_ansi = true;
				_value = _line = _np = 0;
				_semicolon = false;
				return;
			}
		}
		if (_ansi) {
			unsigned n = _value? _value: 1;

			switch (ch) {
			case '0':
			case '1':
			case '2':
			case '3':
			case '4':
			case '5':
			case '6':
			case '7':
			case '8':
			case '9':
				_value = _value * 10 + ch - '0';
				return;

			case ';':
				if (_np < NPARAMS)
					_params[_np++] = _value;
				_line = _value;
				_value = 0;
				_semicolon = true;
				return;

			case 'm':
				if (_np < NPARAMS)
					_params[_np++] = _value;	// last (or only) parameter; ESC[m gives a single 0
				for (unsigned k = 0; k < _np; k++)
					switch (_params[k]) {
					case 0:
					case 27:
						_reverse = false;
						break;
					case 7:
						_reverse = true;
						break;
					}
				break;

			case 'K': {
				unsigned from = 0, to = _cols;
				if (_value == 0) from = _c;
				else if (_value == 1) to = _c + 1;
				for (unsigned i = from; i < to; i++)
					draw(' ', i, _r);
				break;
			}
			case 'J':
				switch (_value) {
				case 0:
					for (unsigned i = _c; i < _cols; i++)
						draw(' ', i, _r);
					for (unsigned j = _r + 1; j < _rows; j++)
						for (unsigned i = 0; i < _cols; i++)
							draw(' ', i, j);
					break;
				case 1:
					for (unsigned j = 0; j < _r; j++)
						for (unsigned i = 0; i < _cols; i++)
							draw(' ', i, j);
					for (unsigned i = 0; i <= _c && i < _cols; i++)
						draw(' ', i, _r);
					break;
				case 2:
					clear();
					break;
				}
				break;

			case 'A':
				_r = n > _r? 0: _r - n;
				break;

			case 'B':
				_r += n;
				break;

			case 'C':
				_c += n;
				break;

			case 'D':
				_c = n > _c? 0: _c - n;
				break;

			case 'H':
				if (_semicolon) {
					_r = _line? _line-1: 0;
					_c = n-1;
				} else {
					_r = _value? _value-1: 0;
					_c = 0;
				}
				break;

			default:
				// ???
				DBG_DSP("%x", ch);
				break;
			}

			if (_r > _rows-1) _r = _rows-1;
			if (_c > _cols-1) _c = _cols-1;

			_value = _line = _np = 0;
			_ansi = _semicolon = false;
		} else {
			_esc = _ansi = false;
			_line = _value = 0;
			if (ch >= 0x20 && ch < 0x7f) {
				draw(_reverse? (char)(ch | 0x80): ch, _c, _r);
				if (++_c == _cols) {
					_c = 0;
					_r++;
				}
			}
		}
	}
	if (_r == _rows) {
		// scroll
		_r--;
		for (unsigned j = 0; j < (_rows-1); j++)
			for (unsigned i = 0; i < _cols; i++)
				draw(_buf[j+1][i], i, j);
		for (unsigned i = 0; i < _cols; i++)
			draw(' ', i, _r);
	}
}
#endif
