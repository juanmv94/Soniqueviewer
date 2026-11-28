int vis_effect = 3;
int vis_fog = 1;
int vis_zoom = 10;

// original logic on Sonique 1.96 at 0x40498e -- 0x405037
static void effect(unsigned long *v, int width, int height, int pitch) {
	if (!vis_effect) {	// original sonique ASM calls 0x4052ef instead!
		for (int y=0; y<height; y++) {
			unsigned long *row = v + y * pitch;
			for (int x=0; x<width; x++) {
				row[x] = 0;
			}
		}
		return;
	}
	unsigned long shift, mask;
	switch (vis_effect) {		// intensity
        case 1: shift = 1; mask = 0x7F7F7F7F; break;
        case 2: shift = 2; mask = 0x3F3F3F3F; break;
		case 3: shift = 3; mask = 0x1F1F1F1F; break;
		case 4: shift = 4; mask = 0x0F0F0F0F; break;
		case 5: shift = 5; mask = 0x07070707; break;
		case 6: shift = 6; mask = 0x03030303; break;
		case 7: shift = 7; mask = 0x01010101; break;
		default: return;
    }

    for (int y=0; y<height; y++) {
        unsigned long *row = v + y * pitch;
		for (int x=0; x<width; x++) {
            row[x] = row[x] - ((row[x] >> shift) & mask);
        }
    }
}

// original logic on Sonique 1.96 at 0x40746a -- 0x40753f
static void fog(unsigned long *v, int width, int height, int pitch) {
    for (int y=0; y<height-1; y++) {
        unsigned long *crow = v + y * pitch;
		unsigned long *brow = crow + pitch;
		for (int x=1; x<width-1; x++) {
            crow[x] = ((crow[x]>>2)&0x3F3F3F3F)+((brow[x-1]>>2)&0x3F3F3F3F)+((brow[x]>>2)&0x3F3F3F3F)+((brow[x+1]>>2)&0x3F3F3F3F);
        }
    }
}

// original logic on Sonique 1.96 at 0x458020 -- 0x459d8d
static void zoom(unsigned long *v, int width, int height, int pitch, int speed) {		//We should make sure this de-comp is accurate!
    const long long ONE = 0x40000;
    int cx = width / 2;
    int cy = height / 2;
    long long k = ONE - (long long)speed;

    int left = 0, right = width - 1;
    int top = 0, bottom = height - 1;

    if (speed < 0) {
        while (left < width && (long long)cx * ONE + (long long)(left - cx) * k < 0) ++left;
		while (right >= 0 && (long long)cx * ONE + (long long)(right - cx) * k > (long long)(width - 1) * ONE) --right;
		while (top < height && (long long)cy * ONE + (long long)(top - cy) * k < 0) ++top;
		while (bottom >= 0 && (long long)cy * ONE + (long long)(bottom - cy) * k > (long long)(height - 1) * ONE) --bottom;
    }

    for (int jy = 0; jy < height; ++jy) {
        int y;

        if (speed >= 0) {
            if (jy < cy) y = jy;
            else if (jy < height - 1) y = height - 1 - (jy - cy);
            else y = cy;
        } else {
            if (jy == 0) y = cy;
            else if (jy <= cy) y = cy - jy;
            else y = jy;
        }

        if (speed < 0 && (y < top || y > bottom)) continue;

        long long yq = (long long)cy * ONE + (long long)(y - cy) * k;

        int sy = (int)(yq >> 18);
        unsigned fy = (unsigned)(yq >> 10) & 255;
		int sy1 = sy + 1 < height ? sy + 1 : sy;

        for (int jx = 0; jx < width; ++jx) {
            int x;

            if (speed >= 0) {
                if (jx < cx) x = jx;
                else if (jx < width - 1) x = width - 1 - (jx - cx);
                else x = cx;
            } else {
                if (jx == 0) x = cx;
                else if (jx <= cx) x = cx - jx;
                else x = jx;
            }

            if (speed < 0 && (x < left || x > right)) continue;

            long long xq = (long long)cx * ONE + (long long)(x - cx) * k;

            int sx = (int)(xq >> 18);
            unsigned fx = (unsigned)(xq >> 10) & 255;

            if (sx < 0 || sx >= width || sy < 0 || sy >= height) {
                v[(unsigned int)y * pitch + x] = 0;
                continue;
            }

            int sx1 = sx + 1 < width ? sx + 1 : sx;

            unsigned int p00 = v[(unsigned int)sy  * pitch + sx];
            unsigned int p10 = v[(unsigned int)sy  * pitch + sx1];
            unsigned int p01 = v[(unsigned int)sy1 * pitch + sx];
            unsigned int p11 = v[(unsigned int)sy1 * pitch + sx1];

            unsigned q = (fx * fy) >> 8;

            unsigned w00 = 256 - fx - fy + q;
            unsigned w10 = fx - q;
            unsigned w01 = fy - q;
            unsigned w11 = q;

            unsigned int result = 0;

            for (unsigned s = 0; s < 32; s += 8) {
                unsigned c = ((((p00 >> s) & 255) * w00) >> 8) + ((((p10 >> s) & 255) * w10) >> 8) + ((((p01 >> s) & 255) * w01) >> 8) + ((((p11 >> s) & 255) * w11) >> 8);
				result |= (c & 255) << s;
            }
			v[(unsigned int)y * pitch + x] = result;
        }
    }

    if (speed < 0) {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (y < top || y > bottom || x < left || x > right) v[(unsigned int)y * pitch + x] = 0;
            }
        }
    }
}

void visfx(unsigned long *v, int width, int height, int pitch) {
	effect(v, width, height, pitch);
	if (vis_fog) fog(v, width, height, pitch);
	if (vis_zoom) zoom(v, width, height, pitch, vis_zoom<<12);
}
