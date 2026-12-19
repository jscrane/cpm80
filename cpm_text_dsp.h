#pragma once

#include "text_dsp.h"

// CP/M-80 text screen: 24x80, cursor is a reverse video block
class cpm_text_dsp: public text_dsp<24, 80> {
public:
	cpm_text_dsp(Display &d, uint16_t fg, uint16_t bg, orientation_t o): text_dsp(d, fg, bg, o) {}

protected:
	void draw_cursor(unsigned i, unsigned j) override { put(cell(i, j), i, j, true); }
};
