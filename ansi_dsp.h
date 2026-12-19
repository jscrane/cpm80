#pragma once

#include <serial_dsp.h>
#include <debugging.h>

// ANSI terminal emulation in front of a text screen T, e.g. text_dsp<24, 80>
// or a subclass of it. T needs: reset, write, status, row, col, rows,
// move_to, erase, clear and reverse.
template<class T>
class ansi_dsp: public serial_dsp {
public:
	ansi_dsp(T &text): _text(text) {}

	void reset() override {
		_esc = _ansi = _semicolon = false;
		_line = _value = _np = 0;
		_text.reset();
	}

	void status(const char *s) override { _text.status(s); }

	void write(uint8_t b) override {

		char ch = (char)b;
		switch(ch) {
		case 0x08:		// '\b'
		case 0x0d:		// '\r'
		case 0x0a:		// '\n'
			_text.write(b);
			return;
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
				unsigned r = _text.row(), c = _text.col();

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
							_text.reverse(false);
							break;
						case 7:
							_text.reverse(true);
							break;
						}
					break;

				case 'K':
					switch (_value) {
					case 0:
						_text.erase(r, c, r+1, 0);
						break;
					case 1:
						_text.erase(r, 0, r, c+1);
						break;
					default:
						_text.erase(r, 0, r+1, 0);
						break;
					}
					break;

				case 'J':
					switch (_value) {
					case 0:
						_text.erase(r, c, _text.rows(), 0);
						break;
					case 1:
						_text.erase(0, 0, r, c+1);
						break;
					case 2:
						_text.clear();
						break;
					}
					break;

				case 'A':
					_text.move_to(n > r? 0: r - n, c);
					break;

				case 'B':
					_text.move_to(r + n, c);
					break;

				case 'C':
					_text.move_to(r, c + n);
					break;

				case 'D':
					_text.move_to(r, n > c? 0: c - n);
					break;

				case 'H':
					if (_semicolon)
						_text.move_to(_line? _line-1: 0, n-1);
					else
						_text.move_to(_value? _value-1: 0, 0);
					break;

				default:
					// ???
					DBG_DSP("%x", ch);
					break;
				}

				_value = _line = _np = 0;
				_ansi = _semicolon = false;
			} else {
				_esc = _ansi = false;
				_line = _value = 0;
				_text.write(b);
			}
		}
	}

private:
	enum { NPARAMS = 8 };

	T &_text;
	bool _esc, _ansi, _semicolon;
	unsigned _value, _line, _params[NPARAMS], _np;
};
