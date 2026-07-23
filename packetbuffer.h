#ifndef PACKETBUFFER_H
#define PACKETBUFFER_H

#include <QByteArray>
#include <QString>

class PacketBuffer
{
public:
    explicit PacketBuffer(int length = 16);

    int length() const;
    void resize(int length);
    void clear();

    bool setByte(int index, quint8 value);
    bool setBit(int byteIndex, int bitIndex, bool value);
    bool setBits(int byteIndex, quint8 bitMask, bool value);
    bool setBitField(int byteIndex, quint8 bitMask, quint8 value);
    quint8 byteAt(int index) const;

    QString toHexString() const;

private:
    QByteArray m_data;
};

#endif // PACKETBUFFER_H
