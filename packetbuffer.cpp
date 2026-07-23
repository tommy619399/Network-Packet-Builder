#include "packetbuffer.h"

#include <QStringList>

PacketBuffer::PacketBuffer(int length)
{
    resize(length);
}

int PacketBuffer::length() const
{
    return m_data.size();
}

void PacketBuffer::resize(int length)
{
    if (length < 0) {
        length = 0;
    }

    const int oldLength = m_data.size();
    m_data.resize(length);
    if (length > oldLength) {
        for (int index = oldLength; index < length; ++index) {
            m_data[index] = '\0';
        }
    }
}

void PacketBuffer::clear()
{
    m_data.fill('\0');
}

bool PacketBuffer::setByte(int index, quint8 value)
{
    if (index < 0 || index >= m_data.size()) {
        return false;
    }

    m_data[index] = static_cast<char>(value);
    return true;
}

bool PacketBuffer::setBit(int byteIndex, int bitIndex, bool value)
{
    if (bitIndex < 0 || bitIndex > 7) {
        return false;
    }

    return setBits(byteIndex, static_cast<quint8>(1u << bitIndex), value);
}

bool PacketBuffer::setBits(int byteIndex, quint8 bitMask, bool value)
{
    if (byteIndex < 0 || byteIndex >= m_data.size()) {
        return false;
    }

    quint8 current = static_cast<quint8>(m_data.at(byteIndex));
    current = value
        ? static_cast<quint8>(current | bitMask)
        : static_cast<quint8>(current & static_cast<quint8>(~bitMask));
    m_data[byteIndex] = static_cast<char>(current);
    return true;
}

bool PacketBuffer::setBitField(int byteIndex, quint8 bitMask, quint8 value)
{
    if (byteIndex < 0 || byteIndex >= m_data.size() || bitMask == 0) {
        return false;
    }

    int fieldWidth = 0;
    for (int bit = 0; bit <= 7; ++bit) {
        if ((bitMask & static_cast<quint8>(1u << bit)) != 0) {
            ++fieldWidth;
        }
    }
    if (fieldWidth < 8 && value >= (1u << fieldWidth)) {
        return false;
    }

    quint8 current = static_cast<quint8>(m_data.at(byteIndex));
    current = static_cast<quint8>(current & static_cast<quint8>(~bitMask));
    int valueBit = 0;
    for (int targetBit = 0; targetBit <= 7; ++targetBit) {
        const quint8 targetMask = static_cast<quint8>(1u << targetBit);
        if ((bitMask & targetMask) == 0) {
            continue;
        }
        if ((value & static_cast<quint8>(1u << valueBit)) != 0) {
            current = static_cast<quint8>(current | targetMask);
        }
        ++valueBit;
    }

    m_data[byteIndex] = static_cast<char>(current);
    return true;
}

quint8 PacketBuffer::byteAt(int index) const
{
    if (index < 0 || index >= m_data.size()) {
        return 0;
    }
    return static_cast<quint8>(m_data.at(index));
}

QString PacketBuffer::toHexString() const
{
    QStringList bytes;
    bytes.reserve(m_data.size());
    for (const char byte : m_data) {
        bytes.append(QStringLiteral("%1")
                         .arg(static_cast<quint8>(byte), 2, 16, QLatin1Char('0'))
                         .toUpper());
    }
    return bytes.join(QLatin1Char(' '));
}
