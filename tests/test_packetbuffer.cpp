#include "packetbuffer.h"

#include <iostream>

namespace {
bool expect(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << std::endl;
        return false;
    }
    return true;
}
}

int main()
{
    int passed = 0;

    {
        PacketBuffer packet(4);
        if (!expect(packet.length() == 4, "initial length")
            || !expect(packet.toHexString() == QStringLiteral("00 00 00 00"),
                       "new bytes default to zero")) {
            return 1;
        }
        ++passed;
    }

    {
        PacketBuffer packet(3);
        if (!expect(packet.setByte(0, 0x0A), "set byte 0")
            || !expect(packet.setByte(1, 0x2E), "set byte 1")
            || !expect(packet.setByte(2, 0x3C), "set byte 2")
            || !expect(packet.toHexString() == QStringLiteral("0A 2E 3C"),
                       "uppercase space-separated output")) {
            return 1;
        }
        ++passed;
    }

    {
        PacketBuffer packet(1);
        if (!expect(packet.setBit(0, 0, true), "set bit 0")
            || !expect(packet.byteAt(0) == 0x01, "bit 0 is LSB")
            || !expect(packet.setBit(0, 7, true), "set bit 7")
            || !expect(packet.byteAt(0) == 0x81, "bit 7 is MSB")
            || !expect(packet.setBit(0, 0, false), "clear bit 0")
            || !expect(packet.byteAt(0) == 0x80, "other bits are preserved")) {
            return 1;
        }
        ++passed;
    }

    {
        PacketBuffer packet(1);
        packet.setByte(0, 0x81);
        const quint8 bits234 = static_cast<quint8>((1u << 2) | (1u << 3) | (1u << 4));
        if (!expect(packet.setBits(0, bits234, true), "set bits 2, 3 and 4 together")
            || !expect(packet.byteAt(0) == 0x9D, "batch set preserves other bits")
            || !expect(packet.setBits(0, static_cast<quint8>((1u << 3) | (1u << 4)), false),
                       "clear bits 3 and 4 together")
            || !expect(packet.byteAt(0) == 0x85, "batch clear preserves unselected bits")) {
            return 1;
        }
        ++passed;
    }

    {
        PacketBuffer packet(1);
        packet.setByte(0, 0x8F);
        const quint8 bits456 = static_cast<quint8>((1u << 4) | (1u << 5) | (1u << 6));
        if (!expect(packet.setBitField(0, bits456, 3), "write field value 3 to bits 4, 5 and 6")
            || !expect(packet.byteAt(0) == 0xBF, "field value 3 maps to 011 and preserves other bits")
            || !expect(packet.setBitField(0, bits456, 4), "write field value 4 to bits 4, 5 and 6")
            || !expect(packet.byteAt(0) == 0xCF, "field value 4 maps to 100")
            || !expect(!packet.setBitField(0, bits456, 8), "reject value too large for field")
            || !expect(packet.byteAt(0) == 0xCF, "rejected field write does not mutate data")) {
            return 1;
        }
        ++passed;
    }

    {
        PacketBuffer packet(2);
        packet.setByte(0, 0xAA);
        packet.setByte(1, 0xBB);
        packet.resize(4);
        if (!expect(packet.toHexString() == QStringLiteral("AA BB 00 00"),
                    "growth preserves prefix and zero-fills")) {
            return 1;
        }
        packet.resize(1);
        packet.resize(3);
        if (!expect(packet.toHexString() == QStringLiteral("AA 00 00"),
                    "truncated bytes do not reappear")) {
            return 1;
        }
        ++passed;
    }

    {
        PacketBuffer packet(1);
        if (!expect(!packet.setByte(-1, 0xFF), "reject negative byte index")
            || !expect(!packet.setByte(1, 0xFF), "reject high byte index")
            || !expect(!packet.setBit(0, -1, true), "reject negative bit index")
            || !expect(!packet.setBit(0, 8, true), "reject bit index 8")
            || !expect(!packet.setBit(1, 0, true), "reject high bit byte index")
            || !expect(packet.toHexString() == QStringLiteral("00"),
                       "rejected writes do not mutate data")) {
            return 1;
        }
        ++passed;
    }

    std::cout << passed << " packet-buffer test groups passed" << std::endl;
    return 0;
}
