#pragma once
#include <stdint.h>
#include <string.h>
extern "C" {
#include "qrcodegen.h"
}
enum { ECC_LOW = 0 }; struct QRCode { int size; uint8_t* d; };
static inline int qrcode_getBufferSize(int v) { return 1200; }
static inline int qrcode_initText(QRCode* q, uint8_t* b, int v, int, const char* s) { static uint8_t t[1200]; if (!qrcodegen_encodeText(s, t, b, qrcodegen_Ecc_LOW, v, v, qrcodegen_Mask_AUTO, false)) return 1; q->d = b; q->size = qrcodegen_getSize(b); return 0; }
static inline bool qrcode_getModule(QRCode* q, int x, int y) { return qrcodegen_getModule(q->d, x, y); }
