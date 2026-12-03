#ifndef PROTOCOL_H
#define PROTOCOL_H
#include <stdint.h>
uint8_t crc8(const uint8_t *buf, uint32_t len);
void    Protocol_FeedByte(uint8_t byte);
#endif
